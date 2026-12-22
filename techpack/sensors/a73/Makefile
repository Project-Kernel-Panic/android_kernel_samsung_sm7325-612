# SPDX-License-Identifier: GPL-2.0-only
# Galaxy A73xq (SM-A736B) Samsung adsp_factory sensors (6.12 port)
obj-$(CONFIG_SENSORS_A73_ADSP_FACTORY) += adsp_factory_dlkm.o
adsp_factory_dlkm-objs := main.o sensors_core.o adsp_factory.o ssc_core.o \
	icm4x6xx_accel.o icm4x6xx_gyro.o ak09918_mag.o stk3a9x_prox.o stk3a9x_light.o sx938x.o

ccflags-y += -I$(src) -I$(src)/include -I$(srctree)/techpack/vibrator/include \
	-I$(srctree)/techpack/audio/include -I$(srctree)/techpack/audio/include/uapi
ccflags-y += -DCONFIG_ADSP_FACTORY -DCONFIG_VBUS_NOTIFIER -DCONFIG_SEC_A73XQ_PROJECT \
	-DCONFIG_ICM4X6XX_FACTORY -DCONFIG_AK09918_FACTORY -DCONFIG_STK3A9X_FACTORY \
	-DCONFIG_SUPPORT_LIGHT_CALIBRATION -DCONFIG_SUPPORT_PROX_CALIBRATION \
	-DCONFIG_SUPPORT_BHL_COMPENSATION_FOR_LIGHT_SENSOR \
	-DCONFIG_SUPPORT_LIGHT_LCD_VERSION_DUALIZAION \
	-DCONFIG_SUPPORT_UNDER_PANEL_WITH_LIGHT_SENSOR \
	-DCONFIG_SEC_VIB_NOTIFIER
ccflags-y += -include $(src)/compat612.h
ccflags-y += -Wno-error -Wno-unused-function -Wno-missing-prototypes -Wno-unused-variable -Wno-format
CFLAGS_sensors_core.o += -DA52_OBJ=sensors_core
CFLAGS_adsp_factory.o += -DA52_OBJ=adsp_factory
CFLAGS_ssc_core.o += -DA52_OBJ=ssc_core
CFLAGS_icm4x6xx_accel.o += -DA52_OBJ=icm4x6xx_accel
CFLAGS_icm4x6xx_gyro.o += -DA52_OBJ=icm4x6xx_gyro
CFLAGS_ak09918_mag.o += -DA52_OBJ=ak09918_mag
CFLAGS_stk3a9x_prox.o += -DA52_OBJ=stk3a9x_prox
CFLAGS_stk3a9x_light.o += -DA52_OBJ=stk3a9x_light
CFLAGS_sx938x.o += -DA52_OBJ=sx938x
