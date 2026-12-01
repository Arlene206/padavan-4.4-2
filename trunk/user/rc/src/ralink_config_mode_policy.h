#ifndef RALINK_CONFIG_MODE_POLICY_H
#define RALINK_CONFIG_MODE_POLICY_H

#include <errno.h>

/*
 * The RT3352 MII iNIC config needs VLAN entries only in router mode.
 * An unknown router mode must not be treated as AP mode: callers must
 * preserve the currently published config and propagate the read error.
 */
static inline int
ralink_config_mii_vlan_enabled_status(int mode_status, int is_ap_mode,
                                      int *vlan_enabled)
{
    if (!vlan_enabled)
        return EINVAL;

    *vlan_enabled = 0;
    if (mode_status != 0)
        return mode_status;

    *vlan_enabled = !is_ap_mode;
    return 0;
}

#endif /* RALINK_CONFIG_MODE_POLICY_H */
