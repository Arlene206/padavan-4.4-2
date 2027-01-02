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
#include "ap_mode_read_policy.h"
#include <nvram_linux.h>
#include "dnsmasq_domain_policy.h"
#include "dhcp_lease_policy.h"
#include "dhcp_route_ownership.h"
#include "wan_resolver_refresh_policy.h"
#include "lan_kernel_name_policy.h"
#include "lan_udhcpc_hostname_policy.h"
#include "lan_dhcp_callback_policy.h"
#include "wan_nvram_status_policy.h"
#include "lan_subnet_default_policy.h"
#include "route_status_policy.h"
#include "manual_lan_resolver_policy.h"
#include "service_wait_policy.h"
#include "udhcpc_stop_policy.h"
#include "service_start_status.h"
#include <process_pidfile.h>
#include <rc_notify_queue.h>
#include "process_presence_start_policy.h"
#include "udhcpc_start_readiness.h"
#include "dnsmasq_file.h"
#include "dnsmasq_lifecycle_lock.h"
#include "dnsmasq_restart_policy.h"
#include "lan_restart_policy.h"
#include "switch.h"
#include "switch_status_policy.h"

#include "vpn_server_restart_policy.h"
#include "logger_start_policy.h"
#include "bridge_config_policy.h"
#include "bridge_init_policy.h"
#include "wireless_radio_policy.h"
#include "udhcpc_script_link_policy.h"
#include "wireless_module_load_policy.h"
#include <gpioutils.h>

#if BOARD_RAM_SIZE < 32
#define SHRINK_TX_QUEUE_LEN	(300)
#elif BOARD_RAM_SIZE < 64
#define SHRINK_TX_QUEUE_LEN	(600)
#endif

static char udhcpc_lan_state[16] = {0};

#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
typedef struct {
	int bridge_mode;
	int bwan_isolation;
	int is_vlan_filter;
	int vlan_vid[SWAPI_VLAN_RULE_NUM];
	int vlan_pri[SWAPI_VLAN_RULE_NUM];
	int vlan_tag[SWAPI_VLAN_RULE_NUM];
} lan_switch_vlan_config_snapshot_t;

static lan_switch_vlan_config_snapshot_t lan_switch_vlan_snapshot_override;
static int lan_switch_vlan_snapshot_override_valid;
static rc_bridge_init_mode_snapshot_t lan_startup_bridge_mode_snapshot;
static int lan_bridge_config_mode_override;
static int lan_bridge_config_mode_override_valid;
#endif

/* start_lan() must not re-enable a bridge whose required topology failed. */
static int lan_bridge_start_allowed;
static int lan_bridge_start_block_status = EIO;
/*
 * 0 only after br0 setup and confirmation that its address, netmask and
 * route-mode still match the current NVRAM generation.
 */
static int lan_interface_start_status = EIO;
static char lan_startup_identity_address[16];
static char lan_startup_identity_netmask[16];
static char lan_startup_identity_route_mode[32];
static int lan_startup_identity_valid;

static int
lan_sethostname_status(const char *name, size_t length)
{
	if (sethostname(name, length) == 0)
		return 0;
	return errno ? errno : EIO;
}

static int
lan_setdomainname_status(const char *name, size_t length)
{
	if (setdomainname(name, length) == 0)
		return 0;
	return errno ? errno : EIO;
}

static const lan_kernel_name_ops_t lan_kernel_name_ops = {
	lan_sethostname_status,
	lan_setdomainname_status
};

static const rc_udhcpc_script_link_ops_t udhcpc_lan_script_link_ops = {
	symlink,
	readlink
};

static int lan_nvram_get_checked(void *context, const char *param_name, char **value);
static int lan_dhcp_snapshot_begin(void *opaque);
static int lan_dhcp_snapshot_get(void *opaque, const char *name, char **value);
static int lan_dhcp_snapshot_end(void *opaque);
static int lan_startup_identity_matches_current_nvram(void);
static int lan_dhcp_hosts_retry_marker_update(int retry_pending);
static int lan_dhcp_hosts_retry_fallback_update(int retry_pending);

/*
 * Keep NVRAM read failures distinct from absent keys before applying bridge
 * configuration. These wrappers share the same parser/error policy as WAN.
 */
static int
lan_nvram_get_int_status(const char *param_name, int *value)
{
	char *stored_value = NULL;
	int api_result, saved_errno;

	if (!param_name || !param_name[0] || !value)
		return EINVAL;

	errno = 0;
	api_result = nvram_get_checked(param_name, &stored_value);
	saved_errno = errno;
	return rc_wan_nvram_read_int_status(api_result, saved_errno,
					    stored_value, 0, value);
}

static int
lan_nvram_get_match_status(const char *param_name, const char *expected,
			   int *matches)
{
	char *stored_value = NULL;
	int api_result, saved_errno, read_status;

	if (!param_name || !param_name[0] || !expected || !matches)
		return EINVAL;
	*matches = 0;

	errno = 0;
	api_result = nvram_get_checked(param_name, &stored_value);
	saved_errno = errno;
	read_status = rc_wan_nvram_read_status(api_result, saved_errno);
	if (read_status != 0)
		return rc_wan_nvram_match_status(read_status, NULL,
						expected, matches);
	if (api_result == 0)
		stored_value = "";
	return rc_wan_nvram_match_status(0, stored_value, expected, matches);
}

/*
 * Read switch VLAN settings from one NVRAM generation. These helpers use the
 * transaction-owned cache and copy/parse each value before the next lookup.
 */
static int
lan_nvram_snapshot_int_status(struct nvram_transaction *transaction,
                              const char *param_name, int *value)
{
	char text[32] = {0};
	int status;

	if (!transaction || !param_name || !param_name[0] || !value)
		return EINVAL;
	status = rc_wan_nvram_copy_value(lan_dhcp_snapshot_get, transaction,
					param_name, text, sizeof(text));
	if (status != 0)
		return status;
	return rc_wan_nvram_parse_int_value(text, value);
}

static int
lan_nvram_snapshot_match_status(struct nvram_transaction *transaction,
                                const char *param_name,
                                const char *expected, int *matches)
{
	char text[32] = {0};
	int status;

	if (!transaction || !param_name || !param_name[0] ||
	    !expected || !matches)
		return EINVAL;
	*matches = 0;
	status = rc_wan_nvram_copy_value(lan_dhcp_snapshot_get, transaction,
					param_name, text, sizeof(text));
	if (status != 0)
		return rc_wan_nvram_match_status(status, NULL, expected, matches);
	return rc_wan_nvram_match_status(0, text, expected, matches);
}

static int
lan_wan_bridge_mode_snapshot_status(struct nvram_transaction *transaction,
                                    int *bridge_mode)
{
	int configured_mode = 0;
	int status;

	if (!bridge_mode)
		return EINVAL;
	status = lan_nvram_snapshot_int_status(
		transaction, "wan_stb_x", &configured_mode);
	return rc_wan_nvram_int_range_status(
		status, configured_mode, 0, 7, SWAPI_WAN_BRIDGE_DISABLE,
		bridge_mode);
}

static int
lan_wan_bridge_iso_mode_snapshot_status(struct nvram_transaction *transaction,
                                        int bridge_mode,
                                        int *bwan_isolation)
{
	int configured_isolation = 0;
	int status;

	if (!bwan_isolation)
		return EINVAL;
	if (bridge_mode == SWAPI_WAN_BRIDGE_DISABLE) {
		*bwan_isolation = SWAPI_WAN_BWAN_ISOLATION_NONE;
		return 0;
	}
	status = lan_nvram_snapshot_int_status(
		transaction, "wan_stb_iso", &configured_isolation);
	return rc_wan_nvram_int_range_status(
		status, configured_isolation, 0, 2,
		SWAPI_WAN_BWAN_ISOLATION_NONE, bwan_isolation);
}

static int
lan_nvram_snapshot_int_before_vlan_apply(
	struct nvram_transaction *transaction, const char *param_name, int *value)
{
	int status = lan_nvram_snapshot_int_status(
		transaction, param_name, value);

	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read switch VLAN setting %s from one NVRAM snapshot (status=%d)",
			   param_name ? param_name : "(null)", status);
		errno = status;
	}
	return status;
}

static int
lan_switch_vlan_nvram_snapshot(int *bridge_mode, int *bwan_isolation,
                               int *is_vlan_filter,
                               int vlan_vid[SWAPI_VLAN_RULE_NUM],
                               int vlan_pri[SWAPI_VLAN_RULE_NUM],
                               int vlan_tag[SWAPI_VLAN_RULE_NUM])
{
	static const char *const vlan_vid_names[] = {
		"vlan_vid_cpu", "vlan_vid_iptv", "vlan_vid_lan1",
		"vlan_vid_lan2", "vlan_vid_lan3", "vlan_vid_lan4"
	};
	static const int vlan_vid_indexes[] = {
		SWAPI_VLAN_RULE_WAN_INET, SWAPI_VLAN_RULE_WAN_IPTV,
		SWAPI_VLAN_RULE_WAN_LAN1, SWAPI_VLAN_RULE_WAN_LAN2,
		SWAPI_VLAN_RULE_WAN_LAN3, SWAPI_VLAN_RULE_WAN_LAN4
	};
	static const char *const vlan_pri_names[] = {
		"vlan_pri_cpu", "vlan_pri_iptv", "vlan_pri_lan1",
		"vlan_pri_lan2", "vlan_pri_lan3", "vlan_pri_lan4"
	};
	static const int vlan_pri_indexes[] = {
		SWAPI_VLAN_RULE_WAN_INET, SWAPI_VLAN_RULE_WAN_IPTV,
		SWAPI_VLAN_RULE_WAN_LAN1, SWAPI_VLAN_RULE_WAN_LAN2,
		SWAPI_VLAN_RULE_WAN_LAN3, SWAPI_VLAN_RULE_WAN_LAN4
	};
	static const char *const vlan_tag_names[] = {
		"vlan_tag_lan1", "vlan_tag_lan2",
		"vlan_tag_lan3", "vlan_tag_lan4"
	};
	static const int vlan_tag_indexes[] = {
		SWAPI_VLAN_RULE_WAN_LAN1, SWAPI_VLAN_RULE_WAN_LAN2,
		SWAPI_VLAN_RULE_WAN_LAN3, SWAPI_VLAN_RULE_WAN_LAN4
	};
	struct nvram_transaction transaction;
	char vlan_filter_text[32] = {0};
	unsigned int i;
	int status, end_status;
	int snapshot_ap_mode = 0;

	if (!bridge_mode || !bwan_isolation || !is_vlan_filter ||
	    !vlan_vid || !vlan_pri || !vlan_tag)
		return EINVAL;
	memset(vlan_vid, 0, sizeof(int) * SWAPI_VLAN_RULE_NUM);
	memset(vlan_pri, 0, sizeof(int) * SWAPI_VLAN_RULE_NUM);
	memset(vlan_tag, 0, sizeof(int) * SWAPI_VLAN_RULE_NUM);
	*bridge_mode = SWAPI_WAN_BRIDGE_DISABLE;
	*bwan_isolation = SWAPI_WAN_BWAN_ISOLATION_NONE;
	*is_vlan_filter = 0;

	status = lan_dhcp_snapshot_begin(&transaction);
	if (status != 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}

	/*
	 * This snapshot feeds router-only switch VLAN programming. Revalidate the
	 * caller's mode selector in the same NVRAM generation as the VLAN fields.
	 */
	status = lan_nvram_snapshot_match_status(
		&transaction, "wan_route_x", "IP_Bridged", &snapshot_ap_mode);
	if (status == 0)
		status = rc_ap_mode_snapshot_matches(0, snapshot_ap_mode);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot validate router mode before switch VLAN configuration (status=%d)",
			   status);
		goto snapshot_done;
	}

	status = lan_wan_bridge_mode_snapshot_status(
		&transaction, bridge_mode);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read WAN bridge mode before switch VLAN configuration (status=%d)",
			   status);
		goto snapshot_done;
	}
	status = lan_wan_bridge_iso_mode_snapshot_status(
		&transaction, *bridge_mode, bwan_isolation);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read WAN bridge isolation before switch VLAN configuration (status=%d)",
			   status);
		goto snapshot_done;
	}

	errno = 0;
	status = rc_wan_nvram_copy_value(
		lan_dhcp_snapshot_get, &transaction, "vlan_filter",
		vlan_filter_text, sizeof(vlan_filter_text));
	status = rc_bridge_init_vlan_filter_value_status(
		status, vlan_filter_text, is_vlan_filter);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read or validate VLAN filter flag before switch VLAN configuration (status=%d)",
			   status);
		goto snapshot_done;
	}

	if (*is_vlan_filter) {
		for (i = 0; i < sizeof(vlan_vid_names) / sizeof(vlan_vid_names[0]); ++i) {
			status = lan_nvram_snapshot_int_before_vlan_apply(
				&transaction, vlan_vid_names[i],
				&vlan_vid[vlan_vid_indexes[i]]);
			if (status != 0)
				goto snapshot_done;
		}
		for (i = 0; i < sizeof(vlan_pri_names) / sizeof(vlan_pri_names[0]); ++i) {
			status = lan_nvram_snapshot_int_before_vlan_apply(
				&transaction, vlan_pri_names[i],
				&vlan_pri[vlan_pri_indexes[i]]);
			if (status != 0)
				goto snapshot_done;
			status = rc_bridge_init_vlan_priority_status(
				vlan_pri[vlan_pri_indexes[i]]);
			if (status != 0) {
				logmessage(LOGNAME,
					   "invalid switch VLAN priority %s before hardware programming (value=%d)",
					   vlan_pri_names[i],
					   vlan_pri[vlan_pri_indexes[i]]);
				goto snapshot_done;
			}
		}
		for (i = 0; i < sizeof(vlan_tag_names) / sizeof(vlan_tag_names[0]); ++i) {
			status = lan_nvram_snapshot_int_before_vlan_apply(
				&transaction, vlan_tag_names[i],
				&vlan_tag[vlan_tag_indexes[i]]);
			if (status != 0)
				goto snapshot_done;
		}
	}

snapshot_done:
	errno = 0;
	end_status = lan_dhcp_snapshot_end(&transaction);
	if (end_status != 0 && status == 0)
		status = errno > 0 ? errno : EIO;
	if (status != 0)
		goto failed;
	return 0;

failed:
	if (status <= 0)
		status = EIO;
	errno = status;
	return status;
}



/*
 * Read related switch settings from one NVRAM generation. The caller closes
 * the snapshot before invoking any PHY operation.
 */
static int
lan_nvram_snapshot_int_before_switch_apply(
	struct nvram_transaction *transaction, const char *param_name, int *value)
{
	int status = lan_nvram_snapshot_int_status(
		transaction, param_name, value);

	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read switch setting %s from one NVRAM snapshot (status=%d)",
			   param_name ? param_name : "(null)", status);
		errno = status;
	}
	return status;
}

static int
lan_nvram_snapshot_boolean_before_switch_apply(
	struct nvram_transaction *transaction, const char *param_name,
	int *selector)
{
	int status = lan_nvram_snapshot_int_before_switch_apply(
		transaction, param_name, selector);

	if (status == 0) {
		status = rc_bridge_init_boolean_selector_status(*selector);
		if (status != 0) {
			logmessage(LOGNAME,
				   "invalid switch boolean selector %s before hardware programming (value=%d; status=%d)",
				   param_name ? param_name : "(null)", *selector, status);
			errno = status;
		}
	}
	return status;
}

static int
lan_nvram_snapshot_int_range_before_switch_apply(
	struct nvram_transaction *transaction, const char *param_name,
	int minimum, int maximum, int fallback, int *normalized)
{
	int configured_value = 0;
	int status;

	if (!normalized)
		return EINVAL;
	status = lan_nvram_snapshot_int_before_switch_apply(
		transaction, param_name, &configured_value);
	return rc_wan_nvram_int_range_status(
		status, configured_value, minimum, maximum, fallback, normalized);
}

static int
lan_switch_base_nvram_snapshot(int *ether_jumbo, int *ether_green,
                               int *ether_eee)
{
	struct nvram_transaction transaction;
	int status, end_status;

	if (!ether_jumbo || !ether_green || !ether_eee)
		return EINVAL;
	status = lan_dhcp_snapshot_begin(&transaction);
	if (status != 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}

	status = lan_nvram_snapshot_boolean_before_switch_apply(
		&transaction, "ether_jumbo", ether_jumbo);
	if (status == 0)
		status = lan_nvram_snapshot_boolean_before_switch_apply(
			&transaction, "ether_green", ether_green);
	if (status == 0)
		status = lan_nvram_snapshot_boolean_before_switch_apply(
			&transaction, "ether_eee", ether_eee);

	errno = 0;
	end_status = lan_dhcp_snapshot_end(&transaction);
	if (status == 0 && end_status != 0)
		status = errno > 0 ? errno : EIO;
	if (status != 0)
		goto failed;
	return 0;

failed:
	if (status <= 0)
		status = EIO;
	errno = status;
	return status;
}

static int
lan_switch_storm_nvram_snapshot(int *unknown_unicast,
                                int *unknown_multicast, int *multicast,
                                int *broadcast)
{
	struct nvram_transaction transaction;
	int status, end_status;

	if (!unknown_unicast || !unknown_multicast || !multicast || !broadcast)
		return EINVAL;
	status = lan_dhcp_snapshot_begin(&transaction);
	if (status != 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}

	status = lan_nvram_snapshot_int_range_before_switch_apply(
		&transaction, "controlrate_unknown_unicast", 1, 1024, 1024,
		unknown_unicast);
	if (status == 0)
		status = lan_nvram_snapshot_int_range_before_switch_apply(
			&transaction, "controlrate_unknown_multicast", 1, 1024, 1024,
			unknown_multicast);
	if (status == 0)
		status = lan_nvram_snapshot_int_range_before_switch_apply(
			&transaction, "controlrate_multicast", 1, 1024, 1024,
			multicast);
	if (status == 0)
		status = lan_nvram_snapshot_int_range_before_switch_apply(
			&transaction, "controlrate_broadcast", 1, 1024, 1024,
			broadcast);

	errno = 0;
	end_status = lan_dhcp_snapshot_end(&transaction);
	if (status == 0 && end_status != 0)
		status = errno > 0 ? errno : EIO;
	if (status != 0)
		goto failed;
	return 0;

failed:
	if (status <= 0)
		status = EIO;
	errno = status;
	return status;
}

static int
lan_nvram_snapshot_link_option_status(struct nvram_transaction *transaction,
                                      const char *param_name, int minimum,
                                      int maximum, int fallback,
                                      int *normalized)
{
	char text[32] = {0};
	int status;

	if (!transaction || !param_name || !param_name[0] || !normalized)
		return EINVAL;
	status = rc_wan_nvram_copy_value(lan_dhcp_snapshot_get, transaction,
					param_name, text, sizeof(text));
	if (status == 0)
		status = rc_wan_nvram_legacy_int_range_status(
			1, 0, text, minimum, maximum, fallback, normalized);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read switch link setting %s from one NVRAM snapshot (status=%d)",
			   param_name, status);
		errno = status;
	}
	return status;
}

static int
lan_switch_link_nvram_snapshot(int link_modes[BOARD_NUM_ETH_EPHY],
                               int flow_modes[BOARD_NUM_ETH_EPHY])
{
	struct nvram_transaction transaction;
	char param_name[20];
	int status, end_status;
	int i;

	if (!link_modes || !flow_modes || BOARD_NUM_ETH_EPHY < 1)
		return EINVAL;

	status = lan_dhcp_snapshot_begin(&transaction);
	if (status != 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}

	status = lan_nvram_snapshot_link_option_status(
		&transaction, "ether_link_wan", SWAPI_LINK_SPEED_MODE_AUTO,
		SWAPI_LINK_SPEED_MODE_FORCE_POWER_OFF,
		SWAPI_LINK_SPEED_MODE_AUTO, &link_modes[0]);
	if (status != 0)
		goto snapshot_done;
	status = lan_nvram_snapshot_link_option_status(
		&transaction, "ether_flow_wan",
		SWAPI_LINK_FLOW_CONTROL_TX_RX,
		SWAPI_LINK_FLOW_CONTROL_DISABLE,
		SWAPI_LINK_FLOW_CONTROL_TX_RX, &flow_modes[0]);
	if (status != 0)
		goto snapshot_done;

	for (i = 0; i < BOARD_NUM_ETH_EPHY - 1; ++i) {
		snprintf(param_name, sizeof(param_name), "ether_link_lan%d", i + 1);
		status = lan_nvram_snapshot_link_option_status(
			&transaction, param_name, SWAPI_LINK_SPEED_MODE_AUTO,
			SWAPI_LINK_SPEED_MODE_FORCE_POWER_OFF,
			SWAPI_LINK_SPEED_MODE_AUTO, &link_modes[i + 1]);
		if (status != 0)
			goto snapshot_done;

		snprintf(param_name, sizeof(param_name), "ether_flow_lan%d", i + 1);
		status = lan_nvram_snapshot_link_option_status(
			&transaction, param_name, SWAPI_LINK_FLOW_CONTROL_TX_RX,
			SWAPI_LINK_FLOW_CONTROL_DISABLE,
			SWAPI_LINK_FLOW_CONTROL_TX_RX, &flow_modes[i + 1]);
		if (status != 0)
			goto snapshot_done;
	}

snapshot_done:
	errno = 0;
	end_status = lan_dhcp_snapshot_end(&transaction);
	if (status == 0 && end_status != 0)
		status = errno > 0 ? errno : EIO;
	if (status != 0)
		goto failed;
	return 0;

failed:
	if (status <= 0)
		status = EIO;
	errno = status;
	return status;
}


in_addr_t get_lan_ip4(void)
{
	return get_interface_addr4(IFNAME_BR);
}

int
has_lan_ip4(void)
{
	if (get_lan_ip4() != INADDR_ANY)
		return 1;

	return 0;
}

int
has_lan_gw4(void)
{
	if (dhcp_lease_ipv4_gateway_is_valid(nvram_safe_get("lan_gateway_t")))
		return 1;

	return 0;
}

int
add_static_lan_routes(char *lan_ifname)
{
	return control_static_routes(SR_PREFIX_LAN, lan_ifname, 1);
}

int
del_static_lan_routes(char *lan_ifname)
{
	return control_static_routes(SR_PREFIX_LAN, lan_ifname, 0);
}

int
init_loopback(void)
{
	int status, operation_errno;

	/*
	 * ifconfig() returns -1 with errno for socket/name failures, but positive
	 * errno values for ioctl failures. Normalize the negative form before
	 * logging so the PID 1 boot-status aggregate never loses its cause.
	 */
	errno = 0;
	status = ifconfig("lo", IFUP, "127.0.0.1", "255.0.0.0");
	operation_errno = errno;
	if (status != 0) {
		status = rc_service_start_failure_errno(status, operation_errno);
		errno = status;
		logmessage(LOGNAME, "loopback interface setup failed (status=%d)", status);
		errno = status;
		return status;
	}

	errno = 0;
	status = route_add("lo", 0, "127.0.0.0", "0.0.0.0", "255.0.0.0");
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME, "loopback route installation failed (status=%d)", status);
		errno = status;
	}

	return status;
}

static int
init_bridge_add_bridge(const char *bridge_ifname)
{
	int status;
	int saved_errno;
	int bridge_probe_status;

	status = br_add_del_bridge(bridge_ifname, 1);
	if (status == 0)
		return 0;

	saved_errno = errno;
	bridge_probe_status = (status < 0 && saved_errno == EEXIST) ?
		br_bridge_is_empty(bridge_ifname) : -1;
	status = rc_bridge_init_add_bridge_result(status, saved_errno,
						  bridge_probe_status);
	if (status != 0) {
		status = rc_bridge_init_operation_status(status, saved_errno);
		errno = status;
	}
	return status;
}

static int
init_bridge_load_module_verified(const char *module_name, const char *module_param)
{
	static const rc_module_load_ops_t ops = {
		module_smart_load,
		is_module_loaded_status
	};

	return rc_module_load_verified(module_name, module_param, &ops);
}

static int
bridge_wireless_nvram_snapshot_begin(void *context)
{
	struct nvram_transaction *transaction =
		(struct nvram_transaction *)context;

	if (!transaction)
		return EINVAL;
	errno = 0;
	if (nvram_transaction_begin(transaction) != 0)
		return errno > 0 ? errno : EIO;
	return 0;
}

static int
bridge_wireless_nvram_read_int(void *context, const char *name, int *value)
{
	struct nvram_transaction *transaction =
		(struct nvram_transaction *)context;
	char *stored_value = NULL;
	int api_result, saved_errno;

	if (!transaction || !name || !name[0] || !value)
		return EINVAL;
	errno = 0;
	api_result = nvram_transaction_get(transaction, name, &stored_value);
	saved_errno = errno;
	return wireless_radio_nvram_int_status(
		api_result, saved_errno, stored_value, 0, value);
}

static int
bridge_wireless_nvram_snapshot_end(void *context)
{
	struct nvram_transaction *transaction =
		(struct nvram_transaction *)context;

	if (!transaction)
		return EINVAL;
	errno = 0;
	if (nvram_transaction_end(transaction) != 0)
		return errno > 0 ? errno : EIO;
	return 0;
}

static const rc_bridge_wireless_state_snapshot_ops_t
bridge_wireless_nvram_snapshot_ops = {
	bridge_wireless_nvram_snapshot_begin,
	bridge_wireless_nvram_read_int,
	bridge_wireless_nvram_snapshot_end
};

#define RC_BRIDGE_CAPTURE_STATUS(status_lvalue, operation) do { \
	int rc_bridge_operation_errno; \
	errno = 0; \
	(status_lvalue) = (operation); \
	rc_bridge_operation_errno = errno; \
	(status_lvalue) = rc_bridge_init_operation_status( \
		(status_lvalue), rc_bridge_operation_errno); \
	if ((status_lvalue) != 0) \
		errno = (status_lvalue); \
} while (0)

int
init_bridge(int is_ap_mode, int *switch_wan_status)
{
	rc_bridge_init_status_t bridge_status;
	struct nvram_transaction wireless_transaction;
	int operation_status;
	int radio_settle_status;
	int radio_down_errno;
	int radio_quiesce_status = 0;
	int bridge_required_status;
	int bridge_setup_status = 0;
	int switch_config_status = 0;
	int switch_power_status;
	int switch_wan_quiesce_status = 0;
	int rt_ap_start_status = 0;
	int wl_ap_start_status = 0;
	int rt_ap_cleanup_status = 0;
	int wl_ap_cleanup_status = 0;
	int rt_apcli_cleanup_status = 0;
	int wl_apcli_cleanup_status = 0;
	int rt_wds_cleanup_status = 0;
	int wl_wds_cleanup_status = 0;
	int rt_guest_was_up = 0;
	int wl_guest_was_up = 0;
	int rt_guest_state_status;
	int wl_guest_state_status;
	int rt_guest_start_attempted = 0;
	int wl_guest_start_attempted = 0;
	int guest_isolation_status;
	int guest_rollback_status = 0;
	int bridge_wait_status;
	int rt_radio_on = 0;
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	int wan_bridge_mode = SWAPI_WAN_BRIDGE_DISABLE;
	int wan_port_uses_vlan = 0;
	lan_switch_vlan_config_snapshot_t vlan_config_snapshot;
	int vlan_config_snapshot_valid = 0;
#endif
	int rt_mode_x = 0;
#if BOARD_HAS_5G_RADIO
	int wl_radio_on = 0;
	int wl_mode_x = 0;
#endif
	rc_bridge_wireless_state_t wireless_state;
	char lan_hwaddr[24];

	rc_bridge_init_status_reset(&bridge_status);
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	rc_bridge_init_mode_snapshot_reset(
		&lan_startup_bridge_mode_snapshot, SWAPI_WAN_BRIDGE_DISABLE);
	lan_switch_vlan_snapshot_override_valid = 0;
	lan_bridge_config_mode_override_valid = 0;
#endif
	lan_bridge_start_allowed = 0;
	lan_bridge_start_block_status = EIO;
	lan_interface_start_status = EIO;
	if (switch_wan_status)
		*switch_wan_status = EIO;

#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	/*
	 * The WAN bridge member and switch VLAN rules must come from the same
	 * checked NVRAM generation. Reusing this snapshot prevents eth2/eth2.1
	 * selection from racing a later wan_stb_x read in switch_config_vlan().
	 */
	if (!is_ap_mode) {
		operation_status = lan_switch_vlan_nvram_snapshot(
			&vlan_config_snapshot.bridge_mode,
			&vlan_config_snapshot.bwan_isolation,
			&vlan_config_snapshot.is_vlan_filter,
			vlan_config_snapshot.vlan_vid,
			vlan_config_snapshot.vlan_pri,
			vlan_config_snapshot.vlan_tag);
		if (operation_status == 0) {
			vlan_config_snapshot_valid = 1;
			wan_bridge_mode = vlan_config_snapshot.bridge_mode;
		}
		operation_status = rc_bridge_init_wan_port_uses_vlan(
			operation_status, wan_bridge_mode, SWAPI_WAN_BRIDGE_DISABLE,
			&wan_port_uses_vlan);
		if (operation_status != 0) {
			errno = operation_status > 0 ? operation_status : EIO;
			logmessage(LOGNAME,
				   "cannot select LAN bridge WAN member from the checked switch VLAN snapshot (status=%d)",
				   operation_status);
			rc_service_lifecycle_restore_errno(operation_status);
			return operation_status;
		}
	}
#endif

	/* Checked selector snapshot precedes all switch and interface side effects. */
	operation_status = rc_bridge_wireless_state_read(
		&bridge_wireless_nvram_snapshot_ops, &wireless_transaction,
		1,
#if BOARD_HAS_5G_RADIO
		1,
#else
		0,
#endif
		&wireless_state);
	if (operation_status != 0) {
		errno = operation_status > 0 ? operation_status : EIO;
		logmessage(LOGNAME,
			   "cannot read wireless radio selectors before bridge setup (status=%d)",
			   operation_status);
		rc_service_lifecycle_restore_errno(operation_status);
		return operation_status;
	}
	rt_radio_on = wireless_state.rt_radio_on;
	rt_mode_x = wireless_state.rt_mode_x;
#if BOARD_HAS_5G_RADIO
	wl_radio_on = wireless_state.wl_radio_on;
	wl_mode_x = wireless_state.wl_mode_x;
#endif

	/*
	 * The NVRAM getter returns shared cache storage. Switch configuration
	 * reads more keys before the MAC is applied, so retain an owned copy.
	 */
	operation_status = rc_wan_nvram_copy_value(
		lan_nvram_get_checked, NULL, "lan_hwaddr",
		lan_hwaddr, sizeof(lan_hwaddr));
	if (operation_status != 0) {
		errno = operation_status;
		logmessage(LOGNAME,
			   "cannot read LAN hardware address before bridge setup (status=%d)",
			   operation_status);
		rc_service_lifecycle_restore_errno(operation_status);
		return operation_status;
	}

	if (!is_ap_mode)
	{
		/* Set bridge mode and VLAN rules from the preflight generation. */
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
		if (vlan_config_snapshot_valid) {
			lan_switch_vlan_snapshot_override = vlan_config_snapshot;
			lan_switch_vlan_snapshot_override_valid = 1;
		}
#endif
		RC_BRIDGE_CAPTURE_STATUS(operation_status, switch_config_vlan(1));
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
		lan_switch_vlan_snapshot_override_valid = 0;
#endif
		switch_config_status = rc_first_service_start_status(
			switch_config_status, operation_status);
		rc_bridge_init_record(&bridge_status, "switch VLAN setup", operation_status);
	}
	else
	{
		/* set switch bridge mode to LLLLL */
		RC_BRIDGE_CAPTURE_STATUS(operation_status, phy_bridge_mode(SWAPI_WAN_BRIDGE_DISABLE_WAN, SWAPI_WAN_BWAN_ISOLATION_NONE));
		switch_config_status = rc_first_service_start_status(
			switch_config_status, operation_status);
		rc_bridge_init_record(&bridge_status, "AP switch bridge mode", operation_status);
	}

#if BOARD_RAM_SIZE < 64
	doSystem("ifconfig %s txqueuelen %d", IFNAME_MAC, SHRINK_TX_QUEUE_LEN);
#endif
	RC_BRIDGE_CAPTURE_STATUS(operation_status, set_interface_hwaddr(IFNAME_MAC, lan_hwaddr));
	rc_bridge_init_record(&bridge_status, "set MAC interface address", operation_status);
	bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);
	RC_BRIDGE_CAPTURE_STATUS(operation_status, ifconfig(IFNAME_MAC, IFUP, NULL, NULL));
	rc_bridge_init_record(&bridge_status, "bring up MAC interface", operation_status);
	bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);

	operation_status = switch_config_base();
	switch_config_status = rc_first_service_start_status(
		switch_config_status, operation_status);
	rc_bridge_init_record(&bridge_status, "switch base configuration", operation_status);
	operation_status = switch_config_storm();
	switch_config_status = rc_first_service_start_status(
		switch_config_status, operation_status);
	rc_bridge_init_record(&bridge_status, "switch storm-control configuration", operation_status);
	operation_status = switch_config_link();
	switch_config_status = rc_first_service_start_status(
		switch_config_status, operation_status);
	rc_bridge_init_record(&bridge_status, "switch port link configuration", operation_status);

	/*
	 * Reconcile switch port power only after VLAN, bridge, base, storm and link
	 * configuration has completed without error. Otherwise keep the external
	 * WAN port quiesced instead of blanket-powering all switch PHYs up.
	 */
	switch_power_status = rc_bridge_init_switch_phy_reconcile(
		switch_config_status, phy_ports_wan_power, phy_ports_power,
		&switch_wan_quiesce_status);
	if (switch_config_status == 0) {
		rc_bridge_init_record(&bridge_status, "power up switch PHYs",
				      switch_power_status);
		if (switch_power_status != 0) {
			if (switch_wan_quiesce_status != 0) {
				rc_bridge_init_record(&bridge_status,
					"re-quiesce WAN PHY after failed switch power-up",
					switch_wan_quiesce_status);
				logmessage(LOGNAME,
					   "switch PHY power-up failed (status=%d) and WAN PHY re-quiesce failed (status=%d)",
					   switch_power_status, switch_wan_quiesce_status);
			} else {
				logmessage(LOGNAME,
					   "switch PHY power-up failed (status=%d); WAN PHY was re-quiesced",
					   switch_power_status);
			}
		}
	} else if (switch_power_status != 0) {
		rc_bridge_init_record(&bridge_status,
			"quiesce WAN PHY after switch topology failure",
			switch_power_status);
		logmessage(LOGNAME,
			   "switch topology setup failed (status=%d) and WAN PHY quiesce failed (status=%d)",
			   switch_config_status, switch_power_status);
	} else {
		logmessage(LOGNAME,
			   "switch topology setup incomplete (status=%d); WAN PHY left powered down",
			   switch_config_status);
	}
	/* Publish WAN readiness only after all switch setup and PHY state are known. */
	if (switch_wan_status)
		*switch_wan_status = rc_bridge_init_wan_readiness_status(
			switch_config_status, switch_power_status);

	/*
	 * A failed topology setup is compatible with LAN service only when the
	 * WAN PHY was positively powered down. If power-off itself failed, keep
	 * br0 down so an unisolated external port cannot enter the trusted LAN.
	 */
	bridge_setup_status = rc_bridge_init_setup_status_after_wan_quiesce(
		bridge_setup_status, switch_wan_quiesce_status);
	if (switch_wan_quiesce_status != 0)
		logmessage(LOGNAME,
			   "blocking LAN bridge because WAN PHY quiesce could not be confirmed (status=%d)",
			   switch_wan_quiesce_status);

#if defined (USE_SINGLE_MAC)
	if (!is_ap_mode)
	{
		/* create VLAN1/2 */
		RC_BRIDGE_CAPTURE_STATUS(operation_status, create_vlan_iface(IFNAME_MAC, 1, -1, -1, lan_hwaddr, 1));
		rc_bridge_init_record(&bridge_status, "create MAC VLAN1", operation_status);
		bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);
		RC_BRIDGE_CAPTURE_STATUS(operation_status, create_vlan_iface(IFNAME_MAC, 2, -1, -1, NULL, 0));
		rc_bridge_init_record(&bridge_status, "create MAC VLAN2", operation_status);
		if (switch_wan_status)
			*switch_wan_status = rc_bridge_init_wan_readiness_accumulate(
				*switch_wan_status, operation_status);
	}
#if defined (AP_MODE_LAN_TAGGED)
	else
	{
		/* create VLAN1 */
		RC_BRIDGE_CAPTURE_STATUS(operation_status, create_vlan_iface(IFNAME_MAC, 1, -1, -1, lan_hwaddr, 1));
		rc_bridge_init_record(&bridge_status, "create AP MAC VLAN1", operation_status);
		bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);
	}
#endif
#endif

#if defined (USE_RT3352_MII)
	/* create VLAN3 for guest AP */
	RC_BRIDGE_CAPTURE_STATUS(operation_status, create_vlan_iface(IFNAME_MAC, INIC_GUEST_VLAN_VID, -1, -1, lan_hwaddr, 1));
	rc_bridge_init_record(&bridge_status, "create iNIC guest VLAN", operation_status);
#endif

#if BOARD_2G_IN_SOC || defined (BOARD_MT7915_DBDC)
#if !defined (USE_RT3352_MII)
	if (!rt_radio_on || (rt_mode_x == 1 || rt_mode_x == 3))
	{
		/* workaround for create all pseudo interfaces and fix iNIC issue (common PLL config) */
		RC_BRIDGE_CAPTURE_STATUS(operation_status, gen_ralink_config_2g(1));
		rc_bridge_init_record(&bridge_status, "prepare 2.4GHz wireless configuration", operation_status);
		RC_BRIDGE_CAPTURE_STATUS(operation_status, ifconfig(IFNAME_2G_MAIN, IFUP, NULL, NULL));
		rc_bridge_init_record(&bridge_status, "bring up 2.4GHz main interface for radio configuration", operation_status);
	}
#endif
#if BOARD_HAS_5G_RADIO
	if (!wl_radio_on || (wl_mode_x == 1 || wl_mode_x == 3))
	{
		/* workaround for create all pseudo interfaces */
		RC_BRIDGE_CAPTURE_STATUS(operation_status, gen_ralink_config_5g(1));
		rc_bridge_init_record(&bridge_status, "prepare 5GHz wireless configuration", operation_status);
		RC_BRIDGE_CAPTURE_STATUS(operation_status, ifconfig(IFNAME_5G_MAIN, IFUP, NULL, NULL));
		rc_bridge_init_record(&bridge_status, "bring up 5GHz main interface for radio configuration", operation_status);
	}
#endif
#else /* BOARD_2G_IN_SOC || defined (BOARD_MT7915_DBDC) */
#if BOARD_HAS_5G_RADIO
	if (!wl_radio_on || (wl_mode_x == 1 || wl_mode_x == 3))
	{
		/* workaround for create all pseudo interfaces and fix iNIC issue (common PLL config) */
		RC_BRIDGE_CAPTURE_STATUS(operation_status, gen_ralink_config_5g(1));
		rc_bridge_init_record(&bridge_status, "prepare 5GHz wireless configuration", operation_status);
		RC_BRIDGE_CAPTURE_STATUS(operation_status, ifconfig(IFNAME_5G_MAIN, IFUP, NULL, NULL));
		rc_bridge_init_record(&bridge_status, "bring up 5GHz main interface for radio configuration", operation_status);
	}
#endif
#if !defined (USE_RT3352_MII)
	if (!rt_radio_on || (rt_mode_x == 1 || rt_mode_x == 3))
	{
		/* workaround for create all pseudo interfaces */
		RC_BRIDGE_CAPTURE_STATUS(operation_status, gen_ralink_config_2g(1));
		rc_bridge_init_record(&bridge_status, "prepare 2.4GHz wireless configuration", operation_status);
		RC_BRIDGE_CAPTURE_STATUS(operation_status, ifconfig(IFNAME_2G_MAIN, IFUP, NULL, NULL));
		rc_bridge_init_record(&bridge_status, "bring up 2.4GHz main interface for radio configuration", operation_status);
	}
#endif
#endif

	operation_status = init_bridge_add_bridge(IFNAME_BR);
	rc_bridge_init_record(&bridge_status, "create LAN bridge", operation_status);
	bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);
	RC_BRIDGE_CAPTURE_STATUS(operation_status, br_set_stp(IFNAME_BR, 0));
	rc_bridge_init_record(&bridge_status, "set LAN bridge STP", operation_status);
	bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);
	RC_BRIDGE_CAPTURE_STATUS(operation_status, br_set_fd(IFNAME_BR, 2));
	rc_bridge_init_record(&bridge_status, "set LAN bridge forward delay", operation_status);
	bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);
	RC_BRIDGE_CAPTURE_STATUS(operation_status, set_interface_hwaddr(IFNAME_BR, lan_hwaddr));
	rc_bridge_init_record(&bridge_status, "set LAN bridge address", operation_status);
	bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);

	if (!is_ap_mode) {
		/* add eth2 (or eth2.1) to bridge */
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
		if (wan_port_uses_vlan) {
			RC_BRIDGE_CAPTURE_STATUS(operation_status, create_vlan_iface(IFNAME_MAC, 1, -1, -1, lan_hwaddr, 1));
			rc_bridge_init_record(&bridge_status, "create GMAC2 VLAN1", operation_status);
			bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);
			RC_BRIDGE_CAPTURE_STATUS(operation_status, br_add_del_if(IFNAME_BR, "eth2.1", 1));
			rc_bridge_init_record(&bridge_status, "attach GMAC2 VLAN1", operation_status);
			bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);
		} else
#endif
		{
			RC_BRIDGE_CAPTURE_STATUS(operation_status, br_add_del_if(IFNAME_BR, IFNAME_LAN, 1));
			rc_bridge_init_record(&bridge_status, "attach router LAN port", operation_status);
			bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);
		}
	} else {
#if defined (AP_MODE_LAN_TAGGED)
		/* add eth2 (or eth2.1) to bridge */
		RC_BRIDGE_CAPTURE_STATUS(operation_status, br_add_del_if(IFNAME_BR, IFNAME_LAN, 1));
		rc_bridge_init_record(&bridge_status, "attach AP LAN port", operation_status);
		bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);
#else
		/* add only eth2 to bridge */
		RC_BRIDGE_CAPTURE_STATUS(operation_status, br_add_del_if(IFNAME_BR, IFNAME_MAC, 1));
		rc_bridge_init_record(&bridge_status, "attach AP MAC port", operation_status);
		bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);
#endif
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
		/* add eth3 to bridge */
		RC_BRIDGE_CAPTURE_STATUS(operation_status, ifconfig(IFNAME_MAC2, IFUP, NULL, NULL));
		rc_bridge_init_record(&bridge_status, "bring up GMAC2 secondary interface", operation_status);
		bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);
		RC_BRIDGE_CAPTURE_STATUS(operation_status, br_add_del_if(IFNAME_BR, IFNAME_MAC2, 1));
		rc_bridge_init_record(&bridge_status, "attach GMAC2 secondary interface", operation_status);
		bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);
#if defined (USE_HW_NAT)
		/* Hardware offload is optional; report accurately without failing bridge startup. */
		operation_status = init_bridge_load_module_verified("hw_nat", "ttl_regen=0");
		if (operation_status != 0)
			logmessage(LOGNAME, "optional hw_nat bridge offload unavailable (status=%d); continuing without offload",
				   operation_status);
		else
			logmessage(LOGNAME, "%s: %s", "Hardware NAT/Routing", "Enabled, L2 bridge offload");
#endif
#endif
	}

#if defined(USE_RT3352_MII)
	{
		char inic_param[80];
		snprintf(inic_param, sizeof(inic_param), "miimaster=%s mode=%s syncmiimac=%d bridge=%d max_fw_upload=%d",
			IFNAME_MAC, "ap", 0, 1, 10);
		operation_status = init_bridge_load_module_verified("iNIC_mii", inic_param);
		rc_bridge_init_record(&bridge_status, "required iNIC MII module", operation_status);
		bridge_setup_status = rc_first_service_start_status(
			bridge_setup_status, operation_status);
	}
#endif

/*
	 * ENODEV means an optional guest VIF is absent yet (known DOWN). Other
	 * ioctl/socket failures are unknown; do not start that radio's AP.
	 */
	rt_guest_state_status = wireless_guest_rt_guest_is_up(&rt_guest_was_up);
	rc_bridge_init_record(&bridge_status,
		"inspect 2.4GHz guest AP before startup", rt_guest_state_status);
	wl_guest_state_status = wireless_guest_wl_guest_is_up(&wl_guest_was_up);
	rc_bridge_init_record(&bridge_status,
		"inspect 5GHz guest AP before startup", wl_guest_state_status);

#if BOARD_2G_IN_SOC || defined (BOARD_MT7915_DBDC)
	if (rt_guest_state_status == 0) {
		rt_guest_start_attempted = rt_radio_on != 0;
		rt_ap_start_status = start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status(
			rt_radio_on, rt_mode_x, is_ap_mode, &rt_ap_cleanup_status);
	} else {
		rt_ap_start_status = rt_guest_state_status;
	}
	rc_bridge_init_record(&bridge_status, "2.4GHz AP radio startup", rt_ap_start_status);
	if (rt_ap_cleanup_status != 0) {
		rc_bridge_init_record(&bridge_status,
			"2.4GHz AP startup rollback cleanup", rt_ap_cleanup_status);
		bridge_setup_status = rc_first_service_start_status(
			bridge_setup_status, rt_ap_cleanup_status);
		logmessage(LOGNAME,
			   "blocking LAN bridge because 2.4GHz AP rollback is incomplete (status=%d)",
			   rt_ap_cleanup_status);
	}
	operation_status = start_wifi_wds_rt_with_mode_snapshot_and_cleanup_status(
		rt_radio_on, rt_mode_x, &rt_wds_cleanup_status);
	rc_bridge_init_record(&bridge_status, "2.4GHz WDS radio startup", operation_status);
	if (rt_wds_cleanup_status != 0) {
		rc_bridge_init_record(&bridge_status,
			"2.4GHz WDS startup rollback cleanup",
			rt_wds_cleanup_status);
		bridge_setup_status = rc_first_service_start_status(
			bridge_setup_status, rt_wds_cleanup_status);
		logmessage(LOGNAME,
			   "blocking LAN bridge because 2.4GHz WDS rollback is incomplete (status=%d)",
			   rt_wds_cleanup_status);
	}
	operation_status = start_wifi_apcli_rt_with_mode_snapshot_and_cleanup_status(
		rt_radio_on, rt_mode_x, &rt_apcli_cleanup_status);
	rc_bridge_init_record(&bridge_status, "2.4GHz APCLI radio startup", operation_status);
	if (rt_apcli_cleanup_status != 0) {
		rc_bridge_init_record(&bridge_status,
			"2.4GHz APCLI startup rollback cleanup",
			rt_apcli_cleanup_status);
		bridge_setup_status = rc_first_service_start_status(
			bridge_setup_status, rt_apcli_cleanup_status);
		logmessage(LOGNAME,
			   "blocking LAN bridge because 2.4GHz AP-client rollback is incomplete (status=%d)",
			   rt_apcli_cleanup_status);
	}
#if BOARD_HAS_5G_RADIO
	if (wl_guest_state_status == 0) {
		wl_guest_start_attempted = wl_radio_on != 0;
		wl_ap_start_status = start_wifi_ap_wl_with_mode_snapshot_and_cleanup_status(
			wl_radio_on, wl_mode_x, &wl_ap_cleanup_status);
	} else {
		wl_ap_start_status = wl_guest_state_status;
	}
	rc_bridge_init_record(&bridge_status, "5GHz AP radio startup", wl_ap_start_status);
	if (wl_ap_cleanup_status != 0) {
		rc_bridge_init_record(&bridge_status,
			"5GHz AP startup rollback cleanup", wl_ap_cleanup_status);
		bridge_setup_status = rc_first_service_start_status(
			bridge_setup_status, wl_ap_cleanup_status);
		logmessage(LOGNAME,
			   "blocking LAN bridge because 5GHz AP rollback is incomplete (status=%d)",
			   wl_ap_cleanup_status);
	}
	operation_status = start_wifi_wds_wl_with_mode_snapshot_and_cleanup_status(
		wl_radio_on, wl_mode_x, &wl_wds_cleanup_status);
	rc_bridge_init_record(&bridge_status, "5GHz WDS radio startup", operation_status);
	if (wl_wds_cleanup_status != 0) {
		rc_bridge_init_record(&bridge_status,
			"5GHz WDS startup rollback cleanup",
			wl_wds_cleanup_status);
		bridge_setup_status = rc_first_service_start_status(
			bridge_setup_status, wl_wds_cleanup_status);
		logmessage(LOGNAME,
			   "blocking LAN bridge because 5GHz WDS rollback is incomplete (status=%d)",
			   wl_wds_cleanup_status);
	}
	operation_status = start_wifi_apcli_wl_with_mode_snapshot_and_cleanup_status(
		wl_radio_on, wl_mode_x, &wl_apcli_cleanup_status);
	rc_bridge_init_record(&bridge_status, "5GHz APCLI radio startup", operation_status);
	if (wl_apcli_cleanup_status != 0) {
		rc_bridge_init_record(&bridge_status,
			"5GHz APCLI startup rollback cleanup",
			wl_apcli_cleanup_status);
		bridge_setup_status = rc_first_service_start_status(
			bridge_setup_status, wl_apcli_cleanup_status);
		logmessage(LOGNAME,
			   "blocking LAN bridge because 5GHz AP-client rollback is incomplete (status=%d)",
			   wl_apcli_cleanup_status);
	}
#endif
#else /* BOARD_2G_IN_SOC || defined (BOARD_MT7915_DBDC) */
#if BOARD_HAS_5G_RADIO
	if (wl_guest_state_status == 0) {
		wl_guest_start_attempted = wl_radio_on != 0;
		wl_ap_start_status = start_wifi_ap_wl_with_mode_snapshot_and_cleanup_status(
			wl_radio_on, wl_mode_x, &wl_ap_cleanup_status);
	} else {
		wl_ap_start_status = wl_guest_state_status;
	}
	rc_bridge_init_record(&bridge_status, "5GHz AP radio startup", wl_ap_start_status);
	if (wl_ap_cleanup_status != 0) {
		rc_bridge_init_record(&bridge_status,
			"5GHz AP startup rollback cleanup", wl_ap_cleanup_status);
		bridge_setup_status = rc_first_service_start_status(
			bridge_setup_status, wl_ap_cleanup_status);
		logmessage(LOGNAME,
			   "blocking LAN bridge because 5GHz AP rollback is incomplete (status=%d)",
			   wl_ap_cleanup_status);
	}
	operation_status = start_wifi_wds_wl_with_mode_snapshot_and_cleanup_status(
		wl_radio_on, wl_mode_x, &wl_wds_cleanup_status);
	rc_bridge_init_record(&bridge_status, "5GHz WDS radio startup", operation_status);
	if (wl_wds_cleanup_status != 0) {
		rc_bridge_init_record(&bridge_status,
			"5GHz WDS startup rollback cleanup",
			wl_wds_cleanup_status);
		bridge_setup_status = rc_first_service_start_status(
			bridge_setup_status, wl_wds_cleanup_status);
		logmessage(LOGNAME,
			   "blocking LAN bridge because 5GHz WDS rollback is incomplete (status=%d)",
			   wl_wds_cleanup_status);
	}
	operation_status = start_wifi_apcli_wl_with_mode_snapshot_and_cleanup_status(
		wl_radio_on, wl_mode_x, &wl_apcli_cleanup_status);
	rc_bridge_init_record(&bridge_status, "5GHz APCLI radio startup", operation_status);
	if (wl_apcli_cleanup_status != 0) {
		rc_bridge_init_record(&bridge_status,
			"5GHz APCLI startup rollback cleanup",
			wl_apcli_cleanup_status);
		bridge_setup_status = rc_first_service_start_status(
			bridge_setup_status, wl_apcli_cleanup_status);
		logmessage(LOGNAME,
			   "blocking LAN bridge because 5GHz AP-client rollback is incomplete (status=%d)",
			   wl_apcli_cleanup_status);
	}
#endif
	if (rt_guest_state_status == 0) {
		rt_guest_start_attempted = rt_radio_on != 0;
		rt_ap_start_status = start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status(
			rt_radio_on, rt_mode_x, is_ap_mode, &rt_ap_cleanup_status);
	} else {
		rt_ap_start_status = rt_guest_state_status;
	}
	rc_bridge_init_record(&bridge_status, "2.4GHz AP radio startup", rt_ap_start_status);
	if (rt_ap_cleanup_status != 0) {
		rc_bridge_init_record(&bridge_status,
			"2.4GHz AP startup rollback cleanup", rt_ap_cleanup_status);
		bridge_setup_status = rc_first_service_start_status(
			bridge_setup_status, rt_ap_cleanup_status);
		logmessage(LOGNAME,
			   "blocking LAN bridge because 2.4GHz AP rollback is incomplete (status=%d)",
			   rt_ap_cleanup_status);
	}
	operation_status = start_wifi_wds_rt_with_mode_snapshot_and_cleanup_status(
		rt_radio_on, rt_mode_x, &rt_wds_cleanup_status);
	rc_bridge_init_record(&bridge_status, "2.4GHz WDS radio startup", operation_status);
	if (rt_wds_cleanup_status != 0) {
		rc_bridge_init_record(&bridge_status,
			"2.4GHz WDS startup rollback cleanup",
			rt_wds_cleanup_status);
		bridge_setup_status = rc_first_service_start_status(
			bridge_setup_status, rt_wds_cleanup_status);
		logmessage(LOGNAME,
			   "blocking LAN bridge because 2.4GHz WDS rollback is incomplete (status=%d)",
			   rt_wds_cleanup_status);
	}
	operation_status = start_wifi_apcli_rt_with_mode_snapshot_and_cleanup_status(
		rt_radio_on, rt_mode_x, &rt_apcli_cleanup_status);
	rc_bridge_init_record(&bridge_status, "2.4GHz APCLI radio startup", operation_status);
	if (rt_apcli_cleanup_status != 0) {
		rc_bridge_init_record(&bridge_status,
			"2.4GHz APCLI startup rollback cleanup",
			rt_apcli_cleanup_status);
		bridge_setup_status = rc_first_service_start_status(
			bridge_setup_status, rt_apcli_cleanup_status);
		logmessage(LOGNAME,
			   "blocking LAN bridge because 2.4GHz AP-client rollback is incomplete (status=%d)",
			   rt_apcli_cleanup_status);
	}
#endif

	if (rt_radio_on)
		LED_CONTROL(LED_SW2G, LED_ON);

#if BOARD_HAS_5G_RADIO
	if (wl_radio_on)
		LED_CONTROL(LED_SW5G, LED_ON);
#endif

	/* Wait for newly started AP/WDS interfaces before exposing the LAN bridge. */
	operation_status = service_wait_seconds(1);
	operation_status = rc_bridge_init_wait_status(operation_status, errno);
	bridge_wait_status = operation_status;
	rc_bridge_init_record(&bridge_status, "wait for wireless AP startup", operation_status);

#if BOARD_RAM_SIZE < 64
	if (bridge_wait_status == 0) {
		doSystem("ifconfig %s txqueuelen %d", IFNAME_2G_MAIN, SHRINK_TX_QUEUE_LEN);
		doSystem("ifconfig %s txqueuelen %d", IFNAME_2G_GUEST, SHRINK_TX_QUEUE_LEN);
		doSystem("ifconfig %s txqueuelen %d", IFNAME_2G_APCLI, SHRINK_TX_QUEUE_LEN);
		doSystem("ifconfig %s txqueuelen %d", IFNAME_2G_WDS0, SHRINK_TX_QUEUE_LEN);
		doSystem("ifconfig %s txqueuelen %d", IFNAME_2G_WDS1, SHRINK_TX_QUEUE_LEN);
		doSystem("ifconfig %s txqueuelen %d", IFNAME_2G_WDS2, SHRINK_TX_QUEUE_LEN);
		doSystem("ifconfig %s txqueuelen %d", IFNAME_2G_WDS3, SHRINK_TX_QUEUE_LEN);
	}
#endif


#if BOARD_HAS_5G_RADIO
	if (!wl_radio_on || (wl_mode_x == 1 || wl_mode_x == 3)) {
		/* Preserve the hardware settle interval across handled signals. */
		radio_settle_status = service_wait_microseconds(500000U);
		radio_settle_status = rc_bridge_init_wait_status(radio_settle_status, errno);
		rc_bridge_init_record(&bridge_status, "wait for 5GHz radio settle", radio_settle_status);

		/* Even a failed settle wait must not leave the temporary AP interface up. */
		errno = 0;
		RC_BRIDGE_CAPTURE_STATUS(operation_status, ifconfig(IFNAME_5G_MAIN, 0, NULL, NULL));
		radio_down_errno = errno;
		rc_bridge_init_record(&bridge_status, "restore 5GHz main interface down", operation_status);
		radio_quiesce_status = rc_bridge_init_radio_quiesce_status(
			radio_quiesce_status, operation_status, radio_down_errno);
		if (rc_bridge_init_radio_config_restore_allowed(
			radio_settle_status, operation_status)) {
			RC_BRIDGE_CAPTURE_STATUS(operation_status, gen_ralink_config_5g(0));
			rc_bridge_init_record(&bridge_status, "restore 5GHz wireless configuration", operation_status);
		}
	}

	if (wl_radio_on)
		update_vga_clamp_wl(1);
#endif

#if !defined(USE_RT3352_MII)
	if (!rt_radio_on || (rt_mode_x == 1 || rt_mode_x == 3)) {
		/* Do not reconfigure the band until its full settle interval passes. */
		radio_settle_status = service_wait_microseconds(500000U);
		radio_settle_status = rc_bridge_init_wait_status(radio_settle_status, errno);
		rc_bridge_init_record(&bridge_status, "wait for 2.4GHz radio settle", radio_settle_status);

		/* Always quiesce the temporary AP interface, even if the wait failed. */
		errno = 0;
		RC_BRIDGE_CAPTURE_STATUS(operation_status, ifconfig(IFNAME_2G_MAIN, 0, NULL, NULL));
		radio_down_errno = errno;
		rc_bridge_init_record(&bridge_status, "restore 2.4GHz main interface down", operation_status);
		radio_quiesce_status = rc_bridge_init_radio_quiesce_status(
			radio_quiesce_status, operation_status, radio_down_errno);
		if (rc_bridge_init_radio_config_restore_allowed(
			radio_settle_status, operation_status)) {
			RC_BRIDGE_CAPTURE_STATUS(operation_status, gen_ralink_config_2g(0));
			rc_bridge_init_record(&bridge_status, "restore 2.4GHz wireless configuration", operation_status);
		}
	}

	if (rt_radio_on)
		update_vga_clamp_rt(1);
#endif

	guest_isolation_status = restart_guest_lan_isolation();
	operation_status = rc_bridge_init_guest_isolation_status(
		guest_isolation_status, errno);
	if (operation_status != 0)
		errno = operation_status;
	rc_bridge_init_record(&bridge_status, "guest LAN isolation", operation_status);

	/*
	 * Do not expose br0 until guest isolation has been applied and every
	 * required fail-closed guest-AP rollback has been verified. A containment
	 * error must also keep start_lan() from retrying bridge activation.
	 */
	guest_rollback_status = 0;
	if (rc_bridge_init_guest_ap_rollback_required(&bridge_status)) {
		guest_rollback_status = wireless_guest_init_bridge_fail_closed(
			rt_guest_was_up, wl_guest_was_up,
			rt_guest_start_attempted, wl_guest_start_attempted, 1,
			guest_isolation_status != 0);
		rc_bridge_init_record(&bridge_status,
			"guest AP rollback after LAN bridge startup failure",
			guest_rollback_status);
	}

	bridge_required_status = rc_first_service_start_status(
		bridge_setup_status, radio_quiesce_status);
	lan_bridge_start_block_status =
		rc_bridge_init_bridge_up_block_status_after_guest_rollback(
			bridge_required_status, bridge_wait_status,
			guest_rollback_status);
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	if (lan_bridge_start_block_status == 0 && !is_ap_mode &&
	    vlan_config_snapshot_valid) {
		operation_status = rc_bridge_init_mode_snapshot_publish(
			&lan_startup_bridge_mode_snapshot, 0,
			vlan_config_snapshot.bridge_mode, SWAPI_WAN_BRIDGE_DISABLE);
		if (operation_status != 0) {
			lan_bridge_start_block_status = operation_status;
			rc_bridge_init_record(&bridge_status,
				"cache startup WAN bridge selector", operation_status);
		}
	}
#endif
	if (lan_bridge_start_block_status == 0) {
		lan_bridge_start_allowed = 1;
		RC_BRIDGE_CAPTURE_STATUS(operation_status, ifconfig(IFNAME_BR, IFUP, NULL, NULL));
		rc_bridge_init_record(&bridge_status, "bring up LAN bridge", operation_status);
	} else {
		lan_bridge_start_allowed = 0;
		logmessage(LOGNAME,
			   "not bringing up LAN bridge because required setup, wireless readiness or guest isolation rollback was not verified (status=%d)",
			   lan_bridge_start_block_status);
	}

	RC_BRIDGE_CAPTURE_STATUS(operation_status,
		nvram_set_int_temp("reload_svc_wl", 0));
	rc_bridge_init_record(&bridge_status,
			      "clear wireless service reload marker",
			      operation_status);
	RC_BRIDGE_CAPTURE_STATUS(operation_status,
		nvram_set_int_temp("reload_svc_rt", 0));
	rc_bridge_init_record(&bridge_status,
			      "clear router service reload marker",
			      operation_status);

	if (bridge_status.first_status != 0)
		logmessage(LOGNAME,
			   "LAN bridge initialization incomplete: %s failed first (status=%d; failed_operations=%u)",
			   bridge_status.first_operation ? bridge_status.first_operation : "unknown",
			   bridge_status.first_status, bridge_status.failure_count);
	return rc_bridge_init_result(&bridge_status);
}
/* Keep RC_BRIDGE_CAPTURE_STATUS visible to switch_config_* below. */


/*
 * Resolve multicast bridge behavior from one NVRAM generation. Include the
 * AP/router selector in that generation and reject a stale caller mode before
 * using mode-specific fields or applying bridge configuration.
 */
static int
lan_bridge_multicast_nvram_snapshot(int is_ap_mode, int *igmp_snoop,
                                    int *wired_m2u, int *mr_enable,
                                    int *igmp_static_port, int *bridge_mode,
                                    int bridge_mode_override_valid,
                                    int bridge_mode_override)
{
	struct nvram_transaction transaction;
	int status, end_status;
	int snapshot_ap_mode = 0;

	if (!igmp_snoop || !wired_m2u || !mr_enable || !igmp_static_port)
		return EINVAL;
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	if (!bridge_mode)
		return EINVAL;
	*bridge_mode = SWAPI_WAN_BRIDGE_DISABLE;
#else
	(void)bridge_mode;
	(void)bridge_mode_override_valid;
	(void)bridge_mode_override;
#endif
	*mr_enable = 0;
	*igmp_static_port = -1;

	status = lan_dhcp_snapshot_begin(&transaction);
	if (status != 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}

	/* Match the caller's mode to this exact selector generation. */
	status = lan_nvram_snapshot_match_status(
		&transaction, "wan_route_x", "IP_Bridged", &snapshot_ap_mode);
	if (status == 0)
		status = rc_ap_mode_snapshot_matches(is_ap_mode, snapshot_ap_mode);
	if (status == 0)
		status = lan_nvram_snapshot_int_status(
			&transaction, "ether_igmp", igmp_snoop);
	if (status == 0)
		status = lan_nvram_snapshot_int_status(
			&transaction, "ether_m2u", wired_m2u);
	if (status == 0 && !is_ap_mode)
		status = lan_nvram_snapshot_match_status(
			&transaction, "mr_enable_x", "1", mr_enable);
	if (status == 0 && is_ap_mode)
		status = lan_nvram_snapshot_int_status(
			&transaction, "ether_uport", igmp_static_port);
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	if (status == 0 && !is_ap_mode) {
		if (bridge_mode_override_valid) {
			if (bridge_mode_override < 0 || bridge_mode_override > 7)
				status = EINVAL;
			else
				*bridge_mode = bridge_mode_override;
		} else {
			status = lan_wan_bridge_mode_snapshot_status(
				&transaction, bridge_mode);
		}
	}
#endif

	errno = 0;
	end_status = lan_dhcp_snapshot_end(&transaction);
	if (status == 0 && end_status != 0)
		status = errno > 0 ? errno : EIO;
	if (status != 0)
		goto failed;
	return 0;

failed:
	if (status <= 0)
		status = EIO;
	errno = status;
	return status;
}

int
config_bridge(int is_ap_mode)
{
    const char *wired_ifname;
    const char *first_failure = NULL;
    int multicast_router, multicast_querier, igmp_static_port;
    int igmp_snoop, wired_m2u, mr_enable = 0;
    int multicast_to_unicast, hardware_igmp_snooping;
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
    int bridge_mode;
#endif
    int failure_count = 0;
    int status;
    static const rc_bridge_config_ops_t ops = {
        br_set_param_int,
        brport_set_m2u,
        phy_igmp_static_port,
        phy_igmp_snooping
    };

    status = lan_bridge_multicast_nvram_snapshot(
        is_ap_mode, &igmp_snoop, &wired_m2u, &mr_enable,
        &igmp_static_port,
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
        &bridge_mode,
        lan_bridge_config_mode_override_valid,
        lan_bridge_config_mode_override
#else
        NULL,
        0, 0
#endif
    );
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
    lan_bridge_config_mode_override_valid = 0;
#endif
    if (status != 0) {
        logmessage(LOGNAME,
                   "cannot validate LAN bridge multicast configuration against the caller's AP/router mode and NVRAM snapshot (status=%d)",
                   status);
        errno = status;
        return status;
    }

    status = rc_bridge_config_m2u_selectors_status(
        igmp_snoop, wired_m2u, &multicast_to_unicast,
        &hardware_igmp_snooping);
    if (status != 0) {
        logmessage(LOGNAME,
                   "invalid LAN bridge multicast selectors (ether_igmp=%d ether_m2u=%d; status=%d)",
                   igmp_snoop, wired_m2u, status);
        errno = status;
        return status;
    }

    if (!is_ap_mode) {
        if (mr_enable) {
            multicast_router = 2;
            multicast_querier = 0;
        } else {
            multicast_router = 1;
            multicast_querier = 1;
        }
        wired_ifname = IFNAME_LAN;
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
        if (bridge_mode != SWAPI_WAN_BRIDGE_DISABLE)
            wired_ifname = "eth2.1";
#endif
    } else {
        multicast_router = 0;
        multicast_querier = 1;
#if defined (AP_MODE_LAN_TAGGED)
        wired_ifname = IFNAME_LAN;
#else
        wired_ifname = IFNAME_MAC;
#endif
    }

    status = rc_bridge_config_apply(
        &ops, IFNAME_BR, wired_ifname, multicast_router, multicast_querier,
        1, igmp_snoop,
        multicast_to_unicast,
        igmp_static_port,
        hardware_igmp_snooping,
        &failure_count, &first_failure);
    if (status != 0)
        logmessage(LOGNAME,
                   "LAN bridge multicast setup incomplete: %s failed first (status=%d; failed_operations=%d)",
                   first_failure ? first_failure : "validation",
                   status, failure_count);
    return status;
}

int
switch_config_link(void)
{
    rc_bridge_init_status_t link_status;
    int link_modes[BOARD_NUM_ETH_EPHY];
    int flow_modes[BOARD_NUM_ETH_EPHY];
    int operation_status;
    int read_status;
    int i;

    rc_bridge_init_status_reset(&link_status);

    /*
     * Use one NVRAM generation for every port's speed and flow-control
     * selector. No PHY changes are permitted until the snapshot is complete.
     */
    read_status = lan_switch_link_nvram_snapshot(link_modes, flow_modes);
    if (read_status != 0)
        return read_status;

    /* No switch port is touched until every WAN/LAN selector is readable. */
    RC_BRIDGE_CAPTURE_STATUS(operation_status, phy_set_link_port(SWAPI_PORT_WAN, link_modes[0], flow_modes[0]));
    rc_bridge_init_record(&link_status, "WAN link control", operation_status);

    for (i = 0; i < BOARD_NUM_ETH_EPHY-1; i++) {
        RC_BRIDGE_CAPTURE_STATUS(operation_status, phy_set_link_port(SWAPI_PORT_LAN1+i,
						       link_modes[i+1], flow_modes[i+1]));
        rc_bridge_init_record(&link_status, "LAN link control", operation_status);
    }

    if (link_status.first_status != 0)
        logmessage(LOGNAME,
                   "switch port link configuration incomplete: %s failed first (status=%d; failed_operations=%u)",
                   link_status.first_operation ? link_status.first_operation : "unknown",
                   link_status.first_status, link_status.failure_count);
    return rc_bridge_init_result(&link_status);
}

int
switch_config_base(void)
{
	rc_bridge_init_status_t base_status;
	int operation_status;
	int read_status;
	int ether_jumbo, ether_green, ether_eee;

	rc_bridge_init_status_reset(&base_status);
	read_status = lan_switch_base_nvram_snapshot(
		&ether_jumbo, &ether_green, &ether_eee);
	if (read_status != 0)
		return read_status;

	/* LED indication is best-effort; it does not affect forwarding setup. */
	(void)update_ether_leds();

	RC_BRIDGE_CAPTURE_STATUS(operation_status, phy_jumbo_frames(ether_jumbo));
	rc_bridge_init_record(&base_status, "jumbo frame setting", operation_status);
	RC_BRIDGE_CAPTURE_STATUS(operation_status, phy_green_ethernet(ether_green));
	rc_bridge_init_record(&base_status, "green Ethernet setting", operation_status);
	RC_BRIDGE_CAPTURE_STATUS(operation_status, phy_eee_lpi(ether_eee));
	rc_bridge_init_record(&base_status, "EEE LPI setting", operation_status);

	if (base_status.first_status != 0)
		logmessage(LOGNAME,
			   "switch base configuration incomplete: %s failed first (status=%d; failed_operations=%u)",
			   base_status.first_operation ? base_status.first_operation : "unknown",
			   base_status.first_status, base_status.failure_count);
	return rc_bridge_init_result(&base_status);
}

int
switch_config_storm(void)
{
	rc_bridge_init_status_t storm_status;
	int operation_status;
	int read_status;
	int controlrate_unknown_unicast;
	int controlrate_unknown_multicast;
	int controlrate_multicast;
	int controlrate_broadcast;

	rc_bridge_init_status_reset(&storm_status);
	read_status = lan_switch_storm_nvram_snapshot(
		&controlrate_unknown_unicast, &controlrate_unknown_multicast,
		&controlrate_multicast, &controlrate_broadcast);
	if (read_status != 0)
		return read_status;

	RC_BRIDGE_CAPTURE_STATUS(operation_status, phy_storm_unicast_unknown(controlrate_unknown_unicast));
	rc_bridge_init_record(&storm_status, "unknown-unicast storm control", operation_status);
	RC_BRIDGE_CAPTURE_STATUS(operation_status, phy_storm_multicast_unknown(controlrate_unknown_multicast));
	rc_bridge_init_record(&storm_status, "unknown-multicast storm control", operation_status);
	RC_BRIDGE_CAPTURE_STATUS(operation_status, phy_storm_multicast(controlrate_multicast));
	rc_bridge_init_record(&storm_status, "multicast storm control", operation_status);
	RC_BRIDGE_CAPTURE_STATUS(operation_status, phy_storm_broadcast(controlrate_broadcast));
	rc_bridge_init_record(&storm_status, "broadcast storm control", operation_status);

	if (storm_status.first_status != 0)
		logmessage(LOGNAME,
			   "switch storm-control configuration incomplete: %s failed first (status=%d; failed_operations=%u)",
			   storm_status.first_operation ? storm_status.first_operation : "unknown",
			   storm_status.first_status, storm_status.failure_count);
	return rc_bridge_init_result(&storm_status);
}

static int
switch_config_vlan_internal(int first_call, int *bridge_mode_out)
{
	rc_bridge_vlan_rule_t vlan_rules[SWAPI_VLAN_RULE_NUM];
	int operation_status;
	int operation_errno;
	int status;
#if defined(USE_RT3352_MII)
	int inic_interface_up;
	int inic_interface_flags, inic_interface_error;
	int mlme_radio_rt = 0;
	int inic_isolation_reset_required = 0;
#endif
	int bridge_mode, bwan_isolation, is_vlan_filter;
	int vlan_vid[SWAPI_VLAN_RULE_NUM] = {0};
	int vlan_pri[SWAPI_VLAN_RULE_NUM] = {0};
	int vlan_tag[SWAPI_VLAN_RULE_NUM] = {0};
	unsigned int vrule;

	if (bridge_mode_out)
		*bridge_mode_out = SWAPI_WAN_BRIDGE_DISABLE;
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	if (lan_switch_vlan_snapshot_override_valid) {
		lan_switch_vlan_snapshot_override_valid = 0;
		bridge_mode = lan_switch_vlan_snapshot_override.bridge_mode;
		bwan_isolation = lan_switch_vlan_snapshot_override.bwan_isolation;
		is_vlan_filter = lan_switch_vlan_snapshot_override.is_vlan_filter;
		memcpy(vlan_vid, lan_switch_vlan_snapshot_override.vlan_vid,
		       sizeof(vlan_vid));
		memcpy(vlan_pri, lan_switch_vlan_snapshot_override.vlan_pri,
		       sizeof(vlan_pri));
		memcpy(vlan_tag, lan_switch_vlan_snapshot_override.vlan_tag,
		       sizeof(vlan_tag));
	} else
#endif
	{
		status = lan_switch_vlan_nvram_snapshot(
			&bridge_mode, &bwan_isolation, &is_vlan_filter,
			vlan_vid, vlan_pri, vlan_tag);
		if (status != 0) {
			logmessage(LOGNAME,
				   "switch VLAN configuration aborted because its NVRAM snapshot is incomplete (status=%d)",
				   status);
			errno = status;
			return status;
		}
	}
	if (is_vlan_filter) {
#if defined(USE_MTK_ESW)
		/* MT7620 and MT7628 ESW not support port matrix + security */
		if (bwan_isolation == SWAPI_WAN_BWAN_ISOLATION_BETWEEN)
			bwan_isolation = SWAPI_WAN_BWAN_ISOLATION_NONE;
#endif
		if (is_vlan_vid_valid(vlan_vid[SWAPI_VLAN_RULE_WAN_INET]))
			vlan_tag[SWAPI_VLAN_RULE_WAN_INET] = 1;
		else
			vlan_vid[SWAPI_VLAN_RULE_WAN_INET] = 0;

		if (is_vlan_vid_valid(vlan_vid[SWAPI_VLAN_RULE_WAN_IPTV]))
			vlan_tag[SWAPI_VLAN_RULE_WAN_IPTV] = 1;
		else
			vlan_vid[SWAPI_VLAN_RULE_WAN_IPTV] = 0;
	}

	/*
	 * Keep the WAN PHY isolated until every VLAN rule is accepted. The policy
	 * stops at the first failed write and never applies bridge mode to a
	 * partially programmed VLAN table.
	 */
	for (vrule = 0; vrule < SWAPI_VLAN_RULE_NUM; ++vrule) {
		vlan_rules[vrule].vid = vlan_vid[vrule];
		vlan_rules[vrule].priority = vlan_pri[vrule];
		vlan_rules[vrule].tagged = vlan_tag[vrule];
	}
	{
		static const rc_bridge_vlan_apply_ops_t apply_ops = {
			phy_ports_wan_power, phy_vlan_rule_set, phy_bridge_mode
		};

		operation_status = rc_bridge_vlan_topology_apply(
			&apply_ops, vlan_rules, SWAPI_VLAN_RULE_NUM,
			(unsigned int)bridge_mode, bwan_isolation);
	}
	if (operation_status != 0) {
		if (operation_status > 0)
			errno = operation_status;
		else if (errno <= 0)
			errno = EIO;
		operation_errno = errno;
		logmessage(LOGNAME,
			   "switch VLAN/bridge topology update failed (status=%d); topology remains fail-closed",
			   operation_status);
		rc_service_lifecycle_restore_errno(operation_errno);
		return operation_status;
	}

#if defined(USE_RT3352_MII)
	if (!first_call) {
		// Clear isolation only after both the iNIC interface probe and radio state are known.
		errno = 0;
		inic_interface_flags = get_interface_flags(IFNAME_INIC_MAIN);
		inic_interface_error = errno;
		status = rc_bridge_init_inic_interface_probe_status(
			inic_interface_flags, inic_interface_error);
		if (status != 0) {
			logmessage(LOGNAME,
				   "cannot determine iNIC main interface state before clearing switch isolation (status=%d)",
				   status);
			errno = status;
			return status;
		}
		inic_interface_up = inic_interface_flags >= 0 &&
			(inic_interface_flags & IFF_UP) != 0;
		status = inic_interface_up ?
			lan_nvram_get_int_status("mlme_radio_rt", &mlme_radio_rt) : 0;
		operation_status = rc_bridge_init_inic_isolation_reset_required(
			inic_interface_up, status, mlme_radio_rt,
			&inic_isolation_reset_required);
		if (operation_status != 0) {
			logmessage(LOGNAME,
				   "cannot determine iNIC radio state before clearing switch isolation (status=%d)",
				   operation_status);
			errno = operation_status > 0 ? operation_status : EIO;
			return operation_status;
		}
		if (inic_isolation_reset_required) {
			RC_BRIDGE_CAPTURE_STATUS(operation_status, phy_isolate_inic(0));
			status = rc_bridge_init_inic_isolation_reset_status(
				inic_isolation_reset_required, operation_status);
			if (status != 0) {
				errno = status;
				logmessage(LOGNAME,
					   "required iNIC isolation reset failed (status=%d); VLAN restart remains fail-closed",
					   status);
				rc_service_lifecycle_restore_errno(status);
				return status;
			}
		}
	}
#endif

	if (bridge_mode_out)
		*bridge_mode_out = bridge_mode;
	return 0;
}

int
switch_config_vlan_with_result(int first_call, int *bridge_mode_out)
{
	if (!bridge_mode_out) {
		errno = EINVAL;
		return EINVAL;
	}
	return switch_config_vlan_internal(first_call, bridge_mode_out);
}

int
switch_config_vlan(int first_call)
{
	return switch_config_vlan_internal(first_call, NULL);
}

int
restart_switch_config_vlan(void)
{
	int start_status = 0;
	int start_errno = 0;
	int operation_status;
	int operation_errno;
	int wan_quiesce_status;
	int is_ap_mode, ap_mode_status;
#if !defined (USE_GMAC2_TO_GPHY) && !defined (USE_GMAC2_TO_GSW)
	int pvid_wan_before, pvid_wan_after;
#endif

	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	if (ap_mode_status != 0) {
		int ap_mode_errno = rc_service_start_status_errno(
			ap_mode_status, errno);

		logmessage(LOGNAME,
			   "switch VLAN restart aborted because AP/router mode cannot be verified (status=%d)",
			   ap_mode_status);
		rc_service_lifecycle_restore_errno(ap_mode_errno);
		return ap_mode_status;
	}
	if (is_ap_mode)
		return 0;

#if !defined (USE_GMAC2_TO_GPHY) && !defined (USE_GMAC2_TO_GSW)
	pvid_wan_before = phy_vlan_pvid_wan_get();
	if (pvid_wan_before < 0) {
		int pvid_wan_before_errno = rc_service_start_status_errno(
			pvid_wan_before, errno);

		logmessage(LOGNAME,
			   "switch VLAN restart aborted because WAN PVID cannot be read (status=%d)",
			   pvid_wan_before);
		rc_service_lifecycle_restore_errno(pvid_wan_before_errno);
		return pvid_wan_before;
	}
#endif

	operation_status = notify_reset_detect_link();
	operation_errno = errno;
	rc_service_start_record_first_failure(
		&start_status, &start_errno, operation_status, operation_errno);
	if (operation_status != 0)
		logmessage(LOGNAME,
			   "switch VLAN restart continues after detect_link reset notification failed (status=%d)",
			   operation_status);

	RC_BRIDGE_CAPTURE_STATUS(operation_status, switch_config_vlan(0));
	operation_errno = errno;
	rc_service_start_record_first_failure(
		&start_status, &start_errno, operation_status, operation_errno);

#if !defined (USE_GMAC2_TO_GPHY) && !defined (USE_GMAC2_TO_GSW)
	if (operation_status == 0) {
		/*
		 * Keep the WAN PHY quiesced until the new PVID is verified. If it
		 * changed (or cannot be read), full_restart_wan() must reconcile
		 * WAN services before external forwarding is enabled again.
		 */
		pvid_wan_after = phy_vlan_pvid_wan_get();
		operation_errno = errno;
		if (pvid_wan_after < 0) {
			int pvid_read_status = switch_status_vlan_pvid_read_error(
				pvid_wan_before, pvid_wan_after);

			rc_service_start_record_first_failure(
				&start_status, &start_errno,
				pvid_read_status, operation_errno);
			logmessage(LOGNAME,
				   "WAN PVID sample failed after VLAN reconfiguration (%d); forcing WAN restart",
				   pvid_wan_after);
		}
		if (switch_status_vlan_pvid_restart_required(
			    pvid_wan_before, pvid_wan_after)) {
			operation_status = full_restart_wan();
			operation_errno = errno;
			rc_service_start_record_first_failure(
				&start_status, &start_errno,
				operation_status, operation_errno);
			if (operation_status != 0)
				logmessage(LOGNAME,
					   "WAN restart after VLAN/PVID reconciliation failed (status=%d)",
					   operation_status);
			if (start_status != 0)
				rc_service_lifecycle_restore_errno(start_errno);
			/* full_restart_wan() owns the WAN PHY restore on this path. */
			return start_status;
		}
	}
#endif

	/* No full WAN restart is needed; restore forwarding after PVID validation. */
	if (operation_status == 0)
		operation_status = rc_bridge_vlan_topology_restore_wan(
			operation_status, phy_ports_wan_power);
	operation_errno = errno;
	rc_service_start_record_first_failure(
		&start_status, &start_errno, operation_status, operation_errno);
	if (operation_status != 0) {
		wan_quiesce_status = rc_bridge_init_switch_power_status(
			phy_ports_wan_power, 0);
		if (wan_quiesce_status != 0)
			logmessage(LOGNAME,
				   "VLAN topology update/WAN PHY restore failed (status=%d) and WAN PHY quiesce retry failed (status=%d)",
				   operation_status, wan_quiesce_status);
	}
	if (start_status != 0)
		rc_service_lifecycle_restore_errno(start_errno);
	return start_status;
}
int
is_vlan_vid_valid(int vlan_vid)
{
	if (vlan_vid == 2)
		return 1;
	return (vlan_vid >= MIN_EXT_VLAN_VID && vlan_vid < 4095) ? 1 : 0;
}

#if (BOARD_NUM_ETH_LEDS > 0)
/*
 * LED policy spans several WebUI settings; resolve all of them from one
 * NVRAM generation so concurrent applies cannot mix band/enable values.
 */
static int
lan_ether_led_nvram_snapshot(int *led0, int *led1, int *led_enabled)
{
	struct nvram_transaction transaction;
	int status, end_status;

	if (!led0 || !led_enabled)
		return EINVAL;
#if (BOARD_NUM_ETH_LEDS > 1)
	if (!led1)
		return EINVAL;
#else
	(void)led1;
#endif
	status = lan_dhcp_snapshot_begin(&transaction);
	if (status != 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}

	status = lan_nvram_snapshot_int_status(
		&transaction, "ether_led0", led0);
#if (BOARD_NUM_ETH_LEDS > 1)
	if (status == 0)
		status = lan_nvram_snapshot_int_status(
			&transaction, "ether_led1", led1);
#endif
	if (status == 0)
		status = lan_nvram_snapshot_int_status(
			&transaction, "led_ether_t", led_enabled);

	errno = 0;
	end_status = lan_dhcp_snapshot_end(&transaction);
	if (status == 0 && end_status != 0)
		status = errno > 0 ? errno : EIO;
	if (status != 0)
		goto failed;
	return 0;

failed:
	if (status <= 0)
		status = EIO;
	errno = status;
	return status;
}
#endif

int
update_ether_leds(void)
{
#if (BOARD_NUM_ETH_LEDS > 1)
	int led0, led1, led_enabled, status;
	int first_status = 0, first_errno = 0, operation_status;

	status = lan_ether_led_nvram_snapshot(&led0, &led1, &led_enabled);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read Ethernet LED configuration; preserving hardware state (status=%d)",
			   status);
		errno = status;
		return status;
	}

	if (!led_enabled) {
		led0 = SWAPI_LED_OFF;
		led1 = SWAPI_LED_OFF;
	}
#if BOARD_ETH_LED_SWAP
	operation_status = phy_led_mode_green(led1);
	if (operation_status != 0 && first_status == 0) {
		first_status = operation_status;
		first_errno = operation_status > 0 ? operation_status :
			(errno > 0 ? errno : EIO);
	}
	operation_status = phy_led_mode_yellow(led0);
#else
	operation_status = phy_led_mode_green(led0);
	if (operation_status != 0 && first_status == 0) {
		first_status = operation_status;
		first_errno = operation_status > 0 ? operation_status :
			(errno > 0 ? errno : EIO);
	}
	operation_status = phy_led_mode_yellow(led1);
#endif
	if (operation_status != 0 && first_status == 0) {
		first_status = operation_status;
		first_errno = operation_status > 0 ? operation_status :
			(errno > 0 ? errno : EIO);
	}
	if (first_status != 0) {
		errno = first_errno;
		logmessage(LOGNAME,
			   "cannot apply Ethernet LED configuration (status=%d)",
			   first_status);
	}
	return first_status;
#elif (BOARD_NUM_ETH_LEDS == 1)
	int led0, led_enabled, status;

	status = lan_ether_led_nvram_snapshot(&led0, NULL, &led_enabled);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read Ethernet LED configuration; preserving hardware state (status=%d)",
			   status);
		errno = status;
		return status;
	}

	if (!led_enabled)
		led0 = SWAPI_LED_OFF;
#if BOARD_ETH_LED_SWAP
	status = phy_led_mode_yellow(led0);
#else
	status = phy_led_mode_green(led0);
#endif
	if (status != 0) {
		if (status > 0)
			errno = status;
		else if (errno <= 0)
			errno = EIO;
		logmessage(LOGNAME,
			   "cannot apply Ethernet LED configuration (status=%d)",
			   status);
	}
	return status;
#else
	return 0;
#endif
}

struct lan_nvram_set_context {
	int temporary;
};

static int
lan_nvram_get_checked(void *context, const char *param_name, char **value)
{
	(void)context;
	return nvram_get_checked(param_name, value);
}

static int
lan_nvram_set_value_status(void *context, const char *param_name,
			   const char *value)
{
	const struct lan_nvram_set_context *set_context =
		(const struct lan_nvram_set_context *)context;
	int api_result, saved_errno;

	errno = 0;
	if (set_context && set_context->temporary)
		api_result = nvram_set_temp(param_name, value);
	else
		api_result = nvram_set(param_name, value);
	saved_errno = errno;
	return rc_wan_nvram_write_status(api_result, saved_errno);
}

int
reset_lan_temp_status(void)
{
	char lan_ipaddr[16], lan_netmask[16];
	struct nvram_transaction snapshot_transaction;
	struct rc_wan_nvram_snapshot_field snapshot_fields[2];
	struct rc_wan_nvram_value persistent_values[2];
	struct rc_wan_nvram_value runtime_values[5];
	const struct lan_nvram_set_context persistent_context = { 0 };
	const struct lan_nvram_set_context temporary_context = { 1 };
	unsigned int persistent_count = 0;
	int status;

	/*
	 * Defaulting and runtime publication operate on one persistent subnet
	 * generation; never combine an address and mask across separate commits.
	 */
	snapshot_fields[0].param_name = "lan_ipaddr";
	snapshot_fields[0].destination = lan_ipaddr;
	snapshot_fields[0].destination_size = sizeof(lan_ipaddr);
	snapshot_fields[1].param_name = "lan_netmask";
	snapshot_fields[1].destination = lan_netmask;
	snapshot_fields[1].destination_size = sizeof(lan_netmask);
	status = rc_wan_nvram_copy_snapshot(
		snapshot_fields, 2, lan_dhcp_snapshot_begin,
		lan_dhcp_snapshot_get, lan_dhcp_snapshot_end,
		&snapshot_transaction);
	if (status != 0)
		goto failed;

	/*
	 * Preserve the legacy defaulting rules. When the address is absent,
	 * publish the mask first and the address last: the still-empty address
	 * remains the retry sentinel if the second NVRAM write fails.
	 */
	if (!lan_ipaddr[0]) {
		status = rc_wan_nvram_copy_text(DEF_LAN_ADDR, lan_ipaddr,
					       sizeof(lan_ipaddr));
		if (status != 0)
			goto failed;
		status = rc_wan_nvram_copy_text(DEF_LAN_MASK, lan_netmask,
					       sizeof(lan_netmask));
		if (status != 0)
			goto failed;
		status = lan_default_subnet_publish_with(
			lan_ipaddr, lan_netmask, lan_nvram_set_value_status,
			(void *)&persistent_context);
		if (status != 0)
			goto failed;
	} else if (!lan_netmask[0]) {
		status = rc_wan_nvram_copy_text(DEF_LAN_MASK, lan_netmask,
					       sizeof(lan_netmask));
		if (status != 0)
			goto failed;
		persistent_values[persistent_count].param_name = "lan_netmask";
		persistent_values[persistent_count++].value = lan_netmask;
	}

	if (!lan_dhcp_static_interface_tuple_is_valid(lan_ipaddr, lan_netmask)) {
		status = EINVAL;
		logmessage(LOGNAME,
			   "refusing to publish invalid static LAN address/netmask as runtime state");
		goto failed;
	}

	if (persistent_count != 0) {
		status = rc_wan_nvram_set_required_values(
			persistent_values, persistent_count,
			lan_nvram_set_value_status, (void *)&persistent_context);
		if (status != 0)
			goto failed;
	}

	runtime_values[0].param_name = "lan_ipaddr_t";
	runtime_values[0].value = lan_ipaddr;
	runtime_values[1].param_name = "lan_netmask_t";
	runtime_values[1].value = lan_netmask;
	runtime_values[2].param_name = "lan_gateway_t";
	runtime_values[2].value = "";
	runtime_values[3].param_name = "lan_domain_t";
	runtime_values[3].value = "";
	runtime_values[4].param_name = "lan_dns_t";
	runtime_values[4].value = "";

	status = rc_wan_nvram_set_required_values(
		runtime_values, 5, lan_nvram_set_value_status,
		(void *)&temporary_context);
	if (status != 0)
		goto failed;
	return 0;

failed:
	if (status <= 0)
		status = EIO;
	errno = status;
	logmessage(LOGNAME,
		   "cannot initialize required LAN address/runtime NVRAM state (status=%d)",
		   status);
	errno = status;
	return status;
}

int
reset_lan_vars_status(void)
{
	char lan_hwaddr[24];
	struct rc_wan_nvram_value value;
	const struct lan_nvram_set_context persistent_context = { 0 };
	int status;

	status = rc_wan_nvram_copy_value(lan_nvram_get_checked, NULL,
					 "il0macaddr", lan_hwaddr,
					 sizeof(lan_hwaddr));
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "cannot read required LAN hardware address (status=%d)",
			   status);
		errno = status;
		return status;
	}

	value.param_name = "lan_hwaddr";
	value.value = lan_hwaddr;
	status = rc_wan_nvram_set_required_values(
		&value, 1, lan_nvram_set_value_status,
		(void *)&persistent_context);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "cannot publish required LAN hardware address (status=%d)",
			   status);
		errno = status;
	}
	return status;
}

void
reset_lan_temp(void)
{
	(void)reset_lan_temp_status();
}

void
reset_lan_vars(void)
{
	(void)reset_lan_vars_status();
}

static int
create_hosts_lan_internal(const char *lan_ipaddr, const char *lan_dname,
                          int prelocked_hosts_lock)
{
	char hostname_backup[] = "/etc/hostname.rollback.XXXXXX";
	char hosts_backup[] = "/etc/hosts.rollback.XXXXXX";
	FILE *hostname_fp = NULL, *hosts_fp = NULL;
	char hostname_temp[] = "/etc/hostname.XXXXXX";
	char hosts_temp[] = "/etc/hosts.XXXXXX";
	char *lan_hname;
	int saved_errno = 0;
	int hosts_lock = prelocked_hosts_lock;
	int owns_hosts_lock = (prelocked_hosts_lock < 0);
#if defined (USE_IPV6)
	int ipv6_type, ipv6_type_status;
	char lan_addr6_host[INET6_ADDRSTRLEN] = {0};
#endif

	if (prelocked_hosts_lock < -1) {
		errno = EINVAL;
		return EINVAL;
	}

	lan_hname = get_our_hostname();
	if (!lan_hname) {
		saved_errno = errno ? errno : EIO;
		errno = saved_errno;
		logmessage(LOGNAME,
			   "cannot read local hostname before LAN hostname publication (status=%d)",
			   saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return saved_errno;
	}

	if (!dhcp_lease_ipv4_is_valid(lan_ipaddr) || !lan_dname ||
	    (*lan_dname && !dnsmasq_valid_server_domain(lan_dname)) ||
	    !is_valid_hostname(lan_hname)) {
		errno = EINVAL;
		logmessage(LOGNAME, "refusing unsafe LAN hostname input");
		rc_service_lifecycle_restore_errno(EINVAL);
		return EINVAL;
	}

#if defined (USE_IPV6)
	ipv6_type_status = get_lan_addr6_host_snapshot_status(
		&ipv6_type, lan_addr6_host, sizeof(lan_addr6_host));
	if (ipv6_type_status != 0) {
		errno = ipv6_type_status;
		logmessage(LOGNAME,
			   "refusing to publish LAN hostname files without a consistent IPv6 service/address snapshot (status=%d)",
			   ipv6_type_status);
		rc_service_lifecycle_restore_errno(ipv6_type_status);
		return ipv6_type_status;
	}
#endif

	/* Stage both files completely before replacing either live pathname. */
	hostname_fp = dnsmasq_file_open(hostname_temp);
	if (!hostname_fp)
		goto failed;
	hosts_fp = dnsmasq_file_open(hosts_temp);
	if (!hosts_fp)
		goto failed;

	fprintf(hostname_fp, "%s\n", lan_hname);
	fprintf(hosts_fp, "%s %s %s\n", "127.0.0.1", "localhost.localdomain", "localhost");
	if (strlen(lan_dname) > 0)
		fprintf(hosts_fp, "%s %s.%s %s\n", lan_ipaddr, lan_hname, lan_dname, lan_hname);
	else
		fprintf(hosts_fp, "%s %s\n", lan_ipaddr, lan_hname);
	fprintf(hosts_fp, "%s %s\n", lan_ipaddr, "my.router");

	/* Preserve administrator-defined host entries across AP lease updates. */
	if (dnsmasq_file_is_safe_regular("/tmp/hosts.static") == 0) {
		saved_errno = load_user_config(hosts_fp, "/tmp", "hosts.static", NULL);
		if (saved_errno != 0)
			goto failed;
	} else if (errno != ENOENT) {
		logmessage(LOGNAME, "skipping unsafe static DHCP host snapshot (errno=%d)", errno);
	}

#if defined (USE_IPV6)
	if (ipv6_type != IPV6_DISABLED) {
		fprintf(hosts_fp, "%s %s %s\n", "::1", "localhost.localdomain", "localhost");
		if (lan_addr6_host[0]) {
			if (strlen(lan_dname) > 0)
				fprintf(hosts_fp, "%s %s.%s %s\n", lan_addr6_host, lan_hname, lan_dname, lan_hname);
			else
				fprintf(hosts_fp, "%s %s\n", lan_addr6_host, lan_hname);
			fprintf(hosts_fp, "%s %s\n", lan_addr6_host, "my.router");
		}
	}
#endif

	if (owns_hosts_lock) {
		hosts_lock = dnsmasq_lifecycle_lock_acquire_path(
			DNSMASQ_HOSTNAME_LOCK_FILE, DNSMASQ_LIFECYCLE_LOCK_WAIT_SECONDS);
		if (hosts_lock < 0) {
			saved_errno = errno ? errno : EIO;
			goto failed;
		}
	}
	{
		FILE *staged_hostname_fp = hostname_fp;
		FILE *staged_hosts_fp = hosts_fp;
		hostname_fp = NULL;
		hosts_fp = NULL;
		if (dnsmasq_file_publish_pair(staged_hostname_fp, hostname_temp,
					      "/etc/hostname", hostname_backup,
					      staged_hosts_fp, hosts_temp,
					      "/etc/hosts", hosts_backup, 0644) != 0) {
			saved_errno = errno ? errno : EIO;
			goto failed;
		}
	}

	/* Retry backup cleanup once while the unique rollback names remain live. */
	if (dnsmasq_file_backup_discard(hostname_backup) != 0)
		logmessage(LOGNAME, "cannot remove LAN hostname rollback snapshot '%s' (errno=%d)",
			   hostname_backup, errno ? errno : EIO);
	if (dnsmasq_file_backup_discard(hosts_backup) != 0)
		logmessage(LOGNAME, "cannot remove LAN hosts rollback snapshot '%s' (errno=%d)",
			   hosts_backup, errno ? errno : EIO);

	/* Do not expose a new kernel name until both on-disk files are complete. */
	saved_errno = lan_kernel_names_apply(lan_hname, lan_dname,
					     &lan_kernel_name_ops);
	if (saved_errno != 0)
		logmessage(LOGNAME,
			   "kernel hostname/domain update failed (status=%d)",
			   saved_errno);

	if (owns_hosts_lock) {
		if (dnsmasq_lifecycle_lock_release(hosts_lock) != 0) {
			int release_status = errno ? errno : EIO;

			if (saved_errno == 0)
				saved_errno = release_status;
			else
				logmessage(LOGNAME,
					   "hostname file lock release also failed (status=%d; first_error=%d)",
					   release_status, saved_errno);
		}
		hosts_lock = -1;
	}
	if (saved_errno != 0) {
		errno = saved_errno;
		return saved_errno;
	}
	return 0;

failed:
	if (owns_hosts_lock && hosts_lock >= 0) {
		if (dnsmasq_lifecycle_lock_release(hosts_lock) != 0)
			logmessage(LOGNAME, "cannot release hostname file lock (errno=%d)", errno ? errno : EIO);
		hosts_lock = -1;
	}
	if (!saved_errno)
		saved_errno = errno ? errno : EIO;
	if (hostname_fp)
		fclose(hostname_fp);
	if (hosts_fp)
		fclose(hosts_fp);
	if (dnsmasq_file_discard(hostname_temp) != 0)
		logmessage(LOGNAME, "cannot remove LAN hostname stage '%s' (errno=%d)",
			   hostname_temp, errno ? errno : EIO);
	if (dnsmasq_file_discard(hosts_temp) != 0)
		logmessage(LOGNAME, "cannot remove LAN hosts stage '%s' (errno=%d)",
			   hosts_temp, errno ? errno : EIO);
	if (hostname_backup[0])
		logmessage(LOGNAME, "retaining LAN hostname rollback snapshot '%s' for recovery", hostname_backup);
	if (hosts_backup[0])
		logmessage(LOGNAME, "retaining LAN hosts rollback snapshot '%s' for recovery", hosts_backup);
	logmessage(LOGNAME, "cannot stage/publish LAN hostname files (errno=%d)", saved_errno);
	errno = saved_errno;
	return saved_errno;
}

static int
create_hosts_lan(const char *lan_ipaddr, const char *lan_dname)
{
	return create_hosts_lan_internal(lan_ipaddr, lan_dname, -1);
}

int
update_hosts_ap(void)
{
	char lan_ipaddr[16];
	char lan_dname[256];
	struct nvram_transaction transaction;
	struct rc_wan_nvram_snapshot_field fields[2];
	int hosts_lock, status, release_status;

	fields[0].param_name = "lan_ipaddr_t";
	fields[0].destination = lan_ipaddr;
	fields[0].destination_size = sizeof(lan_ipaddr);
	fields[1].param_name = "lan_domain_t";
	fields[1].destination = lan_dname;
	fields[1].destination_size = sizeof(lan_dname);

	/*
	 * Snapshot under the same lock that protects /etc/hosts, /etc/hostname
	 * and the kernel names. A lease callback and a queued DNSMasq refresh
	 * must not let an older staged identity overwrite a newer DHCP lease.
	 */
	hosts_lock = dnsmasq_lifecycle_lock_acquire_path(
		DNSMASQ_HOSTNAME_LOCK_FILE, DNSMASQ_LIFECYCLE_LOCK_WAIT_SECONDS);
	if (hosts_lock < 0) {
		status = errno ? errno : EIO;
		errno = status;
		logmessage(LOGNAME,
			   "cannot acquire AP hostname publication lock (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}

	status = rc_wan_nvram_copy_snapshot(
		fields, 2, lan_dhcp_snapshot_begin,
		lan_dhcp_snapshot_get, lan_dhcp_snapshot_end,
		&transaction);
	if (status == 0)
		status = create_hosts_lan_internal(lan_ipaddr, lan_dname, hosts_lock);
	else
		logmessage(LOGNAME,
			   "cannot snapshot AP LAN host identity under publication lock (status=%d)",
			   status);

	if (dnsmasq_lifecycle_lock_release(hosts_lock) != 0) {
		release_status = errno ? errno : EIO;
		if (status == 0)
			status = release_status;
		else
			logmessage(LOGNAME,
				   "AP hostname publication lock release failed (status=%d; first_error=%d)",
				   release_status, status);
	}
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "cannot publish current AP LAN host identity (status=%d)",
			   status);
	}
	return status;
}

static int
lan_startup_identity_matches_current_nvram(void)
{
	struct nvram_transaction transaction;
	struct rc_wan_nvram_snapshot_field fields[3];
	char current_address[16] = {0};
	char current_netmask[16] = {0};
	char current_route_mode[32] = {0};
	int status;

	if (!lan_startup_identity_valid)
		return EIO;

	fields[0].param_name = "lan_ipaddr";
	fields[0].destination = current_address;
	fields[0].destination_size = sizeof(current_address);
	fields[1].param_name = "lan_netmask";
	fields[1].destination = current_netmask;
	fields[1].destination_size = sizeof(current_netmask);
	fields[2].param_name = "wan_route_x";
	fields[2].destination = current_route_mode;
	fields[2].destination_size = sizeof(current_route_mode);

	errno = 0;
	status = rc_wan_nvram_copy_snapshot(
		fields, 3, lan_dhcp_snapshot_begin, lan_dhcp_snapshot_get,
		lan_dhcp_snapshot_end, &transaction);
	if (status != 0)
		return rc_lan_interface_failure_status(status, errno);

	return lan_dhcp_runtime_snapshot_matches_startup_interface(
		lan_startup_identity_address, lan_startup_identity_netmask,
		lan_startup_identity_route_mode, current_address,
		current_netmask, current_route_mode);
}


int
lan_interface_readiness_status(void)
{
	int status;

	status = rc_lan_interface_failure_status(lan_interface_start_status, 0);
	if (status != 0)
		return status;

	status = lan_startup_identity_matches_current_nvram();
	if (status != 0) {
		lan_interface_start_status =
			rc_lan_interface_failure_status(status, 0);
		logmessage(LOGNAME,
			   "cannot verify LAN startup identity against current NVRAM; blocking bridge-bound services (status=%d)",
			   lan_interface_start_status);
		rc_service_lifecycle_restore_errno(lan_interface_start_status);
		return lan_interface_start_status;
	}

	return 0;
}

static int
lan_up_manual_with_snapshot(char *, char *, char *, char *, char *,
			    const char *, const char *, const char *);
static int
update_lan_status_with_startup_identity(int, const char *, const char *, const char *);

int
start_lan(int is_ap_mode, int do_wait)
{
	char lan_ipaddr[16];
	char lan_netmsk[16];
	char lan_dname[256];
	char lan_proto_text[32] = {0};
	char wan_route_mode[32] = {0};
	char lan_gateway[16];
	char lan_dns1[16];
	char lan_dns2[16];
	struct nvram_transaction identity_transaction;
	struct rc_wan_nvram_snapshot_field identity_fields[8];
	unsigned int identity_count = 3;
	char *lan_ifname = IFNAME_BR;
	int start_status = 0;
	int start_errno = 0;
	int operation_status;
	int phy_wait_status = 0;
	int metadata_status = 0;
	int lan_proto_dhcp = 0;
	int lan_proto_status;
	int snapshot_ap_mode = 0;
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	int bridge_mode_override = SWAPI_WAN_BRIDGE_DISABLE;
	int bridge_mode_override_valid = 0;
#endif
#if defined (USE_IPV6)
	int ipv6_type, ipv6_type_status;
#endif

/* Invalidate the previous tuple before any early return from this attempt. */
	lan_startup_identity_valid = 0;
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	operation_status = rc_bridge_init_mode_snapshot_take(
		&lan_startup_bridge_mode_snapshot, is_ap_mode,
		SWAPI_WAN_BRIDGE_DISABLE,
		&bridge_mode_override, &bridge_mode_override_valid);
	if (operation_status != 0) {
		lan_bridge_start_allowed = 0;
		lan_bridge_start_block_status = operation_status;
		lan_interface_start_status = operation_status;
		errno = operation_status;
		logmessage(LOGNAME,
			   "cannot consume startup WAN bridge selector snapshot (status=%d)",
			   operation_status);
		return operation_status;
	}
#endif
	/* Until this attempt configures br0, dependent LAN services stay blocked. */
	lan_interface_start_status = EIO;
	if (!lan_bridge_start_allowed) {
		lan_interface_start_status = rc_lan_interface_failure_status(
			lan_bridge_start_block_status, 0);
		operation_status = lan_interface_start_status;
		errno = operation_status;
		logmessage(LOGNAME,
			   "refusing LAN service activation because init_bridge did not verify required Ethernet topology (status=%d)",
			   operation_status);
		errno = operation_status;
		return lan_interface_start_status;
	}

	/*
	 * Snapshot every input that participates in AP-mode interface, default
	 * route and resolver setup together. Owned buffers prevent cache reuse;
	 * one NVRAM transaction prevents a concurrent config commit from mixing
	 * startup generations across the interface and resolver phases.
	 */
	identity_fields[0].param_name = "lan_ipaddr";
	identity_fields[0].destination = lan_ipaddr;
	identity_fields[0].destination_size = sizeof(lan_ipaddr);
	identity_fields[1].param_name = "lan_netmask";
	identity_fields[1].destination = lan_netmsk;
	identity_fields[1].destination_size = sizeof(lan_netmsk);
	identity_fields[2].param_name = "wan_route_x";
	identity_fields[2].destination = wan_route_mode;
	identity_fields[2].destination_size = sizeof(wan_route_mode);
	if (is_ap_mode) {
		identity_fields[3].param_name = "lan_domain";
		identity_fields[3].destination = lan_dname;
		identity_fields[3].destination_size = sizeof(lan_dname);
		identity_fields[4].param_name = "lan_proto_x";
		identity_fields[4].destination = lan_proto_text;
		identity_fields[4].destination_size = sizeof(lan_proto_text);
		identity_fields[5].param_name = "lan_gateway";
		identity_fields[5].destination = lan_gateway;
		identity_fields[5].destination_size = sizeof(lan_gateway);
		identity_fields[6].param_name = "lan_dns1";
		identity_fields[6].destination = lan_dns1;
		identity_fields[6].destination_size = sizeof(lan_dns1);
		identity_fields[7].param_name = "lan_dns2";
		identity_fields[7].destination = lan_dns2;
		identity_fields[7].destination_size = sizeof(lan_dns2);
		identity_count = 8;
	}
	errno = 0;
	operation_status = rc_wan_nvram_copy_snapshot(
		identity_fields, identity_count,
		lan_dhcp_snapshot_begin, lan_dhcp_snapshot_get,
		lan_dhcp_snapshot_end, &identity_transaction);
	if (operation_status != 0) {
		lan_interface_start_status = rc_lan_interface_failure_status(operation_status, errno);
		errno = lan_interface_start_status;
		logmessage(LOGNAME,
			   "cannot snapshot LAN identity before interface activation (status=%d)",
			   lan_interface_start_status);
		errno = lan_interface_start_status;
		return lan_interface_start_status;
	}

	/* The caller selected mode before this transaction; reject a generation
	 * change before configuring br0 or activating any dependent LAN service. */
	errno = 0;
	operation_status = rc_ap_mode_read_status(
		1, 0, wan_route_mode, &snapshot_ap_mode);
	if (operation_status == 0)
		operation_status = rc_ap_mode_snapshot_matches(
			is_ap_mode, snapshot_ap_mode);
	if (operation_status != 0) {
		lan_interface_start_status = rc_lan_interface_failure_status(
			operation_status, errno);
		errno = lan_interface_start_status;
		logmessage(LOGNAME,
			   "aborting LAN startup because AP/router mode changed after caller selection (requested=%d snapshot=%d status=%d)",
			   is_ap_mode != 0, snapshot_ap_mode,
			   lan_interface_start_status);
		rc_service_lifecycle_restore_errno(lan_interface_start_status);
		return lan_interface_start_status;
	}

	if (!lan_dhcp_static_interface_tuple_is_valid(lan_ipaddr, lan_netmsk)) {
		lan_interface_start_status = EINVAL;
		errno = EINVAL;
		logmessage(LOGNAME,
			   "refusing invalid static LAN address/netmask before interface activation");
		rc_service_lifecycle_restore_errno(EINVAL);
		return EINVAL;
	}

	/* Bring up and configure the LAN bridge before any dependent LAN service. */
	errno = 0;
	operation_status = ifconfig(lan_ifname, IFUP, lan_ipaddr, lan_netmsk);
	if (operation_status != 0) {
		lan_interface_start_status = rc_lan_interface_failure_status(operation_status, errno);
		errno = lan_interface_start_status;
		logmessage(LOGNAME, "LAN bridge address setup failed; dependent LAN services are blocked (status=%d)",
			   lan_interface_start_status);
		errno = lan_interface_start_status;
		return lan_interface_start_status;
	}
	snprintf(lan_startup_identity_address,
		 sizeof(lan_startup_identity_address), "%s", lan_ipaddr);
	snprintf(lan_startup_identity_netmask,
		 sizeof(lan_startup_identity_netmask), "%s", lan_netmsk);
	snprintf(lan_startup_identity_route_mode,
		 sizeof(lan_startup_identity_route_mode), "%s", wan_route_mode);
	lan_startup_identity_valid = 1;
	lan_interface_start_status = 0;

	/*
	* Configure DHCP connection. The DHCP client will run
	* 'udhcpc bound'/'udhcpc deconfig' upon finishing IP address
	* renew and release.
	*/
	if (is_ap_mode) {
		{
			int hosts_status = create_hosts_lan(lan_ipaddr, lan_dname);
			if (hosts_status != 0)
				logmessage(LOGNAME,
					   "initial AP hostname publication failed; DNSMasq preparation will retry (status=%d)",
					   hosts_status);
		}

		errno = 0;
		lan_proto_status = rc_wan_nvram_match_status(
			0, lan_proto_text, "1", &lan_proto_dhcp);
		lan_proto_status = lan_dhcp_ap_mode_resolve(
			lan_proto_status, lan_proto_dhcp, &lan_proto_dhcp);
		rc_service_start_record_first_failure(
			&start_status, &start_errno, lan_proto_status, errno);
		if (lan_proto_status != 0) {
			logmessage(LOGNAME,
				   "cannot verify AP LAN protocol mode; refusing DHCP/manual setup (status=%d)",
				   lan_proto_status);
		} else if (lan_proto_dhcp) {

			/* The callback script is required for bound/renew/deconfig events. */
			errno = 0;
			operation_status = rc_udhcpc_script_link_ensure(
				SCRIPT_UDHCPC_LAN, "/sbin/rc", &udhcpc_lan_script_link_ops);
			rc_service_start_record_first_failure(
				&start_status, &start_errno, operation_status, errno);
			if (operation_status != 0)
				logmessage(LOGNAME,
					   "LAN DHCP event-handler link setup failed; refusing client launch (status=%d)",
					   operation_status);
			if (operation_status == 0) {
				/* early fill XXX_t fields */
				errno = 0;
				metadata_status = update_lan_status_with_startup_identity(
					0, lan_ipaddr, lan_netmsk, wan_route_mode);
				rc_service_start_record_first_failure(
					&start_status, &start_errno, metadata_status, errno);
				if (metadata_status != 0)
					logmessage(LOGNAME,
						   "LAN runtime metadata refresh failed; refusing DHCP client launch (status=%d)",
						   metadata_status);

				/* Complete the PHY link-settling interval despite signal interruptions. */
				if (do_wait) {
					errno = 0;
					phy_wait_status = service_wait_seconds(1);
					if (phy_wait_status != 0) {
						phy_wait_status = errno > 0 ? errno : EIO;
						rc_service_start_record_first_failure(
							&start_status, &start_errno,
							phy_wait_status, phy_wait_status);
						errno = phy_wait_status;
						logmessage(LOGNAME,
							   "LAN PHY link readiness wait failed; refusing DHCP client launch (status=%d)",
							   phy_wait_status);
					}
				}

				/* The monitor notification is independent of the mandatory PHY wait. */
				errno = 0;
				operation_status = notify_run_detect_internet(60);
				rc_service_start_record_first_failure(
					&start_status, &start_errno, operation_status, errno);
				if (operation_status != 0)
					logmessage(LOGNAME, "LAN Internet monitor startup incomplete (status=%d)", operation_status);

				/* A monitor notification failure must not bypass or suppress the PHY gate. */
				if (rc_lan_ap_dhcp_start_allowed_after_phy_wait(phy_wait_status) &&
				    metadata_status == 0) {
					/* start DHCP daemon only when its event handler is verified */
					errno = 0;
					operation_status = start_udhcpc_lan(lan_ifname);
					rc_service_start_record_first_failure(
						&start_status, &start_errno, operation_status, errno);
					if (operation_status != 0)
						logmessage(LOGNAME, "LAN DHCP client launch failed (status=%d)",
							   operation_status);
				}
			}
		} else {

			/* manual config lan gateway and dns */
			errno = 0;
			operation_status = lan_up_manual_with_snapshot(
				lan_ifname, lan_dname, lan_gateway, lan_dns1, lan_dns2,
				lan_ipaddr, lan_netmsk, wan_route_mode);
			rc_service_start_record_first_failure(
				&start_status, &start_errno, operation_status, errno);
			if (operation_status != 0)
				logmessage(LOGNAME, "manual LAN gateway/resolver setup failed (status=%d)",
					   operation_status);

			/* DI wakeup after 2 secs; retain launch/inventory/signal errors. */
			errno = 0;
			operation_status = notify_run_detect_internet(2);
			rc_service_start_record_first_failure(
				&start_status, &start_errno, operation_status, errno);
			if (operation_status != 0)
				logmessage(LOGNAME, "LAN Internet monitor notification incomplete (status=%d)", operation_status);
		}
	} else {

		/* install lan specific static routes */
		errno = 0;
		operation_status = add_static_lan_routes(lan_ifname);
		rc_service_start_record_first_failure(
			&start_status, &start_errno, operation_status, errno);
		if (operation_status != 0)
			logmessage(LOGNAME, "LAN static route installation failed (status=%d)",
				   operation_status);

		/* Publish all runtime identity fields as one rollback-capable tuple. */
		errno = 0;
		metadata_status = update_lan_status_with_startup_identity(
					0, lan_ipaddr, lan_netmsk, wan_route_mode);
		rc_service_start_record_first_failure(
			&start_status, &start_errno, metadata_status, errno);
		if (metadata_status != 0)
			logmessage(LOGNAME,
				   "LAN runtime metadata refresh failed (status=%d)",
				   metadata_status);
	}

#if defined (USE_IPV6)
	errno = 0;
	ipv6_type_status = get_ipv6_type_status(&ipv6_type);
	if (ipv6_type_status != 0) {
		operation_status = ipv6_type_status;
		rc_service_start_record_first_failure(
			&start_status, &start_errno, operation_status, ipv6_type_status);
		errno = ipv6_type_status;
		logmessage(LOGNAME,
			   "cannot reload LAN IPv6 address without verified service state (status=%d)",
			   ipv6_type_status);
	} else if (ipv6_type != IPV6_DISABLED) {
		errno = 0;
		operation_status = reload_lan_addr6();
		rc_service_start_record_first_failure(
			&start_status, &start_errno, operation_status, errno);
		if (operation_status != 0)
			logmessage(LOGNAME, "LAN IPv6 address reload failed (status=%d)",
				   operation_status);
	} else {
		operation_status = 0;
	}
#endif

	errno = 0;
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	lan_bridge_config_mode_override = bridge_mode_override;
	lan_bridge_config_mode_override_valid = bridge_mode_override_valid;
#endif
	operation_status = config_bridge(is_ap_mode);
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	lan_bridge_config_mode_override_valid = 0;
#endif
	rc_service_start_record_first_failure(
		&start_status, &start_errno, operation_status, errno);
	if (start_status != 0)
		rc_service_lifecycle_restore_errno(start_errno);
	return start_status;
}

static int
lan_ap_teardown_abort_restore(int original_status, const char *reason)
{
	int original_errno = lan_restart_stop_errno(original_status, errno);
	int restore_status, restore_errno = 0;
	int resume_status = 0, resume_errno = 0, failure_errno;

	/*
	 * stop_lan() has already released the AP DHCP client. Re-run the normal
	 * AP bring-up path so a failed teardown cannot leave the still-configured
	 * LAN bridge without its DHCP client or monitor.
	 */
	logmessage(LOGNAME, "restoring AP LAN after aborted teardown (%s, status=%d)",
		   reason, original_status);
	errno = 0;
	restore_status = start_lan(1, 1);
	restore_errno = errno;
	if (restore_status != 0) {
		logmessage(LOGNAME, "AP LAN rollback incomplete after %s (status=%d)",
			   reason, restore_status);
		/* start_lan() may fail before reaching its monitor notification. */
		errno = 0;
		resume_status = notify_run_detect_internet(2);
		resume_errno = errno;
		if (resume_status != 0)
			logmessage(LOGNAME, "AP Internet monitor resume after rollback failed (status=%d)",
				   resume_status);
	}

	failure_errno = lan_restart_abort_errno(
		original_status, original_errno, restore_status, restore_errno);
	failure_errno = lan_restart_abort_errno(
		failure_errno, failure_errno, resume_status, resume_errno);
	errno = failure_errno;
	return rc_first_service_start_status(
		rc_first_service_start_status(original_status, restore_status),
		resume_status);
}

static int
stop_lan_with_teardown_state(int is_ap_mode, int *interface_teardown_started)
{
	int conntrack_status = 0, route_status = 0, ipv6_status = 0;
	int conntrack_errno = 0, route_errno = 0, ipv6_errno = 0, bridge_errno = 0;
	int ap_dhcp_stop_status = -1, ap_dhcp_stop_errno = 0;
	int gateway_status;
	char ap_gateway[16] = "";
	char lan_ip[16] = "";
	int lan_ip_status = 0;

	if (interface_teardown_started)
		*interface_teardown_started = 0;

	/*
	 * The mode passed to stop_lan() is the target operating mode, not
	 * necessarily the mode in which the running LAN DHCP client started.
	 * Save its old address before deconfig replaces temporary metadata.
	 */
	if (!is_ap_mode) {
		errno = 0;
		lan_ip_status = rc_wan_nvram_copy_value(
			lan_nvram_get_checked, NULL, "lan_ipaddr_t",
			lan_ip, sizeof(lan_ip));
		if (lan_ip_status != 0) {
			conntrack_status = lan_ip_status;
			conntrack_errno = lan_restart_stop_errno(lan_ip_status, errno);
			logmessage(LOGNAME,
				   "cannot read old LAN address for conntrack cleanup (status=%d)",
				   lan_ip_status);
			errno = conntrack_errno;
		}
	}

	if (is_ap_mode) {
		errno = 0;
		gateway_status = rc_wan_nvram_copy_value(
			lan_nvram_get_checked, NULL, "lan_gateway_t",
			ap_gateway, sizeof(ap_gateway));
		if (gateway_status != 0) {
			int gateway_errno = lan_restart_stop_errno(gateway_status, errno);

			logmessage(LOGNAME,
				   "cannot read AP gateway before LAN teardown (status=%d)",
				   gateway_status);
			errno = gateway_errno;
			return gateway_status;
		}

		/* Keep Internet detection quiescent while AP DHCP is released. */
		{
			int pause_status, pause_errno;

			errno = 0;
			pause_status = notify_pause_detect_internet();
			if (pause_status != 0) {
				pause_errno = lan_restart_stop_errno(pause_status, errno);
				logmessage(LOGNAME,
					   "refusing LAN teardown because Internet monitor pause failed (status=%d)",
					   pause_status);
				errno = pause_errno;
				return pause_status;
			}
		}
	}

	/*
	 * AP -> router mode changes used to skip this stop because the caller
	 * passes the new router mode. The old AP udhcpc could then renew later
	 * and overwrite the router's static bridge address and default routes.
	 * Always retire the LAN-specific client before either mode's teardown.
	 */
	errno = 0;
	ap_dhcp_stop_status = stop_udhcpc_lan();
	ap_dhcp_stop_errno = lan_restart_stop_errno(ap_dhcp_stop_status, errno);
	lan_interface_start_status = rc_lan_interface_status_after_client_stop(
		lan_interface_start_status, ap_dhcp_stop_status);
	/* Router-mode recovery is safe only after the old AP client stopped. */
	if (ap_dhcp_stop_status == 0 && interface_teardown_started)
		*interface_teardown_started = 1;

	if (is_ap_mode) {
		char *svcs[] = { "detect_wan", NULL };
		int status = ap_dhcp_stop_status;
		int status_errno = ap_dhcp_stop_errno;
		int monitor_resume_status, monitor_resume_errno;

		if (status == 0) {
			errno = 0;
			status = kill_services(svcs, 3, 1);
			status_errno = lan_restart_stop_errno(status, errno);
		}
		if (status != 0) {
			if (rc_lan_ap_teardown_recovery_required(
				    ap_dhcp_stop_status, status)) {
				status = lan_ap_teardown_abort_restore(status,
							       "WAN detector stop");
				status_errno = errno > 0 ? errno : EIO;
			} else {
				/* DHCP stop failed or the client identity is unknown.
				 * Do not launch a second client; just resume detection. */
				errno = 0;
				monitor_resume_status = notify_run_detect_internet(2);
				monitor_resume_errno = errno;
				status_errno = lan_restart_abort_errno(
					status, status_errno, monitor_resume_status,
					monitor_resume_errno);
				if (monitor_resume_status != 0)
					logmessage(LOGNAME,
						   "Internet monitor resume failed after aborted AP DHCP stop (status=%d)",
						   monitor_resume_status);
				status = rc_first_service_start_status(
					status, monitor_resume_status);
			}
			logmessage(LOGNAME,
				   "refusing LAN teardown because AP DHCP/monitor preflight was incomplete (status=%d)",
			   status);
			errno = status_errno;
			return status;
		}

		/*
		 * AP manual mode installs a default route through lan_gateway.
		 * Remove the last active gateway before a restart can add a new one.
		 * DHCP deconfig may already have removed it, so ESRCH is harmless.
		 */
		if (is_valid_ipv4(ap_gateway)) {
			errno = 0;
			route_status = route_status_idempotent_delete(
				route_del(IFNAME_BR, 0, "0.0.0.0", ap_gateway, "0.0.0.0"));
			if (route_status != 0) {
				route_errno = lan_restart_stop_errno(route_status, errno);
				logmessage(LOGNAME,
					   "AP default gateway route cleanup failed (status=%d); restoring LAN",
					   route_status);
				errno = route_errno;
				status = lan_ap_teardown_abort_restore(
					route_status, "gateway route cleanup");
				return status;
			}
		}
	} else {
		/*
		 * Refuse router-mode teardown if an AP DHCP process survived the
		 * mode switch. Continuing would leave a live client able to mutate
		 * the bridge after the router's static address/routes are applied.
		 */
		if (ap_dhcp_stop_status != 0) {
			int failure_errno = lan_restart_abort_errno(
				conntrack_status, conntrack_errno,
				ap_dhcp_stop_status, ap_dhcp_stop_errno);

			logmessage(LOGNAME,
				   "refusing router-mode LAN teardown because the previous AP DHCP client did not stop (status=%d)",
				   ap_dhcp_stop_status);
			errno = failure_errno;
			return rc_first_service_start_status(conntrack_status,
						ap_dhcp_stop_status);
		}

		/*
		 * A failed read must not turn conntrack cleanup into a false
		 * success. Retain the error but continue independent teardown.
		 */
		if (lan_ip_status == 0 && wan_ipv4_literal_is_usable_unicast(lan_ip)) {
			errno = 0;
			conntrack_status = flush_conntrack_table(lan_ip);
			conntrack_errno = lan_restart_stop_errno(conntrack_status, errno);
			if (conntrack_status != 0) {
				logmessage(LOGNAME, "LAN conntrack cleanup failed (status=%d)",
					   conntrack_status);
				errno = conntrack_errno;
			}
		}

		/* Remove static routes and retain failure while continuing teardown. */
		errno = 0;
		route_status = clear_if_route4(IFNAME_BR);
		route_errno = lan_restart_stop_errno(route_status, errno);
		if (route_status != 0) {
			logmessage(LOGNAME, "LAN route cleanup failed (status=%d)", route_status);
			errno = route_errno;
		}
	}

#if defined (USE_IPV6)
	errno = 0;
	ipv6_status = clear_lan_addr6();
	ipv6_errno = lan_restart_stop_errno(ipv6_status, errno);
	if (ipv6_status != 0) {
		logmessage(LOGNAME, "LAN IPv6 address cleanup failed (status=%d)", ipv6_status);
		errno = ipv6_errno;
	}
#endif

	/* Bring down LAN interface */
	{
		int bridge_status, teardown_status, teardown_errno;

		errno = 0;
		bridge_status = ifconfig(IFNAME_BR, 0, NULL, NULL);
		bridge_errno = lan_restart_stop_errno(bridge_status, errno);
		teardown_status = rc_first_service_start_status(
			rc_first_service_start_status(
				rc_first_service_start_status(conntrack_status, route_status),
				ipv6_status),
			bridge_status);
		teardown_errno = lan_restart_abort_errno(
			conntrack_status, conntrack_errno, route_status, route_errno);
		teardown_errno = lan_restart_abort_errno(
			teardown_errno, teardown_errno, ipv6_status, ipv6_errno);
		teardown_errno = lan_restart_abort_errno(
			teardown_errno, teardown_errno, bridge_status, bridge_errno);

		if (is_ap_mode && rc_lan_ap_teardown_recovery_required(
				    ap_dhcp_stop_status,
				    rc_first_service_start_status(ipv6_status,
								  bridge_status))) {
			errno = teardown_errno;
			teardown_status = lan_ap_teardown_abort_restore(
				teardown_status, "IPv6/bridge cleanup");
		} else if (teardown_status != 0) {
			errno = teardown_errno > 0 ? teardown_errno : EIO;
		}
		return teardown_status;
	}
}

int
stop_lan(int is_ap_mode)
{
	return stop_lan_with_teardown_state(is_ap_mode, NULL);
}


static void
lan_restart_record_status(int *first_status, const char *operation, int status)
{
	int status_errno = errno;
	int recorded_status = lan_restart_stop_errno(status, status_errno);

	if (status != 0)
		logmessage(LOGNAME, "LAN restart %s failed (status=%d, errno=%d)",
			   operation, status, recorded_status);
	*first_status = rc_first_service_start_status(*first_status, recorded_status);
}

/*
 * These daemons bind or scan on br0. Recovery paths may restore only the
 * daemons that were confirmed stopped, but no path may relaunch them while
 * start_lan() has not confirmed the bridge interface is configured.
 */
static void
lan_restart_start_ready_bridge_services(int *first_status, const char *phase,
					 int should_start_lltd, int should_start_infosvr,
					 int should_start_networkmap)
{
	int lan_readiness_status;

	if (!first_status || (!should_start_lltd && !should_start_infosvr && !should_start_networkmap))
		return;

	lan_readiness_status = lan_interface_readiness_status();
	if (!rc_lan_interface_bound_services_start_allowed(lan_readiness_status)) {
		logmessage(LOGNAME,
			   "skipping bridge-bound daemon %s because LAN readiness is not confirmed (status=%d)",
			   phase ? phase : "restart", lan_readiness_status);
		lan_restart_record_status(first_status,
					  "verify LAN readiness before starting bridge-bound services",
					  lan_readiness_status);
		return;
	}

	if (should_start_lltd)
		lan_restart_record_status(first_status, "start LLTD", start_lltd());
	if (should_start_infosvr)
		lan_restart_record_status(first_status, "start infosvr", start_infosvr());
	if (should_start_networkmap)
		lan_restart_record_status(first_status, "start networkmap", start_networkmap(1));
}

int
full_restart_lan(void)
{
	int listener_policy_status;
	int is_wan_err = 0, is_lan_stp = 0;
	int is_ap_mode, log_remote = 0, lan_status;
	int ap_mode_status, wan_err_status, lan_stp_status;
	int api_result, saved_errno;
	int log_remote_api_result, log_remote_saved_errno, log_remote_status;
	char *log_remote_nvram_value = NULL;
	char log_remote_address[DHCP_LEASE_ROUTE_TEXT_MAX + 1];
	int dnsmasq_lock, dnsmasq_lock_errno, release_status;
	int dnsmasq_status, dnsmasq_start_status, vpn_status, vpn_stop_errno;
	int ancillary_stop_error;
	int logger_stop_errno = 0, lltd_stop_errno, infosvr_stop_errno;
	int networkmap_stop_errno;
	int upnp_stop_status, upnp_stop_errno;
	int dnsmasq_presence_status, dnsmasq_scan_error = 0;
	int dnsmasq_stop_postcondition, dnsmasq_stop_errno, dnsmasq_abort_errno;
	enum process_presence dnsmasq_presence;
	int wan_restart_status, wan_remote_service_status;
	int lan_start_status, wait_status;
	int lan_interface_teardown_started = 0;
	int logger_stop_status = 0, lltd_stop_status;
	int infosvr_stop_status, networkmap_stop_status;
	int restart_status = 0;
	int iappd_restart_status, iappd_restart_errno;
	char *lan_stp_value = NULL;

	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	if (ap_mode_status != 0) {
		logmessage(LOGNAME,
			   "LAN restart aborted because AP/router mode cannot be verified (status=%d)",
			   ap_mode_status);
		return ap_mode_status;
	}
	/*
	 * An RCN_RESTART_LAN notification can be the first event after an
	 * AP-boot to router-mode transition. Revoke the AP boot listener
	 * exception before stopping or restarting VPN and LAN services.
	 */
	listener_policy_status =
		services_revoke_ap_boot_listener_exception_on_router_mode(
			ap_mode_status, is_ap_mode);
	if (listener_policy_status != 0) {
		logmessage(LOGNAME,
			   "LAN restart aborted because AP-boot listener containment failed (status=%d)",
			   listener_policy_status);
		return listener_policy_status;
	}
	errno = 0;
	log_remote_api_result = nvram_get_checked("log_ipaddr", &log_remote_nvram_value);
	log_remote_saved_errno = errno;
	log_remote_status = rc_logger_nvram_address_status(
		log_remote_api_result, log_remote_saved_errno,
		log_remote_nvram_value, log_remote_address,
		sizeof(log_remote_address));
	log_remote_status = rc_logger_remote_start_deferred(
		log_remote_status, log_remote_address, &log_remote);
	if (log_remote_status != 0) {
		errno = log_remote_status;
		logmessage(LOGNAME,
			   "remote syslog setting is unknown during LAN restart; conservatively restarting logger after LAN setup (status=%d)",
			   log_remote_status);
		restart_status = rc_first_service_start_status(
			restart_status, log_remote_status);
	}
	if (!is_ap_mode) {
		wan_err_status = get_wan_unit_value_int_status(0, "err",
							      &is_wan_err);
		if (wan_err_status != 0) {
			restart_status = rc_first_service_start_status(
				restart_status, wan_err_status);
			logmessage(LOGNAME,
				   "LAN restart aborted because WAN error state cannot be read (status=%d, first_status=%d)",
				   wan_err_status, restart_status);
			errno = restart_status > 0 ? restart_status :
				(wan_err_status > 0 ? wan_err_status : EIO);
			return restart_status;
		}

		errno = 0;
		api_result = nvram_get_checked("lan_stp", &lan_stp_value);
		saved_errno = errno;
		lan_stp_status = rc_wan_nvram_read_int_status(
			api_result, saved_errno, lan_stp_value, 0, &is_lan_stp);
		if (lan_stp_status == 0)
			lan_stp_status = rc_bridge_init_boolean_selector_status(is_lan_stp);
		if (lan_stp_status != 0) {
			restart_status = rc_first_service_start_status(
				restart_status, lan_stp_status);
			logmessage(LOGNAME,
				   "LAN restart aborted because bridge STP state cannot be read or validated (status=%d, first_status=%d)",
				   lan_stp_status, restart_status);
			errno = restart_status > 0 ? restart_status :
				(lan_stp_status > 0 ? lan_stp_status : EIO);
			return restart_status;
		}
	}

	/* Stop VPN under its own lifecycle lock before taking the DNSMasq lock.
	 * WAN teardown holds VPN while refreshing DNS, so the global order is
	 * VPN -> DNSMasq; acquiring them in reverse order can deadlock both paths. */
	/* stop_vpn_server() reports some lifecycle failures as -1 + errno.
	 * Isolate its errno from the preceding configuration reads and keep that
	 * specific cause when the VPN teardown is the first LAN-restart failure.
	 */
	errno = 0;
	vpn_status = stop_vpn_server();
	vpn_stop_errno = lan_restart_stop_errno(vpn_status, errno);
	if (vpn_status != 0) {
		restart_status = rc_first_service_start_status(
			restart_status, vpn_status);
		logmessage(LOGNAME, "LAN restart aborted because VPN server teardown was incomplete (status=%d, first_status=%d)",
			   vpn_status, restart_status);
		errno = restart_status > 0 ? restart_status : vpn_stop_errno;
		return restart_status;
	}

	/* Serialize LAN teardown/reconfiguration with independent DNSMasq RC applets. */
	dnsmasq_lock = dnsmasq_lifecycle_lock_acquire();
	if (dnsmasq_lock < 0) {
		dnsmasq_lock_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot acquire DNSMasq lifecycle lock after VPN preflight (errno=%d)",
			   dnsmasq_lock_errno);
		/* VPN was stopped successfully; restore it because LAN work never began. */
		restart_status = rc_first_service_start_status(
			restart_status, dnsmasq_lock_errno);
		lan_restart_record_status(&restart_status, "restore VPN after DNSMasq lock failure",
					  restart_vpn_server());
		errno = restart_status > 0 ? restart_status : dnsmasq_lock_errno;
		return restart_status;
	}

	/* Record every status-bearing stop; continue safe teardown and preserve
	 * the first error for PID 1's incomplete-notification accounting. */
	if (log_remote) {
		errno = 0;
		logger_stop_status = stop_logger();
		logger_stop_errno = lan_restart_stop_errno(logger_stop_status, errno);
		lan_restart_record_status(&restart_status, "stop logger", logger_stop_status);
	}
	errno = 0;
		lltd_stop_status = stop_lltd();
	lltd_stop_errno = lan_restart_stop_errno(lltd_stop_status, errno);
	lan_restart_record_status(&restart_status, "stop LLTD", lltd_stop_status);
	errno = 0;
		infosvr_stop_status = stop_infosvr();
	infosvr_stop_errno = lan_restart_stop_errno(infosvr_stop_status, errno);
	lan_restart_record_status(&restart_status, "stop infosvr", infosvr_stop_status);
	errno = 0;
		networkmap_stop_status = stop_networkmap();
	networkmap_stop_errno = lan_restart_stop_errno(networkmap_stop_status, errno);
	lan_restart_record_status(&restart_status, "stop networkmap", networkmap_stop_status);

	/*
	 * A failed stop leaves the daemon's interface ownership uncertain. Do
	 * not take down or readdress the bridge: the subsequent start() calls
	 * treat an existing daemon as already running and cannot rebind it.
	 */
	ancillary_stop_error = lan_restart_ancillary_stop_error(
		log_remote,
		logger_stop_status, logger_stop_errno,
		lltd_stop_status, lltd_stop_errno,
		infosvr_stop_status, infosvr_stop_errno,
		networkmap_stop_status, networkmap_stop_errno);
	if (ancillary_stop_error != 0) {
		logmessage(LOGNAME,
			   "LAN restart aborted before MiniUPnP/DNSMasq stop and bridge teardown: an interface-bound service did not stop (status=%d)",
			   ancillary_stop_error);
		release_status = dnsmasq_lifecycle_lock_release(dnsmasq_lock);
		if (release_status != 0) {
			dnsmasq_lock_errno = errno ? errno : EIO;
			logmessage(LOGNAME,
				   "cannot release DNSMasq lifecycle lock after ancillary stop failure (errno=%d)",
				   dnsmasq_lock_errno);
			release_status = dnsmasq_lock_errno;
		}
		lan_restart_record_status(&restart_status,
					  "release DNSMasq lock after ancillary stop failure",
					  release_status);
		lan_restart_record_status(&restart_status,
					  "restore VPN after ancillary stop failure",
					  restart_vpn_server());
		if (log_remote && rc_service_restart_after_stop(logger_stop_status))
			lan_restart_record_status(&restart_status,
						  "restore logger after ancillary stop failure",
						  start_logger(0));
		lan_restart_start_ready_bridge_services(
			&restart_status, "ancillary stop failure",
			rc_service_restart_after_stop(lltd_stop_status),
			rc_service_restart_after_stop(infosvr_stop_status),
			rc_service_restart_after_stop(networkmap_stop_status));
		errno = restart_status > 0 ? restart_status : ancillary_stop_error;
		return restart_status;
	}
	errno = 0;
		upnp_stop_status = stop_upnp();
	upnp_stop_errno = upnp_stop_status > 0 ? upnp_stop_status :
		(errno > 0 ? errno : EIO);
	lan_restart_record_status(&restart_status, "stop miniupnpd", upnp_stop_status);
	if (upnp_stop_status != 0) {
		logmessage(LOGNAME,
			   "LAN restart aborted before DNSMasq stop and interface teardown: miniupnpd stop did not complete (status=%d errno=%d)",
			   upnp_stop_status, upnp_stop_errno);
		/* Do not change LAN addressing while MiniUPnP may still own it. */
		release_status = dnsmasq_lifecycle_lock_release(dnsmasq_lock);
		if (release_status != 0) {
			dnsmasq_lock_errno = errno ? errno : EIO;
			logmessage(LOGNAME,
				   "cannot release DNSMasq lifecycle lock after incomplete MiniUPnP stop (errno=%d)",
				   dnsmasq_lock_errno);
			release_status = dnsmasq_lock_errno;
		}
		lan_restart_record_status(&restart_status,
					  "release DNSMasq lock after incomplete MiniUPnP stop",
					  release_status);
		lan_restart_record_status(&restart_status,
					  "restore VPN after incomplete MiniUPnP stop",
					  restart_vpn_server());
		if (log_remote && rc_service_restart_after_stop(logger_stop_status))
			lan_restart_record_status(&restart_status,
						  "restore logger after incomplete MiniUPnP stop",
						  start_logger(0));
		lan_restart_start_ready_bridge_services(
			&restart_status, "incomplete MiniUPnP stop",
			rc_service_restart_after_stop(lltd_stop_status),
			rc_service_restart_after_stop(infosvr_stop_status),
			rc_service_restart_after_stop(networkmap_stop_status));
		errno = restart_status > 0 ? restart_status : upnp_stop_errno;
		return restart_status;
	}
	/* Preserve DNSMasq status for its start gate and aggregate it separately. */
	errno = 0;
		dnsmasq_status = stop_dns_dhcpd_locked();
	/* Preserve stop errno before logging or the follow-up process scan. */
	dnsmasq_stop_errno = errno > 0 ? errno : EIO;
	lan_restart_record_status(&restart_status, "stop DNSMasq", dnsmasq_status);

	/*
	 * DNSMasq owns the current DHCP/DNS configuration. Do not reconfigure
	 * the LAN bridge while an old daemon may still be serving its previous
	 * lease pool. A successful kill result is not enough: require a complete
	 * post-stop inventory proving ABSENT while the lifecycle lock is held.
	 */
	dnsmasq_scan_error = 0;
	dnsmasq_presence_status = dnsmasq_process_status(&dnsmasq_scan_error);
	switch (dnsmasq_presence_status) {
	case PROCESS_PRESENCE_RUNNING:
		dnsmasq_presence = PROCESS_PRESENCE_RUNNING;
		break;
	case PROCESS_PRESENCE_ABSENT:
		dnsmasq_presence = PROCESS_PRESENCE_ABSENT;
		break;
	case PROCESS_PRESENCE_UNKNOWN:
	default:
		dnsmasq_presence = PROCESS_PRESENCE_UNKNOWN;
		break;
	}
	dnsmasq_stop_postcondition = dnsmasq_restart_policy_stop_status(
		dnsmasq_status, dnsmasq_presence);
	if (dnsmasq_stop_postcondition != 0) {
		if (dnsmasq_status != 0) {
			dnsmasq_abort_errno = dnsmasq_status > 0 ?
				dnsmasq_status : dnsmasq_stop_errno;
		} else if (dnsmasq_presence == PROCESS_PRESENCE_UNKNOWN) {
			dnsmasq_abort_errno = dnsmasq_scan_error > 0 ?
				dnsmasq_scan_error : EIO;
			lan_restart_record_status(&restart_status,
						  "verify DNSMasq stop postcondition",
						  dnsmasq_abort_errno);
		} else {
			dnsmasq_abort_errno = EBUSY;
			lan_restart_record_status(&restart_status,
						  "verify DNSMasq stop postcondition",
						  dnsmasq_abort_errno);
		}
		logmessage(LOGNAME,
			   "LAN restart aborted before interface teardown: DNSMasq stop postcondition is not safe (stop_status=%d, presence=%d, scan_error=%d, status=%d)",
			   dnsmasq_status, (int)dnsmasq_presence, dnsmasq_scan_error,
			   dnsmasq_abort_errno);

		/* Release DNSMasq before VPN/firewall restoration to preserve lock order. */
		release_status = dnsmasq_lifecycle_lock_release(dnsmasq_lock);
		if (release_status != 0) {
			dnsmasq_lock_errno = errno ? errno : EIO;
			logmessage(LOGNAME,
				   "cannot release DNSMasq lifecycle lock after unsafe stop (errno=%d)",
				   dnsmasq_lock_errno);
			release_status = dnsmasq_lock_errno;
		}
		lan_restart_record_status(&restart_status,
					  "release DNSMasq lock after unsafe stop",
					  release_status);
		lan_restart_record_status(&restart_status,
					  "restore VPN after unsafe DNSMasq stop",
					  restart_vpn_server());
		/*
		 * restart_vpn_server() restores firewall and MiniUPnP together. Keep
		 * its firewall-success gate; do not start MiniUPnP independently here.
		 */
		if (log_remote && rc_service_restart_after_stop(logger_stop_status))
			lan_restart_record_status(&restart_status,
						  "restore logger after unsafe DNSMasq stop",
						  start_logger(0));
		lan_restart_start_ready_bridge_services(
			&restart_status, "unsafe DNSMasq stop",
			rc_service_restart_after_stop(lltd_stop_status),
			rc_service_restart_after_stop(infosvr_stop_status),
			rc_service_restart_after_stop(networkmap_stop_status));
		errno = restart_status > 0 ? restart_status : dnsmasq_abort_errno;
		return restart_status;
	}
	lan_status = stop_lan_with_teardown_state(
		is_ap_mode, &lan_interface_teardown_started);
	lan_restart_record_status(&restart_status, "stop LAN services", lan_status);
	if (lan_status != 0) {
		logmessage(LOGNAME, "LAN restart aborted because previous LAN services did not stop (status=%d)",
			   lan_status);
		/*
		 * stop_lan() can report a route, conntrack, IPv6 or bridge error
		 * after it has already changed the router-mode interface state.
		 * Since this restart is aborting, bring the old LAN configuration
		 * back before restarting DNSMasq and returning to PID 1.
		 * AP-mode rollback is handled inside stop_lan() because it must
		 * preserve the DHCP client's stop/lease state.
		 */
		if (lan_restart_router_interface_restore_required(
			    is_ap_mode, lan_interface_teardown_started)) {
			lan_restart_record_status(&restart_status,
						  "restore LAN interface after aborted router-mode teardown",
						  start_lan(0, 1));
		} else if (!is_ap_mode) {
			logmessage(LOGNAME,
				   "skipping router LAN reconfiguration because the previous AP DHCP client did not stop; bridge/address state was left untouched");
		}
		if (dnsmasq_status == 0 &&
		    lan_restart_dnsmasq_restore_allowed(
			    is_ap_mode, lan_interface_teardown_started)) {
			dnsmasq_start_status = start_dns_dhcpd_locked(is_ap_mode);
			lan_restart_record_status(&restart_status, "restore DNSMasq after aborted LAN restart",
						  dnsmasq_start_status);
		} else if (dnsmasq_status == 0) {
			logmessage(LOGNAME,
				   "keeping DNSMasq stopped because the previous AP DHCP client may still own the LAN interface (status=%d)",
				   lan_status);
		}
		release_status = dnsmasq_lifecycle_lock_release(dnsmasq_lock);
		if (release_status != 0) {
			dnsmasq_lock_errno = errno ? errno : EIO;
			logmessage(LOGNAME, "cannot release DNSMasq lifecycle lock after aborted LAN restart (errno=%d)",
				   dnsmasq_lock_errno);
			release_status = dnsmasq_lock_errno;
		}
		lan_restart_record_status(&restart_status, "release DNSMasq lock after aborted LAN restart",
					  release_status);
		/* VPN stopped cleanly before this attempt; restore it after releasing
		 * the DNSMasq lock so firewall/DNS callbacks cannot invert lock order. */
		lan_restart_record_status(&restart_status, "restore VPN after aborted LAN restart",
					  restart_vpn_server());

		/* The early-abort path must restore every ancillary daemon already
		 * stopped above. Start helpers are idempotent and fail closed on an
		 * unknown process inventory; only confirmed stops are restarted. */
		if (log_remote && rc_service_restart_after_stop(logger_stop_status))
			lan_restart_record_status(&restart_status, "restore logger after aborted LAN restart",
						  start_logger(0));
		lan_restart_start_ready_bridge_services(
			&restart_status, "aborted LAN restart",
			rc_service_restart_after_stop(lltd_stop_status),
			rc_service_restart_after_stop(infosvr_stop_status),
			rc_service_restart_after_stop(networkmap_stop_status));
		errno = restart_status > 0 ? restart_status :
			(lan_status > 0 ? lan_status : EIO);
		return restart_status;
	}

	lan_restart_record_status(&restart_status, "reset LAN hardware address",
				  reset_lan_vars_status());

	if (!is_ap_mode) {
		lan_restart_record_status(&restart_status, "disable LAN bridge STP",
					  br_set_stp(IFNAME_BR, 0));
		lan_restart_record_status(&restart_status, "set LAN bridge forward delay for restart",
					  br_set_fd(IFNAME_BR, 2));
	}

	/* down and up all LAN ports link; always attempt the recovery step. */
	lan_restart_record_status(&restart_status, "power down LAN ports",
				  phy_ports_lan_power(0));
	wait_status = service_wait_seconds(1);
	if (wait_status != 0) {
		wait_status = errno > 0 ? errno : EIO;
		errno = wait_status;
	}
	lan_restart_record_status(&restart_status, "wait for LAN PHY power cycle",
				  wait_status);
	/* Always restore PHY power, even when the settling wait reports an error. */
	lan_restart_record_status(&restart_status, "power up LAN ports",
				  phy_ports_lan_power(1));

	lan_start_status = start_lan(is_ap_mode, 1);
	lan_restart_record_status(&restart_status, "start LAN services", lan_start_status);

	/* start logger if remote */
	if (log_remote)
		lan_restart_record_status(&restart_status, "start logger", start_logger(0));

#if defined(APP_SMBD)
	/* update SMB fastpath owner address */
	lan_restart_record_status(&restart_status, "update SMB fastpath owner address",
				  config_smb_fastpath_status(1));
#endif

	/* Never start a second DNSMasq while the previous process survived stop. */
	if (dnsmasq_status == 0) {
		dnsmasq_start_status = start_dns_dhcpd_locked(is_ap_mode);
		dnsmasq_status = dnsmasq_start_status;
		lan_restart_record_status(&restart_status, "restart DNSMasq", dnsmasq_start_status);
	} else {
		logmessage(LOGNAME, "DNSMasq restart skipped because the previous process did not stop (status=%d)",
			   dnsmasq_status);
	}
	/* Release before later WAN/VPN work can request a DNS cache reload. */
	release_status = dnsmasq_lifecycle_lock_release(dnsmasq_lock);
	if (release_status != 0) {
		dnsmasq_lock_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot release DNSMasq lifecycle lock after LAN restart (errno=%d)",
			   dnsmasq_lock_errno);
		if (dnsmasq_status == 0)
			dnsmasq_status = dnsmasq_lock_errno;
		release_status = dnsmasq_lock_errno;
	}
	lan_restart_record_status(&restart_status, "release DNSMasq lock after LAN restart",
				  release_status);
	if (!is_ap_mode) {
		if (is_lan_stp) {
			lan_restart_record_status(&restart_status, "restore LAN bridge STP",
						  br_set_stp(IFNAME_BR, 1));
			lan_restart_record_status(&restart_status, "restore LAN bridge forward delay",
						  br_set_fd(IFNAME_BR, 15));
		}
		
		if (is_wan_err) {
			wan_restart_status = full_restart_wan_with_start_status(&wan_remote_service_status);
			lan_restart_record_status(&restart_status, "restart WAN after LAN restart",
						  wan_restart_status);
			if (vpn_server_restart_wan_allows_start(wan_remote_service_status)) {
				lan_restart_record_status(&restart_status,
							  "start VPN server after WAN restart",
							  start_vpn_server());
			} else {
				logmessage(LOGNAME,
					   "VPN server startup skipped because WAN remote-service readiness was not verified (status=%d)",
					   wan_remote_service_status);
			}
		} else {
			/* restart vpn server, firewall and miniupnpd */
			lan_restart_record_status(&restart_status, "restart VPN server",
						  restart_vpn_server());
		}
	}

	/* restart igmpproxy, udpxy, xupnpd */
	if (!is_wan_err)
		lan_restart_record_status(&restart_status, "restart IPTV services",
					  restart_iptv(is_ap_mode));

#if defined(APP_NFSD)
	/* reload NFS server exports */
	lan_restart_record_status(&restart_status, "reload NFS exports", reload_nfsd());
#endif

#if defined(APP_SMBD) || defined(APP_NMBD)
	lan_restart_record_status(&restart_status, "reload NetBIOS services", reload_nmbd());
#endif

	/* Start bridge-bound services only after LAN interface readiness is confirmed. */
	lan_restart_start_ready_bridge_services(
		&restart_status, "normal LAN restart", 1, 1, 1);

	/* force httpd logout */
	{
		int iappd_restart_wait_status, iappd_restart_errno;
		int iappd_restart_status;

		errno = 0;
		iappd_restart_wait_status = system("/usr/bin/iappd.sh restart");
		iappd_restart_errno = errno;
		iappd_restart_status = rc_service_system_command_status(
			iappd_restart_wait_status, iappd_restart_errno);
		if (iappd_restart_status != 0) {
			logmessage(LOGNAME,
				   "IAPP daemon restart after LAN restart failed (status=%d, wait_status=%d, errno=%d)",
				   iappd_restart_status, iappd_restart_wait_status,
				   iappd_restart_errno);
		}
		lan_restart_record_status(&restart_status, "restart IAPP daemon",
					  iappd_restart_status);
		if (iappd_restart_status != 0)
			rc_service_lifecycle_restore_errno(iappd_restart_status);
	}
	{
		char *httpd_services[] = { "httpd", NULL };
		lan_restart_record_status(&restart_status, "notify HTTPD logout",
					  signal_services_by_identity(httpd_services, SIGUSR1));
	}

	if (restart_status != 0)
		errno = restart_status > 0 ? restart_status : EIO;
	return restart_status;
}

static int
lan_up_manual_with_snapshot(char *lan_ifname, char *lan_dname,
			    char *gateway_ip, char *dns1_ip, char *dns2_ip,
			    const char *startup_address,
			    const char *startup_netmask,
			    const char *startup_route_mode)
{
	FILE *fp;
	int lock, saved_errno, notify_status, gateway_status;
	int gateway_valid = 0;
	int dns_count = 0;
	int status = 0;
	int metadata_status;
	char resolv_temp[] = "/etc/resolv.conf.XXXXXX";
	char resolv_backup[] = "/etc/resolv.conf.rollback.XXXXXX";
	int recovery_status = 0;

	/* This value is also written to /etc/hosts and is resolver syntax, not
	 * an opaque hostname. Reject directive/newline injection before any side
	 * effect or resolver publication. */
	if (!lan_ifname || !*lan_ifname || !lan_dname ||
	    (*lan_dname && !dnsmasq_valid_server_domain(lan_dname))) {
		errno = EINVAL;
		logmessage(LOGNAME, "refusing unsafe manual LAN resolver domain");
		rc_service_lifecycle_restore_errno(EINVAL);
		return EINVAL;
	}

	
	if (!gateway_ip || !dns1_ip || !dns2_ip) {
		errno = EINVAL;
		logmessage(LOGNAME, "manual LAN resolver snapshot is incomplete");
		rc_service_lifecycle_restore_errno(EINVAL);
		return EINVAL;
	}

	gateway_status = manual_lan_gateway_parse_status(gateway_ip,
							&gateway_valid);
	if (gateway_status != 0) {
		errno = gateway_status;
		logmessage(LOGNAME,
			   "refusing non-unicast or malformed manual LAN gateway");
		rc_service_lifecycle_restore_errno(gateway_status);
		return gateway_status;
	}

	lock = file_lock("resolv");
	if (lock < 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot acquire resolver publication lock; refusing manual LAN update (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return saved_errno;
	}

	/* Set default route to gateway if specified. */
	if (gateway_valid) {
		int route_status = route_add(lan_ifname, 0, "0.0.0.0", gateway_ip, "0.0.0.0");

		/* A prior attempt may have installed the route before resolver
		 * publication failed. Treat an identical existing route as ready. */
		route_status = route_status_idempotent_add(route_status);
		if (route_status != 0) {
			saved_errno = manual_lan_resolver_route_failure_errno(
				route_status, errno);
			file_unlock(lock);
			logmessage(LOGNAME,
				   "manual LAN gateway route setup failed; preserving previous resolver (status=%d, errno=%d)",
				   route_status, saved_errno);
			errno = saved_errno;
			return rc_first_service_start_status(status, route_status);
		}
		status = rc_first_service_start_status(status, route_status);
	}

	/* Keep the old resolver visible until the complete replacement is ready. */
	fp = dnsmasq_file_open(resolv_temp);
	if (!fp) {
		saved_errno = errno ? errno : EIO;
		if (dnsmasq_file_discard(resolv_temp) != 0)
			logmessage(LOGNAME, "cannot remove manual LAN resolver stage '%s' after open failure (errno=%d)",
				   resolv_temp, errno ? errno : EIO);
		file_unlock(lock);
		logmessage(LOGNAME, "cannot stage manual LAN resolver configuration (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return rc_first_service_start_status(status, saved_errno);
	}

	if (*lan_dname)
		fprintf(fp, "domain %s\n", lan_dname);

	if (resolver_ipv4_nameserver_is_usable(dns1_ip)) {
		fprintf(fp, "nameserver %s\n", dns1_ip);
		dns_count++;
	}

	if (resolver_ipv4_nameserver_is_usable(dns2_ip)) {
		fprintf(fp, "nameserver %s\n", dns2_ip);
		dns_count++;
	}

	if (dhcp_lease_static_resolver_uses_gateway(
			1, dns_count, gateway_valid))
		fprintf(fp, "nameserver %s\n", gateway_ip);

	if (dnsmasq_file_publish_with_rollback(
		    fp, resolv_temp, DNS_RESOLV_CONF, resolv_backup, 0644,
		    &recovery_status) != 0) {
		saved_errno = errno ? errno : EIO;
		if (recovery_status != 0)
			logmessage(LOGNAME,
				   "manual LAN resolver rollback/durability confirmation incomplete (status=%d; recovery link path='%s')",
				   recovery_status, resolv_backup);
		if (dnsmasq_file_discard(resolv_temp) != 0)
			logmessage(LOGNAME, "cannot remove failed manual LAN resolver stage '%s' (errno=%d)",
				   resolv_temp, errno ? errno : EIO);
		file_unlock(lock);
		logmessage(LOGNAME, "cannot publish manual LAN resolver configuration (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return rc_first_service_start_status(status, saved_errno);
	} else if (recovery_status != 0) {
		logmessage(LOGNAME,
			   "manual LAN resolver committed but rollback snapshot cleanup failed (status=%d); snapshot '%s' retained",
			   recovery_status, resolv_backup);
	}

	file_unlock(lock);

	/* Sync time; include watchdog notification failure in manual LAN status. */
	notify_status = notify_watchdog_time();
	if (notify_status != 0)
		logmessage(LOGNAME, "LAN watchdog time notification incomplete (status=%d)", notify_status);
	status = rc_first_service_start_status(status, notify_status);

	/* Publish all four runtime identity fields transactionally. */
	metadata_status = update_lan_status_with_startup_identity(
		0, startup_address, startup_netmask, startup_route_mode);
	if (metadata_status != 0)
		logmessage(LOGNAME,
			   "manual LAN runtime metadata publication failed (status=%d)",
			   metadata_status);
	status = rc_first_service_start_status(status, metadata_status);
	if (status != 0)
		rc_service_lifecycle_restore_errno(status);
	return status;
}

/*
 * Preserve the public two-argument entry point for callers outside start_lan().
 * AP static startup uses the snapshot-consuming helper so interface and
 * resolver configuration are taken from the same NVRAM generation.
 */
int
lan_up_manual(char *lan_ifname, char *lan_dname)
{
	char gateway_ip[16];
	char dns1_ip[16];
	char dns2_ip[16];
	struct nvram_transaction resolver_transaction;
	struct rc_wan_nvram_snapshot_field resolver_fields[3];
	int snapshot_status;

	if (!lan_ifname || !*lan_ifname || !lan_dname ||
	    (*lan_dname && !dnsmasq_valid_server_domain(lan_dname))) {
		errno = EINVAL;
		logmessage(LOGNAME, "refusing unsafe manual LAN resolver domain");
		rc_service_lifecycle_restore_errno(EINVAL);
		return EINVAL;
	}

	resolver_fields[0].param_name = "lan_gateway";
	resolver_fields[0].destination = gateway_ip;
	resolver_fields[0].destination_size = sizeof(gateway_ip);
	resolver_fields[1].param_name = "lan_dns1";
	resolver_fields[1].destination = dns1_ip;
	resolver_fields[1].destination_size = sizeof(dns1_ip);
	resolver_fields[2].param_name = "lan_dns2";
	resolver_fields[2].destination = dns2_ip;
	resolver_fields[2].destination_size = sizeof(dns2_ip);
	snapshot_status = rc_wan_nvram_copy_snapshot(
		resolver_fields, 3, lan_dhcp_snapshot_begin,
		lan_dhcp_snapshot_get, lan_dhcp_snapshot_end,
		&resolver_transaction);
	if (snapshot_status != 0) {
		errno = snapshot_status;
		logmessage(LOGNAME,
			   "cannot snapshot manual LAN resolver inputs before configuration (status=%d)",
			   snapshot_status);
		rc_service_lifecycle_restore_errno(snapshot_status);
		return snapshot_status;
	}

	return lan_up_manual_with_snapshot(
		lan_ifname, lan_dname, gateway_ip, dns1_ip, dns2_ip,
		NULL, NULL, NULL);
}


static int
lan_publish_resolver_auto(char *lan_gateway, char *lan_dname, char *lan_dns)
{
	FILE *fp;
	int lock, status = 0, dns_count = 0, dns_mode = 0;
	char dns_mode_text[8], dns1_ip[16], dns2_ip[16];
	char word[100], *next;
	struct nvram_transaction resolver_transaction;
	struct rc_wan_nvram_snapshot_field resolver_fields[3];
	char resolv_temp[] = "/etc/resolv.conf.XXXXXX";
	char resolv_backup[] = "/etc/resolv.conf.rollback.XXXXXX";
	int recovery_status = 0;

	/*
	 * Snapshot the DNS selector and static addresses as one NVRAM generation.
	 * Failed reads must not turn into the legacy "static DNS" default and
	 * replace the resolver with an incomplete configuration.
	 */
	resolver_fields[0].param_name = "lan_dns_x";
	resolver_fields[0].destination = dns_mode_text;
	resolver_fields[0].destination_size = sizeof(dns_mode_text);
	resolver_fields[1].param_name = "lan_dns1";
	resolver_fields[1].destination = dns1_ip;
	resolver_fields[1].destination_size = sizeof(dns1_ip);
	resolver_fields[2].param_name = "lan_dns2";
	resolver_fields[2].destination = dns2_ip;
	resolver_fields[2].destination_size = sizeof(dns2_ip);
	status = rc_wan_nvram_copy_snapshot(
		resolver_fields, 3, lan_dhcp_snapshot_begin,
		lan_dhcp_snapshot_get, lan_dhcp_snapshot_end,
		&resolver_transaction);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "cannot snapshot LAN DHCP resolver settings (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}
	status = rc_wan_nvram_parse_int_value(dns_mode_text, &dns_mode);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "cannot parse LAN DHCP resolver mode (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}

	if (!dhcp_lease_binary_selector_is_valid(dns_mode)) {
		errno = EINVAL;
		logmessage(LOGNAME,
			   "invalid LAN DHCP resolver mode (%d); refusing resolver publication",
			   dns_mode);
		rc_service_lifecycle_restore_errno(EINVAL);
		return EINVAL;
	}

	errno = 0;
	lock = file_lock("resolv");
	if (lock < 0)
		return errno ? errno : EIO;

	fp = dnsmasq_file_open(resolv_temp);
	if (!fp) {
		status = errno ? errno : EIO;
		if (dnsmasq_file_discard(resolv_temp) != 0)
			logmessage(LOGNAME, "cannot remove LAN DHCP resolver stage '%s' after open failure (errno=%d)",
				   resolv_temp, errno ? errno : EIO);
		file_unlock(lock);
		errno = status;
		return status;
	}

	/* The previous resolver remains visible until the complete replacement
	 * has been flushed, closed and atomically renamed into place. */
	if (lan_dname && *lan_dname)
		fprintf(fp, "domain %s\n", lan_dname);

	if (dns_mode == 0) {
		if (resolver_ipv4_nameserver_is_usable(dns1_ip)) {
			fprintf(fp, "nameserver %s\n", dns1_ip);
			dns_count++;
		}

		if (resolver_ipv4_nameserver_is_usable(dns2_ip)) {
			fprintf(fp, "nameserver %s\n", dns2_ip);
			dns_count++;
		}
	} else {
		if (!lan_dns)
			lan_dns = "";
		foreach(word, lan_dns, next) {
			if (resolver_ipv4_nameserver_is_usable(word)) {
				fprintf(fp, "nameserver %s\n", word);
				dns_count++;
			}
		}
	}

	/* An on-link RFC3442 default has next-hop 0.0.0.0, which is not a
	 * recursive DNS server. Fall back to the LAN gateway only for a usable
	 * unicast next hop. */
	if (!dns_count && dhcp_lease_ipv4_gateway_is_valid(lan_gateway))
		fprintf(fp, "nameserver %s\n", lan_gateway);

	if (dnsmasq_file_publish_with_rollback(
		    fp, resolv_temp, DNS_RESOLV_CONF, resolv_backup, 0644,
		    &recovery_status) != 0) {
		status = errno ? errno : EIO;
		if (recovery_status != 0)
			logmessage(LOGNAME,
				   "LAN DHCP resolver rollback/durability confirmation incomplete (status=%d; recovery link path='%s')",
				   recovery_status, resolv_backup);
	} else if (recovery_status != 0) {
		logmessage(LOGNAME,
			   "LAN DHCP resolver committed but rollback snapshot cleanup failed (status=%d); snapshot '%s' retained",
			   recovery_status, resolv_backup);
	}

	file_unlock(lock);
	if (status != 0)
		errno = status;
	return status;
}

struct lan_dhcp_bound_context {
	char *lan_ifname;
	char *lan_gateway;
	char *lan_domain;
	char *lan_dns;
};

static int
lan_dhcp_bound_delete_route(void *opaque, const char *gateway)
{
	struct lan_dhcp_bound_context *context =
		(struct lan_dhcp_bound_context *)opaque;

	return route_del(context->lan_ifname, 0, "0.0.0.0",
			(char *)gateway, "0.0.0.0");
}

static int
lan_dhcp_bound_clear_address(void *opaque)
{
	struct lan_dhcp_bound_context *context =
		(struct lan_dhcp_bound_context *)opaque;

	return ifconfig(context->lan_ifname, IFUP, "0.0.0.0", NULL);
}

static int
lan_dhcp_bound_set_address(void *opaque, const char *ipaddr,
			   const char *netmask)
{
	struct lan_dhcp_bound_context *context =
		(struct lan_dhcp_bound_context *)opaque;

	return ifconfig(context->lan_ifname, IFUP,
			(char *)ipaddr, (char *)netmask);
}

static int
lan_dhcp_bound_add_route(void *opaque, const char *gateway)
{
	struct lan_dhcp_bound_context *context =
		(struct lan_dhcp_bound_context *)opaque;

	return route_add(context->lan_ifname, 0, "0.0.0.0",
			 (char *)gateway, "0.0.0.0");
}

static int
lan_dhcp_bound_publish_resolver(void *opaque)
{
	struct lan_dhcp_bound_context *context =
		(struct lan_dhcp_bound_context *)opaque;

	return lan_publish_resolver_auto(context->lan_gateway,
					 context->lan_domain,
					 context->lan_dns);
}

static const struct dhcp_lease_bound_ops lan_dhcp_bound_ops = {
	lan_dhcp_bound_delete_route,
	lan_dhcp_bound_clear_address,
	lan_dhcp_bound_set_address,
	lan_dhcp_bound_add_route,
	lan_dhcp_bound_publish_resolver
};


static int
lan_dhcp_snapshot_begin(void *opaque)
{
	if (!opaque) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_begin((struct nvram_transaction *)opaque);
}


static int
lan_dhcp_snapshot_get(void *opaque, const char *name, char **value)
{
	if (!opaque) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_get((struct nvram_transaction *)opaque, name, value);
}


static int
lan_dhcp_snapshot_end(void *opaque)
{
	if (!opaque) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_end((struct nvram_transaction *)opaque);
}


struct lan_dhcp_deconfig_state {
	char lease_gateway[16];
	char static_address[16];
	char static_netmask[16];
	char static_gateway[16];
	char static_domain[256];
	char static_dns_mode[8];
	char static_dns1[16];
	char static_dns2[16];
	char previous_address[16];
	char previous_netmask[16];
	char previous_domain[256];
	char previous_dns[256];
	char previous_wins[256];
	char previous_lease[16];
	char previous_routes[DHCP_LEASE_ROUTE_TEXT_MAX + 1];
	char previous_routes_rfc[DHCP_LEASE_ROUTE_TEXT_MAX + 1];
	char previous_routes_ms[DHCP_LEASE_ROUTE_TEXT_MAX + 1];
};

static int
lan_dhcp_nvram_state_publish(const struct dhcp_lease_nvram_value *values,
			     size_t count, int *rollback_status);


static int
lan_dhcp_deconfig_snapshot(struct lan_dhcp_deconfig_state *snapshot)
{
	struct nvram_transaction transaction;
	struct rc_wan_nvram_snapshot_field fields[17];

	if (!snapshot) {
		errno = EINVAL;
		return EINVAL;
	}

	/* Capture both the static configuration and the last committed lease
	 * tuple under one NVRAM transaction. The old gateway is also the route
	 * identity needed to remove the previous DHCP default route. */
	fields[0].param_name = "lan_gateway_t";
	fields[0].destination = snapshot->lease_gateway;
	fields[0].destination_size = sizeof(snapshot->lease_gateway);
	fields[1].param_name = "lan_ipaddr";
	fields[1].destination = snapshot->static_address;
	fields[1].destination_size = sizeof(snapshot->static_address);
	fields[2].param_name = "lan_netmask";
	fields[2].destination = snapshot->static_netmask;
	fields[2].destination_size = sizeof(snapshot->static_netmask);
	fields[3].param_name = "lan_gateway";
	fields[3].destination = snapshot->static_gateway;
	fields[3].destination_size = sizeof(snapshot->static_gateway);
	fields[4].param_name = "lan_domain";
	fields[4].destination = snapshot->static_domain;
	fields[4].destination_size = sizeof(snapshot->static_domain);
	fields[5].param_name = "lan_ipaddr_t";
	fields[5].destination = snapshot->previous_address;
	fields[5].destination_size = sizeof(snapshot->previous_address);
	fields[6].param_name = "lan_netmask_t";
	fields[6].destination = snapshot->previous_netmask;
	fields[6].destination_size = sizeof(snapshot->previous_netmask);
	fields[7].param_name = "lan_domain_t";
	fields[7].destination = snapshot->previous_domain;
	fields[7].destination_size = sizeof(snapshot->previous_domain);
	fields[8].param_name = "lan_dns_t";
	fields[8].destination = snapshot->previous_dns;
	fields[8].destination_size = sizeof(snapshot->previous_dns);
	fields[9].param_name = "lan_wins_t";
	fields[9].destination = snapshot->previous_wins;
	fields[9].destination_size = sizeof(snapshot->previous_wins);
	fields[10].param_name = "lan_lease_t";
	fields[10].destination = snapshot->previous_lease;
	fields[10].destination_size = sizeof(snapshot->previous_lease);
	fields[11].param_name = "lan_dns_x";
	fields[11].destination = snapshot->static_dns_mode;
	fields[11].destination_size = sizeof(snapshot->static_dns_mode);
	fields[12].param_name = "lan_dns1";
	fields[12].destination = snapshot->static_dns1;
	fields[12].destination_size = sizeof(snapshot->static_dns1);
	fields[13].param_name = "lan_dns2";
	fields[13].destination = snapshot->static_dns2;
	fields[13].destination_size = sizeof(snapshot->static_dns2);
	fields[14].param_name = "lanv_routes";
	fields[14].destination = snapshot->previous_routes;
	fields[14].destination_size = sizeof(snapshot->previous_routes);
	fields[15].param_name = "lanv_routes_rfc";
	fields[15].destination = snapshot->previous_routes_rfc;
	fields[15].destination_size = sizeof(snapshot->previous_routes_rfc);
	fields[16].param_name = "lanv_routes_ms";
	fields[16].destination = snapshot->previous_routes_ms;
	fields[16].destination_size = sizeof(snapshot->previous_routes_ms);

	return rc_wan_nvram_copy_snapshot(
		fields, 17, lan_dhcp_snapshot_begin, lan_dhcp_snapshot_get,
		lan_dhcp_snapshot_end, &transaction);
}

static int
lan_down_auto(char *lan_ifname)
{
	FILE *fp;
	struct lan_dhcp_deconfig_state snapshot;
	struct dhcp_lease_nvram_value metadata[LAN_DHCP_DECONFIG_METADATA_COUNT];
	char resolv_temp[] = "/etc/resolv.conf.XXXXXX";
	int snapshot_status, route_status = 0, ifconfig_status, resolver_status = 0;
	int static_gateway_status = 0, operation_errno;
	int lock, status, hosts_status = 0;
	int metadata_status, metadata_rollback_status = 0;
	int static_dns_mode, use_static_dns;
	int lease_metadata_already_static;

	/*
	 * Restore one coherent view of the DHCP gateway and static LAN settings,
	 * while also retaining every old temporary metadata value for rollback.
	 * NVRAM reads use a rotating cache, so the snapshot helper copies every
	 * field before the next read and invalidates the tuple on any read/unlock
	 * error.
	 */
	snapshot_status = lan_dhcp_deconfig_snapshot(&snapshot);
	if (snapshot_status != 0) {
		logmessage("DHCP LAN Client",
			   "cannot snapshot LAN deconfig settings on %s (status=%d); retaining lease state",
			   lan_ifname, snapshot_status);
		rc_service_lifecycle_restore_errno(snapshot_status);
		return snapshot_status;
	}

	lease_metadata_already_static = lan_dhcp_deconfig_metadata_is_static(
		snapshot.static_address, snapshot.static_netmask,
		snapshot.static_gateway, snapshot.static_domain,
		snapshot.previous_address, snapshot.previous_netmask,
		snapshot.lease_gateway, snapshot.previous_domain,
		snapshot.previous_dns, snapshot.previous_wins,
		snapshot.previous_lease, snapshot.previous_routes,
		snapshot.previous_routes_rfc, snapshot.previous_routes_ms);

	if (!lan_dhcp_static_interface_tuple_is_valid(
		    snapshot.static_address, snapshot.static_netmask)) {
		errno = EINVAL;
		logmessage("DHCP LAN Client",
			   "invalid static LAN address/netmask on %s during deconfig; retaining lease state",
			   lan_ifname);
		rc_service_lifecycle_restore_errno(EINVAL);
		return EINVAL;
	}

	/* Use the same strict NVRAM integer parser as lease-bound resolver
	 * publication. atoi() would accept malformed text such as "0;reboot"
	 * as static-DNS mode and overwrite the resolver during deconfig. */
	status = rc_wan_nvram_parse_int_value(snapshot.static_dns_mode,
					      &static_dns_mode);
	if (status != 0) {
		errno = status;
		logmessage("DHCP LAN Client",
			   "cannot parse LAN DNS mode during deconfig on %s (status=%d); retaining lease state",
			   lan_ifname, status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}
	if (!dhcp_lease_binary_selector_is_valid(static_dns_mode)) {
		errno = EINVAL;
		logmessage("DHCP LAN Client",
			   "invalid LAN DNS mode during deconfig on %s (value=%d); retaining lease state",
			   lan_ifname, static_dns_mode);
		rc_service_lifecycle_restore_errno(EINVAL);
		return EINVAL;
	}
	use_static_dns = (static_dns_mode == 0);

	/*
	 * Remove the previous lease's non-default DHCP routes first. On failure,
	 * leave the interface and lease metadata intact for DECONFIG_PENDING retry.
	 */
	route_status = del_dhcp_routes_by_prefix("lanv_", lan_ifname, 0);
	if (route_status != 0) {
		logmessage("DHCP LAN Client",
			   "failed to remove previous LAN DHCP classless routes on %s during deconfig (status=%d); retaining lease state",
			   lan_ifname, route_status);
		rc_service_lifecycle_restore_errno(route_status);
		return route_status;
	}

	/*
	 * Remove the recorded DHCP default route before replacing the interface
	 * address. A failed delete must keep the old lease fields intact so a
	 * later callback still knows which route needs reconciliation.
	 */
	/*
	 * Keep the permissive legacy validator for upgrade cleanup, but do not
	 * issue a second raw delete for a direct classless default. The manifest
	 * cleanup above may intentionally leave that route for another owner.
	 */
	if (!lease_metadata_already_static &&
	    lan_dhcp_deconfig_legacy_gateway_delete_required(
		    snapshot.lease_gateway, is_valid_ipv4(snapshot.lease_gateway))) {
		route_status = route_status_idempotent_delete(
			route_del(lan_ifname, 0, "0.0.0.0",
				  snapshot.lease_gateway, "0.0.0.0"));
		status = dhcp_lease_deconfig_status(route_status, 0, 0, 0);
		if (status != 0) {
			logmessage("DHCP LAN Client",
				   "failed to remove previous gateway route on %s during deconfig (status=%d); retaining lease state",
				   lan_ifname, status);
			rc_service_lifecycle_restore_errno(status);
			return status;
		}
	}

	ifconfig_status = ifconfig(lan_ifname, IFUP,
				   snapshot.static_address, snapshot.static_netmask);
	operation_errno = errno;
	status = dhcp_lease_deconfig_status(route_status, ifconfig_status, 0, 0);
	if (status != 0) {
		operation_errno = dhcp_lease_status_errno(status, operation_errno);
		logmessage("DHCP LAN Client",
			   "failed to restore static LAN address on %s during deconfig (status=%d); retaining lease state",
			   lan_ifname, status);
		errno = operation_errno;
		return status;
	}

	/*
	 * Restore the configured static default route after the lease route
	 * is removed and the static interface address is back. EEXIST is
	 * accepted because DECONFIG_PENDING can retry after later cleanup fails.
	 */
	if (dhcp_lease_ipv4_gateway_is_valid(snapshot.static_gateway)) {
		static_gateway_status = route_status_idempotent_add(
			route_add(lan_ifname, 0, "0.0.0.0",
				  snapshot.static_gateway, "0.0.0.0"));
		if (static_gateway_status != 0)
			logmessage("DHCP LAN Client",
				   "failed to restore static LAN gateway route on %s during deconfig (status=%d)",
				   lan_ifname, static_gateway_status);
	}

	if (!dhcp_lease_deconfig_resolver_ready(
		    route_status, ifconfig_status, static_gateway_status)) {
		status = dhcp_lease_deconfig_status(
			route_status, ifconfig_status, static_gateway_status, 0);
		logmessage("DHCP LAN Client",
			   "deferring static resolver publication on %s until the gateway route is restored (status=%d)",
			   lan_ifname, status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}

	/* Stage the configured static resolver tuple and atomically publish it
	 * under the same lock used by other resolver writers. */
	errno = 0;
	lock = file_lock("resolv");
	if (lock < 0) {
		resolver_status = errno ? errno : EIO;
	} else {
		fp = dnsmasq_file_open(resolv_temp);
		if (!fp) {
			resolver_status = errno ? errno : EIO;
			if (dnsmasq_file_discard(resolv_temp) != 0)
				logmessage("DHCP LAN Client",
					   "cannot remove LAN resolver stage '%s' after open failure (errno=%d)",
					   resolv_temp, errno ? errno : EIO);
		} else {
			int dns_count = 0;

			if (*snapshot.static_domain) {
				if (!dnsmasq_valid_server_domain(snapshot.static_domain)) {
					resolver_status = EINVAL;
				} else {
					errno = 0;
					if (fprintf(fp, "domain %s\n", snapshot.static_domain) < 0)
						resolver_status = errno ? errno : EIO;
				}
			}

			if (resolver_status == 0 && use_static_dns &&
			    resolver_ipv4_nameserver_is_usable(snapshot.static_dns1)) {
				errno = 0;
				if (fprintf(fp, "nameserver %s\n", snapshot.static_dns1) < 0)
					resolver_status = errno ? errno : EIO;
				else
					dns_count++;
			}

			if (resolver_status == 0 && use_static_dns &&
			    resolver_ipv4_nameserver_is_usable(snapshot.static_dns2)) {
				errno = 0;
				if (fprintf(fp, "nameserver %s\n", snapshot.static_dns2) < 0)
					resolver_status = errno ? errno : EIO;
				else
					dns_count++;
			}

			if (resolver_status == 0 &&
			    dhcp_lease_static_resolver_uses_gateway(
				use_static_dns, dns_count,
				dhcp_lease_ipv4_gateway_is_valid(snapshot.static_gateway))) {
				errno = 0;
				if (fprintf(fp, "nameserver %s\n",
					    snapshot.static_gateway) < 0)
					resolver_status = errno ? errno : EIO;
			}

			if (resolver_status != 0) {
				if (fclose(fp) != 0)
					logmessage("DHCP LAN Client",
						   "cannot close failed LAN resolver stage (status=%d)",
						   resolver_status);
				if (dnsmasq_file_discard(resolv_temp) != 0)
					logmessage("DHCP LAN Client",
						   "cannot remove failed LAN resolver stage '%s' (errno=%d)",
						   resolv_temp, errno ? errno : EIO);
			} else if (dnsmasq_file_publish(fp, resolv_temp,
							DNS_RESOLV_CONF, 0644) != 0) {
				resolver_status = errno ? errno : EIO;
				if (dnsmasq_file_discard(resolv_temp) != 0)
					logmessage("DHCP LAN Client",
						   "cannot remove failed LAN resolver stage '%s' after publish failure (errno=%d)",
						   resolv_temp, errno ? errno : EIO);
			}
		}
		file_unlock(lock);
	}
	status = dhcp_lease_deconfig_status(route_status, ifconfig_status,
					    static_gateway_status, resolver_status);


	if (status != 0) {
		logmessage("DHCP LAN Client",
			   "LAN DHCP deconfig incomplete (status=%d); retaining lease identity for retry",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}

	/*
	 * Commit the static LAN identity and clear DHCP-only metadata as one
	 * compensatable seven-key transaction. If any setter or transaction close
	 * fails, restore the prior tuple and return an error so BusyBox retries
	 * DECONFIG_PENDING instead of accepting a partially cleared lease.
	 */
	lan_dhcp_deconfig_metadata_prepare(
		metadata, snapshot.static_address, snapshot.static_netmask,
		snapshot.static_gateway, snapshot.static_domain,
		snapshot.previous_address, snapshot.previous_netmask,
		snapshot.lease_gateway, snapshot.previous_domain,
		snapshot.previous_dns, snapshot.previous_wins,
		snapshot.previous_lease, snapshot.previous_routes,
		snapshot.previous_routes_rfc, snapshot.previous_routes_ms);
	metadata_status = lan_dhcp_nvram_state_publish(
		metadata, LAN_DHCP_DECONFIG_METADATA_COUNT,
		&metadata_rollback_status);
	if (metadata_status != 0) {
		logmessage("DHCP LAN Client",
			   "failed to publish static LAN DHCP metadata on %s (status=%d); retaining callback for retry",
			   lan_ifname, metadata_status);
		if (metadata_rollback_status != 0)
			logmessage("DHCP LAN Client",
				   "LAN DHCP deconfig metadata rollback incomplete on %s (status=%d)",
				   lan_ifname, metadata_rollback_status);
		rc_service_lifecycle_restore_errno(metadata_status);
		return metadata_status;
	}

	/*
	 * Publish static host identity only after its temporary NVRAM tuple
	 * commits. If publication fails, DECONFIG_PENDING retries it; the previous
	 * lease identity remains the committed snapshot until then.
	 */
	hosts_status = update_hosts_ap();
	if (hosts_status != 0) {
		logmessage("DHCP LAN Client",
			   "failed to publish static LAN hostname/hosts after deconfig on %s (status=%d); retaining callback for retry",
			   lan_ifname, hosts_status);
		rc_service_lifecycle_restore_errno(hosts_status);
		return hosts_status;
	}

	/* Once the lease cleanup is committed, monitor pause is advisory. */
	(void)notify_pause_detect_internet();

#if defined(APP_SMBD)
	/* update SMB fastpath owner address */
	config_smb_fastpath(1);
#endif

	return 0;
}

struct lan_dhcp_runtime_snapshot {
	char static_address[16];
	char static_netmask[16];
	char static_domain[256];
	char dhcp_gateway[16];
	char ap_gateway[16];
	char previous_address[16];
	char previous_netmask[16];
	char previous_domain[256];
	char previous_gateway[16];
	char route_mode[32];
	char dhcp_enabled[32];
};

static int
lan_dhcp_runtime_snapshot_copy(struct lan_dhcp_runtime_snapshot *snapshot)
{
	struct nvram_transaction transaction;
	struct rc_wan_nvram_snapshot_field fields[11];

	if (!snapshot) {
		errno = EINVAL;
		return EINVAL;
	}

	fields[0].param_name = "lan_ipaddr";
	fields[0].destination = snapshot->static_address;
	fields[0].destination_size = sizeof(snapshot->static_address);
	fields[1].param_name = "lan_netmask";
	fields[1].destination = snapshot->static_netmask;
	fields[1].destination_size = sizeof(snapshot->static_netmask);
	fields[2].param_name = "lan_domain";
	fields[2].destination = snapshot->static_domain;
	fields[2].destination_size = sizeof(snapshot->static_domain);
	fields[3].param_name = "dhcp_gateway_x";
	fields[3].destination = snapshot->dhcp_gateway;
	fields[3].destination_size = sizeof(snapshot->dhcp_gateway);
	fields[4].param_name = "lan_gateway";
	fields[4].destination = snapshot->ap_gateway;
	fields[4].destination_size = sizeof(snapshot->ap_gateway);
	fields[5].param_name = "lan_ipaddr_t";
	fields[5].destination = snapshot->previous_address;
	fields[5].destination_size = sizeof(snapshot->previous_address);
	fields[6].param_name = "lan_netmask_t";
	fields[6].destination = snapshot->previous_netmask;
	fields[6].destination_size = sizeof(snapshot->previous_netmask);
	fields[7].param_name = "lan_domain_t";
	fields[7].destination = snapshot->previous_domain;
	fields[7].destination_size = sizeof(snapshot->previous_domain);
	fields[8].param_name = "lan_gateway_t";
	fields[8].destination = snapshot->previous_gateway;
	fields[8].destination_size = sizeof(snapshot->previous_gateway);
	fields[9].param_name = "wan_route_x";
	fields[9].destination = snapshot->route_mode;
	fields[9].destination_size = sizeof(snapshot->route_mode);
	fields[10].param_name = "dhcp_enable_x";
	fields[10].destination = snapshot->dhcp_enabled;
	fields[10].destination_size = sizeof(snapshot->dhcp_enabled);

	return rc_wan_nvram_copy_snapshot(
		fields, 11, lan_dhcp_snapshot_begin, lan_dhcp_snapshot_get,
		lan_dhcp_snapshot_end, &transaction);
}


static int
update_lan_status_with_startup_identity(int is_auto,
					     const char *startup_address,
					     const char *startup_netmask,
					     const char *startup_route_mode)
{
	struct lan_dhcp_runtime_snapshot snapshot;
	struct dhcp_lease_nvram_value values[LAN_DHCP_STATUS_METADATA_COUNT];
	const char *gateway;
	int is_ap_mode, snapshot_ap_mode = 0, dhcpd_enabled = 0;
	int mode_status, status, rollback_status = 0;

	if (is_auto)
		return 0;

	/*
	 * Mode, DHCP enablement and the LAN gateway inputs must describe one
	 * NVRAM generation. Separate reads here could select a gateway using an
	 * obsolete AP/router or DHCP-enabled state during a concurrent UI update.
	 */
	status = lan_dhcp_runtime_snapshot_copy(&snapshot);
	if (status != 0) {
		if (lan_dhcp_runtime_snapshot_failure_requires_startup_identity(
			    startup_address, startup_netmask, startup_route_mode))
			lan_interface_start_status =
				rc_lan_interface_failure_status(status, 0);
		logmessage(LOGNAME,
			   "cannot snapshot LAN runtime metadata (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}

	status = lan_dhcp_runtime_snapshot_matches_startup_interface(
		startup_address, startup_netmask, startup_route_mode,
		snapshot.static_address, snapshot.static_netmask,
		snapshot.route_mode);
	if (status != 0) {
		/* br0 was configured from a different NVRAM generation. */
		lan_interface_start_status = status;
		errno = status;
		logmessage(LOGNAME,
			   "LAN configuration changed after br0 setup; refusing to publish a different runtime identity (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}

	if (!lan_dhcp_static_interface_tuple_is_valid(
		    snapshot.static_address, snapshot.static_netmask)) {
		status = EINVAL;
		errno = EINVAL;
		logmessage(LOGNAME,
			   "LAN status update refused invalid static address/netmask");
		rc_service_lifecycle_restore_errno(EINVAL);
		return EINVAL;
	}

	mode_status = rc_ap_mode_read_status(
		1, 0, snapshot.route_mode, &snapshot_ap_mode);
	status = lan_dhcp_runtime_mode_resolve(
		mode_status, snapshot_ap_mode, snapshot.dhcp_enabled,
		&is_ap_mode, &dhcpd_enabled);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "LAN status update cannot resolve mode/DHCP state from coherent NVRAM snapshot (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}

	status = lan_dhcp_runtime_gateway_resolve(
		is_ap_mode, 0, dhcpd_enabled,
		snapshot.ap_gateway, snapshot.dhcp_gateway,
		snapshot.static_address, &gateway);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "LAN status update cannot select the runtime gateway (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}

	lan_dhcp_status_metadata_prepare(
		values, snapshot.static_address, snapshot.static_netmask,
		snapshot.static_domain, gateway, snapshot.previous_address,
		snapshot.previous_netmask, snapshot.previous_domain,
		snapshot.previous_gateway);
	status = lan_dhcp_nvram_state_publish(
		values, LAN_DHCP_STATUS_METADATA_COUNT, &rollback_status);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot atomically publish LAN runtime metadata (status=%d)",
			   status);
		if (rollback_status != 0)
			logmessage(LOGNAME,
				   "LAN runtime metadata rollback incomplete (status=%d)",
				   rollback_status);
		rc_service_lifecycle_restore_errno(status);
	}

	return status;
}

int
update_lan_status(int is_auto)
{
	return update_lan_status_with_startup_identity(
		is_auto, NULL, NULL, NULL);
}

static int
udhcpc_lan_deconfig(char *lan_ifname)
{
	int status, status_errno;

	status = lan_down_auto(lan_ifname);
	if (status != 0) {
		status_errno = dhcp_lease_status_errno(status, errno);
		logmessage("DHCP LAN Client",
			   "%s: deconfig incomplete on %s (status=%d); preserving previous lease identity",
			   udhcpc_lan_state, lan_ifname, status);
		errno = status_errno;
		return status;
	}

	logmessage("DHCP LAN Client", "%s: lease is lost", udhcpc_lan_state);
	return 0;
}


static int
lan_dhcp_hosts_publish_operation(void *opaque)
{
	(void)opaque;
	errno = 0;
	return update_hosts_ap();
}

static int
lan_dhcp_hosts_queue_marker_operation(void *opaque, int retry_pending)
{
	(void)opaque;
	return lan_dhcp_hosts_retry_marker_update(retry_pending);
}

static int
lan_dhcp_hosts_retry_fallback_update(int retry_pending)
{
	int api_status, saved_errno;

	errno = 0;
	api_status = nvram_set_int_temp(LAN_DHCP_HOSTS_RETRY_NVRAM_KEY,
					retry_pending ? 1 : 0);
	saved_errno = errno;
	return lan_dhcp_hosts_retry_fallback_update_status(api_status,
							   saved_errno);
}

static int
lan_dhcp_hosts_fallback_marker_operation(void *opaque, int retry_pending)
{
	(void)opaque;
	return lan_dhcp_hosts_retry_fallback_update(retry_pending);
}

static int
lan_dhcp_publish_hosts_and_schedule_retry(void)
{
	int hosts_status, saved_errno, retry_errno, marker_status;
	int notification_status, is_ap_mode, ap_mode_status;

	hosts_status = lan_dhcp_hosts_publish_with_retry_markers(
		lan_dhcp_hosts_publish_operation,
		lan_dhcp_hosts_queue_marker_operation,
		lan_dhcp_hosts_fallback_marker_operation,
		NULL, &marker_status);
	saved_errno = hosts_status != 0 ? (errno ? errno : EIO) : 0;
	if (marker_status != 0)
		logmessage("DHCP LAN Client",
			   "hostname publication retry marker update incomplete (status=%d; publish_status=%d)",
			   marker_status, hosts_status);
	if (hosts_status == 0)
		return 0;

	logmessage("DHCP LAN Client",
		   "LAN lease applied but hostname files could not be published (status=%d)",
		   hosts_status);
	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	if (ap_mode_status != 0) {
		logmessage("DHCP LAN Client",
			   "hostname-file retry suppressed because AP/router mode cannot be verified (status=%d)",
			   ap_mode_status);
		errno = saved_errno;
		return hosts_status;
	}
	if (is_ap_mode) {
		/* Queue an immediate retry; a later AP DHCP RENEW is the durable
		 * fallback if the notification queue is unavailable. */
		notification_status = notify_rc_status(RCN_RESTART_DHCPD);
		if (notification_status != 0) {
			retry_errno = errno ? errno : EIO;
			logmessage("DHCP LAN Client",
				   "cannot queue AP hostname-file recovery (errno=%d); retrying",
				   retry_errno);
			errno = 0;
			notification_status = notify_rc_status(RCN_RESTART_DHCPD);
			if (notification_status != 0) {
				retry_errno = errno ? errno : EIO;
				logmessage("DHCP LAN Client",
					   "AP hostname-file recovery remains unqueued (errno=%d); next AP DHCP renewal will retry hostname-file publication",
					   retry_errno);
			}
		}
	}

	errno = saved_errno;
	return hosts_status;
}


static int
lan_dhcp_nvram_transaction_set(void *opaque, const char *name,
			       const char *value)
{
	struct nvram_transaction *transaction =
		(struct nvram_transaction *)opaque;
	int status;

	errno = 0;
	status = nvram_transaction_set(transaction, name, value, 1);
	if (status < 0)
		return errno ? errno : EIO;
	return status;
}

static int
lan_dhcp_nvram_transaction_get_value(void *opaque, const char *name,
                                     const char **value)
{
	struct nvram_transaction *transaction =
		(struct nvram_transaction *)opaque;
	char *stored_value = NULL;
	int api_result, saved_errno;

	if (!transaction || !name || !name[0] || !value)
		return EINVAL;
	*value = NULL;
	errno = 0;
	api_result = nvram_transaction_get(transaction, name, &stored_value);
	saved_errno = errno;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0) {
		*value = "";
		return 0;
	}
	if (api_result != 1 || !stored_value)
		return EIO;
	*value = stored_value;
	return 0;
}


static int
lan_dhcp_nvram_restore_values(
	const struct dhcp_lease_nvram_value *values, size_t count,
	const char *const *expected_current_values, int *rollback_status)
{
	struct nvram_transaction transaction;
	int status, end_status, restore_attempted = 0, restore_detail = 0;

	if (rollback_status)
		*rollback_status = 0;
	if (!values || count == 0 || count > 10 || !expected_current_values)
		return EINVAL;
	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0) {
		status = errno ? errno : EIO;
		if (rollback_status)
			*rollback_status = status;
		return status;
	}
	status = dhcp_lease_nvram_restore_if_current(
		values, count, expected_current_values,
		lan_dhcp_nvram_transaction_get_value,
		lan_dhcp_nvram_transaction_set, &transaction,
		&restore_attempted, &restore_detail);
	if (status != 0 && restore_detail == 0)
		restore_detail = status;
	errno = 0;
	if (nvram_transaction_end(&transaction) != 0) {
		end_status = errno ? errno : EIO;
		if (status == 0)
			status = end_status;
		if (restore_detail == 0)
			restore_detail = end_status;
	}
	if (rollback_status)
		*rollback_status = restore_detail;
	return status;
}

static int
lan_dhcp_nvram_state_publish(const struct dhcp_lease_nvram_value *values,
			     size_t count, int *rollback_status)
{
	struct nvram_transaction transaction;
	char current_text[10][DHCP_LEASE_ROUTE_TEXT_MAX + 1];
	const char *current_values[10];
	int status, end_status, recovery_status, recovery_detail = 0;
	int publish_attempted = 0, publish_rollback_status = 0;
	int snapshot_status = 0;

	if (rollback_status)
		*rollback_status = 0;
	if (!values || count == 0 || count > 10)
		return EINVAL;
	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0)
		return errno ? errno : EIO;
	status = dhcp_lease_nvram_publish_if_current(
		values, count, lan_dhcp_nvram_transaction_get_value,
		lan_dhcp_nvram_transaction_set, &transaction,
		&publish_attempted, &publish_rollback_status);
	if (publish_attempted) {
		/*
		 * Record the exact possibly-partial rollback result before releasing
		 * the lock; a later callback may otherwise publish overlapping values.
		 */
		snapshot_status = dhcp_lease_nvram_snapshot_copy(
			values, count, lan_dhcp_nvram_transaction_get_value,
			&transaction, &current_text[0][0], sizeof(current_text[0]),
			current_values);
	}
	errno = 0;
	if (nvram_transaction_end(&transaction) != 0) {
		end_status = errno ? errno : EIO;
		if (status == 0)
			status = end_status;
		if (publish_attempted && publish_rollback_status == 0)
			publish_rollback_status = end_status;
	}
	if (publish_attempted && publish_rollback_status != 0) {
		if (snapshot_status != 0) {
			recovery_status = snapshot_status;
			recovery_detail = publish_rollback_status;
			logmessage("DHCP LAN Client",
				   "cannot snapshot failed DHCP lease publication for guarded recovery (status=%d)",
				   snapshot_status);
		} else {
			recovery_status = lan_dhcp_nvram_restore_values(
				values, count, current_values, &recovery_detail);
		}
		if (rollback_status)
			*rollback_status = recovery_status != 0 ?
				(recovery_detail != 0 ? recovery_detail :
				 recovery_status) : 0;
	} else if (rollback_status) {
		*rollback_status = publish_rollback_status;
	}
	return status;
}

struct lan_dhcp_bound_nvram_state {
	char previous_address[16];
	char previous_netmask[16];
	char previous_gateway[16];
	char previous_dns[256];
	char previous_domain[256];
	char previous_wins[256];
	char previous_lease[16];
	char configured_netmask[16];
	char previous_routes[DHCP_LEASE_ROUTE_TEXT_MAX + 1];
	char previous_routes_rfc[DHCP_LEASE_ROUTE_TEXT_MAX + 1];
	char previous_routes_ms[DHCP_LEASE_ROUTE_TEXT_MAX + 1];
	char route_mode[24];
	char lan_proto[16];
};

static int
lan_dhcp_bound_snapshot(struct lan_dhcp_bound_nvram_state *snapshot)
{
	struct nvram_transaction transaction;
	struct rc_wan_nvram_snapshot_field fields[13];

	if (!snapshot) {
		errno = EINVAL;
		return EINVAL;
	}

	/* Keep the rollback tuple and the static-netmask fallback from one
	 * generation. A failed read or transaction close invalidates all fields. */
	fields[0].param_name = "lan_ipaddr_t";
	fields[0].destination = snapshot->previous_address;
	fields[0].destination_size = sizeof(snapshot->previous_address);
	fields[1].param_name = "lan_netmask_t";
	fields[1].destination = snapshot->previous_netmask;
	fields[1].destination_size = sizeof(snapshot->previous_netmask);
	fields[2].param_name = "lan_gateway_t";
	fields[2].destination = snapshot->previous_gateway;
	fields[2].destination_size = sizeof(snapshot->previous_gateway);
	fields[3].param_name = "lan_dns_t";
	fields[3].destination = snapshot->previous_dns;
	fields[3].destination_size = sizeof(snapshot->previous_dns);
	fields[4].param_name = "lan_domain_t";
	fields[4].destination = snapshot->previous_domain;
	fields[4].destination_size = sizeof(snapshot->previous_domain);
	fields[5].param_name = "lan_wins_t";
	fields[5].destination = snapshot->previous_wins;
	fields[5].destination_size = sizeof(snapshot->previous_wins);
	fields[6].param_name = "lan_lease_t";
	fields[6].destination = snapshot->previous_lease;
	fields[6].destination_size = sizeof(snapshot->previous_lease);
	fields[7].param_name = "lan_netmask";
	fields[7].destination = snapshot->configured_netmask;
	fields[7].destination_size = sizeof(snapshot->configured_netmask);
	fields[8].param_name = "lanv_routes";
	fields[8].destination = snapshot->previous_routes;
	fields[8].destination_size = sizeof(snapshot->previous_routes);
	fields[9].param_name = "lanv_routes_rfc";
	fields[9].destination = snapshot->previous_routes_rfc;
	fields[9].destination_size = sizeof(snapshot->previous_routes_rfc);
	fields[10].param_name = "lanv_routes_ms";
	fields[10].destination = snapshot->previous_routes_ms;
	fields[10].destination_size = sizeof(snapshot->previous_routes_ms);
	fields[11].param_name = "wan_route_x";
	fields[11].destination = snapshot->route_mode;
	fields[11].destination_size = sizeof(snapshot->route_mode);
	fields[12].param_name = "lan_proto_x";
	fields[12].destination = snapshot->lan_proto;
	fields[12].destination_size = sizeof(snapshot->lan_proto);

	return rc_wan_nvram_copy_snapshot(
		fields, 13, lan_dhcp_snapshot_begin, lan_dhcp_snapshot_get,
		lan_dhcp_snapshot_end, &transaction);
}


static int
lan_dhcp_networkmap_retry_marker_probe(int dir_fd, const char *marker_name)
{
	int marker_status, saved_errno;

	errno = 0;
	marker_status = rc_notify_queue_marker_is_safe_at(
		dir_fd, marker_name, 0);
	saved_errno = errno;
	if (marker_status == 0)
		return 1;
	if (saved_errno == ENOENT)
		return 0;
	return -(saved_errno > 0 ? saved_errno : EIO);
}

static int
lan_dhcp_networkmap_retry_pending(void)
{
	char *fallback_value = NULL;
	int dir_fd, marker_status, close_status;
	int fallback_read_status, fallback_errno;

	dir_fd = rc_notify_queue_open_dir(DIR_RC_INCOMPLETE, 0);
	if (dir_fd < 0)
		marker_status = -(errno ? errno : EIO);
	else {
		marker_status = lan_dhcp_networkmap_retry_marker_probe(
			dir_fd, LAN_DHCP_NETWORKMAP_RETRY_MARKER);
		if (marker_status == 0)
			marker_status = lan_dhcp_networkmap_retry_marker_probe(
				dir_fd, RCN_RESTART_NETWORKMAP);
		close_status = close(dir_fd);
		if (close_status != 0 && marker_status >= 0)
			marker_status = -(errno ? errno : EIO);
	}

	errno = 0;
	fallback_read_status = nvram_get_checked(
		LAN_DHCP_NETWORKMAP_RETRY_NVRAM_KEY, &fallback_value);
	fallback_errno = errno;
	if (fallback_read_status < 0)
		fallback_read_status = -(fallback_errno > 0 ?
					 fallback_errno : EIO);

	if (marker_status < 0 || fallback_read_status < 0)
		logmessage("DHCP LAN Client",
			   "cannot inspect all networkmap refresh retry records (queue_status=%d; nvram_status=%d); conservatively retrying",
			   marker_status, fallback_read_status);

	return lan_dhcp_networkmap_retry_required(
		marker_status, fallback_read_status, fallback_value);
}

struct lan_dhcp_networkmap_retry_marker_context {
	int dir_fd;
	int lock_fd;
	const char *marker_name;
};

static int
lan_dhcp_hosts_retry_pending(void)
{
	int dir_fd, marker_status, close_status;

	dir_fd = rc_notify_queue_open_dir(DIR_RC_INCOMPLETE, 0);
	if (dir_fd < 0)
		return -(errno ? errno : EIO);

	marker_status = lan_dhcp_networkmap_retry_marker_probe(
		dir_fd, LAN_DHCP_HOSTS_RETRY_MARKER);
	close_status = close(dir_fd);
	if (close_status != 0 && marker_status >= 0)
		return -(errno ? errno : EIO);
	return marker_status;
}

static int
lan_dhcp_iapp_restart_retry_pending(void)
{
	char *fallback_value = NULL;
	int dir_fd, marker_status, close_status;
	int fallback_read_status, fallback_errno;

	dir_fd = rc_notify_queue_open_dir(DIR_RC_INCOMPLETE, 0);
	if (dir_fd < 0)
		marker_status = -(errno ? errno : EIO);
	else {
		marker_status = lan_dhcp_networkmap_retry_marker_probe(
			dir_fd, LAN_DHCP_IAPP_RESTART_RETRY_MARKER);
		close_status = close(dir_fd);
		if (close_status != 0 && marker_status >= 0)
			marker_status = -(errno ? errno : EIO);
	}

	errno = 0;
	fallback_read_status = nvram_get_checked(
		LAN_DHCP_IAPP_RESTART_RETRY_NVRAM_KEY, &fallback_value);
	fallback_errno = errno;
	if (fallback_read_status < 0)
		fallback_read_status = -(fallback_errno > 0 ?
					 fallback_errno : EIO);

	if (marker_status < 0 || fallback_read_status < 0)
		logmessage("DHCP LAN Client",
			   "cannot inspect all IAPP restart retry records (queue_status=%d; nvram_status=%d); conservatively retrying",
			   marker_status, fallback_read_status);

	return lan_dhcp_iapp_restart_retry_required(
		marker_status, fallback_read_status, fallback_value);
}

static int
lan_dhcp_networkmap_retry_marker_lock(void *opaque)
{
	struct lan_dhcp_networkmap_retry_marker_context *context =
		(struct lan_dhcp_networkmap_retry_marker_context *)opaque;

	if (!context)
		return EINVAL;
	context->lock_fd = rc_notify_queue_lock_acquire(context->dir_fd, 0);
	return context->lock_fd >= 0 ? 0 : (errno ? errno : EIO);
}

static int
lan_dhcp_networkmap_retry_marker_create(void *opaque)
{
	struct lan_dhcp_networkmap_retry_marker_context *context =
		(struct lan_dhcp_networkmap_retry_marker_context *)opaque;
	int status;

	if (!context || !context->marker_name || !context->marker_name[0])
		return EINVAL;
	status = rc_notify_queue_touch_at(
		context->dir_fd, context->marker_name, 0);
	return status >= 0 ? 0 : (errno ? errno : EIO);
}

static int
lan_dhcp_networkmap_retry_marker_clear(void *opaque)
{
	struct lan_dhcp_networkmap_retry_marker_context *context =
		(struct lan_dhcp_networkmap_retry_marker_context *)opaque;

	if (!context || !context->marker_name || !context->marker_name[0])
		return EINVAL;
	if (rc_notify_queue_unlinkat_retry(
		    context->dir_fd, context->marker_name, 0) != 0 &&
	    errno != ENOENT)
		return errno ? errno : EIO;
	return 0;
}

static int
lan_dhcp_networkmap_retry_marker_unlock(void *opaque)
{
	struct lan_dhcp_networkmap_retry_marker_context *context =
		(struct lan_dhcp_networkmap_retry_marker_context *)opaque;
	int status, saved_errno = 0;

	if (!context || context->lock_fd < 0)
		return EINVAL;
	if (rc_notify_queue_lock_release(context->lock_fd) != 0)
		saved_errno = errno ? errno : EIO;
	if (close(context->lock_fd) != 0 && saved_errno == 0)
		saved_errno = errno ? errno : EIO;
	context->lock_fd = -1;
	status = saved_errno;
	return status;
}

/*
 * Update a private retry marker without racing PID 1's completion cleanup.
 * It is distinct from the event marker, because that marker may belong to a
 * request that was already dispatched before this enqueue failed.
 */
static int
lan_dhcp_networkmap_retry_file_marker_update(void *opaque, int retry_pending)
{
	struct lan_dhcp_networkmap_retry_marker_context context;
	int status, dir_fd;

	(void)opaque;
	dir_fd = rc_notify_queue_open_dir(DIR_RC_INCOMPLETE, 0);
	if (dir_fd < 0)
		return errno ? errno : EIO;
	context.dir_fd = dir_fd;
	context.lock_fd = -1;
	context.marker_name = LAN_DHCP_NETWORKMAP_RETRY_MARKER;
	status = lan_dhcp_networkmap_retry_marker_update_with_ops(
		retry_pending ? -1 : 0,
		lan_dhcp_networkmap_retry_marker_lock,
		lan_dhcp_networkmap_retry_marker_create,
		lan_dhcp_networkmap_retry_marker_clear,
		lan_dhcp_networkmap_retry_marker_unlock,
		&context);
	if (close(dir_fd) != 0 && status == 0)
		status = errno ? errno : EIO;
	if (status != 0)
		errno = status;
	else
		errno = 0;
	return status;
}

static int
lan_dhcp_networkmap_retry_fallback_update(int retry_pending)
{
	int api_status, saved_errno;

	errno = 0;
	api_status = nvram_set_int_temp(
		LAN_DHCP_NETWORKMAP_RETRY_NVRAM_KEY, retry_pending ? 1 : 0);
	saved_errno = errno;
	return lan_dhcp_retry_fallback_update_status(api_status, saved_errno);
}

static int
lan_dhcp_networkmap_retry_fallback_marker_update(void *opaque,
						 int retry_pending)
{
	(void)opaque;
	return lan_dhcp_networkmap_retry_fallback_update(retry_pending);
}

static int
lan_dhcp_networkmap_retry_marker_update(int notification_status)
{
	return lan_dhcp_retry_markers_update_with_ops(
		notification_status,
		lan_dhcp_networkmap_retry_file_marker_update,
		lan_dhcp_networkmap_retry_fallback_marker_update,
		NULL, NULL);
}

static int
lan_dhcp_iapp_restart_retry_file_marker_update(void *opaque,
						      int retry_pending)
{
	struct lan_dhcp_networkmap_retry_marker_context context;
	int status, dir_fd;

	(void)opaque;
	dir_fd = rc_notify_queue_open_dir(DIR_RC_INCOMPLETE, 0);
	if (dir_fd < 0)
		return errno ? errno : EIO;

	context.dir_fd = dir_fd;
	context.lock_fd = -1;
	context.marker_name = LAN_DHCP_IAPP_RESTART_RETRY_MARKER;
	status = lan_dhcp_networkmap_retry_marker_update_with_ops(
		retry_pending ? -1 : 0,
		lan_dhcp_networkmap_retry_marker_lock,
		lan_dhcp_networkmap_retry_marker_create,
		lan_dhcp_networkmap_retry_marker_clear,
		lan_dhcp_networkmap_retry_marker_unlock,
		&context);
	if (close(dir_fd) != 0 && status == 0)
		status = errno ? errno : EIO;
	if (status != 0)
		errno = status;
	else
		errno = 0;
	return status;
}

static int
lan_dhcp_iapp_restart_retry_fallback_update(int retry_pending)
{
	int api_status, saved_errno;

	errno = 0;
	api_status = nvram_set_int_temp(
		LAN_DHCP_IAPP_RESTART_RETRY_NVRAM_KEY,
		retry_pending ? 1 : 0);
	saved_errno = errno;
	return lan_dhcp_retry_fallback_update_status(
		api_status, saved_errno);
}

static int
lan_dhcp_iapp_restart_retry_fallback_marker_update(void *opaque,
						   int retry_pending)
{
	(void)opaque;
	return lan_dhcp_iapp_restart_retry_fallback_update(retry_pending);
}

static int
lan_dhcp_iapp_restart_retry_marker_update(int restart_status)
{
	return lan_dhcp_retry_markers_update_with_ops(
		restart_status,
		lan_dhcp_iapp_restart_retry_file_marker_update,
		lan_dhcp_iapp_restart_retry_fallback_marker_update,
		NULL, NULL);
}


static int
lan_dhcp_hosts_retry_marker_update(int retry_pending)
{
	struct lan_dhcp_networkmap_retry_marker_context context;
	int status, dir_fd;

	dir_fd = rc_notify_queue_open_dir(DIR_RC_INCOMPLETE, 0);
	if (dir_fd < 0)
		return errno ? errno : EIO;

	context.dir_fd = dir_fd;
	context.lock_fd = -1;
	context.marker_name = LAN_DHCP_HOSTS_RETRY_MARKER;
	status = lan_dhcp_networkmap_retry_marker_update_with_ops(
		retry_pending,
		lan_dhcp_networkmap_retry_marker_lock,
		lan_dhcp_networkmap_retry_marker_create,
		lan_dhcp_networkmap_retry_marker_clear,
		lan_dhcp_networkmap_retry_marker_unlock,
		&context);
	if (close(dir_fd) != 0 && status == 0)
		status = errno ? errno : EIO;
	if (status != 0)
		errno = status;
	else
		errno = 0;
	return status;
}

static int
udhcpc_lan_bound(char *lan_ifname, int is_renew)
{
	char *value, *lease_ip, *lease_netmask, *lease_domain;
	char *lease_dns, *lease_wins, *lease_routes, *lease_routes_ms;
	char *lease_routes_rfc;
	char gateway_buf[INET_ADDRSTRLEN], lease_text[16];
	char old_ipaddr[INET_ADDRSTRLEN], old_netmask[INET_ADDRSTRLEN];
	char old_gateway[INET_ADDRSTRLEN], old_dns[256], old_domain[256];
	char old_wins[256], old_lease[16];
	unsigned int parsed_lease;
	int is_changed, ip_changed, netmask_changed, gateway_changed;
	int address_changed, apply_address, clear_address, apply_gateway;
	int gateway_reconcile_required, network_apply_required;
	int lease_dur = 0;
	int status, rollback_status = 0, hosts_status = 0;
	int transaction_errno;
	int watchdog_status, monitor_status;
	int has_routes_ms, has_routes_rfc, routes_changed;
	int route_transition_required, route_cleanup_status = 0;
	int route_setup_status, route_restore_status;
#if defined(APP_SMBD)
	int fastpath_status;
#endif
	int nvram_rollback_status = 0, network_rollback_status = 0;
	int network_rollback_cleanup_status = 0, network_transaction_applied = 0;
	int refresh_hosts, networkmap_retry_pending, iapp_retry_pending;
	int hosts_retry_status, hosts_fallback_status, hosts_retry_pending;
	char *hosts_retry_fallback_value;
	int networkmap_retry_status;
	int is_ap_mode = 1, refresh_as_ap = 1;
	int ap_mode_status, refresh_mode_status;
	int lease_dns_valid, lease_wins_valid, lease_domain_valid;
	int previous_dns_valid, previous_wins_valid, previous_domain_valid;
	struct dhcp_lease_nvram_value lease_state[10];
	struct lan_dhcp_bound_context context;
	struct lan_dhcp_bound_nvram_state nvram_state;
	struct dhcp_route_ownership_entry *owned_route_snapshot = NULL;
	size_t owned_route_snapshot_count = 0;

	if (!lan_ifname || !*lan_ifname)
		return EINVAL;

	status = lan_dhcp_bound_snapshot(&nvram_state);
	if (status != 0) {
		logmessage("DHCP LAN Client",
			   "cannot snapshot last-known-good LAN DHCP state on %s (status=%d); rejecting bound/renew",
			   lan_ifname, status);
		return status;
	}

	/*
	 * Validate AP/router mode and DHCP enablement from the same NVRAM
	 * transaction as the rollback tuple. A separate mode read would permit
	 * an AP-to-router transition between mode validation and lease snapshot.
	 */
	status = lan_dhcp_bound_callback_mode_status(
		nvram_state.route_mode, nvram_state.lan_proto);
	if (status != 0) {
		logmessage("DHCP LAN Client",
			   "refusing stale LAN DHCP bound/renew on %s because the current AP DHCP mode is not enabled (status=%d)",
			   lan_ifname, status);
		errno = status;
		return status;
	}

	/* Do not publish any part of a lease until its required address data is
	 * valid. The AP-mode LAN address is supplied by an untrusted DHCP server. */
	value = getenv("ip");
	lease_ip = value ? trim_r(value) : "";
	value = getenv("subnet");
	if (value) {
		lease_netmask = trim_r(value);
	} else {
		lease_netmask = nvram_state.previous_netmask;
		if (!dhcp_lease_netmask_is_valid(lease_netmask))
			lease_netmask = nvram_state.configured_netmask;
	}

	if (!dhcp_lease_ipv4_host_is_valid(lease_ip, lease_netmask)) {
		logmessage("DHCP LAN Client",
			"bound/renew (%s) rejected invalid DHCP address/netmask",
			lan_ifname);
		return EINVAL;
	}

	/* Normalize optional options on every event. An option withdrawn by the
	 * server must not leave the previous lease's values live in NVRAM. */
	/* Options 121 and 249 are classless; both supersede legacy option 33.
	 * RFC3442 option 121 remains authoritative when both are present. */
	value = getenv("staticroutes");
	has_routes_rfc = value != NULL;
	lease_routes_rfc = value ? trim_r(value) : "";
	if (!dhcp_lease_classless_route_list_is_valid(
		lease_routes_rfc, 128U, 1)) {
		logmessage("DHCP LAN Client",
			   "rejecting bound/renew with malformed RFC3442 routes on %s",
			   lan_ifname);
		return EINVAL;
	}
	value = getenv("msstaticroutes");
	has_routes_ms = !has_routes_rfc && value != NULL;
	lease_routes_ms = dhcp_lease_effective_ms_route_list(
		has_routes_rfc, value ? trim_r(value) : NULL);
	if (!has_routes_rfc &&
	    !dhcp_lease_classless_route_list_is_valid(
		lease_routes_ms, 128U, 1)) {
		logmessage("DHCP LAN Client",
			   "rejecting bound/renew with malformed Microsoft classless routes on %s",
			   lan_ifname);
		return EINVAL;
	}
	value = getenv("routes");
	lease_routes = dhcp_lease_effective_legacy_route_list(
		has_routes_rfc || has_routes_ms, value ? trim_r(value) : "");
	if (!has_routes_rfc && !has_routes_ms &&
	    !dhcp_lease_legacy_route_list_is_valid(lease_routes, 128U, 1)) {
		logmessage("DHCP LAN Client",
			   "rejecting bound/renew with malformed legacy static routes on %s",
			   lan_ifname);
		return EINVAL;
	}
	value = getenv("router");
	status = dhcp_lease_gateway_option_select(
		value ? trim_r(value) : NULL,
		has_routes_rfc ? lease_routes_rfc : NULL,
		has_routes_ms ? lease_routes_ms : NULL,
		gateway_buf, sizeof(gateway_buf));
	if (status != 0) {
		logmessage("DHCP LAN Client",
			"rejecting bound/renew with malformed DHCP gateway/route options on %s (status=%d)",
			lan_ifname, status);
		return status;
	}

	/* Missing/empty optional options are withdrawals. A malformed option
	 * must not erase a previously validated value from the last good lease. */
	value = getenv("dns");
	lease_dns = value ? trim_r(value) : "";
	lease_dns_valid = dhcp_lease_ipv4_list_is_valid(lease_dns, 255, 16, 1);
	previous_dns_valid = dhcp_lease_ipv4_list_is_valid(
		nvram_state.previous_dns, 255, 16, 1);
	if (!lease_dns_valid)
		logmessage("DHCP LAN Client",
			"ignoring invalid DHCP DNS list on %s", lan_ifname);
	lease_dns = (char *)dhcp_lease_optional_value_select(
		lease_dns, nvram_state.previous_dns,
		lease_dns_valid, previous_dns_valid);

	value = getenv("wins");
	lease_wins = value ? trim_r(value) : "";
	lease_wins_valid = dhcp_lease_ipv4_list_is_valid(lease_wins, 255, 16, 1);
	previous_wins_valid = dhcp_lease_ipv4_list_is_valid(
		nvram_state.previous_wins, 255, 16, 1);
	if (!lease_wins_valid)
		logmessage("DHCP LAN Client",
			"ignoring invalid DHCP WINS list on %s", lan_ifname);
	lease_wins = (char *)dhcp_lease_optional_value_select(
		lease_wins, nvram_state.previous_wins,
		lease_wins_valid, previous_wins_valid);

	value = getenv("domain");
	lease_domain = value ? trim_r(value) : "";
	lease_domain_valid = !*lease_domain ||
		dnsmasq_valid_server_domain(lease_domain);
	previous_domain_valid = !*nvram_state.previous_domain ||
		dnsmasq_valid_server_domain(nvram_state.previous_domain);
	if (!lease_domain_valid)
		logmessage("DHCP LAN Client",
			"ignoring invalid DHCP domain on %s", lan_ifname);
	lease_domain = (char *)dhcp_lease_optional_value_select(
		lease_domain, nvram_state.previous_domain,
		lease_domain_valid, previous_domain_valid);
	value = getenv("lease");
	status = lan_dhcp_effective_lease_seconds(
		value ? trim_r(value) : NULL, &parsed_lease);
	if (status != 0) {
		logmessage("DHCP LAN Client",
			   "rejecting invalid DHCP lease duration on %s (status=%d)",
			   lan_ifname, status);
		return status;
	}
	lease_dur = (int)parsed_lease;
	snprintf(lease_text, sizeof(lease_text), "%d", lease_dur);

	/* Snapshot the last-known-good lease before attempting any kernel or file
	 * changes. A failed bound callback must leave these values available for
	 * the next DHCP event, since BusyBox discards this callback's return code. */
	snprintf(old_ipaddr, sizeof(old_ipaddr), "%s",
		nvram_state.previous_address);
	snprintf(old_netmask, sizeof(old_netmask), "%s",
		nvram_state.previous_netmask);
	snprintf(old_gateway, sizeof(old_gateway), "%s",
		nvram_state.previous_gateway);
	snprintf(old_dns, sizeof(old_dns), "%s",
		nvram_state.previous_dns);
	snprintf(old_domain, sizeof(old_domain), "%s",
		nvram_state.previous_domain);
	snprintf(old_wins, sizeof(old_wins), "%s",
		nvram_state.previous_wins);
	snprintf(old_lease, sizeof(old_lease), "%s",
		nvram_state.previous_lease);

	ip_changed = strcmp(old_ipaddr, lease_ip) != 0;
	netmask_changed = strcmp(old_netmask, lease_netmask) != 0;
	gateway_changed = strcmp(old_gateway, gateway_buf) != 0;
	routes_changed =
		strcmp(nvram_state.previous_routes, lease_routes) != 0 ||
		strcmp(nvram_state.previous_routes_rfc, lease_routes_rfc) != 0 ||
		strcmp(nvram_state.previous_routes_ms, lease_routes_ms) != 0;
	status = lan_dhcp_route_transition_required(
		routes_changed, is_renew, &route_transition_required);
	if (status != 0)
		return status;
	address_changed = ip_changed || netmask_changed;
	is_changed = address_changed || gateway_changed ||
		strcmp(old_dns, lease_dns) != 0 ||
		strcmp(old_domain, lease_domain) != 0;
	gateway_reconcile_required =
		dhcp_lease_ipv4_gateway_is_valid(gateway_buf);
	status = lan_dhcp_bound_network_apply_required(
		is_changed, is_renew, gateway_reconcile_required,
		&network_apply_required);
	if (status != 0)
		return status;
	apply_address = address_changed || !is_renew;
	clear_address = ip_changed;
	apply_gateway = gateway_changed || !is_renew ||
		gateway_reconcile_required;
	lease_state[0].name = "lan_ipaddr_t";
	lease_state[0].value = lease_ip;
	lease_state[0].previous_value = old_ipaddr;
	lease_state[1].name = "lan_netmask_t";
	lease_state[1].value = lease_netmask;
	lease_state[1].previous_value = old_netmask;
	lease_state[2].name = "lan_gateway_t";
	lease_state[2].value = gateway_buf;
	lease_state[2].previous_value = old_gateway;
	lease_state[3].name = "lan_dns_t";
	lease_state[3].value = lease_dns;
	lease_state[3].previous_value = old_dns;
	lease_state[4].name = "lan_domain_t";
	lease_state[4].value = lease_domain;
	lease_state[4].previous_value = old_domain;
	lease_state[5].name = "lan_wins_t";
	lease_state[5].value = lease_wins;
	lease_state[5].previous_value = old_wins;
	lease_state[6].name = "lan_lease_t";
	lease_state[6].value = lease_text;
	lease_state[6].previous_value = old_lease;
	lease_state[7].name = "lanv_routes";
	lease_state[7].value = lease_routes;
	lease_state[7].previous_value = nvram_state.previous_routes;
	lease_state[8].name = "lanv_routes_rfc";
	lease_state[8].value = lease_routes_rfc;
	lease_state[8].previous_value = nvram_state.previous_routes_rfc;
	lease_state[9].name = "lanv_routes_ms";
	lease_state[9].value = lease_routes_ms;
	lease_state[9].previous_value = nvram_state.previous_routes_ms;
	/*
	 * A failed AP/router mode read must not suppress the periodic AP hosts
	 * refresh fallback on an otherwise unchanged RENEW. Treat unknown mode
	 * conservatively as AP; host publication is ancillary to the committed
	 * lease and its failure is handled by the existing retry path.
	 */
	hosts_retry_status = lan_dhcp_hosts_retry_pending();
	hosts_retry_fallback_value = NULL;
	errno = 0;
	hosts_fallback_status = nvram_get_checked(
		LAN_DHCP_HOSTS_RETRY_NVRAM_KEY, &hosts_retry_fallback_value);
	if (hosts_fallback_status < 0)
		hosts_fallback_status = -(errno > 0 ? errno : EIO);
	hosts_retry_pending = lan_dhcp_hosts_retry_required(
		hosts_retry_status, hosts_fallback_status,
		hosts_retry_fallback_value);
	if (hosts_retry_status < 0 || hosts_fallback_status < 0)
		logmessage("DHCP LAN Client",
			   "cannot inspect all hostname-file retry records (queue_status=%d; nvram_status=%d); conservatively retrying",
			   hosts_retry_status, hosts_fallback_status);

	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	refresh_mode_status = lan_dhcp_hosts_refresh_ap_mode_resolve(
		ap_mode_status, is_ap_mode, &refresh_as_ap);
	if (refresh_mode_status != 0)
		logmessage("DHCP LAN Client",
			   "cannot verify AP/router mode before LAN DHCP host refresh; treating as AP (status=%d)",
			   refresh_mode_status);
	refresh_hosts = lan_dhcp_hosts_refresh_required(
		is_changed, is_renew, refresh_as_ap, hosts_retry_pending);

	context.lan_ifname = lan_ifname;
	context.lan_gateway = gateway_buf;
	context.lan_domain = lease_domain;
	context.lan_dns = lease_dns;

	if (network_apply_required) {
		status = dhcp_lease_bound_apply(
			old_ipaddr, old_netmask, old_gateway,
			lease_ip, lease_netmask, gateway_buf,
			apply_address, clear_address, apply_gateway,
			&lan_dhcp_bound_ops, &context, &rollback_status);
		if (status != 0) {
			transaction_errno = dhcp_lease_status_errno(status, errno);
			logmessage("DHCP LAN Client",
			"bound/renew transaction failed on %s (status=%d); keeping previous lease",
			lan_ifname, status);
			if (rollback_status != 0)
				logmessage("DHCP LAN Client",
				"failed to roll back LAN DHCP bound transaction on %s (status=%d)",
				lan_ifname, rollback_status);
			errno = transaction_errno;
			return status;
		}
		network_transaction_applied = 1;
	}

	/* Remove the old non-default DHCP route inventory before publishing
	 * its replacement tuple; the LAN default route is managed separately. */
	if (route_transition_required) {
		errno = 0;
		route_cleanup_status = del_dhcp_routes_by_prefix_snapshot(
			"lanv_", lan_ifname, 0,
			&owned_route_snapshot, &owned_route_snapshot_count);
		if (route_cleanup_status != 0) {
			transaction_errno = dhcp_lease_status_errno(
				route_cleanup_status, errno);
			logmessage("DHCP LAN Client",
				   "cannot remove previous LAN DHCP route inventory on %s (status=%d); preserving old lease",
				   lan_ifname, route_cleanup_status);
			if (network_transaction_applied) {
				context.lan_gateway = old_gateway;
				context.lan_domain = old_domain;
				context.lan_dns = old_dns;
				network_rollback_status = dhcp_lease_bound_apply(
					lease_ip, lease_netmask, gateway_buf,
					old_ipaddr, old_netmask, old_gateway,
					apply_address, clear_address, apply_gateway,
					&lan_dhcp_bound_ops, &context,
					&network_rollback_cleanup_status);
				if (network_rollback_status != 0)
					logmessage("DHCP LAN Client",
						   "LAN network rollback after route cleanup error on %s (status=%d)",
						   lan_ifname, network_rollback_status);
				if (network_rollback_cleanup_status != 0)
					logmessage("DHCP LAN Client",
						   "LAN rollback cleanup after route cleanup error on %s (status=%d)",
						   lan_ifname, network_rollback_cleanup_status);
			}
			route_restore_status = restore_dhcp_routes_from_ownership_snapshot(
				owned_route_snapshot, owned_route_snapshot_count);
			free(owned_route_snapshot);
			owned_route_snapshot = NULL;
			owned_route_snapshot_count = 0;
			if (route_restore_status != 0)
				logmessage("DHCP LAN Client",
					   "failed to restore old LAN DHCP route inventory on %s (status=%d)",
					   lan_ifname, route_restore_status);
			errno = transaction_errno;
			return route_cleanup_status;
		}
	}

	/* Publish all ten lease fields atomically. On failure, restore the old
	 * route inventory from the pre-transition copy even if NVRAM rollback
	 * was incomplete and its live route tuple is now mixed. */
	status = lan_dhcp_nvram_state_publish(
		lease_state, sizeof(lease_state) / sizeof(lease_state[0]),
		&nvram_rollback_status);
	if (status != 0) {
		logmessage("DHCP LAN Client",
			   "cannot publish LAN DHCP lease state on %s (status=%d)",
			   lan_ifname, status);
		if (nvram_rollback_status != 0)
			logmessage("DHCP LAN Client",
				   "LAN DHCP NVRAM restoration incomplete on %s (status=%d)",
				   lan_ifname, nvram_rollback_status);
		if (network_transaction_applied) {
			context.lan_gateway = old_gateway;
			context.lan_domain = old_domain;
			context.lan_dns = old_dns;
			network_rollback_status = dhcp_lease_bound_apply(
				lease_ip, lease_netmask, gateway_buf,
				old_ipaddr, old_netmask, old_gateway,
				apply_address, clear_address, apply_gateway,
				&lan_dhcp_bound_ops, &context,
				&network_rollback_cleanup_status);
			if (network_rollback_status != 0)
				logmessage("DHCP LAN Client",
					   "LAN DHCP kernel/resolver rollback failed on %s (status=%d)",
					   lan_ifname, network_rollback_status);
			if (network_rollback_cleanup_status != 0)
				logmessage("DHCP LAN Client",
					   "LAN DHCP kernel/resolver rollback cleanup incomplete on %s (status=%d)",
					   lan_ifname, network_rollback_cleanup_status);
		}
		if (route_transition_required) {
			route_restore_status = restore_dhcp_routes_from_ownership_snapshot(
				owned_route_snapshot, owned_route_snapshot_count);
			free(owned_route_snapshot);
			owned_route_snapshot = NULL;
			owned_route_snapshot_count = 0;
			if (route_restore_status != 0)
				logmessage("DHCP LAN Client",
					   "failed to restore previous LAN DHCP routes from pre-transition snapshot on %s (status=%d, nvram_rollback_status=%d)",
					   lan_ifname, route_restore_status,
					   nvram_rollback_status);
		}
		return status;
	}

	free(owned_route_snapshot);
	owned_route_snapshot = NULL;
	owned_route_snapshot_count = 0;

	/* Reconcile the committed tuple on every BOUND/RENEW to retry partial adds. */
	route_setup_status = add_dhcp_routes_by_prefix("lanv_", lan_ifname, 0);
	if (route_setup_status != 0) {
		logmessage("DHCP LAN Client",
			   "LAN DHCP classless route installation incomplete on %s (status=%d); next renewal will retry",
			   lan_ifname, route_setup_status);
		/*
		 * The lease and its route manifest are already committed. Returning
		 * an error here makes BusyBox retain its old in-memory lease while
		 * the kernel and NVRAM use the new one. Keep the callback successful
		 * and continue independent notifications; every later BOUND/RENEW
		 * replays this idempotent route manifest to repair missing routes.
		 */
	}

	if (refresh_hosts)
		hosts_status = lan_dhcp_publish_hosts_and_schedule_retry();

	if (is_changed || routes_changed || !is_renew) {
		watchdog_status = notify_watchdog_time();
		if (watchdog_status != 0)
			logmessage("DHCP LAN Client",
				   "watchdog time notification after lease update failed on %s (status=%d)",
				   lan_ifname, watchdog_status);

		/* di wakeup after 2 secs */
		monitor_status = notify_run_detect_internet(2);
		if (monitor_status != 0)
			logmessage("DHCP LAN Client",
				   "Internet monitor notification after lease update failed on %s (status=%d)",
				   lan_ifname, monitor_status);

		logmessage("DHCP LAN Client",
			"%s, IP: %s/%s, GW: %s, lease time: %d",
			udhcpc_lan_state, lease_ip, lease_netmask, gateway_buf, lease_dur);
	}

	/*
	 * IAPP restart follows the committed LAN lease. Keep a private marker if
	 * the daemon restart fails, then retry it on a later unchanged renewal.
	 */
	iapp_retry_pending = lan_dhcp_iapp_restart_retry_pending();

	if (lan_dhcp_iapp_restart_required(
	    is_changed, routes_changed, is_renew, iapp_retry_pending)) {
		int iappd_wait_status, iappd_errno, iappd_status;
		int marker_status;

		errno = 0;
		iappd_wait_status = system("/usr/bin/iappd.sh restart");
		iappd_errno = errno;
		iappd_status = rc_service_system_command_status(
			iappd_wait_status, iappd_errno);
		marker_status =
			lan_dhcp_iapp_restart_retry_marker_update(iappd_status);

		if (iappd_status != 0) {
			if (marker_status != 0)
				logmessage("DHCP LAN Client",
					   "IAPP daemon restart after lease update failed on %s (status=%d, wait_status=%d, errno=%d); retry marker update partially failed (status=%d), one or more retry records may be unavailable",
					   lan_ifname, iappd_status, iappd_wait_status,
					   iappd_errno, marker_status);
			else
				logmessage("DHCP LAN Client",
					   "IAPP daemon restart after lease update failed on %s (status=%d, wait_status=%d, errno=%d); durable retry marker retained for the next DHCP event",
					   lan_ifname, iappd_status, iappd_wait_status,
					   iappd_errno);
			rc_service_lifecycle_restore_errno(iappd_status);
		} else if (marker_status != 0) {
			logmessage("DHCP LAN Client",
				   "IAPP daemon restarted on %s but stale retry marker cleanup failed (status=%d)",
				   lan_ifname, marker_status);
		}
	}

	/*
	 * A failed networkmap refresh is retained in PID 1's incomplete-action
	 * directory. Requeue it on every later BOUND/RENEW callback, including
	 * same-address renewals, until the daemon confirms a full-scan request.
	 */
	networkmap_retry_pending = lan_dhcp_networkmap_retry_pending();

	if (lan_dhcp_networkmap_request_required(
		address_changed, is_renew, networkmap_retry_pending)) {
		/*
		 * udhcpc invokes this callback in a short-lived rc applet process.
		 * Its copy of lan_interface_start_status is still EIO; only PID 1
		 * owns the successful start_lan() result. Always queue the refresh.
		 */
		networkmap_retry_status = notify_rc_status(RCN_RESTART_NETWORKMAP);
		{
			int notification_errno = errno > 0 ? errno : EIO;
			int marker_status = lan_dhcp_networkmap_retry_marker_update(
				networkmap_retry_status);

			if (networkmap_retry_status != 0) {
				if (marker_status != 0)
					logmessage("DHCP LAN Client",
						   "networkmap refresh notification failed on %s (errno=%d) and retry marker update partially failed (status=%d); one or more retry records may be unavailable",
						   lan_ifname, notification_errno, marker_status);
				else
					logmessage("DHCP LAN Client",
						   "networkmap refresh notification failed on %s (errno=%d); durable retry marker retained for the next DHCP event",
						   lan_ifname, notification_errno);
			} else if (marker_status != 0) {
				logmessage("DHCP LAN Client",
					   "networkmap refresh queued on %s but stale retry marker cleanup failed (status=%d)",
					   lan_ifname, marker_status);
			}
		}
	}

#if defined(APP_SMBD)
	/*
	 * Fastpath state is ancillary to an already committed lease. Retry it on
	 * every BOUND/RENEW callback, not only address changes, so a transient
	 * procfs write failure is repaired by the next periodic DHCP renewal.
	 */
	fastpath_status = config_smb_fastpath_status(1);
	if (fastpath_status != 0)
		logmessage("DHCP LAN Client",
			   "SMB fastpath update failed on %s; a later DHCP callback will retry (status=%d)",
			   lan_ifname, fastpath_status);
#endif

	return lan_dhcp_bound_callback_status(0, hosts_status);
}

static int 
udhcpc_lan_leasefail(char *lan_ifname)
{
	logmessage("DHCP LAN Client",
		   "no DHCP lease available on %s; udhcpc will retry acquisition",
		   lan_ifname);
	return 0;
}

static int 
udhcpc_lan_noack(char *lan_ifname)
{
	logmessage("DHCP LAN Client", "Received NAK for %s", lan_ifname);
	return 0;
}

int
udhcpc_lan_main(int argc, char **argv)
{
	int ret = 0;
	char *lan_ifname;

	if (argc<2 || !argv[1])
		return EINVAL;

	lan_ifname = safe_getenv("interface");
	if (!lan_ifname || !*lan_ifname)
		return EINVAL;
	if (!lan_dhcp_callback_interface_matches(lan_ifname, IFNAME_BR)) {
		logmessage(LOGNAME,
			   "refusing LAN DHCP callback for unexpected interface %s (expected %s)",
			   lan_ifname, IFNAME_BR);
		errno = EINVAL;
		return EINVAL;
	}

	snprintf(udhcpc_lan_state, sizeof(udhcpc_lan_state), "%s", argv[1]);

	umask(0000);

	if (!strcmp(argv[1], "deconfig"))
		ret = udhcpc_lan_deconfig(lan_ifname);
	else if (!strcmp(argv[1], "bound"))
		ret = udhcpc_lan_bound(lan_ifname, 0);
	else if (!strcmp(argv[1], "renew"))
		ret = udhcpc_lan_bound(lan_ifname, 1);
	else if (!strcmp(argv[1], "leasefail"))
		ret = udhcpc_lan_leasefail(lan_ifname);
	else if (!strcmp(argv[1], "nak"))
		ret = udhcpc_lan_noack(lan_ifname);

	return ret;
}

int
start_udhcpc_lan(char *lan_ifname)
{
	char *lan_hostname = get_our_hostname();
	int hostname_status = lan_udhcpc_hostname_status(
		lan_hostname, lan_hostname ? 0 : (errno > 0 ? errno : EIO),
		lan_hostname && is_valid_hostname(lan_hostname));
	char *dhcp_argv[] = {
		"/sbin/udhcpc",
		"-i", lan_ifname,
		"-s", SCRIPT_UDHCPC_LAN,
		"-p", "/var/run/udhcpc_lan.pid",
		"-t4",
		"-T4",
		"-d", /* Background after run (new patch for udhcpc) */
		"-H", lan_hostname,
		"-O121", /* Request RFC3442 classless static routes. */
		"-O249", /* Request Microsoft classless static routes. */
		"-O33",  /* Request legacy static routes when option 121 is absent. */
		NULL
	};

	if (hostname_status != 0) {
		logmessage(LOGNAME,
			   "refusing to start LAN DHCP client without a verified hostname (status=%d)",
			   hostname_status);
		errno = hostname_status;
		return hostname_status;
	}

	return udhcpc_start_and_verify(dhcp_argv, "/var/run/udhcpc_lan.pid",
				       lan_ifname, "DHCP LAN Client");
}

int
stop_udhcpc_lan(void)
{
	const char *pidfiles[] = { "/var/run/udhcpc_lan.pid", NULL };
	int signal_status;
	int signal_errno;
	int wait_status;
	int release_status;

	/*
	 * The LAN client is not started with -R. SIGTERM alone exits a BOUND
	 * client without running deconfig, so request release first. BusyBox
	 * keeps failed deconfig callbacks pending and retries them on SIGTERM.
	 */
	signal_status = signal_services_with_pidfiles_argv2(
		pidfiles, "udhcpc", IFNAME_BR, SIGUSR2);
	signal_errno = signal_status == 0 ? 0 : (errno > 0 ? errno : EIO);
	if (!udhcpc_stop_release_wait_required(signal_status)) {
		release_status = udhcpc_stop_release_status(
			signal_status, signal_errno, 0);
		if (release_status == 0)
			return 0; /* The interface-scoped client already exited. */
		logmessage(LOGNAME,
			   "refusing LAN DHCP stop: interface-scoped PID identity is unknown (errno=%d)",
			   signal_errno);
		rc_service_lifecycle_restore_errno(signal_errno);
		return -1;
	}

	wait_status = service_wait_microseconds(UDHCPC_STOP_DECONFIG_GRACE_US);
	if (wait_status != 0)
		wait_status = errno > 0 ? errno : EIO;
	release_status = udhcpc_stop_release_status(
		signal_status, signal_errno, wait_status);
	if (release_status != 0) {
		logmessage(LOGNAME, "refusing LAN DHCP stop: deconfig grace wait failed (status=%d)",
			   release_status);
		errno = release_status;
		return release_status;
	}

	/* Never SIGKILL udhcpc while its lease cleanup may be retrying. */
	return kill_services_with_pidfiles_argv2(
		NULL, pidfiles, "udhcpc", IFNAME_BR, 0, 30, 0);
}
