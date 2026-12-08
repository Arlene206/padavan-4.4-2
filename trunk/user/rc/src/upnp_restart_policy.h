#ifndef RC_UPNP_RESTART_POLICY_H
#define RC_UPNP_RESTART_POLICY_H
#include <errno.h>
#include <stddef.h>
typedef int (*rc_upnp_stop_fn)(void);
typedef int (*rc_upnp_firewall_restart_fn)(void);
static inline int
rc_upnp_restart_run(rc_upnp_stop_fn stop,
                    rc_upnp_firewall_restart_fn restart_firewall)
{
    int stop_status;
    if (stop == NULL || restart_firewall == NULL)
        return EINVAL;
    stop_status = stop();
    if (stop_status != 0)
        return stop_status;
    return restart_firewall();
}

/* This callback runs under the lifecycle lock and must use a locked start. */
typedef int (*rc_upnp_start_fn)(void);
static inline int
rc_upnp_restart_after_firewall_locked(int firewall_status, int router_mode,
                                      rc_upnp_start_fn start_upnp_locked)
{
    if (router_mode != 0 && router_mode != 1)
        return EINVAL;
    if (firewall_status != 0)
        return firewall_status;
    if (router_mode == 0)
        return 0;
    if (start_upnp_locked == NULL)
        return EINVAL;
    return start_upnp_locked();
}
#endif /* RC_UPNP_RESTART_POLICY_H */
