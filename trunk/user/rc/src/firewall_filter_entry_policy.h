#ifndef PADAVAN_FIREWALL_FILTER_ENTRY_POLICY_H
#define PADAVAN_FIREWALL_FILTER_ENTRY_POLICY_H

/*
 * Small shared validators used by both firewall rule builders and the
 * cross-table NVRAM snapshot. Keep this dependency narrow so the snapshot
 * host test does not pull in unrelated static filter helpers.
 */

/* The URL filter page allows at most 128 keyword entries. */
static inline int
firewall_url_entry_count_is_safe(int count)
{
    return count >= 0 && count <= 128;
}

/* The MAC filter WebUI exposes Disabled, whitelist and blacklist modes. */
static inline int
firewall_mac_filter_mode_is_safe(int mode)
{
    return mode >= 0 && mode <= 2;
}

/* The MAC filter page permits at most 64 stored client entries. */
static inline int
firewall_mac_filter_entry_count_is_safe(int count)
{
    return count >= 0 && count <= 64;
}

#endif
