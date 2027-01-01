#ifndef PADAVAN_FIREWALL_LAN_IPV4_SNAPSHOT_POLICY_H
#define PADAVAN_FIREWALL_LAN_IPV4_SNAPSHOT_POLICY_H

#include <errno.h>
#include <string.h>

#include "wan_nvram_status_policy.h"

struct firewall_lan_ipv4_snapshot {
	char lan_ipaddr[16];
	char lan_netmask[16];
};

/* Keep the LAN address and netmask from the same committed NVRAM generation. */
static inline int
firewall_lan_ipv4_snapshot_read(
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction,
	void *context,
	struct firewall_lan_ipv4_snapshot *snapshot)
{
	struct firewall_lan_ipv4_snapshot result;
	struct rc_wan_nvram_snapshot_field fields[2];
	int status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	if (!begin_transaction || !get_value || !end_transaction)
		return EINVAL;

	memset(&result, 0, sizeof(result));
	fields[0].param_name = "lan_ipaddr";
	fields[0].destination = result.lan_ipaddr;
	fields[0].destination_size = sizeof(result.lan_ipaddr);
	fields[1].param_name = "lan_netmask";
	fields[1].destination = result.lan_netmask;
	fields[1].destination_size = sizeof(result.lan_netmask);

	status = rc_wan_nvram_copy_snapshot(
		fields, 2, begin_transaction, get_value, end_transaction, context);
	if (status != 0) {
		errno = status;
		return status;
	}

	*snapshot = result;
	return 0;
}

#endif /* PADAVAN_FIREWALL_LAN_IPV4_SNAPSHOT_POLICY_H */
