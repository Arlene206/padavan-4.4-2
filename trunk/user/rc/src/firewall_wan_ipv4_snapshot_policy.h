#ifndef PADAVAN_FIREWALL_WAN_IPV4_SNAPSHOT_POLICY_H
#define PADAVAN_FIREWALL_WAN_IPV4_SNAPSHOT_POLICY_H
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "wan_nvram_status_policy.h"
#define FIREWALL_WAN_IPV4_ADDRESS_SIZE 16
#define FIREWALL_WAN_IPV4_PROTO_SIZE 32
#define FIREWALL_WAN_IPV4_INTERFACE_SIZE 16
#define FIREWALL_WAN_IPV4_SELECTOR_SIZE 16
#define FIREWALL_WAN_IPV4_KEY_SIZE 32
struct firewall_wan_ipv4_snapshot {
	char ipaddr[FIREWALL_WAN_IPV4_ADDRESS_SIZE];
	char man_ipaddr[FIREWALL_WAN_IPV4_ADDRESS_SIZE];
	char proto[FIREWALL_WAN_IPV4_PROTO_SIZE];
	char man_ifname[FIREWALL_WAN_IPV4_INTERFACE_SIZE];
	char wan_ifname[FIREWALL_WAN_IPV4_INTERFACE_SIZE];
	char pppoe_man[FIREWALL_WAN_IPV4_SELECTOR_SIZE];
};
/* These values jointly select IPv4 firewall WAN/MAN rules. Read them from
 * one committed NVRAM generation so a concurrent WAN transition cannot mix
 * the WAN address, MAN endpoint address, protocol, interface identity or
 * PPPoE-MAN selector.
 *
 * Keep the selector as bounded text: legacy behavior parses it only when the
 * PPPoE manual-interface branch is active. */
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
	struct rc_wan_nvram_snapshot_field fields[6];
	char ipaddr_name[FIREWALL_WAN_IPV4_KEY_SIZE];
	char proto_name[FIREWALL_WAN_IPV4_KEY_SIZE];
	char man_ifname_name[FIREWALL_WAN_IPV4_KEY_SIZE];
	char wan_ifname_name[FIREWALL_WAN_IPV4_KEY_SIZE];
	char pppoe_man_name[FIREWALL_WAN_IPV4_KEY_SIZE];
	int length, status;
	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	if (unit < 0 || !begin_transaction || !get_value || !end_transaction)
		return EINVAL;
	memset(&candidate, 0, sizeof(candidate));
	length = snprintf(ipaddr_name, sizeof(ipaddr_name), "wan%d_ipaddr", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(ipaddr_name))
		return ENAMETOOLONG;
	length = snprintf(proto_name, sizeof(proto_name), "wan%d_proto", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(proto_name))
		return ENAMETOOLONG;
	length = snprintf(man_ifname_name, sizeof(man_ifname_name), "wan%d_ifname", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(man_ifname_name))
		return ENAMETOOLONG;
	length = snprintf(wan_ifname_name, sizeof(wan_ifname_name), "wan%d_ifname_t", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(wan_ifname_name))
		return ENAMETOOLONG;
	length = snprintf(pppoe_man_name, sizeof(pppoe_man_name), "wan%d_pppoe_man", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(pppoe_man_name))
		return ENAMETOOLONG;
	fields[0].param_name = ipaddr_name;
	fields[0].destination = candidate.ipaddr;
	fields[0].destination_size = sizeof(candidate.ipaddr);
	fields[1].param_name = proto_name;
	fields[1].destination = candidate.proto;
	fields[1].destination_size = sizeof(candidate.proto);
	fields[2].param_name = man_ifname_name;
	fields[2].destination = candidate.man_ifname;
	fields[2].destination_size = sizeof(candidate.man_ifname);
	fields[3].param_name = wan_ifname_name;
	fields[3].destination = candidate.wan_ifname;
	fields[3].destination_size = sizeof(candidate.wan_ifname);
	fields[4].param_name = pppoe_man_name;
	fields[4].destination = candidate.pppoe_man;
	fields[4].destination_size = sizeof(candidate.pppoe_man);
	fields[5].param_name = "wanx_ipaddr";
	fields[5].destination = candidate.man_ipaddr;
	fields[5].destination_size = sizeof(candidate.man_ipaddr);
	status = rc_wan_nvram_copy_snapshot(
		fields, (unsigned int)(sizeof(fields) / sizeof(fields[0])),
		begin_transaction, get_value, end_transaction, context);
	if (status != 0) {
		errno = status;
		return status;
	}
	*snapshot = candidate;
	return 0;
}
#endif /* PADAVAN_FIREWALL_WAN_IPV4_SNAPSHOT_POLICY_H */
