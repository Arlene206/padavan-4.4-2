#ifndef PADAVAN_FIREWALL_VTS_LPORT_POLICY_H
#define PADAVAN_FIREWALL_VTS_LPORT_POLICY_H

#include <errno.h>

/*
 * Distinguish an absent/empty optional virtual-server translation port from
 * an NVRAM read failure. A failed read must not silently fall back to the
 * external port and publish a different DNAT/accept mapping.
 */
static inline int
firewall_vts_lport_read_status(int read_status, int present,
                               const char *value, int *has_translation)
{
    if (!has_translation)
        return EINVAL;

    if (read_status != 0)
        return read_status > 0 ? read_status : EIO;

    if (present != 0 && present != 1)
        return EINVAL;

    if (present && !value)
        return EIO;

    *has_translation = present && value[0] != '\0';
    return 0;
}

/*
 * Virtual-server rule converters return NULL both for unreadable NVRAM and
 * for an invalid optional source range. Preserve the latter's legacy skip,
 * but never publish a partial ruleset when the checked read itself failed.
 */
static inline int
firewall_vts_required_read_status(int value_available, int saved_errno)
{
    if (value_available)
        return 0;
    return saved_errno > 0 ? saved_errno : EIO;
}

static inline int
firewall_vts_optional_parse_read_status(int value_available, int saved_errno)
{
    if (value_available || saved_errno == 0)
        return 0;
    return saved_errno > 0 ? saved_errno : EIO;
}

#endif /* PADAVAN_FIREWALL_VTS_LPORT_POLICY_H */
