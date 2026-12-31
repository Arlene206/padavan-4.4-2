#ifndef WAN_VLAN_VID_POLICY_H
#define WAN_VLAN_VID_POLICY_H

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline int
wan_vlan_vid_policy_failure_errno(int failure_status)
{
	if (failure_status < 0)
		return -failure_status;
	return failure_status > 0 ? failure_status : EIO;
}

static inline int
wan_vlan_vid_policy_read_failure_result(int read_status)
{
	return read_status > 0 ? -read_status : read_status;
}

/* Both stages of a WAN topology restart must use the same bridge selector. */
static inline int
wan_vlan_bridge_mode_match_status(int switch_bridge_mode, int bridge_mode)
{
	if (switch_bridge_mode < 0 || switch_bridge_mode > 7 ||
	    bridge_mode < 0 || bridge_mode > 7)
		return EINVAL;
	return switch_bridge_mode == bridge_mode ? 0 : EAGAIN;
}

#define WAN_VLAN_SNAPSHOT_INCLUDE_IPTV     0x01U
#define WAN_VLAN_SNAPSHOT_INCLUDE_PRIORITY 0x02U
#define WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE        0x04U
#define WAN_VLAN_SNAPSHOT_INCLUDE_IPTV_PRIORITY  0x08U
#define WAN_VLAN_SNAPSHOT_INCLUDE_LAN1             0x10U
#define WAN_VLAN_SNAPSHOT_INCLUDE_LAN2             0x20U
#define WAN_VLAN_SNAPSHOT_INCLUDE_LAN3             0x40U
#define WAN_VLAN_SNAPSHOT_INCLUDE_LAN4             0x80U
#define WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE      0x100U
#define WAN_VLAN_SNAPSHOT_VALID_FLAGS \
	(WAN_VLAN_SNAPSHOT_INCLUDE_IPTV | WAN_VLAN_SNAPSHOT_INCLUDE_PRIORITY | \
	 WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE | \
	 WAN_VLAN_SNAPSHOT_INCLUDE_IPTV_PRIORITY | \
	 WAN_VLAN_SNAPSHOT_INCLUDE_LAN1 | WAN_VLAN_SNAPSHOT_INCLUDE_LAN2 | \
	 WAN_VLAN_SNAPSHOT_INCLUDE_LAN3 | WAN_VLAN_SNAPSHOT_INCLUDE_LAN4 | \
	 WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE)

struct wan_vlan_nvram_snapshot {
	int vlan_filter_enabled;
	int vlan_vid_cpu;
	int vlan_vid_iptv;
	int vlan_pri_cpu;
	int vlan_pri_iptv;
	int wan_bridge_mode;
	int wan_bridge_isolation;
	int ether_igmp;
	int ether_m2u;
	char lan_hwaddr[18];
	int vlan_vid_lan[4];
	int vlan_pri_lan[4];
};

typedef int (*wan_vlan_nvram_begin_fn)(void *context);
typedef int (*wan_vlan_nvram_get_fn)(void *context, const char *name,
				     char *value, size_t value_size,
				     int *present);
typedef int (*wan_vlan_nvram_end_fn)(void *context);

static inline int
wan_vlan_nvram_snapshot_read_integer(wan_vlan_nvram_get_fn get_value,
				     void *context, const char *name,
				     int *value)
{
	char text[32];
	char *end;
	long parsed;
	int present = 0;
	int status;

	if (!get_value || !name || !name[0] || !value)
		return EINVAL;
	text[0] = '\0';
	status = get_value(context, name, text, sizeof(text), &present);
	if (status != 0)
		return status;
	if (present != 0 && present != 1)
		return EIO;
	if (!present) {
		*value = 0;
		return 0;
	}
	if (!memchr(text, '\0', sizeof(text)))
		return ENAMETOOLONG;

	end = text;
	while (*end && isspace((unsigned char)*end))
		++end;
	if (!*end) {
		*value = 0;
		return 0;
	}
	errno = 0;
	parsed = strtol(text, &end, 10);
	if (end == text)
		return EINVAL;
	if (errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX)
		return ERANGE;
	while (*end && isspace((unsigned char)*end))
		++end;
	if (*end)
		return EINVAL;
	*value = (int)parsed;
	return 0;
}

static inline int
wan_vlan_nvram_snapshot_read_text(wan_vlan_nvram_get_fn get_value,
				  void *context, const char *name,
				  char *value, size_t value_size)
{
	int present = 0;
	int status;

	if (!get_value || !name || !name[0] || !value || value_size == 0)
		return EINVAL;
	value[0] = '\0';
	status = get_value(context, name, value, value_size, &present);
	if (status != 0)
		return status;
	if (present != 0 && present != 1)
		return EIO;
	if (!present) {
		value[0] = '\0';
		return 0;
	}
	if (!memchr(value, '\0', value_size)) {
		value[0] = '\0';
		return ENAMETOOLONG;
	}
	return 0;
}

/*
 * Read the selector and only the dependent values required by this caller
 * while one NVRAM transaction is open. Disabled VLAN settings retain their
 * legacy zero defaults and do not read otherwise-unused VID/priority keys.
 */
static inline int
wan_vlan_nvram_snapshot_read(wan_vlan_nvram_begin_fn begin_transaction,
			     wan_vlan_nvram_get_fn get_value,
			     wan_vlan_nvram_end_fn end_transaction,
			     void *context, unsigned int flags,
			     struct wan_vlan_nvram_snapshot *snapshot)
{
	struct wan_vlan_nvram_snapshot current;
	char filter[32];
	int status, end_status;

	if (!begin_transaction || !get_value || !end_transaction || !snapshot ||
	    (flags & ~WAN_VLAN_SNAPSHOT_VALID_FLAGS) != 0)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	memset(&current, 0, sizeof(current));

	status = begin_transaction(context);
	if (status != 0)
		return status;

	if (flags & (WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE |
		    WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE)) {
		status = wan_vlan_nvram_snapshot_read_integer(
			get_value, context, "wan_stb_x", &current.wan_bridge_mode);
	}
	if (status == 0 && (flags & WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE) &&
	    current.wan_bridge_mode != 0)
		status = wan_vlan_nvram_snapshot_read_integer(
			get_value, context, "wan_stb_iso",
			&current.wan_bridge_isolation);
	if (status == 0 && (flags & WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE))
		status = wan_vlan_nvram_snapshot_read_integer(
			get_value, context, "ether_igmp", &current.ether_igmp);
	if (status == 0 && (flags & WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE))
		status = wan_vlan_nvram_snapshot_read_integer(
			get_value, context, "ether_m2u", &current.ether_m2u);
	if (status == 0 && (flags & WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE) &&
	    current.wan_bridge_mode != 0)
		status = wan_vlan_nvram_snapshot_read_text(
			get_value, context, "lan_hwaddr", current.lan_hwaddr,
			sizeof(current.lan_hwaddr));
	/*
	 * LAN soft-bridge configuration has no dependency on VLAN filtering.
	 * Do not let an unrelated/malformed VLAN selector or CPU VID block it.
	 */
	if (flags != WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE) {
		if (status == 0)
			status = wan_vlan_nvram_snapshot_read_text(
				get_value, context, "vlan_filter", filter,
				sizeof(filter));
		if (status == 0)
			current.vlan_filter_enabled = strcmp(filter, "1") == 0;
		if (status == 0 && current.vlan_filter_enabled)
			status = wan_vlan_nvram_snapshot_read_integer(
				get_value, context, "vlan_vid_cpu", &current.vlan_vid_cpu);
	}
	if (flags != WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE) {
		if (status == 0 && current.vlan_filter_enabled &&
		    (flags & WAN_VLAN_SNAPSHOT_INCLUDE_IPTV))
			status = wan_vlan_nvram_snapshot_read_integer(
				get_value, context, "vlan_vid_iptv", &current.vlan_vid_iptv);
		if (status == 0 && current.vlan_filter_enabled &&
		    (flags & WAN_VLAN_SNAPSHOT_INCLUDE_PRIORITY))
			status = wan_vlan_nvram_snapshot_read_integer(
				get_value, context, "vlan_pri_cpu", &current.vlan_pri_cpu);
		if (status == 0 && current.vlan_filter_enabled &&
		    (flags & WAN_VLAN_SNAPSHOT_INCLUDE_IPTV_PRIORITY))
			status = wan_vlan_nvram_snapshot_read_integer(
				get_value, context, "vlan_pri_iptv", &current.vlan_pri_iptv);
		if (status == 0 && current.vlan_filter_enabled) {
			unsigned int port;
			char param_name[32];
	
			for (port = 0; port < 4 && status == 0; ++port) {
				if (!(flags & (WAN_VLAN_SNAPSHOT_INCLUDE_LAN1 << port)))
					continue;
				snprintf(param_name, sizeof(param_name), "vlan_vid_lan%u",
					 port + 1);
				status = wan_vlan_nvram_snapshot_read_integer(
					get_value, context, param_name,
					&current.vlan_vid_lan[port]);
				if (status != 0)
					break;
				snprintf(param_name, sizeof(param_name), "vlan_pri_lan%u",
					 port + 1);
				status = wan_vlan_nvram_snapshot_read_integer(
					get_value, context, param_name,
					&current.vlan_pri_lan[port]);
			}
		}
	}

	end_status = end_transaction(context);
	if (status == 0)
		status = end_status;
	if (status == 0)
		*snapshot = current;
	return status;
}

#endif /* WAN_VLAN_VID_POLICY_H */
