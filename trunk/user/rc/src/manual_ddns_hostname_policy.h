#ifndef RC_MANUAL_DDNS_HOSTNAME_POLICY_H
#define RC_MANUAL_DDNS_HOSTNAME_POLICY_H

#include <errno.h>

typedef int (*rc_manual_ddns_nvram_set_fn)(const char *name,
                                           const char *value);

/*
 * Publish the result consumed by the GUI after it requests a manual
 * hostname check. Propagate NVRAM I/O failure so PID 1 keeps the operation
 * visible as failed instead of silently reporting an unsupported provider.
 */
static inline int
rc_manual_ddns_publish_unsupported(rc_manual_ddns_nvram_set_fn set_value)
{
    if (!set_value)
        return EINVAL;

    return set_value("ddns_return_code", "inadyn_unsupport");
}

#endif /* RC_MANUAL_DDNS_HOSTNAME_POLICY_H */
