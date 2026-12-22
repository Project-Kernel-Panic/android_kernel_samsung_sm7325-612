# SPDX-License-Identifier: GPL-2.0-only
# Galaxy M52xq (SM-M526B) Samsung adsp_factory sensors (LSM6DSL/AK09918/STK3A9X)
obj-$(CONFIG_SENSORS_M52_ADSP_FACTORY) += adsp_factory_module.o
adsp_factory_module-y := adsp_factory.o ssc_core.o lsm6dsl_accel.o lsm6dsl_gyro.o \
	ak09918_mag.o stk3a9x_prox.o stk3a9x_light.o

ccflags-y += -I$(src) -I$(src)/include -I$(srctree)/techpack/audio/include \
	-I$(srctree)/techpack/audio/include/uapi
ccflags-y += -DCONFIG_ADSP_FACTORY -DCONFIG_SEC_M52XQ_PROJECT \
	-DCONFIG_LSM6DSL_FACTORY -DCONFIG_AK09918_FACTORY -DCONFIG_STK3A9X_FACTORY \
	-DCONFIG_SUPPORT_LIGHT_CALIBRATION -DCONFIG_SUPPORT_PROX_CALIBRATION \
	-DCONFIG_SUPPORT_BHL_COMPENSATION_FOR_LIGHT_SENSOR \
	-DCONFIG_SUPPORT_LIGHT_LCD_VERSION_DUALIZAION \
	-DCONFIG_SUPPORT_UNDER_PANEL_WITH_LIGHT_SENSOR \
	-DCONFIG_SUPPORT_BRIGHT_SYSFS_COMPENSATION_LUX
ccflags-y += -include $(src)/compat612.h
ccflags-y += -Wno-error -Wno-unused-function -Wno-missing-prototypes -Wno-unused-variable -Wno-format
