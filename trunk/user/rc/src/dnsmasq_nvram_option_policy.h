#ifndef PADAVAN_DNSMASQ_NVRAM_OPTION_POLICY_H
#define PADAVAN_DNSMASQ_NVRAM_OPTION_POLICY_H

#include <errno.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "wan_nvram_status_policy.h"
#include "ap_mode_read_policy.h"
#include "samba_config_mode_policy.h"
#include "ipv6_service_type_policy.h"
#include "lan_addr6_reload_policy.h"
#include "dnsmasq_static_host_nvram_policy.h"

/* A DNS SRV record must not outlive or precede its actual KMS listener. */
static inline int
dnsmasq_vlmcsd_srv_record_should_publish(int configured_mode,
                                          int daemon_running)
{
	return configured_mode == 1 && daemon_running == 1;
}

/* The router LAN address is a WINS endpoint only while nmbd is alive. */
static inline int
dnsmasq_wins_option_should_publish_local(int configured_mode,
                                         int daemon_running)
{
	return configured_mode == 1 && daemon_running == 1;
}

/*
 * nvram_get_checked() returns 1 for a present value, 0 for a missing key,
 * and -1 for a backend/read/close failure. Preserve nvram_match(..., "1")
 * semantics for present values while keeping missing-key defaults explicit.
 */
static inline int
dnsmasq_nvram_option_status(int api_result, int saved_errno,
			    const char *value, int missing_enabled,
			    int *enabled)
{
	if (!enabled)
		return EINVAL;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0) {
		if (value)
			return EIO;
		*enabled = missing_enabled != 0;
		return 0;
	}
	if (api_result != 1 || !value)
		return EIO;

	*enabled = strcmp(value, "1") == 0;
	return 0;
}

static inline int
dnsmasq_nvram_invmatch_status(int api_result, int saved_errno,
			      const char *value, const char *match_value,
			      int missing_matches, int *matches)
{
	if (!matches || !match_value ||
	    (missing_matches != 0 && missing_matches != 1))
		return EINVAL;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0) {
		if (value)
			return EIO;
		*matches = missing_matches;
		return 0;
	}
	if (api_result != 1 || !value)
		return EIO;

	*matches = strcmp(value, match_value) != 0;
	return 0;
}

static inline int
dnsmasq_nvram_integer_boolean_status(int api_result, int saved_errno,
				     const char *value, int missing_enabled,
				     int *enabled)
{
	int parsed, status;

	if (!enabled || (missing_enabled != 0 && missing_enabled != 1))
		return EINVAL;

	status = rc_wan_nvram_read_int_status(api_result, saved_errno,
					      value, missing_enabled, &parsed);
	if (status != 0)
		return status;

	*enabled = parsed != 0;
	return 0;
}

/*
 * Parse an integer option completely and enforce its documented live range.
 * Missing keys retain the caller's historical default, even if it is outside
 * the range for a present value; malformed present values never fall back.
 */
/*
 * WINS is shared by DNSMasq and Samba, both of which accept only the
 * explicit boolean selector values 0 and 1. Keep the legacy integer-truth
 * helper above for callers whose historical contract is nonzero = enabled.
 */
static inline int
dnsmasq_nvram_boolean_selector_status(int api_result, int saved_errno,
				      const char *value, int missing_enabled,
				      int *enabled)
{
	int parsed, status;

	if (!enabled || (missing_enabled != 0 && missing_enabled != 1))
		return EINVAL;

	status = rc_wan_nvram_read_int_status(api_result, saved_errno,
					      value, missing_enabled, &parsed);
	if (status != 0)
		return status;
	if (parsed != 0 && parsed != 1)
		return EINVAL;

	*enabled = parsed;
	return 0;
}

static inline int
dnsmasq_nvram_integer_range_status(int api_result, int saved_errno,
				   const char *text, int missing_value,
				   int minimum, int maximum, int *result)
{
	int parsed, status;

	if (!result || minimum > maximum)
		return EINVAL;
	if (api_result == 0) {
		if (text)
			return EIO;
		*result = missing_value;
		return 0;
	}
	status = rc_wan_nvram_read_int_status(api_result, saved_errno,
					     text, missing_value, &parsed);
	if (status != 0)
		return status;
	if (parsed < minimum || parsed > maximum)
		return ERANGE;
	*result = parsed;
	return 0;
}

static inline int
dnsmasq_nvram_string_status(int api_result, int saved_errno,
			    const char *value, const char *missing_value,
			    char *destination, size_t destination_size)
{
	size_t value_length;

	if (!destination || destination_size == 0)
		return EINVAL;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0) {
		if (value)
			return EIO;
		value = missing_value ? missing_value : "";
	} else if (api_result != 1 || !value) {
		return EIO;
	}

	value_length = strlen(value);
	if (value_length >= destination_size)
		return ENAMETOOLONG;

	memcpy(destination, value, value_length + 1);
	return 0;
}


#define DNSMASQ_DHCP_LAN_VALUE_SIZE 32
#define DNSMASQ_DHCP_DOMAIN_VALUE_SIZE 256
#define DNSMASQ_DHCP_WINS_VALUE_SIZE 128

struct dnsmasq_dhcp_config_nvram_snapshot {
	int dhcp_enabled;
	int wins_enabled;
	int vlmcsd_mode;
	int dhcp_filter_aaaa_enabled;
	int dhcp_all_servers_enabled;
	int dhcp_strict_order_enabled;
	int dhcp_stop_dns_rebind_enabled;
	int dhcp_proxy_dnssec_enabled;
	int dhcp_lease;
	int dhcp_verbose;
	char lan_ipaddr[DNSMASQ_DHCP_LAN_VALUE_SIZE];
	char lan_netmask[DNSMASQ_DHCP_LAN_VALUE_SIZE];
	char lan_domain[DNSMASQ_DHCP_DOMAIN_VALUE_SIZE];
	char dhcp_start[DNSMASQ_DHCP_LAN_VALUE_SIZE];
	char dhcp_end[DNSMASQ_DHCP_LAN_VALUE_SIZE];
	char dhcp_gateway[DNSMASQ_DHCP_LAN_VALUE_SIZE];
	char dhcp_dns1[DNSMASQ_DHCP_LAN_VALUE_SIZE];
	char dhcp_dns2[DNSMASQ_DHCP_LAN_VALUE_SIZE];
	char dhcp_dns3[DNSMASQ_DHCP_LAN_VALUE_SIZE];
	char dhcp_wins[DNSMASQ_DHCP_WINS_VALUE_SIZE];
};

/* Copy a coherent bounded LAN/DHCP tuple while one NVRAM transaction is held. */
static inline int
dnsmasq_dhcp_config_nvram_snapshot_read(
	struct dnsmasq_dhcp_config_nvram_snapshot *snapshot,
	int is_ap_mode,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction,
	void *context, int read_wins_enable,
	int (*wins_ipv4_validator)(const char *),
	int read_vlmcsd_mode, int transaction_already_active)
{
	struct rc_wan_nvram_snapshot_field fields[10];
	char *value = NULL;
	unsigned int count = 0, index;
	int api_result, saved_errno, status, end_status;
	int dhcp_enabled = 0, lan_dhcp_enabled = 0;
	int lan_proto_not_dhcp = 0;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	if ((is_ap_mode != 0 && is_ap_mode != 1) ||
	    (read_wins_enable != 0 && read_wins_enable != 1) ||
	    (read_vlmcsd_mode != 0 && read_vlmcsd_mode != 1) ||
	    (transaction_already_active != 0 && transaction_already_active != 1) ||
	    (read_wins_enable && !wins_ipv4_validator) ||
	    !begin_transaction || !get_value || !end_transaction)
		return EINVAL;

	/*
	 * Resolve DHCP enable state and copy its LAN/pool inputs in one NVRAM
	 * transaction. A concurrent UI commit must not pair a selector from one
	 * generation with an address or DHCP pool from another.
	 */
	if (!transaction_already_active) {
		errno = 0;
		api_result = begin_transaction(context);
		saved_errno = errno;
		status = rc_wan_nvram_write_status(api_result, saved_errno);
		if (status != 0) {
			errno = status;
			return status;
		}
	}

	if (is_ap_mode) {
		errno = 0;
		api_result = get_value(context, "lan_dhcpd_x", &value);
		saved_errno = errno;
		status = dnsmasq_nvram_option_status(
			api_result, saved_errno, value, 0, &lan_dhcp_enabled);
		if (status == 0 && lan_dhcp_enabled) {
			errno = 0;
			api_result = get_value(context, "lan_proto_x", &value);
			saved_errno = errno;
			status = dnsmasq_nvram_invmatch_status(
				api_result, saved_errno, value, "1", 0,
				&lan_proto_not_dhcp);
		}
		if (status == 0)
			dhcp_enabled = lan_dhcp_enabled && lan_proto_not_dhcp;
	} else {
		errno = 0;
		api_result = get_value(context, "dhcp_enable_x", &value);
		saved_errno = errno;
		status = dnsmasq_nvram_option_status(
			api_result, saved_errno, value, 0, &dhcp_enabled);
	}

	/*
	 * Settings that control the generated DHCP directives must be read in
	 * the same transaction as the enable selector and LAN/pool tuple. A
	 * concurrent config commit must not mix security flags, lease timing or
	 * verbosity from one generation with the address/range from another.
	 */
	if (status == 0 && !is_ap_mode) {
		errno = 0;
		api_result = get_value(context, "dhcp_filter_aaaa", &value);
		saved_errno = errno;
		status = dnsmasq_nvram_option_status(
			api_result, saved_errno, value, 0,
			&snapshot->dhcp_filter_aaaa_enabled);
		if (status == 0) {
			errno = 0;
			api_result = get_value(context, "dhcp_all_servers", &value);
			saved_errno = errno;
			status = dnsmasq_nvram_option_status(
				api_result, saved_errno, value, 0,
				&snapshot->dhcp_all_servers_enabled);
		}
		if (status == 0) {
			errno = 0;
			api_result = get_value(context, "dhcp_strict_order", &value);
			saved_errno = errno;
			status = dnsmasq_nvram_option_status(
				api_result, saved_errno, value, 0,
				&snapshot->dhcp_strict_order_enabled);
		}
		if (status == 0) {
			errno = 0;
			api_result = get_value(context, "dhcp_stop_dns_rebind", &value);
			saved_errno = errno;
			status = dnsmasq_nvram_option_status(
				api_result, saved_errno, value, 0,
				&snapshot->dhcp_stop_dns_rebind_enabled);
		}
		if (status == 0) {
			errno = 0;
			api_result = get_value(context, "dhcp_proxy_dnssec", &value);
			saved_errno = errno;
			status = dnsmasq_nvram_option_status(
				api_result, saved_errno, value, 0,
				&snapshot->dhcp_proxy_dnssec_enabled);
		}
	}

	if (status == 0 && dhcp_enabled) {
		errno = 0;
		api_result = get_value(context, "dhcp_lease", &value);
		saved_errno = errno;
		status = dnsmasq_nvram_integer_range_status(
			api_result, saved_errno, value, 0, 120, 604800,
			&snapshot->dhcp_lease);
	}
	if (status == 0) {
		errno = 0;
		api_result = get_value(context, "dhcp_verbose", &value);
		saved_errno = errno;
		status = dnsmasq_nvram_integer_range_status(
			api_result, saved_errno, value, 0, 0, 3,
			&snapshot->dhcp_verbose);
	}

	if (status == 0) {
		fields[count].param_name = "lan_ipaddr";
		fields[count].destination = snapshot->lan_ipaddr;
		fields[count++].destination_size = sizeof(snapshot->lan_ipaddr);
		fields[count].param_name = "lan_netmask";
		fields[count].destination = snapshot->lan_netmask;
		fields[count++].destination_size = sizeof(snapshot->lan_netmask);
		fields[count].param_name = "lan_domain";
		fields[count].destination = snapshot->lan_domain;
		fields[count++].destination_size = sizeof(snapshot->lan_domain);

		if (dhcp_enabled) {
			fields[count].param_name = "dhcp_start";
			fields[count].destination = snapshot->dhcp_start;
			fields[count++].destination_size = sizeof(snapshot->dhcp_start);
			fields[count].param_name = "dhcp_end";
			fields[count].destination = snapshot->dhcp_end;
			fields[count++].destination_size = sizeof(snapshot->dhcp_end);
			fields[count].param_name = "dhcp_gateway_x";
			fields[count].destination = snapshot->dhcp_gateway;
			fields[count++].destination_size = sizeof(snapshot->dhcp_gateway);
			fields[count].param_name = "dhcp_dns1_x";
			fields[count].destination = snapshot->dhcp_dns1;
			fields[count++].destination_size = sizeof(snapshot->dhcp_dns1);
			fields[count].param_name = "dhcp_dns2_x";
			fields[count].destination = snapshot->dhcp_dns2;
			fields[count++].destination_size = sizeof(snapshot->dhcp_dns2);
			fields[count].param_name = "dhcp_dns3_x";
			fields[count].destination = snapshot->dhcp_dns3;
			fields[count++].destination_size = sizeof(snapshot->dhcp_dns3);
			fields[count].param_name = "dhcp_wins_x";
			fields[count].destination = snapshot->dhcp_wins;
			fields[count++].destination_size = sizeof(snapshot->dhcp_wins);
		}

		for (index = 0; status == 0 && index < count; ++index)
			status = rc_wan_nvram_copy_value(
				get_value, context, fields[index].param_name,
				fields[index].destination,
				fields[index].destination_size);
	}

	/*
	 * WINS controls DHCP option 44; VLMCSD controls a DNS SRV record. Keep
	 * each selector in this startup snapshot, independent of DHCP mode.
	 */
	if (status == 0 && dhcp_enabled && read_wins_enable &&
	    !wins_ipv4_validator(snapshot->dhcp_wins)) {
		errno = 0;
		api_result = get_value(context, "wins_enable", &value);
		saved_errno = errno;
		status = dnsmasq_nvram_boolean_selector_status(
			api_result, saved_errno, value, SAMBA_WINS_ENABLE_DEFAULT, &snapshot->wins_enabled);
	}
	if (status == 0 && read_vlmcsd_mode) {
		errno = 0;
		api_result = get_value(context, "vlmcsd_enable", &value);
		saved_errno = errno;
		status = dnsmasq_nvram_integer_range_status(
			api_result, saved_errno, value, 0, INT_MIN, INT_MAX,
			&snapshot->vlmcsd_mode);
	}

	if (!transaction_already_active) {
		errno = 0;
		api_result = end_transaction(context);
		saved_errno = errno;
		end_status = rc_wan_nvram_write_status(api_result, saved_errno);
		if (status == 0)
			status = end_status;
	}

	if (status != 0) {
		memset(snapshot, 0, sizeof(*snapshot));
		errno = status;
		return status;
	}
	snapshot->dhcp_enabled = dhcp_enabled;
	return 0;
}


#define DNSMASQ_DHCP6_DNS_VALUE_SIZE 40
#define DNSMASQ_DHCP6_INTEGER_VALUE_SIZE 32

struct dnsmasq_dhcp6_nvram_snapshot {
	int radv_enabled;
	int dhcp6_mode;
	int irt;
	char dns_server[DNSMASQ_DHCP6_DNS_VALUE_SIZE];
	int valid_lifetime;
	int start_port;
	int end_port;
};

static inline int
dnsmasq_nvram_optional_integer_range(const char *text, int missing_value,
				     int minimum, int maximum, int *result)
{
	char *end;
	long parsed;

	if (!result || !text || minimum > maximum)
		return EINVAL;
	*result = missing_value;
	if (!text[0])
		return 0;

	errno = 0;
	parsed = strtol(text, &end, 10);
	if (end == text || errno == ERANGE)
		return EINVAL;
	while (*end && isspace((unsigned char)*end))
		++end;
	if (*end)
		return EINVAL;
	if (parsed < minimum || parsed > maximum)
		return ERANGE;
	*result = (int)parsed;
	return 0;
}

static inline int
dnsmasq_dhcp6_nvram_snapshot_read(
	struct dnsmasq_dhcp6_nvram_snapshot *snapshot, int dhcp6_mode,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context)
{
	struct rc_wan_nvram_snapshot_field fields[4];
	char lifetime[DNSMASQ_DHCP6_INTEGER_VALUE_SIZE] = {0};
	char first_port[DNSMASQ_DHCP6_INTEGER_VALUE_SIZE] = {0};
	char last_port[DNSMASQ_DHCP6_INTEGER_VALUE_SIZE] = {0};
	unsigned int count = 0;
	int status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	if (dhcp6_mode < 0 || dhcp6_mode > 3 ||
	    !begin_transaction || !get_value || !end_transaction)
		return EINVAL;
	if (dhcp6_mode == 0)
		return 0;

	fields[count].param_name = "dhcp_dnsv6_x";
	fields[count].destination = snapshot->dns_server;
	fields[count++].destination_size = sizeof(snapshot->dns_server);
	if (dhcp6_mode >= 2) {
		fields[count].param_name = "ip6_lan_sflt";
		fields[count].destination = lifetime;
		fields[count++].destination_size = sizeof(lifetime);
		fields[count].param_name = "ip6_lan_sfps";
		fields[count].destination = first_port;
		fields[count++].destination_size = sizeof(first_port);
		fields[count].param_name = "ip6_lan_sfpe";
		fields[count].destination = last_port;
		fields[count++].destination_size = sizeof(last_port);
	}

	status = rc_wan_nvram_copy_snapshot(
		fields, count, begin_transaction, get_value, end_transaction, context);
	if (status == 0 && dhcp6_mode >= 2)
		status = dnsmasq_nvram_optional_integer_range(
			lifetime, 1800, 120, 604800, &snapshot->valid_lifetime);
	if (status == 0 && dhcp6_mode >= 2)
		status = dnsmasq_nvram_optional_integer_range(
			first_port, 4096, 2, 65534, &snapshot->start_port);
	if (status == 0 && dhcp6_mode >= 2)
		status = dnsmasq_nvram_optional_integer_range(
			last_port, 4352, 2, 65534, &snapshot->end_port);
	if (status != 0)
		memset(snapshot, 0, sizeof(*snapshot));
	return status;
}


/*
 * Resolve every input used by DNSMasq's IPv6 startup under one NVRAM
 * transaction. This prevents a config commit from mixing RA/mode/address
 * selectors with DHCPv6 DNS and stateful range options from another epoch.
 */
static inline int
dnsmasq_dhcp6_startup_nvram_snapshot_read(
	struct dnsmasq_dhcp6_nvram_snapshot *snapshot,
	const char *const *service_names, unsigned int service_count,
	int disabled_type, int first_enabled_type,
	int native_static_type, int sixin4_type,
	int six2four_type, int sixrd_type,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context,
	int transaction_already_active)
{
	char service_value[32] = {0};
	char radv_value[16] = {0};
	char mode_value[DNSMASQ_DHCP6_INTEGER_VALUE_SIZE] = {0};
	char auto_value[16] = {0};
	char address_value[64] = {0};
	char prefix_size_value[DNSMASQ_DHCP6_INTEGER_VALUE_SIZE] = {0};
	char copied_address[64] = {0};
	char lifetime[DNSMASQ_DHCP6_INTEGER_VALUE_SIZE] = {0};
	char first_port[DNSMASQ_DHCP6_INTEGER_VALUE_SIZE] = {0};
	char last_port[DNSMASQ_DHCP6_INTEGER_VALUE_SIZE] = {0};
	int selected_type = disabled_type;
	int radv_enabled = 0, dhcp6_mode = 0, is_static = 0;
	int prefix_size = 64, irt = 600;
	int needs_address, forced_static, excluded;
	int api_result, saved_errno, status, end_status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	snapshot->irt = 600;
	if (!service_names || service_count == 0 ||
	    disabled_type < 0 || first_enabled_type < 0 ||
	    native_static_type < 0 || sixin4_type < 0 ||
	    six2four_type < 0 || sixrd_type < 0 ||
	    (transaction_already_active != 0 && transaction_already_active != 1) ||
	    !begin_transaction || !get_value || !end_transaction)
		return EINVAL;

	if (!transaction_already_active) {
		errno = 0;
		api_result = begin_transaction(context);
		saved_errno = errno;
		status = rc_wan_nvram_write_status(api_result, saved_errno);
		if (status != 0)
			return status;
	}

	/* Unknown or missing service values retain the disabled fallback. */
	status = rc_wan_nvram_copy_value(
		get_value, context, "ip6_service",
		service_value, sizeof(service_value));
	if (status == 0)
		status = ipv6_service_type_parse_status(
			1, 0, service_value, service_names, service_count,
			disabled_type, first_enabled_type, &selected_type);

	if (status == 0 && selected_type != disabled_type) {
		status = rc_wan_nvram_copy_value(
			get_value, context, "ip6_lan_radv",
			radv_value, sizeof(radv_value));
		if (status == 0)
			status = rc_lan_addr6_radv_enabled_status(
				0, radv_value, &radv_enabled);
	}

	if (status == 0 && radv_enabled) {
		status = rc_wan_nvram_copy_value(
			get_value, context, "ip6_lan_dhcp",
			mode_value, sizeof(mode_value));
		if (status == 0)
			status = rc_lan_addr6_legacy_integer_status(
				0, mode_value, &dhcp6_mode);
		if (status == 0 && (dhcp6_mode < 0 || dhcp6_mode > 3))
			status = ERANGE;
	}

	needs_address = (selected_type != disabled_type &&
		selected_type != six2four_type && selected_type != sixrd_type);
	forced_static = (selected_type == native_static_type ||
			 selected_type == sixin4_type);
	excluded = (selected_type == six2four_type ||
		    selected_type == sixrd_type);

	/*
	 * IRT historically validates the complete LAN reset tuple even for
	 * RA-only mode. Keep the checked auto/address/prefix reads in this same
	 * transaction instead of silently defaulting on a separate read error.
	 */
	if (status == 0 && radv_enabled && needs_address) {
		if (!forced_static)
			status = rc_wan_nvram_copy_value(
				get_value, context, "ip6_lan_auto",
				auto_value, sizeof(auto_value));
		if (status == 0)
			status = rc_wan_nvram_copy_value(
				get_value, context, "ip6_lan_addr",
				address_value, sizeof(address_value));
		if (status == 0)
			status = rc_wan_nvram_copy_value(
				get_value, context, "ip6_lan_size",
				prefix_size_value, sizeof(prefix_size_value));
	}
	if (status == 0 && radv_enabled) {
		status = rc_lan_addr6_static_mode_status(
			selected_type == disabled_type, excluded, forced_static,
			0, auto_value, &is_static);
		if (status == 0 && is_static)
			status = rc_lan_addr6_legacy_prefix_size(
				0, prefix_size_value, &prefix_size);
		if (status == 0 && is_static)
			status = rc_wan_nvram_copy_text(
				address_value, copied_address, sizeof(copied_address));
		if (status == 0)
			status = rc_lan_addr6_lifetime_status(0, is_static, &irt);
	}

	/* DHCPv6 DNS and optional stateful range keys share this transaction. */
	if (status == 0 && dhcp6_mode > 0)
		status = rc_wan_nvram_copy_value(
			get_value, context, "dhcp_dnsv6_x",
			snapshot->dns_server, sizeof(snapshot->dns_server));
	if (status == 0 && dhcp6_mode >= 2)
		status = rc_wan_nvram_copy_value(
			get_value, context, "ip6_lan_sflt",
			lifetime, sizeof(lifetime));
	if (status == 0 && dhcp6_mode >= 2)
		status = rc_wan_nvram_copy_value(
			get_value, context, "ip6_lan_sfps",
			first_port, sizeof(first_port));
	if (status == 0 && dhcp6_mode >= 2)
		status = rc_wan_nvram_copy_value(
			get_value, context, "ip6_lan_sfpe",
			last_port, sizeof(last_port));

	if (!transaction_already_active) {
		errno = 0;
		api_result = end_transaction(context);
		saved_errno = errno;
		end_status = rc_wan_nvram_write_status(api_result, saved_errno);
		if (status == 0)
			status = end_status;
	}

	if (status == 0 && dhcp6_mode >= 2)
		status = dnsmasq_nvram_optional_integer_range(
			lifetime, 1800, 120, 604800, &snapshot->valid_lifetime);
	if (status == 0 && dhcp6_mode >= 2)
		status = dnsmasq_nvram_optional_integer_range(
			first_port, 4096, 2, 65534, &snapshot->start_port);
	if (status == 0 && dhcp6_mode >= 2)
		status = dnsmasq_nvram_optional_integer_range(
			last_port, 4352, 2, 65534, &snapshot->end_port);

	if (status != 0) {
		memset(snapshot, 0, sizeof(*snapshot));
		errno = status;
		return status;
	}
	snapshot->radv_enabled = radv_enabled;
	snapshot->dhcp6_mode = dhcp6_mode;
	snapshot->irt = irt;
	return 0;
}


/*
 * Collect DHCPv4, optional DHCPv6 and static-host selectors under one NVRAM
 * lock. Generated daemon files must not combine different config generations.
 */
static inline int
dnsmasq_startup_nvram_snapshot_read(
	struct dnsmasq_dhcp_config_nvram_snapshot *dhcp_snapshot,
	struct dnsmasq_dhcp6_nvram_snapshot *dhcp6_snapshot,
	struct dnsmasq_static_host_nvram_snapshot *static_host_snapshot,
	int read_ipv6, int is_ap_mode, int read_wins_enable,
	int (*wins_ipv4_validator)(const char *), int read_vlmcsd_mode,
	const char *const *service_names, unsigned int service_count,
	int disabled_type, int first_enabled_type,
	int native_static_type, int sixin4_type,
	int six2four_type, int sixrd_type,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context)
{
	char wan_route_mode[32] = {0};
	int snapshot_ap_mode = 0;
	int api_result, saved_errno, status, end_status;

	if (!dhcp_snapshot || !dhcp6_snapshot || !static_host_snapshot)
		return EINVAL;
	memset(dhcp_snapshot, 0, sizeof(*dhcp_snapshot));
	memset(dhcp6_snapshot, 0, sizeof(*dhcp6_snapshot));
	memset(static_host_snapshot, 0, sizeof(*static_host_snapshot));
	dhcp6_snapshot->irt = 600;
	if ((read_ipv6 != 0 && read_ipv6 != 1) ||
	    (is_ap_mode != 0 && is_ap_mode != 1) ||
	    (read_wins_enable != 0 && read_wins_enable != 1) ||
	    (read_vlmcsd_mode != 0 && read_vlmcsd_mode != 1) ||
	    (read_wins_enable && !wins_ipv4_validator) ||
	    !begin_transaction || !get_value || !end_transaction) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0) {
		memset(dhcp_snapshot, 0, sizeof(*dhcp_snapshot));
		memset(dhcp6_snapshot, 0, sizeof(*dhcp6_snapshot));
		memset(static_host_snapshot, 0, sizeof(*static_host_snapshot));
		errno = status;
		return status;
	}

	/* The caller's AP/router mode may have been selected before a
	 * concurrent config commit. Revalidate it from this transaction so
	 * DNSMasq cannot combine stale service mode with newer LAN options. */
	status = rc_wan_nvram_copy_value(
		get_value, context, "wan_route_x",
		wan_route_mode, sizeof(wan_route_mode));
	if (status == 0)
		status = rc_ap_mode_read_status(
			1, 0, wan_route_mode, &snapshot_ap_mode);
	if (status == 0)
		status = rc_ap_mode_snapshot_matches(is_ap_mode, snapshot_ap_mode);
	if (status == 0)
		status = dnsmasq_dhcp_config_nvram_snapshot_read(
			dhcp_snapshot, is_ap_mode, begin_transaction, get_value,
			end_transaction, context, read_wins_enable,
			wins_ipv4_validator, read_vlmcsd_mode, 1);
	if (status == 0 && read_ipv6 && !is_ap_mode)
		status = dnsmasq_dhcp6_startup_nvram_snapshot_read(
			dhcp6_snapshot, service_names, service_count,
			disabled_type, first_enabled_type, native_static_type,
			sixin4_type, six2four_type, sixrd_type,
			begin_transaction, get_value, end_transaction, context, 1);
	if (status == 0)
		status = dnsmasq_static_host_nvram_snapshot_read_in_transaction(
			static_host_snapshot, get_value, context);

	errno = 0;
	api_result = end_transaction(context);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;
	if (status != 0) {
		memset(dhcp_snapshot, 0, sizeof(*dhcp_snapshot));
		memset(dhcp6_snapshot, 0, sizeof(*dhcp6_snapshot));
		memset(static_host_snapshot, 0, sizeof(*static_host_snapshot));
		errno = status;
		return status;
	}
	return 0;
}

#define DNSMASQ_SPLIT_DNS_DOMAIN_VALUE_SIZE 256
#define DNSMASQ_SPLIT_DNS_LIST_VALUE_SIZE 1024

struct dnsmasq_split_dns_nvram_snapshot {
	int vpn_private_dns_enabled;
	char vpn_domain[DNSMASQ_SPLIT_DNS_DOMAIN_VALUE_SIZE];
	char vpn_dns_servers[DNSMASQ_SPLIT_DNS_LIST_VALUE_SIZE];
	char man_domain[DNSMASQ_SPLIT_DNS_DOMAIN_VALUE_SIZE];
	char man_dns_servers[DNSMASQ_SPLIT_DNS_LIST_VALUE_SIZE];
};

static inline int
dnsmasq_split_dns_nvram_snapshot_read(
	struct dnsmasq_split_dns_nvram_snapshot *snapshot,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction,
	void *context)
{
	char vpn_private_dns_text[32] = {0};
	const char *integer_texts[1];
	struct rc_wan_nvram_snapshot_field fields[5];
	int vpn_private_dns, status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	if (!begin_transaction || !get_value || !end_transaction)
		return EINVAL;

	fields[0].param_name = "vpnc_pdns";
	fields[0].destination = vpn_private_dns_text;
	fields[0].destination_size = sizeof(vpn_private_dns_text);
	fields[1].param_name = "vpnc_dom_t";
	fields[1].destination = snapshot->vpn_domain;
	fields[1].destination_size = sizeof(snapshot->vpn_domain);
	fields[2].param_name = "vpnc_dns_t";
	fields[2].destination = snapshot->vpn_dns_servers;
	fields[2].destination_size = sizeof(snapshot->vpn_dns_servers);
	fields[3].param_name = "wanx_domain";
	fields[3].destination = snapshot->man_domain;
	fields[3].destination_size = sizeof(snapshot->man_domain);
	fields[4].param_name = "wanx_dns";
	fields[4].destination = snapshot->man_dns_servers;
	fields[4].destination_size = sizeof(snapshot->man_dns_servers);

	status = rc_wan_nvram_copy_snapshot(
		fields, 5, begin_transaction, get_value, end_transaction, context);
	if (status != 0) {
		memset(snapshot, 0, sizeof(*snapshot));
		return status;
	}

	integer_texts[0] = vpn_private_dns_text;
	status = rc_wan_nvram_parse_int_snapshot(
		integer_texts, 1, &vpn_private_dns);
	if (status != 0) {
		memset(snapshot, 0, sizeof(*snapshot));
		return status;
	}
	snapshot->vpn_private_dns_enabled = vpn_private_dns > 0;
	return 0;
}

#endif /* PADAVAN_DNSMASQ_NVRAM_OPTION_POLICY_H */
