/* SPDX-License-Identifier: GPL-2.0 */
#ifndef PADAVAN_WAN6_DNS_POLICY_H
#define PADAVAN_WAN6_DNS_POLICY_H

#include <arpa/inet.h>
#include <errno.h>
#include <string.h>
#include <stddef.h>

#include "wan_nvram_status_policy.h"
#include "wan6_startup_snapshot_policy.h"
#include "wan_ipv6_service_policy.h"
#include "wan6_address_policy.h"

/*
 * Static DNS fields are individual IPv6 literals, not lists or hostnames.
 * Reject whitespace/control characters, prefixes and malformed addresses
 * before the values are joined into the resolver-facing dns6 setting.
 * Empty fields are permitted so users can configure fewer than three
 * recursive resolvers.
 */
/* DNS recursive-server endpoints must be unicast. Loopback remains
 * accepted for deployments that deliberately use a local DNS proxy.
 * IPv4-compatible and IPv4-mapped representations are not native IPv6
 * resolver endpoints and must not be published as IPv6 DNS servers. */
static inline int
wan6_dns_address_is_usable(const struct in6_addr *address)
{
	return address != NULL &&
	       !IN6_IS_ADDR_UNSPECIFIED(address) &&
	       !IN6_IS_ADDR_MULTICAST(address) &&
	       (IN6_IS_ADDR_LOOPBACK(address) ||
		!wan6_address_has_embedded_ipv4(address));
}

static inline int
wan6_dns_validate_static_server(const char *address)
{
	struct in6_addr parsed;

	if (!address)
		return EINVAL;
	if (!address[0])
		return 0;
	if (inet_pton(AF_INET6, address, &parsed) == 1 &&
	    wan6_dns_address_is_usable(&parsed))
		return 0;
	return EINVAL;
}

/*
 * Validate the space/tab-delimited DNS_SERVERS value from a DHCPv6 lease.
 * Reject malformed tokens and control characters rather than publishing
 * attacker-controlled resolver configuration. An empty list is a valid
 * withdrawal; the caller separately enforces the existing bounded buffer.
 */
static inline int
wan6_dns_validate_server_list(const char *server_list)
{
	char address[INET6_ADDRSTRLEN];
	struct in6_addr parsed;
	size_t length = 0;
	const char *cursor;

	if (!server_list)
		return EINVAL;

	for (cursor = server_list; ; ++cursor) {
		char ch = *cursor;

		if (ch == ' ' || ch == '\t' || ch == '\0') {
			if (length != 0) {
				address[length] = '\0';
				if (inet_pton(AF_INET6, address, &parsed) != 1 ||
				    !wan6_dns_address_is_usable(&parsed))
					return EINVAL;
				length = 0;
			}
			if (ch == '\0')
				break;
			continue;
		}

		/* CR/LF, embedded NUL aside, and other controls are never separators. */
		if ((unsigned char)ch < 0x20 || (unsigned char)ch == 0x7f)
			return EINVAL;
		if (length >= sizeof(address) - 1)
			return EINVAL;
		address[length++] = ch;
	}

	return 0;
}

/* Missing DNS options are represented as an empty automatic server list. */
/*
 * A DHCPv6 lease may update resolver NVRAM only while native DHCPv6 remains
 * selected and automatic DNS is still enabled in the same config generation.
 */
static inline int
wan6_dns_dhcp_update_allowed(int ipv6_type, int native_dhcp_type,
			     int dns_auto_enabled)
{
	return ipv6_type == native_dhcp_type && dns_auto_enabled == 1;
}

static inline int
wan6_dns_update_required(const char *current, const char *incoming)
{
	const char *old_value = current ? current : "";
	const char *new_value = incoming ? incoming : "";

	return strcmp(old_value, new_value) != 0;
}

typedef int (*wan6_dns_set_value_fn)(void *context, const char *dns_value);

/*
 * Return 0 for no change, 1 for a published change, and a negative errno-style
 * result when required NVRAM publication fails.
 */
static inline int
wan6_dns_store_if_changed(const char *old_dns, const char *new_dns,
			  wan6_dns_set_value_fn set_value, void *context)
{
	int status;

	if (!new_dns || !set_value)
		return -EINVAL;
	if (!wan6_dns_update_required(old_dns, new_dns))
		return 0;

	status = set_value(context, new_dns);
	if (status == 0)
		return 1;
	return (status > 0) ? -status : status;
}

/* Never treat a failed read of the current lease value as an empty string. */
static inline int
wan6_dns_store_after_checked_read(int read_status, const char *old_dns,
				  const char *new_dns,
				  wan6_dns_set_value_fn set_value,
				  void *context)
{
	if (read_status != 0)
		return (read_status > 0) ? -read_status : read_status;
	return wan6_dns_store_if_changed(old_dns, new_dns, set_value, context);
}



/*
 * A successful DHCPv6 lease read may be unchanged because an earlier resolver
 * refresh failed after the DNS value was stored. Reconcile on both changed and
 * unchanged successful leases; do not publish after validation/NVRAM errors.
 */
static inline int
wan6_dns_refresh_required(int store_status)
{
	return store_status >= 0;
}


#define WAN6_DNS_CONFIG_VALUE_COUNT 3

/*
 * Read the static DNS tuple under one checked NVRAM transaction. Each value
 * is copied before the next cache-backed read; any read or close failure
 * clears the entire tuple so callers cannot publish a mixed/empty fallback.
 */
static inline int
wan6_dns_copy_config_snapshot(
	const char *const *param_names, char *const *destinations,
	const size_t *destination_sizes,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context)
{
	struct rc_wan_nvram_snapshot_field fields[WAN6_DNS_CONFIG_VALUE_COUNT];
	unsigned int i;

	if (!param_names || !destinations || !destination_sizes ||
	    !begin_transaction || !get_value || !end_transaction) {
		if (destinations && destination_sizes) {
			for (i = 0; i < WAN6_DNS_CONFIG_VALUE_COUNT; ++i) {
				if (destinations[i] && destination_sizes[i])
					destinations[i][0] = '\0';
			}
		}
		return EINVAL;
	}

	for (i = 0; i < WAN6_DNS_CONFIG_VALUE_COUNT; ++i) {
		if (!param_names[i] || !param_names[i][0] ||
		    !destinations[i] || destination_sizes[i] == 0) {
			unsigned int j;

			for (j = 0; j < WAN6_DNS_CONFIG_VALUE_COUNT; ++j) {
				if (destinations[j] && destination_sizes[j])
					destinations[j][0] = '\0';
			}
			return EINVAL;
		}
		fields[i].param_name = param_names[i];
		fields[i].destination = destinations[i];
		fields[i].destination_size = destination_sizes[i];
	}

	return rc_wan_nvram_copy_snapshot(
		fields, WAN6_DNS_CONFIG_VALUE_COUNT, begin_transaction,
		get_value, end_transaction, context);
}


struct wan6_dns_config_snapshot {
	int is_static;
	char servers[WAN6_DNS_CONFIG_VALUE_COUNT][INET6_ADDRSTRLEN];
};

struct wan6_runtime_reset_snapshot {
	int ipv6_type;
	int address_static;
	int dns_static;
	int wan_size6;
	char wan_addr6[WAN6_STARTUP_VALUE_SIZE];
	char wan_gate6[WAN6_STARTUP_VALUE_SIZE];
	char relay6[WAN6_STARTUP_VALUE_SIZE];
	char size6[WAN6_STARTUP_VALUE_SIZE];
	char dns_servers[WAN6_DNS_CONFIG_VALUE_COUNT][INET6_ADDRSTRLEN];
};

/*
 * Capture every value consumed by reset_wan6_vars_status() from one
 * configuration generation. The address mode, 6rd manual flag, DNS mode,
 * and their respective values must never be assembled across transactions.
 */
static inline int
wan6_runtime_reset_snapshot_read_with(
	const char *const *service_names, unsigned int service_count,
	int disabled_type, int first_enabled_type,
	int native_static_type, int native_dhcp_type, int sixin4_type,
	int six2four_type, int sixrd_type,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context,
	struct wan6_runtime_reset_snapshot *snapshot)
{
	struct wan6_runtime_reset_snapshot candidate;
	char *service_value = NULL;
	char sixrd_dhcp_value[WAN6_STARTUP_VALUE_SIZE];
	char dns_auto_value[WAN6_STARTUP_VALUE_SIZE];
	unsigned int i;
	int sixrd_is_manual = 0;
	int dns_auto_is_manual = 0;
	int api_result, saved_errno, status, end_status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	memset(&candidate, 0, sizeof(candidate));
	candidate.ipv6_type = disabled_type;
	candidate.address_static = -1;
	candidate.dns_static = -1;
	if (!service_names || service_count == 0 || !begin_transaction ||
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
	if (status != 0)
		goto close_transaction;

	if (candidate.ipv6_type == sixrd_type) {
		status = wan6_startup_snapshot_read_value(
			get_value, context, "ip6_6rd_dhcp",
			sixrd_dhcp_value, sizeof(sixrd_dhcp_value));
		if (status != 0)
			goto close_transaction;
		status = rc_wan_nvram_match_status(
			0, sixrd_dhcp_value, "0", &sixrd_is_manual);
		if (status != 0)
			goto close_transaction;
	}

	status = wan_ipv6_service_addr_static_status(
		0, candidate.ipv6_type, disabled_type, native_static_type,
		native_dhcp_type, sixin4_type, six2four_type, sixrd_type,
		0, sixrd_is_manual, &candidate.address_static);
	if (status != 0)
		goto close_transaction;

	if (candidate.ipv6_type == native_dhcp_type) {
		status = wan6_startup_snapshot_read_value(
			get_value, context, "ip6_dns_auto",
			dns_auto_value, sizeof(dns_auto_value));
		if (status != 0)
			goto close_transaction;
		status = rc_wan_nvram_match_status(
			0, dns_auto_value, "0", &dns_auto_is_manual);
		if (status != 0)
			goto close_transaction;
	}

	status = wan_ipv6_service_dns_static_status(
		0, candidate.ipv6_type, disabled_type, native_static_type,
		native_dhcp_type, sixin4_type, six2four_type, sixrd_type,
		0, dns_auto_is_manual, &candidate.dns_static);
	if (status != 0)
		goto close_transaction;

	if (candidate.address_static == 1) {
		status = wan6_startup_snapshot_read_value(
			get_value, context, "ip6_wan_addr",
			candidate.wan_addr6, sizeof(candidate.wan_addr6));
		if (status != 0)
			goto close_transaction;
		status = wan6_startup_snapshot_read_integer(
			get_value, context, "ip6_wan_size", &candidate.wan_size6);
		if (status != 0)
			goto close_transaction;
		status = wan6_startup_snapshot_read_value(
			get_value, context, "ip6_wan_gate",
			candidate.wan_gate6, sizeof(candidate.wan_gate6));
		if (status != 0)
			goto close_transaction;
	}

	status = wan6_startup_snapshot_read_value(
		get_value, context, "ip6_6rd_relay",
		candidate.relay6, sizeof(candidate.relay6));
	if (status != 0)
		goto close_transaction;
	status = wan6_startup_snapshot_read_value(
		get_value, context, "ip6_6rd_size",
		candidate.size6, sizeof(candidate.size6));
	if (status != 0)
		goto close_transaction;

	if (candidate.dns_static == 1) {
		static const char *const dns_names[WAN6_DNS_CONFIG_VALUE_COUNT] = {
			"ip6_dns1", "ip6_dns2", "ip6_dns3"
		};

		for (i = 0; i < WAN6_DNS_CONFIG_VALUE_COUNT; ++i) {
			status = wan6_startup_snapshot_read_value(
				get_value, context, dns_names[i],
				candidate.dns_servers[i],
				sizeof(candidate.dns_servers[i]));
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

/*
 * DNS mode and all static resolver values must come from the same NVRAM
 * generation. Reading ip6_service/ip6_dns_auto first and the DNS tuple in a
 * later transaction can combine a newly selected mode with stale servers.
 */
static inline int
wan6_dns_config_snapshot_read_with(
	const char *const *service_names, unsigned int service_count,
	int disabled_type, int first_enabled_type,
	int native_static_type, int native_dhcp_type, int sixin4_type,
	int six2four_type, int sixrd_type,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context,
	struct wan6_dns_config_snapshot *snapshot)
{
	struct wan6_dns_config_snapshot candidate;
	char *service_value = NULL;
	char dns_auto_value[WAN6_STARTUP_VALUE_SIZE];
	unsigned int i;
	int ipv6_type = disabled_type;
	int dns_auto_matches = 0;
	int api_result, saved_errno, status, end_status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	memset(&candidate, 0, sizeof(candidate));
	if (!service_names || service_count == 0 || !begin_transaction ||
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
		disabled_type, first_enabled_type, &ipv6_type);
	if (status != 0)
		goto close_transaction;

	if (ipv6_type == native_dhcp_type) {
		status = wan6_startup_snapshot_read_value(
			get_value, context, "ip6_dns_auto",
			dns_auto_value, sizeof(dns_auto_value));
		if (status != 0)
			goto close_transaction;
		status = rc_wan_nvram_match_status(
			0, dns_auto_value, "0", &dns_auto_matches);
		if (status != 0)
			goto close_transaction;
	}

	status = wan_ipv6_service_dns_static_status(
		0, ipv6_type, disabled_type, native_static_type, native_dhcp_type,
		sixin4_type, six2four_type, sixrd_type, 0, dns_auto_matches,
		&candidate.is_static);
	if (status != 0)
		goto close_transaction;

	if (candidate.is_static == 1) {
		static const char *const dns_names[WAN6_DNS_CONFIG_VALUE_COUNT] = {
			"ip6_dns1", "ip6_dns2", "ip6_dns3"
		};

		for (i = 0; i < WAN6_DNS_CONFIG_VALUE_COUNT; ++i) {
			status = wan6_startup_snapshot_read_value(
				get_value, context, dns_names[i],
				candidate.servers[i], sizeof(candidate.servers[i]));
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

#endif /* PADAVAN_WAN6_DNS_POLICY_H */
