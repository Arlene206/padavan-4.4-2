#ifndef WIRELESS_RESTART_POLICY_H
#define WIRELESS_RESTART_POLICY_H

#include <errno.h>

/*
 * Prepare a replacement radio configuration before any running radio
 * services are stopped. Preserve the generator's status convention:
 * negative values are failures, while non-negative values retain their
 * existing caller semantics.
 */
typedef int (*wireless_restart_config_generator)(int disable_autoscan);

static inline int
wireless_restart_preflight(int need_reload_conf,
                           wireless_restart_config_generator generate_config)
{
    if (!need_reload_conf)
        return 0;

    if (!generate_config)
        return -EINVAL;

    return generate_config(0);
}

/*
 * Publish the driver reload marker after the old radio services have stopped
 * but before new interfaces are started. If NVRAM publication fails, keep
 * starting the radio to avoid leaving it down, while retaining an error in
 * the restart result so the notification reports the incomplete transaction.
 */
typedef int (*wireless_restart_marker_writer)(const char *name, int value);

static inline int
wireless_restart_publish_marker(int need_reload_conf, const char *marker_name,
                                wireless_restart_marker_writer write_marker)
{
    if (!need_reload_conf)
        return 0;

    if (!marker_name || !marker_name[0] || !write_marker)
        return -EINVAL;

    return write_marker(marker_name, 1);
}

/*
 * Determine whether a wireless restart interrupted the selected AP-client WAN.
 * A DBDC configuration reload restarts both bands even when only one band's
 * notification initiated it. Unknown WISP identities never trigger a guess.
 */
static inline int
wireless_restart_apcli_wan_reconnect_required(int primary_is_5g,
                                               int primary_radio_on,
                                               int wisp_band,
                                               int peer_restarted,
                                               int peer_radio_on)
{
    int peer_is_5g;

    if ((primary_is_5g != 0 && primary_is_5g != 1) ||
        (wisp_band != 0 && wisp_band != 1))
        return 0;

    peer_is_5g = primary_is_5g ? 0 : 1;
    if (!!primary_radio_on && wisp_band == primary_is_5g)
        return 1;

    return !!peer_restarted && !!peer_radio_on &&
           wisp_band == peer_is_5g;
}

#endif /* WIRELESS_RESTART_POLICY_H */
