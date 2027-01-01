/*
 * Keep the interface, gateway and source hardware address used by the WAN
 * gateway ARP monitor in one NVRAM generation. These fields are consumed as
 * one packet identity; independent nvram_get calls can otherwise combine an
 * old gateway with a newly configured egress interface or source MAC.
 */
#ifndef DETECT_WAN_ARP_CONFIG_POLICY_H
#define DETECT_WAN_ARP_CONFIG_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

#include "wan_nvram_status_policy.h"

static inline int
detect_wan_arp_config_snapshot(
	int ap_mode, const char *bridge_ifname,
	char *interface_name, size_t interface_name_size,
	char *gateway, size_t gateway_size,
	char *hardware_address, size_t hardware_address_size,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context)
{
	static const char *const wan_names[3] = {
		"wan0_ifname", "wan0_gateway", "wan0_hwaddr"
	};
	static const char *const ap_names[2] = {
		"lan_gateway_t", "lan_hwaddr"
	};
	struct rc_wan_nvram_snapshot_field fields[3];
	size_t bridge_length;
	unsigned int count;
	int status;

	if (!interface_name || !gateway || !hardware_address ||
	    interface_name_size == 0 || gateway_size == 0 ||
	    hardware_address_size == 0)
		return EINVAL;

	interface_name[0] = '\0';
	gateway[0] = '\0';
	hardware_address[0] = '\0';

	if ((ap_mode != 0 && ap_mode != 1) ||
	    !begin_transaction || !get_value || !end_transaction)
		return EINVAL;

	if (ap_mode) {
		if (!bridge_ifname || !bridge_ifname[0])
			return EINVAL;
		bridge_length = strlen(bridge_ifname);
		if (bridge_length >= interface_name_size)
			return ENAMETOOLONG;
		memcpy(interface_name, bridge_ifname, bridge_length + 1);

		fields[0].param_name = ap_names[0];
		fields[0].destination = gateway;
		fields[0].destination_size = gateway_size;
		fields[1].param_name = ap_names[1];
		fields[1].destination = hardware_address;
		fields[1].destination_size = hardware_address_size;
		count = 2;
	} else {
		fields[0].param_name = wan_names[0];
		fields[0].destination = interface_name;
		fields[0].destination_size = interface_name_size;
		fields[1].param_name = wan_names[1];
		fields[1].destination = gateway;
		fields[1].destination_size = gateway_size;
		fields[2].param_name = wan_names[2];
		fields[2].destination = hardware_address;
		fields[2].destination_size = hardware_address_size;
		count = 3;
	}

	status = rc_wan_nvram_copy_snapshot(
		fields, count, begin_transaction, get_value,
		end_transaction, context);
	if (status != 0) {
		interface_name[0] = '\0';
		gateway[0] = '\0';
		hardware_address[0] = '\0';
	}
	return status;
}

#endif /* DETECT_WAN_ARP_CONFIG_POLICY_H */
