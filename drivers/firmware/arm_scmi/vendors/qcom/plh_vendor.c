// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020, The Linux Foundation. All rights reserved.
 *
 * Qualcomm CPUCP SCMI PLH (perf lock) vendor protocol (0x81), adapted for the
 * Linux 6.12 vendor protocol registration API.
 */

#include <linux/module.h>
#include <linux/scmi_protocol.h>

#include "../../protocols.h"

#define SCMI_PROTOCOL_QCOM_PLH			0x81
#define SCMI_PROTOCOL_SUPPORTED_VERSION		0x10000

static int scmi_qcom_plh_protocol_init(const struct scmi_protocol_handle *ph)
{
	u32 version;
	int ret;

	ret = ph->xops->version_get(ph, &version);
	if (ret)
		return ret;

	dev_info(ph->dev, "Qualcomm CPUCP PLH protocol version %d.%d\n",
		 PROTOCOL_REV_MAJOR(version), PROTOCOL_REV_MINOR(version));

	return ph->set_priv(ph, NULL, version);
}

static const struct scmi_protocol scmi_qcom_plh = {
	.id = SCMI_PROTOCOL_QCOM_PLH,
	.owner = THIS_MODULE,
	.instance_init = &scmi_qcom_plh_protocol_init,
	.supported_version = SCMI_PROTOCOL_SUPPORTED_VERSION,
	.vendor_id = "Qualcomm",
	.sub_vendor_id = "CPUCP",
};
module_scmi_protocol(scmi_qcom_plh);

MODULE_DESCRIPTION("Qualcomm CPUCP SCMI PLH Vendor Protocol");
MODULE_LICENSE("GPL");
