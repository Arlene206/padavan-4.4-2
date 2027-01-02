#ifndef PADAVAN_FIREWALL_VPN_SNAPSHOT_POLICY_H
#define PADAVAN_FIREWALL_VPN_SNAPSHOT_POLICY_H

#include <errno.h>
#include <string.h>

#include "firewall_nvram_match_policy.h"
#include "wan_nvram_status_policy.h"

struct firewall_vpn_snapshot {
    int vpns_enable;
    int vpns_enabled_flag;
    int vpns_type;
    int vpns_actl;
    int vpns_vuse;
    char vpns_vnet[16];
    int vpnc_enable;
    int vpnc_type;
    int vpnc_sfw;
    int vpns_ov_mode;
    int vpns_ov_prot;
    int vpns_ov_port;
    int vpnc_ov_mode;
    int vpnc_ov_cnat;
    int vpnc_ov_prot;
    int vpnc_ov_port;
};

static inline int
firewall_vpn_snapshot_read_integer(
    rc_wan_nvram_get_fn get_value, void *context,
    const char *name, int missing_value, int *number)
{
    char *value = NULL;
    int api_result, saved_errno;

    if (!get_value || !name || !number)
        return EINVAL;
    errno = 0;
    api_result = get_value(context, name, &value);
    saved_errno = errno;
    return firewall_nvram_int_status(
        api_result, saved_errno, value, missing_value, number);
}

static inline int
firewall_vpn_snapshot_read_string(
    rc_wan_nvram_get_fn get_value, void *context,
    const char *name, char *destination, size_t destination_size)
{
    char *value = NULL;
    int api_result, saved_errno;

    if (!get_value || !name || !destination || destination_size == 0)
        return EINVAL;
    errno = 0;
    api_result = get_value(context, name, &value);
    saved_errno = errno;
    return firewall_nvram_copy_string_status(
        api_result, saved_errno, value, destination, destination_size);
}

static inline int
firewall_vpn_snapshot_read_server_enable(
    rc_wan_nvram_get_fn get_value, void *context,
    struct firewall_vpn_snapshot *candidate)
{
    char *value = NULL;
    int api_result, saved_errno, status;

    if (!get_value || !candidate)
        return EINVAL;
    errno = 0;
    api_result = get_value(context, "vpns_enable", &value);
    saved_errno = errno;
    status = firewall_nvram_int_status(
        api_result, saved_errno, value, 0, &candidate->vpns_enable);
    if (status != 0)
        return status;
    return firewall_nvram_match_status(
        api_result, saved_errno, value, "1", 0,
        &candidate->vpns_enabled_flag);
}

/*
 * IPv4 NAT and filter rules share VPN protocol, mode, port and access-policy
 * selectors. Capture their union in one NVRAM generation before either table
 * is staged. NAT-only pool fields are read only when NAT and the VPN server
 * are enabled, matching the legacy use conditions.
 */
static inline int
firewall_vpn_snapshot_read(
    rc_wan_nvram_transaction_fn begin_transaction,
    rc_wan_nvram_get_fn get_value,
    rc_wan_nvram_transaction_fn end_transaction,
    void *context, int nat_enabled,
    struct firewall_vpn_snapshot *snapshot)
{
    struct firewall_vpn_snapshot candidate;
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

    status = firewall_vpn_snapshot_read_server_enable(
        get_value, context, &candidate);
    if (status == 0)
        status = firewall_vpn_snapshot_read_integer(
            get_value, context, "vpns_type", 0, &candidate.vpns_type);
    if (status == 0)
        status = firewall_vpn_snapshot_read_integer(
            get_value, context, "vpns_actl", 0, &candidate.vpns_actl);
    if (status == 0)
        status = firewall_vpn_snapshot_read_integer(
            get_value, context, "vpnc_enable", 0, &candidate.vpnc_enable);
    if (status == 0)
        status = firewall_vpn_snapshot_read_integer(
            get_value, context, "vpnc_type", 0, &candidate.vpnc_type);
    if (status == 0)
        status = firewall_vpn_snapshot_read_integer(
            get_value, context, "vpnc_sfw", 0, &candidate.vpnc_sfw);

#if defined (APP_OPENVPN)
    if (status == 0 && candidate.vpns_enable && candidate.vpns_type == 2) {
        status = firewall_vpn_snapshot_read_integer(
            get_value, context, "vpns_ov_mode", 0,
            &candidate.vpns_ov_mode);
        if (status == 0)
            status = firewall_vpn_snapshot_read_integer(
                get_value, context, "vpns_ov_prot", 0,
                &candidate.vpns_ov_prot);
        if (status == 0)
            status = firewall_vpn_snapshot_read_integer(
                get_value, context, "vpns_ov_port", 1194,
                &candidate.vpns_ov_port);
        if (status == 0 &&
            (candidate.vpns_ov_port < 1 || candidate.vpns_ov_port > 65535))
            candidate.vpns_ov_port = 1194;
    }
    if (status == 0 && candidate.vpnc_enable && candidate.vpnc_type == 2) {
        status = firewall_vpn_snapshot_read_integer(
            get_value, context, "vpnc_ov_mode", 0,
            &candidate.vpnc_ov_mode);
        if (status == 0)
            status = firewall_vpn_snapshot_read_integer(
                get_value, context, "vpnc_ov_cnat", 0,
                &candidate.vpnc_ov_cnat);
        if (status == 0 && nat_enabled)
            status = firewall_vpn_snapshot_read_integer(
                get_value, context, "vpnc_ov_prot", 0,
                &candidate.vpnc_ov_prot);
        if (status == 0 && nat_enabled) {
            status = firewall_vpn_snapshot_read_integer(
                get_value, context, "vpnc_ov_port", 1194,
                &candidate.vpnc_ov_port);
            if (status == 0 &&
                (candidate.vpnc_ov_port < 1 || candidate.vpnc_ov_port > 65535))
                candidate.vpnc_ov_port = 1194;
        }
    }
#endif

    if (status == 0 && nat_enabled && candidate.vpns_enable) {
        status = firewall_vpn_snapshot_read_integer(
            get_value, context, "vpns_vuse", 0, &candidate.vpns_vuse);
        if (status == 0)
            status = firewall_vpn_snapshot_read_string(
                get_value, context, "vpns_vnet", candidate.vpns_vnet,
                sizeof(candidate.vpns_vnet));
        if (status == 0 &&
            !firewall_nvram_ipv4_address_is_valid(candidate.vpns_vnet))
            status = EINVAL;
    }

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

#endif /* PADAVAN_FIREWALL_VPN_SNAPSHOT_POLICY_H */
