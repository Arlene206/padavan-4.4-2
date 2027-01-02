#ifndef PADAVAN_WAN6_DHCP_CALLBACK_SNAPSHOT_POLICY_H
#define PADAVAN_WAN6_DHCP_CALLBACK_SNAPSHOT_POLICY_H

#include <errno.h>
#include <string.h>

#include "ipv6_service_type_policy.h"
#include "wan6_dhcp_flags_policy.h"
#include "wan_nvram_status_policy.h"

#define WAN6_DHCP_CALLBACK_FLAG_TEXT_SIZE 32U

struct wan6_dhcp_callback_snapshot {
	int ipv6_type;
	int lan6_auto;
	int dns6_auto;
};

/*
 * The DHCPv6 lease callback must make its service-mode decision and select
 * its automatic LAN/DNS publication behavior from the same NVRAM generation.
 * A separate checked service read followed by a second flags snapshot can
 * otherwise apply DHCPv6 lease data after the UI has changed IPv6 mode.
 */
static inline int
wan6_dhcp_callback_snapshot_read_with(
	const char *const *service_names, unsigned int service_count,
	int disabled_type, int first_enabled_type, int native_dhcp_type,
	int include_dns_settings,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context,
	struct wan6_dhcp_callback_snapshot *snapshot)
{
	struct wan6_dhcp_callback_snapshot candidate;
	char *service_value = NULL;
	char lan_auto_text[WAN6_DHCP_CALLBACK_FLAG_TEXT_SIZE];
	char dns_auto_text[WAN6_DHCP_CALLBACK_FLAG_TEXT_SIZE];
	int api_result, saved_errno, status, end_status;
	int flags[2];

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	snapshot->ipv6_type = disabled_type;
	memset(&candidate, 0, sizeof(candidate));
	candidate.ipv6_type = disabled_type;

	if (!service_names || service_count == 0 ||
	    (include_dns_settings != 0 && include_dns_settings != 1) ||
	    !begin_transaction || !get_value || !end_transaction)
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
	if (status == 0 && candidate.ipv6_type == native_dhcp_type) {
		flags[1] = 0;
		status = rc_wan_nvram_copy_value(
			get_value, context, "ip6_lan_auto", lan_auto_text,
			sizeof(lan_auto_text));
		if (status == 0)
			status = rc_wan_nvram_parse_int_value(lan_auto_text, &flags[0]);
		if (status == 0 && include_dns_settings) {
			status = rc_wan_nvram_copy_value(
				get_value, context, "ip6_dns_auto", dns_auto_text,
				sizeof(dns_auto_text));
			if (status == 0)
				status = rc_wan_nvram_parse_int_value(dns_auto_text, &flags[1]);
		}
		if (status == 0)
			status = wan6_dhcp_flags_validate(
				flags, include_dns_settings ? 2U : 1U);
		if (status == 0) {
			candidate.lan6_auto = flags[0];
			candidate.dns6_auto = flags[1];
		}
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

/*
 * Resolver refresh may acquire the DNSMasq lifecycle lock. The IPv6 restart
 * path takes that lock before stopping dhcp6c, so a callback must release its
 * session fence before it can wait for resolver/DNSMasq reconciliation.
 */
static inline int
wan6_dhcp_callback_refresh_dns_after_unlock(int refresh_required,
					    int unlock_status)
{
	return refresh_required != 0 && unlock_status == 0;
}

#endif /* PADAVAN_WAN6_DHCP_CALLBACK_SNAPSHOT_POLICY_H */
