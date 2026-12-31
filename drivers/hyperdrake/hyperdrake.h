/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright 2025-2026 HyperDrake
 */

#ifndef _HYPERDRAKE_H_
#define _HYPERDRAKE_H_

#include <linux/version.h>
#include <linux/types.h>
#include <linux/sched.h>
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 11, 0)
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#endif
#include <linux/pid.h>
#include <linux/cpumask.h>

#define HD_NAME "hyperdrake"
#define HD_VERSION "1.3.0"

#define HD_COMM_LEN 16
#define HD_MAX_COMM_LEN 16
#define HD_MAX_THREAD_GROUP_TASKS 8192

#define HD_MATCH_ALL_COMM '*'
#define HD_INVALID_PID 0

#define HD_PROC_NTA_DIR "hyperdrake_named_thread_affinity"
#define HD_PROC_HYPERDRAKE_DIR "hyperdrake"
#define HD_PROC_PID "pid"
#define HD_PROC_NTA "named_thread_affinity"
#define HD_PROC_RESET "reset"
#define HD_PROC_STATS "stats"

#define HD_MAX_KBUF_PID 32
#define HD_MAX_KBUF_AFFINITY 256
#define HD_RADIX_DEC 10
#define HD_RADIX_HEX 16

struct hd_stats {
    atomic64_t affinity_set_count;
    atomic64_t reset_count;
    atomic64_t changed_threads;
    atomic64_t restored_threads;
};

extern struct hd_stats g_hd_stats;

#if LINUX_VERSION_CODE < KERNEL_VERSION(5, 0, 0)
static inline struct task_struct *hd_find_task_by_vpid(pid_t nr)
{
    return pid_task(find_vpid(nr), PIDTYPE_PID);
}
#define find_task_by_vpid(nr) hd_find_task_by_vpid(nr)
#else
static inline struct task_struct *hd_find_task_by_vpid(pid_t nr)
{
    return find_task_by_vpid(nr);
}
#endif

int hd_set_affinity(struct pid *target, const char *comm_name, const struct cpumask *mask);
int hd_reset_affinity(pid_t pid);
unsigned int hd_saved_threads(void);

int hd_proc_init(void);
void hd_proc_exit(void);

#endif
