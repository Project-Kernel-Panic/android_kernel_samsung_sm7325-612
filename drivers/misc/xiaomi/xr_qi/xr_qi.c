// SPDX-License-Identifier: GPL-2.0
/*
 * Minimal Xiaomi xr_qi QoS classification and task lifecycle core.
 *
 * Semantics follow the HyperOS 4 xr_qi core (reconstructed reference:
 * klarnet2009/dada-closed-modules ported/xr_qi at 3c6328d..., qi.c):
 * kern_qi_set_qos() updates per-task static QoS and the group leader's
 * process QoS rollup, is_qos_task() returns true when max(static, dynamic)
 * QoS level is greater than 5, and notifier events are emitted for the
 * SET/UNSET/RESTORE transitions.
 *
 * Task storage and lifecycle adaptation for Linux 6.12 references the
 * MewType 6.12 driver layout (android_oem_data1 slot plus dup_task_struct
 * and free_task vendor hooks), without copying any task_struct byte offset,
 * without GENKSYMS CRC pads, and without importing the full Xiaomi
 * scheduler/binder/lock-inheritance driver.
 */
#define pr_fmt(fmt) "xr_qi: " fmt

#include <linux/atomic.h>
#include <linux/cred.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <trace/hooks/sched.h>

#include <linux/xr_qi.h>

struct xr_qi_state {
	spinlock_t lock;
	atomic_t flag;
	atomic_t static_qos;
	atomic_t dyn_qos;
	atomic_t proc_static_qos;
	int static_prio;
	int static_vip_prio;
	int dyn_prio;
	int dyn_vip_prio;
};

/*
 * Per-task pointer lives in a named, reserved task_struct vendor slot.
 * Slot 2 is unused in this tree (WALT uses the dynamic vendor tail, and
 * mi_reclaim uses android_vendor_data1[0] for its own bit flags).
 */
#define XR_QI_TASK_SLOT		2

static DEFINE_SPINLOCK(xr_qi_alloc_lock);
static ATOMIC_NOTIFIER_HEAD(xr_qi_chain);

static struct xr_qi_state *xr_qi_task_state(struct task_struct *p)
{
	u64 slot;

	if (!p)
		return NULL;
	slot = READ_ONCE(p->android_oem_data1[XR_QI_TASK_SLOT]);
	return (struct xr_qi_state *)(unsigned long)slot;
}

static void xr_qi_set_task_state(struct task_struct *p, struct xr_qi_state *qi)
{
	WRITE_ONCE(p->android_oem_data1[XR_QI_TASK_SLOT], (u64)(unsigned long)qi);
}

static struct xr_qi_state *xr_qi_get_alloc_state(struct task_struct *p)
{
	struct xr_qi_state *qi;
	unsigned long flags;

	if (!p)
		return NULL;
	get_task_struct(p);
	qi = xr_qi_task_state(p);
	if (qi)
		goto out;

	spin_lock_irqsave(&xr_qi_alloc_lock, flags);
	qi = xr_qi_task_state(p);
	if (!qi) {
		qi = kzalloc(sizeof(*qi), GFP_ATOMIC);
		if (qi) {
			spin_lock_init(&qi->lock);
			atomic_set(&qi->flag, 0);
			atomic_set(&qi->static_qos, 0);
			atomic_set(&qi->dyn_qos, 0);
			atomic_set(&qi->proc_static_qos, 0);
			qi->static_prio = 120;
			qi->dyn_prio = 120;
			xr_qi_set_task_state(p, qi);
		}
	}
	spin_unlock_irqrestore(&xr_qi_alloc_lock, flags);

out:
	put_task_struct(p);
	return qi;
}

int register_qievent_notifier(struct notifier_block *nb)
{
	return atomic_notifier_chain_register(&xr_qi_chain, nb);
}
EXPORT_SYMBOL_GPL(register_qievent_notifier);

int unregister_qievent_notifier(struct notifier_block *nb)
{
	return atomic_notifier_chain_unregister(&xr_qi_chain, nb);
}
EXPORT_SYMBOL_GPL(unregister_qievent_notifier);

int call_qievent_notifiers(unsigned long action, void *data)
{
	return atomic_notifier_call_chain(&xr_qi_chain, action, data);
}
EXPORT_SYMBOL_GPL(call_qievent_notifiers);

u32 get_static_qos_lvl(struct task_struct *task)
{
	struct xr_qi_state *qi = xr_qi_task_state(task);

	return qi ? (atomic_read(&qi->static_qos) & 0xf) : 0;
}
EXPORT_SYMBOL_GPL(get_static_qos_lvl);

u32 get_dyn_qos_lvl(struct task_struct *task)
{
	struct xr_qi_state *qi = xr_qi_task_state(task);

	if (!qi || !atomic_read(&qi->flag))
		return 0;
	smp_rmb();
	return atomic_read(&qi->dyn_qos) & 0xf;
}
EXPORT_SYMBOL_GPL(get_dyn_qos_lvl);

u32 get_qos_lvl(struct task_struct *task)
{
	return max(get_dyn_qos_lvl(task), get_static_qos_lvl(task));
}
EXPORT_SYMBOL_GPL(get_qos_lvl);

u32 get_task_qos(struct task_struct *task)
{
	struct xr_qi_state *qi = xr_qi_task_state(task);
	u32 s, d;

	if (!qi)
		return 0;
	s = atomic_read(&qi->static_qos);
	if (!atomic_read(&qi->flag))
		return s;
	smp_rmb();
	d = atomic_read(&qi->dyn_qos);
	return (s & 0xf) < (d & 0xf) ? (d | (s & 0xf0)) : (s | (d & 0xf0));
}
EXPORT_SYMBOL_GPL(get_task_qos);

int get_task_prio(struct task_struct *task)
{
	struct xr_qi_state *qi = xr_qi_task_state(task);

	if (!qi)
		return 120;
	return min_t(int, qi->static_prio, qi->dyn_prio);
}
EXPORT_SYMBOL_GPL(get_task_prio);

bool is_qos_task(struct task_struct *task)
{
	if (!task)
		return false;
	return get_qos_lvl(task) > 5;
}
EXPORT_SYMBOL_GPL(is_qos_task);

bool is_qos_rt_task(struct task_struct *task)
{
	if (!task)
		return false;
	if (task->policy == SCHED_NORMAL || task->policy == SCHED_BATCH)
		return is_qos_task(task);
	return true;
}
EXPORT_SYMBOL_GPL(is_qos_rt_task);

u32 get_task_qos_lvl(struct task_struct *task)
{
	u32 lvl;

	if (!task)
		return 0;
	lvl = get_qos_lvl(task);
	return lvl > 6 ? 1 : (lvl == 6) << 1;
}
EXPORT_SYMBOL_GPL(get_task_qos_lvl);

int get_proc_static_qos_lvl(struct task_struct *task)
{
	struct xr_qi_state *qi;

	if (!task)
		return -EINVAL;
	qi = xr_qi_task_state(task->group_leader);
	if (!qi)
		return 0;
	return atomic_read(&qi->proc_static_qos) & 0xf;
}
EXPORT_SYMBOL_GPL(get_proc_static_qos_lvl);

static bool xr_qi_cred_valid(struct task_struct *task)
{
	kuid_t uid = current_uid();

	if (uid_eq(uid, GLOBAL_ROOT_UID) || __kuid_val(uid) == 1000)
		return true;
	if (!uid_valid(uid))
		return false;
	return uid_eq(uid, task_uid(task));
}

static int __xr_qi_set_task_qos(struct task_struct *task, u32 qos, u32 qos_lvl)
{
	struct qievent_struct event = {};
	struct xr_qi_state *qi, *gl_qi;
	struct task_struct *t;
	unsigned long flags;
	unsigned long act;
	u32 old, max_lvl;
	bool new_on, old_on;

	if (!xr_qi_cred_valid(task)) {
		pr_err("qi_set_task_qos: task=%s[%d] cred_valid failed\n",
		       task->comm, task->pid);
		return -EINVAL;
	}
	if (task->__state == TASK_DEAD) {
		pr_err("qi_set_task_qos: task=%s[%d] is DEAD\n",
		       task->comm, task->pid);
		return -EINVAL;
	}

	qi = xr_qi_get_alloc_state(task);
	if (!qi) {
		pr_err("qi_set_task_qos: failed to allocate qi for %s[%d]\n",
		       task->comm, task->pid);
		return -ENOMEM;
	}

	old = atomic_read(&qi->static_qos);
	if (old == qos)
		return 0;

	new_on = qos_lvl != 0;
	old_on = (old & 0xf) != 0;
	act = (new_on && !old_on) ? QIEVENT_QOS_SET : QIEVENT_QOS_RESTORE;
	if (new_on && old_on)
		act = QIEVENT_QOS_UNSET;

	spin_lock_irqsave(&qi->lock, flags);
	atomic_set(&qi->static_qos, qos);

	max_lvl = 0;
	gl_qi = xr_qi_task_state(task->group_leader);
	if (gl_qi && (atomic_read(&gl_qi->proc_static_qos) & 0xf) > qos_lvl) {
		for_each_thread(task, t) {
			u32 lvl = get_static_qos_lvl(t);

			if (lvl > max_lvl)
				max_lvl = lvl;
		}
	}
	gl_qi = xr_qi_get_alloc_state(task->group_leader);
	if (!gl_qi)
		pr_err("qi_set_task_qos: failed to allocate group leader qi\n");
	else
		atomic_set(&gl_qi->proc_static_qos, max(max_lvl, qos_lvl));

	event.to = task;
	event.from_qos.qos = qos;
	event.to_qos.qos = get_task_qos(task);
	event.prio = get_task_prio(task);
	event.vip_prio = qi->dyn_vip_prio;
	call_qievent_notifiers(act, &event);
	spin_unlock_irqrestore(&qi->lock, flags);
	return 0;
}

int kern_qi_set_qos(struct task_struct *task, u32 qos)
{
	u32 qos_lvl = qos & 0xf;
	int ret;

	if (!task)
		return -EINVAL;
	if (qos_lvl >= 11) {
		pr_err("qi_set_task_qos: task=%s[%d] invalid qos_lvl=%u\n",
		       task->comm, task->pid, qos_lvl);
		return -EINVAL;
	}
	get_task_struct(task);
	ret = __xr_qi_set_task_qos(task, qos, qos_lvl);
	put_task_struct(task);
	return ret;
}
EXPORT_SYMBOL_GPL(kern_qi_set_qos);

static void xr_qi_dup_task_struct(void *unused, struct task_struct *tsk,
				  struct task_struct *orig)
{
	if (!tsk)
		return;
	WRITE_ONCE(tsk->android_oem_data1[XR_QI_TASK_SLOT], 0);
}

static void xr_qi_free_task(void *unused, struct task_struct *p)
{
	struct xr_qi_state *qi;
	unsigned long flags;

	if (!p)
		return;
	spin_lock_irqsave(&xr_qi_alloc_lock, flags);
	qi = xr_qi_task_state(p);
	xr_qi_set_task_state(p, NULL);
	spin_unlock_irqrestore(&xr_qi_alloc_lock, flags);
	kfree(qi);
}

static int __init xr_qi_init(void)
{
	int ret;

	ret = register_trace_android_vh_dup_task_struct(xr_qi_dup_task_struct, NULL);
	if (ret)
		return ret;
	ret = register_trace_android_vh_free_task(xr_qi_free_task, NULL);
	if (ret) {
		unregister_trace_android_vh_dup_task_struct(xr_qi_dup_task_struct, NULL);
		return ret;
	}
	pr_info("HyperOS 4 QoS classification core initialized\n");
	return 0;
}

static void __exit xr_qi_exit(void)
{
	unregister_trace_android_vh_free_task(xr_qi_free_task, NULL);
	unregister_trace_android_vh_dup_task_struct(xr_qi_dup_task_struct, NULL);
}

module_init(xr_qi_init);
module_exit(xr_qi_exit);
MODULE_DESCRIPTION("Xiaomi HyperOS 4 xr_qi QoS classification core");
MODULE_LICENSE("GPL");
