/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_XR_QI_H
#define _LINUX_XR_QI_H

#include <linux/notifier.h>
#include <linux/types.h>

struct task_struct;

enum qievent_notif_type {
	QIEVENT_QOS_SET = 1,
	QIEVENT_QOS_UNSET,
	QIEVENT_QOS_RESTORE,
	QIEVENT_QOS_INHERIT,
	QIEVENT_QOS_UNINHERIT,
	QIEVENT_QOS_CORRECT,
	QIEVENT_TASK_EXIT,
};

union qos_union {
	u32 qos;
	struct {
		u32 qos_lvl : 4;
		u32 sched_opt : 1;
		u32 vip_sched_qos : 3;
		u32 reserved : 24;
	} bits;
};

struct qievent_struct {
	struct task_struct *from;
	struct task_struct *to;
	int prio;
	int vip_prio;
	union qos_union from_qos;
	union qos_union to_qos;
	u64 reserved;
};

#ifdef CONFIG_XIAOMI_XR_QI
int kern_qi_set_qos(struct task_struct *task, u32 qos);
bool is_qos_task(struct task_struct *task);
bool is_qos_rt_task(struct task_struct *task);
u32 get_static_qos_lvl(struct task_struct *task);
u32 get_dyn_qos_lvl(struct task_struct *task);
u32 get_qos_lvl(struct task_struct *task);
u32 get_task_qos(struct task_struct *task);
u32 get_task_qos_lvl(struct task_struct *task);
int get_proc_static_qos_lvl(struct task_struct *task);
int get_task_prio(struct task_struct *task);
int register_qievent_notifier(struct notifier_block *nb);
int unregister_qievent_notifier(struct notifier_block *nb);
int call_qievent_notifiers(unsigned long action, void *data);
#else
static inline int kern_qi_set_qos(struct task_struct *task, u32 qos)
{
	(void)task;
	(void)qos;
	return 0;
}
static inline bool is_qos_task(struct task_struct *task)
{
	(void)task;
	return false;
}
static inline bool is_qos_rt_task(struct task_struct *task)
{
	(void)task;
	return false;
}
static inline u32 get_static_qos_lvl(struct task_struct *task)
{
	(void)task;
	return 0;
}
static inline u32 get_dyn_qos_lvl(struct task_struct *task)
{
	(void)task;
	return 0;
}
static inline u32 get_qos_lvl(struct task_struct *task)
{
	(void)task;
	return 0;
}
static inline u32 get_task_qos(struct task_struct *task)
{
	(void)task;
	return 0;
}
static inline u32 get_task_qos_lvl(struct task_struct *task)
{
	(void)task;
	return 0;
}
static inline int get_proc_static_qos_lvl(struct task_struct *task)
{
	(void)task;
	return 0;
}
static inline int get_task_prio(struct task_struct *task)
{
	(void)task;
	return 120;
}
static inline int register_qievent_notifier(struct notifier_block *nb)
{
	(void)nb;
	return 0;
}
static inline int unregister_qievent_notifier(struct notifier_block *nb)
{
	(void)nb;
	return 0;
}
static inline int call_qievent_notifiers(unsigned long action, void *data)
{
	(void)action;
	(void)data;
	return 0;
}
#endif

#endif /* _LINUX_XR_QI_H */
