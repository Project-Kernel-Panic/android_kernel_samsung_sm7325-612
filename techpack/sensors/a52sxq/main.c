// SPDX-License-Identifier: GPL-2.0
/*
 * a52sxq 6.12: Samsung's adsp_factory (netlink protocol 23 for factory_ssc /
 * the sensor HAL, /sys/class/sensors) built for Galaxy A52s 5G (LSM6DSO
 * accel/gyro, AK09918 mag, STK31610 light).
 */
#include <linux/module.h>
#include <linux/init.h>
#include <linux/printk.h>

#define A52_OBJS(X) X(sensors_core) X(adsp_factory) X(ssc_core) \
	X(lsm6dso_accel) X(lsm6dso_gyro) X(ak09918_mag) X(stk31610_light)
#define DECL(n) int a52_init_##n(void);
A52_OBJS(DECL)

static int __init a52sxq_adsp_factory_init(void)
{
	int ret;

	ret = a52_init_sensors_core();
	if (ret) {
		pr_err("adsp_factory: sensors_core init %d\n", ret);
		return ret;
	}
	ret = a52_init_adsp_factory();
	if (ret) {
		pr_err("adsp_factory: netlink init %d, sensor files not registered\n", ret);
		return 0;
	}
#define CALL(n) do { int r = a52_init_##n(); if (r) pr_err("adsp_factory: " #n " init %d\n", r); } while (0);
	CALL(ssc_core) CALL(lsm6dso_accel) CALL(lsm6dso_gyro) CALL(ak09918_mag) CALL(stk31610_light)
	pr_info("adsp_factory: a52sxq 6.12 port loaded (netlink 23, class sensors, lsm6dso/ak09918/stk31610)\n");
	return 0;
}
late_initcall(a52sxq_adsp_factory_init);
MODULE_DESCRIPTION("Samsung adsp_factory for a52sxq on 6.12");
MODULE_LICENSE("GPL");
MODULE_IMPORT_NS(VFS_internal_I_am_really_a_filesystem_and_am_NOT_a_driver);
