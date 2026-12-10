#ifndef VPN_AP_MODE_POLICY_H
#define VPN_AP_MODE_POLICY_H

#include <errno.h>

/*
 * VPN client/server are router-only services. A failed checked NVRAM read
 * must be reported to the caller, not treated as the legacy AP fallback:
 * that would silently acknowledge startup/restart without performing it.
 */
static inline int
vpn_ap_mode_router_service_status(int read_status, int is_ap_mode,
                                  int *should_run)
{
    if (!should_run)
        return EINVAL;

    *should_run = 0;
    if (read_status != 0)
        return read_status > 0 ? read_status : EIO;
    if (is_ap_mode != 0 && is_ap_mode != 1)
        return EINVAL;

    *should_run = (is_ap_mode == 0);
    return 0;
}

#endif /* VPN_AP_MODE_POLICY_H */
