# SPDX-License-Identifier: GPL-2.0
# Qualcomm's DT headers come before ACK's, as in Qualcomm's own DT build
DTC_INCLUDE := $(srctree)/arch/arm64/boot/dts/vendor/include $(DTC_INCLUDE)
# The audio nodes use the audio drivers' own binding numbers
DTC_INCLUDE += $(srctree)/techpack/audio/include
# The camera nodes use the camera driver's own binding numbers
DTC_INCLUDE += $(srctree)/techpack/camera $(srctree)/techpack/camera/compat

DTC_FLAGS_sm7325-samsung-a52sxq := -@
DTC_FLAGS_sm7325-samsung-a52sxq-overlay := -p 65536
sm7325-samsung-a52sxq-effective-dtbs := sm7325-samsung-a52sxq.dtb sm7325-samsung-a52sxq-overlay.dtbo
dtb-$(CONFIG_ARCH_YUPIK) += sm7325-samsung-a52sxq.dtb sm7325-samsung-a52sxq-overlay.dtbo sm7325-samsung-a52sxq-effective.dtb

DTC_FLAGS_sm7325-samsung-m52xq := -@
DTC_FLAGS_sm7325-samsung-m52xq-overlay := -p 65536
sm7325-samsung-m52xq-effective-dtbs := sm7325-samsung-m52xq.dtb sm7325-samsung-m52xq-overlay.dtbo
dtb-$(CONFIG_ARCH_YUPIK) += sm7325-samsung-m52xq.dtb sm7325-samsung-m52xq-overlay.dtbo sm7325-samsung-m52xq-effective.dtb

DTC_FLAGS_sm7325-samsung-a73xq := -@
DTC_FLAGS_sm7325-samsung-a73xq-overlay := -p 65536
sm7325-samsung-a73xq-effective-dtbs := sm7325-samsung-a73xq.dtb sm7325-samsung-a73xq-overlay.dtbo
dtb-$(CONFIG_ARCH_YUPIK) += sm7325-samsung-a73xq.dtb sm7325-samsung-a73xq-overlay.dtbo sm7325-samsung-a73xq-effective.dtb
