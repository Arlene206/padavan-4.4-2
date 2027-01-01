#ifndef WAN_BUTTON_TOGGLE_POLICY_H
#define WAN_BUTTON_TOGGLE_POLICY_H

#include <errno.h>

/*
 * A missing optional WAN interface has the legacy "down" meaning for the
 * button action. Other probe failures are UNKNOWN and must not start or stop
 * WAN services based on an unverified state.
 */
/*
 * WAN buttons are router-only. Unknown or malformed router/AP mode must
 * suppress the action, while preserving the checked NVRAM error for logs.
 */
static inline int
wan_button_router_action_status(int read_status, int is_ap_mode,
                                int *allowed)
{
        if (allowed == NULL)
                return EINVAL;

        *allowed = 0;
        if (read_status != 0)
                return read_status > 0 ? read_status : EIO;
        if (is_ap_mode != 0 && is_ap_mode != 1)
                return EINVAL;

        *allowed = (is_ap_mode == 0);
        return 0;
}

static inline int
wan_button_toggle_decide(int probe_status, int interface_is_up,
                         int *disconnect)
{
        if (disconnect == NULL)
                return EINVAL;

        *disconnect = 0;
        if (probe_status == 0) {
                *disconnect = !!interface_is_up;
                return 0;
        }

        if (probe_status == ENODEV || probe_status == ENXIO)
                return 0;

        return probe_status > 0 ? probe_status : EIO;
}

/*
 * Keep a checked NVRAM read failure separate from an absent optional
 * interface. ENODEV/ENXIO from the interface probe means "down"; the same
 * errno from the NVRAM backend must not authorize a WAN reconnect.
 */
static inline int
wan_button_toggle_decide_checked_interface(int ifname_read_status,
                                           const char *ifname,
                                           int interface_probe_status,
                                           int interface_is_up,
                                           int *disconnect)
{
        if (disconnect == NULL)
                return EINVAL;
        *disconnect = 0;

        if (ifname_read_status != 0)
                return ifname_read_status > 0 ? ifname_read_status : EIO;
        if (ifname == NULL)
                return EINVAL;
        if (ifname[0] == '\0')
                return wan_button_toggle_decide(ENODEV, 0, disconnect);

        return wan_button_toggle_decide(interface_probe_status,
                                        interface_is_up, disconnect);
}

#endif /* WAN_BUTTON_TOGGLE_POLICY_H */
