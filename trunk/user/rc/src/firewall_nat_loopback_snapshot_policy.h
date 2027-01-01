#ifndef PADAVAN_FIREWALL_NAT_LOOPBACK_SNAPSHOT_POLICY_H
#define PADAVAN_FIREWALL_NAT_LOOPBACK_SNAPSHOT_POLICY_H

#include <errno.h>
#include <string.h>

#include "wan_nvram_status_policy.h"

struct firewall_nat_loopback_snapshot {
	char lan_ipaddr[16];
	char lan_netmask[16];
	int enabled;
};

typedef int (*firewall_nat_loopback_address_safe_fn)(const char *address);

/*
 * Capture the LAN address, mask and hairpin selector as one NVRAM generation.
 * The mask and selector are intentionally read only when a valid LAN address
 * enables the legacy loopback rule path. Missing values retain empty/disabled
 * defaults; backend, truncation and transaction-close failures invalidate the
 * whole snapshot.
 */
static inline int
firewall_nat_loopback_snapshot_read(
	int nat_enabled,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction,
	firewall_nat_loopback_address_safe_fn address_is_safe,
	void *context,
	struct firewall_nat_loopback_snapshot *snapshot)
{
	struct firewall_nat_loopback_snapshot result;
	char *ip_value = NULL;
	char *loopback_value = NULL;
	int begin_result, saved_errno, status, end_result, end_status;
	int api_result;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	if ((nat_enabled != 0 && nat_enabled != 1) ||
	    !begin_transaction || !get_value || !end_transaction ||
	    !address_is_safe)
		return EINVAL;
	if (!nat_enabled)
		return 0;

	memset(&result, 0, sizeof(result));
	errno = 0;
	begin_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(begin_result, saved_errno);
	if (status != 0) {
		errno = status;
		return status;
	}

	errno = 0;
	api_result = get_value(context, "lan_ipaddr", &ip_value);
	saved_errno = errno;
	status = rc_wan_nvram_read_status(api_result, saved_errno);
	if (status == 0 && api_result == 0 && ip_value != NULL)
		status = EIO;
	else if (status == 0 && api_result == 1 && ip_value == NULL)
		status = EIO;

	if (status == 0 && api_result == 1 &&
	    address_is_safe(ip_value)) {
		size_t ip_length = strlen(ip_value);

		if (ip_length >= sizeof(result.lan_ipaddr)) {
			status = ENAMETOOLONG;
		} else {
			memcpy(result.lan_ipaddr, ip_value, ip_length + 1);
		}
		if (status == 0)
			status = rc_wan_nvram_copy_value(
				get_value, context, "lan_netmask",
				result.lan_netmask, sizeof(result.lan_netmask));
		if (status == 0) {
			errno = 0;
			api_result = get_value(
				context, "nf_nat_loop", &loopback_value);
			saved_errno = errno;
			status = rc_wan_nvram_read_status(
				api_result, saved_errno);
			if (status == 0 && api_result == 0 &&
			    loopback_value != NULL)
				status = EIO;
			else if (status == 0 && api_result == 1 &&
				 loopback_value == NULL)
				status = EIO;
			else if (status == 0 && api_result == 1)
				result.enabled = strcmp(loopback_value, "1") == 0;
		}
	}

	errno = 0;
	end_result = end_transaction(context);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(end_result, saved_errno);
	if (status == 0)
		status = end_status;
	if (status != 0) {
		errno = status;
		return status;
	}

	*snapshot = result;
	return 0;
}

#endif /* PADAVAN_FIREWALL_NAT_LOOPBACK_SNAPSHOT_POLICY_H */
