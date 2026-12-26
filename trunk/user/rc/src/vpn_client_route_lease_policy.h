#ifndef PADAVAN_VPN_CLIENT_ROUTE_LEASE_POLICY_H
#define PADAVAN_VPN_CLIENT_ROUTE_LEASE_POLICY_H

#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#include "route_status_policy.h"
#include "vpn_client_callback_policy.h"
#include "vpn_client_nvram_policy.h"

#define VPN_CLIENT_ROUTE_LEASE_DIRECTORY "/tmp/vpnc"
#define VPN_CLIENT_ROUTE_LEASE_FILE VPN_CLIENT_ROUTE_LEASE_DIRECTORY "/route.lease"
#define VPN_CLIENT_ROUTE_LEASE_LINE_SIZE 128
#define VPN_CLIENT_ROUTE_IFNAME_SIZE 16
#define VPN_CLIENT_ROUTE_IPV4_SIZE 16

struct vpn_client_route_lease_record {
	char ifname[VPN_CLIENT_ROUTE_IFNAME_SIZE];
	char gateway[VPN_CLIENT_ROUTE_IPV4_SIZE];
	unsigned int default_route;
	unsigned int remote_route;
	char remote_network[VPN_CLIENT_ROUTE_IPV4_SIZE];
	char remote_netmask[VPN_CLIENT_ROUTE_IPV4_SIZE];
};

typedef int (*vpn_client_route_lease_operation_fn)(
	void *context, const char *ifname, const char *destination,
	const char *gateway, const char *netmask, int add);

static inline int
vpn_client_route_lease_ipv4_valid(const char *value)
{
	struct in_addr address;

	return value && inet_pton(AF_INET, value, &address) == 1;
}

/* IPv4 route masks must be contiguous ones followed by zeroes. */
static inline int
vpn_client_route_lease_ipv4_netmask_valid(const char *value)
{
	struct in_addr address;
	unsigned int mask;

	if (!value || inet_pton(AF_INET, value, &address) != 1)
		return 0;
	mask = ntohl(address.s_addr);
	return (mask | (mask - 1U)) == 0xffffffffU;
}

/* LAN addresses used for subnet overlap must have a contiguous mask. */
static inline int
vpn_client_route_lease_lan_config_status(const char *address,
                                         const char *netmask)
{
	if (!vpn_client_route_lease_ipv4_valid(address) ||
	    !vpn_client_route_lease_ipv4_netmask_valid(netmask)) {
		errno = EINVAL;
		return EINVAL;
	}
	return 0;
}

/* vpnc_dgw is a boolean selector; malformed values must not silently
 * disable the VPN default route and create an incomplete connected session. */
static inline int
vpn_client_route_lease_default_route_config_status(const char *value,
						    int *enabled)
{
	int status;

	if (!value || !enabled) {
		errno = EINVAL;
		return EINVAL;
	}
	*enabled = 0;
	status = vpn_client_nvram_read_bool_status(1, 0, value, 0, enabled);
	if (status != 0)
		errno = status;
	return status;
}

/* A missing remote subnet is optional only when both selectors are empty.
 * Partial or malformed pairs must not be mistaken for 'no route'. */
static inline int
vpn_client_route_lease_remote_config_status(const char *network,
                                            const char *netmask,
                                            int *configured)
{
	if (!configured) {
		errno = EINVAL;
		return EINVAL;
	}
	*configured = 0;
	if (!network || !netmask) {
		errno = EINVAL;
		return EINVAL;
	}
	if (!network[0] && !netmask[0])
		return 0;
	if (!vpn_client_route_lease_ipv4_valid(network) ||
	    !vpn_client_route_lease_ipv4_netmask_valid(netmask)) {
		errno = EINVAL;
		return EINVAL;
	}
	*configured = 1;
	return 0;
}

/* Empty route intents are valid journal records for callback ownership. */
static inline int
vpn_client_route_lease_has_routes(
	const struct vpn_client_route_lease_record *record)
{
	return record &&
		(record->default_route != 0U || record->remote_route != 0U);
}

static inline int
vpn_client_route_lease_record_valid(
	const struct vpn_client_route_lease_record *record)
{
	if (!record ||
	    !memchr(record->ifname, '\0', sizeof(record->ifname)) ||
	    !memchr(record->gateway, '\0', sizeof(record->gateway)) ||
	    !memchr(record->remote_network, '\0', sizeof(record->remote_network)) ||
	    !memchr(record->remote_netmask, '\0', sizeof(record->remote_netmask)) ||
	    !vpn_client_callback_interface_is_valid(record->ifname) ||
	    !vpn_client_route_lease_ipv4_valid(record->gateway) ||
	    record->default_route > 1U || record->remote_route > 1U)
		return 0;

	if (record->remote_route)
		return vpn_client_route_lease_ipv4_valid(record->remote_network) &&
			vpn_client_route_lease_ipv4_netmask_valid(record->remote_netmask);

	return strcmp(record->remote_network, "0.0.0.0") == 0 &&
		strcmp(record->remote_netmask, "0.0.0.0") == 0;
}

static inline int
vpn_client_route_lease_format(
	const struct vpn_client_route_lease_record *record,
	char *line, size_t line_size)
{
	int length;

	if (!line || line_size == 0 ||
	    !vpn_client_route_lease_record_valid(record)) {
		errno = EINVAL;
		return -1;
	}
	length = snprintf(line, line_size, "VCL1 %s %s %u %u %s %s\n",
			  record->ifname, record->gateway,
			  record->default_route, record->remote_route,
			  record->remote_network, record->remote_netmask);
	if (length < 0 || (size_t)length >= line_size) {
		errno = EOVERFLOW;
		return -1;
	}
	return length;
}

static inline int
vpn_client_route_lease_parse(
	const char *line, size_t line_length,
	struct vpn_client_route_lease_record *record)
{
	char copy[VPN_CLIENT_ROUTE_LEASE_LINE_SIZE];
	char canonical[VPN_CLIENT_ROUTE_LEASE_LINE_SIZE];
	char version[5], ifname[VPN_CLIENT_ROUTE_IFNAME_SIZE];
	char gateway[VPN_CLIENT_ROUTE_IPV4_SIZE];
	char network[VPN_CLIENT_ROUTE_IPV4_SIZE];
	char netmask[VPN_CLIENT_ROUTE_IPV4_SIZE];
	char extra;
	unsigned int default_route, remote_route;
	struct vpn_client_route_lease_record parsed;
	size_t i;
	int fields, canonical_length;

	if (!line || !record || line_length < 8 ||
	    line_length >= sizeof(copy) || line[line_length - 1] != '\n') {
		errno = EINVAL;
		return -1;
	}
	for (i = 0; i + 1 < line_length; ++i) {
		unsigned char ch = (unsigned char)line[i];
		if (ch == '\0' || ch == '\r' || ch == '\t' ||
		    ch < 0x20 || ch == 0x7f) {
			errno = EINVAL;
			return -1;
		}
	}
	memcpy(copy, line, line_length);
	copy[line_length - 1] = '\0';
	fields = sscanf(copy, "%4s %15s %15s %u %u %15s %15s%c",
			version, ifname, gateway, &default_route,
			&remote_route, network, netmask, &extra);
	if (fields != 7 || strcmp(version, "VCL1") != 0 ||
	    default_route > 1U || remote_route > 1U) {
		errno = EINVAL;
		return -1;
	}
	memset(&parsed, 0, sizeof(parsed));
	memcpy(parsed.ifname, ifname, strlen(ifname) + 1);
	memcpy(parsed.gateway, gateway, strlen(gateway) + 1);
	parsed.default_route = default_route;
	parsed.remote_route = remote_route;
	memcpy(parsed.remote_network, network, strlen(network) + 1);
	memcpy(parsed.remote_netmask, netmask, strlen(netmask) + 1);
	if (!vpn_client_route_lease_record_valid(&parsed)) {
		errno = EINVAL;
		return -1;
	}
	canonical_length = vpn_client_route_lease_format(
		&parsed, canonical, sizeof(canonical));
	if (canonical_length < 0 ||
	    (size_t)canonical_length != line_length ||
	    memcmp(canonical, line, line_length) != 0) {
		errno = EINVAL;
		return -1;
	}
	*record = parsed;
	return 0;
}

/* Continue across independent routes after an error; the caller retains the
 * lease file so a subsequent stop can retry every exact route intent. */
static inline int
vpn_client_route_lease_apply(
	const struct vpn_client_route_lease_record *record, int add,
	vpn_client_route_lease_operation_fn operation, void *context)
{
	static const char *const default_destinations[2] = {
		"0.0.0.0", "128.0.0.0"
	};
	static const char default_netmask[] = "128.0.0.0";
	size_t i;
	int status = 0, operation_status;

	if (!vpn_client_route_lease_record_valid(record) ||
	    !operation || (add != 0 && add != 1)) {
		errno = EINVAL;
		return EINVAL;
	}
	if (record->default_route) {
		for (i = 0; i < 2; ++i) {
			operation_status = operation(
				context, record->ifname, default_destinations[i],
				record->gateway, default_netmask, add);
			if (add)
				operation_status = route_status_idempotent_add(operation_status);
			else
				operation_status = route_status_idempotent_delete(operation_status);
			status = route_status_accumulate(status, operation_status);
		}
	}
	if (record->remote_route) {
		operation_status = operation(
			context, record->ifname, record->remote_network,
			record->gateway, record->remote_netmask, add);
		if (add)
			operation_status = route_status_idempotent_add(operation_status);
		else
			operation_status = route_status_idempotent_delete(operation_status);
		status = route_status_accumulate(status, operation_status);
	}
	return status;
}

#endif /* PADAVAN_VPN_CLIENT_ROUTE_LEASE_POLICY_H */
