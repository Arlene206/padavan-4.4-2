#ifndef WAN_BUTTON_TOGGLE_POLICY_H
#define WAN_BUTTON_TOGGLE_POLICY_H

#include <errno.h>

/*
 * A missing optional WAN interface has the legacy "down" meaning for the
 * button action. Other probe failures are UNKNOWN and must not start or stop
 * WAN services based on an unverified state.
 */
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

#endif /* WAN_BUTTON_TOGGLE_POLICY_H */
