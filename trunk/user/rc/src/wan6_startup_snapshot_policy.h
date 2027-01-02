#ifndef PADAVAN_WAN6_STARTUP_SNAPSHOT_POLICY_H
#define PADAVAN_WAN6_STARTUP_SNAPSHOT_POLICY_H
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "ipv6_service_type_policy.h"
#include "wan_ipv6_service_policy.h"
#include "wan6_dhcp_flags_policy.h"
#include "wan_nvram_status_policy.h"

#define WAN6_STARTUP_VALUE_SIZE 64
#define WAN6_STARTUP_HWADDR_SIZE 32U
#define WAN6_STARTUP_INTEGER_TEXT_SIZE 32
#define WAN6_STARTUP_DNS_VALUE_COUNT 3U
#define WAN6_STARTUP_DNS_VALUE_SIZE 64

struct wan6_startup_snapshot {
	int ipv6_type;
	int wan_dhcp_enabled;
	int dns6_auto;
	int lan6_auto;
	int allow_ra;
	int wan_priv_enabled;
	int privacy_enabled;
	int sixrd_size4;
	int sit_mtu;
	int sit_ttl;
	int dns_static;
	char dns_servers[WAN6_STARTUP_DNS_VALUE_COUNT][WAN6_STARTUP_DNS_VALUE_SIZE];
	char wan_hwaddr[WAN6_STARTUP_HWADDR_SIZE];
	char wan_addr4[WAN6_STARTUP_VALUE_SIZE];
	char wan_gate4[WAN6_STARTUP_VALUE_SIZE];
	char wan_addr6[WAN6_STARTUP_VALUE_SIZE];
	char wan_gate6[WAN6_STARTUP_VALUE_SIZE];
	char sit_remote[WAN6_STARTUP_VALUE_SIZE];
	char sit_relay[WAN6_STARTUP_VALUE_SIZE];
};

static inline int
wan6_startup_snapshot_read_value(rc_wan_nvram_get_fn get_value,
				 void *context, const char *name,
				 char *destination, size_t destination_size)
{
	return rc_wan_nvram_copy_value(get_value, context, name,
				       destination, destination_size);
}

static inline int
wan6_startup_snapshot_read_unit_value(
	rc_wan_nvram_get_fn get_value, void *context, int unit,
	const char *suffix, char *destination, size_t destination_size)
{
	char name[64];
	int length;
	if (unit < 0 || !suffix || !suffix[0])
		return EINVAL;
	length = snprintf(name, sizeof(name), "wan%d_%s", unit, suffix);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(name))
		return ENAMETOOLONG;
	return wan6_startup_snapshot_read_value(
		get_value, context, name, destination, destination_size);
}

static inline int
wan6_startup_snapshot_read_integer(
	rc_wan_nvram_get_fn get_value, void *context, const char *name, int *value)
{
	char text[WAN6_STARTUP_INTEGER_TEXT_SIZE];
	int status;
	if (!value)
		return EINVAL;
	*value = 0;
	status = wan6_startup_snapshot_read_value(
		get_value, context, name, text, sizeof(text));
	if (status != 0)
		return status;
	return rc_wan_nvram_parse_int_value(text, value);
}

static inline int
wan6_startup_snapshot_read_unit_integer(
	rc_wan_nvram_get_fn get_value, void *context, int unit,
	const char *suffix, int *value)
{
	char name[64];
	int length;
	if (!value || unit < 0 || !suffix || !suffix[0])
		return EINVAL;
	*value = 0;
	length = snprintf(name, sizeof(name), "wan%d_%s", unit, suffix);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(name))
		return ENAMETOOLONG;
	return wan6_startup_snapshot_read_integer(get_value, context, name, value);
}

static inline int
wan6_startup_snapshot_read_match(
	rc_wan_nvram_get_fn get_value, void *context, const char *name, int *matches)
{
	char value[WAN6_STARTUP_INTEGER_TEXT_SIZE];
	int status;
	if (!matches)
		return EINVAL;
	*matches = 0;
	status = wan6_startup_snapshot_read_value(
		get_value, context, name, value, sizeof(value));
	if (status != 0)
		return status;
	return rc_wan_nvram_match_status(0, value, "1", matches);
}

/*
 * Read the DHCPv6 client flags and DUID/IAID hardware identity from the
 * caller's already-open NVRAM transaction. Keep the exact textual DNS-mode
 * test separate from integer parsing: legacy "00" means disabled, but is
 * not the explicit manual-DNS selector "0".
 */
struct wan6_dhcp_startup_values {
	int wan_dhcp_enabled;
	int dns6_auto;
	int lan6_auto;
	int dns_auto_is_manual;
	char wan_hwaddr[WAN6_STARTUP_HWADDR_SIZE];
};

static inline int
wan6_dhcp_startup_values_read_with(
	rc_wan_nvram_get_fn get_value, void *context,
	struct wan6_dhcp_startup_values *snapshot)
{
	struct wan6_dhcp_startup_values candidate;
	char dns_auto_value[WAN6_STARTUP_INTEGER_TEXT_SIZE] = {0};
	int dhcp_flags[3];
	int status;

	if (!snapshot || !get_value)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	memset(&candidate, 0, sizeof(candidate));

	status = wan6_startup_snapshot_read_integer(
		get_value, context, "ip6_wan_dhcp", &dhcp_flags[0]);
	if (status != 0)
		return status;
	status = wan6_startup_snapshot_read_value(
		get_value, context, "ip6_dns_auto",
		dns_auto_value, sizeof(dns_auto_value));
	if (status != 0)
		return status;
	status = rc_wan_nvram_parse_int_value(dns_auto_value, &dhcp_flags[1]);
	if (status != 0)
		return status;
	status = rc_wan_nvram_match_status(
		0, dns_auto_value, "0", &candidate.dns_auto_is_manual);
	if (status != 0)
		return status;
	status = wan6_startup_snapshot_read_integer(
		get_value, context, "ip6_lan_auto", &dhcp_flags[2]);
	if (status != 0)
		return status;
	status = wan6_dhcp_flags_validate(dhcp_flags, 3U);
	if (status != 0)
		return status;

	candidate.wan_dhcp_enabled = dhcp_flags[0];
	candidate.dns6_auto = dhcp_flags[1];
	candidate.lan6_auto = dhcp_flags[2];
	if (candidate.wan_dhcp_enabled || candidate.dns6_auto ||
	    candidate.lan6_auto) {
		status = wan6_startup_snapshot_read_value(
			get_value, context, "wan_hwaddr", candidate.wan_hwaddr,
			sizeof(candidate.wan_hwaddr));
		if (status != 0)
			return status;
	}

	*snapshot = candidate;
	return 0;
}

/*
 * Read the service selector and all mode-dependent activation inputs while a
 * single NVRAM generation is pinned. An incomplete candidate is never
 * published; a failed close also invalidates an otherwise complete read.
 */
static inline int
wan6_startup_snapshot_read_with(
	int unit, const char *const *service_names, unsigned int service_count,
	int disabled_type, int first_enabled_type,
	int native_static_type, int native_dhcp_type,
	int sixin4_type, int six2four_type, int sixrd_type,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context,
	struct wan6_startup_snapshot *snapshot)
{
	struct wan6_startup_snapshot candidate;
	char *service_value = NULL;
	struct wan6_dhcp_startup_values dhcp_values;
	static const char *const dns_names[WAN6_STARTUP_DNS_VALUE_COUNT] = {
		"ip6_dns1", "ip6_dns2", "ip6_dns3"
	};
	unsigned int dns_index;
	int dns_auto_is_manual = 0;
	int api_result, saved_errno, status, end_status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	memset(&candidate, 0, sizeof(candidate));
	if (unit < 0 || !service_names || service_count == 0 ||
	    !begin_transaction || !get_value || !end_transaction)
		return EINVAL;
	candidate.ipv6_type = disabled_type;
	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		return status;

	errno = 0;
	api_result = get_value(context, "ip6_service", &service_value);
	saved_errno = errno;
	status = ipv6_service_type_parse_status(
		api_result, saved_errno, service_value, service_names, service_count,
		disabled_type, first_enabled_type, &candidate.ipv6_type);
	if (status != 0)
		goto close_transaction;

	if (candidate.ipv6_type == native_dhcp_type) {
		status = wan6_dhcp_startup_values_read_with(
			get_value, context, &dhcp_values);
		if (status != 0)
			goto close_transaction;
		candidate.wan_dhcp_enabled = dhcp_values.wan_dhcp_enabled;
		candidate.dns6_auto = dhcp_values.dns6_auto;
		candidate.lan6_auto = dhcp_values.lan6_auto;
		memcpy(candidate.wan_hwaddr, dhcp_values.wan_hwaddr,
		       sizeof(candidate.wan_hwaddr));
		dns_auto_is_manual = dhcp_values.dns_auto_is_manual;
		candidate.allow_ra = !candidate.wan_dhcp_enabled;
		if (candidate.allow_ra) {
			status = wan6_startup_snapshot_read_match(
				get_value, context, "ip6_wan_priv", &candidate.wan_priv_enabled);
			if (status != 0)
				goto close_transaction;
		}
		candidate.privacy_enabled =
			candidate.allow_ra && candidate.wan_priv_enabled;
	} else if (candidate.ipv6_type == native_static_type) {
		status = wan6_startup_snapshot_read_unit_value(
			get_value, context, unit, "addr6",
			candidate.wan_addr6, sizeof(candidate.wan_addr6));
		if (status != 0)
			goto close_transaction;
		status = wan6_startup_snapshot_read_unit_value(
			get_value, context, unit, "gate6",
			candidate.wan_gate6, sizeof(candidate.wan_gate6));
		if (status != 0)
			goto close_transaction;
	} else if (candidate.ipv6_type == sixin4_type ||
		   candidate.ipv6_type == six2four_type ||
		   candidate.ipv6_type == sixrd_type) {
		status = wan6_startup_snapshot_read_unit_value(
			get_value, context, unit, "ipaddr",
			candidate.wan_addr4, sizeof(candidate.wan_addr4));
		if (status != 0)
			goto close_transaction;
		status = wan6_startup_snapshot_read_unit_value(
			get_value, context, unit, "gateway",
			candidate.wan_gate4, sizeof(candidate.wan_gate4));
		if (status != 0)
			goto close_transaction;
		if (candidate.ipv6_type == sixin4_type ||
		    candidate.ipv6_type == sixrd_type) {
			status = wan6_startup_snapshot_read_unit_value(
				get_value, context, unit, "addr6",
				candidate.wan_addr6, sizeof(candidate.wan_addr6));
			if (status != 0)
				goto close_transaction;
		}
		if (candidate.ipv6_type == sixin4_type) {
			status = wan6_startup_snapshot_read_value(
				get_value, context, "ip6_6in4_remote",
				candidate.sit_remote, sizeof(candidate.sit_remote));
			if (status != 0)
				goto close_transaction;
			status = wan6_startup_snapshot_read_unit_value(
				get_value, context, 0, "gate6",
				candidate.wan_gate6, sizeof(candidate.wan_gate6));
			if (status != 0)
				goto close_transaction;
		} else if (candidate.ipv6_type == six2four_type) {
			status = wan6_startup_snapshot_read_value(
				get_value, context, "ip6_6to4_relay",
				candidate.sit_relay, sizeof(candidate.sit_relay));
			if (status != 0)
				goto close_transaction;
		} else {
			/* Keep the legacy 6rd size/relay unit-zero location. */
			status = wan6_startup_snapshot_read_unit_integer(
				get_value, context, 0, "6rd_size", &candidate.sixrd_size4);
			if (status != 0)
				goto close_transaction;
			status = wan6_startup_snapshot_read_unit_value(
				get_value, context, 0, "6rd_relay",
				candidate.sit_relay, sizeof(candidate.sit_relay));
			if (status != 0)
				goto close_transaction;
		}
		status = wan6_startup_snapshot_read_integer(
			get_value, context, "ip6_sit_mtu", &candidate.sit_mtu);
		if (status != 0)
			goto close_transaction;
		status = wan6_startup_snapshot_read_integer(
			get_value, context, "ip6_sit_ttl", &candidate.sit_ttl);
		if (status != 0)
			goto close_transaction;
	}

	/* DNS mode and static resolvers belong to this same activation epoch. */
	status = wan_ipv6_service_dns_static_status(
		0, candidate.ipv6_type, disabled_type, native_static_type,
		native_dhcp_type, sixin4_type, six2four_type, sixrd_type,
		0, dns_auto_is_manual, &candidate.dns_static);
	if (status != 0)
		goto close_transaction;
	if (candidate.dns_static == 1) {
		for (dns_index = 0;
		     dns_index < WAN6_STARTUP_DNS_VALUE_COUNT; ++dns_index) {
			status = wan6_startup_snapshot_read_value(
				get_value, context, dns_names[dns_index],
				candidate.dns_servers[dns_index],
				sizeof(candidate.dns_servers[dns_index]));
			if (status != 0)
				goto close_transaction;
		}
	}

close_transaction:
	errno = 0;
	api_result = end_transaction(context);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;
	if (status == 0)
		*snapshot = candidate;
	else
		memset(snapshot, 0, sizeof(*snapshot));
	return status;
}

struct wan6_service_flag_snapshot {
	int ipv6_type;
	int flag_matches;
};

/*
 * Read a mode-specific flag with its IPv6 selector under one NVRAM lock.
 * A caller must not combine an earlier service-type read with a later flag
 * read: a UI update between those operations can classify the wrong mode.
 */
static inline int
wan6_service_flag_snapshot_read_with(
	const char *const *service_names, unsigned int service_count,
	int disabled_type, int first_enabled_type, int flag_service_type,
	const char *flag_name, const char *flag_expected,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context,
	struct wan6_service_flag_snapshot *snapshot)
{
	struct wan6_service_flag_snapshot candidate;
	char *service_value = NULL;
	char flag_value[WAN6_STARTUP_VALUE_SIZE];
	int api_result, saved_errno, status, end_status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	snapshot->ipv6_type = disabled_type;
	memset(&candidate, 0, sizeof(candidate));
	candidate.ipv6_type = disabled_type;

	if (!service_names || service_count == 0 || !flag_name ||
	    !flag_name[0] || !flag_expected || !begin_transaction ||
	    !get_value || !end_transaction)
		return EINVAL;

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		return status;

	errno = 0;
	api_result = get_value(context, "ip6_service", &service_value);
	saved_errno = errno;
	status = ipv6_service_type_parse_status(
		api_result, saved_errno, service_value, service_names, service_count,
		disabled_type, first_enabled_type, &candidate.ipv6_type);
	if (status == 0 && candidate.ipv6_type == flag_service_type) {
		status = wan6_startup_snapshot_read_value(
			get_value, context, flag_name, flag_value, sizeof(flag_value));
		if (status == 0)
			status = rc_wan_nvram_match_status(
				0, flag_value, flag_expected, &candidate.flag_matches);
	}

	errno = 0;
	api_result = end_transaction(context);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;

	if (status == 0)
		*snapshot = candidate;
	else {
		memset(snapshot, 0, sizeof(*snapshot));
		snapshot->ipv6_type = disabled_type;
	}
	return status;
}

#endif
