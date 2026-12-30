/*
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <errno.h>
#include <syslog.h>
#include <ctype.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <net/if.h>

#include "rc.h"
#include "service_start_status.h"
#include "lan_addr6_reload_policy.h"
#include "lan6_reset_snapshot_policy.h"
#include "wan_nvram_status_policy.h"

#if defined (USE_IPV6)

#define LAN6_RESET_ADDRESS_SIZE (INET6_ADDRSTRLEN + 5)
#define LAN6_RESET_INTEGER_SIZE 32
#define LAN6_RESET_AUTO_SIZE 16

struct lan6_reset_snapshot {
	int ipv6_type;
	int is_static;
	int prefix_size;
	char address[LAN6_RESET_ADDRESS_SIZE];
};

static int
lan6_snapshot_transaction_begin(void *context)
{
	return nvram_transaction_begin((struct nvram_transaction *)context);
}

static int
lan6_snapshot_transaction_get(void *context, const char *param_name,
			      char **value)
{
	if (!context || !param_name || !value) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_get((struct nvram_transaction *)context,
				     param_name, value);
}

static int
lan6_snapshot_transaction_end(void *context)
{
	return nvram_transaction_end((struct nvram_transaction *)context);
}

static int
lan6_read_config_value_status(const char *param_name, char *value,
			      size_t value_size)
{
	struct rc_wan_nvram_snapshot_field field;
	struct nvram_transaction transaction;
	int status;

	if (!param_name || !param_name[0] || !value || value_size == 0)
		return EINVAL;
	field.param_name = param_name;
	field.destination = value;
	field.destination_size = value_size;
	status = rc_wan_nvram_copy_snapshot(
		&field, 1, lan6_snapshot_transaction_begin,
		lan6_snapshot_transaction_get, lan6_snapshot_transaction_end,
		&transaction);
	return status;
}


/*
 * Resolve static/dynamic mode and its address/prefix size from one NVRAM
 * generation. A failed read or transaction close aborts before reset writes
 * lan_addr6, preventing a transient backend error from erasing valid state.
 */
static int
lan6_read_reset_snapshot(struct lan6_reset_snapshot *snapshot)
{
	static const char *const service_names[5] = {
		"static", "dhcp6", "6in4", "6to4", "6rd"
	};
	struct nvram_transaction transaction;
	char auto_value[LAN6_RESET_AUTO_SIZE] = {0};
	char address[LAN6_RESET_ADDRESS_SIZE] = {0};
	char size_text[LAN6_RESET_INTEGER_SIZE] = {0};
	int disabled, excluded, forced_static, status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	snapshot->ipv6_type = IPV6_DISABLED;

	status = lan6_reset_snapshot_read_with(
		service_names,
		(unsigned int)(sizeof(service_names) / sizeof(service_names[0])),
		IPV6_DISABLED, IPV6_NATIVE_STATIC,
		IPV6_NATIVE_STATIC, IPV6_6IN4, IPV6_6TO4, IPV6_6RD,
		"ip6_service", "ip6_lan_auto", "ip6_lan_addr", "ip6_lan_size",
		lan6_snapshot_transaction_begin,
		lan6_snapshot_transaction_get,
		lan6_snapshot_transaction_end, &transaction,
		&snapshot->ipv6_type,
		auto_value, sizeof(auto_value), address, sizeof(address),
		size_text, sizeof(size_text));
	if (status != 0)
		return status;

	disabled = (snapshot->ipv6_type == IPV6_DISABLED);
	excluded = (snapshot->ipv6_type == IPV6_6TO4 ||
		    snapshot->ipv6_type == IPV6_6RD);
	forced_static = (snapshot->ipv6_type == IPV6_NATIVE_STATIC ||
			 snapshot->ipv6_type == IPV6_6IN4);
	status = rc_lan_addr6_static_mode_status(
		disabled, excluded, forced_static, 0, auto_value,
		&snapshot->is_static);
	if (status != 0 || !snapshot->is_static)
		return status;

	status = rc_lan_addr6_legacy_prefix_size(
		0, size_text, &snapshot->prefix_size);
	if (status != 0)
		return status;
	return rc_wan_nvram_copy_text(
		address, snapshot->address, sizeof(snapshot->address));
}


static int
lan6_read_service_option_snapshot(const char *option_key, char *value,
				  size_t value_size, int *ipv6_type)
{
	static const char *const service_names[5] = {
		"static", "dhcp6", "6in4", "6to4", "6rd"
	};
	struct nvram_transaction transaction;

	return lan6_service_option_snapshot_read_with(
		service_names,
		(unsigned int)(sizeof(service_names) / sizeof(service_names[0])),
		IPV6_DISABLED, IPV6_NATIVE_STATIC,
		"ip6_service", option_key,
		lan6_snapshot_transaction_begin,
		lan6_snapshot_transaction_get,
		lan6_snapshot_transaction_end, &transaction,
		ipv6_type, value, value_size);
}

int reset_lan6_vars(void)
{
	int api_result, saved_errno, status;
		int parse_status, address_text_ok;
	struct in6_addr addr6;
	struct lan6_reset_snapshot snapshot;
	char addr6_text[INET6_ADDRSTRLEN];
	char addr6s[INET6_ADDRSTRLEN] = {0};

	status = lan6_read_reset_snapshot(&snapshot);
	if (status != 0) {
		errno = status;
		logmessage("LAN IPv6",
			   "cannot read complete LAN address configuration; preserving current state (status=%d)",
			   status);
		return status;
	}

	if (snapshot.is_static && snapshot.address[0]) {
		memset(&addr6, 0, sizeof(addr6));
		parse_status = ipv6_from_string(snapshot.address, &addr6);
		address_text_ok = (parse_status >= 0 &&
			inet_ntop(AF_INET6, &addr6, addr6_text, sizeof(addr6_text)) != NULL);
		status = rc_lan_addr6_reset_conversion_status(
			parse_status, address_text_ok, errno);
		if (status != 0) {
			errno = status;
			logmessage("LAN IPv6",
				   "cannot parse or convert configured LAN IPv6 address; preserving current NVRAM and bridge state (status=%d)",
				   status);
			return status;
		}
		errno = 0;
		if (rc_lan_addr6_format_prefix(
			addr6_text, snapshot.prefix_size,
			addr6s, sizeof(addr6s)) != 0) {
			status = errno > 0 ? errno : EIO;
			errno = status;
			logmessage("LAN IPv6",
				   "cannot format configured LAN IPv6 prefix; preserving current NVRAM and bridge state (status=%d)",
				   status);
			return status;
		}
	}

	errno = 0;
	api_result = nvram_set_temp("lan_addr6", addr6s);
	saved_errno = errno;
	status = rc_lan_addr6_nvram_write_status(api_result, saved_errno);
	if (status != 0) {
		errno = status;
		logmessage("LAN IPv6",
			   "cannot publish LAN address state to NVRAM (status=%d)",
			   status);
	}
	return status;
}

int get_lan_radv_enabled_status(int *enabled)
{
	char radv_value[16] = {0};
	int ipv6_type, status;

	if (!enabled)
		return EINVAL;
	*enabled = 0;
	status = lan6_read_service_option_snapshot(
		"ip6_lan_radv", radv_value, sizeof(radv_value), &ipv6_type);
	if (status != 0)
		return status;

	/* IPv6 disabled is a valid "no RA" state, not an NVRAM read error. */
	if (ipv6_type == IPV6_DISABLED)
		return 0;

	return rc_lan_addr6_radv_enabled_status(0, radv_value, enabled);
}

int is_lan_radv_on(void)
{
	char radv_value[16] = {0};
	int ipv6_type, status, enabled;

	status = lan6_read_service_option_snapshot(
		"ip6_lan_radv", radv_value, sizeof(radv_value), &ipv6_type);
	if (status != 0) {
		errno = status;
		logmessage("LAN IPv6",
			   "cannot read router advertisement configuration (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return -1;
	}
	if (ipv6_type == IPV6_DISABLED) {
		errno = EHOSTDOWN;
		return -1;
	}

	status = rc_lan_addr6_radv_enabled_status(0, radv_value, &enabled);
	if (status != 0) {
		errno = status;
		logmessage("LAN IPv6",
			   "cannot read router advertisement configuration (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return -1;
	}
	return enabled;
}

int is_lan_addr6_static(void)
{
	struct lan6_reset_snapshot snapshot;
	int status;

	status = lan6_read_reset_snapshot(&snapshot);
	if (status != 0) {
		errno = status;
		logmessage("LAN IPv6",
			   "cannot read LAN address mode snapshot (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return -1;
	}
	return snapshot.is_static;
}

int get_lan_dhcp6s_mode_status(int *mode)
{
	char mode_value[LAN6_RESET_INTEGER_SIZE] = {0};
	int ipv6_type, parsed_mode, status;

	if (!mode)
		return EINVAL;
	*mode = 0;
	status = lan6_read_service_option_snapshot(
		"ip6_lan_dhcp", mode_value, sizeof(mode_value), &ipv6_type);
	if (status != 0)
		return status;
	if (ipv6_type == IPV6_DISABLED)
		return EHOSTDOWN;

	status = rc_lan_addr6_legacy_integer_status(
		0, mode_value, &parsed_mode);
	if (status != 0)
		return status;
	/* 0=RA only, 1=stateless, 2=stateful, 3=stateful + SLAAC. */
	if (parsed_mode < 0 || parsed_mode > 3)
		return ERANGE;
	*mode = parsed_mode;
	return 0;
}

int get_lan_dhcp6s_mode(void)
{
	int mode, status;

	status = get_lan_dhcp6s_mode_status(&mode);
	if (status != 0) {
		errno = status;
		logmessage("LAN IPv6",
			   "cannot read DHCPv6 server mode (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return -1;
	}
	return mode;
}

int get_lan_dhcp6s_irt_status(int *irt)
{
	struct lan6_reset_snapshot snapshot;
	int status;

	if (!irt)
		return EINVAL;
	*irt = 600;
	status = lan6_read_reset_snapshot(&snapshot);
	if (status != 0)
		return status;
	if (snapshot.ipv6_type == IPV6_DISABLED)
		return EHOSTDOWN;

	return rc_lan_addr6_lifetime_status(0, snapshot.is_static, irt);
}

int get_lan_dhcp6s_irt(void)
{
	int irt, status;

	status = get_lan_dhcp6s_irt_status(&irt);
	if (status != 0) {
		errno = status;
		logmessage("LAN IPv6",
			   "cannot determine DHCPv6 information refresh time (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return -1;
	}
	return irt;
}

int get_lan_dhcp6s_prefix_size(void)
{
	int lan_size6 = 64;

#if 0
	/* dnsmasq support only prefix len 64 for construct case */
	if (is_lan_addr6_static() == 1)
		lan_size6 = nvram_safe_get_int("ip6_lan_size", 64, 48, 64);
#endif

	return lan_size6;
}

int store_lan_addr6(char *lan_addr6_new)
{
	char lan_addr6_old[LAN6_RESET_ADDRESS_SIZE] = {0};
	int api_result, saved_errno, status;

	if (!lan_addr6_new) {
		errno = EINVAL;
		return -1;
	}
	if (!lan_addr6_new[0])
		return 0;

	status = lan6_host_address_text_status(lan_addr6_new);
	if (status != 0) {
		errno = status;
		logmessage("LAN IPv6",
			   "refusing invalid LAN address before NVRAM publication (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return -1;
	}

	status = lan6_read_config_value_status(
		"lan_addr6", lan_addr6_old, sizeof(lan_addr6_old));
	if (status != 0) {
		errno = status;
		logmessage("LAN IPv6",
			   "cannot compare current LAN address before update (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return -1;
	}
	if (strcmp(lan_addr6_new, lan_addr6_old) != 0) {
		errno = 0;
		api_result = nvram_set_temp("lan_addr6", lan_addr6_new);
		saved_errno = errno;
		status = rc_lan_addr6_nvram_write_status(api_result, saved_errno);
		if (status != 0) {
			errno = status;
			logmessage("LAN IPv6",
				   "cannot publish updated LAN address to NVRAM (status=%d)",
				   status);
			rc_service_lifecycle_restore_errno(status);
			return -1;
		}
		return 1;
	}

	return 0;
}

static int
clear_lan_addr6_for_reload(void)
{
	return clear_if_addr6(IFNAME_BR);
}

static int
add_lan_addr6_for_reload(void *context)
{
	char *lan_addr6 = (char *)context;
	int command_status;

	if (!lan_addr6 || !lan_addr6[0]) {
		errno = EINVAL;
		return EINVAL;
	}

	/* Pass the NVRAM address as one argv element, never through a shell. */
	errno = 0;
	command_status = eval("ip", "-6", "addr", "add", lan_addr6, "dev", IFNAME_BR);
	return rc_service_eval_failure_errno(command_status, errno);
}


static int
restore_lan_addr6_for_reload(void *context)
{
	char *lan_addr6 = (char *)context;
	int command_status;

	if (!lan_addr6 || !lan_addr6[0]) {
		errno = EINVAL;
		return EINVAL;
	}

	/*
	 * BusyBox ip 1.24 supports "replace": recreate a cleared address or
	 * leave an identical still-present address in place after partial flush.
	 */
	errno = 0;
	command_status = eval("ip", "-6", "addr", "replace", lan_addr6, "dev", IFNAME_BR);
	return rc_service_eval_failure_errno(command_status, errno);
}

int reload_lan_addr6(void)
{
	char lan_addr6[LAN6_RESET_ADDRESS_SIZE] = {0};
	int ipv6_type = IPV6_DISABLED, status, recovery_status = 0;

	/*
	 * The address is meaningful only for the service selector in this same
	 * NVRAM generation. A concurrent disable yields an empty snapshot and
	 * clears any stale runtime address; read failures preserve live state.
	 */
	status = lan6_read_service_option_snapshot(
		"lan_addr6", lan_addr6, sizeof(lan_addr6), &ipv6_type);
	if (status == 0 && ipv6_type == IPV6_DISABLED) {
		lan_addr6[0] = '\0';
	} else if (status == 0) {
		/*
		 * Never flush the live bridge address based on malformed stored
		 * state. The snapshot callback can be old or externally corrupted;
		 * reject it before the destructive clear/add transaction.
		 */
		status = lan6_host_address_text_status(lan_addr6);
		if (status != 0) {
			errno = status;
			logmessage("LAN IPv6",
				   "refusing to reload invalid stored LAN address; preserving current bridge state (status=%d)",
				   status);
		}
	}
	status = rc_lan_addr6_reload_from_snapshot_with_recovery(
		status, lan_addr6, clear_lan_addr6_for_reload,
		add_lan_addr6_for_reload, restore_lan_addr6_for_reload,
		&recovery_status);
	if (status != 0) {
		errno = status;
		logmessage("LAN IPv6",
			   "LAN address reload was not applied (status=%d)",
			   status);
	}
	if (recovery_status != 0)
		logmessage("LAN IPv6",
			   "configured LAN address recovery after reload failure was incomplete (status=%d)",
			   recovery_status);
	return status;
}

int clear_lan_addr6(void)
{
	return clear_if_addr6(IFNAME_BR);
}

int get_lan_addr6_host_status(char *p_addr6s, size_t p_addr6s_size)
{
	char lan_addr6[LAN6_RESET_ADDRESS_SIZE] = {0};
	char *slash;
	size_t length;
	int status;

	if (!p_addr6s || p_addr6s_size == 0)
		return EINVAL;
	p_addr6s[0] = '\0';

	status = lan6_read_config_value_status(
		"lan_addr6", lan_addr6, sizeof(lan_addr6));
	if (status != 0)
		return status;
	status = lan6_host_address_text_status(lan_addr6);
	if (status != 0)
		return status;
	if (!lan_addr6[0])
		return 0;

	slash = strchr(lan_addr6, '/');
	if (slash)
		*slash = '\0';
	if (!lan_addr6[0])
		return 0;

	length = strlen(lan_addr6);
	if (length >= p_addr6s_size)
		return ENAMETOOLONG;
	memcpy(p_addr6s, lan_addr6, length + 1);
	return 0;
}


/* Compatibility API; in-tree callers use the status-bearing form above. */
int get_lan_addr6_host_snapshot_status(int *ipv6_type,
				      char *p_addr6s,
				      size_t p_addr6s_size)
{
	char lan_addr6[LAN6_RESET_ADDRESS_SIZE] = {0};
	int selected_type = IPV6_DISABLED;
	int status;

	if (!p_addr6s || p_addr6s_size == 0 || !ipv6_type)
		return EINVAL;

	status = lan6_read_service_option_snapshot(
		"lan_addr6", lan_addr6, sizeof(lan_addr6), &selected_type);
	return lan6_host_address_snapshot_publish_status(
		status, selected_type, IPV6_DISABLED, lan_addr6,
		p_addr6s, p_addr6s_size, ipv6_type);
}

char *get_lan_addr6_host(char *p_addr6s)
{
	int status;

	if (!p_addr6s) {
		errno = EINVAL;
		return NULL;
	}
	status = get_lan_addr6_host_status(p_addr6s, INET6_ADDRSTRLEN);
	if (status != 0) {
		errno = status;
		return NULL;
	}
	return p_addr6s[0] ? p_addr6s : NULL;
}

char *get_lan_addr6_prefix(char *p_addr6s)
{
	/* force prefix len to 64 for SLAAC */
	struct in6_addr addr6;
	char addr6_text[INET6_ADDRSTRLEN];
	char lan_addr6[LAN6_RESET_ADDRESS_SIZE] = {0};
	int status;

	if (!p_addr6s) {
		errno = EINVAL;
		return NULL;
	}
	status = lan6_read_config_value_status(
		"lan_addr6", lan_addr6, sizeof(lan_addr6));
	if (status == 0)
		status = lan6_host_address_text_status(lan_addr6);
	if (status != 0) {
		errno = status;
		return NULL;
	}

	if (*lan_addr6 &&
	    ipv6_from_string(lan_addr6, &addr6) >= 0) {
		ipv6_to_net(&addr6, 64);
		if (inet_ntop(AF_INET6, &addr6, addr6_text, sizeof(addr6_text)) != NULL &&
		    rc_lan_addr6_format_prefix(addr6_text, 64, p_addr6s,
					       INET6_ADDRSTRLEN) == 0)
			return p_addr6s;
	}

	return NULL;
}

#endif
