obj-$(CONFIG_SAMSUNG_NFC) += nfc_sec.o
ifeq ($(CONFIG_SEC_A73XQ_PROJECT),y)
nfc_sec-y := pn547.o cold_reset.o nfc_logger/nfc_logger.o
else
nfc_sec-y := sec_nfc.o nfc_logger/nfc_logger.o
endif
