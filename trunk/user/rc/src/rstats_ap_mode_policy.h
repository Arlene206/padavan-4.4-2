#ifndef RSTATS_AP_MODE_POLICY_H
#define RSTATS_AP_MODE_POLICY_H

#include <errno.h>

/*
 * The network-interface map depends on router/AP mode. Keep the last value
 * for diagnostics, but mark it unusable whenever the checked NVRAM refresh
 * fails so callers skip the whole sample instead of using a stale mode.
 */
static inline int
rstats_ap_mode_cache_update(int read_status, int ap_mode_value,
                            int *cached_ap_mode, int *cache_valid)
{
    if (!cached_ap_mode || !cache_valid)
        return EINVAL;
    if (read_status != 0) {
        *cache_valid = 0;
        return read_status > 0 ? read_status : EIO;
    }
    if (ap_mode_value != 0 && ap_mode_value != 1) {
        *cache_valid = 0;
        return EINVAL;
    }

    *cached_ap_mode = ap_mode_value;
    *cache_valid = 1;
    return 0;
}

#endif /* RSTATS_AP_MODE_POLICY_H */
