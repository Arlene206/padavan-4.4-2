#ifndef RC_UPNP_RESTART_POLICY_H
#define RC_UPNP_RESTART_POLICY_H
#include <errno.h>
#include <stddef.h>
typedef int (*rc_upnp_stop_fn)(void);

/*
 * A mode read failure is not proof that the router firewall is active.
 * Return the original status but leave router_mode=0 so callers can contain
 * WAN-facing UPnP before a process-inventory preflight can abort.
 */
static inline int
rc_upnp_firewall_restart_router_mode_status(int mode_read_status,
                                             int is_ap_mode,
                                             int *router_mode)
{
    if (router_mode == NULL)
        return EINVAL;
    *router_mode = 0;
    if (mode_read_status != 0)
        return mode_read_status;
    *router_mode = is_ap_mode ? 0 : 1;
    return 0;
}

/*
 * The firewall rules helper reports router_mode=0 both for AP mode and when
 * mode cannot be verified. In either case, a live WAN-facing UPnP daemon must
 * be stopped while its lifecycle lock is held.
 */
static inline int
rc_upnp_firewall_restart_stop_if_not_router_mode(int router_mode,
                                                  rc_upnp_stop_fn stop_upnp_locked)
{
    if (router_mode != 0 && router_mode != 1)
        return EINVAL;
    if (router_mode == 1)
        return 0;
    if (stop_upnp_locked == NULL)
        return EINVAL;
    return stop_upnp_locked();
}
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

/* Preflight must succeed before any destructive stop/restart callback runs. */
typedef int (*rc_upnp_preflight_fn)(void);
static inline int
rc_upnp_restart_run_with_preflight(rc_upnp_preflight_fn preflight,
                                   rc_upnp_stop_fn stop,
                                   rc_upnp_firewall_restart_fn restart_firewall)
{
    int status;
    if (preflight == NULL || stop == NULL || restart_firewall == NULL)
        return EINVAL;
    status = preflight();
    if (status != 0)
        return status;
    return rc_upnp_restart_run(stop, restart_firewall);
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
