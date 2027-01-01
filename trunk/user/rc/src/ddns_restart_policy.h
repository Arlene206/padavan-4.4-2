#ifndef RC_DDNS_RESTART_POLICY_H
#define RC_DDNS_RESTART_POLICY_H

#include <errno.h>
#include <stddef.h>

typedef int (*rc_ddns_start_fn)(int clear_cache);
typedef int (*rc_ddns_stop_fn)(void);
typedef int (*rc_ddns_read_mode_fn)(void *context, int *value);

/*
 * start_ddns() already owns the stop-before-start transaction. Avoid a
 * redundant stop here, and treat AP mode / a disabled DDNS client as a stop
 * request instead of attempting to start the WAN DDNS client.
 */
static inline int
rc_ddns_restart_run(int ap_mode, int ddns_enabled,
                    rc_ddns_start_fn start, rc_ddns_stop_fn stop)
{
    if (start == NULL || stop == NULL ||
        (ap_mode != 0 && ap_mode != 1) ||
        (ddns_enabled != 0 && ddns_enabled != 1))
        return EINVAL;

    if (ap_mode || !ddns_enabled)
        return stop();

    return start(1);
}

/*
 * Read both selectors and perform the chosen operation in the caller's
 * lifecycle transaction. A failed/invalid selector must have no side effects.
 */
static inline int
rc_ddns_restart_checked(rc_ddns_read_mode_fn read_ap_mode,
                        rc_ddns_read_mode_fn read_enabled,
                        rc_ddns_start_fn start, rc_ddns_stop_fn stop,
                        void *context)
{
    int ap_mode, ddns_enabled;
    int status;

    if (read_ap_mode == NULL || read_enabled == NULL ||
        start == NULL || stop == NULL)
        return EINVAL;

    status = read_ap_mode(context, &ap_mode);
    if (status != 0)
        return status;
    if (ap_mode != 0 && ap_mode != 1)
        return EINVAL;
    if (ap_mode)
        return stop();

    status = read_enabled(context, &ddns_enabled);
    if (status != 0)
        return status;

    return rc_ddns_restart_run(ap_mode, ddns_enabled, start, stop);
}

#endif /* RC_DDNS_RESTART_POLICY_H */
