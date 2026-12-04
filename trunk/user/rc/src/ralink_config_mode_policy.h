#ifndef RALINK_CONFIG_MODE_POLICY_H
#define RALINK_CONFIG_MODE_POLICY_H

#include <errno.h>

#include <string.h>

/*
 * Infer the WEP key encoding only from a successful NVRAM read. An absent
 * optional key or an unrecognized legacy length preserves the existing
 * key_type; a backend error must not publish a config based on stale state.
 */
static inline int
ralink_config_wep_key_type_resolve(int read_result, int read_errno,
                                   const char *key_value,
                                   int *should_update, int *key_type)
{
    if (!should_update || !key_type)
        return EINVAL;

    *should_update = 0;
    *key_type = 0;
    if (read_result < 0)
        return read_errno > 0 ? read_errno : EIO;
    if (read_result > 1 || (read_result == 1 && !key_value))
        return EIO;
    if (read_result == 0)
        return 0;

    switch (strlen(key_value)) {
    case 5:
    case 13:
        *key_type = 1;
        *should_update = 1;
        break;
    case 10:
    case 26:
        *key_type = 0;
        *should_update = 1;
        break;
    default:
        break;
    }
    return 0;
}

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
