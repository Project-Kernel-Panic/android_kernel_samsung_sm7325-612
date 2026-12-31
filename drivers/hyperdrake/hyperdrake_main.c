// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright 2025-2026 HyperDrake
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/version.h>
#include <linux/sched.h>
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 11, 0)
#include <linux/sched/task.h>
#endif
#include <linux/cpumask.h>
#include <linux/cpuset.h>
#include <linux/hashtable.h>
#include <linux/rcupdate.h>
#include <linux/string.h>
#include <linux/pid.h>
#include <linux/slab.h>
#include "hyperdrake.h"

struct hd_stats g_hd_stats;

/* Hold pid identities, not task references, for the lifetime of a boost. */
struct hd_saved {
	struct hlist_node node;
	struct pid *tid;
	pid_t target;
	cpumask_t original;
	cpumask_t applied;
};

static DEFINE_HASHTABLE(saved_masks, 8);
static unsigned int saved_count;

unsigned int hd_saved_threads(void)
{
	return saved_count;
}

/* Serialized by g_proc_lock. A new application policy supersedes our mask. */
static int hd_apply(struct task_struct *t, pid_t target, const struct cpumask *mask)
{
	struct hd_saved *entry;
	struct pid *tid;
	cpumask_t allowed, before;
	bool fresh = false;
	int ret;

	if (t->flags & (PF_EXITING | PF_NO_SETAFFINITY))
		return -ESRCH;
	cpuset_cpus_allowed(t, &allowed);
	cpumask_and(&allowed, &allowed, cpu_active_mask);
	if (!cpumask_and(&allowed, &allowed, mask))
		return -EINVAL;
	cpumask_copy(&before, &t->cpus_mask);
	if (cpumask_equal(&before, &allowed))
		return 0;

	tid = get_task_pid(t, PIDTYPE_PID);
	if (!tid)
		return -ESRCH;
	hash_for_each_possible(saved_masks, entry, node, (unsigned long)tid)
		if (entry->tid == tid)
			goto apply;
	if (saved_count >= HD_MAX_THREAD_GROUP_TASKS) {
		put_pid(tid);
		return -ENOSPC;
	}
	entry = kzalloc(sizeof(*entry), GFP_KERNEL);
	if (!entry) {
		put_pid(tid);
		return -ENOMEM;
	}
	fresh = true;
apply:
	ret = set_cpus_allowed_ptr(t, &allowed);
	if (!fresh || ret)
		put_pid(tid);
	if (ret) {
		if (fresh)
			kfree(entry);
		return ret;
	}
	if (fresh) {
		entry->tid = tid;
		hash_add(saved_masks, &entry->node, (unsigned long)tid);
		saved_count++;
	}
	if (fresh || !cpumask_equal(&entry->applied, &before))
		cpumask_copy(&entry->original, &before);
	entry->target = target;
	cpumask_copy(&entry->applied, &allowed);
	atomic64_inc(&g_hd_stats.changed_threads);
	return 0;
}

static inline bool hd_comm_matches(const char *task_comm, const char *comm_name)
{
    if (comm_name[0] == HD_MATCH_ALL_COMM && comm_name[1] == '\0') {
        return true;
    }
    return strncmp(task_comm, comm_name, HD_COMM_LEN) == 0;
}

static struct task_struct **hd_alloc_thread_list(struct task_struct *task,
						 unsigned int *max_out)
{
	unsigned int max = get_nr_threads(task);

	if (max < 1)
		max = 1;
	if (max > HD_MAX_THREAD_GROUP_TASKS)
		max = HD_MAX_THREAD_GROUP_TASKS;
	*max_out = max;
	return kvmalloc_array(max, sizeof(struct task_struct *), GFP_KERNEL);
}

int hd_set_affinity(struct pid *target, const char *comm_name, const struct cpumask *mask)
{
    struct task_struct *task;
    struct task_struct *t;
    struct task_struct **threads;
    unsigned int max_threads = 0;
    int num_threads = 0;
    int matched = 0;
    int i, error = -ENOENT;

    if (!target || !comm_name || !mask ||
        cpumask_empty(mask) || !cpumask_intersects(mask, cpu_online_mask)) {
        return -EINVAL;
    }

    task = get_pid_task(target, PIDTYPE_PID);
    if (!task)
        return -ESRCH;

    threads = hd_alloc_thread_list(task, &max_threads);
    if (!threads) {
        put_task_struct(task);
        return -ENOMEM;
    }

    rcu_read_lock();
    for_each_thread(task, t) {
        if (!hd_comm_matches(t->comm, comm_name)) {
            continue;
        }
        if ((unsigned int)num_threads >= max_threads) {
            break;
        }
        get_task_struct(t);
        threads[num_threads++] = t;
    }
    rcu_read_unlock();

    for (i = 0; i < num_threads; i++) {
        int ret = hd_apply(threads[i], pid_nr(target), mask);

        if (!ret) {
            matched++;
        } else {
            error = ret;
        }
        put_task_struct(threads[i]);
    }
    kvfree(threads);
    put_task_struct(task);

    if (matched > 0) {
        atomic64_inc(&g_hd_stats.affinity_set_count);
    }

    return matched > 0 ? 0 : error;
}

int hd_reset_affinity(pid_t pid)
{
	struct hd_saved *entry;
	struct hlist_node *tmp;
	unsigned int bucket, restored = 0;
	int error = 0;

	hash_for_each_safe(saved_masks, bucket, tmp, entry, node) {
		struct task_struct *t;
		cpumask_t allowed;
		int ret = 0;

		if (pid && entry->target != pid)
			continue;
		t = get_pid_task(entry->tid, PIDTYPE_PID);
		if (t && !(t->flags & PF_EXITING) &&
		    cpumask_equal(&entry->applied, &t->cpus_mask)) {
			cpuset_cpus_allowed(t, &allowed);
			cpumask_and(&allowed, &allowed, cpu_active_mask);
			if (cpumask_intersects(&allowed, &entry->original))
				cpumask_and(&allowed, &allowed, &entry->original);
			ret = set_cpus_allowed_ptr(t, &allowed);
			if (!ret)
				restored++;
		}
		if (t)
			put_task_struct(t);
		if (ret && pid) {
			error = ret;
			continue;
		}
		hash_del(&entry->node);
		put_pid(entry->tid);
		kfree(entry);
		saved_count--;
	}
	if (restored) {
		atomic64_inc(&g_hd_stats.reset_count);
		atomic64_add(restored, &g_hd_stats.restored_threads);
	}
	return error;
}

static int __init hd_init(void)
{
    int ret;

    atomic64_set(&g_hd_stats.affinity_set_count, 0);
    atomic64_set(&g_hd_stats.reset_count, 0);

    ret = hd_proc_init();
    if (ret)
        return ret;

    pr_info("%s: driver initialized v%s\n", HD_NAME, HD_VERSION);
    return 0;
}

static void __exit hd_exit(void)
{
    hd_proc_exit();
    hd_reset_affinity(0);
    pr_info("%s: driver exited\n", HD_NAME);
}

module_init(hd_init);
module_exit(hd_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("HyperDrake Performance Subsystem Driver");
MODULE_VERSION(HD_VERSION);
