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

#endif /* WIRELESS_RESTART_POLICY_H */
