/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Linux 6.12 compatibility for Samsung S2MU106/SM5451 sub-drivers.
 * power_supply_get_property()/set_property() reject Samsung extended
 * properties not listed in psy->desc->properties[]; Samsung's psy_do_property
 * invokes the driver ops directly.  Mirror that for the A73 S2MU106 drivers so
 * fuelgauge/charger/pmeter/usbpd cross-calls work unchanged.
 */
#ifndef A73_PSY_COMPAT_H
#define A73_PSY_COMPAT_H
#include <linux/power_supply.h>
static inline int a73_psy_get_property(struct power_supply *psy,
				       enum power_supply_property psp,
				       union power_supply_propval *val)
{
	if (!psy || !psy->desc || !psy->desc->get_property)
		return -EINVAL;
	return psy->desc->get_property(psy, psp, val);
}
static inline int a73_psy_set_property(struct power_supply *psy,
				       enum power_supply_property psp,
				       const union power_supply_propval *val)
{
	if (!psy || !psy->desc || !psy->desc->set_property)
		return -EINVAL;
	return psy->desc->set_property(psy, psp, val);
}
#define power_supply_get_property(psy, psp, val) a73_psy_get_property((psy), (psp), (val))
#define power_supply_set_property(psy, psp, val) a73_psy_set_property((psy), (psp), (val))
#endif
