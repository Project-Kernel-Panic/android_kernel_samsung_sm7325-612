// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright 2025-2026 HyperDrake
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/version.h>
#include "hyperdrake.h"

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0) || defined(HD_HAS_PROC_OPS)
#define HD_PROC_OPS_RW(name, _open, _read, _write, _lseek, _release) \
    static const struct proc_ops name = { \
        .proc_open = _open, \
        .proc_read = _read, \
        .proc_write = _write, \
        .proc_lseek = _lseek, \
        .proc_release = _release, \
    }
#define HD_PROC_OPS_RO(name, _open, _read, _lseek, _release) \
    static const struct proc_ops name = { \
        .proc_open = _open, \
        .proc_read = _read, \
        .proc_lseek = _lseek, \
        .proc_release = _release, \
    }
#define HD_PROC_OPS_WO(name, _write, _lseek) \
    static const struct proc_ops name = { \
        .proc_write = _write, \
        .proc_lseek = _lseek, \
    }
#else
#define HD_PROC_OPS_RW(name, _open, _read, _write, _lseek, _release) \
    static const struct file_operations name = { \
        .owner = THIS_MODULE, \
        .open = _open, \
        .read = _read, \
        .write = _write, \
        .llseek = _lseek, \
        .release = _release, \
    }
#define HD_PROC_OPS_RO(name, _open, _read, _lseek, _release) \
    static const struct file_operations name = { \
        .owner = THIS_MODULE, \
        .open = _open, \
        .read = _read, \
        .llseek = _lseek, \
        .release = _release, \
    }
#define HD_PROC_OPS_WO(name, _write, _lseek) \
    static const struct file_operations name = { \
        .owner = THIS_MODULE, \
        .write = _write, \
        .llseek = _lseek, \
    }
#endif

static struct proc_dir_entry *hd_nta_dir;
static struct proc_dir_entry *hyperdrake_dir;

static struct pid *current_target;
static DEFINE_MUTEX(g_proc_lock);

static ssize_t nta_pid_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    char kbuf[HD_MAX_KBUF_PID];
    pid_t pid;
    struct pid *target, *old;
    int ret = 0;

    if (count == 0 || count >= sizeof(kbuf))
        return -EINVAL;

    if (copy_from_user(kbuf, buf, count))
        return -EFAULT;

    kbuf[count] = '\0';
    ret = kstrtoint(strim(kbuf), HD_RADIX_DEC, &pid);
    if (ret)
        return ret;

    if (pid < 0)
        return -EINVAL;

    target = pid ? find_get_pid(pid) : NULL;
    if (pid && !target)
        return -ESRCH;

    mutex_lock(&g_proc_lock);
    if (current_target != target) {
        if (current_target)
            ret = hd_reset_affinity(pid_nr(current_target));
        if (!ret) {
            old = current_target;
            current_target = target;
            target = old;
        }
    }
    mutex_unlock(&g_proc_lock);
    put_pid(target);

    if (ret)
        return ret;
    return count;
}

static int nta_pid_show(struct seq_file *m, void *v)
{
    mutex_lock(&g_proc_lock);
    seq_printf(m, "%d\n", pid_nr(current_target));
    mutex_unlock(&g_proc_lock);
    return 0;
}

static int nta_pid_open(struct inode *inode, struct file *file)
{
    return single_open(file, nta_pid_show, NULL);
}

HD_PROC_OPS_RW(nta_pid_ops, nta_pid_open, seq_read, nta_pid_write, seq_lseek, single_release);

static ssize_t nta_affinity_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    char *kbuf;
    char *comm_str;
    char *mask_str;
    char *token1;
    char *token2;
    char *token3;
    struct cpumask mask;
    pid_t pid = 0;
    pid_t parsed_pid = 0;
    struct pid *target;
    int ret;

    if (count > HD_MAX_KBUF_AFFINITY) {
        return -EINVAL;
    }

    kbuf = kmalloc(count + 1, GFP_KERNEL);
    if (!kbuf) {
        return -ENOMEM;
    }

    if (copy_from_user(kbuf, buf, count)) {
        kfree(kbuf);
        return -EFAULT;
    }
    kbuf[count] = '\0';

    token1 = strim(kbuf);
    token2 = strchr(token1, ' ');
    if (!token2) {
        kfree(kbuf);
        return -EINVAL;
    }

    *token2 = '\0';
    token2 = strim(token2 + 1);
    token3 = strchr(token2, ' ');

    if (token3 && kstrtoint(token1, HD_RADIX_DEC, &parsed_pid) == 0 && parsed_pid > 0) {
        *token3 = '\0';
        token3 = strim(token3 + 1);
        pid = parsed_pid;
        comm_str = token2;
        mask_str = token3;
    } else {
        comm_str = token1;
        mask_str = token2;
    }

    cpumask_clear(&mask);
    ret = cpulist_parse(mask_str, &mask);
    if (ret) {
        kfree(kbuf);
        return ret;
    }

    if (cpumask_empty(&mask) || !cpumask_intersects(&mask, cpu_possible_mask)) {
        kfree(kbuf);
        return -EINVAL;
    }
    cpumask_and(&mask, &mask, cpu_possible_mask);

    mutex_lock(&g_proc_lock);
    target = pid ? find_get_pid(pid) : get_pid(current_target);
    ret = target ? hd_set_affinity(target, comm_str, &mask) : -ESRCH;
    put_pid(target);
    mutex_unlock(&g_proc_lock);
    kfree(kbuf);

    if (ret < 0 && ret != -ENOENT)
        return ret;

    return count;
}

HD_PROC_OPS_WO(nta_affinity_ops, nta_affinity_write, noop_llseek);

static ssize_t nta_reset_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    char kbuf[HD_MAX_KBUF_PID];
    pid_t pid = 0;
    int ret;

    if (count >= sizeof(kbuf)) {
        return -EINVAL;
    }

    if (copy_from_user(kbuf, buf, count))
        return -EFAULT;
    kbuf[count] = '\0';
    if (kstrtoint(strim(kbuf), HD_RADIX_DEC, &pid) || pid < 0)
        return -EINVAL;
    mutex_lock(&g_proc_lock);
    if (pid <= 1)
        pid = pid_nr(current_target);
    ret = pid > 0 ? hd_reset_affinity(pid) : 0;
    if (!ret && pid == pid_nr(current_target)) {
        put_pid(current_target);
        current_target = NULL;
    }
    mutex_unlock(&g_proc_lock);
    if (ret != 0) {
        return ret;
    }

    return count;
}

HD_PROC_OPS_WO(nta_reset_ops, nta_reset_write, noop_llseek);



static int hyperdrake_stats_show(struct seq_file *m, void *v)
{
    pid_t target_pid;
    unsigned int saved_threads;

    mutex_lock(&g_proc_lock);
    target_pid = pid_nr(current_target);
    saved_threads = hd_saved_threads();
    mutex_unlock(&g_proc_lock);

    seq_printf(m, "hyperdrake version: %s\n", HD_VERSION);
    seq_printf(m, "target_pid: %d\n", target_pid);
    seq_printf(m, "saved_threads: %u\n", saved_threads);
    seq_printf(m, "online_cpus: %u\n", num_online_cpus());
    seq_printf(m, "affinity_sets: %lld\n", (long long)atomic64_read(&g_hd_stats.affinity_set_count));
    seq_printf(m, "affinity_resets: %lld\n", (long long)atomic64_read(&g_hd_stats.reset_count));
    seq_printf(m, "changed_threads: %lld\n", (long long)atomic64_read(&g_hd_stats.changed_threads));
    seq_printf(m, "restored_threads: %lld\n", (long long)atomic64_read(&g_hd_stats.restored_threads));
    return 0;
}

static int hyperdrake_stats_open(struct inode *inode, struct file *file)
{
    return single_open(file, hyperdrake_stats_show, NULL);
}

HD_PROC_OPS_RO(hyperdrake_stats_ops, hyperdrake_stats_open, seq_read, seq_lseek, single_release);

int hd_proc_init(void)
{
    hd_nta_dir = proc_mkdir(HD_PROC_NTA_DIR, NULL);
    if (!hd_nta_dir)
        return -ENOMEM;

    if (!proc_create(HD_PROC_PID, 0666, hd_nta_dir, &nta_pid_ops) ||
        !proc_create(HD_PROC_NTA, 0222, hd_nta_dir, &nta_affinity_ops) ||
        !proc_create(HD_PROC_RESET, 0222, hd_nta_dir, &nta_reset_ops)) {
        remove_proc_subtree(HD_PROC_NTA_DIR, NULL);
        hd_nta_dir = NULL;
        return -ENOMEM;
    }

    hyperdrake_dir = proc_mkdir(HD_PROC_HYPERDRAKE_DIR, NULL);
    if (!hyperdrake_dir) {
        remove_proc_subtree(HD_PROC_NTA_DIR, NULL);
        hd_nta_dir = NULL;
        return -ENOMEM;
    }

    if (!proc_create(HD_PROC_STATS, 0444, hyperdrake_dir, &hyperdrake_stats_ops)) {
        remove_proc_subtree(HD_PROC_NTA_DIR, NULL);
        remove_proc_subtree(HD_PROC_HYPERDRAKE_DIR, NULL);
        hd_nta_dir = NULL;
        hyperdrake_dir = NULL;
        return -ENOMEM;
    }

    return 0;
}

void hd_proc_exit(void)
{
    if (hd_nta_dir) {
        remove_proc_subtree(HD_PROC_NTA_DIR, NULL);
        hd_nta_dir = NULL;
    }

    if (hyperdrake_dir) {
        remove_proc_subtree(HD_PROC_HYPERDRAKE_DIR, NULL);
        hyperdrake_dir = NULL;
    }
    put_pid(current_target);
    current_target = NULL;
}
