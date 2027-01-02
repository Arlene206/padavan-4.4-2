#ifndef PADAVAN_FIREWALL_FILTER_SHARED_SNAPSHOT_POLICY_H
#define PADAVAN_FIREWALL_FILTER_SHARED_SNAPSHOT_POLICY_H

#include <errno.h>
#include <string.h>

#include "firewall_filter_entry_policy.h"
#include "firewall_nvram_match_policy.h"
#include "wan_nvram_status_policy.h"

struct firewall_filter_shared_snapshot {
    int url_enabled;
    int url_inverse;
    int url_entry_count;
    int mac_filter_mode;
    int mac_filter_drop;
    int mac_filter_entry_count;
    int ping_enabled;
    int upnp_enabled;
    int multicast_enabled;
    int xupnpd_enabled;
};

static inline int
firewall_filter_shared_read_enabled(rc_wan_nvram_get_fn get_value,
                                    void *context, const char *name,
                                    int *enabled)
{
    char *value = NULL;
    int result, saved_errno;

    errno = 0;
    result = get_value(context, name, &value);
    saved_errno = errno;
    return firewall_nvram_match_status(
        result, saved_errno, value, "1", 0, enabled);
}

static inline int
firewall_filter_shared_read_not_zero(rc_wan_nvram_get_fn get_value,
                                     void *context, const char *name,
                                     int *enabled)
{
    char *value = NULL;
    int result, saved_errno;

    errno = 0;
    result = get_value(context, name, &value);
    saved_errno = errno;
    return firewall_nvram_not_zero_status(
        result, saved_errno, value, 1, enabled);
}

static inline int
firewall_filter_shared_read_integer(rc_wan_nvram_get_fn get_value,
                                    void *context, const char *name,
                                    int missing, int *number)
{
    char *value = NULL;
    int result, saved_errno;

    errno = 0;
    result = get_value(context, name, &value);
    saved_errno = errno;
    return firewall_nvram_int_status(
        result, saved_errno, value, missing, number);
}

/*
 * URL/MAC filters, ping, UPnP and multicast affect more than one firewall
 * table. Capture these controls before sysctl or table side effects so IPv4
 * NAT, IPv4/IPv6 filter rules, mangle TTL policy and rp_filter share one
 * coherent NVRAM generation. Preserve legacy gates and count limits.
 */
static inline int
firewall_filter_shared_snapshot_read(
    rc_wan_nvram_transaction_fn begin_transaction,
    rc_wan_nvram_get_fn get_value,
    rc_wan_nvram_transaction_fn end_transaction,
    void *context, int nat_enabled, int firewall_enabled,
    struct firewall_filter_shared_snapshot *snapshot)
{
    struct firewall_filter_shared_snapshot candidate;
    int status, begin_result, saved_errno, end_result, end_status;

    if (!snapshot)
        return EINVAL;
    memset(snapshot, 0, sizeof(*snapshot));
    if (!begin_transaction || !get_value || !end_transaction)
        return EINVAL;
    memset(&candidate, 0, sizeof(candidate));

    errno = 0;
    begin_result = begin_transaction(context);
    saved_errno = errno;
    status = rc_wan_nvram_write_status(begin_result, saved_errno);
    if (status != 0) {
        errno = status;
        return status;
    }

    status = firewall_filter_shared_read_enabled(
        get_value, context, "url_enable_x", &candidate.url_enabled);
    if (status == 0 && candidate.url_enabled) {
        status = firewall_filter_shared_read_integer(
            get_value, context, "url_num_x", 0, &candidate.url_entry_count);
        if (status == 0 &&
            !firewall_url_entry_count_is_safe(candidate.url_entry_count))
            status = ERANGE;
        if (status == 0)
            status = firewall_filter_shared_read_enabled(
                get_value, context, "url_inv_x", &candidate.url_inverse);
    }

    if (status == 0)
        status = firewall_filter_shared_read_integer(
            get_value, context, "macfilter_enable_x", 0,
            &candidate.mac_filter_mode);
    if (status == 0 &&
        !firewall_mac_filter_mode_is_safe(candidate.mac_filter_mode))
        status = ERANGE;
    if (status == 0 && candidate.mac_filter_mode > 0) {
        status = firewall_filter_shared_read_enabled(
            get_value, context, "fw_mac_drop", &candidate.mac_filter_drop);
        if (status == 0)
            status = firewall_filter_shared_read_integer(
                get_value, context, "macfilter_num_x", 0,
                &candidate.mac_filter_entry_count);
        if (status == 0 &&
            !firewall_mac_filter_entry_count_is_safe(
                candidate.mac_filter_entry_count))
            status = ERANGE;
    }

    if (status == 0)
        status = firewall_filter_shared_read_not_zero(
            get_value, context, "misc_ping_x", &candidate.ping_enabled);
    if (status == 0 && (nat_enabled || firewall_enabled))
        status = firewall_filter_shared_read_not_zero(
            get_value, context, "upnp_enable_x", &candidate.upnp_enabled);
    if (status == 0)
        status = firewall_filter_shared_read_enabled(
            get_value, context, "mr_enable_x", &candidate.multicast_enabled);
#if defined (APP_XUPNPD)
    if (status == 0)
        status = firewall_filter_shared_read_not_zero(
            get_value, context, "xupnpd_enable_x", &candidate.xupnpd_enabled);
#endif

    errno = 0;
    end_result = end_transaction(context);
    saved_errno = errno;
    end_status = rc_wan_nvram_write_status(end_result, saved_errno);
    if (status == 0)
        status = end_status;
    if (status != 0) {
        memset(snapshot, 0, sizeof(*snapshot));
        errno = status;
        return status;
    }

    *snapshot = candidate;
    return 0;
}

#endif
