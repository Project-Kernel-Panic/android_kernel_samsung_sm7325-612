# SPDX-License-Identifier: GPL-2.0-only
# Galaxy A52sxq (SM-A528B/N) Samsung adsp_factory sensors (6.12 port)
obj-$(CONFIG_SENSORS_A52_ADSP_FACTORY) += a52sxq_adsp_factory.o
a52sxq_adsp_factory-objs := main.o sensors_core.o adsp_factory.o ssc_core.o \
	lsm6dso_accel.o lsm6dso_gyro.o ak09918_mag.o stk31610_light.o

ccflags-y += -I$(src) -I$(src)/include -I$(srctree)/techpack/vibrator/include \
	-I$(srctree)/techpack/audio/include -I$(srctree)/techpack/audio/include/uapi
ccflags-y += -DCONFIG_ADSP_FACTORY -DCONFIG_SEC_A52SXQ_PROJECT \
	-DCONFIG_LSM6DSO_FACTORY -DCONFIG_AK09918_FACTORY -DCONFIG_STK31610_FACTORY
ccflags-y += -include $(src)/compat612.h
ccflags-y += -Wno-error -Wno-unused-function -Wno-missing-prototypes -Wno-unused-variable -Wno-format
CFLAGS_sensors_core.o += -DA52_OBJ=sensors_core
CFLAGS_adsp_factory.o += -DA52_OBJ=adsp_factory
CFLAGS_ssc_core.o += -DA52_OBJ=ssc_core
CFLAGS_lsm6dso_accel.o += -DA52_OBJ=lsm6dso_accel
CFLAGS_lsm6dso_gyro.o += -DA52_OBJ=lsm6dso_gyro
CFLAGS_ak09918_mag.o += -DA52_OBJ=ak09918_mag
CFLAGS_stk31610_light.o += -DA52_OBJ=stk31610_light
