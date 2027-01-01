#ifndef PADAVAN_FIREWALL_WAN_IPV4_SNAPSHOT_POLICY_H
#define PADAVAN_FIREWALL_WAN_IPV4_SNAPSHOT_POLICY_H

#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "wan_nvram_status_policy.h"

#define FIREWALL_WAN_IPV4_ADDRESS_SIZE 16
#define FIREWALL_WAN_IPV4_PROTO_SIZE 32
#define FIREWALL_WAN_IPV4_KEY_SIZE 32

struct firewall_wan_ipv4_snapshot {
	char ipaddr[FIREWALL_WAN_IPV4_ADDRESS_SIZE];
	char proto[FIREWALL_WAN_IPV4_PROTO_SIZE];
};

/*
 * The firewall's WAN IPv4 address and protocol jointly select address- and
 * protocol-specific rules. Read both keys from one committed NVRAM generation
 * so a concurrent WAN-mode transition cannot pair a stale address with a new
 * protocol (or vice versa).
 */
static inline int
firewall_wan_ipv4_snapshot_read(
	int unit,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction,
	void *context,
	struct firewall_wan_ipv4_snapshot *snapshot)
{
	struct firewall_wan_ipv4_snapshot candidate;
	struct rc_wan_nvram_snapshot_field fields[2];
	char ipaddr_name[FIREWALL_WAN_IPV4_KEY_SIZE];
	char proto_name[FIREWALL_WAN_IPV4_KEY_SIZE];
	int length, status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	if (unit < 0 || !begin_transaction || !get_value ||
	    !end_transaction)
		return EINVAL;

	memset(&candidate, 0, sizeof(candidate));
	length = snprintf(ipaddr_name, sizeof(ipaddr_name),
			  "wan%d_ipaddr", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(ipaddr_name))
		return ENAMETOOLONG;

	length = snprintf(proto_name, sizeof(proto_name),
			  "wan%d_proto", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(proto_name))
		return ENAMETOOLONG;

	fields[0].param_name = ipaddr_name;
	fields[0].destination = candidate.ipaddr;
	fields[0].destination_size = sizeof(candidate.ipaddr);
	fields[1].param_name = proto_name;
	fields[1].destination = candidate.proto;
	fields[1].destination_size = sizeof(candidate.proto);

	status = rc_wan_nvram_copy_snapshot(
		fields, 2, begin_transaction, get_value, end_transaction, context);
	if (status != 0) {
		errno = status;
		return status;
	}

	*snapshot = candidate;
	return 0;
}

#endif /* PADAVAN_FIREWALL_WAN_IPV4_SNAPSHOT_POLICY_H */
