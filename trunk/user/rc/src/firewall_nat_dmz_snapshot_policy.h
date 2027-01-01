#ifndef PADAVAN_FIREWALL_NAT_DMZ_SNAPSHOT_POLICY_H
#define PADAVAN_FIREWALL_NAT_DMZ_SNAPSHOT_POLICY_H

#include <errno.h>
#include <string.h>

#include "firewall_nvram_match_policy.h"
#include "wan_nvram_status_policy.h"

struct firewall_nat_dmz_snapshot {
	int nat_enabled;
	char dmz_ip[16];
};

/* Snapshot the NAT selector and conditional DMZ target as one generation. */
static inline int
firewall_nat_dmz_snapshot_read(
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction,
	void *context,
	struct firewall_nat_dmz_snapshot *snapshot)
{
	struct firewall_nat_dmz_snapshot candidate;
	char *nat_value = NULL, *dmz_value = NULL;
	int api_result, saved_errno, status, end_result, end_status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	if (!begin_transaction || !get_value || !end_transaction)
		return EINVAL;
	memset(&candidate, 0, sizeof(candidate));

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0) {
		errno = status;
		return status;
	}

	errno = 0;
	api_result = get_value(context, "wan_nat_x", &nat_value);
	saved_errno = errno;
	status = firewall_nvram_match_status(
		api_result, saved_errno, nat_value, "1", 0,
		&candidate.nat_enabled);
	if (status == 0 && candidate.nat_enabled) {
		errno = 0;
		api_result = get_value(context, "dmz_ip", &dmz_value);
		saved_errno = errno;
		status = firewall_nvram_optional_ipv4_copy_status(
			api_result, saved_errno, dmz_value, candidate.dmz_ip,
			sizeof(candidate.dmz_ip));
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
	*snapshot = candidate;
	return 0;
}

#endif /* PADAVAN_FIREWALL_NAT_DMZ_SNAPSHOT_POLICY_H */
