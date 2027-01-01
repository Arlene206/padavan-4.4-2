#ifndef PADAVAN_VPN_SERVER_CONFIG_POLICY_H
#define PADAVAN_VPN_SERVER_CONFIG_POLICY_H

#include <ctype.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

/* NVRAM setters return zero on success; a failed ioctl/close must not be ignored. */
static inline int
vpn_server_config_write_status(int api_result, int saved_errno)
{
	if (api_result == 0)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}

/*
 * The VPN server is started unconditionally by PID 1. A missing enable key
 * means disabled; a failed NVRAM read must not be interpreted as permission
 * to start a remotely reachable service.
 */
static inline int
vpn_server_config_enable_status(int read_status, int read_errno,
                                const char *value, int *enabled)
{
	if (!enabled)
		return EINVAL;

	*enabled = 0;
	if (read_status < 0)
		return read_errno > 0 ? read_errno : EIO;
	if (read_status == 0)
		return 0;
	if (read_status != 1 || !value)
		return EIO;

	*enabled = strcmp(value, "1") == 0;
	return 0;
}

/*
 * Preserve the historical PPTP default for an absent type key, but reject
 * backend errors, malformed text and unsupported modes instead of silently
 * turning them into type 0.
 */
static inline int
vpn_server_config_type_status(int read_status, int read_errno,
                              const char *value, int *type)
{
	const char *cursor;
	char *end;
	long parsed;

	if (!type)
		return EINVAL;
	if (read_status < 0)
		return read_errno > 0 ? read_errno : EIO;
	if (read_status == 0) {
		*type = 0;
		return 0;
	}
	if (read_status != 1 || !value)
		return EIO;

	cursor = value;
	while (*cursor && isspace((unsigned char)*cursor))
		++cursor;
	if (!isdigit((unsigned char)*cursor))
		return EINVAL;
	while (isdigit((unsigned char)*cursor))
		++cursor;
	while (*cursor && isspace((unsigned char)*cursor))
		++cursor;
	if (*cursor)
		return EINVAL;

	errno = 0;
	parsed = strtol(value, &end, 10);
	if (errno == ERANGE)
		return ERANGE;
	if (end == value || parsed < 0 || parsed > 2)
		return EINVAL;

	*type = (int)parsed;
	return 0;
}


/*
 * Do not silently fall back to the PPTP backend when this firmware was built
 * without OpenVPN support. Type 2 is syntactically valid NVRAM, but starting
 * pptpd for it would expose the wrong service instead of failing closed.
 */
static inline int
vpn_server_config_type_supported(int type, int openvpn_available)
{
	if (openvpn_available != 0 && openvpn_available != 1)
		return EINVAL;
	if (type == 0 || type == 1)
		return 0;
	if (type == 2)
		return openvpn_available ? 0 : ENOTSUP;
	return EINVAL;
}


/*
 * Validate the VPN server enable flag and backend selector from one NVRAM
 * transaction. A disabled server has no backend, so vpns_type is irrelevant
 * and must not turn an otherwise-safe disabled state into a read failure.
 * Outputs are published only after the complete enabled configuration passes.
 */
static inline int
vpn_server_config_start_snapshot_status(int enable_read_status,
                                        int enable_read_errno,
                                        const char *enable_value,
                                        int type_read_status,
                                        int type_read_errno,
                                        const char *type_value,
                                        int openvpn_available,
                                        int *enabled, int *type)
{
	int parsed_enabled = 0, parsed_type = 0;
	int status;

	if (!enabled || !type)
		return EINVAL;
	status = vpn_server_config_enable_status(enable_read_status,
						 enable_read_errno,
						 enable_value, &parsed_enabled);
	if (status != 0)
		return status;
	if (!parsed_enabled) {
		*enabled = 0;
		*type = 0;
		return 0;
	}
	status = vpn_server_config_type_status(type_read_status,
					       type_read_errno,
					       type_value, &parsed_type);
	if (status != 0)
		return status;
	status = vpn_server_config_type_supported(parsed_type, openvpn_available);
	if (status != 0)
		return status;
	*enabled = parsed_enabled;
	*type = parsed_type;
	return 0;
}


/*
 * get_our_hostname() falls back to the product ID when the configured
 * computer name is invalid. Validate that fallback too before embedding it
 * as an unquoted token in the PPP options file.
 */
static inline int
vpn_server_config_hostname_status(const char *hostname)
{
	const unsigned char *cursor;
	size_t length;

	if (!hostname)
		return EINVAL;
	length = strlen(hostname);
	if (length == 0 || length > 255)
		return EINVAL;
	for (cursor = (const unsigned char *)hostname; *cursor; ++cursor) {
		if (!((*cursor >= 'a' && *cursor <= 'z') ||
		      (*cursor >= 'A' && *cursor <= 'Z') ||
		      (*cursor >= '0' && *cursor <= '9') ||
		      *cursor == '-' || *cursor == '_'))
			return EINVAL;
	}
	return 0;
}

/*
 * Checked bounded integer read for configuration values whose backend
 * failure must not silently become the legacy integer zero.
 */
static inline int
vpn_server_config_int_status(int read_status, int read_errno,
                             const char *value, int default_value,
                             int minimum, int maximum, int *result)
{
	const char *cursor;
	char *end;
	long parsed;

	if (!result || minimum > maximum ||
	    default_value < minimum || default_value > maximum)
		return EINVAL;
	if (read_status < 0)
		return read_errno > 0 ? read_errno : EIO;
	if (read_status == 0) {
		*result = default_value;
		return 0;
	}
	if (read_status != 1 || !value)
		return EIO;

	cursor = value;
	while (*cursor && isspace((unsigned char)*cursor))
		++cursor;
	if (!*cursor) {
		*result = default_value;
		return 0;
	}
	if (!isdigit((unsigned char)*cursor))
		return EINVAL;
	while (isdigit((unsigned char)*cursor))
		++cursor;
	while (*cursor && isspace((unsigned char)*cursor))
		++cursor;
	if (*cursor)
		return EINVAL;

	errno = 0;
	parsed = strtol(value, &end, 10);
	if (errno == ERANGE)
		return ERANGE;
	if (end == value || parsed < minimum || parsed > maximum)
		return EINVAL;

	*result = (int)parsed;
	return 0;
}

/*
 * A configured VPN ACL username must identify one client unambiguously.
 * OpenVPN uses it as a CCD filename; PPP uses it as a CHAP identity. In
 * PPPD's chap-secrets file, the exact client name "*" is a wildcard matching
 * every peer, so it must never be accepted as one user's ACL identity. The
 * UI checks entries, but NVRAM can be edited independently of that form.
 */
static inline int
vpn_server_acl_usernames_unique(const char *const *usernames,
                                size_t count, size_t maximum_count)
{
        size_t i, j;

        if ((!usernames && count != 0) || count > maximum_count)
                return EINVAL;
        for (i = 0; i < count; ++i) {
                if (!usernames[i] || !usernames[i][0] ||
                    strcmp(usernames[i], "*") == 0)
                        return EINVAL;
                for (j = 0; j < i; ++j) {
                        if (strcmp(usernames[i], usernames[j]) == 0)
                                return EEXIST;
                }
        }
        return 0;
}

/*
 * Two authenticated PPP peers must not be assigned the same static remote
 * host address. Zero intentionally means dynamic assignment and may repeat.
 */
static inline int
vpn_server_acl_static_addresses_unique(const unsigned int *addresses,
				       size_t count, size_t maximum_count)
{
	size_t i, j;

	if ((!addresses && count != 0) || count > maximum_count)
		return EINVAL;

	for (i = 0; i < count; ++i) {
		if (addresses[i] == 0)
			continue;
		for (j = i + 1; j < count; ++j) {
			if (addresses[j] == addresses[i])
				return EADDRINUSE;
		}
	}
	return 0;
}

static inline int
vpn_server_pool_parse_ipv4(const char *value, uint32_t *address)
{
	struct in_addr parsed;
	if (!value || !address || inet_pton(AF_INET, value, &parsed) != 1)
		return EINVAL;
	*address = ntohl(parsed.s_addr);
	return 0;
}

static inline int
vpn_server_pool_validate_lan(uint32_t lan_address, uint32_t lan_mask,
			     uint32_t *network, uint32_t *broadcast)
{
	uint32_t host_mask, host_address;
	if (!network || !broadcast || lan_mask == 0)
		return EINVAL;
	host_mask = ~lan_mask;
	if (host_mask < 3 || (host_mask & (host_mask + 1)) != 0)
		return EINVAL;
	*network = lan_address & lan_mask;
	*broadcast = *network | host_mask;
	host_address = lan_address & host_mask;
	if (host_address == 0 || host_address == host_mask)
		return EINVAL;
	return 0;
}

static inline int
vpn_server_pool_resolve_lan(uint32_t lan_address, uint32_t lan_mask,
			    int configured_start, int configured_end,
			    int maximum_clients, uint32_t *local_address,
			    uint32_t *result_mask, uint32_t *client_start,
			    uint32_t *client_end)
{
	uint32_t network, broadcast, host_mask, gateway_offset;
	unsigned int start, end, last_host;
	int status;
	if (!local_address || !result_mask || !client_start || !client_end ||
	    maximum_clients < 1 || configured_start < 1 ||
	    configured_start > 254 || configured_end < 2 ||
	    configured_end > 254 || configured_start >= configured_end ||
	    configured_end - configured_start > maximum_clients)
		return EINVAL;
	status = vpn_server_pool_validate_lan(lan_address, lan_mask,
					      &network, &broadcast);
	if (status != 0)
		return status;
	host_mask = ~lan_mask;
	last_host = host_mask - 1;
	start = (unsigned int)configured_start;
	end = (unsigned int)configured_end;
	if (start >= last_host)
		start = last_host - 1;
	if (end > last_host)
		end = last_host;
	if (end <= start)
		end = start + 1;
	if (start < 1 || end > last_host || start >= end ||
	    end - start > (unsigned int)maximum_clients)
		return EINVAL;
	gateway_offset = lan_address & host_mask;
	if (gateway_offset >= start && gateway_offset <= end)
		return EADDRINUSE;
	*local_address = network | start;
	*result_mask = lan_mask;
	*client_start = start + 1;
	*client_end = end;
	return 0;
}

static inline int
vpn_server_pool_resolve_virtual(uint32_t virtual_address,
				uint32_t lan_address, uint32_t lan_mask,
				int maximum_clients, uint32_t *local_address,
				uint32_t *result_mask, uint32_t *client_start,
				uint32_t *client_end)
{
	uint32_t lan_network, lan_broadcast, virtual_network, virtual_broadcast;
	unsigned int first, second;
	int status;
	if (!local_address || !result_mask || !client_start || !client_end ||
	    maximum_clients < 1 || maximum_clients > 50)
		return EINVAL;
	status = vpn_server_pool_validate_lan(lan_address, lan_mask,
					      &lan_network, &lan_broadcast);
	if (status != 0)
		return status;
	first = (virtual_address >> 24) & 0xff;
	second = (virtual_address >> 16) & 0xff;
	if (!(first == 10 ||
	      (first == 172 && second >= 16 && second <= 31) ||
	      (first == 192 && second == 168)))
		return EINVAL;
	virtual_network = virtual_address & 0xffffff00U;
	virtual_broadcast = virtual_network | 0xffU;
	if (virtual_network <= lan_broadcast &&
	    virtual_broadcast >= lan_network)
		return EADDRINUSE;
	*local_address = virtual_network | 1U;
	*result_mask = 0xffffff00U;
	*client_start = 2U;
	*client_end = (uint32_t)maximum_clients + 1U;
	return 0;
}

static inline int
vpn_server_route_netmask_status(uint32_t mask)
{
	uint32_t host_mask;

	if (mask == 0)
		return EINVAL;
	host_mask = ~mask;
	if ((host_mask & (host_mask + 1U)) != 0)
		return EINVAL;
	return 0;
}

static inline int
vpn_server_xl2tpd_should_be_in_stop_set(int vpn_enabled, int vpn_type,
					int l2tp_server_enabled)
{
	return (vpn_enabled && vpn_type == 1) || l2tp_server_enabled;
}

#endif /* PADAVAN_VPN_SERVER_CONFIG_POLICY_H */
