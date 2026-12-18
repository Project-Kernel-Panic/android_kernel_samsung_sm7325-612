ccflags-y += -I$(src)/battery/common -I$(src)/battery/charger/sm5714_charger \
	-I$(src)/battery/fuelgauge/sm5714_fuelgauge
ifeq ($(CONFIG_SEC_A73XQ_PROJECT),y)
ccflags-y += -I$(src)/include-a73 \
	-I$(src)/battery/charger/s2mu106_charger \
	-I$(src)/battery/fuelgauge/s2mu106_fuelgauge -I$(src)/battery/charger/sm5451_charger \
	-I$(src)/muic/slsi/s2mu106 -I$(src)/usb/typec/slsi/common -I$(src)/usb/typec/slsi/s2mu106
endif

obj-$(CONFIG_SEC_CORE) += sec_core.o

obj-$(CONFIG_SB_CORE) += sb-core.o
sb-core-y := battery/core/sb_core.o battery/core/sb_pqueue.o battery/core/sb_notify.o \
	battery/core/sb_sysfs.o battery/core/sb_vote.o

ifeq ($(CONFIG_SEC_A73XQ_PROJECT),y)
obj-$(CONFIG_MUIC_NOTIFIER) += common_muic_a73xq.o
common_muic_a73xq-y := muic/common/a73xq/muic_core.o muic/common/a73xq/muic_notifier.o \
	muic/common/a73xq/muic_param.o muic/common/a73xq/muic_sysfs.o
obj-$(CONFIG_MUIC_NOTIFIER) += muic/common/a73xq/muic_manager.o
else
obj-$(CONFIG_MUIC_NOTIFIER) += common_muic.o
common_muic-y := muic/common/muic-core.o muic/common/muic_notifier.o muic/common/muic_param.o
endif

obj-$(CONFIG_MFD_SM5714) += mfd_sm5714.o
mfd_sm5714-y := mfd/sm/sm5714/sm5714_core.o mfd/sm/sm5714/sm5714-irq.o

obj-$(CONFIG_FUELGAUGE_SM5714) += sm5714_fuelgauge.o
sm5714_fuelgauge-y := battery/fuelgauge/sm5714_fuelgauge/sm5714_fuelgauge.o

obj-$(CONFIG_CHARGER_SM5714) += sm5714-charger.o
sm5714-charger-y := battery/charger/sm5714_charger/sm5714_charger.o \
	battery/charger/sm5714_charger/sm5714_charger_oper.o

obj-$(CONFIG_SEC_PD) += battery/common/sec_pd.o

obj-$(CONFIG_MUIC_SM5714) += muic_sm5714.o
muic_sm5714-y := muic/sm/sm5714/sm5714-muic.o muic/sm/sm5714/sm5714-muic-afc.o
muic_sm5714-$(CONFIG_MUIC_SUPPORT_PDIC) += muic/sm/sm5714/sm5714-muic-pdic.o

obj-$(CONFIG_BATTERY_SAMSUNG) += sec-battery.o
sec-battery-y := battery/common/sec_charging_modprobe.o battery/common/sec_battery.o \
	battery/common/sec_battery_vote.o battery/common/sec_battery_thermal.o \
	battery/common/sec_battery_sysfs.o battery/common/sec_battery_dt.o \
	battery/common/sec_battery_ttf.o battery/common/sec_adc.o battery/common/sec_cisd.o \
	battery/common/sb_full_soc.o battery/common/sec_step_charging.o \
	battery/common/sb_oneui_attrs.o

obj-$(CONFIG_SWITCH) += switch/switch_class.o
obj-$(CONFIG_VBUS_NOTIFIER) += vbus_notifier/vbus_notifier.o

obj-$(CONFIG_PDIC_NOTIFIER) += pdic_notifier_module.o
pdic_notifier_module-y := usb/typec/common/pdic_notifier.o usb/typec/common/pdic_sysfs.o \
	usb/typec/common/pdic_core.o usb/typec/common/pdic_misc.o usb/typec/common/pdic_param.o

obj-$(CONFIG_USB_TYPEC_MANAGER_NOTIFIER) += usb_typec_manager.o
usb_typec_manager-y := usb/typec/manager/usb_typec_manager_notifier.o \
	usb/typec/manager/usb_typec_manager_hwparam.o

obj-$(CONFIG_IF_CB_MANAGER) += usb/typec/manager/if_cb_manager.o

obj-$(CONFIG_PDIC_SM5714) += pdic_sm5714.o
pdic_sm5714-y := usb/typec/sm/sm5714/sm5714_typec.o usb/typec/sm/sm5714/sm5714_policy.o \
	usb/typec/sm/sm5714/sm5714_pd.o

obj-$(CONFIG_USB_NOTIFY_LAYER) += usb_notify_layer.o
usb_notify_layer-y := usb/notify/usb_notify.o usb/notify/usb_notify_sysfs.o \
	usb/notify/dock_notify.o usb/notify/host_notify_class.o \
	usb/notify/external_notify.o usb/notify/usblog_proc_notify.o

obj-$(CONFIG_USB_NOTIFIER) += usb/notify/usb_notifier.o

obj-$(CONFIG_DIRECT_CHARGING) += sec-direct-charger.o
sec-direct-charger-y := battery/common/sb_pass_through.o battery/common/sec_direct_charger.o

obj-$(CONFIG_CHARGER_PCA9468) += battery/charger/pca9468_charger/pca9468_charger.o

obj-$(CONFIG_REGULATOR_S2MPB03) += regulator/s2mpb03/s2mpb03.o
obj-$(CONFIG_LEDS_SM5714) += leds54/leds-sm5714-fled.o
obj-$(CONFIG_SEC_THERMISTOR) += sec_thermistor/sec_thermistor.o
obj-$(CONFIG_DRV_SAMSUNG) += glue/sm7325_usb_glue.o

# A73xq S2MU106 / SM5451 power stack (built only when selected by board config)
obj-$(CONFIG_MFD_S2MU106) += mfd_s2mu106.o
mfd_s2mu106-y := mfd/slsi/s2mu106/s2mu106_core.o mfd/slsi/s2mu106/s2mu106_irq.o

obj-$(CONFIG_CHARGER_S2MU106) += s2mu106-charger.o
s2mu106-charger-y := battery/charger/s2mu106_charger/s2mu106_charger.o

obj-$(CONFIG_PM_S2MU106) += s2mu106-pmeter.o
s2mu106-pmeter-y := battery/charger/s2mu106_charger/s2mu106_pmeter.o

obj-$(CONFIG_FUELGAUGE_S2MU106) += s2mu106-fuelgauge.o
s2mu106-fuelgauge-y := battery/fuelgauge/s2mu106_fuelgauge/s2mu106_fuelgauge.o

obj-$(CONFIG_CHARGER_SM5451) += sm5451-charger.o
sm5451-charger-y := battery/charger/sm5451_charger/sm5451_charger.o \
	battery/charger/sm5451_charger/sm5451_direct_charger.o

obj-$(CONFIG_MUIC_S2MU106) += muic-s2mu106.o
muic-s2mu106-y := muic/slsi/s2mu106/s2mu106-muic.o muic/slsi/s2mu106/s2mu106-muic-afc.o

obj-$(CONFIG_PDIC_SLSI_NON_MCU) += s2m-pdic-notifier.o
s2m-pdic-notifier-y := usb/typec/slsi/common/s2m_pdic_notifier.o \
	usb/typec/slsi/common/usbpd.o usb/typec/slsi/common/usbpd_cc.o \
	usb/typec/slsi/common/usbpd_policy.o usb/typec/slsi/common/usbpd_manager.o

obj-$(CONFIG_PDIC_S2MU106) += s2mu106-usbpd.o
s2mu106-usbpd-y := usb/typec/slsi/s2mu106/s2mu106-usbpd.o


CFLAGS_battery/charger/s2mu106_charger/s2mu106_pmeter.o += -include $(src)/include-a73/a73_psy_compat.h
CFLAGS_battery/fuelgauge/s2mu106_fuelgauge/s2mu106_fuelgauge.o += -include $(src)/include-a73/a73_psy_compat.h
CFLAGS_battery/charger/s2mu106_charger/s2mu106_charger.o += -include $(src)/include-a73/a73_psy_compat.h
CFLAGS_usb/typec/slsi/s2mu106/s2mu106-usbpd.o += -include $(src)/include-a73/a73_psy_compat.h
obj-$(CONFIG_LEDS_S2MU106_FLASH) += leds54/leds-s2mu106.o
CFLAGS_leds54/leds-s2mu106.o += -include $(src)/include-a73/a73_psy_compat.h
