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
#include <fcntl.h>
#include <limits.h>
#include <syslog.h>
#include <ctype.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <net/if.h>
#include <signal.h>

#include "rc.h"
#include <nvram_linux.h>
#include <usb_modem_wan_policy.h>
#include "network_sysctl.h"
#include "network_sysctl_policy.h"
#include "service_start_status.h"
#include "wan_mtu_setup_policy.h"
#include "wan_route_flush_policy.h"
#include "apcli_wait_policy.h"
#include "service_wait_policy.h"
#include <process_inventory.h>
#include <process_pidfile.h>
#include "process_presence_start_policy.h"
#include "detached_daemon_start_policy.h"
#include "udhcpc_start_readiness.h"
#include "ppp_options_file.h"
#include "ppp_callback_link_policy.h"
#include "ppp_demand_address_policy.h"
#include "vpn_server_lifecycle_lock.h"
#include "iptv_proxy_lifecycle_lock.h"
#include "route_status_policy.h"
#include "wan_nvram_status_policy.h"
#include "ap_mode_read_policy.h"
#include "wan_ipv4_startup_snapshot_policy.h"
#include "wan_dns_static_snapshot_policy.h"
#include "wan_vlan_vid_policy.h"
#include "vlan_interface_policy.h"
#include "modem_wan_start_policy.h"
#include "detect_internet_notification_policy.h"
#include "dnsmasq_file.h"
#include "dnsmasq_lifecycle_lock.h"
#include "dnsmasq_domain_policy.h"
#include "wan_resolver_refresh_policy.h"
#include "wan_teardown_policy.h"
#include "wan_deferred_reconnect_policy.h"
#include "udhcpc_stop_policy.h"
#include "dhcp_lease_policy.h"
#include "dhcp_route_ownership.h"
#include "dhcp_wan_interface_policy.h"
#include "wan_ifname_policy.h"
#include "wan_ipv4_connectivity_policy.h"
#include "wan_ipv4_endpoint_policy.h"
#include "lan_kernel_name_policy.h"
#include "dhcp_wan_route_transition_policy.h"
#include "wan_viptv_static_policy.h"
#include "bridge_membership_policy.h"
#include "bridge_init_policy.h"
#include "bridge_ipv6_policy.h"
#include "switch.h"
#include "switch_status_policy.h"
#include "wan_src_phy_policy.h"
#include <gpioutils.h>

#define RC_WAN_LOGMESSAGE(...) \
	do { \
		int rc_wan_log_saved_errno = errno; \
		logmessage(__VA_ARGS__); \
		errno = rc_wan_log_saved_errno; \
	} while (0)


static int
stop_udhcpc_viptv_on_interface(const char *ifname);

static int
wan_viptv_callback_interface_status(const char *callback_ifname,
				    int required_mode);

static int
wan_interface_callback_status(const char *callback_ifname, int required_mode);

static int
wan_sethostname_status(const char *name, size_t length)
{
	if (sethostname(name, length) == 0)
		return 0;
	return errno ? errno : EIO;
}

static int
wan_setdomainname_status(const char *name, size_t length)
{
	if (setdomainname(name, length) == 0)
		return 0;
	return errno ? errno : EIO;
}

/* The daemonizing launcher can exit before its child publishes the PID file.
 * Require a separately observed RUNNING child before reporting WAN-up success. */
static enum process_presence
detect_wan_startup_presence(void *context, int *scan_error)
{
	struct process_identity identity;
	enum process_presence presence;
	int scan_errno;

	(void)context;
	errno = 0;
	presence = process_pidfile_read_identity("/var/run/detect_wan.pid",
						 "detect_wan", &identity);
	scan_errno = errno;
	if (presence == PROCESS_PRESENCE_UNKNOWN) {
		if (scan_error)
			*scan_error = scan_errno > 0 ? scan_errno : EIO;
		errno = scan_errno > 0 ? scan_errno : EIO;
	} else {
		if (scan_error)
			*scan_error = 0;
		errno = 0;
	}
	return presence;
}

/* Preserve the startup delay and bound repeated signal interruptions. */
static int
detect_wan_startup_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

/*
 * Process-name inventory can observe the daemon in the small interval after
 * daemonization but before its PID-file identity is published. Do not treat
 * that transient RUNNING snapshot as ready: every caller must confirm the
 * PID-file generation before reporting WAN-up success.
 */
static int
detect_wan_wait_for_ready(void)
{
	int scan_error = 0;
	enum process_presence presence;

	presence = detect_wan_startup_presence(NULL, &scan_error);
	if (presence == PROCESS_PRESENCE_RUNNING) {
		errno = 0;
		return 0;
	}
	if (presence == PROCESS_PRESENCE_UNKNOWN && scan_error != EAGAIN) {
		errno = scan_error > 0 ? scan_error : EIO;
		return errno;
	}
	return detached_daemon_start_postcondition_with_ops(
		0, detect_wan_startup_presence, detect_wan_startup_wait, NULL,
		PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS,
		PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS,
		PROCESS_PRESENCE_START_PROBE_ATTEMPTS);
}

static int
start_detect_wan_with_readiness(void)
{
	int launch_status, launch_errno, startup_status, startup_errno;

	errno = 0;
	launch_status = eval("detect_wan");
	launch_errno = errno;
	if (launch_status != 0) {
		/* A child wait status is not an errno; normalize before returning. */
		startup_errno = rc_service_eval_failure_errno(launch_status, launch_errno);
		startup_status = startup_errno;
	} else {
		startup_status = detect_wan_wait_for_ready();
		startup_errno = errno > 0 ? errno : EIO;
	}
	if (startup_status == 0) {
		errno = 0;
		return 0;
	}

	logmessage(LOGNAME,
		   "WAN gateway ARP checker failed startup postcondition (launch=%d, status=%d)",
		   launch_status, startup_status);
	errno = startup_errno;
	return startup_status;
}

/*
 * Idempotently restore the gateway ARP checker after firmware preparation.
 * A process-name RUNNING snapshot is not sufficient until its PID-file
 * identity is published and validated; UNKNOWN inventory must fail closed.
 */
int
start_detect_wan_if_absent(void)
{
	struct process_snapshot snapshot;
	enum process_presence presence;
	enum process_presence_start_action action;
	int scan_error, status = 0;

	presence = process_inventory_scan("detect_wan", &snapshot);
	scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	action = process_presence_start_action_for_state(presence);
	if (action == PROCESS_PRESENCE_START_NEW)
		status = start_detect_wan_with_readiness();
	else if (action == PROCESS_PRESENCE_START_NOTIFY)
		status = detect_wan_wait_for_ready();
	else
		status = process_presence_start_status_for_action(
			action, scan_error, 0);
	if (status != 0) {
		if (action == PROCESS_PRESENCE_START_ABORT)
			logmessage(LOGNAME,
				   "skipping gateway ARP checker start because process inventory is unknown (status=%d)",
				   status);
		else
			logmessage(LOGNAME,
				   "WAN gateway ARP checker startup incomplete (status=%d)",
				   status);
	}
	return status;
}

static const lan_kernel_name_ops_t wan_kernel_name_ops = {
	wan_sethostname_status,
	wan_setdomainname_status
};

char*
get_wan_unit_value(int unit, const char* param_name)
{
	char wanN_param[64];

	snprintf(wanN_param, sizeof(wanN_param), "wan%d_%s", unit, param_name);
	return nvram_safe_get(wanN_param);
}


static int
wan_nvram_checked_get_callback(void *context, const char *param_name,
				char **value)
{
	(void)context;
	return nvram_get_checked(param_name, value);
}


int
get_wan_unit_value_copy_status(int unit, const char *param_name,
			       char *destination, size_t destination_size)
{
	char wanN_param[64];
	int length;

	if (unit < 0 || !param_name || !param_name[0] ||
	    !destination || destination_size == 0)
		return EINVAL;
	length = snprintf(wanN_param, sizeof(wanN_param), "wan%d_%s",
			  unit, param_name);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(wanN_param))
		return ENAMETOOLONG;
	return rc_wan_nvram_copy_value(wan_nvram_checked_get_callback, NULL,
				       wanN_param, destination,
				       destination_size);
}


int
get_wan_unit_value_int_status(int unit, const char *param_name, int *value)
{
	char wanN_param[64];
	char *stored_value = NULL;
	int length, api_result, saved_errno;

	if (unit < 0 || !param_name || !param_name[0] || !value)
		return EINVAL;
	length = snprintf(wanN_param, sizeof(wanN_param), "wan%d_%s", unit,
			  param_name);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(wanN_param))
		return ENAMETOOLONG;

	errno = 0;
	api_result = nvram_get_checked(wanN_param, &stored_value);
	saved_errno = errno;
	return rc_wan_nvram_read_int_status(api_result, saved_errno,
					    stored_value, 0, value);
}

static int
get_nvram_int_checked_status(const char *param_name, int *value)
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


int
get_nvram_match_checked_status(const char *param_name,
			       const char *expected, int *matches)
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


int
get_wan_unit_value_int(int unit, const char* param_name)
{
	char wanN_param[64];

	snprintf(wanN_param, sizeof(wanN_param), "wan%d_%s", unit, param_name);
	return nvram_get_int(wanN_param);
}

int
set_wan_unit_value_status(int unit, const char *param_name, const char *value)
{
	char wanN_param[64];
	int path_len, api_result, saved_errno;

	if (unit < 0 || !param_name || !param_name[0] || !value)
		return EINVAL;

	path_len = snprintf(wanN_param, sizeof(wanN_param), "wan%d_%s", unit,
			    param_name);
	if (path_len < 0)
		return errno ? errno : EIO;
	if ((size_t)path_len >= sizeof(wanN_param))
		return ENAMETOOLONG;

	errno = 0;
	api_result = nvram_set_temp(wanN_param, value);
	saved_errno = errno;
	return rc_wan_nvram_write_status(api_result, saved_errno);
}


static int
get_wan_modem_is_ndis_status(int *is_ndis)
{
	int modem_type = 0;
	int status;

	if (!is_ndis)
		return EINVAL;
	status = get_nvram_int_checked_status("modem_type", &modem_type);
	return rc_wan_nvram_modem_is_ndis_status(status, modem_type, is_ndis);
}


static int
wan_nvram_int_temp_status(const char *param_name, int value)
{
	int api_result, saved_errno;

	if (!param_name || !param_name[0])
		return EINVAL;

	errno = 0;
	api_result = nvram_set_int_temp(param_name, value);
	saved_errno = errno;
	return rc_wan_nvram_write_status(api_result, saved_errno);
}

static int
wan_dhcp_retry_marker_write(void *opaque, unsigned int marker, int value)
{
	static const char *const suffixes[DHCP_WAN_RETRY_MARKER_COUNT] = {
		"err", "route_err", "mtu_err"
	};
	const char *prefix = (const char *)opaque;
	char param_name[32];
	int length, status;

	if (!prefix || !prefix[0] || marker >= DHCP_WAN_RETRY_MARKER_COUNT)
		return EINVAL;
	length = snprintf(param_name, sizeof(param_name), "%s%s",
			  prefix, suffixes[marker]);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(param_name))
		return ENAMETOOLONG;

	status = wan_nvram_int_temp_status(param_name, value);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot publish DHCP retry marker %s (status=%d)",
			   param_name, status);
		errno = status;
	}
	return status;
}


static int
wan_nvram_int_status(const char *param_name, int value)
{
	int api_result, saved_errno;

	if (!param_name || !param_name[0])
		return EINVAL;

	errno = 0;
	api_result = nvram_set_int(param_name, value);
	saved_errno = errno;
	return rc_wan_nvram_write_status(api_result, saved_errno);
}




int
set_wan_unit_value_int_status(int unit, const char *param_name, int value)
{
	char value_text[16];
	int length;

	if (!param_name || !param_name[0])
		return EINVAL;

	length = snprintf(value_text, sizeof(value_text), "%d", value);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(value_text))
		return EOVERFLOW;

	return set_wan_unit_value_status(unit, param_name, value_text);
}


static int
wan_nvram_transaction_get_callback(void *context, const char *param_name,
				   char **value)
{
	struct nvram_transaction *transaction =
		(struct nvram_transaction *)context;

	if (!transaction) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_get(transaction, param_name, value);
}


static int
wan_nvram_transaction_begin_callback(void *context)
{
	if (!context) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_begin((struct nvram_transaction *)context);
}


static int
wan_nvram_transaction_end_callback(void *context)
{
	if (!context) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_end((struct nvram_transaction *)context);
}

static int
wan_ipv4_startup_snapshot_read(int unit,
			       struct wan_ipv4_startup_snapshot *snapshot)
{
	struct nvram_transaction transaction;

	return wan_ipv4_startup_snapshot_read_with(
		unit, wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &transaction, snapshot);
}


/*
 * Copy each borrowed value before the next NVRAM transaction read can
 * invalidate it, and report transaction close failures to the caller.
 */
static int
wan_vlan_nvram_snapshot_begin(void *context)
{
	int api_result, saved_errno;

	errno = 0;
	api_result = wan_nvram_transaction_begin_callback(context);
	saved_errno = errno;
	return rc_wan_nvram_write_status(api_result, saved_errno);
}

static int
wan_vlan_nvram_snapshot_get(void *context, const char *name, char *value,
			    size_t value_size, int *present)
{
	char *stored_value = NULL;
	int api_result, saved_errno, status;

	if (!name || !name[0] || !value || value_size == 0 || !present)
		return EINVAL;
	value[0] = '\0';
	*present = 0;
	errno = 0;
	api_result = wan_nvram_transaction_get_callback(context, name,
							&stored_value);
	saved_errno = errno;
	status = rc_wan_nvram_read_status(api_result, saved_errno);
	if (status != 0)
		return status;
	if (api_result == 0)
		return 0;
	if (api_result != 1 || !stored_value)
		return EIO;
	status = rc_wan_nvram_copy_text(stored_value, value, value_size);
	if (status == 0)
		*present = 1;
	return status;
}

static int
wan_vlan_nvram_snapshot_end(void *context)
{
	int api_result, saved_errno;

	errno = 0;
	api_result = wan_nvram_transaction_end_callback(context);
	saved_errno = errno;
	return rc_wan_nvram_write_status(api_result, saved_errno);
}


static int
wan_nvram_transaction_set_callback(void *context, const char *param_name,
                                   const char *value, int is_temp)
{
	struct nvram_transaction *transaction =
		(struct nvram_transaction *)context;

	if (!transaction || !param_name || !param_name[0]) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_set(transaction, param_name, (char *)value,
				    is_temp);
}


static int
wan_dhcp_nvram_transaction_get_value(void *context, const char *param_name,
                                     const char **value)
{
	struct nvram_transaction *transaction =
		(struct nvram_transaction *)context;
	char *stored_value = NULL;
	int api_result, saved_errno;

	if (!transaction || !param_name || !param_name[0] || !value)
		return EINVAL;
	*value = NULL;
	errno = 0;
	api_result = nvram_transaction_get(transaction, param_name, &stored_value);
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


#define WAN_DHCP_RENEW_ROUTE_TEXT_SIZE 2049

struct wan_dhcp_renew_nvram_state {
	char lease_error[16];
	char route_error[16];
	char mtu_error[16];
	char netmask[INET_ADDRSTRLEN];
	char gateway[INET_ADDRSTRLEN];
	char ipaddr[INET_ADDRSTRLEN];
	char routes[WAN_DHCP_RENEW_ROUTE_TEXT_SIZE];
	char routes_ms[WAN_DHCP_RENEW_ROUTE_TEXT_SIZE];
	char routes_rfc[WAN_DHCP_RENEW_ROUTE_TEXT_SIZE];
	char mtu[16];
	char dns[256];
	char domain[256];
	char wins[256];
	char lease[16];
};

/*
 * A DHCP renewal can skip the bind path only when the complete previous
 * lease/retry tuple was read successfully. Hold one NVRAM transaction so
 * backend errors cannot masquerade as empty values or mix concurrent states.
 */
static int
wan_dhcp_renew_state_snapshot(const char *prefix, int include_lease_options,
			      struct wan_dhcp_renew_nvram_state *state)
{
	struct nvram_transaction transaction;
	struct rc_wan_nvram_snapshot_field fields[14];
	char keys[14][32];
	unsigned int count = 0;
	int length;

	if (!prefix || !prefix[0] || !state ||
	    (include_lease_options != 0 && include_lease_options != 1))
		return EINVAL;
	memset(state, 0, sizeof(*state));

#define WAN_DHCP_RENEW_ADD_FIELD(suffix, member) do { \
	length = snprintf(keys[count], sizeof(keys[count]), "%s%s", \
			  prefix, suffix); \
	if (length < 0) \
		return errno ? errno : EIO; \
	if ((size_t)length >= sizeof(keys[count])) \
		return ENAMETOOLONG; \
	fields[count].param_name = keys[count]; \
	fields[count].destination = state->member; \
	fields[count].destination_size = sizeof(state->member); \
	++count; \
} while (0)

	WAN_DHCP_RENEW_ADD_FIELD("err", lease_error);
	WAN_DHCP_RENEW_ADD_FIELD("route_err", route_error);
	WAN_DHCP_RENEW_ADD_FIELD("mtu_err", mtu_error);
	WAN_DHCP_RENEW_ADD_FIELD("netmask", netmask);
	WAN_DHCP_RENEW_ADD_FIELD("gateway", gateway);
	WAN_DHCP_RENEW_ADD_FIELD("ipaddr", ipaddr);
	WAN_DHCP_RENEW_ADD_FIELD("routes", routes);
	WAN_DHCP_RENEW_ADD_FIELD("routes_ms", routes_ms);
	WAN_DHCP_RENEW_ADD_FIELD("routes_rfc", routes_rfc);
	WAN_DHCP_RENEW_ADD_FIELD("mtu", mtu);
	if (include_lease_options) {
		WAN_DHCP_RENEW_ADD_FIELD("dns", dns);
		WAN_DHCP_RENEW_ADD_FIELD("domain", domain);
		WAN_DHCP_RENEW_ADD_FIELD("wins", wins);
		WAN_DHCP_RENEW_ADD_FIELD("lease", lease);
	}

#undef WAN_DHCP_RENEW_ADD_FIELD

	return rc_wan_nvram_copy_snapshot(
		fields, count, wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &transaction);
}


static int
wan_static_ipv4_snapshot(int unit,
			 const char *wan_addr_suffix,
			 const char *wan_mask_suffix,
			 const struct wan_ipv4_startup_snapshot *startup_snapshot,
			 char *wan_addr, size_t wan_addr_size,
			 char *wan_mask, size_t wan_mask_size,
			 char *lan_addr, size_t lan_addr_size,
			 char *lan_mask, size_t lan_mask_size,
			 int *man_mtu)
{
	struct nvram_transaction transaction;
	struct rc_wan_nvram_snapshot_field fields[8];
	char wan_addr_key[64], wan_mask_key[64];
	char wan_proto_key[64], wan_ifname_key[64];
	char wan_route_text[32];
	char wan_proto_text[WAN_IPV4_STARTUP_PROTO_SIZE];
	char wan_ifname_text[WAN_IPV4_STARTUP_IFNAME_SIZE];
	char man_mtu_key[64], man_mtu_text[16];
	unsigned int field_count = 7, i;
	int length, status;

	if (unit < 0 || !startup_snapshot ||
	    !startup_snapshot->proto[0] || !startup_snapshot->ifname[0] ||
	    (startup_snapshot->is_ap_mode != 0 && startup_snapshot->is_ap_mode != 1) ||
	    !wan_addr_suffix || !wan_addr_suffix[0] ||
	    !wan_mask_suffix || !wan_mask_suffix[0] ||
	    !wan_addr || !wan_addr_size || !wan_mask || !wan_mask_size ||
	    !lan_addr || !lan_addr_size || !lan_mask || !lan_mask_size)
		return EINVAL;

	wan_addr[0] = '\0';
	wan_mask[0] = '\0';
	lan_addr[0] = '\0';
	lan_mask[0] = '\0';
	if (man_mtu)
		*man_mtu = 0;

	length = snprintf(wan_addr_key, sizeof(wan_addr_key), "wan%d_%s",
			 unit, wan_addr_suffix);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(wan_addr_key))
		return ENAMETOOLONG;
	length = snprintf(wan_mask_key, sizeof(wan_mask_key), "wan%d_%s",
			 unit, wan_mask_suffix);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(wan_mask_key))
		return ENAMETOOLONG;
	length = snprintf(wan_proto_key, sizeof(wan_proto_key), "wan%d_proto", unit);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(wan_proto_key))
		return ENAMETOOLONG;
	length = snprintf(wan_ifname_key, sizeof(wan_ifname_key), "wan%d_ifname", unit);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(wan_ifname_key))
		return ENAMETOOLONG;

	fields[0].param_name = wan_addr_key;
	fields[0].destination = wan_addr;
	fields[0].destination_size = wan_addr_size;
	fields[1].param_name = wan_mask_key;
	fields[1].destination = wan_mask;
	fields[1].destination_size = wan_mask_size;
	fields[2].param_name = "lan_ipaddr";
	fields[2].destination = lan_addr;
	fields[2].destination_size = lan_addr_size;
	fields[3].param_name = "lan_netmask";
	fields[3].destination = lan_mask;
	fields[3].destination_size = lan_mask_size;
	fields[4].param_name = "wan_route_x";
	fields[4].destination = wan_route_text;
	fields[4].destination_size = sizeof(wan_route_text);
	fields[5].param_name = wan_proto_key;
	fields[5].destination = wan_proto_text;
	fields[5].destination_size = sizeof(wan_proto_text);
	fields[6].param_name = wan_ifname_key;
	fields[6].destination = wan_ifname_text;
	fields[6].destination_size = sizeof(wan_ifname_text);

	if (man_mtu) {
		length = snprintf(man_mtu_key, sizeof(man_mtu_key),
				 "wan%d_man_mtu", unit);
		if (length < 0)
			return errno ? errno : EIO;
		if ((size_t)length >= sizeof(man_mtu_key))
			return ENAMETOOLONG;
		fields[7].param_name = man_mtu_key;
		fields[7].destination = man_mtu_text;
		fields[7].destination_size = sizeof(man_mtu_text);
		field_count = 8;
	}

	status = rc_wan_nvram_copy_snapshot(
		fields, field_count, wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &transaction);
	if (status == 0)
		status = wan_ipv4_startup_identity_matches(
			startup_snapshot, wan_route_text, wan_proto_text, wan_ifname_text);
	if (status == 0 && man_mtu)
		status = rc_wan_nvram_parse_snapshot_int_field(
			fields, field_count, 7, man_mtu);
	if (status != 0) {
		for (i = 0; i < field_count; ++i)
			fields[i].destination[0] = '\0';
		if (man_mtu)
			*man_mtu = 0;
	}
	return status;
}

/*
 * WAN gateway, address and netmask must describe one NVRAM generation before
 * teardown can decide whether WAN-up owns an off-subnet gateway /32 route.
 */
static int
wan_unit_route_snapshot(int unit,
			char *gateway, size_t gateway_size,
			char *wan_addr, size_t wan_addr_size,
			char *wan_mask, size_t wan_mask_size)
{
	struct nvram_transaction transaction;
	struct rc_wan_nvram_snapshot_field fields[3];
	char gateway_key[64], address_key[64], netmask_key[64];
	int length;

	if (unit < 0 || !gateway || !gateway_size ||
	    !wan_addr || !wan_addr_size || !wan_mask || !wan_mask_size)
		return EINVAL;

	length = snprintf(gateway_key, sizeof(gateway_key),
			  "wan%d_gateway", unit);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(gateway_key))
		return ENAMETOOLONG;
	length = snprintf(address_key, sizeof(address_key),
			  "wan%d_ipaddr", unit);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(address_key))
		return ENAMETOOLONG;
	length = snprintf(netmask_key, sizeof(netmask_key),
			  "wan%d_netmask", unit);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(netmask_key))
		return ENAMETOOLONG;

	fields[0].param_name = gateway_key;
	fields[0].destination = gateway;
	fields[0].destination_size = gateway_size;
	fields[1].param_name = address_key;
	fields[1].destination = wan_addr;
	fields[1].destination_size = wan_addr_size;
	fields[2].param_name = netmask_key;
	fields[2].destination = wan_mask;
	fields[2].destination_size = wan_mask_size;

	return rc_wan_nvram_copy_snapshot(
		fields, 3, wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &transaction);
}


#define WAN_MAN_DNS_SNAPSHOT_MAX 512

#define WAN_MAN_ROUTE_PROTO_TEXT_SIZE 32
#define WAN_MAN_ROUTE_DNS_MODE_TEXT_SIZE 16

struct wan_man_gateway_route_snapshot {
	char gateway[16];
	char wan_addr[16];
	char wan_mask[16];
	char dns_servers[WAN_MAN_DNS_SNAPSHOT_MAX];
	char proto_text[WAN_MAN_ROUTE_PROTO_TEXT_SIZE];
	char modem_dev_text[32];
	char dns_mode_text[WAN_MAN_ROUTE_DNS_MODE_TEXT_SIZE];
	int proto_status;
	int modem_status;
	int dns_mode_status;
	int wan_proto;
	int is_modem_active;
	int is_man_dns_auto;
};

static int
wan_man_gateway_route_snapshot_read(
	int unit, struct wan_man_gateway_route_snapshot *snapshot)
{
	struct nvram_transaction transaction;
	char proto_name[32], modem_name[32], dns_mode_name[32];
	int length, status, api_result, saved_errno, end_status;
	int modem_devnum = 0, dns_mode = 0;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	if (unit < 0)
		return EINVAL;

	length = snprintf(proto_name, sizeof(proto_name), "wan%d_proto", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(proto_name))
		return ENAMETOOLONG;
	length = snprintf(dns_mode_name, sizeof(dns_mode_name),
			  "wan%d_dnsenable_x", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(dns_mode_name))
		return ENAMETOOLONG;
	status = usb_modem_wan_format_nvram_key(
		unit, modem_name, sizeof(modem_name));
	if (status != 0)
		return status;

	errno = 0;
	api_result = wan_nvram_transaction_begin_callback(&transaction);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		return status;

	/* Required MAN endpoint fields are an indivisible route snapshot. */
	status = rc_wan_nvram_copy_value(
		wan_nvram_transaction_get_callback, &transaction,
		"wanx_gateway", snapshot->gateway, sizeof(snapshot->gateway));
	if (status == 0)
		status = rc_wan_nvram_copy_value(
			wan_nvram_transaction_get_callback, &transaction,
			"wanx_ipaddr", snapshot->wan_addr,
			sizeof(snapshot->wan_addr));
	if (status == 0)
		status = rc_wan_nvram_copy_value(
			wan_nvram_transaction_get_callback, &transaction,
			"wanx_netmask", snapshot->wan_mask,
			sizeof(snapshot->wan_mask));
	if (status == 0)
		status = rc_wan_nvram_copy_value(
			wan_nvram_transaction_get_callback, &transaction,
			"wanx_dns", snapshot->dns_servers,
			sizeof(snapshot->dns_servers));

	/* Optional DNS-route settings are read even when one optional key fails. */
	if (status == 0) {
		snapshot->proto_status = rc_wan_nvram_copy_value(
			wan_nvram_transaction_get_callback, &transaction,
			proto_name, snapshot->proto_text,
			sizeof(snapshot->proto_text));
		snapshot->modem_status = rc_wan_nvram_copy_value(
			wan_nvram_transaction_get_callback, &transaction,
			modem_name, snapshot->modem_dev_text,
			sizeof(snapshot->modem_dev_text));
		snapshot->dns_mode_status = rc_wan_nvram_copy_value(
			wan_nvram_transaction_get_callback, &transaction,
			dns_mode_name, snapshot->dns_mode_text,
			sizeof(snapshot->dns_mode_text));
	}

	errno = 0;
	api_result = wan_nvram_transaction_end_callback(&transaction);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;
	if (status != 0) {
		wan_teardown_invalidate_man_gateway_snapshot(
			snapshot->gateway, snapshot->wan_addr,
			snapshot->wan_mask, snapshot->dns_servers);
		return status;
	}

	if (snapshot->proto_status == 0)
		snapshot->proto_status = wan_ipv4_startup_protocol_parse(
			snapshot->proto_text, IPV4_WAN_PROTO_PPPOE,
			IPV4_WAN_PROTO_PPTP, IPV4_WAN_PROTO_L2TP,
			IPV4_WAN_PROTO_IPOE_DHCP, IPV4_WAN_PROTO_IPOE_STATIC,
			&snapshot->wan_proto);
	if (snapshot->modem_status == 0)
		snapshot->modem_status = usb_modem_wan_parse_devnum_status(
			1, 0, snapshot->modem_dev_text, &modem_devnum);
	if (snapshot->dns_mode_status == 0)
		snapshot->dns_mode_status = rc_wan_nvram_parse_int_value(
			snapshot->dns_mode_text, &dns_mode);

	status = wan_teardown_man_dns_route_options_resolve(
		snapshot->proto_status, snapshot->wan_proto,
		snapshot->modem_status, modem_devnum != 0,
		snapshot->dns_mode_status, dns_mode,
		&snapshot->wan_proto, &snapshot->is_modem_active,
		&snapshot->is_man_dns_auto);
	return status;
}



int
set_wan_unit_error_status(int unit, int error)
{
	int status;

	status = set_wan_unit_value_int_status(unit, "err", error);
	if (status != 0)
		logmessage(LOGNAME,
			   "cannot publish WAN error state for unit %d (value=%d, status=%d)",
			   unit, error, status);
	return status;
}


static int
set_wan_unit_param_status(int unit, const char *param_name)
{
	struct nvram_transaction transaction;
	char wan_param[64], wanN_param[64], *source_value = NULL;
	int path_len, read_result, api_result, saved_errno;
	int status = 0, end_status;

	if (unit < 0 || !param_name || !param_name[0])
		return EINVAL;

	path_len = snprintf(wan_param, sizeof(wan_param), "wan_%s", param_name);
	if (path_len < 0)
		return errno ? errno : EIO;
	if ((size_t)path_len >= sizeof(wan_param))
		return ENAMETOOLONG;

	path_len = snprintf(wanN_param, sizeof(wanN_param), "wan%d_%s",
			    unit, param_name);
	if (path_len < 0)
		return errno ? errno : EIO;
	if ((size_t)path_len >= sizeof(wanN_param))
		return ENAMETOOLONG;

	/* Read the shared setting and publish the WAN-unit copy under one lock. */
	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0)
		return errno ? errno : EIO;

	errno = 0;
	read_result = nvram_transaction_get(&transaction, wan_param, &source_value);
	saved_errno = errno;
	status = rc_wan_nvram_read_status(read_result, saved_errno);
	if (status == 0 && read_result == 1 && !source_value)
		status = EIO;

	if (status == 0) {
		errno = 0;
		api_result = nvram_transaction_set(
			&transaction, wanN_param,
			(read_result == 1) ? source_value : "", 1);
		saved_errno = errno;
		status = rc_wan_nvram_write_status(api_result, saved_errno);
	}

	errno = 0;
	if (nvram_transaction_end(&transaction) != 0) {
		end_status = errno ? errno : EIO;
		if (status == 0)
			status = end_status;
	}

	return status;
}

static int
set_wan_unit_param_status_callback(void *context, const char *param_name)
{
	int *unit = (int *)context;

	if (!unit)
		return EINVAL;
	return set_wan_unit_param_status(*unit, param_name);
}

void
set_wan_unit_value(int unit, const char* param_name, const char* value)
{
	int status;

	status = set_wan_unit_value_status(unit, param_name, value);
	if (status != 0)
		logmessage(LOGNAME,
			   "cannot publish WAN unit value %s for unit %d (status=%d)",
			   param_name ? param_name : "(null)", unit, status);
}

void
set_wan_unit_value_int(int unit, const char* param_name, int value)
{
	int status;

	status = set_wan_unit_value_int_status(unit, param_name, value);
	if (status != 0)
		logmessage(LOGNAME,
			   "cannot publish WAN unit integer %s for unit %d (status=%d)",
			   param_name ? param_name : "(null)", unit, status);
}

void
set_wan_unit_param(int unit, const char* param_name)
{
	int status;

	status = set_wan_unit_param_status(unit, param_name);
	if (status != 0)
		logmessage(LOGNAME,
			   "cannot copy WAN unit parameter %s for unit %d (status=%d)",
			   param_name ? param_name : "(null)", unit, status);
}


static int
set_wan_unit_value_status_callback(void *context, const char *param_name,
				   const char *value)
{
	int *unit = (int *)context;

	if (!unit)
		return EINVAL;
	return set_wan_unit_value_status(*unit, param_name, value);
}

static void
control_wan_led_isp_state(int is_wan_up, int is_modem_unit)
{
	int front_led_wan = 0;
	int nvram_status = get_nvram_int_checked_status("front_led_wan",
							 &front_led_wan);

	if (nvram_status != 0) {
		logmessage(LOGNAME,
			   "cannot read WAN LED selector; leaving WAN LED unchanged (status=%d)",
			   nvram_status);
		return;
	}

	if (front_led_wan == 2) {
		int has_link = 0;
		int is_wisp_active = 0, wisp_has_link = 0, wisp_status = 0;

		if (is_wan_up) {
			has_link = 1;
			wisp_status = get_wan_wisp_active_status(
				&is_wisp_active, &wisp_has_link);
			if (wisp_status != 0)
				has_link = 0;
			else if (is_wisp_active)
				has_link = wisp_has_link;
			else if (!is_modem_unit)
				has_link = get_wan_ether_link_cached();
		}
		LED_CONTROL(LED_WAN, (is_wan_up && has_link) ? LED_ON : LED_OFF);
	} else if (front_led_wan == 3) {
		if (!is_wan_up)
			LED_CONTROL(LED_WAN, LED_OFF);
	}
}

static int
set_nvram_value_status(const char *name, const char *value)
{
	int api_result, saved_errno;

	if (!name || !name[0] || !value)
		return EINVAL;
	errno = 0;
	api_result = nvram_set_temp(name, value);
	saved_errno = errno;
	return rc_wan_nvram_write_status(api_result, saved_errno);
}

static int
wan_deferred_reconnect_publish_nvram(void *context, const char *name,
                                     long value)
{
	char value_text[16];
	int length;

	(void)context;
	if (!name || !name[0] || value < 0)
		return EINVAL;
	if (value > INT_MAX)
		return EOVERFLOW;

	length = snprintf(value_text, sizeof(value_text), "%ld", value);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(value_text))
		return EOVERFLOW;

	return set_nvram_value_status(name, value_text);
}


static int
clear_deferred_wan_reconnect_status(void)
{
	return wan_deferred_reconnect_clear(
		wan_deferred_reconnect_publish_nvram, NULL);
}


static int
schedule_deferred_wan_reconnect_status(long now, long delay)
{
	return wan_deferred_reconnect_schedule(
		now, delay, wan_deferred_reconnect_publish_nvram, NULL);
}


static int
set_nvram_persistent_value_status(const char *name, const char *value)
{
	int api_result, saved_errno;

	if (!name || !name[0] || !value)
		return EINVAL;
	errno = 0;
	api_result = nvram_set(name, value);
	saved_errno = errno;
	return rc_wan_nvram_write_status(api_result, saved_errno);
}

static int
set_nvram_named_value_status(void *context, const char *name)
{
	const char *value = (const char *)context;

	if (!value)
		return EINVAL;
	return set_nvram_value_status(name, value);
}


static int
set_nvram_snapshot_value_status(void *context, const char *param_name,
				const char *value)
{
	int api_result, saved_errno;

	(void)context;
	errno = 0;
	api_result = nvram_set_temp(param_name, value);
	saved_errno = errno;
	return rc_wan_nvram_write_status(api_result, saved_errno);
}


static int
clear_wan_state_status(void)
{
	static const struct rc_wan_nvram_value stats_clear_values[] = {
		{ "uptime", "0" }, { "dltime", "0" },
		{ "bytes_rx", "0" }, { "bytes_tx", "0" }
	};
	static const struct rc_wan_nvram_value retry_clear_values[] = {
		{ "err", "0" }, { "route_err", "0" }, { "mtu_err", "0" }
	};
	static const struct rc_wan_nvram_value vpn_runtime_clear_values[] = {
		{ "l2tp_wan_t", "0" }, { "vpnc_dns_t", "" },
		{ "vpnc_dom_t", "" }
	};
	int unit = 0, stats_status, runtime_status, retry_status;

	/* Statistics are best-effort; do not let a counter block link teardown. */
	stats_status = rc_wan_nvram_set_all_values(
		stats_clear_values,
		(unsigned int)(sizeof(stats_clear_values) / sizeof(stats_clear_values[0])),
		set_wan_unit_value_status_callback, &unit);
	if (stats_status != 0)
		logmessage(LOGNAME,
			   "WAN statistics snapshot clear incomplete (status=%d)",
			   stats_status);

	/* These control DNS and the shared L2TP client/server lifecycle. */
	runtime_status = rc_wan_nvram_set_all_values(
		vpn_runtime_clear_values,
		(unsigned int)(sizeof(vpn_runtime_clear_values) / sizeof(vpn_runtime_clear_values[0])),
		set_nvram_snapshot_value_status, NULL);
	if (runtime_status != 0)
		logmessage(LOGNAME,
			   "WAN/VPN runtime state clear incomplete (status=%d)",
			   runtime_status);

	/*
	 * Retry markers are control state, not optional statistics. Attempt every
	 * dimension, but refuse to report a completed WAN teardown if any marker
	 * could not be cleared; a stale marker would replay an obsolete lease.
	 */
	retry_status = rc_wan_nvram_set_all_values(
		retry_clear_values,
		(unsigned int)(sizeof(retry_clear_values) / sizeof(retry_clear_values[0])),
		set_wan_unit_value_status_callback, &unit);
	if (retry_status != 0)
		logmessage(LOGNAME,
			   "WAN DHCP retry-marker clear incomplete (status=%d)",
			   retry_status);

	return runtime_status != 0 ? runtime_status : retry_status;
}

static int
reset_man_vars_status(void)
{
	static const char *const empty_params[] = {
		"wanx_ipaddr", "wanx_netmask", "wanx_gateway", "wanx_dns",
		"wanx_lease", "wanx_domain", "wanx_mtu", "wanx_routes",
		"wanx_routes_ms", "wanx_routes_rfc",
		"manv_ipaddr", "manv_netmask", "manv_gateway", "manv_mtu",
		"manv_routes", "manv_routes_ms", "manv_routes_rfc"
	};
	static const char *const zero_params[] = {
		"wanx_err", "wanx_route_err", "wanx_mtu_err",
		"manv_err", "manv_route_err", "manv_mtu_err"
	};
	int empty_status, zero_status;

	/*
	 * These are independent cleanup groups. Attempt the error-marker reset
	 * even if clearing a route snapshot field fails, then return the first
	 * error so WAN activation remains blocked.
	 */
	empty_status = rc_wan_nvram_set_all_params(
		empty_params, (unsigned int)(sizeof(empty_params) / sizeof(empty_params[0])),
		set_nvram_named_value_status, "");
	zero_status = rc_wan_nvram_set_all_params(
		zero_params, (unsigned int)(sizeof(zero_params) / sizeof(zero_params[0])),
		set_nvram_named_value_status, "0");

	return empty_status != 0 ? empty_status : zero_status;
}

void
reset_man_vars(void)
{
	int status = reset_man_vars_status();

	if (status != 0)
		logmessage(LOGNAME,
			   "MAN/virtual IPTV route snapshot clear incomplete (status=%d)",
			   status);
}

/*
 * Read the manual WAN endpoint as one checked NVRAM generation. These values
 * control the address assigned to the PPTP/L2TP/PPPoE underlay; a backend or
 * transaction-close error must not silently turn a configured endpoint into
 * four empty defaults.
 */
int
get_wan_unit_proto_checked_status(int unit, int *wan_proto)
{
	char proto_text[32];
	int status;

	if (!wan_proto)
		return EINVAL;
	status = get_wan_unit_value_copy_status(
		unit, "proto", proto_text, sizeof(proto_text));
	if (status != 0)
		return status;

	return wan_ipv4_startup_protocol_parse(
		proto_text, IPV4_WAN_PROTO_PPPOE, IPV4_WAN_PROTO_PPTP,
		IPV4_WAN_PROTO_L2TP, IPV4_WAN_PROTO_IPOE_DHCP,
		IPV4_WAN_PROTO_IPOE_STATIC, wan_proto);
}

/*
 * is_ifunit_man() has a boolean ABI. On protocol read errors, classify the
 * unit conservatively as manual PPP so DHCP cleanup cannot tear down an
 * underlay whose protocol is temporarily unreadable.
 */
static int
get_wan_unit_proto_for_manual_check(int unit)
{
	int wan_proto, status;

	status = get_wan_unit_proto_checked_status(unit, &wan_proto);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot classify WAN unit %d protocol (status=%d); preserving manual underlay",
			   unit, status);
		return -1;
	}
	return wan_proto;
}



static int
wan_hardware_address_copy_status(char *hardware_address,
				 size_t hardware_address_size)
{
	char *custom_mac = NULL;
	char formatted_mac[18];
	char factory_mac[64];
	int api_result, saved_errno, status;

	if (!hardware_address || hardware_address_size == 0)
		return EINVAL;
	hardware_address[0] = '\0';

	errno = 0;
	api_result = wan_nvram_checked_get_callback(
		NULL, "wan_hwaddr_x", &custom_mac);
	saved_errno = errno;
	status = rc_wan_nvram_read_status(api_result, saved_errno);
	if (status != 0)
		return status;
	if (api_result == 1) {
		if (!custom_mac)
			return EIO;
		status = rc_wan_nvram_format_mac_override(
			custom_mac, formatted_mac, sizeof(formatted_mac));
		if (status != 0)
			return status;
		if (formatted_mac[0] != '\0')
			return rc_wan_nvram_copy_text(
				formatted_mac, hardware_address,
				hardware_address_size);
	}

	/* Missing/invalid/zero/broadcast override retains il1macaddr fallback. */
	status = rc_wan_nvram_copy_value(
		wan_nvram_checked_get_callback, NULL, "il1macaddr",
		factory_mac, sizeof(factory_mac));
	if (status != 0)
		return status;
	return rc_wan_nvram_copy_text(
		factory_mac, hardware_address, hardware_address_size);
}


static int
wan_manual_endpoint_snapshot(char *wan_addr, size_t wan_addr_size,
			     char *wan_mask, size_t wan_mask_size,
			     char *wan_gateway, size_t wan_gateway_size,
			     char *wan_mtu, size_t wan_mtu_size)
{
	struct nvram_transaction transaction;
	struct rc_wan_nvram_snapshot_field fields[4];

	if (!wan_addr || !wan_addr_size || !wan_mask || !wan_mask_size ||
	    !wan_gateway || !wan_gateway_size || !wan_mtu || !wan_mtu_size)
		return EINVAL;

	fields[0].param_name = "wan_ipaddr";
	fields[0].destination = wan_addr;
	fields[0].destination_size = wan_addr_size;
	fields[1].param_name = "wan_netmask";
	fields[1].destination = wan_mask;
	fields[1].destination_size = wan_mask_size;
	fields[2].param_name = "wan_gateway";
	fields[2].destination = wan_gateway;
	fields[2].destination_size = wan_gateway_size;
	fields[3].param_name = "wan_mtu";
	fields[3].destination = wan_mtu;
	fields[3].destination_size = wan_mtu_size;

	return rc_wan_nvram_copy_snapshot(
		fields, 4, wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &transaction);
}


static int wan_vars_reset_status;

/*
 * Stage the mode, EAP identity and shared password as one coherent WAN-unit
 * tuple. Per-key transactions cannot prevent startup from combining members
 * copied from different UI configuration generations.
 */
static int
set_wan_unit_credential_params_status(int unit, const char *const *params,
                                unsigned int count)
{
	struct nvram_transaction transaction;
	struct rc_wan_nvram_param_stage fields[3];
	char source_names[3][64], target_names[3][64];
	char source_values[3][2048], previous_values[3][2048];
	unsigned int i;
	int length, status;

	if (unit < 0 || !params || count == 0 || count > 3)
		return EINVAL;
	memset(fields, 0, sizeof(fields));
	memset(source_values, 0, sizeof(source_values));
	memset(previous_values, 0, sizeof(previous_values));

	for (i = 0; i < count; ++i) {
		if (!params[i] || !params[i][0])
			return EINVAL;
		length = snprintf(source_names[i], sizeof(source_names[i]),
				  "wan_%s", params[i]);
		if (length < 0)
			return errno ? errno : EIO;
		if ((size_t)length >= sizeof(source_names[i]))
			return ENAMETOOLONG;
		length = snprintf(target_names[i], sizeof(target_names[i]),
				  "wan%d_%s", unit, params[i]);
		if (length < 0)
			return errno ? errno : EIO;
		if ((size_t)length >= sizeof(target_names[i]))
			return ENAMETOOLONG;

		fields[i].source_name = source_names[i];
		fields[i].target_name = target_names[i];
		fields[i].source_value = source_values[i];
		fields[i].source_value_size = sizeof(source_values[i]);
		fields[i].previous_value = previous_values[i];
		fields[i].previous_value_size = sizeof(previous_values[i]);
	}

	status = rc_wan_nvram_stage_param_group(
		fields, count, wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_set_callback,
		wan_nvram_transaction_end_callback, &transaction);
	return status;
}


static int
reset_wan_vars_status(void)
{
	int unit, wan_proto, proto_status;
	int wan_clear_status, man_reset_status;
	int manual_endpoint_enabled = 0, manual_pppoe_enabled = 0;
	char mac_buf[24];
	char man_addr[INET_ADDRSTRLEN] = "0.0.0.0";
	char man_mask[INET_ADDRSTRLEN] = "0.0.0.0";
	char man_gate[INET_ADDRSTRLEN] = "0.0.0.0";
	char man_mtu[16] = "";
	const char *wan_hwaddr;
	const char *reset_failure_context = NULL;
	static const char *const dhcp_ppp_params[] = {
		"dnsenable_x", "vci", "hostname"
	};
	static const char *const auth_params[] = {
		"auth_mode", "auth_user", "auth_pass"
	};
	static const char *const static_ipoe_params[] = {
		"ipaddr", "netmask", "gateway", "mtu"
	};
	static const char *const ppp_credential_params[] = {
		"pppoe_username", "pppoe_passwd"
	};
	static const char *const ppp_option_params[] = {
		"pppoe_txonly_x", "pppoe_service", "pppoe_ac", "pppoe_man",
		"pppoe_mtu", "pppoe_mru", "pptp_mtu", "pptp_mru",
		"l2tp_mtu", "l2tp_mru", "ppp_peer", "ppp_auth", "ppp_mppe",
		"ppp_lcp", "ppp_alcp", "ppp_pppd"
	};
	static const struct rc_wan_nvram_value runtime_clear_values[] = {
		{ "dns", "" }, { "wins", "" }, { "lease", "" },
		{ "domain", "" }, { "routes", "" }, { "routes_ms", "" },
		{ "routes_rfc", "" }, { "err", "0" },
		{ "route_err", "0" }, { "mtu_err", "0" }
	};
	static const struct rc_wan_nvram_value nonstatic_address_clear_values[] = {
		{ "ipaddr", "0.0.0.0" }, { "netmask", "0.0.0.0" },
		{ "gateway", "0.0.0.0" }, { "mtu", "" }
	};


	wan_vars_reset_status = 0;
	unit = 0;

	/*
	 * Clear both independent runtime-state groups before deciding whether the
	 * reset can proceed. A failed WAN0 write must not leave old MAN/virtual
	 * IPTV route snapshots or DHCP retry markers behind.
	 */
	wan_clear_status = clear_wan_state_status();
	man_reset_status = reset_man_vars_status();
	if (wan_clear_status != 0) {
		proto_status = wan_clear_status;
		reset_failure_context = "WAN/VPN runtime state";
		goto reset_failed;
	}
	if (man_reset_status != 0) {
		proto_status = man_reset_status;
		reset_failure_context = "MAN/virtual IPTV route snapshot";
		goto reset_failed;
	}

	/*
	 * get_wan_proto() reads wanN_proto, so a failed copy from wan_proto
	 * must not leave a previous protocol selected for this WAN restart.
	 */
	proto_status = set_wan_unit_param_status(unit, "proto");
	if (proto_status != 0) {
		wan_vars_reset_status = proto_status;
		errno = proto_status;
		logmessage(LOGNAME,
			   "cannot stage configured WAN protocol before reset (status=%d)",
			   proto_status);
		return proto_status;
	}
	proto_status = rc_wan_nvram_set_required_params(
		dhcp_ppp_params,
		(unsigned int)(sizeof(dhcp_ppp_params) / sizeof(dhcp_ppp_params[0])),
		set_wan_unit_param_status_callback, &unit);
	if (proto_status != 0) {
		reset_failure_context = "WAN DHCP/DNS client options";
		goto reset_failed;
	}

	proto_status = set_wan_unit_credential_params_status(
		unit, auth_params,
		(unsigned int)(sizeof(auth_params) / sizeof(auth_params[0])));
	if (proto_status != 0) {
		reset_failure_context = "WAN authentication mode and credentials";
		goto reset_failed;
	}


	proto_status = rc_wan_nvram_set_required_values(
		runtime_clear_values,
		(unsigned int)(sizeof(runtime_clear_values) / sizeof(runtime_clear_values[0])),
		set_wan_unit_value_status_callback, &unit);
	if (proto_status != 0) {
		reset_failure_context = "WAN runtime DNS and route snapshot";
		goto reset_failed;
	}


	proto_status = get_wan_unit_proto_checked_status(unit, &wan_proto);
	if (proto_status != 0) {
		reset_failure_context = "WAN protocol snapshot";
		goto reset_failed;
	}

	if (wan_proto == IPV4_WAN_PROTO_IPOE_STATIC) {
		proto_status = rc_wan_nvram_set_required_params(
			static_ipoe_params,
			(unsigned int)(sizeof(static_ipoe_params) /
				       sizeof(static_ipoe_params[0])),
			set_wan_unit_param_status_callback, &unit);
		if (proto_status != 0) {
			reset_failure_context = "static IPoE address settings";
			goto reset_failed;
		}
	} else {

		proto_status = rc_wan_nvram_set_required_values(
			nonstatic_address_clear_values,
			(unsigned int)(sizeof(nonstatic_address_clear_values) /
				       sizeof(nonstatic_address_clear_values[0])),
			set_wan_unit_value_status_callback, &unit);
		if (proto_status != 0) {
			reset_failure_context = "non-static WAN address snapshot";
			goto reset_failed;
		}

	}



	proto_status = get_nvram_match_checked_status(
		"x_DHCPClient", "0", &manual_endpoint_enabled);
	if (proto_status != 0) {
		reset_failure_context = "manual WAN address-mode selector";
		goto reset_failed;
	}
	if (manual_endpoint_enabled) {
		if (wan_proto == IPV4_WAN_PROTO_PPPOE) {
			proto_status = get_nvram_match_checked_status(
				"wan_pppoe_man", "1", &manual_pppoe_enabled);
			if (proto_status != 0) {
				reset_failure_context = "manual PPPoE selector";
				goto reset_failed;
			}
			manual_endpoint_enabled = manual_pppoe_enabled;
		} else if (wan_proto != IPV4_WAN_PROTO_PPTP &&
			   wan_proto != IPV4_WAN_PROTO_L2TP) {
			manual_endpoint_enabled = 0;
		}
	}
	if (manual_endpoint_enabled) {
		proto_status = wan_manual_endpoint_snapshot(
			man_addr, sizeof(man_addr), man_mask, sizeof(man_mask),
			man_gate, sizeof(man_gate), man_mtu, sizeof(man_mtu));
		if (proto_status != 0) {
			reset_failure_context = "manual WAN endpoint snapshot";
			goto reset_failed;
		}
	}

	proto_status = set_wan_unit_value_status(unit, "man_ipaddr", man_addr);
	if (proto_status == 0)
		proto_status = set_wan_unit_value_status(unit, "man_netmask", man_mask);
	if (proto_status == 0)
		proto_status = set_wan_unit_value_status(unit, "man_gateway", man_gate);
	if (proto_status == 0)
		proto_status = set_wan_unit_value_status(unit, "man_mtu", man_mtu);
	if (proto_status != 0) {
		reset_failure_context = "manual WAN endpoint settings";
		goto reset_failed;
	}

	if (wan_proto == IPV4_WAN_PROTO_PPPOE ||
	    wan_proto == IPV4_WAN_PROTO_PPTP ||
	    wan_proto == IPV4_WAN_PROTO_L2TP) {
		int manual_address_valid =
			dhcp_wan_manual_endpoint_tuple_is_valid(man_addr, man_mask);
		int manual_netmask_valid = dhcp_lease_netmask_is_valid(man_mask);

		proto_status = set_nvram_value_status(
			"wanx_ipaddr", manual_address_valid ? man_addr : "0.0.0.0");
		if (proto_status == 0 && manual_address_valid &&
		    manual_netmask_valid)
			proto_status = set_nvram_value_status("wanx_netmask", man_mask);
		if (proto_status == 0 && manual_address_valid &&
		    manual_netmask_valid &&
		    dhcp_lease_ipv4_gateway_is_valid(man_gate))
			proto_status = set_nvram_value_status("wanx_gateway", man_gate);
		if (proto_status != 0) {
			reset_failure_context = "global MAN route endpoint snapshot";
			goto reset_failed;
		}
		
		proto_status = set_wan_unit_credential_params_status(
			unit, ppp_credential_params,
			(unsigned int)(sizeof(ppp_credential_params) /
				       sizeof(ppp_credential_params[0])));
		if (proto_status != 0) {
			reset_failure_context = "PPP authentication credentials";
			goto reset_failed;
		}

		if (wan_proto == IPV4_WAN_PROTO_PPPOE)
			proto_status = set_wan_unit_param_status(unit, "pppoe_idletime");
		else
			proto_status = set_wan_unit_value_status(
				unit, "pppoe_idletime", "0");
		if (proto_status != 0) {
			reset_failure_context = "PPP idle-time setting";
			goto reset_failed;
		}

		proto_status = rc_wan_nvram_set_required_params(
			ppp_option_params,
			(unsigned int)(sizeof(ppp_option_params) /
				       sizeof(ppp_option_params[0])),
			set_wan_unit_param_status_callback, &unit);
		if (proto_status != 0) {
			reset_failure_context = "PPP peer and negotiation options";
			goto reset_failed;
		}
	}

	proto_status = wan_hardware_address_copy_status(
		mac_buf, sizeof(mac_buf));
	if (proto_status != 0) {
		reset_failure_context = "WAN hardware address configuration";
		goto reset_failed;
	}
	wan_hwaddr = mac_buf;
	proto_status = set_nvram_persistent_value_status("wan_hwaddr", wan_hwaddr);
	if (proto_status == 0)
		proto_status = set_wan_unit_value_status(unit, "hwaddr", wan_hwaddr);
	if (proto_status != 0) {
		reset_failure_context = "WAN interface hardware address";
		goto reset_failed;
	}

#if defined (USE_IPV6)
	proto_status = reset_wan6_vars_status();
	if (proto_status != 0) {
		reset_failure_context = "IPv6 WAN runtime snapshot";
		goto reset_failed;
	}
#endif
	return 0;

reset_failed:
	wan_vars_reset_status = proto_status;
	errno = proto_status;
	logmessage(LOGNAME,
		   "cannot stage %s before WAN activation (status=%d)",
		   reset_failure_context ? reset_failure_context : "required WAN settings",
		   proto_status);
	return proto_status;
}

void
reset_wan_vars(void)
{
	(void)reset_wan_vars_status();
}

/*
 * PID 1 must observe the result of the legacy void reset entry point without
 * exporting the internal reset implementation or changing its public ABI.
 */
int
get_wan_vars_reset_status(void)
{
	return wan_vars_reset_status;
}

int
get_vlan_vid_wan(void)
{
	struct nvram_transaction transaction;
	struct wan_vlan_nvram_snapshot snapshot;
	int vlan_vid, status;

	status = wan_vlan_nvram_snapshot_read(
		wan_vlan_nvram_snapshot_begin, wan_vlan_nvram_snapshot_get,
		wan_vlan_nvram_snapshot_end, &transaction, 0, &snapshot);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read WAN VLAN selector/VID snapshot for Hardware NAT (status=%d)",
			   status);
		errno = status;
		return wan_vlan_vid_policy_read_failure_result(status);
	}

	vlan_vid = snapshot.vlan_filter_enabled ? snapshot.vlan_vid_cpu : 0;
	if (!is_vlan_vid_valid(vlan_vid)) {
		vlan_vid = phy_vlan_pvid_wan_get();
		if (vlan_vid < 0)
			return vlan_vid;
		if (!is_vlan_vid_valid(vlan_vid))
			return -EINVAL;
	}

	return vlan_vid;
}

static int
get_wan_bridge_mode_status(int *bridge_mode)
{
	int configured_mode = 0;
	int status;

	if (!bridge_mode)
		return EINVAL;
	status = get_nvram_int_checked_status("wan_stb_x", &configured_mode);
	return rc_wan_nvram_int_range_status(status, configured_mode, 0, 7,
					     SWAPI_WAN_BRIDGE_DISABLE,
					     bridge_mode);
}

int
get_wan_bridge_mode(void)
{
	int bridge_mode = SWAPI_WAN_BRIDGE_DISABLE;
	int status;

	status = get_wan_bridge_mode_status(&bridge_mode);
	if (status != 0) {
		errno = status;
		return SWAPI_WAN_BRIDGE_DISABLE;
	}
	return bridge_mode;
}

static int
get_wan_bridge_iso_mode_status(int *bwan_isolation)
{
	int configured_isolation = 0;
	int status;

	if (!bwan_isolation)
		return EINVAL;
	status = get_nvram_int_checked_status("wan_stb_iso",
					     &configured_isolation);
	return rc_wan_nvram_int_range_status(status, configured_isolation,
					     0, 2,
					     SWAPI_WAN_BWAN_ISOLATION_NONE,
					     bwan_isolation);
}

int
get_wan_bridge_iso_mode(int bridge_mode)
{
	int bwan_isolation = SWAPI_WAN_BWAN_ISOLATION_NONE;
	int status;

	if (bridge_mode == SWAPI_WAN_BRIDGE_DISABLE)
		return SWAPI_WAN_BWAN_ISOLATION_NONE;
	status = get_wan_bridge_iso_mode_status(&bwan_isolation);
	if (status != 0) {
		errno = status;
		return SWAPI_WAN_BWAN_ISOLATION_NONE;
	}
	return bwan_isolation;
}

struct soft_bridge_wan_ownership {
	char bridge_name[16];
	char wan_ifname[24];
	char bwan_ifname[24];
	int bridge_created;
	int bridge_existed;
	int bridge_was_up;
	int bwan_vlan_created;
	int bwan_vlan_existed;
	int bwan_vlan_was_up;
	int wan_port_attach_attempted;
	int wan_port_added;
	int wan_port_detached_safe;
	int bwan_port_attach_attempted;
	int bwan_port_added;
	int bwan_port_detached_safe;
	int ipv6_state_snapshot_valid;
	int ipv6_members_disable_attempted;
	int ipv6_bridge_disable_attempted;
	int ipv6_wan_iface_removed;
	int ipv6_bwan_iface_removed;
	int ipv6_disable_state[3];
};

struct soft_bridge_other_entry {
	char port_ifname[24];
	int port_vlan_created;
	int port_vlan_existed;
	int port_vlan_was_up;
	struct soft_bridge_wan_ownership bridge;
};

#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)

#define BRPREFIX_WAN	"brwan"

#if defined (USE_IPV6)
static int
bridge_ipv6_read_disable_state(const char *ifname, int *disable_ipv6)
{
	char path[128], buffer[16], *end;
	int path_length, fd, status = 0;
	ssize_t bytes_read;
	unsigned int read_eintr_retries = 0;
	long value;

	if (!ifname || !ifname[0] || !disable_ipv6 ||
	    strlen(ifname) >= IFNAMSIZ || strchr(ifname, '/') ||
	    strcmp(ifname, ".") == 0 || strcmp(ifname, "..") == 0) {
		errno = EINVAL;
		return EINVAL;
	}
	path_length = snprintf(path, sizeof(path),
			       "/proc/sys/net/ipv6/conf/%s/disable_ipv6",
			       ifname);
	if (path_length < 0) {
		errno = EIO;
		return EIO;
	}
	if (path_length >= (int)sizeof(path)) {
		errno = ENAMETOOLONG;
		return ENAMETOOLONG;
	}

	fd = open(path, O_RDONLY);
	if (fd < 0)
		return errno > 0 ? errno : EIO;

	do {
		errno = 0;
		bytes_read = read(fd, buffer, sizeof(buffer) - 1);
	} while (bytes_read < 0 &&
		 bridge_ipv6_read_retry_eintr(errno, &read_eintr_retries));
	if (bytes_read < 0)
		status = errno > 0 ? errno : EIO;
	else if (bytes_read == 0 ||
		 bytes_read >= (ssize_t)(sizeof(buffer) - 1))
		status = EIO;
	if (close(fd) != 0 && status == 0)
		status = errno > 0 ? errno : EIO;
	if (status != 0) {
		errno = status;
		return status;
	}

	buffer[bytes_read] = '\0';
	errno = 0;
	value = strtol(buffer, &end, 10);
	if (errno != 0 || end == buffer || value < 0 || value > 1) {
		status = EINVAL;
	} else {
		while (*end && isspace((unsigned char)*end))
			++end;
		if (*end)
			status = EINVAL;
	}
	if (status != 0) {
		errno = status;
		return status;
	}

	*disable_ipv6 = (int)value;
	errno = 0;
	return 0;
}
#endif

#if defined (USE_IPV6)
static int
restore_soft_bridge_wan_ipv6_state(
    struct soft_bridge_wan_ownership *ownership, unsigned int restore_mask)
{
    const char *ifname;
    int previous_state, ret, first_status = 0;
    unsigned int i, bit;

    if (!ownership)
        return EINVAL;

    for (i = 0; i < 3; i++) {
        bit = 1u << i;
        if (!(restore_mask & bit))
            continue;

        if (i == 0) {
            ifname = ownership->wan_ifname;
            previous_state = ownership->ipv6_disable_state[0];
        } else if (i == 1) {
            ifname = ownership->bwan_ifname;
            previous_state = ownership->ipv6_disable_state[1];
        } else {
            ifname = ownership->bridge_name;
            previous_state = ownership->ipv6_disable_state[2];
        }

        ret = bridge_ipv6_restore_disable_state(
            &ifname, 1, &previous_state, control_if_ipv6);
        if (ret != 0) {
            if (first_status == 0)
                first_status = ret;
            logmessage(LOGNAME,
                       "WAN bridge %s rollback could not restore IPv6 state on %s (status=%d)",
                       ownership->bridge_name, ifname, ret);
        }
    }

    return first_status;
}
#endif

static int
config_soft_bridge_lan(int switch_bridge_mode)
{
	struct nvram_transaction transaction;
	struct wan_vlan_nvram_snapshot snapshot;
	char lan_ifname[24];
	const char *wired_ifname;
	const char *lan_hwaddr;
	int igmp_snoop, wired_m2u;
	int ret, saved_errno, cleanup_ret;
#if defined (USE_IPV6)
	const char *ipv6_ifnames[1];
	int ipv6_disable_state[1] = { 0 };
	int ipv6_state_snapshot_valid = 0;
	int ipv6_disable_attempted = 0;
	int ipv6_vlan_removed = 0;
#endif
	int bridge_mode, bridge_enabled, vlan_flags, vlan_exists, vlan_was_up;
	int vlan_created = 0;
	int physical_detached = 0, vlan_attached = 0;
	int vlan_detached = 0, physical_attached = 0;
	int vlan_attach_attempted = 0;
	int vlan_attach_ambiguous = 0, physical_attach_ambiguous = 0;
	int vlan_state_safe = 1, physical_state_safe = 1;
	int vlan_detached_safe = 0;

	ret = wan_vlan_nvram_snapshot_read(
		wan_vlan_nvram_snapshot_begin, wan_vlan_nvram_snapshot_get,
		wan_vlan_nvram_snapshot_end, &transaction,
		WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE, &snapshot);
	if (ret != 0) {
		logmessage(LOGNAME,
			   "cannot read LAN bridge configuration snapshot before topology changes (status=%d)",
			   ret);
		errno = ret;
		return ret;
	}
	ret = rc_wan_nvram_int_range_status(
		0, snapshot.wan_bridge_mode, 0, 7, SWAPI_WAN_BRIDGE_DISABLE,
		&bridge_mode);
	if (ret != 0) {
		logmessage(LOGNAME,
			   "invalid WAN bridge mode in LAN topology snapshot (status=%d)",
			   ret);
		errno = ret;
		return ret;
	}
	ret = wan_vlan_bridge_mode_match_status(switch_bridge_mode, bridge_mode);
	if (ret != 0) {
		logmessage(LOGNAME,
			   "WAN bridge selector changed between switch VLAN and LAN bridge snapshots (status=%d)",
			   ret);
		errno = ret;
		return ret;
	}
	igmp_snoop = snapshot.ether_igmp;
	wired_m2u = snapshot.ether_m2u;
	bridge_enabled = bridge_mode != SWAPI_WAN_BRIDGE_DISABLE;
	lan_hwaddr = bridge_enabled ? snapshot.lan_hwaddr : "";
	snprintf(lan_ifname, sizeof(lan_ifname), "%s.%d", IFNAME_MAC, 1);
#if defined (USE_IPV6)
	ipv6_ifnames[0] = lan_ifname;
#endif

	/*
	 * Snapshot the VLAN before changing it.  The tracked creator publishes
	 * ownership only after its full setup succeeds; a reused VLAN must retain
	 * its original administrative state when the bridge transaction rolls
	 * back.
	 */
	vlan_flags = get_interface_flags(lan_ifname);
	ret = vlan_interface_probe_result(vlan_flags, errno, &vlan_exists);
	if (ret != 0) {
		logmessage(LOGNAME,
			   "cannot inspect LAN bridge VLAN interface %s (status=%d)",
			   lan_ifname, ret);
		errno = ret;
		return ret;
	}
	vlan_was_up = vlan_exists && ((vlan_flags & IFF_UP) != 0);

	if (bridge_enabled) {
		ret = create_vlan_iface_tracked(IFNAME_MAC, 1, -1, -1,
						lan_hwaddr, 1, &vlan_created);
		if (ret != 0)
			goto rollback;
#if defined (USE_IPV6)
		ret = bridge_ipv6_snapshot_disable_state(
			ipv6_ifnames, 1, bridge_ipv6_read_disable_state,
			ipv6_disable_state);
		if (ret != 0) {
			logmessage(LOGNAME,
				   "LAN bridge cannot snapshot IPv6 state on %s (status=%d)",
				   lan_ifname, ret);
			errno = ret;
			goto rollback;
		}
		ipv6_state_snapshot_valid = 1;
		/* A failed write may still have changed the kernel sysctl. */
		ipv6_disable_attempted = 1;
		ret = bridge_ipv6_disable_interfaces(ipv6_ifnames, 1, control_if_ipv6);
		if (ret != 0) {
			logmessage(LOGNAME,
				   "LAN bridge failed to disable IPv6 on %s (status=%d)",
				   lan_ifname, ret);
			goto rollback;
		}
#endif
		ret = br_add_del_if_tracked(IFNAME_BR, IFNAME_MAC, 0,
					    &physical_detached);
		if (ret != 0)
			goto rollback;
		vlan_attach_attempted = 1;
		ret = br_add_del_if_tracked(IFNAME_BR, lan_ifname, 1,
					    &vlan_attached);
		if (ret != 0) {
			vlan_attach_ambiguous = 1;
			goto rollback;
		}
		wired_ifname = lan_ifname;
	} else {
		if (vlan_exists) {
			ret = br_add_del_if_tracked(IFNAME_BR, lan_ifname, 0,
						    &vlan_detached);
			if (ret != 0)
				goto rollback;
		}
		ret = br_add_del_if_tracked(IFNAME_BR, IFNAME_MAC, 1,
					    &physical_attached);
		if (ret != 0) {
			physical_attach_ambiguous = 1;
			goto rollback;
		}
		wired_ifname = IFNAME_MAC;
	}

	ret = brport_set_m2u(wired_ifname,
			     (igmp_snoop && wired_m2u == 1) ? 1 : 0);
	if (ret != 0)
		goto rollback;

	/* Delete the old VLAN only after the replacement port is fully ready. */
	if (!bridge_enabled && vlan_exists) {
		ret = remove_vlan_iface(lan_ifname);
		if (ret != 0)
			goto rollback;
	}

	return 0;

rollback:
	saved_errno = errno;
	if (bridge_enabled) {
		/*
		 * Undo only a VLAN membership created by this call.  A successful
		 * idempotent add (changed_out == 0) belongs to the pre-existing
		 * topology and must not be detached or deleted here.
		 */
		if (vlan_attached) {
			cleanup_ret = br_add_del_if(IFNAME_BR, lan_ifname, 0);
			if (cleanup_ret == 0)
				vlan_detached_safe = 1;
			else {
				vlan_state_safe = 0;
				logmessage(LOGNAME, "LAN bridge rollback could not detach %s (status=%d)",
					   lan_ifname, cleanup_ret);
			}
		} else if (!vlan_attach_attempted) {
			vlan_detached_safe = 1;
		}

		if (vlan_attach_ambiguous)
			vlan_state_safe = 0;

		/* Restore the physical port only after the new VLAN port is safe. */
		if (physical_detached && vlan_state_safe) {
			cleanup_ret = br_add_del_if(IFNAME_BR, IFNAME_MAC, 1);
			if (cleanup_ret != 0)
				logmessage(LOGNAME, "LAN bridge rollback could not restore %s (status=%d)",
					   IFNAME_MAC, cleanup_ret);
		}

		if (bridge_rollback_can_remove_created_vlan(vlan_created,
							    vlan_detached_safe)) {
			cleanup_ret = remove_vlan_iface(lan_ifname);
			if (cleanup_ret != 0)
				logmessage(LOGNAME, "LAN bridge rollback could not remove new VLAN %s (status=%d)",
					   lan_ifname, cleanup_ret);
			else {
#if defined (USE_IPV6)
				ipv6_vlan_removed = 1;
#endif
			}
		} else if (bridge_rollback_can_restore_interface(vlan_exists,
								 vlan_state_safe)) {
			cleanup_ret = vlan_was_up ?
				ifconfig(lan_ifname, IFUP, "0.0.0.0", NULL) :
				ifconfig(lan_ifname, 0, NULL, NULL);
			if (cleanup_ret != 0)
				logmessage(LOGNAME, "LAN bridge rollback could not restore VLAN %s state (status=%d)",
					   lan_ifname, cleanup_ret);
		}
#if defined (USE_IPV6)
		/*
		 * Restore the original sysctl after membership rollback. If the
		 * VLAN is still ambiguously attached, keep IPv6 disabled rather
		 * than re-enable it on an unverified bridge member.
		 */
		if (ipv6_disable_attempted && ipv6_state_snapshot_valid &&
		    !ipv6_vlan_removed) {
			if (vlan_state_safe) {
				cleanup_ret = bridge_ipv6_restore_disable_state(
					ipv6_ifnames, 1, ipv6_disable_state,
					control_if_ipv6);
				if (cleanup_ret != 0)
					logmessage(LOGNAME,
						   "LAN bridge rollback could not restore IPv6 disable state on %s (status=%d)",
						   lan_ifname, cleanup_ret);
			} else {
				logmessage(LOGNAME,
					   "LAN bridge rollback keeps IPv6 disabled on %s because VLAN membership is not verified",
					   lan_ifname);
			}
		}
#endif
	} else {
		/*
		 * On the reverse transition, remove only the physical membership
		 * introduced here before restoring the detached VLAN membership.
		 */
		if (physical_attached) {
			cleanup_ret = br_add_del_if(IFNAME_BR, IFNAME_MAC, 0);
			if (cleanup_ret != 0) {
				physical_state_safe = 0;
				logmessage(LOGNAME, "LAN bridge rollback could not detach %s (status=%d)",
					   IFNAME_MAC, cleanup_ret);
			}
		}
		if (physical_attach_ambiguous)
			physical_state_safe = 0;

		if (vlan_detached && physical_state_safe) {
			cleanup_ret = br_add_del_if(IFNAME_BR, lan_ifname, 1);
			if (cleanup_ret != 0) {
				vlan_state_safe = 0;
				logmessage(LOGNAME, "LAN bridge rollback could not restore %s membership (status=%d)",
					   lan_ifname, cleanup_ret);
			}
		}
		if (vlan_exists && physical_state_safe && vlan_state_safe) {
			cleanup_ret = vlan_was_up ?
				ifconfig(lan_ifname, IFUP, "0.0.0.0", NULL) :
				ifconfig(lan_ifname, 0, NULL, NULL);
			if (cleanup_ret != 0)
				logmessage(LOGNAME, "LAN bridge rollback could not restore VLAN %s state (status=%d)",
					   lan_ifname, cleanup_ret);
		}
	}

	logmessage(LOGNAME, "LAN bridge transition failed (status=%d); rollback attempted",
		   ret);
	errno = saved_errno;
	return ret;
}

static int
disassembly_bridges_wan(void)
{
	int i, ret, status = 0, first_errno = 0;
	int bridge_ifindex, lookup_errno, lookup_status;
	char br_ifname[16];

	/* disassembly all wan bridges brwan5..brwan0 */
	for (i = 5; i >= 0; i--) {
		snprintf(br_ifname, sizeof(br_ifname), "%s%d", BRPREFIX_WAN, i);
		errno = 0;
		bridge_ifindex = get_interface_index(br_ifname);
		lookup_errno = errno;
		lookup_status = wan_teardown_bridge_lookup_status(bridge_ifindex,
							  lookup_errno);
		if (lookup_status == 0)
			continue;
		if (lookup_status < 0) {
			first_errno = wan_teardown_first_error_errno(
				first_errno, -1, lookup_errno);
			status = wan_teardown_status_update(status, -1);
			logmessage(LOGNAME, "WAN bridge %s interface-index lookup failed (errno=%d)",
				   br_ifname, lookup_errno);
			continue;
		}

		errno = 0;
		ret = ifconfig(br_ifname, 0, NULL, NULL);
		if (ret != 0)
			first_errno = wan_teardown_first_error_errno(
				first_errno, ret, errno);
		status = wan_teardown_status_update(status, ret);
		if (ret != 0)
			logmessage(LOGNAME, "WAN bridge %s shutdown failed (status=%d)",
				   br_ifname, ret);

		errno = 0;
		ret = br_del_all_ifs(br_ifname, 1, 1);
		if (ret != 0)
			first_errno = wan_teardown_first_error_errno(
				first_errno, ret, errno);
		status = wan_teardown_status_update(status, ret);
		if (ret != 0) {
			logmessage(LOGNAME, "WAN bridge %s port teardown incomplete (status=%d)",
				   br_ifname, ret);
			continue;
		}

		errno = 0;
		ret = br_add_del_bridge(br_ifname, 0);
		if (ret != 0)
			first_errno = wan_teardown_first_error_errno(
				first_errno, ret, errno);
		status = wan_teardown_status_update(status, ret);
		if (ret != 0)
			logmessage(LOGNAME, "WAN bridge %s removal failed (status=%d)",
				   br_ifname, ret);
	}

	if (status != 0 && first_errno > 0)
		rc_service_lifecycle_restore_errno(first_errno);
	return status;
}



static int
config_soft_bridge_wan_internal(int br_id, int vid, int prio, const char *wan_ifname,
				const char *wan_hwaddr,
				int isolation_override_valid, int isolation_override,
				struct soft_bridge_wan_ownership *ownership_out)
{
	struct soft_bridge_wan_ownership local_ownership;
	struct soft_bridge_wan_ownership *ownership =
		ownership_out ? ownership_out : &local_ownership;
	char br_ifname[16], bwan_ifname[24];
	int ret, saved_errno, cleanup_ret, bridge_empty;
#if defined (USE_IPV6)
	const char *ipv6_ifnames[3];
	const char *bridge_ipv6_ifnames[1];
	int ipv6_count, ipv6_restore_status;
	unsigned int ipv6_restore_mask;
#endif
	int bridge_flags, bridge_created = 0, bridge_was_up = 0;
	int bridge_remove_safe = 1;
	int vlan_flags = -1, vlan_exists = 0, vlan_was_up = 0;
	int vlan_created = 0, vlan_remove_safe = 1, vlan_restore_safe = 1;
	int wan_attach_attempted = 0, wan_port_added = 0;
	int bwan_attach_attempted = 0, bwan_port_added = 0;
	int bwan_isolation = SWAPI_WAN_BWAN_ISOLATION_NONE;
	int isolate_mode;

	if (isolation_override_valid != 0 && isolation_override_valid != 1)
		return EINVAL;
	if (br_id < 2) {
		if (isolation_override_valid)
			ret = rc_wan_nvram_int_range_status(
				0, isolation_override, 0, 2,
				SWAPI_WAN_BWAN_ISOLATION_NONE, &bwan_isolation);
		else
			ret = get_wan_bridge_iso_mode_status(&bwan_isolation);
		if (ret != 0) {
			logmessage(LOGNAME,
				   "cannot read WAN bridge isolation mode before topology changes (status=%d)",
				   ret);
			errno = ret;
			return ret;
		}
	}

	memset(ownership, 0, sizeof(*ownership));
	ownership->wan_port_detached_safe = 1;
	ownership->bwan_port_detached_safe = 1;
	bwan_ifname[0] = '\0';
	snprintf(br_ifname, sizeof(br_ifname), "%s%d", BRPREFIX_WAN, br_id);
	snprintf(ownership->bridge_name, sizeof(ownership->bridge_name), "%s", br_ifname);
	snprintf(ownership->wan_ifname, sizeof(ownership->wan_ifname), "%s", wan_ifname);
	bridge_flags = get_interface_flags(br_ifname);
	if (bridge_flags < 0) {
		if (errno != ENODEV && errno != ENXIO)
			return -1;
		ret = br_add_del_bridge(br_ifname, 1);
		if (ret != 0)
			return ret;
		bridge_created = 1;
		ownership->bridge_created = 1;
	} else {
		ownership->bridge_existed = 1;
		bridge_was_up = (bridge_flags & IFF_UP) != 0;
		ownership->bridge_was_up = bridge_was_up;
		ret = ifconfig(br_ifname, 0, NULL, NULL);
		if (ret != 0)
			goto rollback;
	}

	if (bridge_created) {
		ret = br_set_stp(br_ifname, 0);
		if (ret != 0)
			goto rollback;
		ret = br_set_fd(br_ifname, 2);
		if (ret != 0)
			goto rollback;
		ret = br_set_param_int(br_ifname, "multicast_snooping", 0);
		if (ret != 0)
			goto rollback;
	}
	ret = set_interface_hwaddr(br_ifname, wan_hwaddr);
	if (ret != 0)
		goto rollback;
	ret = set_interface_mtu(br_ifname, 1500);
	if (ret != 0)
		goto rollback;

	snprintf(bwan_ifname, sizeof(bwan_ifname), "%s.%d", IFNAME_MAC, vid);
	vlan_flags = get_interface_flags(bwan_ifname);
	if (vlan_flags < 0 && errno != ENODEV && errno != ENXIO) {
		ret = -1;
		goto rollback;
	}
	vlan_exists = vlan_flags >= 0;
	vlan_was_up = vlan_exists && ((vlan_flags & IFF_UP) != 0);
	ownership->bwan_vlan_existed = vlan_exists;
	ownership->bwan_vlan_was_up = vlan_was_up;
	snprintf(ownership->bwan_ifname, sizeof(ownership->bwan_ifname), "%s", bwan_ifname);
	ret = create_vlan_iface_tracked(IFNAME_MAC, vid, prio, -1,
					wan_hwaddr, 1, &vlan_created);
	ownership->bwan_vlan_created = vlan_created;
	if (ret != 0)
		goto rollback;

#if defined (USE_IPV6)
	ipv6_ifnames[0] = wan_ifname;
	ipv6_ifnames[1] = bwan_ifname;
	ipv6_ifnames[2] = br_ifname;
	ipv6_count = br_id >= 2 ? 3 : 2;
	ret = bridge_ipv6_snapshot_disable_state(
		ipv6_ifnames, (size_t)ipv6_count, bridge_ipv6_read_disable_state,
		ownership->ipv6_disable_state);
	if (ret != 0) {
		logmessage(LOGNAME,
			   "WAN bridge %s cannot snapshot IPv6 member state (status=%d)",
			   br_ifname, ret);
		goto rollback;
	}
	ownership->ipv6_state_snapshot_valid = 1;
	/* A failed control write may still have partially changed the sysctl. */
	ownership->ipv6_members_disable_attempted = 1;
	ret = bridge_ipv6_disable_interfaces(ipv6_ifnames, 2, control_if_ipv6);
	if (ret != 0) {
		logmessage(LOGNAME,
			   "WAN bridge %s failed to disable IPv6 on member interfaces (status=%d)",
			   br_ifname, ret);
		goto rollback;
	}
#endif
	wan_attach_attempted = 1;
	ownership->wan_port_attach_attempted = 1;
	ownership->wan_port_detached_safe = 0;
	ret = br_add_del_if_tracked(br_ifname, wan_ifname, 1, &wan_port_added);
	ownership->wan_port_added = wan_port_added;
	if (ret != 0)
		goto rollback;
	bwan_attach_attempted = 1;
	ownership->bwan_port_attach_attempted = 1;
	ownership->bwan_port_detached_safe = 0;
	ret = br_add_del_if_tracked(br_ifname, bwan_ifname, 1, &bwan_port_added);
	ownership->bwan_port_added = bwan_port_added;
	if (ret != 0)
		goto rollback;
	if (br_id < 2) {
		/*
		 * isolate_mode belongs to the bridge port and survives an idempotent
		 * reconfiguration. Always apply the desired value so disabling
		 * WAN/IPTV isolation also clears a value left by the previous mode.
		 */
		isolate_mode = bridge_port_isolation_mode_value(
			bwan_isolation, SWAPI_WAN_BWAN_ISOLATION_BETWEEN);
		ret = brport_set_param_int(wan_ifname, "isolate_mode", isolate_mode);
		if (ret != 0) {
			logmessage(LOGNAME, "WAN bridge %s failed to set isolate_mode on %s (status=%d)",
				   br_ifname, wan_ifname, ret);
			goto rollback;
		}
		ret = brport_set_param_int(bwan_ifname, "isolate_mode", isolate_mode);
		if (ret != 0) {
			logmessage(LOGNAME, "WAN bridge %s failed to set isolate_mode on %s (status=%d)",
				   br_ifname, bwan_ifname, ret);
			goto rollback;
		}
	} else {
#if defined (USE_IPV6)
		bridge_ipv6_ifnames[0] = ipv6_ifnames[2];
		/* A failed control write may still have partially changed the sysctl. */
		ownership->ipv6_bridge_disable_attempted = 1;
		ret = bridge_ipv6_disable_interfaces(
			bridge_ipv6_ifnames, 1, control_if_ipv6);
		if (ret != 0) {
			logmessage(LOGNAME,
				   "WAN bridge %s failed to disable IPv6 (status=%d)",
				   br_ifname, ret);
			goto rollback;
		}
#endif
	}
	ret = ifconfig(br_ifname, IFUP, "0.0.0.0", NULL);
	if (ret != 0)
		goto rollback;
	return 0;

rollback:
	saved_errno = errno;
	/* Detach only memberships actually added by this invocation. */
	if (bwan_port_added) {
		cleanup_ret = br_add_del_if(br_ifname, bwan_ifname, 0);
		if (cleanup_ret != 0) {
			logmessage(LOGNAME, "WAN bridge %s rollback could not detach %s (status=%d)",
				   br_ifname, bwan_ifname, cleanup_ret);
			vlan_remove_safe = 0;
			vlan_restore_safe = 0;
			bridge_remove_safe = 0;
		} else {
			ownership->bwan_port_detached_safe = 1;
		}
	} else if (bwan_attach_attempted) {
		ownership->bwan_port_detached_safe = 0;
	}
	if (wan_port_added) {
		cleanup_ret = br_add_del_if(br_ifname, wan_ifname, 0);
		if (cleanup_ret != 0) {
			logmessage(LOGNAME, "WAN bridge %s rollback could not detach %s (status=%d)",
				   br_ifname, wan_ifname, cleanup_ret);
			bridge_remove_safe = 0;
		} else {
			ownership->wan_port_detached_safe = 1;
		}
	} else if (wan_attach_attempted) {
		ownership->wan_port_detached_safe = 0;
	}
	/*
	 * A successful idempotent result or a raced attach is not ours to undo.
	 * Preserve the VLAN/bridge when ownership of an attempted attach is unclear.
	 */
	if (bwan_attach_attempted && !bwan_port_added) {
		vlan_remove_safe = 0;
		if (bridge_created)
			bridge_remove_safe = 0;
	}
	if (wan_attach_attempted && !wan_port_added && bridge_created)
		bridge_remove_safe = 0;
	bridge_remove_safe = bridge_remove_safe &&
		ownership->wan_port_detached_safe &&
		ownership->bwan_port_detached_safe;

	if (vlan_created) {
		if (vlan_remove_safe) {
			cleanup_ret = remove_vlan_iface(bwan_ifname);
			if (cleanup_ret != 0)
				logmessage(LOGNAME, "WAN bridge %s rollback could not remove VLAN %s (status=%d)",
					   br_ifname, bwan_ifname, cleanup_ret);
			else
				ownership->ipv6_bwan_iface_removed = 1;
		} else {
			logmessage(LOGNAME, "WAN bridge %s rollback preserved VLAN %s because attach ownership is uncertain",
				   br_ifname, bwan_ifname);
		}
	} else if (vlan_exists && vlan_restore_safe) {
		cleanup_ret = vlan_was_up ?
			ifconfig(bwan_ifname, IFUP, "0.0.0.0", NULL) :
			ifconfig(bwan_ifname, 0, NULL, NULL);
		if (cleanup_ret != 0)
			logmessage(LOGNAME, "WAN bridge %s rollback could not restore VLAN %s state (status=%d)",
				   br_ifname, bwan_ifname, cleanup_ret);
	}

	if (bridge_created) {
		bridge_empty = br_bridge_is_empty(br_ifname);

		if (bridge_remove_safe &&
		    bridge_batch_can_remove_created_bridge(bridge_created, bridge_empty)) {
			cleanup_ret = ifconfig(br_ifname, 0, NULL, NULL);
			if (cleanup_ret == 0)
				cleanup_ret = br_add_del_bridge(br_ifname, 0);
			if (cleanup_ret != 0)
				logmessage(LOGNAME, "WAN bridge %s rollback could not remove new bridge (status=%d)",
					   br_ifname, cleanup_ret);
		} else {
			cleanup_ret = ifconfig(br_ifname, 0, NULL, NULL);
			if (cleanup_ret != 0)
				logmessage(LOGNAME, "WAN bridge %s rollback could not keep incomplete bridge down (status=%d)",
					   br_ifname, cleanup_ret);
			logmessage(LOGNAME, "WAN bridge %s retained because rollback could not prove ownership of all ports",
				   br_ifname);
		}
	} else if (bridge_batch_can_restore_existing_bridge(
			ownership->bridge_existed, bridge_was_up,
			ownership->wan_port_detached_safe,
			ownership->bwan_port_detached_safe)) {
		cleanup_ret = ifconfig(br_ifname, IFUP, "0.0.0.0", NULL);
		if (cleanup_ret != 0)
			logmessage(LOGNAME, "WAN bridge %s rollback could not restore its previous UP state (status=%d)",
				   br_ifname, cleanup_ret);
	} else if (ownership->bridge_existed && bridge_was_up) {
		/* Never reopen a pre-existing bridge while an attach may remain. */
		cleanup_ret = ifconfig(br_ifname, 0, NULL, NULL);
		if (cleanup_ret != 0)
			logmessage(LOGNAME, "WAN bridge %s rollback could not keep pre-existing bridge down (status=%d)",
				   br_ifname, cleanup_ret);
		logmessage(LOGNAME, "WAN bridge %s kept down because rollback could not prove all attempted port detaches",
			   br_ifname);
	}

#if defined (USE_IPV6)
	ipv6_restore_mask = bridge_ipv6_rollback_restore_mask(
		ownership->ipv6_state_snapshot_valid,
		ownership->ipv6_members_disable_attempted,
		ownership->wan_port_detached_safe,
		ownership->ipv6_wan_iface_removed,
		ownership->bwan_port_detached_safe,
		ownership->ipv6_bwan_iface_removed,
		ownership->ipv6_bridge_disable_attempted,
		bridge_created,
		ownership->bridge_existed,
		bridge_remove_safe);
	ipv6_restore_status = restore_soft_bridge_wan_ipv6_state(
		ownership, ipv6_restore_mask);
	if (ipv6_restore_status != 0)
		logmessage(LOGNAME,
			   "WAN bridge %s rollback could not fully restore prior IPv6 sysctl state (status=%d)",
			   br_ifname, ipv6_restore_status);
#endif

	logmessage(LOGNAME, "WAN bridge %s setup failed (status=%d); rollback attempted",
		   br_ifname, ret);
	errno = saved_errno;
	return ret;
}

static int
config_soft_bridge_wan(int br_id, int vid, int prio, const char *wan_ifname,
		       const char *wan_hwaddr, int bwan_isolation)
{
	return config_soft_bridge_wan_internal(br_id, vid, prio, wan_ifname,
					       wan_hwaddr, 1, bwan_isolation,
					       NULL);
}
static int
rollback_soft_bridge_other_entry(struct soft_bridge_other_entry *entry)
{
	struct soft_bridge_wan_ownership *bridge = &entry->bridge;
	int ret, bridge_flags, bridge_empty, bridge_empty_errno, status = 0;
	int first_failure_errno = 0;
	int wan_detached_safe, bwan_detached_safe;
#if defined (USE_IPV6)
	unsigned int ipv6_restore_mask;
#endif

	wan_detached_safe = bridge_batch_membership_detached_safe(
		bridge->wan_port_attach_attempted, bridge->wan_port_added,
		bridge->wan_port_detached_safe);
	bwan_detached_safe = bridge_batch_membership_detached_safe(
		bridge->bwan_port_attach_attempted, bridge->bwan_port_added,
		bridge->bwan_port_detached_safe);

	/* Reverse attachment order: WAN-side VLAN port was attached last. */
	if (bridge->bwan_port_added && !bwan_detached_safe) {
		ret = br_add_del_if(bridge->bridge_name, bridge->bwan_ifname, 0);
		bwan_detached_safe = (ret == 0);
		if (bwan_detached_safe)
			bridge->bwan_port_detached_safe = 1;
		if (ret != 0) {
			first_failure_errno = wan_viptv_start_merge_failure_errno(
				status, first_failure_errno, ret, errno);
			status = route_status_accumulate(status, ret);
			RC_WAN_LOGMESSAGE(LOGNAME, "LAN bridge batch rollback could not detach %s (status=%d)",
				   bridge->bwan_ifname, ret);
		}
	}
	if (bridge->wan_port_added && !wan_detached_safe) {
		ret = br_add_del_if(bridge->bridge_name, bridge->wan_ifname, 0);
		wan_detached_safe = (ret == 0);
		if (wan_detached_safe)
			bridge->wan_port_detached_safe = 1;
		if (ret != 0) {
			first_failure_errno = wan_viptv_start_merge_failure_errno(
				status, first_failure_errno, ret, errno);
			status = route_status_accumulate(status, ret);
			RC_WAN_LOGMESSAGE(LOGNAME, "LAN bridge batch rollback could not detach %s (status=%d)",
				   bridge->wan_ifname, ret);
		}
	}

	/* Restore/remove VLANs only after their bridge membership is known safe. */
	if (bridge->bwan_vlan_created) {
		if (bwan_detached_safe) {
			ret = remove_vlan_iface(bridge->bwan_ifname);
			if (ret != 0) {
				first_failure_errno = wan_viptv_start_merge_failure_errno(
				status, first_failure_errno, ret, errno);
			status = route_status_accumulate(status, ret);
				RC_WAN_LOGMESSAGE(LOGNAME, "LAN bridge batch rollback could not remove WAN-side VLAN %s (status=%d)",
					   bridge->bwan_ifname, ret);
			}
			else
				bridge->ipv6_bwan_iface_removed = 1;
		} else {
			status = route_status_accumulate(status, EIO);
			RC_WAN_LOGMESSAGE(LOGNAME, "LAN bridge batch rollback preserved VLAN %s because membership ownership is uncertain",
				   bridge->bwan_ifname);
		}
	} else if (bridge->bwan_vlan_existed) {
		if (bwan_detached_safe) {
			ret = bridge->bwan_vlan_was_up ?
				ifconfig(bridge->bwan_ifname, IFUP, "0.0.0.0", NULL) :
				ifconfig(bridge->bwan_ifname, 0, NULL, NULL);
			if (ret != 0) {
				first_failure_errno = wan_viptv_start_merge_failure_errno(
				status, first_failure_errno, ret, errno);
			status = route_status_accumulate(status, ret);
				RC_WAN_LOGMESSAGE(LOGNAME, "LAN bridge batch rollback could not restore VLAN %s state (status=%d)",
					   bridge->bwan_ifname, ret);
			}
		} else {
			status = route_status_accumulate(status, EIO);
			RC_WAN_LOGMESSAGE(LOGNAME, "LAN bridge batch rollback preserved VLAN %s state because membership ownership is uncertain",
				   bridge->bwan_ifname);
		}
	}

	if (entry->port_vlan_created) {
		if (wan_detached_safe) {
			ret = remove_vlan_iface(entry->port_ifname);
			if (ret != 0) {
				first_failure_errno = wan_viptv_start_merge_failure_errno(
				status, first_failure_errno, ret, errno);
			status = route_status_accumulate(status, ret);
				RC_WAN_LOGMESSAGE(LOGNAME, "LAN bridge batch rollback could not remove VLAN %s (status=%d)",
					   entry->port_ifname, ret);
			}
			else
				bridge->ipv6_wan_iface_removed = 1;
		} else {
			status = route_status_accumulate(status, EIO);
			RC_WAN_LOGMESSAGE(LOGNAME, "LAN bridge batch rollback preserved VLAN %s because membership ownership is uncertain",
				   entry->port_ifname);
		}
	} else if (entry->port_vlan_existed) {
		if (wan_detached_safe) {
			ret = entry->port_vlan_was_up ?
				ifconfig(entry->port_ifname, IFUP, "0.0.0.0", NULL) :
				ifconfig(entry->port_ifname, 0, NULL, NULL);
			if (ret != 0) {
				first_failure_errno = wan_viptv_start_merge_failure_errno(
				status, first_failure_errno, ret, errno);
			status = route_status_accumulate(status, ret);
				RC_WAN_LOGMESSAGE(LOGNAME, "LAN bridge batch rollback could not restore VLAN %s state (status=%d)",
					   entry->port_ifname, ret);
			}
		} else {
			status = route_status_accumulate(status, EIO);
			RC_WAN_LOGMESSAGE(LOGNAME, "LAN bridge batch rollback preserved VLAN %s state because membership ownership is uncertain",
				   entry->port_ifname);
		}
	}

	if (bridge->bridge_name[0]) {
		bridge_flags = get_interface_flags(bridge->bridge_name);
		if (bridge->bridge_created) {
			if (bridge_flags >= 0) {
				bridge_empty = br_bridge_is_empty(bridge->bridge_name);
				bridge_empty_errno = bridge_empty < 0 ? (errno ? errno : EIO) : 0;
				if (bridge_batch_can_remove_created_bridge(1, bridge_empty) &&
				    wan_detached_safe && bwan_detached_safe) {
					ret = ifconfig(bridge->bridge_name, 0, NULL, NULL);
					if (ret == 0)
						ret = br_add_del_bridge(bridge->bridge_name, 0);
					if (ret != 0) {
						first_failure_errno = wan_viptv_start_merge_failure_errno(
				status, first_failure_errno, ret, errno);
			status = route_status_accumulate(status, ret);
						RC_WAN_LOGMESSAGE(LOGNAME, "LAN bridge batch rollback could not remove bridge %s (status=%d)",
							   bridge->bridge_name, ret);
					}
				} else {
					ret = ifconfig(bridge->bridge_name, 0, NULL, NULL);
					if (ret != 0)
						first_failure_errno = wan_viptv_start_merge_failure_errno(
				status, first_failure_errno, ret, errno);
			status = route_status_accumulate(status, ret);
					if (bridge_empty < 0)
						status = route_status_accumulate(status, bridge_empty_errno);
					else
						status = route_status_accumulate(status, EBUSY);
					RC_WAN_LOGMESSAGE(LOGNAME, "LAN bridge batch rollback preserved bridge %s because it is non-empty or its port inventory is unknown",
						   bridge->bridge_name);
				}
			} else if (errno != ENODEV && errno != ENXIO) {
				status = route_status_accumulate(status, errno ? errno : EIO);
				RC_WAN_LOGMESSAGE(LOGNAME, "LAN bridge batch rollback could not inspect bridge %s",
					   bridge->bridge_name);
			}
		} else if (bridge->bridge_existed) {
			if (wan_detached_safe && bwan_detached_safe) {
				ret = bridge->bridge_was_up ?
					ifconfig(bridge->bridge_name, IFUP, "0.0.0.0", NULL) :
					ifconfig(bridge->bridge_name, 0, NULL, NULL);
				if (ret != 0) {
					first_failure_errno = wan_viptv_start_merge_failure_errno(
				status, first_failure_errno, ret, errno);
			status = route_status_accumulate(status, ret);
					RC_WAN_LOGMESSAGE(LOGNAME, "LAN bridge batch rollback could not restore bridge %s state (status=%d)",
						   bridge->bridge_name, ret);
				}
			} else {
				ret = ifconfig(bridge->bridge_name, 0, NULL, NULL);
				status = route_status_accumulate(status, EIO);
				if (ret != 0)
					first_failure_errno = wan_viptv_start_merge_failure_errno(
				status, first_failure_errno, ret, errno);
			status = route_status_accumulate(status, ret);
				RC_WAN_LOGMESSAGE(LOGNAME, "LAN bridge batch rollback kept bridge %s down because membership ownership is uncertain",
					   bridge->bridge_name);
			}
		}
	}
#if defined (USE_IPV6)
	ipv6_restore_mask = bridge_ipv6_rollback_restore_mask(
		bridge->ipv6_state_snapshot_valid,
		bridge->ipv6_members_disable_attempted,
		wan_detached_safe,
		bridge->ipv6_wan_iface_removed,
		bwan_detached_safe,
		bridge->ipv6_bwan_iface_removed,
		bridge->ipv6_bridge_disable_attempted,
		bridge->bridge_created,
		bridge->bridge_existed,
		wan_detached_safe && bwan_detached_safe);
	ret = restore_soft_bridge_wan_ipv6_state(bridge, ipv6_restore_mask);
	if (ret != 0) {
		first_failure_errno = wan_viptv_start_merge_failure_errno(
			status, first_failure_errno, ret, errno);
		status = route_status_accumulate(status, ret);
	}
#endif
	return wan_viptv_start_restore_failure_errno(status, first_failure_errno);
}

static int
rollback_soft_bridge_other_entry_callback(void *entry, void *context)
{
	(void)context;
	return rollback_soft_bridge_other_entry(
		(struct soft_bridge_other_entry *)entry);
}

static int
rollback_soft_bridge_other_batch(struct soft_bridge_other_entry *entries,
				 unsigned int entry_count)
{
	unsigned int failure_count = 0;
	int status;

	status = bridge_batch_rollback_reverse(
		entries, sizeof(*entries), entry_count,
		rollback_soft_bridge_other_entry_callback, NULL,
		&failure_count);
	if (failure_count != 0)
		RC_WAN_LOGMESSAGE(LOGNAME,
				 "WAN bridge batch rollback reported %u failure(s) (status=%d)",
				 failure_count, status);
	return status;
}

static int
config_soft_bridges_other(int vinet_vid, int viptv_vid, int pvid_wan,
			  const char *wan_hwaddr, int bridge_mode,
			  const struct wan_vlan_nvram_snapshot *snapshot,
			  struct soft_bridge_other_entry *entries,
			  unsigned int *entry_count_out)
{
	struct soft_bridge_other_entry *entry;
	int i, br_id, port_vid[4], port_pri[4] = {0};
	int ret, port_flags, entry_count = 0;
	char port_ifname[24];

	if (!snapshot || !entries || !entry_count_out)
		return EINVAL;
	*entry_count_out = 0;
	memset(entries, 0, sizeof(*entries) * 4);

	for (i = 0; i < 4; i++)
		port_vid[i] = -1;

	switch (bridge_mode) {
	case SWAPI_WAN_BRIDGE_LAN1:
	case SWAPI_WAN_BRIDGE_LAN1_LAN2:
	case SWAPI_WAN_BRIDGE_LAN1_LAN2_LAN3:
		port_vid[0] = snapshot->vlan_vid_lan[0];
		port_pri[0] = snapshot->vlan_pri_lan[0] & 0x07;
		break;
	}
	switch (bridge_mode) {
	case SWAPI_WAN_BRIDGE_LAN2:
	case SWAPI_WAN_BRIDGE_LAN1_LAN2:
	case SWAPI_WAN_BRIDGE_LAN1_LAN2_LAN3:
		port_vid[1] = snapshot->vlan_vid_lan[1];
		port_pri[1] = snapshot->vlan_pri_lan[1] & 0x07;
		break;
	}
	switch (bridge_mode) {
	case SWAPI_WAN_BRIDGE_LAN3:
	case SWAPI_WAN_BRIDGE_LAN3_LAN4:
	case SWAPI_WAN_BRIDGE_LAN1_LAN2_LAN3:
		port_vid[2] = snapshot->vlan_vid_lan[2];
		port_pri[2] = snapshot->vlan_pri_lan[2] & 0x07;
		break;
	}
	switch (bridge_mode) {
	case SWAPI_WAN_BRIDGE_LAN4:
	case SWAPI_WAN_BRIDGE_LAN3_LAN4:
		port_vid[3] = snapshot->vlan_vid_lan[3];
		port_pri[3] = snapshot->vlan_pri_lan[3] & 0x07;
		break;
	}
	for (i = 0; i < 4; i++) {
		if (port_vid[i] < 0)
			continue;
		if (!is_vlan_vid_valid(port_vid[i]))
			port_vid[i] = pvid_wan;
		if (port_vid[i] == vinet_vid || port_vid[i] == viptv_vid)
			port_vid[i] = 0;
	}
	br_id = 2;
	for (i = 0; i < 4; i++) {
		if (port_vid[i] < 2)
			continue;
		entry = &entries[entry_count];
		memset(entry, 0, sizeof(*entry));
		snprintf(port_ifname, sizeof(port_ifname), "%s.%d", IFNAME_MAC2, port_vid[i]);
		snprintf(entry->port_ifname, sizeof(entry->port_ifname), "%s", port_ifname);
		port_flags = get_interface_flags(port_ifname);
		if (port_flags < 0 && errno != ENODEV && errno != ENXIO) {
			ret = -1;
			goto failed;
		}
		entry->port_vlan_existed = port_flags >= 0;
		entry->port_vlan_was_up = entry->port_vlan_existed && (port_flags & IFF_UP);
		entry_count++;
		*entry_count_out = (unsigned int)entry_count;

		ret = create_vlan_iface_tracked(IFNAME_MAC2, port_vid[i], port_pri[i],
						1500, wan_hwaddr, 1,
						&entry->port_vlan_created);
		if (ret != 0) {
			logmessage(LOGNAME, "LAN bridge VLAN creation failed for %s (status=%d)",
				   port_ifname, ret);
			goto failed;
		}
		ret = config_soft_bridge_wan_internal(br_id, port_vid[i], port_pri[i],
						      port_ifname, wan_hwaddr, 0,
						      SWAPI_WAN_BWAN_ISOLATION_NONE,
						      &entry->bridge);
		if (ret != 0) {
			logmessage(LOGNAME, "LAN bridge setup failed for %s (status=%d)",
				   port_ifname, ret);
			goto failed;
		}
		br_id++;
	}
	return 0;

failed:
	/* Transfer every attempted entry to config_vinet_wan() for one ordered rollback. */
	*entry_count_out = (unsigned int)entry_count;
	return ret;
}
#endif

static int
wan_viptv_ifname_publish_status(const char *ifname)
{
	int api_result, saved_errno;

	if (!ifname)
		return EINVAL;

	errno = 0;
	api_result = nvram_set_temp("viptv_ifname", ifname);
	saved_errno = errno;
	return rc_wan_nvram_write_status(api_result, saved_errno);
}


static int
rollback_viptv_vlan_setup(struct soft_bridge_other_entry *entry)
{
	int status = 0, ret = 0, first_failure_errno = 0;
	const char *recovery_ifname = NULL;
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	int bridge_flags;

	status = rollback_soft_bridge_other_entry(entry);
	first_failure_errno = wan_viptv_start_merge_failure_errno(
		0, first_failure_errno, status, errno);
	if (entry->bridge.bridge_name[0]) {
		bridge_flags = get_interface_flags(entry->bridge.bridge_name);
		if (entry->bridge.bridge_existed || bridge_flags >= 0 ||
		    (bridge_flags < 0 && errno != ENODEV && errno != ENXIO))
			recovery_ifname = entry->bridge.bridge_name;
		else if (status != 0 || entry->port_vlan_existed)
			recovery_ifname = entry->port_ifname;
	} else if (status != 0 || entry->port_vlan_existed) {
		recovery_ifname = entry->port_ifname;
	}
#else
	/* Boards without GMAC2 bridge support still need VLAN-only rollback. */
	if (entry->port_vlan_created) {
		ret = remove_vlan_iface(entry->port_ifname);
	} else if (entry->port_vlan_existed) {
		ret = entry->port_vlan_was_up ?
			ifconfig(entry->port_ifname, IFUP, "0.0.0.0", NULL) :
			ifconfig(entry->port_ifname, 0, NULL, NULL);
	}
	if (ret != 0) {
		first_failure_errno = wan_viptv_start_merge_failure_errno(
			status, first_failure_errno, ret, errno);
			status = route_status_accumulate(status, ret);
		RC_WAN_LOGMESSAGE(LOGNAME, "IPTV VLAN-only rollback incomplete for %s (status=%d)",
			   entry->port_ifname, ret);
	}
	if (status != 0 || entry->port_vlan_existed)
		recovery_ifname = entry->port_ifname;
#endif

	ret = wan_viptv_ifname_publish_status(
		recovery_ifname ? recovery_ifname : "");
	if (ret != 0) {
		RC_WAN_LOGMESSAGE(LOGNAME,
			   "failed to publish IPTV VLAN recovery interface identity (status=%d)",
			   ret);
		first_failure_errno = wan_viptv_start_merge_failure_errno(
			status, first_failure_errno, ret, errno);
			status = route_status_accumulate(status, ret);
	}
	return wan_viptv_start_restore_failure_errno(status, first_failure_errno);
}

struct wan_viptv_ifname_publish_context {
	const char *ifname;
	struct soft_bridge_other_entry *rollback_entry;
};

static int
wan_viptv_ifname_publish_callback(void *opaque)
{
	struct wan_viptv_ifname_publish_context *context =
		(struct wan_viptv_ifname_publish_context *)opaque;

	if (!context || !context->ifname)
		return EINVAL;
	return wan_viptv_ifname_publish_status(context->ifname);
}

static int
wan_viptv_ifname_rollback_callback(void *opaque)
{
	struct wan_viptv_ifname_publish_context *context =
		(struct wan_viptv_ifname_publish_context *)opaque;

	if (!context || !context->rollback_entry)
		return EINVAL;
	return rollback_viptv_vlan_setup(context->rollback_entry);
}

static const struct wan_viptv_ifname_ops wan_viptv_ifname_publish_ops = {
	wan_viptv_ifname_publish_callback,
	wan_viptv_ifname_rollback_callback
};


struct wan_viptv_old_vlan_context {
	const char *ifname;
};

static int
wan_viptv_old_vlan_clear_identity(void *opaque)
{
	int status;

	(void)opaque;
	status = wan_viptv_ifname_publish_status("");
	if (status != 0)
		RC_WAN_LOGMESSAGE(LOGNAME,
			   "cannot clear old IPTV VLAN recovery identity (status=%d); old VLAN retained",
			   status);
	return status;
}

static int
wan_viptv_old_vlan_remove(void *opaque)
{
	struct wan_viptv_old_vlan_context *context =
		(struct wan_viptv_old_vlan_context *)opaque;
	int status;

	if (!context || !context->ifname || !context->ifname[0])
		return EINVAL;
	status = remove_vlan_iface(context->ifname);
	if (status != 0)
		RC_WAN_LOGMESSAGE(LOGNAME,
			   "old IPTV VLAN removal failed for %s (status=%d); recovery identity will be restored",
			   context->ifname, status);
	return status;
}

static int
wan_viptv_old_vlan_restore_identity(void *opaque)
{
	struct wan_viptv_old_vlan_context *context =
		(struct wan_viptv_old_vlan_context *)opaque;
	int status;

	if (!context || !context->ifname || !context->ifname[0])
		return EINVAL;
	status = wan_viptv_ifname_publish_status(context->ifname);
	if (status != 0)
		RC_WAN_LOGMESSAGE(LOGNAME,
			   "cannot restore old IPTV VLAN recovery identity for %s (status=%d)",
			   context->ifname, status);
	return status;
}

static const struct wan_viptv_old_vlan_ops wan_viptv_old_vlan_ops = {
	wan_viptv_old_vlan_clear_identity,
	wan_viptv_old_vlan_remove,
	wan_viptv_old_vlan_restore_identity
};


static int
config_vinet_wan(void)
{
	struct nvram_transaction transaction;
	struct wan_vlan_nvram_snapshot snapshot;
	unsigned int snapshot_flags = WAN_VLAN_SNAPSHOT_INCLUDE_IPTV |
		WAN_VLAN_SNAPSHOT_INCLUDE_PRIORITY;
	int vlan_vid[2], vlan_pri, pvid_wan;
	int is_vlan_filter, is_vlan_ifname;
	int need_pvid, pvid_result = 0, pvid_failure_errno, ret;
#if defined (USE_IPV6)
	int ipv6_type, ipv6_type_status;
#endif
	char vinet_ifname[24], vlan_iflast[24];
	char previous_vinet_ifname[IFNAMSIZ], vinet_iflast[IFNAMSIZ];
	char wan_hwaddr[18] = {0};
#if defined (USE_SINGLE_MAC)
	const char *ifname_wan_cpu = IFNAME_MAC;
#else
	const char *ifname_wan_cpu = IFNAME_MAC2;
#endif
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	struct soft_bridge_other_entry bridge_entries[4];
	struct soft_bridge_other_entry primary_bridge_entry;
	unsigned int bridge_entry_count = 0;
	int bridge_mode, requested_bridge_mode;
	int bwan_isolation = SWAPI_WAN_BWAN_ISOLATION_NONE;
	int primary_bridge_attempted = 0;
	int bridge_rollback_status, bridge_failure_errno;

	memset(bridge_entries, 0, sizeof(bridge_entries));
	memset(&primary_bridge_entry, 0, sizeof(primary_bridge_entry));

	ret = get_wan_bridge_mode_status(&requested_bridge_mode);
	if (ret != 0) {
		logmessage(LOGNAME,
			   "cannot read WAN bridge selector before VLAN snapshot (status=%d)",
			   ret);
		errno = ret;
		return ret;
	}
	switch (requested_bridge_mode) {
	case SWAPI_WAN_BRIDGE_LAN1:
		snapshot_flags |= WAN_VLAN_SNAPSHOT_INCLUDE_LAN1;
		break;
	case SWAPI_WAN_BRIDGE_LAN2:
		snapshot_flags |= WAN_VLAN_SNAPSHOT_INCLUDE_LAN2;
		break;
	case SWAPI_WAN_BRIDGE_LAN3:
		snapshot_flags |= WAN_VLAN_SNAPSHOT_INCLUDE_LAN3;
		break;
	case SWAPI_WAN_BRIDGE_LAN4:
		snapshot_flags |= WAN_VLAN_SNAPSHOT_INCLUDE_LAN4;
		break;
	case SWAPI_WAN_BRIDGE_LAN1_LAN2:
		snapshot_flags |= WAN_VLAN_SNAPSHOT_INCLUDE_LAN1 |
			WAN_VLAN_SNAPSHOT_INCLUDE_LAN2;
		break;
	case SWAPI_WAN_BRIDGE_LAN3_LAN4:
		snapshot_flags |= WAN_VLAN_SNAPSHOT_INCLUDE_LAN3 |
			WAN_VLAN_SNAPSHOT_INCLUDE_LAN4;
		break;
	case SWAPI_WAN_BRIDGE_LAN1_LAN2_LAN3:
		snapshot_flags |= WAN_VLAN_SNAPSHOT_INCLUDE_LAN1 |
			WAN_VLAN_SNAPSHOT_INCLUDE_LAN2 |
			WAN_VLAN_SNAPSHOT_INCLUDE_LAN3;
		break;
	default:
		break;
	}
	snapshot_flags |= WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE;
#endif

	ret = wan_vlan_nvram_snapshot_read(
		wan_vlan_nvram_snapshot_begin, wan_vlan_nvram_snapshot_get,
		wan_vlan_nvram_snapshot_end, &transaction, snapshot_flags,
		&snapshot);
	if (ret != 0) {
		logmessage(LOGNAME,
			   "cannot read WAN VLAN/bridge configuration snapshot before interface setup (status=%d)",
			   ret);
		errno = ret;
		return ret;
	}
	is_vlan_filter = snapshot.vlan_filter_enabled;
	vlan_vid[0] = snapshot.vlan_vid_cpu;
	vlan_vid[1] = snapshot.vlan_vid_iptv;
	vlan_pri = snapshot.vlan_pri_cpu & 0x07;
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	ret = rc_wan_nvram_int_range_status(0, snapshot.wan_bridge_mode,
					    0, 7, SWAPI_WAN_BRIDGE_DISABLE,
					    &bridge_mode);
	if (ret != 0) {
		errno = ret;
		return ret;
	}
	if (bridge_mode != requested_bridge_mode) {
		errno = EAGAIN;
		logmessage(LOGNAME,
			   "WAN bridge selector changed while preparing VLAN snapshot");
		return EAGAIN;
	}
	ret = rc_wan_nvram_int_range_status(
		0, snapshot.wan_bridge_isolation, 0, 2,
		SWAPI_WAN_BWAN_ISOLATION_NONE, &bwan_isolation);
	if (ret != 0) {
		errno = ret;
		logmessage(LOGNAME,
			   "invalid WAN bridge isolation in VLAN configuration snapshot (status=%d)",
			   ret);
		return ret;
	}
#endif
	need_pvid = (!is_vlan_vid_valid(vlan_vid[0]) ||
		     !is_vlan_vid_valid(vlan_vid[1]));
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	if (bridge_mode != SWAPI_WAN_BRIDGE_DISABLE && is_vlan_filter)
		need_pvid = 1;
#endif
	if (need_pvid) {
		pvid_result = phy_vlan_pvid_wan_get();
		if (pvid_result < 0 || !is_vlan_vid_valid(pvid_result)) {
			ret = (pvid_result < 0) ? pvid_result : -EINVAL;
			pvid_failure_errno = wan_vlan_vid_policy_failure_errno(ret);
			logmessage(LOGNAME, "cannot configure WAN VLANs: switch PVID read failed (%d)", pvid_result);
			rc_service_lifecycle_restore_errno(pvid_failure_errno);
			return ret;
		}
	}
	pvid_wan = pvid_result;
	{
		int configured_vid = vlan_vid[0];
		ret = switch_status_resolve_vlan_vid(configured_vid,
						     is_vlan_vid_valid(configured_vid),
						     pvid_result, is_vlan_vid_valid(pvid_result),
						     &vlan_vid[0]);
		if (ret != 0)
			return ret;
		if (!is_vlan_vid_valid(configured_vid))
			vlan_pri = 0;
	}
	{
		int configured_vid = vlan_vid[1];
		ret = switch_status_resolve_vlan_vid(configured_vid,
						     is_vlan_vid_valid(configured_vid),
						     pvid_result, is_vlan_vid_valid(pvid_result),
						     &vlan_vid[1]);
		if (ret != 0)
			return ret;
	}

#if defined (USE_IPV6)
	ipv6_type_status = get_ipv6_type_status(&ipv6_type);
	if (ipv6_type_status != 0) {
		errno = ipv6_type_status;
		logmessage(LOGNAME,
			   "cannot configure WAN VLAN interfaces without verified IPv6 service state (status=%d)",
			   ipv6_type_status);
		return ipv6_type_status;
	}
#endif

	/*
	 * A failed cleanup-identity read must not look like an empty value:
	 * otherwise replacing the VLAN could orphan the previous interface.
	 * Validate the persisted name before any switch/interface state changes.
	 */
	ret = get_wan_unit_value_copy_status(
		0, "viflast", previous_vinet_ifname, sizeof(previous_vinet_ifname));
	if (ret != 0) {
		logmessage(LOGNAME,
			   "cannot read previous WAN VLAN cleanup identity (status=%d)",
			   ret);
		errno = ret;
		return ret;
	}
	vinet_iflast[0] = '\0';
	if (previous_vinet_ifname[0]) {
		ret = wan_ifname_copy(vinet_iflast, sizeof(vinet_iflast),
				      previous_vinet_ifname);
		if (ret != 0) {
			logmessage(LOGNAME,
				   "previous WAN VLAN cleanup identity is invalid (status=%d)",
				   ret);
			errno = ret;
			return ret;
		}
	}

	ret = rc_wan_nvram_copy_value(
		wan_nvram_checked_get_callback, NULL, "wan_hwaddr",
		wan_hwaddr, sizeof(wan_hwaddr));
	if (ret != 0) {
		logmessage(LOGNAME,
			   "cannot read WAN MAC override before VLAN hardware changes (status=%d)",
			   ret);
		errno = ret;
		return ret;
	}

	/* update VLAN VID for raeth (HW_VLAN_TX) */
	hw_vlan_tx_map(6, vlan_vid[0]);
	hw_vlan_tx_map(7, vlan_vid[1]);

	is_vlan_ifname = 1;
	snprintf(vinet_ifname, sizeof(vinet_ifname), "%s.%d", ifname_wan_cpu, vlan_vid[0]);
#if !defined (USE_SINGLE_MAC)
#if !defined (USE_GMAC2_TO_GPHY) && !defined (USE_GMAC2_TO_GSW)
	/* case1: CPU Internet tagged: n, CPU IPTV tagged: n */
	/* case2: CPU Internet tagged: y, CPU IPTV tagged: y (common VID) */
	if (vlan_vid[0] == vlan_vid[1])
#else
	/* case: no VLAN filter */
	if (!is_vlan_filter)
#endif
	{
		is_vlan_ifname = 0;
		snprintf(vinet_ifname, sizeof(vinet_ifname), "%s", IFNAME_MAC2);
	}

	/* always prepare eth3 interface */
	ret = ifconfig(IFNAME_MAC2, 0, NULL, NULL);
	if (ret != 0)
		return ret;
	ret = set_interface_hwaddr(IFNAME_MAC2, wan_hwaddr);
	if (ret != 0)
		return ret;
	ret = set_interface_mtu(IFNAME_MAC2, 1500);
	if (ret != 0)
		return ret;
	ret = ifconfig(IFNAME_MAC2, IFUP, "0.0.0.0", NULL);
	if (ret != 0)
		return ret;
#endif

	/* remove previous VLAN interface */
	if (vinet_iflast[0] && strcmp(vinet_iflast, vinet_ifname)) {
		ret = remove_vlan_iface(vinet_iflast);
		if (ret != 0) {
			logmessage(LOGNAME, "previous WAN VLAN removal failed for %s (status=%d)",
				   vinet_iflast, ret);
			return ret;
		}
	}

	/*
	 * Publish the cleanup identity before creating/replacing the VLAN. If a
	 * later bridge or IPv6 step fails, the next restart can still find and
	 * remove this interface. A failed NVRAM write must abort before creation.
	 */
	vlan_iflast[0] = '\0';
	if (is_vlan_ifname)
		snprintf(vlan_iflast, sizeof(vlan_iflast), "%s.%d",
			 ifname_wan_cpu, vlan_vid[0]);
	ret = set_wan_unit_value_status(0, "viflast", vlan_iflast);
	if (ret != 0) {
		logmessage(LOGNAME,
			   "cannot publish WAN VLAN cleanup identity %s (status=%d)",
			   vlan_iflast, ret);
		return ret;
	}

	/* create VLAN interface for INET */
	if (is_vlan_ifname) {
#if defined (USE_IPV6)
		if (ipv6_type != IPV6_DISABLED) {
			ret = control_if_ipv6(ifname_wan_cpu, 0);
			if (ret != 0) {
				logmessage(LOGNAME, "failed to disable IPv6 on WAN VLAN parent %s (status=%d)",
					   ifname_wan_cpu, ret);
				return ret;
			}
		}
#endif
		ret = create_vlan_iface(ifname_wan_cpu, vlan_vid[0], vlan_pri, 1500, wan_hwaddr, 1);
		if (ret != 0) {
			logmessage(LOGNAME, "WAN VLAN creation failed for %s (status=%d)",
				   vinet_ifname, ret);
			return ret;
		}
	}

#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	if (bridge_mode != SWAPI_WAN_BRIDGE_DISABLE && is_vlan_filter) {
		ret = config_soft_bridges_other(vlan_vid[0], vlan_vid[1], pvid_wan,
						      wan_hwaddr, bridge_mode, &snapshot,
						      bridge_entries, &bridge_entry_count);
		if (ret != 0)
			goto rollback_other_bridges;
	}
	if (bridge_mode != SWAPI_WAN_BRIDGE_DISABLE) {
		ret = config_soft_bridge_wan_internal(
			0, vlan_vid[0], vlan_pri, vinet_ifname, wan_hwaddr,
			1, bwan_isolation, &primary_bridge_entry.bridge);
		if (ret != 0) {
			logmessage(LOGNAME, "WAN bridge brwan0 setup failed (status=%d)", ret);
			goto rollback_other_bridges;
		}
		primary_bridge_attempted = 1;
		snprintf(vinet_ifname, sizeof(vinet_ifname), "%s%d", BRPREFIX_WAN, 0);
	}
#endif


#if defined (USE_IPV6)
	if (ipv6_type != IPV6_DISABLED) {
		ret = control_if_ipv6(vinet_ifname, 1);
		if (ret != 0) {
			logmessage(LOGNAME, "failed to enable IPv6 on WAN interface %s (status=%d)",
				   vinet_ifname, ret);
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
			goto rollback_other_bridges;
#else
			return ret;
#endif
		}
	}
#endif
	ret = set_wan_unit_value_status(0, "ifname", vinet_ifname);
	if (ret != 0) {
		logmessage(LOGNAME,
			   "cannot publish active WAN interface %s (status=%d)",
			   vinet_ifname, ret);
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
		goto rollback_other_bridges;
#else
		return ret;
#endif
	}
	return 0;

#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
rollback_other_bridges:
	bridge_failure_errno = errno > 0 ? errno :
		wan_vlan_vid_policy_failure_errno(ret);
	if (primary_bridge_attempted) {
		bridge_rollback_status = rollback_soft_bridge_other_batch(
			&primary_bridge_entry, 1);
		if (bridge_rollback_status != 0)
			RC_WAN_LOGMESSAGE(LOGNAME,
					 "WAN startup failed (status=%d); primary bridge rollback was incomplete (status=%d)",
					 ret, bridge_rollback_status);
	}
	bridge_rollback_status = rollback_soft_bridge_other_batch(
		bridge_entries, bridge_entry_count);
	if (bridge_rollback_status != 0)
		RC_WAN_LOGMESSAGE(LOGNAME,
				 "WAN startup failed (status=%d); additional bridge rollback was incomplete (status=%d)",
				 ret, bridge_rollback_status);
	errno = bridge_failure_errno;
	return ret;
#endif
}

static int
config_apcli_wisp(void)
{
	int publication_status, ifname_status;
#if defined (USE_IPV6)
	int ipv6_type, ipv6_type_status;
#endif
	char man_ifname[16], man_ifname_nvram[16];
	const char *wisp_ifname = NULL;

	ifname_status = get_apcli_wan_snapshot_status(
		0, man_ifname_nvram, sizeof(man_ifname_nvram), &wisp_ifname);
	if (ifname_status != 0) {
		errno = ifname_status;
		logmessage(LOGNAME,
			   "cannot migrate AP-client WAN without a consistent MAN/WISP snapshot (status=%d)",
			   ifname_status);
		return ifname_status;
	}
	if (!wisp_ifname)
		return 0;

#if defined (USE_IPV6)
	ipv6_type_status = get_ipv6_type_status(&ipv6_type);
	if (ipv6_type_status != 0) {
		errno = ipv6_type_status;
		logmessage(LOGNAME,
			   "cannot migrate AP-client WAN interface without verified IPv6 service state (status=%d)",
			   ipv6_type_status);
		return ipv6_type_status;
	}
#endif

	/*
	 * The previous MAN interface was captured in the same checked NVRAM
	 * transaction as the selected WISP interface, before either is changed.
	 */
	if (man_ifname_nvram[0]) {
		ifname_status = wan_ifname_copy(
			man_ifname, sizeof(man_ifname), man_ifname_nvram);
		if (ifname_status != 0) {
			errno = ifname_status;
			logmessage(LOGNAME,
				   "invalid previous WAN interface before AP-client migration (status=%d)",
				   ifname_status);
			return ifname_status;
		}
	} else {
		man_ifname[0] = '\0';
	}
	if (man_ifname[0] && !is_man_wisp(man_ifname)) {
		int address_status, down_status;

		address_status = ifconfig(man_ifname, IFUP, "0.0.0.0", NULL);
		if (address_status != 0)
			logmessage(LOGNAME, "failed to clear previous WAN address on %s (status=%d)",
				   man_ifname, address_status);
#if defined (USE_SINGLE_MAC)
		down_status = ifconfig(man_ifname, 0, "0.0.0.0", NULL);
		if (down_status != 0) {
			logmessage(LOGNAME, "failed to shut down previous WAN interface %s (status=%d)",
				   man_ifname, down_status);
			down_status = ifconfig(man_ifname, 0, NULL, NULL);
			if (down_status != 0) {
				logmessage(LOGNAME, "unable to keep previous WAN interface %s down; refusing WISP migration (status=%d)",
					   man_ifname, down_status);
				return down_status;
			}
		}
#else
		if (address_status != 0) {
			down_status = ifconfig(man_ifname, 0, NULL, NULL);
			if (down_status != 0) {
				logmessage(LOGNAME, "unable to clear or shut down previous WAN interface %s; refusing WISP migration (status=%d)",
					   man_ifname, down_status);
				return down_status;
			}
		}
#endif
	}

#if defined (USE_IPV6)
	if (ipv6_type != IPV6_DISABLED) {
		int ipv6_status = control_if_ipv6(wisp_ifname, 1);
		if (ipv6_status != 0) {
			logmessage(LOGNAME, "failed to enable IPv6 on AP-client WAN interface %s (status=%d)",
				   wisp_ifname, ipv6_status);
			return ipv6_status;
		}
	}
#endif
	publication_status = set_wan_unit_value_status(0, "ifname", wisp_ifname);
	if (publication_status != 0) {
		logmessage(LOGNAME,
			   "cannot publish AP-client WAN interface %s (status=%d)",
			   wisp_ifname, publication_status);
		return publication_status;
	}
	return 0;
}

static int
wait_apcli_connected(const char *ifname, int wait_sec)
{
	int i, connected, status;
	int poll_count = rc_wan_apcli_wait_poll_count(wait_sec);

	for (i = 0; i < poll_count; i++) {
		if (service_wait_microseconds(500000U) != 0)
			return -1;
		status = get_apcli_connected_status(ifname, &connected);
		if (status != 0) {
			errno = status;
			return -1;
		}
		if (connected)
			return 1;
	}

	return 0;
}


struct wan_viptv_static_start_context {
	char *ifname;
	char *ipaddr;
	char *netmask;
	char *gateway;
};

static int wan_dhcp_nvram_publish_values(const char *const *names,
					 const char *const *new_values,
					 size_t count);

static int
wan_viptv_static_configure_address(void *opaque)
{
	struct wan_viptv_static_start_context *context =
		(struct wan_viptv_static_start_context *)opaque;

	if (!context || !context->ifname ||
	    !wan_viptv_static_address_is_valid(context->ipaddr, context->netmask))
		return EINVAL;
	return ifconfig(context->ifname, IFUP, context->ipaddr, context->netmask);
}

static int
wan_viptv_static_publish_snapshot(void *opaque)
{
	static const char *const names[] = {
		"manv_ipaddr", "manv_netmask", "manv_gateway"
	};
	struct wan_viptv_static_start_context *context =
		(struct wan_viptv_static_start_context *)opaque;
	const char *values[3];

	if (!context ||
	    !wan_viptv_static_address_is_valid(context->ipaddr, context->netmask) ||
	    !wan_viptv_static_gateway_is_valid_or_empty(context->gateway))
		return EINVAL;
	values[0] = context->ipaddr;
	values[1] = context->netmask;
	values[2] = wan_viptv_static_gateway_is_present(context->gateway) ?
		context->gateway : "";

	return wan_dhcp_nvram_publish_values(names, values, 3);
}

static int
wan_viptv_static_clear_address(void *opaque)
{
	struct wan_viptv_static_start_context *context =
		(struct wan_viptv_static_start_context *)opaque;
	int status;

	if (!context || !context->ifname)
		return EINVAL;
	status = ifconfig(context->ifname, IFUP, "0.0.0.0", NULL);
	if (status != 0)
		logmessage(LOGNAME,
			   "failed to clear static IPTV address on %s after NVRAM publication failure (status=%d)",
			   context->ifname, status);
	return status;
}

static int
wan_viptv_static_add_default_route(void *opaque)
{
	struct wan_viptv_static_start_context *context =
		(struct wan_viptv_static_start_context *)opaque;

	if (!context || !context->ifname ||
	    !wan_viptv_static_gateway_is_present(context->gateway))
		return EINVAL;
	return route_status_idempotent_add(
		route_add(context->ifname, 10, "0.0.0.0",
			  context->gateway, "0.0.0.0"));
}

static int
wan_viptv_static_start_multicast(void *opaque)
{
	struct wan_viptv_static_start_context *context =
		(struct wan_viptv_static_start_context *)opaque;

	return start_igmpproxy(context->ifname);
}

static const struct wan_viptv_static_ops wan_viptv_static_start_ops = {
	wan_viptv_static_configure_address,
	wan_viptv_static_publish_snapshot,
	wan_viptv_static_clear_address,
	wan_viptv_static_add_default_route,
	wan_viptv_static_start_multicast
};

struct wan_viptv_dynamic_start_context {
	const char *ifname;
	int zeroconf;
	struct soft_bridge_other_entry *rollback_entry;
};

static int
wan_viptv_dynamic_start_callback(void *opaque)
{
	struct wan_viptv_dynamic_start_context *context =
		(struct wan_viptv_dynamic_start_context *)opaque;

	if (!context || !context->ifname || !context->ifname[0])
		return EINVAL;
	if (context->zeroconf)
		return start_zcip_viptv((char *)context->ifname);
	return start_udhcpc_viptv((char *)context->ifname);
}

static int
wan_viptv_dynamic_stop_callback(void *opaque)
{
	struct wan_viptv_dynamic_start_context *context =
		(struct wan_viptv_dynamic_start_context *)opaque;

	if (!context)
		return EINVAL;
	if (context->zeroconf) {
		char *services[] = { "zcip-viptv", NULL };
		/* Let the monitor drain its in-flight callback; never force-kill it. */
		return kill_services(services, 30, 0);
	}
	return stop_udhcpc_viptv_on_interface(context->ifname);
}

static int
wan_viptv_dynamic_rollback_callback(void *opaque)
{
	struct wan_viptv_dynamic_start_context *context =
		(struct wan_viptv_dynamic_start_context *)opaque;

	if (!context || !context->rollback_entry)
		return EINVAL;
	return rollback_viptv_vlan_setup(context->rollback_entry);
}

static const struct wan_viptv_dynamic_start_ops wan_viptv_dynamic_start_ops = {
	wan_viptv_dynamic_start_callback, wan_viptv_dynamic_stop_callback,
	wan_viptv_dynamic_rollback_callback
};

static int
launch_viptv_wan(void)
{
	struct nvram_transaction transaction;
	struct wan_vlan_nvram_snapshot snapshot;
	struct wan_viptv_config_snapshot config_snapshot;
	unsigned int snapshot_flags = WAN_VLAN_SNAPSHOT_INCLUDE_IPTV |
		WAN_VLAN_SNAPSHOT_INCLUDE_IPTV_PRIORITY;
	int vlan_vid[2], vlan_pri, pvid_wan = 0;
int need_pvid, ret;
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	int bridge_mode = SWAPI_WAN_BRIDGE_DISABLE;
	int bwan_isolation = SWAPI_WAN_BWAN_ISOLATION_NONE;
#endif
	int vlan_flags, vlan_exists, saved_errno, rollback_status;
	char viptv_ifname[24], viptv_addr[16], viptv_mask[16], viptv_gate[16];
	char viptv_iflast[24], vinet_iflast[24];
	struct soft_bridge_other_entry rollback_entry;
	struct wan_viptv_ifname_publish_context ifname_context;
	struct wan_viptv_old_vlan_context old_vlan_context;
	char old_vlan_ifname[24];
#if defined (USE_SINGLE_MAC)
	const char *ifname_wan_cpu = IFNAME_MAC;
#else
	const char *ifname_wan_cpu = IFNAME_MAC2;
#endif

#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	snapshot_flags |= WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE;
#endif
	ret = wan_vlan_nvram_snapshot_read(
		wan_vlan_nvram_snapshot_begin, wan_vlan_nvram_snapshot_get,
		wan_vlan_nvram_snapshot_end, &transaction,
		snapshot_flags, &snapshot);
	if (ret != 0) {
		RC_WAN_LOGMESSAGE(LOGNAME,
			   "cannot read IPTV VLAN configuration snapshot (status=%d)", ret);
		return ret;
	}
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	/*
	 * IPTV bridge membership and port isolation must be derived from the
	 * same NVRAM generation as the IPTV/CPU VLAN identifiers. Validate both
	 * before probing, removing or creating any VLAN interface.
	 */
	ret = rc_wan_nvram_int_range_status(
		0, snapshot.wan_bridge_mode, 0, 7,
		SWAPI_WAN_BRIDGE_DISABLE, &bridge_mode);
	if (ret != 0) {
		errno = ret;
		RC_WAN_LOGMESSAGE(LOGNAME,
			   "invalid WAN bridge selector in IPTV VLAN snapshot (status=%d)",
			   ret);
		return ret;
	}
	ret = rc_wan_nvram_int_range_status(
		0, snapshot.wan_bridge_isolation, 0, 2,
		SWAPI_WAN_BWAN_ISOLATION_NONE, &bwan_isolation);
	if (ret != 0) {
		errno = ret;
		RC_WAN_LOGMESSAGE(LOGNAME,
			   "invalid WAN bridge isolation in IPTV VLAN snapshot (status=%d)",
			   ret);
		return ret;
	}
#endif

	vlan_vid[0] = snapshot.vlan_vid_cpu;
	vlan_vid[1] = snapshot.vlan_vid_iptv;
	vlan_pri = snapshot.vlan_pri_iptv & 0x07;
	need_pvid = (!is_vlan_vid_valid(vlan_vid[0]) ||
		     !is_vlan_vid_valid(vlan_vid[1]));
	if (need_pvid) {
		pvid_wan = phy_vlan_pvid_wan_get();
		if (pvid_wan < 0 || !is_vlan_vid_valid(pvid_wan)) {
			ret = (pvid_wan < 0) ? pvid_wan : -EINVAL;
			RC_WAN_LOGMESSAGE(LOGNAME, "cannot configure IPTV VLANs: switch PVID read failed (%d)", pvid_wan);
			return ret;
		}
	}
	{
		int configured_vid = vlan_vid[0];
		ret = switch_status_resolve_vlan_vid(configured_vid,
						     is_vlan_vid_valid(configured_vid),
						     pvid_wan, is_vlan_vid_valid(pvid_wan),
						     &vlan_vid[0]);
		if (ret != 0)
			return ret;
	}
	{
		int configured_vid = vlan_vid[1];
		ret = switch_status_resolve_vlan_vid(configured_vid,
						     is_vlan_vid_valid(configured_vid),
						     pvid_wan, is_vlan_vid_valid(pvid_wan),
						     &vlan_vid[1]);
		if (ret != 0)
			return ret;
		if (!is_vlan_vid_valid(configured_vid))
			vlan_pri = 0;
	}
	ret = get_wan_unit_value_copy_status(0, "viflast",
					   vinet_iflast, sizeof(vinet_iflast));
	if (ret != 0)
		return ret;
	ret = rc_wan_nvram_copy_value(wan_nvram_checked_get_callback, NULL,
				      "viptv_ifname", viptv_iflast,
				      sizeof(viptv_iflast));
	if (ret != 0)
		return ret;

	if (vlan_vid[1] == vlan_vid[0]) {
		/* case1: CPU Internet tagged: n, CPU IPTV tagged: n */
		/* case2: CPU Internet tagged: y, CPU IPTV tagged: y (common VID) */
		if (*viptv_iflast && strcmp(viptv_iflast, vinet_iflast)) {
			ret = remove_vlan_iface(viptv_iflast);
			if (ret != 0)
				return ret;
		}
		viptv_ifname[0] = 0;
		ret = wan_viptv_ifname_publish_status(viptv_ifname);
		if (ret != 0)
			RC_WAN_LOGMESSAGE(LOGNAME,
				   "failed to clear IPTV VLAN interface identity (status=%d)",
				   ret);
		return ret;
	}

	/* case3: CPU Internet tagged: y, CPU IPTV tagged: y (different VID) */
	/* case4: CPU Internet tagged: n, CPU IPTV tagged: y (different VID) */
	/* case5: CPU Internet tagged: y, CPU IPTV tagged: n */
	ret = wan_viptv_config_snapshot_read(
		wan_vlan_nvram_snapshot_begin, wan_vlan_nvram_snapshot_get,
		wan_vlan_nvram_snapshot_end, &transaction, &config_snapshot);
	if (ret != 0) {
		RC_WAN_LOGMESSAGE(LOGNAME,
			   "cannot read IPTV address/MAC configuration snapshot (status=%d)", ret);
		return ret;
	}
	viptv_gate[0] = 0;
	if (config_snapshot.mode == 2) {
		if (!wan_viptv_static_address_is_valid(config_snapshot.address,
						       config_snapshot.netmask) ||
		    !wan_viptv_static_gateway_is_valid_or_empty(config_snapshot.gateway)) {
			RC_WAN_LOGMESSAGE(LOGNAME,
				   "rejecting non-unicast or non-literal static IPTV address, netmask or gateway");
			return EINVAL;
		}
		strcpy(viptv_addr, config_snapshot.address);
		strcpy(viptv_mask, config_snapshot.netmask);
		if (wan_viptv_static_gateway_is_present(config_snapshot.gateway))
			strcpy(viptv_gate, config_snapshot.gateway);
	}

	/* VLAN interface for IPTV */
	snprintf(viptv_ifname, sizeof(viptv_ifname), "%s.%d", ifname_wan_cpu, vlan_vid[1]);

	memset(&rollback_entry, 0, sizeof(rollback_entry));
	snprintf(rollback_entry.port_ifname, sizeof(rollback_entry.port_ifname),
		 "%s", viptv_ifname);
	vlan_flags = get_interface_flags(viptv_ifname);
	ret = vlan_interface_probe_result(vlan_flags, errno, &vlan_exists);
	if (ret != 0) {
		RC_WAN_LOGMESSAGE(LOGNAME,
			   "cannot inspect IPTV VLAN interface %s (status=%d)",
			   viptv_ifname, ret);
		return ret;
	}
	rollback_entry.port_vlan_existed = vlan_exists;
	rollback_entry.port_vlan_was_up =
		vlan_exists && ((vlan_flags & IFF_UP) != 0);


	/* Remove a no-longer-used VLAN without losing its recovery handle. */
	if (*viptv_iflast && strcmp(viptv_iflast, vinet_iflast) &&
	    strcmp(viptv_iflast, viptv_ifname)) {
		if (strchr(viptv_iflast, '.') != NULL) {
			if (strlen(viptv_iflast) >= sizeof(old_vlan_ifname))
				return ENAMETOOLONG;
			snprintf(old_vlan_ifname, sizeof(old_vlan_ifname), "%s",
				 viptv_iflast);
			old_vlan_context.ifname = old_vlan_ifname;
			ret = wan_viptv_ifname_remove_old_vlan(
				&wan_viptv_old_vlan_ops, &old_vlan_context);
			if (ret != 0)
				return ret;
		} else {
			ret = remove_vlan_iface(viptv_iflast);
			if (ret != 0)
				return ret;
		}
	}

	ret = create_vlan_iface_tracked(ifname_wan_cpu, vlan_vid[1], vlan_pri,
					1500, config_snapshot.hardware_address, 1,
					&rollback_entry.port_vlan_created);
	if (ret != 0) {
		saved_errno = errno;
		rollback_status = rollback_viptv_vlan_setup(&rollback_entry);
		if (rollback_status != 0)
			RC_WAN_LOGMESSAGE(LOGNAME, "IPTV VLAN creation rollback incomplete (status=%d)",
				   rollback_status);
		errno = saved_errno;
		return ret;
	}
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	if (bridge_mode != SWAPI_WAN_BRIDGE_DISABLE) {
		ret = config_soft_bridge_wan_internal(1, vlan_vid[1], vlan_pri,
						      viptv_ifname, config_snapshot.hardware_address,
						      1, bwan_isolation,
						      &rollback_entry.bridge);
		if (ret != 0) {
			saved_errno = errno;
			rollback_status = rollback_viptv_vlan_setup(&rollback_entry);
			if (rollback_status != 0)
				RC_WAN_LOGMESSAGE(LOGNAME, "IPTV VLAN/bridge rollback incomplete (status=%d)",
					   rollback_status);
			errno = saved_errno;
			return ret;
		}
		snprintf(viptv_ifname, sizeof(viptv_ifname), "%s%d", BRPREFIX_WAN, 1);
	}
#endif
	ret = set_interface_conf_int("ipv4", viptv_ifname, "rp_filter", 0);
	if (ret != 0) {
		saved_errno = errno;
		rollback_status = rollback_viptv_vlan_setup(&rollback_entry);
		if (rollback_status != 0)
			RC_WAN_LOGMESSAGE(LOGNAME, "IPTV interface setup rollback incomplete (status=%d)",
				   rollback_status);
		errno = saved_errno;
		return ret;
	}
	ifname_context.ifname = viptv_ifname;
	ifname_context.rollback_entry = &rollback_entry;
	ret = wan_viptv_ifname_publish_or_rollback(
		&wan_viptv_ifname_publish_ops, &ifname_context);
	if (ret != 0) {
		RC_WAN_LOGMESSAGE(LOGNAME,
			   "cannot publish IPTV VLAN interface identity on %s; VLAN rollback attempted (status=%d)",
			   viptv_ifname, ret);
		return ret;
	}

	if (config_snapshot.mode == 2) {
		struct wan_viptv_static_start_context context;
		context.ifname = viptv_ifname;
		context.ipaddr = viptv_addr;
		context.netmask = viptv_mask;
		context.gateway = viptv_gate;
		ret = wan_viptv_static_start(wan_viptv_static_gateway_is_present(viptv_gate),
					     &wan_viptv_static_start_ops, &context);
		if (ret != 0)
			RC_WAN_LOGMESSAGE(LOGNAME, "static IPTV startup incomplete on %s (error=%d)",
				   viptv_ifname, ret);
		else
			RC_WAN_LOGMESSAGE(LOGNAME, "%s %s (%s)", "IPTV MAN", "up", viptv_ifname);
		return ret;
	} else {
		struct wan_viptv_dynamic_start_context dynamic_context;
		struct wan_viptv_dynamic_start_result dynamic_result;

		dynamic_context.ifname = viptv_ifname;
		dynamic_context.zeroconf = (config_snapshot.mode == 1);
		dynamic_context.rollback_entry = &rollback_entry;
		ret = wan_viptv_dynamic_start_with_rollback(
			&wan_viptv_dynamic_start_ops, &dynamic_context,
			&dynamic_result);
		if (ret != 0) {
			RC_WAN_LOGMESSAGE(LOGNAME,
				   "%s IPTV client startup failed on %s (status=%d)",
				   dynamic_context.zeroconf ? "ZeroConf" : "DHCP",
				   viptv_ifname, ret);
			if (dynamic_result.stop_status != 0) {
				RC_WAN_LOGMESSAGE(LOGNAME,
					   "IPTV client stop is unconfirmed (status=%d errno=%d); retaining VLAN recovery identity",
					   dynamic_result.stop_status,
					   dynamic_result.stop_errno);
			} else if (dynamic_result.rollback_status != 0) {
				RC_WAN_LOGMESSAGE(LOGNAME,
					   "IPTV VLAN rollback after client startup failure is incomplete (status=%d errno=%d)",
					   dynamic_result.rollback_status,
					   dynamic_result.rollback_errno);
			}
		}
	}
	return ret;
}
#undef RC_WAN_LOGMESSAGE


static int
wan_apcli_wait_status_if_needed(char *ifname)
{
	int wait_status;

	if (!ifname || !*ifname)
		return EINVAL;
	if (!is_man_wisp(ifname))
		return 0;

	wait_status = rc_wan_apcli_wait_status(wait_apcli_connected(ifname, 3));
	if (wait_status != 0)
		logmessage(LOGNAME,
			   "AP-client WAN interface %s did not associate before protocol startup (status=%d)",
			   ifname, wait_status);
	return wait_status;
}

static int man_up_internal(char *, int, int, int *);

static int
launch_wanx(char *man_ifname, int unit, int wait_dhcpc, int use_zcip,
	    const struct wan_ipv4_startup_snapshot *startup_snapshot)
{
	int launch_status = 0;
	int launch_failure_errno = 0;
	int man_mtu = 0;
	int snapshot_status, publish_status;
#if defined (USE_IPV6)
	int ipv6_type_status, ipv6_is_sit;
	int ipv6_if_status, ipv6_is_ppp;
	int static_man_mtu_status = 0;
#endif
	char man_addr_storage[16], man_mask_storage[16], lan_addr[16], lan_mask[16];
	char *man_addr = man_addr_storage, *man_mask = man_mask_storage;

	if (!startup_snapshot || !startup_snapshot->proto[0] ||
	    !startup_snapshot->ifname[0]) {
		errno = EINVAL;
		return EINVAL;
	}

	snapshot_status = wan_static_ipv4_snapshot(
		unit, "man_ipaddr", "man_netmask",
		startup_snapshot,
		man_addr_storage, sizeof(man_addr_storage),
		man_mask_storage, sizeof(man_mask_storage),
		lan_addr, sizeof(lan_addr), lan_mask, sizeof(lan_mask),
		&man_mtu);
	if (snapshot_status != 0) {
		logmessage(LOGNAME,
			   "cannot snapshot MAN MTU/IPv4 configuration on %s (status=%d)",
			   man_ifname, snapshot_status);
		launch_status = route_status_accumulate(launch_status, snapshot_status);
		publish_status = wan_nvram_int_temp_status("wanx_err", 1);
		launch_status = route_status_accumulate(launch_status, publish_status);
		if (publish_status != 0)
			logmessage(LOGNAME,
				   "cannot publish MAN error state after IPv4 snapshot failure (status=%d)",
				   publish_status);
		return launch_status;
	}

	if (!dhcp_wan_manual_endpoint_address_is_valid(man_addr))
		man_addr = "0.0.0.0";

	if (!dhcp_lease_netmask_is_valid(man_mask))
		man_mask = NULL;


	if (use_zcip || !dhcp_wan_manual_endpoint_address_is_valid(man_addr)) {
		/* PPPoE connection not needed WAN physical address first, skip wait DHCP lease */
		/* PPTP and L2TP needed WAN physical first for create VPN tunnel, wait DHCP lease */
		if (!use_zcip) {
			errno = 0;
			launch_status = start_udhcpc_wan(man_ifname, unit, wait_dhcpc);
			launch_failure_errno = rc_service_start_first_negative_errno(
				0, 0, launch_status, errno);

			/* add delay 2s after eth3 up: gethostbyname delay issue (L2TP/PPTP) */
			if (wait_dhcpc && launch_status == 0 &&
			    service_wait_seconds(2) != 0) {
				launch_status = errno > 0 ? errno : EIO;
				logmessage(LOGNAME, "WAN DHCP settling wait failed on %s (status=%d)",
					   man_ifname, launch_status);
			}
		} else {
			errno = 0;
			launch_status = start_zcip_wan(man_ifname);
			launch_failure_errno = rc_service_start_first_negative_errno(
				0, 0, launch_status, errno);
		}
	} else {
		int man_err = 0, gateway_route_status = 0, route_status, address_status, mtu_status = 0;
		
		if (!dhcp_wan_manual_endpoint_tuple_is_valid(man_addr, man_mask)) {
			man_err = 1;
			launch_status = EINVAL;
			logmessage(LOGNAME, "invalid static WAN IPv4 address or netmask on %s",
				   man_ifname);
		} else if (is_same_subnet2(man_addr, lan_addr, man_mask, lan_mask)) {
			man_err = 1;
			launch_status = EINVAL;
			
			logmessage(LOGNAME, "%s (%s) ERROR! Static IP [%s/%s] in LAN subnet [%s/%s]!",
				"MAN", man_ifname, man_addr, man_mask, lan_addr, lan_mask);
		} else {
			if (man_mtu >= 1300 && man_mtu < 1500) {
				errno = 0;
				mtu_status = set_interface_mtu(man_ifname, man_mtu);
				launch_failure_errno = rc_service_start_first_negative_errno(
					launch_status, launch_failure_errno, mtu_status, errno);
				if (mtu_status != 0) {
					/* The MAN error flag also drives the visible wanx_err state. */
					man_err = 1;
					launch_status = route_status_accumulate(
						launch_status, mtu_status);
					logmessage(LOGNAME, "MAN interface %s MTU setup incomplete (status=%d)",
						   man_ifname, mtu_status);
				}
			}
	#if defined (USE_IPV6)
			static_man_mtu_status = mtu_status;
	#endif
			/*
			 * A configured MAN MTU is part of the static address transaction:
			 * never expose an address or routes when that MTU was not applied.
			 */
			if (wan_static_man_address_setup_allowed(mtu_status)) {
				errno = 0;
				address_status = ifconfig(man_ifname, IFUP, man_addr, man_mask);
				launch_failure_errno = rc_service_start_first_negative_errno(
					launch_status, launch_failure_errno, address_status, errno);
				if (address_status != 0) {
					man_err = 1;
					launch_status = route_status_accumulate(launch_status, address_status);
					logmessage(LOGNAME, "failed to configure static WAN address on %s (status=%d)",
						   man_ifname, address_status);
				} else {
					errno = 0;
					route_status = man_up_internal(man_ifname, unit, 1, &gateway_route_status);
					launch_failure_errno = rc_service_start_first_negative_errno(
						launch_status, launch_failure_errno, route_status, errno);
					if (route_status != 0) {
						man_err = 1;
						logmessage(LOGNAME, "MAN route setup incomplete on %s (error=%d)",
							   man_ifname, route_status);
					}
					launch_status = route_status_accumulate(launch_status, route_status);
					if (gateway_route_status != 0) {
						man_err = 1;
						launch_status = route_status_accumulate(launch_status, gateway_route_status);
					}
				}
			}
		}
		
		publish_status = wan_nvram_int_temp_status("wanx_err", man_err);
		launch_status = route_status_accumulate(launch_status, publish_status);
		if (publish_status != 0)
			logmessage(LOGNAME,
				   "cannot publish static WAN error state (status=%d)",
				   publish_status);
	}

#if defined (USE_IPV6)
	errno = 0;
	ipv6_type_status = is_wan_ipv6_type_sit_status(&ipv6_is_sit);
	launch_failure_errno = rc_service_start_first_negative_errno(
		launch_status, launch_failure_errno, ipv6_type_status, errno);
	if (ipv6_type_status != 0) {
		launch_status = route_status_accumulate(launch_status, ipv6_type_status);
		logmessage(LOGNAME,
			   "cannot determine WAN IPv6 transport for %s (status=%d)",
			   man_ifname, ipv6_type_status);
	} else if (ipv6_is_sit < 0) {
		int ipv6_status;

		errno = 0;
		ipv6_status = wan6_up(man_ifname, unit);
		launch_failure_errno = rc_service_start_first_negative_errno(
			launch_status, launch_failure_errno, ipv6_status, errno);
		if (ipv6_status != 0)
			logmessage(LOGNAME, "WAN IPv6 disabled-state cleanup incomplete on %s (status=%d)",
				   man_ifname, ipv6_status);
		launch_status = route_status_accumulate(launch_status, ipv6_status);
	} else if (ipv6_is_sit == 0) {
		errno = 0;
		ipv6_if_status = is_wan_ipv6_if_ppp_status(&ipv6_is_ppp);
		launch_failure_errno = rc_service_start_first_negative_errno(
			launch_status, launch_failure_errno, ipv6_if_status, errno);
		if (ipv6_if_status != 0) {
			launch_status = route_status_accumulate(launch_status, ipv6_if_status);
			logmessage(LOGNAME,
				   "cannot determine WAN IPv6 PPP interface selection for %s (status=%d)",
				   man_ifname, ipv6_if_status);
		} else if (!ipv6_is_ppp &&
			   wan_static_man_address_setup_allowed(static_man_mtu_status)) {
			int ipv6_status;

		errno = 0;
		ipv6_status = wan6_up(man_ifname, unit);
		launch_failure_errno = rc_service_start_first_negative_errno(
			launch_status, launch_failure_errno, ipv6_status, errno);
			if (ipv6_status != 0)
				logmessage(LOGNAME, "WAN physical IPv6 setup incomplete on %s (status=%d)",
					   man_ifname, ipv6_status);
			launch_status = route_status_accumulate(launch_status, ipv6_status);
		} else if (!ipv6_is_ppp) {
			logmessage(LOGNAME,
				   "skipping WAN IPv6 activation on %s because static MAN MTU setup failed (status=%d)",
				   man_ifname, static_man_mtu_status);
		}
	}
#endif

	if (launch_status < 0 && launch_failure_errno > 0)
		rc_service_lifecycle_restore_errno(launch_failure_errno);
	return launch_status;
}

static int
wait_ppp_up(char *ppp_ifname, int unit)
{
	int timeout, sockfd, route_status;
	int interface_status, failure_status, socket_status;
	int address_result, address_errno, address_status, address_present;
	int peer_result, peer_errno, peer_status;
	struct ifreq ifr;
	struct rc_wan_nvram_value ppp_snapshot_values[3];
	const char *ppp_mask;
	char ppp_addr[16], ppp_gate[16];

	/* Wait for pppX to be created */
	timeout = 5;
	while ((interface_status = ifconfig(ppp_ifname, IFUP, NULL, NULL)) != 0) {
		/* Six failed probes (five one-second waits) mean the interface never appeared. */
		if (timeout-- <= 0) {
			failure_status = (interface_status < 0 && errno != 0) ?
				errno : interface_status;
			logmessage(LOGNAME, "PPP interface %s did not appear before startup timeout (status=%d)",
				   ppp_ifname, failure_status);
			return failure_status;
		}
		if (service_wait_seconds(1) != 0) {
			failure_status = errno > 0 ? errno : EIO;
			logmessage(LOGNAME, "PPP interface %s startup wait failed (status=%d)",
				   ppp_ifname, failure_status);
			return failure_status;
		}
	}

	/* Retrieve IP info */
	if ((sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_RAW)) < 0) {
		socket_status = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot inspect demand PPP interface %s (errno=%d)",
			   ppp_ifname, socket_status);
		return socket_status;
	}

	/* Refresh the full PPP runtime tuple; never leave a previous session's fields. */
	ppp_addr[0] = '\0';
	ppp_gate[0] = '\0';
	ppp_mask = "0.0.0.0";
	strncpy(ifr.ifr_name, ppp_ifname, IFNAMSIZ);

	/*
	 * Linux 4.4 returns EADDRNOTAVAIL while demand PPP exists but IPCP has not
	 * assigned its local IPv4 address. Preserve every other ioctl error:
	 * treating EIO/EPERM/ENODEV as an empty address would publish false state.
	 */
	errno = 0;
	address_result = ioctl(sockfd, SIOCGIFADDR, &ifr);
	address_errno = errno;
	address_status = ppp_demand_local_address_status(
		address_result, address_errno, &address_present);
	if (address_status != 0) {
		close(sockfd);
		errno = address_status;
		logmessage(LOGNAME,
			   "cannot inspect demand PPP local IPv4 address on %s (errno=%d)",
			   ppp_ifname, address_status);
		return address_status;
	}

	if (address_present) {
		snprintf(ppp_addr, sizeof(ppp_addr), "%s",
			 inet_ntoa(sin_addr(&ifr.ifr_addr)));
		ppp_mask = "255.255.255.255";

		/* A failed peer probe after local-address success is an incomplete tuple. */
		errno = 0;
		peer_result = ioctl(sockfd, SIOCGIFDSTADDR, &ifr);
		peer_errno = errno;
		peer_status = ppp_demand_peer_address_status(peer_result, peer_errno);
		if (peer_status != 0) {
			close(sockfd);
			errno = peer_status;
			logmessage(LOGNAME,
				   "cannot inspect demand PPP peer IPv4 address on %s (errno=%d)",
				   ppp_ifname, peer_status);
			return peer_status;
		}
		snprintf(ppp_gate, sizeof(ppp_gate), "%s",
			 inet_ntoa(sin_addr(&ifr.ifr_dstaddr)));
	} else {
		/* Only confirmed EADDRNOTAVAIL keeps the pre-IPCP empty-tuple behavior. */
		errno = 0;
		snprintf(ppp_addr, sizeof(ppp_addr), "%s", "0.0.0.0");
	}

	ppp_snapshot_values[0].param_name = "ipaddr";
	ppp_snapshot_values[0].value = ppp_addr;
	ppp_snapshot_values[1].param_name = "netmask";
	ppp_snapshot_values[1].value = ppp_mask;
	ppp_snapshot_values[2].param_name = "gateway";
	ppp_snapshot_values[2].value = ppp_gate;
	route_status = rc_wan_nvram_set_required_values(
		ppp_snapshot_values, 3, set_wan_unit_value_status_callback, &unit);
	close(sockfd);
	if (route_status != 0) {
		logmessage(LOGNAME,
			   "failed to publish complete PPP runtime address snapshot on %s (status=%d)",
			   ppp_ifname, route_status);
		return route_status;
	}

	/* Preset routes so that traffic can be sent to proper pppx even before the link is brought up. */
	route_status = preset_wan_ppp_routes(ppp_ifname, unit);
	if (!route_status_demand_ready(route_status)) {
		logmessage(LOGNAME, "PPP demand route preinstallation incomplete on %s (status=%d)",
			   ppp_ifname, route_status);
		/*
		 * A failed batch can still have installed some routes. Do not blindly
		 * delete the configured set: EEXIST-normalized entries may predate this
		 * attempt. Demand pppd remains persistent; a later ip-up callback retries
		 * wan_up() route setup after start_wan() restores physical WAN publication.
		 */
		return route_status ? route_status : EIO;
	}

	/* Stimulate link up */
	if (dhcp_lease_ipv4_gateway_is_valid(ppp_gate))
		eval("ping", "-c1", ppp_gate);

	return 0;
}

static int
restore_wan_after_ppp_start_failure(int unit, char *wan_ifname)
{
	int upnp_status, firewall_status, nvram_status;

	/* Restore the physical path while demand PPP is unavailable. A later
	 * successful ip-up callback may switch the active WAN back to ppp0. */
	upnp_status = check_upnp_wanif_changed(wan_ifname);
	if (upnp_status != 0) {
		logmessage(LOGNAME, "cannot restore WAN after PPP start failure: miniupnpd did not stop (status=%d)",
			   upnp_status);
		return upnp_status;
	}
	nvram_status = set_wan_unit_value_status(unit, "ifname_t", wan_ifname);
	if (nvram_status != 0) {
		errno = nvram_status;
		logmessage(LOGNAME, "cannot publish physical WAN interface %s after PPP start failure (status=%d)",
			   wan_ifname, nvram_status);
		return nvram_status;
	}
	firewall_status = start_firewall_ex();
	if (firewall_status != 0)
		logmessage(LOGNAME, "cannot restore WAN firewall after PPP start failure (status=%d)",
			   firewall_status);
	return firewall_status;
}


static int
restore_wan_after_firewall_failure(int unit, char *wan_ifname)
{
	int wan_error_status, restore_status, down_status, result_status;

	/* Every caller is aborting this WAN unit; don't leave a stale healthy flag. */
	wan_error_status = set_wan_unit_error_status(unit, 1);
	restore_status = restore_wan_after_ppp_start_failure(unit, wan_ifname);
	result_status = rc_first_service_start_status(wan_error_status, restore_status);
	if (restore_status == 0)
		return result_status;

	/*
	 * A stale or partial firewall is not sufficient to expose the WAN. If
	 * rebuilding the physical-WAN policy also fails, take that interface down.
	 */
	down_status = ifconfig(wan_ifname, 0, NULL, NULL);
	if (down_status != 0)
		logmessage(LOGNAME, "failed to keep physical WAN interface %s down after firewall recovery failure (status=%d)",
			   wan_ifname, down_status);
	return rc_first_service_start_status(result_status, down_status);
}

static const char *const wan_callback_link_paths[] = {
 "/tmp/ppp/ip-up", "/tmp/ppp/ip-down",
 SCRIPT_UDHCPC_WAN, SCRIPT_UDHCPC_VIPTV, SCRIPT_ZCIP_WAN,
 SCRIPT_ZCIP_VIPTV, SCRIPT_WPACLI_WAN,
#if defined (USE_IPV6)
 "/tmp/ppp/ipv6-up", "/tmp/ppp/ipv6-down", SCRIPT_DHCP6C_WAN,
#endif
};
#define WAN_CALLBACK_LINK_COUNT (sizeof(wan_callback_link_paths)/sizeof(wan_callback_link_paths[0]))
static int
create_cb_links(void)
{
 unsigned char created[WAN_CALLBACK_LINK_COUNT];size_t i;int saved_errno;
 memset(created,0,sizeof(created));
 if(ppp_callback_link_directory_ready("/tmp")!=0||
    ppp_options_directory_ready("/tmp/ppp")!=0||
    ppp_options_directory_ready(PPP_PEERS_DIR)!=0){
  saved_errno=errno?errno:EPERM;
  logmessage(LOGNAME,"refusing WAN startup: unsafe shared tmp/PPP callback/peer directory (errno=%d)",saved_errno);
  errno=saved_errno;return -1;
 }
 for(i=0;i<WAN_CALLBACK_LINK_COUNT;++i){
  if(ppp_callback_link_ensure("/sbin/rc",wan_callback_link_paths[i],&created[i])!=0){
   saved_errno=errno?errno:EIO;
   logmessage(LOGNAME,"refusing WAN startup: cannot publish trusted callback link %s (errno=%d)",wan_callback_link_paths[i],saved_errno);
   while(i>0){
    int rollback_errno;--i;
    if(created[i]&&ppp_callback_link_remove("/sbin/rc",wan_callback_link_paths[i])!=0){
     rollback_errno=errno?errno:EIO;
     logmessage(LOGNAME,"cannot roll back callback link %s after startup abort (errno=%d)",wan_callback_link_paths[i],rollback_errno);
    }
   }
   errno=saved_errno;return -1;
  }
 }
 return 0;
}
static int
remove_cb_links(int remove_wpacli)
{
 size_t i;int first_error=0;
 for(i=0;i<WAN_CALLBACK_LINK_COUNT;++i){
  if(!remove_wpacli&&
     strcmp(wan_callback_link_paths[i],SCRIPT_WPACLI_WAN)==0)
   continue;
  if(ppp_callback_link_remove("/sbin/rc",wan_callback_link_paths[i])!=0){
   int remove_errno=errno?errno:EIO;
   if(first_error==0)first_error=remove_errno;
   logmessage(LOGNAME,"cannot safely remove WAN callback link %s (errno=%d)",wan_callback_link_paths[i],remove_errno);
  }
 }
 if(first_error){errno=first_error;return first_error;}
 return 0;
}

static int
wan_up_internal_with_route_status(char *, int, int, int *);
static int
wan_down_internal(char *, int, int, int);

/*
 * reset_wan_vars_status() clears the prior error marker before staging the
 * next WAN attempt. Any pre-unit startup abort must republish err=1, or the
 * UI and retry logic can mistake an unstarted WAN for a healthy connection.
 */
static int
wan_start_abort_with_error_state(int failure_status)
{
	int failure_errno, publish_status, status;

	if (failure_status == 0)
		failure_status = EIO;
	/* Capture before the NVRAM write/logging path can overwrite errno. */
	failure_errno = rc_service_start_status_errno(failure_status, errno);
	publish_status = set_wan_unit_error_status(0, 1);
	status = rc_first_service_start_status(failure_status, publish_status);
	rc_service_lifecycle_restore_errno(failure_errno);
	return status;
}

static int
wan_start_abort_with_remote_service_status(int failure_status,
					   int *remote_service_status_out)
{
	int status = wan_start_abort_with_error_state(failure_status);

	if (remote_service_status_out)
		*remote_service_status_out = status;
	return status;
}

static int
start_wan_internal(int *remote_service_status_out)
{
	int unit, wan_proto, wan_mtu;
	int vlan_result, mtu_status, interface_status, interface_cleanup_status;
	int cleanup_status;
	int callback_status;
	int config_failure_errno, abort_status;
	int static_address_clear_status;
	int wan_start_status = 0, wan_up_status, wan_route_status = 0, sysctl_status;
	int remote_service_status = 0, remote_service_status_ready = 0;
	int resolver_refresh_status;
	int wan_interface_configured = 0;
	int tcp_syncookies_enabled = 0;
	int tcp_syncookies_status = 0;
	int syncookies_read_result, syncookies_read_errno;
	int nvram_status, ifname_status;
	char *syncookies_value = NULL;
	struct wan_ipv4_startup_snapshot startup_snapshot;
	int wan_start_failure_errno = 0;
#if defined (USE_IPV6)
	int ipv6_type_status, ipv6_is_sit;
	int ipv6_if_status, ipv6_is_ppp;
	int static_ipoe_mtu_status = 0;
#endif
	char wan_ifname[16], wan_ifname_nvram[16];

	/* Revalidate router mode before any WAN sysctl, callback, VLAN or route
	 * side effects. The selector and WAN parameters share one NVRAM generation. */
	nvram_status = wan_ipv4_startup_snapshot_read(0, &startup_snapshot);
	if (nvram_status != 0) {
		errno = nvram_status;
		logmessage(LOGNAME,
			   "aborting WAN startup because coherent route/WAN configuration could not be read (status=%d)",
			   nvram_status);
		return wan_start_abort_with_remote_service_status(
			nvram_status, remote_service_status_out);
	}
	if (startup_snapshot.is_ap_mode) {
		errno = EAGAIN;
		logmessage(LOGNAME,
			   "aborting stale WAN startup request because NVRAM selects AP/bridge mode");
		return wan_start_abort_with_remote_service_status(
			EAGAIN, remote_service_status_out);
	}

	if (wan_vars_reset_status != 0) {
		wan_start_status = wan_vars_reset_status;
		logmessage(LOGNAME,
			   "aborting WAN startup because configured WAN protocol staging failed (status=%d)",
			   wan_start_status);
		return wan_start_abort_with_remote_service_status(wan_start_status, remote_service_status_out);
	}

	/* Read and validate the security policy before any WAN setup side effects. */
	errno = 0;
	syncookies_read_result = nvram_get_checked("fw_syn_cook", &syncookies_value);
	syncookies_read_errno = errno;
	nvram_status = rc_network_sysctl_parse_syncookies_status(
		syncookies_read_result, syncookies_read_errno,
		syncookies_value, &tcp_syncookies_enabled);
	if (nvram_status != 0) {
		logmessage(LOGNAME,
			   "aborting WAN startup: TCP SYN-cookie setting is invalid or unavailable (status=%d)",
			   nvram_status);
		abort_status = wan_start_abort_with_remote_service_status(
			nvram_status, remote_service_status_out);
		errno = nvram_status;
		return abort_status;
	}
	errno = 0;
	sysctl_status = set_tcp_syncookies(tcp_syncookies_enabled, &tcp_syncookies_status);
	wan_start_failure_errno = rc_service_start_first_negative_errno(
		wan_start_status, wan_start_failure_errno, sysctl_status, errno);
	if (sysctl_status != 0)
		logmessage(LOGNAME, "WAN TCP/ICMP security sysctl configuration failed (status=%d)",
			   sysctl_status);
	wan_start_status = rc_first_service_start_status(wan_start_status, sysctl_status);
	if (!rc_network_sysctl_tcp_syncookies_allows_wan(
		tcp_syncookies_enabled, tcp_syncookies_status)) {
		logmessage(LOGNAME,
			   "aborting WAN startup: configured TCP SYN cookies could not be applied (status=%d)",
			   tcp_syncookies_status);
		abort_status = wan_start_abort_with_remote_service_status(
			rc_first_service_start_status(wan_start_status, tcp_syncookies_status),
			remote_service_status_out);
		if (wan_start_status < 0 && wan_start_failure_errno > 0)
			rc_service_lifecycle_restore_errno(wan_start_failure_errno);
		return abort_status;
	}

	/* Secure PPP callback/peer storage before publishing callback links. */
	if (create_cb_links() != 0) {
		callback_status = errno ? errno : EIO;
		wan_start_status = rc_first_service_start_status(
			wan_start_status, callback_status);
		logmessage(LOGNAME, "aborting WAN startup: PPP callback/peer directory setup failed (errno=%d)",
			   callback_status);
		return wan_start_abort_with_remote_service_status(wan_start_status, remote_service_status_out);
	}

	errno = 0;
	vlan_result = config_vinet_wan();
	if (vlan_result != 0) {
		config_failure_errno = rc_service_start_status_errno(vlan_result, errno);
		wan_start_status = rc_first_service_start_status(
			wan_start_status, vlan_result);
		logmessage(LOGNAME, "aborting WAN startup: WAN VLAN configuration failed (%d)", vlan_result);
		cleanup_status = remove_cb_links(1);
		if (cleanup_status != 0)
			logmessage(LOGNAME, "WAN startup callback cleanup incomplete (status=%d)", cleanup_status);
		abort_status = wan_start_abort_with_remote_service_status(
			wan_start_status, remote_service_status_out);
		rc_service_lifecycle_restore_errno(config_failure_errno);
		return abort_status;
	}

	/*
	 * Resolve the old physical WAN interface before starting an IPTV
	 * DHCP/ZeroConf client. On migration failure, leave no client running
	 * against an interface whose address/administrative state is unknown.
	 */
	errno = 0;
	vlan_result = config_apcli_wisp();
	if (vlan_result != 0) {
		config_failure_errno = rc_service_start_status_errno(vlan_result, errno);
		wan_start_status = rc_first_service_start_status(
			wan_start_status, vlan_result);
		logmessage(LOGNAME, "aborting WAN startup: AP-client WISP migration failed (status=%d)",
			   vlan_result);
		cleanup_status = remove_cb_links(1);
		if (cleanup_status != 0)
			logmessage(LOGNAME, "WAN startup callback cleanup incomplete (status=%d)", cleanup_status);
		abort_status = wan_start_abort_with_remote_service_status(
			wan_start_status, remote_service_status_out);
		rc_service_lifecycle_restore_errno(config_failure_errno);
		return abort_status;
	}

	errno = 0;
	vlan_result = launch_viptv_wan();
	wan_start_failure_errno = rc_service_start_first_negative_errno(
		wan_start_status, wan_start_failure_errno, vlan_result, errno);
	if (vlan_result != 0) {
		wan_start_status = rc_first_service_start_status(
			wan_start_status, vlan_result);
		logmessage(LOGNAME, "IPTV VLAN or service setup incomplete (error=%d)", vlan_result);
	}

	vlan_result = reload_nat_modules();
	if (vlan_result != 0) {
		wan_start_status = rc_first_service_start_status(
			wan_start_status, vlan_result);
		logmessage(LOGNAME, "NAT helper or acceleration setup incomplete (status=%d); continuing WAN startup",
			   vlan_result);
	}

	resolver_refresh_status = refresh_resolvconf_nonfatal("WAN startup", 1);
	wan_start_status = rc_first_service_start_status(
		wan_start_status, resolver_refresh_status);

	errno = 0;
	sysctl_status = set_nf_conntrack();
	wan_start_failure_errno = rc_service_start_first_negative_errno(
		wan_start_status, wan_start_failure_errno, sysctl_status, errno);
	if (sysctl_status != 0)
		logmessage(LOGNAME, "WAN conntrack limit configuration failed (status=%d)",
			   sysctl_status);
	wan_start_status = rc_first_service_start_status(wan_start_status, sysctl_status);


	errno = 0;
	sysctl_status = set_igmp_mld_version();
	wan_start_failure_errno = rc_service_start_first_negative_errno(
		wan_start_status, wan_start_failure_errno, sysctl_status, errno);
	if (sysctl_status != 0)
		logmessage(LOGNAME, "WAN IGMP/MLD version sysctl configuration failed (status=%d)",
			   sysctl_status);
	wan_start_status = rc_first_service_start_status(wan_start_status, sysctl_status);

	/* DI wakeup after 60 secs; retain launch/inventory/signal errors. */
	sysctl_status = notify_run_detect_internet(60);
	if (sysctl_status != 0)
		logmessage(LOGNAME, "Internet monitor startup incomplete (status=%d)", sysctl_status);
	wan_start_status = rc_first_service_start_status(wan_start_status, sysctl_status);

	/* Start each configured and enabled wan connection and its undelying i/f */
	for (unit = 0; unit < 1; unit++)
	{
		int static_address_cleanup_failed = 0;
#if defined (USE_IPV6)
		static_ipoe_mtu_status = 0;
#endif
		/*
		 * Read protocol, interface and mode-dependent settings from one
		 * NVRAM generation; independent reads can mix concurrent updates.
		 */
		nvram_status = wan_ipv4_startup_protocol_parse(
			startup_snapshot.proto, IPV4_WAN_PROTO_PPPOE,
			IPV4_WAN_PROTO_PPTP, IPV4_WAN_PROTO_L2TP,
			IPV4_WAN_PROTO_IPOE_DHCP,
			IPV4_WAN_PROTO_IPOE_STATIC, &wan_proto);
		if (nvram_status != 0) {
			wan_start_status = rc_first_service_start_status(
				wan_start_status, nvram_status);
			logmessage(LOGNAME,
				   "aborting WAN setup for unit %d: cannot read coherent startup configuration (status=%d)",
				   unit, nvram_status);
			vlan_result = set_wan_unit_error_status(unit, 1);
			wan_start_status = rc_first_service_start_status(
				wan_start_status, vlan_result);
			continue;
		}
		
		/*
		 * Do not let nvram_safe_get() turn a temporary NVRAM read/close error
		 * into an empty interface name and a successful no-op WAN startup.
		 * Preserve the legacy empty/unconfigured interface behavior, but make
		 * backend errors and invalid interface tokens visible to PID 1.
		 */
		ifname_status = rc_wan_nvram_copy_text(
			startup_snapshot.ifname, wan_ifname_nvram,
			sizeof(wan_ifname_nvram));
		if (ifname_status != 0) {
			wan_start_status = rc_first_service_start_status(
				wan_start_status, ifname_status);
			logmessage(LOGNAME,
				   "aborting WAN setup for unit %d: cannot read configured interface name (status=%d)",
				   unit, ifname_status);
			
			vlan_result = set_wan_unit_error_status(unit, 1);
			wan_start_status = rc_first_service_start_status(
				wan_start_status, vlan_result);
			continue;
		}
		if (!wan_ifname_nvram[0])
			continue;
		ifname_status = wan_ifname_copy(
			wan_ifname, sizeof(wan_ifname), wan_ifname_nvram);
		if (ifname_status != 0) {
			wan_start_status = rc_first_service_start_status(
				wan_start_status, ifname_status);
			logmessage(LOGNAME,
				   "aborting WAN setup for unit %d: invalid configured interface name (status=%d)",
				   unit, ifname_status);
			
			vlan_result = set_wan_unit_error_status(unit, 1);
			wan_start_status = rc_first_service_start_status(
				wan_start_status, vlan_result);
			continue;
		}
		/* A valid interface is required before remote listeners can be authorized. */
		wan_interface_configured = 1;

		
		/* Read the configured MTU before applying the physical default. */
		wan_mtu = startup_snapshot.mtu;

		/*
		 * Static IPoE applies its requested MTU later, immediately before
		 * publishing the address. Do not let a redundant 1500-byte request
		 * mask a successful configured MTU or report a false startup error.
		 */
		if (wan_default_mtu_should_be_set(
			wan_proto == IPV4_WAN_PROTO_IPOE_STATIC, wan_mtu)) {
			errno = 0;
			mtu_status = set_interface_mtu(wan_ifname, 1500);
			wan_start_failure_errno = rc_service_start_first_negative_errno(
				wan_start_status, wan_start_failure_errno, mtu_status, errno);
			if (mtu_status != 0) {
				wan_start_status = rc_first_service_start_status(
					wan_start_status, mtu_status);
				logmessage(LOGNAME, "WAN interface %s default MTU setup incomplete (status=%d)",
					   wan_ifname, mtu_status);
			}
		}
		errno = 0;
		interface_status = ifconfig(wan_ifname, IFUP, "0.0.0.0", NULL);
		wan_start_failure_errno = rc_service_start_first_negative_errno(
			wan_start_status, wan_start_failure_errno, interface_status, errno);
		if (interface_status != 0) {
			wan_start_status = rc_first_service_start_status(
				wan_start_status, interface_status);
			logmessage(LOGNAME, "aborting WAN startup for unit %d: failed to bring up physical interface %s (status=%d)",
				   unit, wan_ifname, interface_status);
			/* This early exit bypasses the protocol-specific WAN error update. */
			vlan_result = set_wan_unit_error_status(unit, 1);
			wan_start_status = rc_first_service_start_status(
				wan_start_status, vlan_result);
			interface_cleanup_status = ifconfig(wan_ifname, 0, NULL, NULL);
			if (interface_cleanup_status != 0) {
				wan_start_status = rc_first_service_start_status(
					wan_start_status, interface_cleanup_status);
				logmessage(LOGNAME, "failed to keep physical WAN interface %s down after startup failure (status=%d)",
					   wan_ifname, interface_cleanup_status);
			}
			continue;
		}
		
		/* Perform AP-client reconnect and retain driver command failures. */
		vlan_result = reconnect_apcli(wan_ifname, 0);
		wan_start_failure_errno = rc_service_start_first_failure_errno(
			wan_start_status, wan_start_failure_errno, vlan_result, errno);
		if (vlan_result != 0) {
			wan_start_status = rc_first_service_start_status(
				wan_start_status, vlan_result);
			logmessage(LOGNAME, "WAN AP-client reconnect incomplete on %s (status=%d)",
				   wan_ifname, vlan_result);
		}
		
#if defined (USE_USB_SUPPORT)
		if (startup_snapshot.modem_devnum != 0)
		{
			if (startup_snapshot.modem_type == 3)
			{
				errno = 0;
				vlan_result = launch_wan_usbnet(unit);
				wan_start_failure_errno = rc_service_start_first_negative_errno(
				wan_start_status, wan_start_failure_errno, vlan_result, errno);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				if (vlan_result != 0)
					logmessage(LOGNAME, "USB modem WAN startup incomplete (status=%d)",
						   vlan_result);
			}
			else
			{
				char *ppp_ifname = IFNAME_RAS;
				
				vlan_result = check_upnp_wanif_changed(ppp_ifname);
				if (vlan_result != 0) {
					logmessage(LOGNAME, "aborting WAN startup for unit %d: miniupnpd did not stop before interface migration (status=%d)",
						   unit, vlan_result);
					wan_start_status = rc_first_service_start_status(
						wan_start_status, vlan_result);
					
				vlan_result = set_wan_unit_error_status(unit, 1);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				continue;
				}
				vlan_result = rc_wan_nvram_publish_runtime_identity(
					set_wan_unit_value_status_callback, &unit,
					"RAS Modem", ppp_ifname);
				if (vlan_result != 0) {
					wan_start_status = rc_first_service_start_status(
						wan_start_status, vlan_result);
					logmessage(LOGNAME, "aborting USB modem RAS startup for unit %d: cannot publish active WAN interface %s (status=%d)",
						   unit, ppp_ifname, vlan_result);
					vlan_result = restore_wan_after_firewall_failure(unit, wan_ifname);
					wan_start_status = rc_first_service_start_status(
						wan_start_status, vlan_result);
					continue;
				}
				
				if (wan_proto == IPV4_WAN_PROTO_PPPOE ||
				    wan_proto == IPV4_WAN_PROTO_PPTP ||
				    wan_proto == IPV4_WAN_PROTO_L2TP)
				{
					int i_pppoe, i_pppoe_man, wanx_status;
					
					i_pppoe = (wan_proto == IPV4_WAN_PROTO_PPPOE) ? 1 : 0;
					i_pppoe_man = startup_snapshot.pppoe_manual_mode;
					nvram_status = 0;
					if (i_pppoe)
						nvram_status = rc_wan_nvram_pppoe_manual_mode_status(
							nvram_status, i_pppoe_man, &i_pppoe_man);
					if (nvram_status != 0) {
						wan_start_status = rc_first_service_start_status(
							wan_start_status, nvram_status);
						logmessage(LOGNAME,
							   "aborting USB modem RAS startup: cannot read PPPoE manual mode (status=%d)",
							   nvram_status);
						vlan_result = restore_wan_after_firewall_failure(
							unit, wan_ifname);
						wan_start_status = rc_first_service_start_status(
							wan_start_status, vlan_result);
						continue;
					}
					vlan_result = wan_apcli_wait_status_if_needed(wan_ifname);
					if (vlan_result != 0) {
						wan_start_status = rc_first_service_start_status(
							wan_start_status, vlan_result);
						logmessage(LOGNAME,
							   "aborting USB modem RAS startup because AP-client interface %s did not associate (status=%d)",
							   wan_ifname, vlan_result);
						vlan_result = set_wan_unit_error_status(unit, 1);
						wan_start_status = rc_first_service_start_status(
							wan_start_status, vlan_result);
						vlan_result = restore_wan_after_firewall_failure(
							unit, wan_ifname);
						wan_start_status = rc_first_service_start_status(
							wan_start_status, vlan_result);
						continue;
					}
					wanx_status = 0;
					if (!i_pppoe || i_pppoe_man == 1) {
						errno = 0;
						wanx_status = launch_wanx(wan_ifname, unit, 0, 0, &startup_snapshot);
						wan_start_failure_errno = rc_service_start_first_negative_errno(
							wan_start_status, wan_start_failure_errno,
							wanx_status, errno);
					} else if (i_pppoe && i_pppoe_man == 2) {
						errno = 0;
						wanx_status = launch_wanx(wan_ifname, unit, 0, 1, &startup_snapshot);
						wan_start_failure_errno = rc_service_start_first_negative_errno(
							wan_start_status, wan_start_failure_errno,
							wanx_status, errno);
					}
										if (wanx_status != 0) {
						wan_start_status = rc_first_service_start_status(
							wan_start_status, wanx_status);
						logmessage(LOGNAME, "WAN physical interface setup incomplete on %s (status=%d)",
							wan_ifname, wanx_status);
					}
					if (modem_wan_start_ppp_physical_failure_is_fatal(i_pppoe, wanx_status)) {
						logmessage(LOGNAME,
							   "aborting USB modem RAS startup for unit %d: physical WAN setup failed (status=%d)",
							   unit, wanx_status);
						vlan_result = restore_wan_after_firewall_failure(
							unit, wan_ifname);
						wan_start_status = rc_first_service_start_status(
							wan_start_status, vlan_result);
						continue;
					}
				}
				
				/* Rebuild required firewall policy before exposing the RAS client. */
				vlan_result = start_firewall_ex();
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				if (vlan_result != 0)
					logmessage(LOGNAME, "USB modem RAS firewall startup incomplete (status=%d)",
						   vlan_result);
				if (!rc_wan_firewall_start_allows_protocol(vlan_result)) {
					logmessage(LOGNAME, "aborting USB modem RAS startup for unit %d because the firewall rebuild failed (status=%d)",
						   unit, vlan_result);
					vlan_result = restore_wan_after_firewall_failure(unit, wan_ifname);
					wan_start_status = rc_first_service_start_status(
						wan_start_status, vlan_result);
					continue;
				}
				
				errno = 0;
				vlan_result = launch_wan_modem_ras(unit);
				wan_start_failure_errno = rc_service_start_first_negative_errno(
				wan_start_status, wan_start_failure_errno, vlan_result, errno);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				if (vlan_result != 0) {
					logmessage(LOGNAME, "USB modem RAS startup incomplete (status=%d)",
						   vlan_result);
					/*
					 * RAS launch failure leaves no usable PPP client. Restore the
					 * physical WAN binding and firewall before returning to callers.
					 * If recovery itself fails, the helper keeps the interface down.
					 */
					vlan_result = restore_wan_after_firewall_failure(unit, wan_ifname);
					wan_start_status = rc_first_service_start_status(
						wan_start_status, vlan_result);
					if (vlan_result != 0)
						logmessage(LOGNAME,
							   "WAN recovery after USB modem RAS launch failure incomplete (status=%d)",
							   vlan_result);
				}
			}
		}
		else
#endif
		if (wan_proto == IPV4_WAN_PROTO_PPPOE ||
		    wan_proto == IPV4_WAN_PROTO_PPTP ||
		    wan_proto == IPV4_WAN_PROTO_L2TP)
		{
			char *proto_desc, *ppp_ifname = IFNAME_PPP;
			int i_pppoe, i_pppoe_man, i_demand, wanx_status;
			
			if (wan_proto == IPV4_WAN_PROTO_PPPOE)
				proto_desc = "PPPoE";
			else if (wan_proto == IPV4_WAN_PROTO_PPTP)
				proto_desc = "PPTP";
			else
				proto_desc = "L2TP";
			
			vlan_result = check_upnp_wanif_changed(ppp_ifname);
			if (vlan_result != 0) {
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				logmessage(LOGNAME, "aborting WAN startup for unit %d: miniupnpd did not stop before interface migration (status=%d)",
					   unit, vlan_result);
				
				vlan_result = set_wan_unit_error_status(unit, 1);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				continue;
			}
			vlan_result = rc_wan_nvram_publish_runtime_identity(
				set_wan_unit_value_status_callback, &unit,
				proto_desc, ppp_ifname);
			if (vlan_result != 0) {
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				logmessage(LOGNAME, "aborting WAN PPP startup for unit %d: cannot publish active WAN interface %s (status=%d)",
					   unit, ppp_ifname, vlan_result);
				vlan_result = restore_wan_after_firewall_failure(unit, wan_ifname);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				continue;
			}
			
			i_pppoe = (wan_proto == IPV4_WAN_PROTO_PPPOE) ? 1 : 0;
			i_pppoe_man = startup_snapshot.pppoe_manual_mode;
			nvram_status = 0;
			if (i_pppoe)
				nvram_status = rc_wan_nvram_pppoe_manual_mode_status(
					nvram_status, i_pppoe_man, &i_pppoe_man);
			if (nvram_status != 0) {
				wan_start_status = rc_first_service_start_status(
					wan_start_status, nvram_status);
				logmessage(LOGNAME,
					   "aborting WAN PPP startup: cannot read PPPoE manual mode (status=%d)",
					   nvram_status);
				vlan_result = restore_wan_after_firewall_failure(
					unit, wan_ifname);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				continue;
			}
			
			vlan_result = wan_apcli_wait_status_if_needed(wan_ifname);
			if (vlan_result != 0) {
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				logmessage(LOGNAME,
					   "aborting WAN PPP startup because AP-client interface %s did not associate (status=%d)",
					   wan_ifname, vlan_result);
				vlan_result = set_wan_unit_error_status(unit, 1);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				vlan_result = restore_wan_after_firewall_failure(
					unit, wan_ifname);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				continue;
			}
			wanx_status = 0;
			if (!i_pppoe || i_pppoe_man == 1) {
				errno = 0;
				wanx_status = launch_wanx(wan_ifname, unit, !i_pppoe, 0, &startup_snapshot);
				wan_start_failure_errno = rc_service_start_first_negative_errno(
					wan_start_status, wan_start_failure_errno,
					wanx_status, errno);
			} else if (i_pppoe && i_pppoe_man == 2) {
				errno = 0;
				wanx_status = launch_wanx(wan_ifname, unit, 0, 1, &startup_snapshot);
				wan_start_failure_errno = rc_service_start_first_negative_errno(
					wan_start_status, wan_start_failure_errno,
					wanx_status, errno);
			}
			if (wanx_status != 0) {
				/* PPPoE can start without a physical IPv4 lease. Keep pppd best-effort,
				 * but report failure of the explicitly configured physical WAN path. */
				wan_start_status = rc_first_service_start_status(
					wan_start_status, wanx_status);
				logmessage(LOGNAME, "WAN physical interface setup incomplete on %s (status=%d)",
					   wan_ifname, wanx_status);
			}
			if (modem_wan_start_ppp_physical_failure_is_fatal(i_pppoe, wanx_status)) {
				logmessage(LOGNAME, "aborting WAN PPP startup for unit %d: physical WAN setup failed (status=%d)",
					   unit, wanx_status);
				vlan_result = restore_wan_after_firewall_failure(unit, wan_ifname);
				wan_start_status = rc_first_service_start_status(wan_start_status, vlan_result);
				continue;
			}
			
			/* Rebuild required firewall policy before launching the PPP client. */
			vlan_result = start_firewall_ex();
			wan_start_status = rc_first_service_start_status(wan_start_status, vlan_result);
			if (vlan_result != 0)
				logmessage(LOGNAME, "WAN PPP firewall startup incomplete (status=%d)", vlan_result);
			if (!rc_wan_firewall_start_allows_protocol(vlan_result)) {
				logmessage(LOGNAME, "aborting WAN PPP startup for unit %d because the firewall rebuild failed (status=%d)",
					   unit, vlan_result);
				vlan_result = restore_wan_after_firewall_failure(unit, wan_ifname);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				continue;
			}
			
			/* Derive demand from the same PPPoE startup generation. */
			i_demand = startup_snapshot.pppoe_idle_time;
			if (!i_pppoe || i_demand < 0)
				i_demand = 0;
			
			if (i_demand)
				i_demand = 1;
			
			/*
			 * pppd's options generator reads this volatile value. Do not
			 * launch with a stale demand setting if its publication fails.
			 */
			vlan_result = set_wan_unit_value_int_status(
				unit, "pppoe_demand", i_demand);
			if (vlan_result != 0) {
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				logmessage(LOGNAME,
					   "aborting WAN PPP startup for unit %d: cannot publish PPPoE demand option (status=%d)",
					   unit, vlan_result);
				vlan_result = restore_wan_after_firewall_failure(
					unit, wan_ifname);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				continue;
			}
			
			/* Launch the PPP client only after the options file is finalized. */
			errno = 0;
			vlan_result = launch_wan_pppd(unit, wan_proto, wan_ifname);
			wan_start_failure_errno = rc_service_start_first_negative_errno(
				wan_start_status, wan_start_failure_errno, vlan_result, errno);
			if (vlan_result != 0) {
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				logmessage(LOGNAME, "aborting WAN PPP startup for unit %d after launch failure (status=%d)",
					   unit, vlan_result);
				/* Do not leave a phantom ppp0 interface in firewall/UPnP state. */
				vlan_result = restore_wan_after_firewall_failure(unit, wan_ifname);
				wan_start_status = rc_first_service_start_status(wan_start_status, vlan_result);
				continue;
			}

			/* Pretend that the WAN interface is up */
			if (i_demand) {
				vlan_result = wait_ppp_up(ppp_ifname, unit);
				if (vlan_result != 0) {
					wan_start_status = rc_first_service_start_status(
						wan_start_status, vlan_result);
					logmessage(LOGNAME, "aborting WAN PPP startup for unit %d because the demand interface or route setup is incomplete (status=%d)",
						   unit, vlan_result);
					vlan_result = restore_wan_after_firewall_failure(unit, wan_ifname);
					wan_start_status = rc_first_service_start_status(wan_start_status, vlan_result);
					continue;
				}
			}
		}
		else if (wan_proto == IPV4_WAN_PROTO_IPOE_DHCP ||
			 wan_proto == IPV4_WAN_PROTO_IPOE_STATIC)
		{
			int wan_auth_mode, wan_err = 0, wan_upnp_status, auth_status, dhcp_status;
			int firewall_cleanup_status;
			
			/* Configure DHCP connection. */
			vlan_result = check_upnp_wanif_changed(wan_ifname);
			if (vlan_result != 0) {
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				logmessage(LOGNAME, "aborting WAN startup for unit %d: miniupnpd did not stop before interface migration (status=%d)",
					   unit, vlan_result);
				
				vlan_result = set_wan_unit_error_status(unit, 1);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				continue;
			}
			vlan_result = rc_wan_nvram_publish_runtime_identity(
				set_wan_unit_value_status_callback, &unit,
				"IPoE", wan_ifname);
			if (vlan_result != 0) {
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				logmessage(LOGNAME, "aborting IPoE WAN startup for unit %d: cannot publish active WAN interface %s (status=%d)",
					   unit, wan_ifname, vlan_result);
				vlan_result = restore_wan_after_firewall_failure(unit, wan_ifname);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				continue;
			}
			
			/* Keep IPoE address/lease activation behind AP-client association. */
			vlan_result = wan_apcli_wait_status_if_needed(wan_ifname);
			if (vlan_result != 0) {
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				logmessage(LOGNAME,
					   "aborting IPoE WAN activation because AP-client interface %s did not associate (status=%d)",
					   wan_ifname, vlan_result);
				vlan_result = set_wan_unit_error_status(unit, 1);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				/*
				 * WAN identity was already published and the old UPnP binding may
				 * have been stopped. Restore the physical-WAN firewall snapshot
				 * before skipping this unit, just as the PPP APCLI failure path does.
				 */
				vlan_result = restore_wan_after_firewall_failure(unit, wan_ifname);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				continue;
			}
			
			/* Assign static IP address to i/f */
			if (wan_proto == IPV4_WAN_PROTO_IPOE_STATIC) {
				int mtu_status, address_status, clear_status, snapshot_status;
				char wan_addr[16], wan_mask[16], lan_addr[16], lan_mask[16];

				snapshot_status = wan_static_ipv4_snapshot(
					unit, "ipaddr", "netmask",
					&startup_snapshot,
					wan_addr, sizeof(wan_addr), wan_mask, sizeof(wan_mask),
					lan_addr, sizeof(lan_addr), lan_mask, sizeof(lan_mask), NULL);
				if (snapshot_status != 0) {
					wan_err = 1;
					wan_start_status = rc_first_service_start_status(
						wan_start_status, snapshot_status);
					logmessage(LOGNAME,
						   "cannot snapshot static WAN/LAN IPv4 configuration on %s (status=%d)",
						   wan_ifname, snapshot_status);
				} else if (!dhcp_lease_ipv4_host_is_valid(wan_addr, wan_mask)) {
					wan_err = 1;
					wan_start_status = rc_first_service_start_status(
						wan_start_status, EINVAL);
					logmessage(LOGNAME, "invalid static WAN IPv4 address or netmask on %s",
						   wan_ifname);
				} else if (is_same_subnet2(wan_addr, lan_addr, wan_mask, lan_mask)) {
					wan_err = 1;
					wan_start_status = rc_first_service_start_status(
						wan_start_status, EADDRINUSE);
					logmessage(LOGNAME, "%s (%s) ERROR! Static IP [%s/%s] in LAN subnet [%s/%s]!",
						"WAN", wan_ifname, wan_addr, wan_mask, lan_addr, lan_mask);
				} else {
					if (wan_mtu >= 1300 && wan_mtu < 1500) {
						errno = 0;
						mtu_status = set_interface_mtu(wan_ifname, wan_mtu);
						wan_start_failure_errno = rc_service_start_first_negative_errno(
							wan_start_status, wan_start_failure_errno, mtu_status, errno);
#if defined (USE_IPV6)
						static_ipoe_mtu_status = mtu_status;
#endif
						if (mtu_status != 0) {
							wan_err = 1;
							wan_start_status = rc_first_service_start_status(
								wan_start_status, mtu_status);
							logmessage(LOGNAME, "static WAN interface %s MTU setup failed (status=%d); skipping address and route setup",
								   wan_ifname, mtu_status);
						}
					}
					
					/* Do not publish an address or route using a requested MTU we failed to apply. */
					if (!wan_err) {
						errno = 0;
						address_status = ifconfig(wan_ifname, IFUP, wan_addr, wan_mask);
						wan_start_failure_errno = rc_service_start_first_negative_errno(
							wan_start_status, wan_start_failure_errno, address_status, errno);
						if (address_status != 0) {
							wan_err = 1;
							wan_start_status = rc_first_service_start_status(
								wan_start_status, address_status);
							logmessage(LOGNAME, "failed to configure static WAN address on %s (status=%d)",
								   wan_ifname, address_status);
							clear_status = ifconfig(wan_ifname, IFUP, "0.0.0.0", NULL);
							if (rc_wan_static_ipoe_clear_failure_requires_ifdown(
								wan_proto == IPV4_WAN_PROTO_IPOE_STATIC, clear_status)) {
								static_address_cleanup_failed = 1;
								wan_start_status = rc_first_service_start_status(
									wan_start_status, clear_status);
								logmessage(LOGNAME, "failed to clear partially configured static WAN address on %s (status=%d); forcing interface down",
									   wan_ifname, clear_status);
								interface_cleanup_status = ifconfig(wan_ifname, 0, NULL, NULL);
								if (interface_cleanup_status != 0) {
									wan_start_status = rc_first_service_start_status(
										wan_start_status, interface_cleanup_status);
									logmessage(LOGNAME, "failed to take static WAN interface %s down after partial address cleanup failure (status=%d)",
										   wan_ifname, interface_cleanup_status);
								}
							}
						}
					}
				}
				
				vlan_result = set_wan_unit_error_status(unit, wan_err);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
			}
			
			/* Rebuild required firewall policy before EAPOL, DHCP or route activation. */
			vlan_result = start_firewall_ex();
			wan_start_status = rc_first_service_start_status(wan_start_status, vlan_result);
			if (vlan_result != 0)
				logmessage(LOGNAME, "WAN IPoE firewall startup incomplete (status=%d)", vlan_result);
			if (!rc_wan_firewall_start_allows_protocol(vlan_result)) {
				wan_err = 1;
				logmessage(LOGNAME, "aborting WAN IPoE protocol startup on %s because the firewall rebuild failed (status=%d)",
					   wan_ifname, vlan_result);
				if (wan_proto == IPV4_WAN_PROTO_IPOE_STATIC) {
					firewall_cleanup_status = ifconfig(wan_ifname, IFUP, "0.0.0.0", NULL);
					if (firewall_cleanup_status != 0) {
						wan_start_status = rc_first_service_start_status(
							wan_start_status, firewall_cleanup_status);
						logmessage(LOGNAME, "failed to clear static WAN address after firewall failure on %s (status=%d); forcing interface down",
							   wan_ifname, firewall_cleanup_status);
						interface_cleanup_status = ifconfig(wan_ifname, 0, NULL, NULL);
						if (interface_cleanup_status != 0) {
							wan_start_status = rc_first_service_start_status(
								wan_start_status, interface_cleanup_status);
							logmessage(LOGNAME, "failed to take static WAN interface %s down after firewall failure (status=%d)",
								   wan_ifname, interface_cleanup_status);
						}
					}
				}
				vlan_result = set_wan_unit_error_status(unit, 1);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				continue;
			}
			
			if (static_address_cleanup_failed) {
				logmessage(LOGNAME, "skipping IPoE protocol activation after static address cleanup failure on %s",
					   wan_ifname);
				continue;
			}

			/* Start eapol from the protocol/interface startup snapshot. */
			wan_auth_mode = startup_snapshot.auth_mode;
			nvram_status = 0;
			auth_status = nvram_status;
			if (nvram_status == 0)
				auth_status = rc_wan_nvram_auth_mode_status(
					nvram_status, wan_auth_mode, &wan_auth_mode);
			if (auth_status == 0 && wan_auth_mode > 1) {
				errno = 0;
				auth_status = start_auth_eapol(
					wan_ifname, unit, wan_auth_mode - 2);
				wan_start_failure_errno = rc_service_start_first_negative_errno(
					wan_start_status, wan_start_failure_errno,
					auth_status, errno);
			}
			if (auth_status != 0) {
					wan_start_status = rc_first_service_start_status(
						wan_start_status, auth_status);
					logmessage(LOGNAME, "WAN EAPOL authentication startup failed on %s (status=%d); skipping address/lease setup",
						   wan_ifname, auth_status);
					vlan_result = set_wan_unit_error_status(unit, 1);
					wan_start_status = rc_first_service_start_status(
						wan_start_status, vlan_result);
					static_address_clear_status = 0;
					if (wan_proto == IPV4_WAN_PROTO_IPOE_STATIC)
						static_address_clear_status = ifconfig(wan_ifname, IFUP, "0.0.0.0", NULL);
					if (rc_wan_static_ipoe_clear_failure_requires_ifdown(
						wan_proto == IPV4_WAN_PROTO_IPOE_STATIC, static_address_clear_status)) {
						wan_start_status = rc_first_service_start_status(
							wan_start_status, static_address_clear_status);
						logmessage(LOGNAME, "failed to clear static WAN address after EAPOL startup failure on %s (status=%d); forcing interface down",
							   wan_ifname, static_address_clear_status);
						interface_cleanup_status = ifconfig(wan_ifname, 0, NULL, NULL);
						if (interface_cleanup_status != 0) {
							wan_start_status = rc_first_service_start_status(
								wan_start_status, interface_cleanup_status);
							logmessage(LOGNAME, "failed to take static WAN interface %s down after EAPOL address cleanup failure (status=%d)",
								   wan_ifname, interface_cleanup_status);
						}
					}
					continue;
				}

			/* We are done configuration */
			if (wan_proto == IPV4_WAN_PROTO_IPOE_STATIC) {
				/*
			 * Reaching this point means the required per-unit setup gates passed.
			 * Keep best-effort startup diagnostics in wan_start_status for PID 1,
			 * but do not let an unrelated monitor, IGMP, IPTV or NAT helper error
			 * suppress L2TP after static IPv4 configuration and route are verified.
			 */
			int static_wan_pre_route_status = 0;

				if (!wan_err) {
					errno = 0;
					wan_up_status = wan_up_internal_with_route_status(
						wan_ifname, unit, 1, &wan_route_status);
					wan_start_failure_errno = rc_service_start_first_negative_errno(
						wan_start_status, wan_start_failure_errno, wan_up_status, errno);
					wan_start_status = rc_first_service_start_status(
						wan_start_status, wan_up_status);
					if (route_status_static_wan_error(wan_err, wan_route_status)) {
						wan_err = 1;
						vlan_result = set_wan_unit_error_status(unit, wan_err);
						wan_start_status = rc_first_service_start_status(
							wan_start_status, vlan_result);
						if (vlan_result != 0)
							logmessage(LOGNAME,
								   "cannot publish static WAN route error state on %s (status=%d)",
								   wan_ifname, vlan_result);
					}
					if (wan_up_status != 0)
						logmessage(LOGNAME, "static WAN route/service setup incomplete on %s (status=%d)",
							   wan_ifname, wan_up_status);
					/* Update UPnP forwards after WAN setup; do not hide reload failure. */
					wan_upnp_status = route_status_static_wan_upnp_start_allowed(
						wan_err, wan_route_status) ?
						update_upnp() : update_upnp_no_start();
					if (wan_upnp_status != 0) {
						wan_start_status = rc_first_service_start_status(
							wan_start_status, wan_upnp_status);
						logmessage(LOGNAME, "UPnP update incomplete after WAN startup (status=%d)", wan_upnp_status);
					}
				}
				remote_service_status = route_status_static_wan_remote_service_status(
					static_wan_pre_route_status, wan_err, wan_route_status);
				remote_service_status_ready = 1;
			} else {
				errno = 0;
				dhcp_status = start_udhcpc_wan(wan_ifname, unit, 0);
				wan_start_failure_errno = rc_service_start_first_negative_errno(
					wan_start_status, wan_start_failure_errno,
					dhcp_status, errno);
				if (dhcp_status != 0) {
					wan_err = 1;
					wan_start_status = rc_first_service_start_status(
						wan_start_status, dhcp_status);
					logmessage(LOGNAME, "WAN DHCP client launch failed on %s (status=%d)",
						   wan_ifname, dhcp_status);
				}
				vlan_result = set_wan_unit_error_status(unit, wan_err);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, vlan_result);
				remote_service_status =
					route_status_dynamic_wan_remote_service_status(
						wan_interface_configured, wan_err, dhcp_status);
				remote_service_status_ready = 1;
			}
#if defined (USE_IPV6)
			ipv6_type_status = is_wan_ipv6_type_sit_status(&ipv6_is_sit);
			if (ipv6_type_status != 0) {
				wan_start_status = rc_first_service_start_status(
					wan_start_status, ipv6_type_status);
				logmessage(LOGNAME,
					   "cannot determine WAN IPv6 transport for %s (status=%d)",
					   wan_ifname, ipv6_type_status);
			} else if (ipv6_is_sit < 0) {
				/* Preserve disabled-mode teardown even when MTU setup failed. */
				int ipv6_status;
				errno = 0;
				ipv6_status = wan6_up(wan_ifname, unit);
				wan_start_failure_errno = rc_service_start_first_negative_errno(
					wan_start_status, wan_start_failure_errno, ipv6_status, errno);
				wan_start_status = rc_first_service_start_status(
					wan_start_status, ipv6_status);
				if (ipv6_status != 0)
					logmessage(LOGNAME, "WAN IPv6 disabled-state cleanup incomplete on %s (status=%d)",
						   wan_ifname, ipv6_status);
			} else if (ipv6_is_sit == 0) {
				ipv6_if_status = is_wan_ipv6_if_ppp_status(&ipv6_is_ppp);
				if (ipv6_if_status != 0) {
					wan_start_status = rc_first_service_start_status(
						wan_start_status, ipv6_if_status);
					logmessage(LOGNAME,
						   "cannot determine WAN IPv6 PPP interface selection for %s (status=%d)",
						   wan_ifname, ipv6_if_status);
				} else if (wan_static_ipv6_setup_allowed(
						static_ipoe_mtu_status, ipv6_is_ppp)) {
					int ipv6_status;
					errno = 0;
					ipv6_status = wan6_up(wan_ifname, unit);
					wan_start_failure_errno = rc_service_start_first_negative_errno(
						wan_start_status, wan_start_failure_errno, ipv6_status, errno);
					wan_start_status = rc_first_service_start_status(
						wan_start_status, ipv6_status);
					if (ipv6_status != 0)
						logmessage(LOGNAME, "WAN IPv6 setup incomplete on %s (status=%d)",
							   wan_ifname, ipv6_status);
				} else {
					logmessage(LOGNAME,
						   "skipping native WAN IPv6 activation on %s because static MTU setup failed (status=%d)",
						   wan_ifname, static_ipoe_mtu_status);
				}
			}
#endif
		}
	}

	{
		int passthrough_status;

		errno = 0;
		passthrough_status = set_passthrough_pppoe(1);
		wan_start_failure_errno = rc_service_start_first_negative_errno(
			wan_start_status, wan_start_failure_errno,
			passthrough_status, errno);
		if (passthrough_status != 0) {
			wan_start_status = rc_first_service_start_status(
				wan_start_status, passthrough_status);
			logmessage(LOGNAME, "PPPoE passthrough startup incomplete (status=%d)",
				   passthrough_status);
		}
	}

	if (remote_service_status_out)
		*remote_service_status_out = remote_service_status_ready ?
			remote_service_status :
			route_status_wan_remote_service_status(wan_start_status,
							      wan_interface_configured);
if (wan_start_status < 0 && wan_start_failure_errno > 0)
		rc_service_lifecycle_restore_errno(wan_start_failure_errno);
	return wan_start_status;
}

int
start_wan_with_remote_service_status(int *remote_service_status_out)
{
	if (!remote_service_status_out) {
		errno = EINVAL;
		return EINVAL;
	}
	return start_wan_internal(remote_service_status_out);
}

int
start_wan(void)
{
	return start_wan_internal(NULL);
}

static int
stop_pppoe_mwan_interfaces(void)
{
	int cleanup_status, saved_errno;
	errno = 0;
	cleanup_status = eval("/usr/bin/mwan.sh", "--rc-lifecycle-locked", "--cleanup");
	if (cleanup_status == 0)
		return 0;
	saved_errno = rc_service_eval_failure_errno(cleanup_status, errno);
	logmessage(LOGNAME,
		   "multi-WAN macvlan cleanup failed (status=%d, errno=%d)",
		   cleanup_status, saved_errno);
	errno = saved_errno;
	return saved_errno;
}

static int
stop_wan_ppp_locked(void)
{
	char* svcs_ppp[] = {
		"ip-up", "ip-down",
#if defined (USE_IPV6)
		"ipv6-up", "ipv6-down",
#endif
		"l2tpd", "xl2tpd", "pppd", NULL
	};
	int pause_status, stop_status = 0, resume_status;
	int pause_errno, stop_errno = 0, resume_errno, abort_errno;

	/* A running monitor must be paused before fencing or stopping PPP. */
	errno = 0;
	pause_status = notify_pause_detect_internet();
	if (pause_status != 0) {
		pause_errno = wan_teardown_first_error_errno(0, pause_status, errno);
		logmessage(LOGNAME,
			   "refusing to stop WAN PPP because Internet monitor pause failed (status=%d)",
			   pause_status);
		errno = pause_errno;
		return pause_status;
	}
	errno = 0;
	stop_status = clear_deferred_wan_reconnect_status();
	if (stop_status != 0) {
		stop_errno = wan_teardown_first_error_errno(stop_errno, stop_status, errno);
		logmessage(LOGNAME,
			   "refusing WAN teardown because deferred reconnect cancellation failed (status=%d)",
			   stop_status);
		goto abort_resume_detect;
	}
	errno = 0;
	stop_status = stop_vpn_client_under_lifecycle_lock();
	if (stop_status != 0) {
		stop_errno = wan_teardown_first_error_errno(stop_errno, stop_status, errno);
		logmessage(LOGNAME,
			   "refusing WAN PPP teardown because VPN client stop was incomplete (status=%d)",
			   stop_status);
		goto abort_resume_detect;
	}
	errno = 0;
	stop_status = kill_services(svcs_ppp, 6, 1);
	if (stop_status != 0) {
		stop_errno = wan_teardown_first_error_errno(stop_errno, stop_status, errno);
		logmessage(LOGNAME,
			   "refusing to clear WAN PPP state while PPP services remain active (status=%d)",
			   stop_status);
		goto abort_resume_detect;
	}
	/* Do not stale a live PPP session when any earlier stop gate failed. */
	errno = 0;
	stop_status = invalidate_wan_ppp_callback_session();
	if (stop_status != 0) {
		stop_errno = wan_teardown_first_error_errno(stop_errno, stop_status, errno);
		logmessage(LOGNAME,
			   "refusing WAN PPP teardown because callback-session fencing failed (status=%d)",
			   stop_status);
		goto abort_resume_detect;
	}
	errno = 0;
	stop_status = stop_pppoe_mwan_interfaces();
	if (stop_status != 0) {
		stop_errno = wan_teardown_first_error_errno(stop_errno, stop_status, errno);
		logmessage(LOGNAME,
			   "refusing to clear WAN PPP state because multi-WAN interfaces remain (status=%d)",
			   stop_status);
		goto abort_resume_detect;
	}
	errno = 0;
	stop_status = clear_wan_state_status();
	if (stop_status != 0) {
		stop_errno = wan_teardown_first_error_errno(stop_errno, stop_status, errno);
		logmessage(LOGNAME,
			   "aborting WAN PPP teardown because VPN runtime state clear failed (status=%d)",
			   stop_status);
		goto abort_resume_detect;
	}
	control_wan_led_isp_state(0, 0);
	return 0;

abort_resume_detect:
	errno = 0;
	resume_status = notify_run_detect_internet(2);
	resume_errno = errno;
	if (resume_status != 0)
		logmessage(LOGNAME,
			   "Internet monitor resume failed after aborted WAN PPP teardown (status=%d)",
			   resume_status);
	abort_errno = wan_teardown_abort_errno(stop_status, stop_errno,
					       resume_status, resume_errno);
	errno = abort_errno;
	return wan_teardown_abort_status(stop_status, resume_status);
}

static int
wan_teardown_ifdown_interface(void *context, const char *ifname)
{
	int ret;

	(void)context;
	ret = ifconfig(ifname, 0, "0.0.0.0", NULL);
	if (ret == ENODEV)
		return 0; /* The interface disappeared and is already unavailable. */
	if (ret != 0)
		logmessage(LOGNAME, "failed to bring WAN interface %s down (status=%d)", ifname, ret);

	return ret;
}

static const struct wan_teardown_interface_ops wan_teardown_ifdown_ops = {
	wan_teardown_ifdown_interface
};

static int
stop_wan_locked(void)
{
	int unit, wan_proto = 0, proto_status, ifdown_status, stop_status = -1;
	int callback_cleanup_status, modem_status, ifname_status;
	int modem_devnum = 0, modem_type = 0;
	struct nvram_transaction teardown_transaction;
	struct rc_wan_nvram_wan_teardown_snapshot teardown_snapshot;
	int eapol_stop_status = -1;
	int is_usb_modem, is_ndis_modem = 0;
	int manual_ifname_is_current_wan = 0;
	int pause_status, pause_errno, resume_status;
	int operation_status, iptv_stop_status, dhcp_clients_to_stop = 0;
	int iptv_lock_fd = -1;
	int operation_errno = 0, resume_errno, abort_errno;
	int stop_errno = 0, proto_errno = 0, ifdown_errno = 0;
	int callback_errno = 0;
#if defined (USE_USB_SUPPORT)
	int modem_stop_status = 0;
#endif
#if defined (USE_IPV6)
	int ipv6_status = 0, ipv6_type_status, ipv6_is_sit;
#endif
	char man_ifname[16], wan_ifname_temp[16] = "";
	char viptv_ifname[24];
	const char *usbnet_ifname;
	char* svcs_ppp[] = {
		"ip-up", "ip-down",
#if defined (USE_IPV6)
		"ipv6-up", "ipv6-down",
#endif
		"l2tpd", "xl2tpd", "pppd", NULL
	};
	char* svcs_wan[] = {
		"ntpd", "inadyn", "pppoe-relay", "detect_wan", NULL
	};
	char* svcs_zcip[] = { "zcip-viptv", "zcip", NULL };
	const char *wan_udhcpc_pidfiles[] = {
		"/var/run/udhcpc0.pid", NULL
	};
	const char *viptv_udhcpc_pidfiles[] = {
		"/var/run/udhcpc_viptv.pid", NULL
	};

	unit = 0;
	modem_status = rc_wan_nvram_wan_teardown_snapshot_read_with(
		unit, &teardown_snapshot,
		wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &teardown_transaction);
	if (modem_status != 0) {
		logmessage(LOGNAME,
			   "refusing WAN teardown because configuration snapshot cannot be read (status=%d)",
			   modem_status);
		errno = modem_status;
		return modem_status;
	}

	modem_status = usb_modem_wan_parse_devnum_status(
		1, 0, teardown_snapshot.modem_dev, &modem_devnum);
	if (modem_status != 0) {
		logmessage(LOGNAME,
			   "refusing WAN teardown because USB modem identity cannot be parsed (status=%d)",
			   modem_status);
		errno = modem_status;
		return modem_status;
	}
	is_usb_modem = (modem_devnum != 0);
	if (is_usb_modem) {
		modem_status = rc_wan_nvram_legacy_int_range_status(
			1, 0, teardown_snapshot.modem_type, INT_MIN, INT_MAX,
			0, &modem_type);
		if (modem_status == 0)
			modem_status = rc_wan_nvram_modem_is_ndis_status(
				0, modem_type, &is_ndis_modem);
		if (modem_status != 0) {
			logmessage(LOGNAME,
				   "refusing WAN teardown because USB modem transport type cannot be parsed (status=%d)",
				   modem_status);
			errno = modem_status;
			return modem_status;
		}
	}

	/*
	 * Resolve and validate all interface identities from the same NVRAM
	 * generation before pausing monitors or cancelling callbacks.
	 */
	if (teardown_snapshot.manual_ifname[0]) {
		ifname_status = wan_ifname_copy(
			man_ifname, sizeof(man_ifname),
			teardown_snapshot.manual_ifname);
		if (ifname_status != 0) {
			logmessage(LOGNAME,
				   "refusing WAN teardown because manual interface name is invalid (status=%d)",
				   ifname_status);
			errno = ifname_status;
			return ifname_status;
		}
	} else {
		man_ifname[0] = '\0';
	}
	wan_ifname_temp[0] = '\0';
	if (teardown_snapshot.transport_ifname[0])
		ifname_status = wan_ifname_copy(
			wan_ifname_temp, sizeof(wan_ifname_temp),
			teardown_snapshot.transport_ifname);
	else
		ifname_status = 0;
	ifname_status = wan_teardown_select_interfaces(
		ifname_status, man_ifname, wan_ifname_temp, is_usb_modem,
		is_ndis_modem, &manual_ifname_is_current_wan, &usbnet_ifname);
	if (ifname_status != 0) {
		logmessage(LOGNAME,
			   "refusing WAN teardown because transport interface cannot be read or validated (status=%d)",
			   ifname_status);
		errno = ifname_status;
		return ifname_status;
	}

	viptv_ifname[0] = '\0';
	if (teardown_snapshot.viptv_ifname[0]) {
		ifname_status = wan_ifname_copy(
			viptv_ifname, sizeof(viptv_ifname),
			teardown_snapshot.viptv_ifname);
		if (ifname_status != 0) {
			logmessage(LOGNAME,
				   "refusing WAN teardown because IPTV interface identity is invalid (status=%d)",
				   ifname_status);
			errno = ifname_status;
			return ifname_status;
		}
	}

	errno = 0;
	proto_status = wan_ipv4_startup_protocol_parse(
		teardown_snapshot.proto, IPV4_WAN_PROTO_PPPOE,
		IPV4_WAN_PROTO_PPTP, IPV4_WAN_PROTO_L2TP,
		IPV4_WAN_PROTO_IPOE_DHCP, IPV4_WAN_PROTO_IPOE_STATIC,
		&wan_proto);
	proto_errno = wan_teardown_first_error_errno(
		0, proto_status, errno);
	errno = 0;
	pause_status = notify_pause_detect_internet();
	if (pause_status != 0) {
		pause_errno = wan_teardown_first_error_errno(0, pause_status, errno);
		logmessage(LOGNAME,
			   "refusing WAN teardown because Internet monitor pause failed (status=%d)",
			   pause_status);
		errno = pause_errno;
		return pause_status;
	}
	errno = 0;
	stop_status = clear_deferred_wan_reconnect_status();
	if (stop_status != 0) {
		stop_errno = wan_teardown_first_error_errno(
			stop_errno, stop_status, errno);
		logmessage(LOGNAME,
			   "refusing WAN teardown because deferred reconnect cancellation failed (status=%d)",
			   stop_status);
		goto abort_resume_detect;
	}
	if (proto_status != 0) {
		logmessage(LOGNAME,
			   "cannot determine WAN protocol during stop; continuing conservative teardown (status=%d)",
			   proto_status);
		}
	errno = 0;
	stop_status = stop_vpn_client_under_lifecycle_lock();
	if (stop_status != 0) {
		stop_errno = wan_teardown_first_error_errno(
			stop_errno, stop_status, errno);
		logmessage(LOGNAME,
			   "refusing WAN PPP teardown because VPN client stop was incomplete (status=%d)",
			   stop_status);
		goto abort_resume_detect;
	}

	errno = 0;
	stop_status = kill_services(svcs_ppp, 6, 1);
	if (stop_status != 0) {
		stop_errno = wan_teardown_first_error_errno(
			stop_errno, stop_status, errno);
		logmessage(LOGNAME,
			   "refusing WAN interface teardown while PPP services remain active (status=%d)",
			   stop_status);
		goto abort_resume_detect;
	}
	/* Fence old ipparam tokens only after every PPP callback/daemon stopped. */
	errno = 0;
	stop_status = invalidate_wan_ppp_callback_session();
	if (stop_status != 0) {
		stop_errno = wan_teardown_first_error_errno(
			stop_errno, stop_status, errno);
		logmessage(LOGNAME,
			   "refusing WAN interface teardown because PPP callback-session fencing failed (status=%d)",
			   stop_status);
		goto abort_resume_detect;
	}
	errno = 0;
	stop_status = stop_pppoe_mwan_interfaces();
	if (stop_status != 0) {
		stop_errno = wan_teardown_first_error_errno(
			stop_errno, stop_status, errno);
		logmessage(LOGNAME,
			   "refusing WAN interface teardown because multi-WAN interfaces remain (status=%d)",
			   stop_status);
		goto abort_resume_detect;
	}
#if defined (USE_IPV6)
	errno = 0;
	ipv6_type_status = is_wan_ipv6_type_sit_status(&ipv6_is_sit);
	if (ipv6_type_status != 0) {
		stop_errno = wan_teardown_first_error_errno(
			stop_errno, ipv6_type_status, errno);
		/* wan6_down() still fences DHCPv6 before its checked read refuses
		 * an unsafe interface-selection guess. */
		errno = 0;
		ipv6_status = wan6_down(man_ifname, unit);
		stop_status = route_status_accumulate(ipv6_type_status, ipv6_status);
		logmessage(LOGNAME,
			   "refusing WAN interface teardown because IPv6 service type cannot be read (status=%d)",
			   stop_status);
		goto abort_resume_detect;
	}
	if (ipv6_is_sit != 1) {
		errno = 0;
		ipv6_status = wan6_down(man_ifname, unit);
		if (ipv6_status != 0) {
			stop_errno = wan_teardown_first_error_errno(
				stop_errno, ipv6_status, errno);
			logmessage(LOGNAME, "WAN IPv6 teardown incomplete on %s (status=%d)",
				   man_ifname, ipv6_status);
			logmessage(LOGNAME, "refusing WAN interface teardown while DHCPv6 callback fencing is incomplete");
			stop_status = ipv6_status;
			goto abort_resume_detect;
		}
	}
#endif
	/*
	 * Resolve each DHCP PID-file against the interface that launched it.
	 * A stale WAN PID file must never authorize release/termination of an
	 * IPTV client (or another udhcpc instance), and vice versa.
	 */
	if (man_ifname[0]) {
		errno = 0;
		operation_status = signal_services_with_pidfiles_argv2(
			wan_udhcpc_pidfiles, "udhcpc", man_ifname, SIGUSR2);
		if (operation_status != 0) {
			stop_errno = wan_teardown_first_error_errno(
				stop_errno, operation_status, errno);
			logmessage(LOGNAME,
				   "refusing WAN teardown: WAN DHCP PID identity on %s is unknown or changed",
				   man_ifname);
			stop_status = -1;
			goto abort_resume_detect;
		}
		dhcp_clients_to_stop++;
	}
	if (viptv_ifname[0]) {
		errno = 0;
		operation_status = signal_services_with_pidfiles_argv2(
			viptv_udhcpc_pidfiles, "udhcpc", viptv_ifname, SIGUSR2);
		if (operation_status != 0) {
			stop_errno = wan_teardown_first_error_errno(
				stop_errno, operation_status, errno);
			logmessage(LOGNAME,
				   "refusing WAN teardown: IPTV DHCP PID identity on %s is unknown or changed",
				   viptv_ifname);
			stop_status = -1;
			goto abort_resume_detect;
		}
		dhcp_clients_to_stop++;
	}
	if (dhcp_clients_to_stop) {
		errno = 0;
		if (service_wait_microseconds(300000U) != 0) {
			stop_status = errno > 0 ? errno : EIO;
			stop_errno = wan_teardown_first_error_errno(
				stop_errno, stop_status, errno);
			logmessage(LOGNAME, "refusing WAN teardown: DHCP deconfig grace wait failed (status=%d)",
				   stop_status);
			goto abort_resume_detect;
		}
	}
	/*
	 * udhcpc owns retries for a failed deconfig callback (default -A is 20s).
	 * Never SIGKILL it: wait once for its callback retry and abort teardown
	 * on timeout. Stop unrelated WAN daemons separately so they retain the
	 * normal bounded TERM/KILL policy.
	 */
	if (man_ifname[0]) {
		errno = 0;
		operation_status = kill_services_with_pidfiles_argv2(
			NULL, wan_udhcpc_pidfiles, "udhcpc", man_ifname, 0, 30, 0);
		if (operation_status != 0) {
			stop_errno = wan_teardown_first_error_errno(
				stop_errno, operation_status, errno);
			logmessage(LOGNAME,
				   "refusing WAN interface teardown while WAN DHCP deconfig on %s is active or unknown",
				   man_ifname);
			stop_status = -1;
			goto abort_resume_detect;
		}
	}
	if (viptv_ifname[0]) {
		errno = 0;
		operation_status = kill_services_with_pidfiles_argv2(
			NULL, viptv_udhcpc_pidfiles, "udhcpc", viptv_ifname, 0, 30, 0);
		if (operation_status != 0) {
			stop_errno = wan_teardown_first_error_errno(
				stop_errno, operation_status, errno);
			logmessage(LOGNAME,
				   "refusing WAN interface teardown while IPTV DHCP deconfig on %s is active or unknown",
				   viptv_ifname);
			stop_status = -1;
			goto abort_resume_detect;
		}
	}
	/*
	 * Stop both ZeroConf monitors before taking the IPTV lifecycle lock.
	 * Their SIGTERM handler waits for any in-flight rc script callback to
	 * finish, so no orphan callback can mutate an interface after teardown.
	 * These callbacks may themselves need the IPTV lock; waiting after the
	 * lock is held would deadlock. Never force-kill a monitor whose callback
	 * has not drained.
	 */
	errno = 0;
	operation_status = kill_services(svcs_zcip, 30, 0);
	if (operation_status != 0) {
		stop_errno = wan_teardown_first_error_errno(
			stop_errno, operation_status, errno);
		logmessage(LOGNAME,
			   "refusing WAN interface teardown while ZeroConf callbacks remain active or unknown");
		stop_status = -1;
		goto abort_resume_detect;
	}
	/*
	 * All WAN/VIPTV udhcpc and ZeroConf callbacks have exited before this
	 * point. Their deconfig handlers can acquire the IPTV lifecycle lock to
	 * stop multicast proxies. Hold the lock through confirmed interface
	 * shutdown so no competing proxy start can race the stop or ifdown.
	 */
	iptv_lock_fd = iptv_proxy_lifecycle_lock_acquire();
	if (iptv_lock_fd < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		stop_errno = wan_teardown_first_error_errno(
			stop_errno, -1, lock_errno);
		logmessage(LOGNAME,
			   "refusing WAN interface teardown: cannot acquire IPTV proxy lifecycle lock (status=%d)",
			   lock_errno);
		stop_status = -1;
		goto abort_resume_detect;
	}
	errno = 0;
	iptv_stop_status = stop_iptv_proxies_locked_for_wan_teardown();
	if (iptv_stop_status != 0) {
		stop_errno = wan_teardown_first_error_errno(
			stop_errno, iptv_stop_status, errno);
		logmessage(LOGNAME,
			   "refusing WAN interface teardown while IPTV proxies remain active (status=%d)",
			   iptv_stop_status);
	}
	errno = 0;
	operation_status = kill_services(svcs_wan, 3, 1);
	if (operation_status != 0) {
		stop_errno = wan_teardown_first_error_errno(
			stop_errno, operation_status, errno);
		logmessage(LOGNAME, "refusing WAN interface teardown while WAN services remain active");
	}
	stop_status = rc_first_service_start_status(iptv_stop_status, operation_status);
	if (stop_status != 0)
		goto abort_resume_detect;

	errno = 0;
	stop_status = set_passthrough_pppoe(0);
	if (stop_status != 0) {
		stop_errno = wan_teardown_first_error_errno(
			stop_errno, stop_status, errno);
		logmessage(LOGNAME, "refusing WAN interface teardown because PPPoE relay did not stop (status=%d)",
			   stop_status);
		goto abort_resume_detect;
	}
	if ((proto_status != 0 || wan_proto == IPV4_WAN_PROTO_IPOE_STATIC) &&
	    manual_ifname_is_current_wan) {
		errno = 0;
		stop_status = wan_down_internal(man_ifname, unit, 1, 1);
		if (stop_status != 0) {
			stop_errno = wan_teardown_first_error_errno(
				stop_errno, stop_status, errno);
			logmessage(LOGNAME, "static WAN route teardown incomplete on %s (status=%d)",
				   man_ifname, stop_status);
		}
	}
#if defined (USE_USB_SUPPORT)
	if (usbnet_ifname) {
		errno = 0;
		modem_stop_status = stop_wan_usbnet_for_identity(
			usbnet_ifname, modem_devnum);
		if (modem_stop_status == ENOENT || modem_stop_status == ENODEV) {
			/* The selected modem disappeared; never down a possibly reused name. */
			modem_stop_status = 0;
		} else if (modem_stop_status != 0) {
			stop_errno = wan_teardown_first_error_errno(
				stop_errno, modem_stop_status, errno);
			logmessage(LOGNAME,
				   "WAN NDIS teardown could not confirm the selected modem identity (status=%d)",
				   modem_stop_status);
		}
		stop_status = rc_first_service_start_status(stop_status, modem_stop_status);
		/* The identity-bound helper performed the only authorized NDIS ifdown. */
		usbnet_ifname = NULL;
	}
#endif
	errno = 0;
	ifdown_status = wan_teardown_ifdown_interfaces(man_ifname, IFNAME_WAN,
						       NULL,
						       &wan_teardown_ifdown_ops, NULL);
#if defined (USE_USB_SUPPORT)
	if (modem_stop_status != 0)
		ifdown_status = rc_first_service_start_status(
			ifdown_status, modem_stop_status);
#endif
	if (ifdown_status != 0)
		ifdown_errno = wan_teardown_first_error_errno(
			ifdown_errno, ifdown_status, errno);

	/*
	 * Keep WAN authentication active while any managed interface may still
	 * be up. A failed ifdown must not leave a live WAN endpoint unauthenticated.
	 */
	if (wan_teardown_authenticator_stop_allowed(ifdown_status)) {
		int kabinet_stop_status;

		errno = 0;
		eapol_stop_status = stop_auth_eapol();
		if (eapol_stop_status != 0) {
			stop_errno = wan_teardown_first_error_errno(
				stop_errno, eapol_stop_status, errno);
			logmessage(LOGNAME,
				   "WAN teardown could not stop EAPOL authentication (status=%d)",
				   eapol_stop_status);
		}
		errno = 0;
		kabinet_stop_status = stop_auth_kabinet();
		if (kabinet_stop_status != 0) {
			stop_errno = wan_teardown_first_error_errno(
				stop_errno, kabinet_stop_status, errno);
			logmessage(LOGNAME,
				   "WAN teardown could not stop kabinet authentication (status=%d)",
				   kabinet_stop_status);
		}
		if (eapol_stop_status != 0)
			stop_status = rc_first_service_start_status(
				stop_status, eapol_stop_status);
		if (kabinet_stop_status != 0)
			stop_status = rc_first_service_start_status(
				stop_status, kabinet_stop_status);
	} else {
		logmessage(LOGNAME,
			   "preserving WAN authentication daemons because WAN interface shutdown is unconfirmed (status=%d)",
			   ifdown_status);
	}

	errno = 0;
	callback_cleanup_status = remove_cb_links(
		wan_teardown_wpacli_callback_remove_allowed(
			ifdown_status, eapol_stop_status));
	if (callback_cleanup_status != 0)
		callback_errno = wan_teardown_first_error_errno(
			callback_errno, callback_cleanup_status, errno);
	if (callback_cleanup_status != 0)
		logmessage(LOGNAME, "WAN callback link cleanup incomplete (status=%d)", callback_cleanup_status);
	operation_status = stop_status;
	stop_status = wan_teardown_first_error_status(
		stop_status, proto_status, ifdown_status, callback_cleanup_status);
	if (stop_status != 0) {
		if (operation_status != 0)
			operation_errno = stop_errno;
		else if (proto_status != 0)
			operation_errno = proto_errno;
		else if (ifdown_status != 0)
			operation_errno = ifdown_errno;
		else
			operation_errno = callback_errno;
		logmessage(LOGNAME,
			   "WAN interface shutdown incomplete (stop=%d protocol=%d interface=%d callbacks=%d); skipping final WAN state clear",
			   stop_status, proto_status, ifdown_status, callback_cleanup_status);
		goto abort_resume_detect;
	}
#if defined (USE_IPV6)
	if (ipv6_status != 0) {
		stop_errno = wan_teardown_first_error_errno(
			stop_errno, ipv6_status, errno);
		logmessage(LOGNAME, "WAN IPv6 teardown incomplete; skipping final WAN state clear");
		stop_status = ipv6_status;
		goto abort_resume_detect;
	}
#endif
	errno = 0;
	stop_status = clear_wan_state_status();
	if (stop_status != 0) {
		stop_errno = wan_teardown_first_error_errno(
			stop_errno, stop_status, errno);
		logmessage(LOGNAME,
			   "aborting WAN teardown because VPN runtime state clear failed (status=%d)",
			   stop_status);
		goto abort_resume_detect;
	}
	/*
	 * Keep proxy starts fenced until WAN state publication is complete. The
	 * release helper closes the descriptor even when explicit unlock fails.
	 */
	if (iptv_lock_fd >= 0) {
		if (iptv_proxy_lifecycle_lock_release(iptv_lock_fd) != 0) {
			int release_errno = errno > 0 ? errno : EIO;

			iptv_lock_fd = -1;
			stop_errno = wan_teardown_first_error_errno(
				stop_errno, -1, release_errno);
			logmessage(LOGNAME,
				   "WAN teardown could not release IPTV proxy lifecycle lock (status=%d)",
				   release_errno);
			stop_status = -1;
			goto abort_resume_detect;
		}
		iptv_lock_fd = -1;
	}
	control_wan_led_isp_state(0, 0);
	return 0;

abort_resume_detect:
	/* Release the proxy barrier before asking the monitor to recover. */
	if (iptv_lock_fd >= 0) {
		if (iptv_proxy_lifecycle_lock_release(iptv_lock_fd) != 0) {
			int release_errno = errno > 0 ? errno : EIO;

			if (stop_errno <= 0)
				stop_errno = release_errno;
			logmessage(LOGNAME,
				   "aborted WAN teardown could not release IPTV proxy lifecycle lock (status=%d)",
				   release_errno);
		}
		iptv_lock_fd = -1;
	}
	/* Every failure exits before a confirmed complete teardown; restore the
	 * monitor so it can observe or recover the still-live/partial WAN. */
	if (operation_errno <= 0)
		operation_errno = wan_teardown_first_error_errno(
			0, stop_status, stop_errno);
	errno = 0;
	resume_status = notify_run_detect_internet(2);
	resume_errno = errno;
	if (resume_status != 0)
		logmessage(LOGNAME,
			   "Internet monitor resume failed after aborted WAN teardown (status=%d)",
			   resume_status);
	abort_errno = wan_teardown_abort_errno(
		stop_status, operation_errno, resume_status, resume_errno);
	if (abort_errno > 0)
		errno = abort_errno;
	return wan_teardown_abort_status(stop_status, resume_status);
}

static int
run_wan_stop_under_vpn_lifecycle_lock(int (*operation)(void), const char *name)
{
	int lock_fd, result, saved_errno;

	lock_fd = vpn_server_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_errno = errno > 0 ? errno : EIO;

		logmessage(LOGNAME, "refusing %s: cannot lock VPN server lifecycle (errno=%d)",
			   name, lock_errno);
		errno = lock_errno;
		return -1;
	}
	result = operation();
	saved_errno = errno;
	if (vpn_server_lifecycle_lock_release(lock_fd) != 0) {
		int release_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot release VPN server lifecycle lock after %s (errno=%d)",
			   name, release_errno);
		if (result == 0) {
			result = -1;
			saved_errno = release_errno;
		}
	}
	if (result != 0) {
		if (saved_errno <= 0)
			saved_errno = result > 0 ? result : EIO;
		errno = saved_errno;
	}
	return result;
}

static int
stop_wan_ppp(void)
{
	return run_wan_stop_under_vpn_lifecycle_lock(stop_wan_ppp_locked, "WAN PPP stop");
}

int
stop_wan(void)
{
	int result, saved_errno;

	/*
	 * The VPN lifecycle barrier must cover PPP/VPN teardown. The IPTV proxy
	 * barrier is acquired later inside stop_wan_locked(), after all DHCP
	 * callbacks have exited; those callbacks need that same lock to finish
	 * their synchronous multicast deconfig work.
	 */
	result = run_wan_stop_under_vpn_lifecycle_lock(stop_wan_locked, "WAN stop");
	saved_errno = errno;
	if (result != 0) {
		if (saved_errno <= 0)
			saved_errno = result > 0 ? result : EIO;
		errno = saved_errno;
	} else {
		errno = saved_errno;
	}
	return result;
}

static int
get_wan_unit(char *wan_ifname)
{
	int unit;

	for (unit = 0; unit < 1; unit++) {
		if (strcmp(wan_ifname, get_wan_unit_value(unit, "ifname_t")) == 0)
			return unit;
		if (strcmp(wan_ifname, get_man_ifname(unit)) == 0)
			return unit;
	}

	/* fallback to unit 0 */
	return 0;
}

static int
is_ifunit_man(char *wan_ifname, int unit)
{
	int wan_proto = get_wan_unit_proto_for_manual_check(unit);
		if (wan_proto < 0)
			return 1;

	if (!is_usbnet_interface(wan_ifname) &&
	    (wan_proto == IPV4_WAN_PROTO_PPPOE ||
	     wan_proto == IPV4_WAN_PROTO_PPTP ||
	     wan_proto == IPV4_WAN_PROTO_L2TP))
		return 1;

	return 0;
}

static int
wan_modem_identity_snapshot_status(const char *wan_ifname, int unit,
				   int snapshot_mode, int *modem_unit_id,
				   int *wan_proto, int *is_manual)
{
	struct nvram_transaction transaction;
	char modem_key[32], configured_ifname_key[64];
	char ifname_key[64], proto_key[64];
	char manual_mode_key[32], manual_address_key[32];
	char modem_dev_text[32], ifname_text[IFNAMSIZ], proto_text[32];
	char configured_ifname[IFNAMSIZ], configured_transport_ifname[IFNAMSIZ];
	char manual_mode_text[16], manual_address[16];
	int length, api_result, saved_errno, status, end_status;
	int modem_devnum = 0, interface_index, is_usbnet;
	int configured_proto = 0, pppoe_manual_mode = 0;
	int manual_address_valid, transaction_started = 0;
	int protocol_snapshot_required = 0;

	if (!wan_ifname || !wan_ifname[0] || unit < 0 ||
	    (snapshot_mode < USB_MODEM_WAN_IDENTITY_ONLY ||
	     snapshot_mode > USB_MODEM_WAN_IDENTITY_RUNTIME) ||
	    !modem_unit_id || !wan_proto || !is_manual) {
		errno = EINVAL;
		return EINVAL;
	}
	*modem_unit_id = 0;
	*wan_proto = 0;
	*is_manual = 0;
	modem_dev_text[0] = '\0';
	ifname_text[0] = '\0';
	proto_text[0] = '\0';
	configured_ifname[0] = '\0';
	configured_transport_ifname[0] = '\0';
	manual_mode_text[0] = '\0';
	manual_address[0] = '\0';

	status = usb_modem_wan_format_nvram_key(unit, modem_key, sizeof(modem_key));
	if (status != 0)
		goto failed;
	length = snprintf(configured_ifname_key, sizeof(configured_ifname_key),
			  "wan%d_ifname", unit);
	if (length < 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}
	if ((size_t)length >= sizeof(configured_ifname_key)) {
		status = ENAMETOOLONG;
		goto failed;
	}
	length = snprintf(ifname_key, sizeof(ifname_key), "wan%d_ifname_t", unit);
	if (length < 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}
	if ((size_t)length >= sizeof(ifname_key)) {
		status = ENAMETOOLONG;
		goto failed;
	}
	length = snprintf(proto_key, sizeof(proto_key), "wan%d_proto", unit);
	if (length < 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}
	if ((size_t)length >= sizeof(proto_key)) {
		status = ENAMETOOLONG;
		goto failed;
	}
	length = snprintf(manual_mode_key, sizeof(manual_mode_key),
			  "wan%d_pppoe_man", unit);
	if (length < 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}
	if ((size_t)length >= sizeof(manual_mode_key)) {
		status = ENAMETOOLONG;
		goto failed;
	}
	length = snprintf(manual_address_key, sizeof(manual_address_key),
			  "wan%d_man_ipaddr", unit);
	if (length < 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}
	if ((size_t)length >= sizeof(manual_address_key)) {
		status = ENAMETOOLONG;
		goto failed;
	}

	errno = 0;
	api_result = wan_nvram_transaction_begin_callback(&transaction);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		goto failed;
	transaction_started = 1;

	status = rc_wan_nvram_copy_value(
		wan_nvram_transaction_get_callback, &transaction,
		modem_key, modem_dev_text, sizeof(modem_dev_text));
	if (status == 0)
		status = usb_modem_wan_parse_devnum_status(
			1, 0, modem_dev_text, &modem_devnum);
	interface_index = ppp_ifindex(wan_ifname);
	is_usbnet = is_usbnet_interface(wan_ifname);
	if (status == 0 && modem_devnum != 0 &&
	    interface_index < RAS_PPP_UNIT && is_usbnet)
		status = rc_wan_nvram_copy_value(
			wan_nvram_transaction_get_callback, &transaction,
			ifname_key, ifname_text, sizeof(ifname_text));

	if (status == 0)
		status = usb_modem_wan_callback_identity_resolve(
			wan_ifname, modem_devnum, 0, ifname_text, is_usbnet,
			interface_index, RAS_PPP_UNIT, 0, 0,
			IPV4_WAN_PROTO_PPPOE, IPV4_WAN_PROTO_PPTP,
			IPV4_WAN_PROTO_L2TP, IPV4_WAN_PROTO_IPOE_DHCP,
			IPV4_WAN_PROTO_IPOE_STATIC, 0,
			modem_unit_id, wan_proto, is_manual);

	if (status == 0)
		status = usb_modem_wan_protocol_snapshot_required(
			snapshot_mode, *modem_unit_id, &protocol_snapshot_required);

	if (status == 0 &&
	    snapshot_mode == USB_MODEM_WAN_IDENTITY_DHCP_CALLBACK) {
		/* Revalidate the complete callback identity at lease-handler entry. */
		status = rc_wan_nvram_copy_value(
			wan_nvram_transaction_get_callback, &transaction,
			configured_ifname_key, configured_ifname,
			sizeof(configured_ifname));
		if (status == 0)
			status = rc_wan_nvram_copy_value(
				wan_nvram_transaction_get_callback, &transaction,
				ifname_key, configured_transport_ifname,
				sizeof(configured_transport_ifname));
		if (status == 0)
			status = rc_wan_nvram_copy_value(
				wan_nvram_transaction_get_callback, &transaction,
				proto_key, proto_text, sizeof(proto_text));
		if (status == 0)
			status = wan_ipv4_startup_protocol_parse(
				proto_text, IPV4_WAN_PROTO_PPPOE, IPV4_WAN_PROTO_PPTP,
				IPV4_WAN_PROTO_L2TP, IPV4_WAN_PROTO_IPOE_DHCP,
				IPV4_WAN_PROTO_IPOE_STATIC, &configured_proto);
		if (status == 0 && *modem_unit_id == 0)
			status = usb_modem_wan_callback_identity_resolve(
				wan_ifname, modem_devnum, 0, ifname_text, is_usbnet,
				interface_index, RAS_PPP_UNIT, 0, configured_proto,
				IPV4_WAN_PROTO_PPPOE, IPV4_WAN_PROTO_PPTP,
				IPV4_WAN_PROTO_L2TP, IPV4_WAN_PROTO_IPOE_DHCP,
				IPV4_WAN_PROTO_IPOE_STATIC, 1,
				modem_unit_id, wan_proto, is_manual);

		/*
		 * The udhcpc entry-point check is only a launch-time fence. The
		 * lease handler takes this second identity snapshot immediately
		 * before side effects, so revalidate DHCP/manual mode inside the
		 * same transaction as the protocol and modem identity. A WAN can
		 * keep the same ifname while changing to static or PPPoE MAN.
		 */
		if (status == 0)
			status = rc_wan_nvram_copy_value(
				wan_nvram_transaction_get_callback, &transaction,
				manual_address_key, manual_address,
				sizeof(manual_address));
		if (status == 0 &&
		    dhcp_wan_callback_manual_selector_required(proto_text)) {
			status = rc_wan_nvram_copy_value(
				wan_nvram_transaction_get_callback, &transaction,
				manual_mode_key, manual_mode_text,
				sizeof(manual_mode_text));
			if (status == 0)
				status = rc_wan_nvram_parse_int_value(
					manual_mode_text, &pppoe_manual_mode);
		}
		if (status == 0) {
			manual_address_valid =
				dhcp_wan_manual_endpoint_address_is_valid(manual_address);
			if (!dhcp_wan_callback_mode_matches(
				    proto_text, pppoe_manual_mode,
				    manual_address_valid, 0))
				status = ENODEV;
		}
		if (status == 0 &&
		    !dhcp_wan_callback_interface_matches(
			    wan_ifname, configured_ifname,
			    configured_transport_ifname))
			status = ENODEV;
	}

	if (status == 0 &&
	    snapshot_mode == USB_MODEM_WAN_IDENTITY_RUNTIME &&
	    protocol_snapshot_required) {
		/* WAN-up's protocol and modem selector belong to one NVRAM generation. */
		status = rc_wan_nvram_copy_value(
			wan_nvram_transaction_get_callback, &transaction,
			proto_key, proto_text, sizeof(proto_text));
		if (status == 0)
			status = wan_ipv4_startup_protocol_parse(
				proto_text, IPV4_WAN_PROTO_PPPOE, IPV4_WAN_PROTO_PPTP,
				IPV4_WAN_PROTO_L2TP, IPV4_WAN_PROTO_IPOE_DHCP,
				IPV4_WAN_PROTO_IPOE_STATIC, &configured_proto);
		if (status == 0)
			status = usb_modem_wan_callback_identity_resolve(
				wan_ifname, modem_devnum, 0, ifname_text, is_usbnet,
				interface_index, RAS_PPP_UNIT, 0, configured_proto,
				IPV4_WAN_PROTO_PPPOE, IPV4_WAN_PROTO_PPTP,
				IPV4_WAN_PROTO_L2TP, IPV4_WAN_PROTO_IPOE_DHCP,
				IPV4_WAN_PROTO_IPOE_STATIC, 1,
				modem_unit_id, wan_proto, is_manual);
	}

	errno = 0;
	api_result = wan_nvram_transaction_end_callback(&transaction);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	transaction_started = 0;
	if (status == 0)
		status = end_status;
	if (status != 0)
		goto failed;
	errno = 0;
	return 0;

failed:
	if (transaction_started) {
		errno = 0;
		api_result = wan_nvram_transaction_end_callback(&transaction);
		saved_errno = errno;
		end_status = rc_wan_nvram_write_status(api_result, saved_errno);
		if (status == 0)
			status = end_status;
	}
	if (status <= 0)
		status = EIO;
	*modem_unit_id = 0;
	*wan_proto = 0;
	*is_manual = 0;
	errno = status;
	return status;
}

static int
is_ifunit_modem_status(char *wan_ifname, int unit, int *modem_unit_id)
{
	int wan_proto = 0, is_manual = 0;

	return wan_modem_identity_snapshot_status(
		wan_ifname, unit, USB_MODEM_WAN_IDENTITY_ONLY,
		modem_unit_id, &wan_proto, &is_manual);
}

/*
 * Firmware rollback does not retain start_wan()'s callback arguments.
 * Rebuild the same wired-IPoE EAPOL start gate from checked unit-0 settings.
 */
int
start_auth_eapol_if_configured(void)
{
	/*
	 * Firmware rollback has no WAN callback arguments. auth.c selects the
	 * route mode, protocol, interface, EAP selector, credentials and (when
	 * USB support is enabled) modem ownership from one NVRAM transaction.
	 */
	return start_auth_eapol_restore(0);
}

/*
 * Firmware rollback has no WAN-up callback arguments. Reconstruct the exact
 * legacy Kabinet start gate from checked unit-0 configuration instead of
 * starting lanauth on a modem, non-IPoE WAN, or disabled authentication mode.
 */
int
start_auth_kabinet_if_configured(void)
{
	char wan_ifname[IFNAMSIZ];
	const char *failed_read = "WAN interface identity";
	int status, modem_unit_id = 0;

	status = get_wan_unit_value_copy_status(
		0, "ifname_t", wan_ifname, sizeof(wan_ifname));
	if (status != 0)
		goto read_error;
	if (wan_ifname[0] == '\0') {
		status = EINVAL;
		goto read_error;
	}

	failed_read = "modem identity";
	status = is_ifunit_modem_status(wan_ifname, 0, &modem_unit_id);
	if (status != 0)
		goto read_error;
	if (modem_unit_id)
		return 0;

	/*
	 * start_auth_kabinet() reads route mode, protocol, interface and the
	 * shared wan_auth_mode in the same transaction as its credentials.
	 * Do not gate rollback on separately sampled wan0_auth_mode/protocol.
	 */
	return start_auth_kabinet();

read_error:
	if (status <= 0)
		status = errno > 0 ? errno : EIO;
	errno = status;
	logmessage(LOGNAME,
		   "Kabinet rollback skipped: cannot verify %s (status=%d)",
		   failed_read, status);
	return status;
}

static int
add_man_gateway_routes(char *man_ifname, int unit, int metric, int *gateway_route_status)
{
	struct wan_man_gateway_route_snapshot snapshot;
	int is_man_dns_auto, is_modem_active, wan_proto;
	int dns_mode_status, proto_status, modem_status;
	int status = 0, route_status, snapshot_status;
	int man_address_valid, man_netmask_valid, gateway_off_subnet;
	int gateway_route_required, gateway_status;
	char *next, *man_gate = snapshot.gateway, *man_addr = snapshot.wan_addr;
	char *man_mask = snapshot.wan_mask, *man_dns = snapshot.dns_servers;
	char word[100];

	if (gateway_route_status)
		*gateway_route_status = 0;

	snapshot_status = wan_man_gateway_route_snapshot_read(unit, &snapshot);
	if (snapshot_status != 0) {
		if (gateway_route_status)
			*gateway_route_status = snapshot_status;
		logmessage(LOGNAME,
			   "cannot snapshot MAN gateway/address/DNS state on %s (status=%d)",
			   man_ifname, snapshot_status);
		return snapshot_status;
	}
	/*
	 * Empty and exact 0.0.0.0 snapshots do not describe a unicast MAN
	 * gateway. In particular, an RFC3442 /0 route with next hop 0.0.0.0
	 * was already installed by add_dhcp_routes_by_prefix() above and is
	 * owned/removed through the DHCP route manifest, not this gateway path.
	 * Every other non-empty value must be a canonical usable unicast literal.
	 */
	gateway_status = wan_ipv4_gateway_route_required_status(
		man_gate, &gateway_route_required);
	if (gateway_status != 0) {
		status = route_status_accumulate(status, gateway_status);
		if (gateway_route_status)
			*gateway_route_status = route_status_accumulate(
				*gateway_route_status, gateway_status);
		errno = gateway_status;
		logmessage(LOGNAME,
			   "refusing invalid MAN gateway snapshot %s on %s (status=%d)",
			   man_gate, man_ifname, gateway_status);
		return status;
	}
	if (!gateway_route_required)
		return 0;

	man_address_valid = dhcp_wan_manual_endpoint_tuple_is_valid(
		man_addr, man_mask);
	man_netmask_valid = dhcp_lease_netmask_is_valid(man_mask);
	if (!man_address_valid || !man_netmask_valid) {
		status = route_status_accumulate(status, EINVAL);
		if (gateway_route_status)
			*gateway_route_status = route_status_accumulate(
				*gateway_route_status, EINVAL);
		logmessage(LOGNAME,
			   "invalid MAN address/netmask snapshot on %s; skipping host and DNS gateway routes",
			   man_ifname);
	}

	proto_status = snapshot.proto_status;
	modem_status = snapshot.modem_status;
	dns_mode_status = snapshot.dns_mode_status;
	wan_proto = snapshot.wan_proto;
	is_modem_active = snapshot.is_modem_active;
	is_man_dns_auto = snapshot.is_man_dns_auto;

	if (proto_status != 0) {
		status = route_status_accumulate(status, proto_status);
		if (gateway_route_status)
			*gateway_route_status = route_status_accumulate(
				*gateway_route_status, proto_status);
		logmessage(LOGNAME,
			   "cannot read WAN protocol in MAN route snapshot on %s; skipping optional PPPoE DNS routes (status=%d)",
			   man_ifname, proto_status);
	}
	if (modem_status != 0) {
		status = route_status_accumulate(status, modem_status);
		if (gateway_route_status)
			*gateway_route_status = route_status_accumulate(
				*gateway_route_status, modem_status);
		logmessage(LOGNAME,
			   "cannot read modem identity in MAN route snapshot on %s; skipping optional DNS route additions (status=%d)",
			   man_ifname, modem_status);
	}
	if (dns_mode_status != 0) {
		status = route_status_accumulate(status, dns_mode_status);
		if (gateway_route_status)
			*gateway_route_status = route_status_accumulate(
				*gateway_route_status, dns_mode_status);
		logmessage(LOGNAME,
			   "cannot read MAN DNS mode in route snapshot on %s; skipping optional DNS route additions (status=%d)",
			   man_ifname, dns_mode_status);
	}

	/*
	 * Do not blindly roll back successful additions after a later failure:
	 * the kernel route operation cannot distinguish a route created here
	 * from an identical route already owned by another path. Continue all
	 * attempts, report the first error, and let matching teardown remove the
	 * scoped route set.
	 */
	/* Do not interpret inet_addr() failures as an off-subnet gateway. */
	gateway_off_subnet = man_address_valid && man_netmask_valid &&
		!is_same_subnet(man_gate, man_addr, man_mask);
	if (route_status_gateway_host_route_required(
		    1, man_address_valid, man_netmask_valid,
		    gateway_off_subnet)) {
		route_status = route_add(man_ifname, metric, man_gate, NULL, "255.255.255.255");
		route_status = route_status_idempotent_add(route_status);
		status = route_status_accumulate(status, route_status);
		if (gateway_route_status)
			*gateway_route_status = route_status_accumulate(*gateway_route_status, route_status);
		if (route_status != 0)
			logmessage(LOGNAME, "failed to add MAN gateway host route %s on %s (error=%d)",
				   man_gate, man_ifname, route_status);
	}

	/* default route via default gateway */
	route_status = route_add(man_ifname, metric, "0.0.0.0", man_gate, "0.0.0.0");
	route_status = route_status_idempotent_add(route_status);
	status = route_status_accumulate(status, route_status);
	if (gateway_route_status)
		*gateway_route_status = route_status_accumulate(*gateway_route_status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME, "failed to add MAN default route via %s on %s (error=%d)",
			   man_gate, man_ifname, route_status);

	/* ... and to dns servers as well for demand ppp to work */
	if (wan_man_dns_route_add_allowed(proto_status,
					     wan_proto == IPV4_WAN_PROTO_PPPOE,
					     is_man_dns_auto, is_modem_active)) {
		foreach(word, man_dns, next) {
			if (resolver_ipv4_nameserver_is_usable(word) && inet_addr(word) != inet_addr(man_gate) &&
			    man_address_valid && man_netmask_valid &&
			    !is_same_subnet(word, man_addr, man_mask)) {
				route_status = route_add(man_ifname, metric, word, man_gate, "255.255.255.255");
				route_status = route_status_idempotent_add(route_status);
				status = route_status_accumulate(status, route_status);
				if (route_status != 0)
					logmessage(LOGNAME, "failed to add MAN DNS route %s via %s on %s (error=%d)",
						   word, man_gate, man_ifname, route_status);
			}
		}
	}

	return status;
}

static int
queue_wan_firewall_restart(const char *context)
{
	int status = notify_rc_status("restart_firewall_wan");

	if (status != 0)
		logmessage(LOGNAME,
			   "could not queue WAN firewall refresh after %s (errno=%d)",
			   context, errno ? errno : EIO);
	return status;
}

static int
man_up_internal_with_route_status(char *man_ifname, int unit, int is_static,
				  int *gateway_route_status,
				  int *dhcp_route_status)
{
	int status = 0, route_status, negative_failure_errno = 0;

	if (dhcp_route_status)
		*dhcp_route_status = 0;
	if (gateway_route_status)
		*gateway_route_status = 0;

	logmessage(LOGNAME, "%s %s (%s)", "MAN", "up", man_ifname);

	/* setup static wan routes via physical device */
	errno = 0;
	route_status = add_static_man_routes(man_ifname);
	negative_failure_errno = rc_service_start_first_negative_errno(
		status, negative_failure_errno, route_status, errno);
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME, "failed to add static MAN routes on %s (error=%d)",
			   man_ifname, route_status);

	if (!is_static) {
		/* and routes supplied via DHCP */
		errno = 0;
		route_status = add_dhcp_routes_by_prefix("wanx_", man_ifname, 0);
		negative_failure_errno = rc_service_start_first_negative_errno(
			status, negative_failure_errno, route_status, errno);
		status = route_status_accumulate(status, route_status);
		if (route_status != 0)
			logmessage(LOGNAME, "failed to add DHCP MAN routes on %s (error=%d)",
				   man_ifname, route_status);
	}

	/* and default route (metric 2) */
	errno = 0;
	route_status = add_man_gateway_routes(man_ifname, unit, 2, gateway_route_status);
	negative_failure_errno = rc_service_start_first_negative_errno(
		status, negative_failure_errno, route_status, errno);
	status = route_status_accumulate(status, route_status);

	/* Only route application determines whether udhcpc accepts this lease. */
	if (dhcp_route_status)
		*dhcp_route_status = status;

	if (!is_static) {
		/* A resolver refresh error must not tear down this live link. */
		errno = 0;
		route_status = refresh_resolvconf_nonfatal("MAN up", 0);
		negative_failure_errno = rc_service_start_first_negative_errno(
			status, negative_failure_errno, route_status, errno);
		status = route_status_accumulate(status, route_status);

		/* re-start firewall */
		errno = 0;
		route_status = queue_wan_firewall_restart("MAN up");
		negative_failure_errno = rc_service_start_first_negative_errno(
			status, negative_failure_errno, route_status, errno);
		status = route_status_accumulate(status, route_status);
	}

	/* Start multicast services and preserve their status for DHCP callers. */
	errno = 0;
	route_status = start_igmpproxy(man_ifname);
	negative_failure_errno = rc_service_start_first_negative_errno(
		status, negative_failure_errno, route_status, errno);
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME, "MAN multicast startup incomplete on %s (error=%d)",
			   man_ifname, route_status);

	/* Logging above must not erase the first negative operation's errno. */
	if (status < 0 && negative_failure_errno > 0)
		rc_service_lifecycle_restore_errno(negative_failure_errno);

	return status;
}

static int
man_up_internal(char *man_ifname, int unit, int is_static, int *gateway_route_status)
{
	return man_up_internal_with_route_status(
		man_ifname, unit, is_static, gateway_route_status, NULL);
}

void
man_up(char *man_ifname, int unit, int is_static)
{
	int status = man_up_internal(man_ifname, unit, is_static, NULL);

	if (status != 0)
		logmessage(LOGNAME, "MAN route setup incomplete on %s (error=%d)",
			   man_ifname, status);
}

static int
man_down_internal(char *man_ifname, int unit, int clear_dhcp_address)
{
	struct wan_man_gateway_route_snapshot snapshot;
	int wan_proto = 0, proto_status, is_modem_active, is_man_dns_auto;
	int dns_mode_status, modem_status, selector_status;
	int status = 0, route_status, snapshot_status;
	int first_failure_errno = 0;
	char *next, *man_gate, *man_addr, *man_mask, *man_dns;
	char word[100];

	static const struct rc_wan_nvram_value clear_address_values[] = {
		{ "wanx_ipaddr", "0.0.0.0" }
	};
	static const struct rc_wan_nvram_value clear_runtime_values[] = {
		{ "wanx_gateway", "" }, { "wanx_dns", "" },
		{ "wanx_domain", "" }, { "wanx_routes", "" },
		{ "wanx_routes_ms", "" }, { "wanx_routes_rfc", "" }
	};


	logmessage(LOGNAME, "%s %s (%s)", "MAN", "down", man_ifname);
	/*
	 * DHCP loss is already committed, so a monitor-pause failure must not
	 * prevent route/interface cleanup. Retain it as the callback's first
	 * error while continuing the idempotent teardown sequence.
	 */
	route_status = notify_pause_detect_internet();
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME,
			   "Internet monitor pause incomplete during MAN teardown (status=%d)",
			   route_status);
	snapshot_status = wan_man_gateway_route_snapshot_read(unit, &snapshot);
	if (snapshot_status != 0) {
		status = route_status_accumulate(status, snapshot_status);
		logmessage(LOGNAME,
			   "cannot snapshot MAN gateway/address/DNS and route selectors during teardown on %s (status=%d)",
			   man_ifname, snapshot_status);
		/*
		 * A failed transaction invalidates the complete tuple. A separately
		 * checked gateway may still authorize idempotent default-route removal,
		 * but without matching address/netmask/DNS fields never remove a /32
		 * or DNS host route from a partial snapshot.
		 */
		route_status = rc_wan_nvram_copy_value(
			wan_nvram_checked_get_callback, NULL, "wanx_gateway",
			snapshot.gateway, sizeof(snapshot.gateway));
		if (route_status != 0) {
			status = route_status_accumulate(status, route_status);
			logmessage(LOGNAME,
				   "cannot read MAN gateway fallback during teardown on %s (status=%d); skipping gateway route cleanup",
				   man_ifname, route_status);
		}
		/* The optional selectors were not read after a required tuple failure. */
		snapshot.proto_status = snapshot_status;
		snapshot.modem_status = snapshot_status;
		snapshot.dns_mode_status = snapshot_status;
	}

	proto_status = snapshot.proto_status;
	modem_status = snapshot.modem_status;
	dns_mode_status = snapshot.dns_mode_status;
	selector_status = wan_teardown_man_dns_route_remove_options_resolve(
		proto_status, snapshot.wan_proto,
		modem_status, snapshot.is_modem_active,
		dns_mode_status, snapshot.is_man_dns_auto,
		&wan_proto, &is_modem_active, &is_man_dns_auto);
	if (selector_status != 0) {
		status = route_status_accumulate(status, selector_status);
		logmessage(LOGNAME,
			   "invalid MAN route selector snapshot during teardown on %s (status=%d)",
			   man_ifname, selector_status);
	}
	if (snapshot_status == 0) {
		if (proto_status != 0) {
			status = route_status_accumulate(status, proto_status);
			logmessage(LOGNAME,
				   "cannot read WAN protocol in MAN teardown snapshot on %s; attempting conservative route cleanup (status=%d)",
				   man_ifname, proto_status);
		}
		if (modem_status != 0) {
			status = route_status_accumulate(status, modem_status);
			logmessage(LOGNAME,
				   "cannot read modem identity in MAN teardown snapshot on %s; attempting scoped DNS route cleanup (status=%d)",
				   man_ifname, modem_status);
		}
		if (dns_mode_status != 0) {
			status = route_status_accumulate(status, dns_mode_status);
			logmessage(LOGNAME,
				   "cannot read MAN DNS mode in teardown snapshot on %s; attempting DNS route removal (status=%d)",
				   man_ifname, dns_mode_status);
		}
	}

	man_gate = snapshot.gateway;
	man_addr = snapshot.wan_addr;
	man_mask = snapshot.wan_mask;
	man_dns = snapshot.dns_servers;

	route_status = dhcp_wan_route_transition_man_gateway_snapshot_status(
		man_gate, 1,
		wan_ipv4_legacy_literal_is_usable_unicast(man_addr),
		dhcp_lease_netmask_is_valid(man_mask));
	if (route_status != 0) {
		status = route_status_accumulate(status, route_status);
		logmessage(LOGNAME,
			   "invalid persisted MAN gateway/address/netmask tuple on %s (status=%d); preserving route metadata for retry",
			   man_ifname, route_status);
	}

	if (dhcp_wan_route_transition_old_gateway_is_valid(man_gate)) {
		if (wan_ipv4_legacy_literal_is_usable_unicast(man_addr) && dhcp_lease_netmask_is_valid(man_mask) &&
		    !is_same_subnet(man_gate, man_addr, man_mask)) {
			route_status = route_del(man_ifname, 2, man_gate, NULL, "255.255.255.255");
			if (!dhcp_lease_route_delete_is_ok(route_status)) {
				status = route_status_accumulate(status, route_status);
				logmessage(LOGNAME, "failed to delete MAN gateway host route %s on %s (error=%d)", man_gate, man_ifname, route_status);
			}
		}
		route_status = route_del(man_ifname, 2, "0.0.0.0", man_gate, "0.0.0.0");
		if (!dhcp_lease_route_delete_is_ok(route_status)) {
			status = route_status_accumulate(status, route_status);
			logmessage(LOGNAME, "failed to delete MAN default route via %s on %s (error=%d)", man_gate, man_ifname, route_status);
		}
		if (wan_man_dns_route_remove_allowed(proto_status,
						   wan_proto == IPV4_WAN_PROTO_PPPOE,
						   is_man_dns_auto, is_modem_active)) {
			foreach(word, man_dns, next) {
				if (resolver_ipv4_nameserver_is_usable(word) && inet_addr(word) != inet_addr(man_gate) &&
				    wan_ipv4_legacy_literal_is_usable_unicast(man_addr) && dhcp_lease_netmask_is_valid(man_mask) &&
				    !is_same_subnet(word, man_addr, man_mask)) {
					route_status = route_del(man_ifname, 2, word, man_gate, "255.255.255.255");
					if (!dhcp_lease_route_delete_is_ok(route_status)) {
						status = route_status_accumulate(status, route_status);
						logmessage(LOGNAME, "failed to delete MAN DNS route %s via %s on %s (error=%d)", word, man_gate, man_ifname, route_status);
					}
				}
			}
		}
	}

	route_status = del_dhcp_routes_by_prefix("wanx_", man_ifname, 0);
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME, "failed to delete DHCP MAN routes on %s (error=%d)", man_ifname, route_status);
	route_status = del_static_man_routes(man_ifname);
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME, "failed to delete static MAN routes on %s (error=%d)", man_ifname, route_status);

	if (status == 0) {
		if (clear_dhcp_address) {
			route_status = rc_wan_nvram_set_all_values(
				clear_address_values,
				(unsigned int)(sizeof(clear_address_values) /
					       sizeof(clear_address_values[0])),
				set_nvram_snapshot_value_status, NULL);
			status = route_status_accumulate(status, route_status);
			if (route_status != 0)
				logmessage(LOGNAME,
					   "failed to clear MAN DHCP address snapshot (status=%d)",
					   route_status);
		}
		/* Attempt every independent clear even if the address write failed. */
		route_status = rc_wan_nvram_set_all_values(
			clear_runtime_values,
			(unsigned int)(sizeof(clear_runtime_values) /
				       sizeof(clear_runtime_values[0])),
			set_nvram_snapshot_value_status, NULL);
		status = route_status_accumulate(status, route_status);
		if (route_status != 0)
			logmessage(LOGNAME,
				   "MAN runtime DNS/route snapshot clear incomplete (status=%d)",
				   route_status);
	} else {
		logmessage(LOGNAME, "MAN route teardown incomplete on %s (error=%d); preserving lease and route inventory", man_ifname, status);
	}

	errno = 0;
	route_status = refresh_resolvconf_nonfatal("MAN down", 0);
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, route_status, errno);
	status = route_status_accumulate(status, route_status);
	errno = 0;
	route_status = queue_wan_firewall_restart("MAN down");
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, route_status, errno);
	status = route_status_accumulate(status, route_status);
	errno = 0;
	route_status = stop_igmpproxy(man_ifname);
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, route_status, errno);
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME, "MAN multicast teardown incomplete on %s (error=%d)",
			   man_ifname, route_status);
	if (status < 0 && first_failure_errno > 0)
		rc_service_lifecycle_restore_errno(first_failure_errno);
	return status;
}

void
man_down(char *man_ifname, int unit)
{
	int status = man_down_internal(man_ifname, unit, 0);

	if (status != 0)
		logmessage(LOGNAME, "MAN route teardown incomplete on %s (error=%d)",
			   man_ifname, status);
}

static int
wan_up_internal_with_route_status(char *wan_ifname, int unit,
				  int is_static, int *dhcp_route_status)
{
	char wan_cnt[32], wan_addr[16], wan_mask[16], wan_gate[16];
	char script_postw[] = SCRIPT_POST_WAN;
	int wan_proto = 0, modem_unit_id, modem_status, is_manual = 0;
	int ppp_index, gateway_valid, gateway_off_subnet;
	int wan_address_valid, wan_netmask_valid;
	int status = 0, route_status, auth_status, auth_mode;
	int first_failure_errno = 0;
	int pppoemwan_status, pppoemwan_enabled;
	int gateway_arp_status, gateway_arp_enabled;
	int route_snapshot_status, wan_addr_status, wan_mask_status, wan_gate_status;
	int ifstats_status;
	uint64_t ifstats_rx_bytes, ifstats_tx_bytes;

	if (dhcp_route_status)
		*dhcp_route_status = 0;
#if defined (USE_IPV6)
	int ipv6_status, ipv6_type_status, ipv6_is_sit;
#endif

	logmessage(LOGNAME, "%s %s (%s)", "WAN", "up", wan_ifname);

	modem_status = wan_modem_identity_snapshot_status(
		wan_ifname, unit, USB_MODEM_WAN_IDENTITY_RUNTIME,
		&modem_unit_id, &wan_proto, &is_manual);
	if (modem_status != 0) {
		if (dhcp_route_status)
			*dhcp_route_status = modem_status;
		logmessage(LOGNAME,
			   "aborting WAN-up on %s because modem/protocol identity snapshot cannot be read (status=%d)",
			   wan_ifname, modem_status);
		errno = modem_status;
		return modem_status;
	}

	snprintf(wan_cnt, sizeof(wan_cnt), "%ld", uptime());
	set_wan_unit_value(unit, "uptime", wan_cnt);

	if (modem_unit_id || wan_proto != IPV4_WAN_PROTO_IPOE_STATIC) {
		ifstats_status = get_ifstats_bytes_status(
			wan_ifname, &ifstats_rx_bytes, &ifstats_tx_bytes);
		if (ifstats_status == 0) {
			snprintf(wan_cnt, sizeof(wan_cnt), "%llu", ifstats_rx_bytes);
			set_wan_unit_value(unit, "bytes_rx", wan_cnt);
			snprintf(wan_cnt, sizeof(wan_cnt), "%llu", ifstats_tx_bytes);
			set_wan_unit_value(unit, "bytes_tx", wan_cnt);
		} else {
			logmessage(LOGNAME,
				   "cannot establish WAN byte-counter baseline on %s (status=%d); preserving prior baseline",
				   wan_ifname, ifstats_status);
		}
	}

	/*
	 * Read gateway, address and netmask from one checked NVRAM generation.
	 * Independent nvram_safe_get()-backed reads can hide backend failures and
	 * mix DHCP renew generations while deciding whether a gateway /32 is needed.
	 */
	wan_addr[0] = '\0';
	wan_mask[0] = '\0';
	wan_gate[0] = '\0';
	route_snapshot_status = wan_unit_route_snapshot(
		unit, wan_gate, sizeof(wan_gate),
		wan_addr, sizeof(wan_addr),
		wan_mask, sizeof(wan_mask));
	if (route_snapshot_status != 0) {
		status = route_status_accumulate(status, route_snapshot_status);
		logmessage(LOGNAME,
			   "cannot read coherent WAN route snapshot during startup on %s (status=%d)",
			   wan_ifname, route_snapshot_status);
		wan_addr_status = route_snapshot_status;
		wan_mask_status = route_snapshot_status;

		/*
		 * Preserve the legacy default-route attempt when the tuple transaction
		 * fails, but do not infer gateway subnet ownership from mixed reads.
		 */
		wan_gate_status = get_wan_unit_value_copy_status(
			unit, "gateway", wan_gate, sizeof(wan_gate));
		if (wan_gate_status != 0) {
			status = route_status_accumulate(status, wan_gate_status);
			logmessage(LOGNAME,
				   "cannot read WAN gateway fallback during startup on %s (status=%d)",
				   wan_ifname, wan_gate_status);
		}
	} else {
		wan_addr_status = 0;
		wan_mask_status = 0;
		wan_gate_status = 0;
	}

	wan_address_valid = wan_addr_status == 0 &&
		dhcp_lease_ipv4_is_valid(wan_addr);
	wan_netmask_valid = wan_mask_status == 0 &&
		dhcp_lease_netmask_is_valid(wan_mask);
	if (wan_addr_status == 0 && !wan_address_valid) {
		wan_addr_status = EINVAL;
		status = route_status_accumulate(status, EINVAL);
		logmessage(LOGNAME,
			   "invalid WAN IPv4 address snapshot on %s; skipping gateway host route",
			   wan_ifname);
	}
	if (wan_mask_status == 0 && !wan_netmask_valid) {
		wan_mask_status = EINVAL;
		status = route_status_accumulate(status, EINVAL);
		logmessage(LOGNAME,
			   "invalid WAN netmask snapshot on %s; skipping gateway host route",
			   wan_ifname);
	}

	gateway_valid = 0;
	if (wan_gate_status == 0) {
		route_status = wan_ipv4_gateway_snapshot_status(wan_gate);
		if (route_status != 0) {
			status = route_status_accumulate(status, route_status);
			logmessage(LOGNAME,
				   "refusing invalid WAN gateway snapshot %s on %s (status=%d)",
				   wan_gate, wan_ifname, route_status);
		} else {
			gateway_valid = wan_gate[0] != '\0' &&
				strcmp(wan_gate, "0.0.0.0") != 0;
		}
	}
	ppp_index = ppp_ifindex(wan_ifname);
	gateway_off_subnet = gateway_valid && wan_address_valid &&
		wan_netmask_valid && ppp_index < 0 &&
		!is_same_subnet(wan_gate, wan_addr, wan_mask);

	/* Set the same off-subnet gateway host route that WAN teardown removes. */
	if (route_status_wan_gateway_host_route_required(
		    gateway_valid, wan_address_valid, wan_netmask_valid,
		    ppp_index, gateway_off_subnet)) {
		route_status = route_add(wan_ifname, 1, wan_gate, NULL, "255.255.255.255");
		route_status = route_status_idempotent_add(route_status);
		status = route_status_accumulate(status, route_status);
		if (route_status != 0)
			logmessage(LOGNAME, "failed to add WAN gateway host route %s on %s (error=%d)",
				   wan_gate, wan_ifname, route_status);
	}

	/* default route via default gateway */
	if (gateway_valid) {
		route_status = route_add(wan_ifname, 1, "0.0.0.0", wan_gate, "0.0.0.0");
		route_status = route_status_idempotent_add(route_status);
		status = route_status_accumulate(status, route_status);
		if (route_status != 0)
			logmessage(LOGNAME, "failed to add WAN default route via %s on %s (error=%d)",
				   wan_gate, wan_ifname, route_status);
	}

#if 0
	/* hack: avoid routing cycles, when both peer and server has the same IP (for PPTP or L2TP) */
	if (!modem_unit_id && (wan_proto == IPV4_WAN_PROTO_PPTP || wan_proto == IPV4_WAN_PROTO_L2TP)) {
		/* delete gateway route as it's no longer needed */
		if (gateway_valid)
			route_del(wan_ifname, 0, wan_gate, "0.0.0.0", "255.255.255.255");
	}
#endif

	/* Install interface dependent static routes. Keep attempting later setup
	 * steps after an individual route failure and preserve the first status. */
	route_status = add_static_wan_routes(wan_ifname);
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME, "failed to add static WAN routes on %s (error=%d)",
			   wan_ifname, route_status);

	/* Publish the global MAN gateway before static routes use it as a fallback. */
	if (!modem_unit_id && (wan_proto == IPV4_WAN_PROTO_IPOE_STATIC || wan_proto == IPV4_WAN_PROTO_IPOE_DHCP)) {
		route_status = set_nvram_snapshot_value_status(
			NULL, "wanx_gateway", gateway_valid ? wan_gate : "0.0.0.0");
		status = route_status_accumulate(status, route_status);
		if (route_status != 0) {
			logmessage(LOGNAME,
				   "failed to publish MAN gateway snapshot; skipping dependent static MAN routes (status=%d)",
				   route_status);
		} else {
			route_status = add_static_man_routes(wan_ifname);
			status = route_status_accumulate(status, route_status);
			if (route_status != 0)
				logmessage(LOGNAME, "failed to add static MAN routes on %s (error=%d)",
					   wan_ifname, route_status);
		}
	}

	/* Add dynamic routes supplied via DHCP (for NDIS or IPoE Auto) */
	if ((modem_unit_id == 2) || (!modem_unit_id && wan_proto == IPV4_WAN_PROTO_IPOE_DHCP)) {
		char prefix[16];
		snprintf(prefix, sizeof(prefix), "wan%d_", unit);
		route_status = add_dhcp_routes_by_prefix(prefix, wan_ifname, 0);
		status = route_status_accumulate(status, route_status);
		if (route_status != 0)
			logmessage(LOGNAME, "failed to add DHCP WAN routes on %s (error=%d)",
				   wan_ifname, route_status);
	}

	/* DHCP lease acceptance depends on the address/IPv4 route phase only. */
	if (dhcp_route_status)
		*dhcp_route_status = status;

#if defined (USE_IPV6)
	errno = 0;
	ipv6_type_status = is_wan_ipv6_type_sit_status(&ipv6_is_sit);
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, ipv6_type_status, errno);
	if (ipv6_type_status != 0) {
		status = route_status_accumulate(status, ipv6_type_status);
		logmessage(LOGNAME,
			   "cannot determine WAN IPv6 transport while bringing %s up (status=%d)",
			   wan_ifname, ipv6_type_status);
	} else if (ipv6_is_sit == 1 || ipv6_is_sit < 0) {
		errno = 0;
		ipv6_status = wan6_up(wan_ifname, unit);
		first_failure_errno = rc_service_start_first_negative_errno(
			status, first_failure_errno, ipv6_status, errno);
		status = route_status_accumulate(status, ipv6_status);
		if (ipv6_status != 0)
			logmessage(LOGNAME, "WAN IPv6 tunnel setup incomplete on %s (status=%d)",
				   wan_ifname, ipv6_status);
	}
#endif

	/* Resolver refresh failure is non-fatal to the established WAN link. */
	errno = 0;
	route_status = refresh_resolvconf_nonfatal("WAN up", 0);
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, route_status, errno);
	status = route_status_accumulate(status, route_status);

	if (!is_static) {
		/* re-start firewall */
		errno = 0;
		route_status = queue_wan_firewall_restart("WAN up");
		first_failure_errno = rc_service_start_first_negative_errno(
			status, first_failure_errno, route_status, errno);
		status = route_status_accumulate(status, route_status);
	}

	/* Start Kabinet only when the checked auth-mode read succeeds. */
	if (!modem_unit_id && (wan_proto == IPV4_WAN_PROTO_IPOE_STATIC || wan_proto == IPV4_WAN_PROTO_IPOE_DHCP)) {
		auth_status = get_wan_unit_value_int_status(unit, "auth_mode", &auth_mode);
		if (auth_status != 0) {
			status = route_status_accumulate(status, auth_status);
			logmessage(LOGNAME,
				   "cannot read WAN Kabinet authentication mode (status=%d)", auth_status);
		} else if (auth_mode == 1) {
			errno = 0;
		route_status = start_auth_kabinet();
		first_failure_errno = rc_service_start_first_negative_errno(
			status, first_failure_errno, route_status, errno);
			status = route_status_accumulate(status, route_status);
			if (route_status != 0)
				logmessage(LOGNAME, "WAN kabinet authentication startup incomplete (status=%d)", route_status);
		}
	}

	/* Start multicast router (for NDIS or IPoE) and retain its status. */
	if (ppp_ifindex(wan_ifname) < 0) {
		errno = 0;
		route_status = start_igmpproxy(wan_ifname);
		first_failure_errno = rc_service_start_first_negative_errno(
			status, first_failure_errno, route_status, errno);
		status = route_status_accumulate(status, route_status);
		if (route_status != 0)
			logmessage(LOGNAME, "WAN multicast startup incomplete on %s (error=%d)",
				   wan_ifname, route_status);
	}

	/* Notify the DDNS client only when configured, and preserve any failure. */
	errno = 0;
	route_status = notify_ddns_update();
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, route_status, errno);
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME, "WAN DDNS client update incomplete on %s (status=%d)",
			   wan_ifname, route_status);

	/* Notify watchdog for NTP update and retain signalling/recovery errors. */
	errno = 0;
	route_status = notify_watchdog_time();
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, route_status, errno);
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME, "WAN watchdog time notification incomplete (status=%d)", route_status);

	/* Queue the deferred VPN-client startup and preserve notification errors. */
	errno = 0;
	route_status = notify_rc_status("start_vpn_client");
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, route_status, errno);
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME, "WAN VPN client start notification incomplete (status=%d)",
			   route_status);

	/*
	 * A failed gateway-ARP enable read is not equivalent to a disabled setting:
	 * preserve the error in the WAN-up result rather than silently skipping
	 * the configured checker.
	 */
	if (!modem_unit_id && wan_proto == IPV4_WAN_PROTO_IPOE_DHCP) {
		gateway_arp_status = get_nvram_match_checked_status(
			"gw_arp_ping", "1", &gateway_arp_enabled);
		if (gateway_arp_status != 0) {
			status = route_status_accumulate(status, gateway_arp_status);
			logmessage(LOGNAME,
				   "cannot read gateway ARP checker enable setting (status=%d)",
				   gateway_arp_status);
		} else if (gateway_arp_enabled) {
			errno = 0;
			route_status = start_detect_wan_if_absent();
			first_failure_errno = rc_service_start_first_negative_errno(
				status, first_failure_errno, route_status, errno);
			if (route_status != 0)
				status = route_status_accumulate(status, route_status);
		}
	}

	if (gateway_valid)
		control_wan_led_isp_state(1, modem_unit_id);

	/* DI wakeup after 2 secs; retain launch/inventory/signal errors. */
	errno = 0;
	route_status = notify_run_detect_internet(2);
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, route_status, errno);
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME, "WAN Internet monitor notification incomplete (status=%d)", route_status);

	/* Only invoke the optional hook with a complete, stable IPv4 snapshot. */
	{
		int post_script_exists = 0;
		int post_script_check_status = check_if_file_exist_status(
			script_postw, &post_script_exists);

		if (post_script_check_status < 0)
			post_script_check_status = errno > 0 ? errno : EIO;
		if (post_script_check_status != 0) {
			status = route_status_accumulate(status, post_script_check_status);
			logmessage(LOGNAME,
				   "cannot inspect WAN post-up script %s (status=%d)",
				   script_postw, post_script_check_status);
		} else if (post_script_exists) {
			if (wan_addr_status != 0) {
				logmessage(LOGNAME,
					   "skipping WAN post-up script because the IPv4 address snapshot is invalid (status=%d)",
					   wan_addr_status);
			} else {
				errno = 0;
				route_status = eval(script_postw, "up", wan_ifname, wan_addr);
				route_status = rc_service_eval_failure_errno(route_status, errno);
				first_failure_errno = rc_service_start_first_negative_errno(
					status, first_failure_errno, route_status, errno);
				status = route_status_accumulate(status, route_status);
				if (route_status != 0)
					logmessage(LOGNAME, "WAN post-up script incomplete on %s (status=%d)",
						   wan_ifname, route_status);
			}
		}
	}
#if defined(APP_ZEROTIER)
	/*
	 * start_zerotier() owns the checked exact-string enable read and preserves
	 * the disabled no-op. Do not pre-gate it with an unchecked NVRAM matcher:
	 * a backend error must reach the WAN-up status accumulator.
	 */
	errno = 0;
	route_status = start_zerotier();
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, route_status, errno);
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME, "WAN ZeroTier startup incomplete (status=%d)",
			   route_status);
#endif
	pppoemwan_status = get_nvram_match_checked_status(
		"pppoemwan_enable", "1", &pppoemwan_enabled);
	if (pppoemwan_status != 0) {
		status = route_status_accumulate(status, pppoemwan_status);
		logmessage(LOGNAME,
			   "cannot read PPPoE-MWAN enable setting during WAN-up (status=%d)",
			   pppoemwan_status);
	} else if (pppoemwan_enabled) {
		errno = 0;
		route_status = eval("/usr/bin/detect.sh");
		route_status = rc_service_eval_failure_errno(route_status, errno);
		first_failure_errno = rc_service_start_first_negative_errno(
			status, first_failure_errno, route_status, errno);
		status = route_status_accumulate(status, route_status);
		if (route_status != 0)
			logmessage(LOGNAME, "WAN PPPoE-MWAN detection incomplete (status=%d)",
				   route_status);
	}
	if (status < 0 && first_failure_errno > 0)
		rc_service_lifecycle_restore_errno(first_failure_errno);
	return status;
}

static int
wan_up_internal(char *wan_ifname, int unit, int is_static)
{
	return wan_up_internal_with_route_status(
		wan_ifname, unit, is_static, NULL);
}

int
wan_up(char *wan_ifname, int unit, int is_static)
{
	int status = wan_up_internal(wan_ifname, unit, is_static);
	int saved_errno;

	saved_errno = (status == -1) ? (errno > 0 ? errno : EIO) : 0;
	if (status != 0)
		logmessage(LOGNAME, "WAN route setup incomplete on %s (error=%d)",
			   wan_ifname, status);
	if (saved_errno > 0)
		rc_service_lifecycle_restore_errno(saved_errno);
	return status;
}

static int
wan_down_internal(char *wan_ifname, int unit, int is_static,
		  int defer_authenticator_stop)
{
	static const struct rc_wan_nvram_value statistics_clear_values[] = {
		{ "uptime", "0" }, { "dltime", "0" },
		{ "bytes_rx", "0" }, { "bytes_tx", "0" }
	};
	char wan_addr[16], wan_gate[16], wan_mask[16];
	char script_postw[] = SCRIPT_POST_WAN;
	int wan_proto = 0, proto_status, modem_unit_id, modem_status;
	int identity_status, is_manual = 0;
	int ppp_index, gateway_valid, address_valid, netmask_valid, gateway_off_subnet;
	int status = 0, route_status, interface_cleanup_status;
	int first_failure_errno = 0;
	int auth_status, auth_mode;
	int pppoemwan_status, pppoemwan_enabled = 0;
	int statistics_status;
	int wan_addr_status, wan_gate_status, wan_mask_status;
	int route_snapshot_status;
	int force_clear_wan_dns, wan_dns_read_status, clear_wan_dns;
	char wanx_dns[256];
#if defined (USE_IPV6)
	int ipv6_status, ipv6_type_status, ipv6_is_sit;
#endif

	logmessage(LOGNAME, "%s %s (%s)", "WAN", "down", wan_ifname);
	/*
	 * The DHCP/PPP down callback is already in flight. Complete teardown even
	 * when pause fails, but do not discard the notification error.
	 */
	route_status = notify_pause_detect_internet();
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME,
			   "Internet monitor pause incomplete during WAN teardown (status=%d)",
			   route_status);

	/* Clear the temporary VPN resolver marker before the resolver rebuild. */
	route_status = set_nvram_value_status("vpnc_dns_t", "");
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME,
			   "failed to clear VPN resolver snapshot during WAN teardown (status=%d)",
			   route_status);
	if (!is_static) {
		errno = 0;
		route_status = notify_rc_status("stop_vpn_client");
		first_failure_errno = rc_service_start_first_negative_errno(
			status, first_failure_errno, route_status, errno);
		status = route_status_accumulate(status, route_status);
		if (route_status != 0)
			logmessage(LOGNAME,
				   "WAN VPN client stop notification incomplete (status=%d)",
				   route_status);
	}

#if defined (USE_IPV6)
	errno = 0;
	ipv6_type_status = is_wan_ipv6_type_sit_status(&ipv6_is_sit);
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, ipv6_type_status, errno);
	if (ipv6_type_status != 0) {
		status = route_status_accumulate(status, ipv6_type_status);
		/* Stop DHCPv6 callback work before declining an interface guess. */
		errno = 0;
		ipv6_status = wan6_down(wan_ifname, unit);
		first_failure_errno = rc_service_start_first_negative_errno(
			status, first_failure_errno, ipv6_status, errno);
		status = route_status_accumulate(status, ipv6_status);
		logmessage(LOGNAME,
			   "cannot determine WAN IPv6 transport during teardown on %s (status=%d)",
			   wan_ifname, ipv6_type_status);
		if (ipv6_status != 0)
			logmessage(LOGNAME, "WAN IPv6 best-effort teardown incomplete on %s (status=%d)",
				   wan_ifname, ipv6_status);
	} else if (ipv6_is_sit == 1 || ipv6_is_sit < 0) {
		errno = 0;
		ipv6_status = wan6_down(wan_ifname, unit);
		first_failure_errno = rc_service_start_first_negative_errno(
			status, first_failure_errno, ipv6_status, errno);
		status = route_status_accumulate(status, ipv6_status);
		if (ipv6_status != 0)
			logmessage(LOGNAME, "WAN IPv6 teardown incomplete on %s (status=%d)",
				   wan_ifname, ipv6_status);
	}
#endif

	identity_status = wan_modem_identity_snapshot_status(
		wan_ifname, unit, USB_MODEM_WAN_IDENTITY_RUNTIME,
		&modem_unit_id, &wan_proto, &is_manual);
	proto_status = identity_status;
	modem_status = identity_status;
	if (identity_status != 0) {
		status = route_status_accumulate(status, identity_status);
		logmessage(LOGNAME,
			   "cannot read coherent WAN modem/protocol snapshot during teardown on %s (status=%d); cleaning lease routes and auth state conservatively",
			   wan_ifname, identity_status);
	}

	/* Remove only the lease-derived routes that this WAN path installed. */
	if (modem_status != 0 || modem_unit_id == 2 ||
	    (!modem_unit_id && (proto_status != 0 ||
			       wan_proto == IPV4_WAN_PROTO_IPOE_DHCP))) {
		char prefix[16];
		snprintf(prefix, sizeof(prefix), "wan%d_", unit);
		route_status = del_dhcp_routes_by_prefix(prefix, wan_ifname, 0);
		status = route_status_accumulate(status, route_status);
		if (route_status != 0)
			logmessage(LOGNAME, "failed to delete WAN DHCP routes on %s (error=%d)",
				   wan_ifname, route_status);
	}

	/* Stop multicast router (for NDIS or IPoE) and retain its status. */
	if (ppp_ifindex(wan_ifname) < 0) {
		errno = 0;
		route_status = stop_igmpproxy(wan_ifname);
		first_failure_errno = rc_service_start_first_negative_errno(
			status, first_failure_errno, route_status, errno);
		status = route_status_accumulate(status, route_status);
		if (route_status != 0)
			logmessage(LOGNAME, "WAN multicast teardown incomplete on %s (error=%d)",
				   wan_ifname, route_status);
	}

	/*
	 * A DHCP/route-down callback may stop Kabinet authentication immediately.
	 * The explicit stop_wan path defers this cleanup until every managed WAN
	 * interface has passed its checked ifdown, so a live endpoint never loses
	 * its authenticator on an aborted whole-WAN teardown.
	 */
	if (modem_status != 0 || (!modem_unit_id && (proto_status != 0 ||
			wan_proto == IPV4_WAN_PROTO_IPOE_STATIC ||
			wan_proto == IPV4_WAN_PROTO_IPOE_DHCP))) {
		auth_status = get_wan_unit_value_int_status(unit, "auth_mode", &auth_mode);
		if (auth_status != 0) {
			status = route_status_accumulate(status, auth_status);
			if (defer_authenticator_stop)
				logmessage(LOGNAME,
					   "cannot read WAN Kabinet auth mode during teardown (status=%d); deferring defensive stop until checked interface shutdown",
					   auth_status);
			else
				logmessage(LOGNAME,
					   "cannot read WAN Kabinet auth mode during teardown (status=%d); stopping defensively",
					   auth_status);
		}
		if (wan_teardown_route_authenticator_stop_allowed(
				defer_authenticator_stop, auth_status != 0 || auth_mode == 1)) {
			errno = 0;
			route_status = stop_auth_kabinet();
			first_failure_errno = rc_service_start_first_negative_errno(
				status, first_failure_errno, route_status, errno);
			status = route_status_accumulate(status, route_status);
			if (route_status != 0)
				logmessage(LOGNAME, "WAN kabinet authentication teardown incomplete (status=%d)", route_status);
		}
	}

	/*
	 * The default route can be removed with a checked gateway-only read, but
	 * the optional gateway /32 is owned by this WAN only when gateway,
	 * address and netmask came from one NVRAM transaction. Never combine
	 * independently read generations to make that ownership decision.
	 */
	ppp_index = ppp_ifindex(wan_ifname);
	pppoemwan_status = get_nvram_match_checked_status(
		"pppoemwan_enable", "1", &pppoemwan_enabled);
	if (pppoemwan_status != 0) {
		status = route_status_accumulate(status, pppoemwan_status);
		logmessage(LOGNAME,
			   "cannot read PPPoE-MWAN enable setting during WAN-down (status=%d)",
			   pppoemwan_status);
	}

	wan_addr_status = 0;
	wan_gate_status = 0;
	wan_mask_status = 0;
	wan_addr[0] = '\0';
	wan_gate[0] = '\0';
	wan_mask[0] = '\0';
	address_valid = 0;
	netmask_valid = 0;
	gateway_off_subnet = 0;
	if (ppp_index < 0) {
		route_snapshot_status = wan_unit_route_snapshot(
			unit, wan_gate, sizeof(wan_gate),
			wan_addr, sizeof(wan_addr),
			wan_mask, sizeof(wan_mask));
		if (route_snapshot_status != 0) {
			status = route_status_accumulate(status, route_snapshot_status);
			logmessage(LOGNAME,
				   "cannot read coherent WAN route snapshot during teardown on %s (status=%d)",
				   wan_ifname, route_snapshot_status);
			/* Preserve best-effort default-route cleanup without authorizing /32 deletion. */
			wan_addr_status = route_snapshot_status;
			wan_mask_status = route_snapshot_status;
			wan_gate_status = get_wan_unit_value_copy_status(
				unit, "gateway", wan_gate, sizeof(wan_gate));
			if (wan_gate_status != 0) {
				status = route_status_accumulate(status, wan_gate_status);
				logmessage(LOGNAME,
					   "cannot read WAN gateway fallback during teardown on %s (status=%d)",
					   wan_ifname, wan_gate_status);
			}
		}
	} else {
		/*
		 * PPP links do not use the gateway /32 ownership decision, but retain
		 * the checked address needed by the later conntrack flush.
		 */
		wan_addr_status = get_wan_unit_value_copy_status(
			unit, "ipaddr", wan_addr, sizeof(wan_addr));
		if (wan_addr_status != 0) {
			status = route_status_accumulate(status, wan_addr_status);
			logmessage(LOGNAME,
				   "cannot read WAN IPv4 address snapshot during teardown on %s (status=%d)",
				   wan_ifname, wan_addr_status);
		}
		wan_gate_status = get_wan_unit_value_copy_status(
			unit, "gateway", wan_gate, sizeof(wan_gate));
		if (wan_gate_status != 0) {
			status = route_status_accumulate(status, wan_gate_status);
			logmessage(LOGNAME,
				   "cannot read WAN gateway snapshot during teardown on %s (status=%d)",
				   wan_ifname, wan_gate_status);
		}
	}

	gateway_valid = 0;
	if (wan_gate_status == 0) {
		route_status = wan_ipv4_legacy_gateway_snapshot_cleanup_status(wan_gate);
		if (route_status != 0) {
			status = route_status_accumulate(status, route_status);
			logmessage(LOGNAME,
				   "refusing invalid WAN gateway snapshot %s on %s (status=%d)",
				   wan_gate, wan_ifname, route_status);
		} else {
			gateway_valid = wan_gate[0] != '\0' &&
				strcmp(wan_gate, "0.0.0.0") != 0;
		}
	}
	if (gateway_valid) {
		if (wan_teardown_legacy_default_route_delete_allowed(
			    ppp_index, pppoemwan_status, pppoemwan_enabled)) {
			route_status = route_del(wan_ifname, 1, "0.0.0.0", wan_gate, "0.0.0.0");
			if (!dhcp_lease_route_delete_is_ok(route_status)) {
				status = route_status_accumulate(status, route_status);
				logmessage(LOGNAME, "failed to delete WAN default route via %s on %s (error=%d)",
					   wan_gate, wan_ifname, route_status);
			}
		} else if (ppp_index >= 0 && pppoemwan_status == 0) {
			logmessage(LOGNAME,
				   "deferring PPPoE-MWAN multipath default-route reconciliation for %s",
				   wan_ifname);
		} else if (ppp_index >= 0) {
			logmessage(LOGNAME,
				   "skipping PPP default-route ioctl deletion on %s because PPPoE-MWAN state is unknown",
				   wan_ifname);
		}

		if (ppp_index < 0 && wan_addr_status == 0 && wan_mask_status == 0) {
			address_valid = wan_ipv4_legacy_literal_is_usable_unicast(wan_addr);
			if (!address_valid) {
				status = route_status_accumulate(status, EINVAL);
				logmessage(LOGNAME,
					   "invalid WAN IPv4 address snapshot during teardown on %s",
					   wan_ifname);
			} else {
				netmask_valid = dhcp_lease_netmask_is_valid(wan_mask);
				if (!netmask_valid) {
					wan_mask_status = EINVAL;
					status = route_status_accumulate(status, EINVAL);
					logmessage(LOGNAME,
						   "invalid WAN netmask snapshot during teardown on %s",
						   wan_ifname);
				} else {
					gateway_off_subnet =
						!is_same_subnet(wan_gate, wan_addr, wan_mask);
				}
			}
		}
		if (wan_teardown_gateway_host_route_required(
			    wan_gate_status, wan_addr_status, wan_mask_status,
			    gateway_valid, address_valid, netmask_valid,
			    ppp_index, gateway_off_subnet)) {
			route_status = route_del(wan_ifname, 1, wan_gate, NULL,
						 "255.255.255.255");
			route_status = route_status_idempotent_delete(route_status);
			status = route_status_accumulate(status, route_status);
			if (route_status != 0)
				logmessage(LOGNAME,
					   "failed to delete WAN gateway host route %s on %s (error=%d)",
					   wan_gate, wan_ifname, route_status);
		}
	}

	/* Remove interface dependent static routes */
	route_status = del_static_wan_routes(wan_ifname);
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME, "failed to delete static WAN routes on %s (error=%d)",
			   wan_ifname, route_status);

	/*
	 * Preserve the demand-PPP DNS snapshot unless MAN DNS is known to remain.
	 * A failed global NVRAM read is not an empty setting: retain the indexed
	 * snapshot and report the read failure while continuing independent cleanup.
	 */
	force_clear_wan_dns = wan_teardown_force_clear_dns_snapshot(
		modem_status, modem_unit_id, proto_status,
		wan_proto == IPV4_WAN_PROTO_IPOE_STATIC,
		wan_proto == IPV4_WAN_PROTO_IPOE_DHCP);
	wan_dns_read_status = route_status_accumulate(proto_status, modem_status);
	if (wan_dns_read_status == 0 && !force_clear_wan_dns)
		wan_dns_read_status = rc_wan_nvram_copy_value(
			wan_nvram_checked_get_callback, NULL, "wanx_dns",
			wanx_dns, sizeof(wanx_dns));
	route_status = wan_teardown_should_clear_dns_snapshot(
		force_clear_wan_dns, wan_dns_read_status,
		force_clear_wan_dns ? NULL : wanx_dns, &clear_wan_dns);
	if (route_status != 0) {
		status = route_status_accumulate(status, route_status);
		logmessage(LOGNAME,
			   "cannot determine whether MAN DNS remains during WAN teardown on %s (status=%d); retaining indexed WAN DNS",
			   wan_ifname, route_status);
	} else if (clear_wan_dns) {
		route_status = set_wan_unit_value_status(unit, "dns", "");
		status = route_status_accumulate(status, route_status);
		if (route_status != 0)
			logmessage(LOGNAME,
				   "failed to clear indexed WAN DNS snapshot on %s (status=%d)",
				   wan_ifname, route_status);
	}

	/* Resolver refresh failure must not block WAN teardown/cleanup. */
	errno = 0;
	route_status = refresh_resolvconf_nonfatal("WAN down", 0);
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, route_status, errno);
	status = route_status_accumulate(status, route_status);

	if (modem_status == 0 && !modem_unit_id && proto_status == 0 &&
	    wan_proto == IPV4_WAN_PROTO_IPOE_STATIC) {
		errno = 0;
		route_status = ifconfig(wan_ifname, IFUP, "0.0.0.0", NULL);
		first_failure_errno = rc_service_start_first_negative_errno(
			status, first_failure_errno, route_status, errno);
		status = route_status_accumulate(status, route_status);
		if (rc_wan_static_ipoe_clear_failure_requires_ifdown(1, route_status)) {
			logmessage(LOGNAME, "failed to clear static WAN address on %s (error=%d); forcing interface down",
				   wan_ifname, route_status);
			errno = 0;
			interface_cleanup_status = ifconfig(wan_ifname, 0, NULL, NULL);
			first_failure_errno = rc_service_start_first_negative_errno(
				status, first_failure_errno, interface_cleanup_status, errno);
			status = route_status_accumulate(status, interface_cleanup_status);
			if (interface_cleanup_status != 0)
				logmessage(LOGNAME, "failed to take static WAN interface %s down after address cleanup failure (status=%d)",
					   wan_ifname, interface_cleanup_status);
		}
	}

	/* Flush conntrack only when the checked previous WAN address is valid. */
	if (wan_addr_status == 0 && is_valid_ipv4(wan_addr)) {
		route_status = flush_conntrack_table(wan_addr);
		status = route_status_accumulate(status, route_status);
		if (route_status != 0)
			logmessage(LOGNAME, "WAN conntrack cleanup failed on %s (status=%d)",
				   wan_ifname, route_status);
	} else
		snprintf(wan_addr, sizeof(wan_addr), "0.0.0.0");

	control_wan_led_isp_state(0, 0);

	/*
	 * Statistics are diagnostic state, not a prerequisite for route or
	 * interface teardown. Attempt every clear with errno reporting, but do
	 * not let a stale counter prevent WAN-down completion.
	 */
	statistics_status = rc_wan_nvram_set_all_values(
		statistics_clear_values,
		(unsigned int)(sizeof(statistics_clear_values) /
			       sizeof(statistics_clear_values[0])),
		set_wan_unit_value_status_callback, &unit);
	if (statistics_status != 0)
		logmessage(LOGNAME,
			   "WAN statistics snapshot clear incomplete for unit %d (status=%d); teardown continues",
			   unit, statistics_status);

	/* Call the optional post-WAN hook and preserve inspection/exit status. */
	{
		int post_script_exists = 0;
		int post_script_check_status = check_if_file_exist_status(
			script_postw, &post_script_exists);

		if (post_script_check_status < 0)
			post_script_check_status = errno > 0 ? errno : EIO;
		if (post_script_check_status != 0) {
			status = route_status_accumulate(status, post_script_check_status);
			logmessage(LOGNAME,
				   "cannot inspect WAN post-down script %s (status=%d)",
				   script_postw, post_script_check_status);
		} else if (post_script_exists) {
			errno = 0;
			route_status = eval(script_postw, "down", wan_ifname, wan_addr);
			route_status = rc_service_eval_failure_errno(route_status, errno);
			status = route_status_accumulate(status, route_status);
			if (route_status != 0)
				logmessage(LOGNAME, "WAN post-down script incomplete on %s (status=%d)",
					   wan_ifname, route_status);
		}
	}
	if (pppoemwan_status == 0 && pppoemwan_enabled) {
		errno = 0;
		route_status = eval("/usr/bin/detect.sh");
		route_status = rc_service_eval_failure_errno(route_status, errno);
		status = route_status_accumulate(status, route_status);
		if (route_status != 0)
			logmessage(LOGNAME, "WAN PPPoE-MWAN reconfiguration incomplete (status=%d)",
				   route_status);
	}

	if (status < 0 && first_failure_errno > 0)
		rc_service_lifecycle_restore_errno(first_failure_errno);
	return status;
}

int
wan_down(char *wan_ifname, int unit, int is_static)
{
	int status = wan_down_internal(wan_ifname, unit, is_static, 0);
	int saved_errno = (status == -1) ? (errno > 0 ? errno : EIO) : 0;

	if (status != 0)
		logmessage(LOGNAME, "WAN route teardown incomplete on %s (error=%d)",
			   wan_ifname, status);
	if (saved_errno > 0)
		rc_service_lifecycle_restore_errno(saved_errno);
	return status;
}

static int
merge_l2tp_server_start_status(int wan_status, int remote_service_status,
			       int wan_start_errno)
{
	int l2tp_enabled = 0;
	int l2tp_config_status;
	int l2tp_config_errno;
	int xl2tp_status = 0;
	int xl2tp_errno = 0;
	int status;
	int failure_errno;

	errno = 0;
	l2tp_config_status = get_nvram_match_checked_status(
		"l2tp_srv_t", "1", &l2tp_enabled);
	l2tp_config_errno = errno;
	if (l2tp_config_status != 0)
		logmessage(LOGNAME,
			   "cannot read L2TP server enable setting after WAN start (status=%d)",
			   l2tp_config_status);

	/*
	 * The shared xl2tpd instance can expose the configured L2TP VPN server.
	 * An unverified WAN route must not start that remote-facing daemon, even
	 * when a previous VPN-server invocation left its ownership marker set.
	 */
	if (route_status_l2tp_server_start_allowed(
		    remote_service_status, l2tp_config_status, l2tp_enabled)) {
		/* safe_start_xl2tpd() returns 1 when the shared daemon is already running. */
		errno = 0;
		xl2tp_status = safe_start_xl2tpd();
		xl2tp_errno = errno;
		if (xl2tp_status < 0)
			logmessage(LOGNAME,
				   "L2TP server start failed after WAN start (status=%d)",
				   xl2tp_status);
	} else if (remote_service_status != 0 && l2tp_config_status == 0 && l2tp_enabled) {
		logmessage(LOGNAME,
			   "L2TP server startup skipped because WAN route readiness was not verified (status=%d)",
			   remote_service_status);
	}

	status = route_status_l2tp_server_start_result(
		wan_status, l2tp_config_status, xl2tp_status);
	failure_errno = route_status_l2tp_server_start_failure_errno(
		status, wan_status, wan_start_errno,
		l2tp_config_status, l2tp_config_errno,
		xl2tp_status, xl2tp_errno);
	if (failure_errno > 0)
		rc_service_lifecycle_restore_errno(failure_errno);
	return status;
}

int
full_restart_wan_with_start_status(int *remote_service_status_out)
{
	int status;
	int wan_start_status;
	int wan_start_errno;
	int wan_remote_service_status = 0;
	int detect_link_status;
	int reset_status;
	int static_lan_route_status;
	int switch_vlan_status;
	int switch_bridge_mode = SWAPI_WAN_BRIDGE_DISABLE;
	int switch_vlan_quiesce_status;
	int wan_restore_quiesce_status;
	int route_flush_status;
	int route_ifname_status;
	int is_ap_mode = 0, ap_mode_status, ifname_status;
	int listener_policy_status;
	unsigned int route_ifname_count;
	char man_ifname[16], man_ifname_nvram[16];
	char *route_ifnames[2];

	/* Earlier failures must remain fail-closed for the VPN start decision. */
	if (remote_service_status_out)
		*remote_service_status_out = EIO;

	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	if (ap_mode_status != 0) {
		logmessage(LOGNAME,
			   "aborting full WAN restart because AP/router mode cannot be verified (status=%d)",
			   ap_mode_status);
		/*
		 * A WAN restart can be the only notification delivered for a mode
		 * transition. Do not leave wildcard listeners running when the mode
		 * read fails: revoke them using the same runtime policy as netfilter.
		 */
		listener_policy_status =
			services_refresh_protected_listeners_runtime_policy(
				ap_mode_status, is_ap_mode, EIO);
		return rc_first_service_start_status(
			ap_mode_status, listener_policy_status);
	}
	if (is_ap_mode) {
		/*
		 * Router-only VPN and UPnP listeners must be stopped on AP transition.
		 * AP-local management listeners remain allowed by the runtime policy.
		 */
		listener_policy_status =
			services_refresh_protected_listeners_runtime_policy(
				0, is_ap_mode, EIO);
		if (listener_policy_status != 0)
			logmessage(LOGNAME,
				   "listener containment incomplete during AP-mode WAN restart (status=%d)",
				   listener_policy_status);
		return listener_policy_status;
	}

	/*
	 * AP boot is allowed to run local wildcard listeners without a router
	 * firewall. A WAN-only notification may be the sole signal for switching
	 * into router mode, so revoke that exception before any WAN restart side
	 * effects. Until netfilter is refreshed, remain fail-closed.
	 */
	listener_policy_status =
		services_revoke_ap_boot_listener_exception_on_router_mode(
			ap_mode_status, is_ap_mode);
	if (listener_policy_status != 0) {
		logmessage(LOGNAME,
			   "aborting router-mode WAN restart because AP-boot listener containment failed (status=%d)",
			   listener_policy_status);
		return listener_policy_status;
	}

	/*
	 * Read the route-flush interface before stopping WAN or changing router
	 * state. get_man_ifname() is backed by nvram_safe_get(), which cannot
	 * distinguish an empty setting from a transient NVRAM read failure.
	 */
	ifname_status = get_wan_unit_value_copy_status(
		0, "ifname", man_ifname_nvram, sizeof(man_ifname_nvram));
	if (ifname_status != 0) {
		errno = ifname_status;
		logmessage(LOGNAME,
			   "aborting full WAN restart because manual interface cannot be read (status=%d)",
			   ifname_status);
		return ifname_status;
	}
	if (man_ifname_nvram[0]) {
		ifname_status = wan_ifname_copy(
			man_ifname, sizeof(man_ifname), man_ifname_nvram);
		if (ifname_status != 0) {
			errno = ifname_status;
			logmessage(LOGNAME,
				   "aborting full WAN restart because manual interface is invalid (status=%d)",
				   ifname_status);
			return ifname_status;
		}
	} else {
		man_ifname[0] = '\0';
	}

	/*
	 * No manual interface is a valid empty configuration: still flush the
	 * bridge and global route cache, but never pass an empty device to ip.
	 * Select and validate the complete route set before stopping WAN services.
	 */
	route_ifname_status = rc_wan_route_flush_select_interfaces(
		man_ifname, IFNAME_BR, route_ifnames,
		sizeof(route_ifnames) / sizeof(route_ifnames[0]),
		&route_ifname_count);
	if (route_ifname_status != 0) {
		errno = route_ifname_status;
		logmessage(LOGNAME,
			   "aborting full WAN restart because route-flush interface selection failed (status=%d)",
			   route_ifname_status);
		return route_ifname_status;
	}

	status = update_router_mode();
	if (status != 0) {
		logmessage(LOGNAME,
			   "aborting full WAN restart because router-mode NVRAM refresh failed (status=%d)",
			   status);
		return status;
	}
	status = stop_wan();
	if (status != 0) {
		logmessage(LOGNAME, "aborting full WAN restart because services did not stop (status=%d)",
			   status);
		return status;
	}
	route_flush_status = rc_wan_route_flush_and_cache_apply(
		route_ifnames, route_ifname_count, clear_if_route4, flush_route_caches);
	if (route_flush_status != 0) {
		status = rc_wan_restore_lan_routes_after_failed_step(
			route_flush_status, IFNAME_BR, add_static_lan_routes,
			&static_lan_route_status);
		if (static_lan_route_status != 0)
			logmessage(LOGNAME,
				   "static LAN route restoration also failed after interface route flush error (status=%d)",
				   static_lan_route_status);
		logmessage(LOGNAME, "aborting full WAN restart because interface routes or the global route cache could not be flushed (status=%d)",
			   status);
		return wan_start_abort_with_error_state(status);
	}
	status = phy_clear_mac_table();
	if (status != 0) {
		status = rc_wan_restore_lan_routes_after_failed_step(
			status, IFNAME_BR, add_static_lan_routes,
			&static_lan_route_status);
		if (static_lan_route_status != 0)
			logmessage(LOGNAME,
				   "static LAN route restoration also failed after switch MAC table clear error (status=%d)",
				   static_lan_route_status);
		logmessage(LOGNAME, "aborting full WAN restart because switch MAC table could not be cleared (status=%d)",
			   status);
		return wan_start_abort_with_error_state(status);
	}
	reset_status = reset_wan_vars_status();
	if (reset_status != 0) {
		status = rc_wan_restore_lan_routes_after_failed_reset(
			reset_status, IFNAME_BR, add_static_lan_routes,
			&static_lan_route_status);
		if (static_lan_route_status != 0)
			logmessage(LOGNAME,
				   "static LAN route restoration also failed after WAN protocol staging error (status=%d)",
				   static_lan_route_status);
		logmessage(LOGNAME,
			   "aborting full WAN restart because configured WAN protocol staging failed (status=%d)",
			   reset_status);
		return wan_start_abort_with_error_state(status);
	}
	status = add_static_lan_routes(IFNAME_BR);
	if (status != 0) {
		/*
		 * The first static-route installation may race a transient route
		 * table update. Retry the idempotent LAN route restoration before
		 * aborting; never start WAN on a partially restored LAN route set.
		 */
		status = rc_wan_restore_lan_routes_after_failed_step(
			status, IFNAME_BR, add_static_lan_routes,
			&static_lan_route_status);
		if (static_lan_route_status != 0)
			logmessage(LOGNAME,
				   "static LAN route recovery also failed after initial route setup error (status=%d)",
				   static_lan_route_status);
		logmessage(LOGNAME, "aborting full WAN restart because static LAN routes could not be restored (status=%d)",
			   status);
		return wan_start_abort_with_error_state(status);
	}
	status = select_usb_modem_to_wan();
	if (status != 0) {
		logmessage(LOGNAME,
			   "aborting full WAN restart because USB modem selection could not be published (status=%d)",
			   status);
		return wan_start_abort_with_error_state(status);
	}
	detect_link_status = notify_reset_detect_link();
	if (detect_link_status != 0)
		logmessage(LOGNAME,
			   "WAN switch restart continues after detect_link reset notification failed (status=%d)",
			   detect_link_status);
	switch_vlan_status = switch_config_vlan_with_result(0, &switch_bridge_mode);
	if (switch_vlan_status != 0) {
		switch_vlan_quiesce_status = rc_bridge_vlan_topology_requiesce_wan(
			switch_vlan_status, phy_ports_wan_power);
		if (switch_vlan_quiesce_status != 0)
			logmessage(LOGNAME,
				   "WAN PHY quiesce retry also failed after VLAN reconfiguration error (status=%d)",
				   switch_vlan_quiesce_status);
		logmessage(LOGNAME, "aborting full WAN restart because switch VLAN reconfiguration failed (status=%d)",
			   switch_vlan_status);
		return wan_start_abort_with_error_state(switch_vlan_status);
	}
#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)
	status = disassembly_bridges_wan();
	if (status != 0) {
		logmessage(LOGNAME, "aborting full WAN restart because WAN bridge teardown failed (status=%d)",
			   status);
		return wan_start_abort_with_error_state(status);
	}
	status = config_soft_bridge_lan(switch_bridge_mode);
	if (status != 0) {
		logmessage(LOGNAME, "aborting full WAN restart because LAN bridge VLAN setup failed (status=%d)",
			   status);
		return wan_start_abort_with_error_state(status);
	}
#endif
	/*
	 * switch_config_vlan() deliberately quiesces the external WAN PHY while
	 * programming VLAN rules and bridge mode. This full-restart path also owns
	 * any software-bridge rebuild, so restore WAN forwarding only after the
	 * complete topology setup has succeeded.
	 */
	status = rc_bridge_vlan_topology_restore_wan(
		switch_vlan_status, phy_ports_wan_power);
	if (status != 0) {
		/*
		 * The switch driver can report a multi-port power-on error after
		 * some WAN PHYs have already been enabled. Retry power-off before
		 * returning so a partial restore does not leave WAN forwarding open.
		 */
		wan_restore_quiesce_status = rc_bridge_vlan_topology_requiesce_wan(
			status, phy_ports_wan_power);
		logmessage(LOGNAME,
			   "aborting full WAN restart because external WAN PHY restore failed (status=%d, quiesce retry status=%d)",
			   status, wan_restore_quiesce_status);
		return wan_start_abort_with_error_state(status);
	}
	errno = 0;
	wan_start_status = start_wan_with_remote_service_status(
		&wan_remote_service_status);
	wan_start_errno = errno;
	if (remote_service_status_out)
		*remote_service_status_out = wan_remote_service_status;
	status = rc_first_service_start_status(detect_link_status, wan_start_status);
	return merge_l2tp_server_start_status(
		status, wan_remote_service_status, wan_start_errno);
}

int
full_restart_wan(void)
{
	return full_restart_wan_with_start_status(NULL);
}

int
try_wan_reconnect(int try_use_modem, long pause_in_seconds)
{
	int status, detect_link_status;
	int wan_start_errno;
	int wan_remote_service_status = 0;
	int is_ap_mode, ap_mode_status;

	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	if (ap_mode_status != 0) {
		logmessage(LOGNAME,
			   "aborting WAN reconnect because AP/router mode cannot be verified (status=%d)",
			   ap_mode_status);
		return ap_mode_status;
	}
	if (is_ap_mode)
		return 0;
	status = stop_wan();
	if (status != 0) {
		logmessage(LOGNAME, "aborting WAN reconnect because services did not stop (status=%d)", status);
		return status;
	}
	status = reset_wan_vars_status();
	if (status != 0) {
		logmessage(LOGNAME,
			   "aborting WAN reconnect because configured WAN protocol staging failed (status=%d)",
			   status);
		return wan_start_abort_with_error_state(status);
	}
	if (pause_in_seconds > 0) {
		status = schedule_deferred_wan_reconnect_status(
			uptime(), pause_in_seconds);
		if (status != 0) {
			logmessage(LOGNAME,
				   "cannot publish deferred WAN reconnect deadline (status=%d)",
				   status);
			return wan_start_abort_with_error_state(status);
		}
		status = start_watchdog();
		if (status != 0) {
			/*
			 * Keep the deferred intent published so a later watchdog recovery
			 * can still perform the requested WAN reconnect.
			 */
			logmessage(LOGNAME,
				   "cannot schedule deferred WAN reconnect because watchdog startup failed (status=%d)",
				   status);
			return wan_start_abort_with_error_state(status);
		}
		logmessage(LOGNAME, "WAN up delay: %lds.", pause_in_seconds);
		return 0;
	}
	if (try_use_modem) {
		status = select_usb_modem_to_wan();
		if (status != 0) {
			logmessage(LOGNAME,
				   "aborting WAN reconnect because USB modem selection could not be published (status=%d)",
				   status);
			return wan_start_abort_with_error_state(status);
		}
	}
	detect_link_status = notify_reset_detect_link();
	if (detect_link_status != 0)
		logmessage(LOGNAME,
			   "WAN reconnect continues after detect_link reset notification failed (status=%d)",
			   detect_link_status);
	errno = 0;
	status = start_wan_with_remote_service_status(
		&wan_remote_service_status);
	wan_start_errno = errno;
	status = rc_first_service_start_status(detect_link_status, status);
	return merge_l2tp_server_start_status(
		status, wan_remote_service_status, wan_start_errno);
}

int
deferred_wan_connect(void)
{
	int status, detect_link_status, script_status, script_exists = 0;
	int wan_start_errno;
	int wan_remote_service_status = 0;
	int script_link_state, script_link_errno;
	int deferred_deadline = 0, deferred_due = 0;
	int ap_mode_status, is_ap_mode = 0;
	int start_allowed = 0, cancel_pending = 0;
	long now;

	status = get_nvram_int_checked_status("deferred_wanup_t",
					      &deferred_deadline);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot inspect deferred WAN reconnect deadline; leaving request pending (status=%d)",
			   status);
		return status;
	}
	now = uptime();
	status = wan_deferred_reconnect_deadline_due(deferred_deadline, now,
						     &deferred_due);
	if (status != 0) {
		logmessage(LOGNAME,
			   "invalid deferred WAN reconnect deadline or clock; refusing stale request (status=%d)",
			   status);
		return status;
	}
	if (!deferred_due)
		return 0;

	/*
	 * A deferred event may already be in rc's queue when the user switches
	 * from router mode to AP mode. Re-read the mode at consumption time:
	 * unknown mode keeps the deadline pending; AP mode cancels it.
	 */
	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	status = wan_deferred_reconnect_mode_action(
		ap_mode_status, is_ap_mode, &start_allowed, &cancel_pending);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot verify AP/router mode before deferred WAN reconnect; leaving request pending (status=%d)",
			   status);
		return status;
	}
	if (cancel_pending) {
		status = clear_deferred_wan_reconnect_status();
		if (status != 0)
			logmessage(LOGNAME,
				   "cannot cancel deferred WAN reconnect after entering AP mode (status=%d)",
				   status);
		else
			logmessage(LOGNAME,
				   "cancelled deferred WAN reconnect because router is in AP mode");
		return status;
	}
	if (!start_allowed)
		return EINVAL;

	/*
	 * This pathname is a root-owned callback symlink, not a generic
	 * existence marker. A regular file or foreign symlink in sticky /tmp
	 * must not suppress a queued WAN reconnect as if WAN were already up.
	 */
	errno = 0;
	script_link_state = ppp_callback_link_state_with(
		"/sbin/rc", SCRIPT_UDHCPC_WAN, &ppp_callback_link_system_ops);
	script_link_errno = errno;
	script_status = wan_deferred_reconnect_callback_ready(
		script_link_state, script_link_errno, &script_exists);
	if (script_status != 0) {
		errno = script_status;
		logmessage(LOGNAME,
			   "cannot verify managed WAN DHCP callback link %s; refusing deferred reconnect (status=%d)",
			   SCRIPT_UDHCPC_WAN, script_status);
		return script_status;
	}
	if (script_exists)
		return 0;

	/*
	 * Modem selection is a retryable prerequisite, not proof that the
	 * deferred action has been consumed. Keep its deadline published on
	 * failure so watchdog can retry selection on its next pass.
	 */
	status = select_usb_modem_to_wan();
	if (status != 0) {
		logmessage(LOGNAME,
			   "aborting deferred WAN startup because USB modem selection could not be published; reconnect deadline retained (status=%d)",
			   status);
		return status;
	}

	/* Clear only after all retryable pre-start preparation succeeded. */
	status = clear_deferred_wan_reconnect_status();
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot clear deferred WAN reconnect deadline before startup (status=%d)",
			   status);
		return status;
	}
	detect_link_status = notify_reset_detect_link();
	if (detect_link_status != 0)
		logmessage(LOGNAME,
			   "deferred WAN startup continues after detect_link reset notification failed (status=%d)",
			   detect_link_status);
	errno = 0;
	status = start_wan_with_remote_service_status(
		&wan_remote_service_status);
	wan_start_errno = errno;
	status = rc_first_service_start_status(detect_link_status, status);
	return merge_l2tp_server_start_status(
		status, wan_remote_service_status, wan_start_errno);
}

int
manual_wan_disconnect(void)
{
	struct nvram_transaction transaction;
	struct wan_manual_disconnect_snapshot snapshot;
	int wan_proto, status, is_ndis_modem = 0;

	logmessage(LOGNAME, "Perform WAN %s %s", "manual", "disconnect");
	status = wan_manual_disconnect_snapshot_read_with(
		0, wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &transaction,
		IPV4_WAN_PROTO_PPPOE, IPV4_WAN_PROTO_PPTP,
		IPV4_WAN_PROTO_L2TP, IPV4_WAN_PROTO_IPOE_DHCP,
		IPV4_WAN_PROTO_IPOE_STATIC, &snapshot);
	if (status != 0) {
		logmessage(LOGNAME,
			   "refusing manual WAN disconnect because coherent WAN/modem selectors cannot be read (status=%d)",
			   status);
		errno = status;
		return status;
	}
	if (snapshot.is_ap_mode)
		return 0;

	if (snapshot.modem_devnum != 0) {
		status = rc_wan_nvram_modem_is_ndis_status(
			0, snapshot.modem_type, &is_ndis_modem);
		if (status != 0) {
			logmessage(LOGNAME,
				   "refusing manual WAN disconnect because USB modem transport type is invalid (status=%d)",
				   status);
			errno = status;
			return status;
		}
		if (is_ndis_modem)
			status = stop_wan();
		else
			status = stop_wan_ppp();
	} else {
		wan_proto = snapshot.wan_proto;
		if (wan_proto == IPV4_WAN_PROTO_PPPOE ||
		    wan_proto == IPV4_WAN_PROTO_PPTP ||
		    wan_proto == IPV4_WAN_PROTO_L2TP)
			status = stop_wan_ppp();
		else
			status = stop_wan();
	}

	if (status != 0)
		logmessage(LOGNAME, "manual WAN disconnect failed (status=%d)", status);
	return status;
}

int
manual_wan_reconnect(void)
{
	logmessage(LOGNAME, "Perform WAN %s %s", "manual", "reconnect");
	return try_wan_reconnect(1, 0);
}

int
manual_wisp_reassoc(void)
{
	const char *wisp_ifname = NULL;
	int reconnect_status, wisp_status;

	wisp_status = get_apcli_wisp_ifname_status(&wisp_ifname);
	if (wisp_status != 0) {
		errno = wisp_status;
		logmessage(LOGNAME,
			   "cannot reassociate AP-client WAN without verified WISP configuration (status=%d)",
			   wisp_status);
		return wisp_status;
	}
	if (!wisp_ifname)
		return 0;

	logmessage(LOGNAME, "Perform WISP %s %s", "manual", "reassoc");

	reconnect_status = reconnect_apcli(wisp_ifname, 1);
	if (reconnect_status != 0)
		logmessage(LOGNAME, "manual WISP reassociation failed on %s (status=%d)",
			   wisp_ifname, reconnect_status);
	return reconnect_status;
}

int
auto_wan_reconnect(void)
{
	logmessage(LOGNAME, "Perform WAN %s %s", "auto", "reconnect");
	return try_wan_reconnect(1, 0);
}

int
auto_wan_reconnect_pause(void)
{
	int pause_seconds = 0;
	int status;

	status = get_nvram_int_checked_status("di_recon_pause", &pause_seconds);
	if (status != 0) {
		logmessage(LOGNAME,
			   "aborting automatic WAN reconnect because delay configuration is unavailable (status=%d)",
			   status);
		return status;
	}

	logmessage(LOGNAME, "Perform WAN %s %s", "auto", "reconnect");
	return try_wan_reconnect(1, pause_seconds);
}

int
notify_on_wan_ether_link_restored(void)
{
	int unit = 0;
	int is_wisp_active = 0;
	int status, saved_errno;
	struct nvram_transaction transaction;
	struct wan_ether_link_restore_snapshot snapshot;

	status = wan_ether_link_restore_snapshot_read_with(
		unit, wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &transaction,
		IPV4_WAN_PROTO_PPPOE, IPV4_WAN_PROTO_PPTP,
		IPV4_WAN_PROTO_L2TP, IPV4_WAN_PROTO_IPOE_DHCP,
		IPV4_WAN_PROTO_IPOE_STATIC, &snapshot);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "cannot read coherent WAN selectors before link-restored DHCP renew (status=%d)",
			   status);
		return status;
	}

	if (snapshot.wan_proto == IPV4_WAN_PROTO_IPOE_STATIC)
		return 0;
	if (snapshot.manual_dhcp_disabled)
		return 0;
	if (is_usbnet_interface(snapshot.transport_ifname))
		return 0;

	status = get_wan_wisp_active_status(&is_wisp_active, NULL);
	if (status != 0)
		return status;
	if (is_wisp_active)
		return 0;

	errno = 0;
	status = renew_udhcpc_wan(unit);
	if (status != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "cannot signal WAN DHCP client to renew after Ethernet link restoration (status=%d, errno=%d)",
			   status, saved_errno);
		errno = saved_errno;
		return saved_errno;
	}

	logmessage(LOGNAME, "force WAN DHCP client renew...");
	return 0;
}

static int
queue_internet_lost_action(const char *event_name, const char *action_name)
{
	int status, saved_errno;

	errno = 0;
	status = notify_rc_status(event_name);
	saved_errno = detect_internet_notification_error(status, errno);
	if (saved_errno == 0)
		return 0;

	logmessage(LOGNAME,
		   "cannot enqueue %s after Internet loss (status=%d, errno=%d)",
		   action_name, status, saved_errno);
	errno = saved_errno;
	return saved_errno;
}

static int
queue_internet_lost_action_from_policy(int *skip_hook)
{
	int is_ap_mode, ap_mode_status, saved_errno, action_error;
	int fail_action_value = 0, fail_action = 0, fail_action_status;

	if (!skip_hook) {
		errno = EINVAL;
		return EINVAL;
	}
	*skip_hook = 0;

	errno = 0;
	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	saved_errno = errno;
	if (ap_mode_status != 0) {
		action_error = detect_internet_operation_error(
			ap_mode_status, saved_errno);
		logmessage(LOGNAME,
			   "router Internet-loss actions suppressed because AP/router mode cannot be verified (status=%d)",
			   ap_mode_status);
		errno = action_error;
		return action_error;
	}
	if (is_ap_mode)
		return 0;

	errno = 0;
	fail_action_status = get_nvram_int_checked_status(
		"di_lost_action", &fail_action_value);
	saved_errno = errno;
	fail_action_status = rc_wan_internet_loss_action_status(
		fail_action_status, fail_action_value, &fail_action);
	if (fail_action_status != 0) {
		action_error = detect_internet_operation_error(
			fail_action_status, saved_errno);
		logmessage(LOGNAME,
			   "router Internet-loss automatic action suppressed because di_lost_action cannot be read (status=%d)",
			   fail_action_status);
		errno = action_error;
		return action_error;
	}

	switch (fail_action)
	{
	case 1:
		*skip_hook = 1;
		logmessage(LOGNAME, "Perform router auto-reboot on %s event", "Internet lost");
		return queue_internet_lost_action(RCN_RESTART_REBOOT, "router auto-reboot");
	case 2:
		return queue_internet_lost_action("auto_wan_reconnect_pause",
					  "automatic WAN reconnect pause");
#if defined (USE_USB_SUPPORT)
	case 3: {
		int modem_priority = 0, modem_devnum = 0;
		int modem_config_status, priority_status, modem_identity_status;
		int is_modem_wan = 0;

		errno = 0;
		modem_config_status = get_modem_wan_start_config_status(
			&modem_priority, &modem_devnum);
		saved_errno = errno;
		if (modem_config_status != 0) {
			action_error = detect_internet_operation_error(
				modem_config_status, saved_errno);
			logmessage(LOGNAME,
				   "cannot read USB modem startup configuration before automatic reconnect (status=%d)",
				   modem_config_status);
			errno = action_error;
			return action_error;
		}

		if (modem_devnum > 0) {
			errno = 0;
			modem_identity_status = get_usb_modem_wan_status(
				0, &is_modem_wan);
			saved_errno = errno;
			if (modem_identity_status != 0) {
				action_error = detect_internet_operation_error(
					modem_identity_status, saved_errno);
				logmessage(LOGNAME,
					   "cannot read modem WAN identity before automatic reconnect (status=%d)",
					   modem_identity_status);
				errno = action_error;
				return action_error;
			}

			errno = 0;
			priority_status = wan_nvram_int_status(
				"modem_prio", is_modem_wan ? 0 : 1);
			saved_errno = errno;
			if (priority_status != 0) {
				action_error = detect_internet_operation_error(
					priority_status, saved_errno);
				logmessage(LOGNAME,
					   "cannot publish modem priority before automatic reconnect (status=%d)",
					   priority_status);
				errno = action_error;
				return action_error;
			}
			return queue_internet_lost_action("auto_wan_reconnect",
						  "automatic WAN reconnect");
		}
		break;
	}
#endif
	}

	return 0;
}

int
retry_internet_lost_action(void)
{
	int skip_hook = 0;

	return queue_internet_lost_action_from_policy(&skip_hook);
}

int
notify_on_internet_state_changed(int has_internet, long elapsed)
{
	const char *script_inet = SCRIPT_INTERNET_STATE;
	int hook_status, action_status = 0, skip_hook = 0;

	if (!has_internet) {
		action_status = queue_internet_lost_action_from_policy(&skip_hook);
		if (skip_hook)
			return action_status;
	}

	{
		int script_exists = 0;
		int script_check_status = check_if_file_exist_status(
			script_inet, &script_exists);

		if (script_check_status < 0)
			script_check_status = errno > 0 ? errno : EIO;
		if (script_check_status != 0) {
			logmessage(LOGNAME,
				   "cannot inspect internet state hook %s (status=%d)",
				   script_inet, script_check_status);
		} else if (script_exists) {
			hook_status = doSystem("%s %d %ld", script_inet, has_internet, elapsed);
			if (hook_status != 0)
				logmessage(LOGNAME,
					   "internet state hook failed (state=%d, elapsed=%ld, wait status=%d)",
					   has_internet, elapsed, hook_status);
		}
	}

	return action_status;
}

static int get_wan_dns_static_status(int *is_static);

/*
 * All pending-marker clears are serialized against both resolver and
 * split-DNS publishers. Writers hold one of these locks while setting 1;
 * acquiring both in this fixed order makes a clear a boundary after every
 * earlier publication, while later publications can set a fresh request.
 */
static int
dnsmasq_reload_pending_store(int pending)
{
	int resolver_lock, servers_lock, saved_errno, status;

	if (pending != 0 && pending != 1)
		return EINVAL;

	resolver_lock = file_lock("resolv");
	if (resolver_lock < 0)
		return errno ? errno : EIO;

	servers_lock = file_lock("dservers");
	if (servers_lock < 0) {
		saved_errno = errno ? errno : EIO;
		file_unlock(resolver_lock);
		return saved_errno;
	}

	status = wan_nvram_int_temp_status(DNSMASQ_RELOAD_PENDING, pending);
	file_unlock(servers_lock);
	file_unlock(resolver_lock);
	return status;
}

int
update_resolvconf(int is_first_run, int do_not_notify)
{
	FILE *fp;
	char word[512], *next, *wan_dns;
	char vpnc_dns_snapshot[512] = {0};
	char static_wan_dns[3][INET_ADDRSTRLEN] = {{0}};
	char unit_wan_dns[512] = {0}, man_wan_dns[512] = {0};
#if defined (USE_IPV6)
	char wan_dns6_snapshot[512] = {0};
#endif
	struct nvram_transaction vpnc_dns_transaction, wan_dns_transaction;
	struct rc_wan_nvram_snapshot_field static_dns_fields[3];
	const char *google_dns = "8.8.8.8";
	char resolv_temp[] = "/etc/resolv.conf.XXXXXX";
	int i, i_pdns, i_total_dns = 0, vpn_dns_replaces_current = 0;
	int vpnc_snapshot_status, vpn_dns_mode_status;
	int lock, dns_static, dns_static_status, resolv_changed = 0;
	int dns_restart_status;
	int dns_servers_ready = 1, dns_servers_error = 0, saved_errno, validation_errno;
	int dns_servers_changed = 0, dns_servers_status = 0;
	int dns_servers_reload_pending = 0;
	int pending_status;
	int wan_dns_config_status = 0;
	int modem_identity_status, is_modem_wan = 0;

	if (!is_first_run) {
		dns_servers_status = fill_dnsmasq_servers_status(&dns_servers_changed);
		if (dns_servers_status != 0) {
			saved_errno = errno ? errno : EIO;
			if (dnsmasq_file_is_safe_regular(DNS_SERVERS_FILE) != 0) {
				validation_errno = errno ? errno : EPERM;
				dns_servers_ready = 0;
				dns_servers_error = validation_errno;
				logmessage(LOGNAME, "DNSMasq reload blocked: unsafe DNS server snapshot (errno=%d)", validation_errno);
			} else {
				logmessage(LOGNAME, "DNS server snapshot refresh failed; keeping last-known-good file (errno=%d)", saved_errno);
			}
		}
	}

	lock = file_lock("resolv");
	if (lock < 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot acquire resolver publication lock; refusing update (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return saved_errno;
	}

	vpnc_snapshot_status = rc_wan_nvram_copy_int_text_snapshot(
		"vpnc_pdns", "vpnc_dns_t", &i_pdns,
		vpnc_dns_snapshot, sizeof(vpnc_dns_snapshot),
		wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &vpnc_dns_transaction);
	if (vpnc_snapshot_status != 0) {
		errno = vpnc_snapshot_status;
		logmessage(LOGNAME,
			   "cannot snapshot VPN DNS policy and server list; keeping the existing resolver file (status=%d)",
			   vpnc_snapshot_status);
		file_unlock(lock);
		errno = vpnc_snapshot_status;
		return vpnc_snapshot_status;
	}

	/* Accept only the documented VPN DNS modes: disabled, add, or replace. */
	vpn_dns_mode_status = rc_wan_nvram_vpn_dns_mode_status(
		0, i_pdns, &i_pdns);
	if (vpn_dns_mode_status != 0) {
		logmessage(LOGNAME,
			   "invalid VPN DNS policy mode; preserving the existing resolver file (status=%d)",
			   vpn_dns_mode_status);
		file_unlock(lock);
		errno = vpn_dns_mode_status;
		return vpn_dns_mode_status;
	}

	dns_static_status = get_wan_dns_static_status(&dns_static);
	if (dns_static_status != 0) {
		logmessage(LOGNAME,
			   "cannot read WAN DNS mode; keeping the existing resolver file (status=%d)",
			   dns_static_status);
		file_unlock(lock);
		errno = dns_static_status;
		return dns_static_status;
	}

	/*
	 * Resolve every WAN DNS input with checked reads before staging a new
	 * resolver file. A backend error must preserve the last-known-good file,
	 * not silently publish the public fallback as if the custom DNS were empty.
	 */
	if (dns_static) {
		static_dns_fields[0].param_name = "wan_dns1_x";
		static_dns_fields[0].destination = static_wan_dns[0];
		static_dns_fields[0].destination_size = sizeof(static_wan_dns[0]);
		static_dns_fields[1].param_name = "wan_dns2_x";
		static_dns_fields[1].destination = static_wan_dns[1];
		static_dns_fields[1].destination_size = sizeof(static_wan_dns[1]);
		static_dns_fields[2].param_name = "wan_dns3_x";
		static_dns_fields[2].destination = static_wan_dns[2];
		static_dns_fields[2].destination_size = sizeof(static_wan_dns[2]);
		wan_dns_config_status = rc_wan_nvram_copy_snapshot(
			static_dns_fields, 3, wan_nvram_transaction_begin_callback,
			wan_nvram_transaction_get_callback,
			wan_nvram_transaction_end_callback, &wan_dns_transaction);
	} else if (!is_first_run) {
		wan_dns_config_status = get_wan_unit_value_copy_status(
			0, "dns", unit_wan_dns, sizeof(unit_wan_dns));
		if (wan_dns_config_status == 0 && strlen(unit_wan_dns) < 7)
			wan_dns_config_status = rc_wan_nvram_copy_value(
				wan_nvram_checked_get_callback, NULL, "wanx_dns",
				man_wan_dns, sizeof(man_wan_dns));
		if (wan_dns_config_status == 0 && strlen(unit_wan_dns) >= 7)
			man_wan_dns[0] = '\0';
	}
#if defined (USE_IPV6)
	if (wan_dns_config_status == 0)
		wan_dns_config_status = get_wan_unit_value_copy_status(
			0, "dns6", wan_dns6_snapshot, sizeof(wan_dns6_snapshot));
#endif
	if (wan_dns_config_status != 0) {
		errno = wan_dns_config_status;
		logmessage(LOGNAME,
			   "cannot read configured WAN DNS servers; preserving existing resolver file (status=%d)",
			   wan_dns_config_status);
		file_unlock(lock);
		errno = wan_dns_config_status;
		return wan_dns_config_status;
	}

	/* Never truncate /etc/resolv.conf or use a predictable temporary path. */
	fp = dnsmasq_file_open(resolv_temp);
	if (!fp) {
		saved_errno = errno ? errno : EIO;
		if (dnsmasq_file_discard(resolv_temp) != 0)
			logmessage(LOGNAME, "cannot remove resolver staging file '%s' after open failure (errno=%d)",
				   resolv_temp, errno ? errno : EIO);
		logmessage(LOGNAME, "cannot stage resolver configuration (errno=%d)", saved_errno);
		file_unlock(lock);
		errno = saved_errno;
		return saved_errno;
	}

	/* dnsmasq will resolve localhost DNS queries */
	fprintf(fp, "nameserver %s\n", "127.0.0.1");

	/* DNS servers for static VPN client */
	if (!is_first_run && i_pdns > 0) {
		wan_dns = vpnc_dns_snapshot;
		if (strlen(wan_dns) > 6) {
			foreach(word, wan_dns, next) {
				if (resolver_ipv4_nameserver_is_usable(word)) {
					fprintf(fp, "nameserver %s\n", word);
					i_total_dns++;
				}
			}
		}
	}

	/* Only a usable VPN DNS list can replace the current upstream list. */
	vpn_dns_replaces_current =
		wan_resolver_refresh_policy_replaces_wan_dns(i_pdns, i_total_dns);

	/* DNS servers for WAN/MAN */
	if (!vpn_dns_replaces_current) {
		if (dns_static) {
			if (is_first_run)
				resolv_changed = 1;

			for (i = 0; i < 3; i++) {
				wan_dns = static_wan_dns[i];
				if (resolver_ipv4_nameserver_is_usable(wan_dns)) {
					fprintf(fp, "nameserver %s\n", wan_dns);
					i_total_dns++;
				}
			}

		} else if (!is_first_run) {
			wan_dns = (strlen(unit_wan_dns) >= 7) ?
				unit_wan_dns : man_wan_dns;

			foreach(word, wan_dns, next) {
				if (resolver_ipv4_nameserver_is_usable(word)) {
					fprintf(fp, "nameserver %s\n", word);
					i_total_dns++;
				}
			}
		}
	}

	if (i_total_dns < 1)
		fprintf(fp, "nameserver %s\n", google_dns);

#if defined (USE_IPV6)
	/* Replace mode must exclude WAN DNSv6 as well as WAN DNSv4. */
	if (!vpn_dns_replaces_current) {
		wan_dns = wan_dns6_snapshot;
		foreach(word, wan_dns, next) {
			if (strlen(word) > 0) {
				char dns6s[INET6_ADDRSTRLEN] = {0};
				if (ipv6_compact(word, dns6s, 0) == 0) {
					fprintf(fp, "nameserver %s\n", dns6s);
					if (is_first_run)
						resolv_changed = 1;
				}
			}
		}
	}
#endif

	/* Catch buffered generation failures before comparing or publishing. */
	if (fflush(fp) != 0 || ferror(fp)) {
		saved_errno = errno ? errno : EIO;
		if (fclose(fp) != 0)
			logmessage(LOGNAME, "error closing failed resolver staging file (errno=%d)", errno ? errno : EIO);
		if (dnsmasq_file_discard(resolv_temp) != 0)
			logmessage(LOGNAME, "cannot remove failed resolver staging file '%s' (errno=%d)",
				   resolv_temp, errno ? errno : EIO);
		file_unlock(lock);
		logmessage(LOGNAME, "cannot write resolver configuration (errno=%d)", saved_errno);
		errno = saved_errno;
		return saved_errno;
	}

	/* Unsafe/missing destinations are treated as changed and atomically replaced.
	 * Equal files are retained to avoid needless dnsmasq reloads. */
	if (dnsmasq_file_contents_equal(DNS_RESOLV_CONF, resolv_temp)) {
		if (fclose(fp) != 0) {
			saved_errno = errno ? errno : EIO;
			if (dnsmasq_file_discard(resolv_temp) != 0)
				logmessage(LOGNAME, "cannot remove unchanged resolver staging file '%s' (errno=%d)",
					   resolv_temp, errno ? errno : EIO);
			file_unlock(lock);
			logmessage(LOGNAME, "cannot close unchanged resolver staging file (errno=%d)", saved_errno);
			errno = saved_errno;
			return saved_errno;
		}
		if (dnsmasq_file_discard(resolv_temp) != 0) {
			saved_errno = errno ? errno : EIO;
			file_unlock(lock);
			logmessage(LOGNAME, "cannot remove unchanged resolver staging file '%s' (errno=%d)",
				   resolv_temp, saved_errno);
			errno = saved_errno;
			return saved_errno;
		}
	} else {
		pending_status = wan_nvram_int_temp_status(
			DNSMASQ_RELOAD_PENDING, 1);
		if (pending_status != 0) {
			saved_errno = pending_status;
			if (fclose(fp) != 0)
				logmessage(LOGNAME, "cannot close resolver stage after pending-marker failure (errno=%d)",
					   errno ? errno : EIO);
			if (dnsmasq_file_discard(resolv_temp) != 0)
				logmessage(LOGNAME, "cannot remove resolver stage after pending-marker failure (errno=%d)",
					   errno ? errno : EIO);
			file_unlock(lock);
			errno = saved_errno;
			return saved_errno;
		}
		if (dnsmasq_file_publish(fp, resolv_temp, DNS_RESOLV_CONF, 0644) != 0) {
			saved_errno = errno ? errno : EIO;
			if (dnsmasq_file_discard(resolv_temp) != 0)
				logmessage(LOGNAME, "cannot remove failed resolver staging file '%s' (errno=%d)",
					   resolv_temp, errno ? errno : EIO);
			file_unlock(lock);
			logmessage(LOGNAME, "cannot publish resolver configuration (errno=%d)", saved_errno);
			errno = saved_errno;
			return saved_errno;
		}
		resolv_changed = 1;
	}

	file_unlock(lock);

	pending_status = get_nvram_int_checked_status(
		DNSMASQ_RELOAD_PENDING, &dns_servers_reload_pending);
	if (pending_status == 0)
		pending_status = wan_resolver_refresh_policy_dnsmasq_pending_value(
			0, dns_servers_reload_pending, &dns_servers_reload_pending);
	if (pending_status != 0) {
		logmessage(LOGNAME,
			   "cannot read/validate DNSMasq reload-pending marker (status=%d)",
			   pending_status);
		errno = pending_status;
		return pending_status;
	}

/* Do not report success when an unsafe upstream snapshot prevented the
 * DNSMasq cache refresh. The resolver file is published, but the daemon
 * must not be signalled until its server input is safe. */
	saved_errno = wan_resolver_refresh_policy_blocked_status(dns_servers_ready,
								 dns_servers_error);
	if (saved_errno != 0) {
		logmessage(LOGNAME,
			   "resolver file published but DNSMasq server snapshot is unsafe; cache reload was blocked (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return saved_errno;
	}

	/* Force a cache reload for modems and when modem identity is unknown. */
	modem_identity_status = get_usb_modem_wan_status(0, &is_modem_wan);
	if (modem_identity_status != 0) {
		logmessage(LOGNAME,
			   "cannot read modem WAN identity while publishing resolver; forcing DNSMasq reload (status=%d)",
			   modem_identity_status);
		resolv_changed = 1;
	} else if (!resolv_changed && is_modem_wan) {
		resolv_changed = 1;
	}

	/* Notify DNSMasq only on a complete process snapshot. A failed legacy
	 * pids() scan is indistinguishable from ABSENT and can leave stale caches. */
	/*
	 * Split-DNS rules are independent of resolv.conf. Retry a pending reload
	 * after later-stage failures even if the server file is unchanged now.
	 * Suppressed notifications and failed daemon scans/reloads keep it set.
	 */
	if (wan_resolver_refresh_policy_dnsmasq_reload_required(
		    resolv_changed, dns_servers_reload_pending) &&
	    !do_not_notify && dns_servers_ready) {
		int dnsmasq_scan_error = 0;
		int dnsmasq_status = dnsmasq_process_status(&dnsmasq_scan_error);

		if (dnsmasq_status < 0) {
			saved_errno = dnsmasq_scan_error ? dnsmasq_scan_error : EIO;
			logmessage(LOGNAME,
				   "resolver or split-DNS file published but DNSMasq process state is unknown; cache reload not attempted (scan_error=%d)",
				   saved_errno);
			errno = saved_errno;
			return saved_errno;
		}
		if (dnsmasq_status > 0) {
			/*
			 * Clear before signalling: a concurrent publisher after this
			 * point sets a new marker that must survive this reload.
			 */
			pending_status = dnsmasq_reload_pending_store(0);
			if (pending_status != 0) {
				int rearm_status = dnsmasq_reload_pending_store(1);
				logmessage(LOGNAME,
					   "cannot clear DNSMasq reload-pending marker before restart (status=%d, rearm=%d)",
					   pending_status, rearm_status);
				errno = pending_status;
				return pending_status;
			}
			dns_restart_status = restart_dns();
			if (dns_restart_status != 0) {
				int rearm_status = dnsmasq_reload_pending_store(1);
				logmessage(LOGNAME,
					   "resolver or split-DNS file published but DNSMasq cache reload failed (status=%d, rearm=%d)",
					   dns_restart_status, rearm_status);
				return dns_restart_status;
			}
		} else if (dns_servers_reload_pending) {
			/* An absent daemon will consume the latest files at next start. */
			pending_status = dnsmasq_reload_pending_store(0);
			if (pending_status != 0) {
				int rearm_status = dnsmasq_reload_pending_store(1);
				logmessage(LOGNAME,
					   "cannot clear DNSMasq reload-pending marker while daemon is absent (status=%d, rearm=%d)",
					   pending_status, rearm_status);
				errno = pending_status;
				return pending_status;
			}
		}
	}

	return 0;
}

static int
refresh_resolvconf_nonfatal_internal(const char *reason, int is_first_run,
				     int do_not_notify)
{
	int refresh_status;

	refresh_status = update_resolvconf(is_first_run, do_not_notify);
	if (wan_resolver_refresh_policy_action(refresh_status) ==
	    WAN_RESOLVER_REFRESH_KEEP_WAN) {
		logmessage(LOGNAME,
			   "resolver/DNS refresh did not complete after %s (status=%d); keeping WAN state",
			   (reason && *reason) ? reason : "WAN event", refresh_status);
	}
	return refresh_status;
}

int
refresh_resolvconf_nonfatal(const char *reason, int is_first_run)
{
	return refresh_resolvconf_nonfatal_internal(reason, is_first_run, 0);
}

int
refresh_resolvconf_nonfatal_no_notify(const char *reason, int is_first_run)
{
	return refresh_resolvconf_nonfatal_internal(reason, is_first_run, 1);
}

int
update_hosts_router(const char *lan_ipaddr)
{
	char hostname_backup[] = "/etc/hostname.rollback.XXXXXX";
	char hosts_backup[] = "/etc/hosts.rollback.XXXXXX";
	FILE *hostname_fp = NULL, *hosts_fp = NULL;
	char hostname_temp[] = "/etc/hostname.XXXXXX";
	char hosts_temp[] = "/etc/hosts.XXXXXX";
	char *lan_hname;
	char lan_dname[256];
	int lan_domain_status;
	int saved_errno = 0;
	int hosts_lock = -1;
#if defined (USE_IPV6)
	int ipv6_type, ipv6_type_status;
	char lan_addr6_host[INET6_ADDRSTRLEN] = {0};
#endif

	lan_hname = get_our_hostname();
	if (!lan_hname) {
		saved_errno = errno ? errno : EIO;
		errno = saved_errno;
		logmessage(LOGNAME,
			   "cannot read router hostname before hostname publication (status=%d)",
			   saved_errno);
		return saved_errno;
	}
	lan_domain_status = rc_wan_nvram_copy_value(
		wan_nvram_checked_get_callback, NULL, "lan_domain",
		lan_dname, sizeof(lan_dname));
	if (lan_domain_status != 0) {
		errno = lan_domain_status;
		logmessage(LOGNAME,
			   "cannot snapshot router hostname domain (status=%d)",
			   lan_domain_status);
		return lan_domain_status;
	}
	if (!dhcp_lease_ipv4_is_valid(lan_ipaddr) ||
	    (*lan_dname && !dnsmasq_valid_server_domain(lan_dname))) {
		errno = EINVAL;
		logmessage(LOGNAME, "refusing unsafe router hostname input");
		return EINVAL;
	}

#if defined (USE_IPV6)
	ipv6_type_status = get_lan_addr6_host_snapshot_status(
		&ipv6_type, lan_addr6_host, sizeof(lan_addr6_host));
	if (ipv6_type_status != 0) {
		errno = ipv6_type_status;
		logmessage(LOGNAME,
			   "refusing to publish router hostname files without a consistent IPv6 service/address snapshot (status=%d)",
			   ipv6_type_status);
		return ipv6_type_status;
	}
#endif

	/* Stage both resolver-visible files before replacing either destination. */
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

	/* Never ingest a stale or attacker-planted shared-/tmp link as hosts data. */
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

	hosts_lock = dnsmasq_lifecycle_lock_acquire_path(
		DNSMASQ_HOSTNAME_LOCK_FILE, DNSMASQ_LIFECYCLE_LOCK_WAIT_SECONDS);
	if (hosts_lock < 0) {
		saved_errno = errno ? errno : EIO;
		goto failed;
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

	/* The pair helper already tried once; retry snapshots while their buffers
	 * remain in scope and warn without undoing the completed publication. */
	if (dnsmasq_file_backup_discard(hostname_backup) != 0)
		logmessage(LOGNAME, "cannot remove router hostname rollback snapshot '%s' (errno=%d)",
			   hostname_backup, errno ? errno : EIO);
	if (dnsmasq_file_backup_discard(hosts_backup) != 0)
		logmessage(LOGNAME, "cannot remove router hosts rollback snapshot '%s' (errno=%d)",
			   hosts_backup, errno ? errno : EIO);

	/*
	 * The durable files are already published. Keep kernel-name failures
	 * visible so DNSMasq preparation can abort and a later retry can apply
	 * the same runtime identity; do not roll back a valid file pair.
	 */
	saved_errno = lan_kernel_names_apply(lan_hname, lan_dname,
					     &wan_kernel_name_ops);
	if (saved_errno != 0)
		logmessage(LOGNAME,
			   "router kernel hostname/domain update failed (status=%d)",
			   saved_errno);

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
	if (saved_errno != 0) {
		errno = saved_errno;
		return saved_errno;
	}
	return 0;

failed:
	if (hosts_lock >= 0) {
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
		logmessage(LOGNAME, "cannot remove router hostname stage '%s' (errno=%d)",
			   hostname_temp, errno ? errno : EIO);
	if (dnsmasq_file_discard(hosts_temp) != 0)
		logmessage(LOGNAME, "cannot remove router hosts stage '%s' (errno=%d)",
			   hosts_temp, errno ? errno : EIO);
	if (hostname_backup[0])
		logmessage(LOGNAME, "retaining router hostname rollback snapshot '%s' for recovery", hostname_backup);
	if (hosts_backup[0])
		logmessage(LOGNAME, "retaining router hosts rollback snapshot '%s' for recovery", hosts_backup);
	logmessage(LOGNAME, "cannot stage/publish router hostname files (errno=%d)", saved_errno);
	errno = saved_errno;
	return saved_errno;
}

#define DHCP_ROUTE_OWNERSHIP_FILE "/tmp/.dhcp-route-ownership/owned.state"

static int
dhcp_route_ownership_add_kernel_route(
	void *context, const struct dhcp_route_ownership_entry *entry)
{
	(void)context;
	return route_add((char *)entry->ifname, entry->metric,
			 (char *)entry->destination, (char *)entry->gateway,
			 (char *)entry->netmask);
}

static int
dhcp_route_ownership_delete_kernel_route(
	void *context, const struct dhcp_route_ownership_entry *entry)
{
	(void)context;
	return route_del((char *)entry->ifname, entry->metric,
			 (char *)entry->destination, (char *)entry->gateway,
			 (char *)entry->netmask);
}

static int
dhcp_route_add_owned(char *owner, char *ifname, int metric,
		     char *destination, char *gateway, char *netmask)
{
	struct dhcp_route_ownership_entry entry;
	int length, status, rollback_status = 0;

	if (!owner || !ifname || !destination || !gateway || !netmask)
		return EINVAL;
	memset(&entry, 0, sizeof(entry));
	length = snprintf(entry.owner, sizeof(entry.owner), "%s", owner);
	if (length < 0 || (size_t)length >= sizeof(entry.owner))
		return EINVAL;
	length = snprintf(entry.ifname, sizeof(entry.ifname), "%s", ifname);
	if (length < 0 || (size_t)length >= sizeof(entry.ifname))
		return EINVAL;
	entry.metric = metric;
	length = snprintf(entry.destination, sizeof(entry.destination),
			  "%s", destination);
	if (length < 0 || (size_t)length >= sizeof(entry.destination))
		return EINVAL;
	length = snprintf(entry.gateway, sizeof(entry.gateway), "%s", gateway);
	if (length < 0 || (size_t)length >= sizeof(entry.gateway))
		return EINVAL;
	length = snprintf(entry.netmask, sizeof(entry.netmask), "%s", netmask);
	if (length < 0 || (size_t)length >= sizeof(entry.netmask))
		return EINVAL;
	if (!dhcp_route_ownership_entry_is_valid(&entry))
		return EINVAL;

	status = dhcp_route_ownership_add_ex(
		DHCP_ROUTE_OWNERSHIP_FILE, &entry,
		dhcp_route_ownership_add_kernel_route,
		dhcp_route_ownership_delete_kernel_route, NULL,
		&rollback_status);
	if (rollback_status != 0)
		logmessage(LOGNAME,
			   "failed to roll back DHCP route %s via %s on %s after ownership-manifest error (status=%d, rollback_status=%d); route may remain installed without ownership tracking",
			   destination, gateway, ifname, status, rollback_status);
	return status;
}

static int
dhcp_route_cleanup_owned(char *owner)
{
	int status, rollback_status = 0;

	status = dhcp_route_ownership_cleanup_ex(
		DHCP_ROUTE_OWNERSHIP_FILE, owner,
		dhcp_route_ownership_add_kernel_route,
		dhcp_route_ownership_delete_kernel_route, NULL,
		&rollback_status);
	if (rollback_status != 0)
		logmessage(LOGNAME,
			   "failed to restore DHCP route after ownership-manifest cleanup error (status=%d, rollback_status=%d); route ownership may require manual recovery",
			   status, rollback_status);
	return status;
}

static int
dhcp_route_cleanup_owned_snapshot(
	const char *owner,
	struct dhcp_route_ownership_entry **snapshot_entries,
	size_t *snapshot_count)
{
	int status, rollback_status = 0;

	if (!snapshot_entries || !snapshot_count)
		return EINVAL;
	*snapshot_entries = NULL;
	*snapshot_count = 0;
	status = dhcp_route_ownership_cleanup_snapshot_ex(
		DHCP_ROUTE_OWNERSHIP_FILE, owner,
		dhcp_route_ownership_add_kernel_route,
		dhcp_route_ownership_delete_kernel_route, NULL,
		snapshot_entries, snapshot_count, &rollback_status);
	if (rollback_status != 0)
		logmessage(LOGNAME,
			   "failed to restore DHCP route after ownership-manifest cleanup error (status=%d, rollback_status=%d); route ownership may require manual recovery",
			   status, rollback_status);
	return status;
}

static int
control_dhcp_routes(char *owner,
                    char *rt, char *rt_rfc, char *rt_ms,
                    char *ifname, int metric, int is_add)
{
	int dr_enable_value = 0;
	int dr_enable_status;

	char *routes, *tmp;
	const char *classless_routes;
	struct in_addr mask;
	char *ipaddr, *gateway, *bits_str, *bits_end;
	long parsed_bits;
	int bits;
	int status = 0, route_status;
	char netmask[] = "255.255.255.255";
	char route_destination[INET_ADDRSTRLEN];

	if (!dhcp_route_ownership_owner_is_valid(owner) ||
	    !ifname || !*ifname || metric < 0 || metric == INT_MAX)
		return EINVAL;

	/* Cleanup is driven by the persistent ownership manifest rather than the
	 * NVRAM route strings, which may already describe a replacement lease. */
	if (!is_add)
		return dhcp_route_cleanup_owned(owner);

	/* Keep cleanup working even after the dynamic-route option is disabled. */
	if (is_add) {
		dr_enable_status = get_nvram_match_checked_status(
			"dr_enable_x", "1", &dr_enable_value);
		if (dr_enable_status != 0) {
			logmessage(LOGNAME,
				   "cannot read dynamic-route enable flag before adding DHCP routes (status=%d)",
				   dr_enable_status);
			errno = dr_enable_status;
			return dr_enable_status;
		}
		if (!dr_enable_value)
			return 0;
	}
	if (!rt)
		rt = "";
	if (!rt_rfc)
		rt_rfc = "";
	if (!rt_ms)
		rt_ms = "";

	/* Refuse partial route inventories: malformed tokens must not be skipped
	 * after some earlier entries were already added or removed. */
	if ((!*rt_rfc && !*rt_ms &&
	     !dhcp_lease_legacy_route_list_is_valid(rt, 128U, 1)) ||
	    !dhcp_lease_classless_route_list_is_valid(rt_rfc, 128U, 1) ||
	    (!*rt_rfc && !dhcp_lease_classless_route_list_is_valid(rt_ms, 128U, 1))) {
		errno = EINVAL;
		return EINVAL;
	}
	/* Either classless option supersedes legacy option 33. RFC3442 option
	 * 121 has precedence over the Microsoft option-249 compatibility list. */
	if (*rt_rfc) {
		rt = "";
		rt_ms = "";
	} else if (*rt_ms) {
		rt = "";
	}

	/* Legacy destination/gateway pairs. */
	routes = NULL;
	if (*rt) {
		routes = strdup(rt);
		if (!routes) {
			status = route_status_accumulate(status, ENOMEM);
			logmessage(LOGNAME, "failed to copy legacy DHCP routes on %s (errno=%d)",
				   ifname, ENOMEM);
		} else {
			for (tmp = routes; tmp && *tmp; ) {
				ipaddr = strsep(&tmp, "/");
				gateway = strsep(&tmp, " ");
				if (gateway && *gateway &&
				    dhcp_lease_ipv4_is_valid(ipaddr) &&
				    dhcp_lease_ipv4_is_valid(gateway)) {
					route_status = dhcp_route_add_owned(
						owner, ifname, metric, ipaddr, gateway, netmask);
					if ((is_add && !dhcp_lease_route_add_is_ok(route_status)) ||
					    (!is_add && !dhcp_lease_route_delete_is_ok(route_status))) {
						status = route_status_accumulate(status, route_status);
						logmessage(LOGNAME, "failed to %s DHCP route %s via %s on %s (error=%d)",
							   is_add ? "add" : "delete", ipaddr, gateway,
							   ifname, route_status);
					}
				}
			}
			free(routes);
		}
	}
	/* RFC3442 or Microsoft classless static routes. */
	classless_routes = *rt_rfc ? rt_rfc : rt_ms;
	if (*classless_routes) {
		routes = strdup(classless_routes);
		if (!routes) {
			status = route_status_accumulate(status, ENOMEM);
			logmessage(LOGNAME, "failed to copy classless DHCP routes on %s (errno=%d)",
				   ifname, ENOMEM);
		} else {
			for (tmp = routes; tmp && *tmp; ) {
				ipaddr = strsep(&tmp, "/");
				if (!ipaddr || !tmp || !*tmp)
					break;
				bits_str = strsep(&tmp, " ");
				if (!bits_str || !*bits_str || !tmp || !*tmp)
					break;
				errno = 0;
				parsed_bits = strtol(bits_str, &bits_end, 10);
				gateway = strsep(&tmp, " ");
				if (errno == ERANGE || bits_end == bits_str || *bits_end != '\0' ||
				    parsed_bits < 0 || parsed_bits > 32 ||
				    !gateway || !*gateway ||
				    !dhcp_lease_route_destination_is_valid(ipaddr, (unsigned int)parsed_bits) ||
				    !dhcp_lease_classless_route_next_hop_is_valid(
					    gateway, (unsigned int)parsed_bits))
					continue;
				/* LAN /0 is managed by its dedicated gateway transaction. */
				if (dhcp_lease_classless_route_is_lan_default(
					    owner, (unsigned int)parsed_bits, gateway))
					continue;
				route_status = dhcp_lease_route_destination_normalize(
					ipaddr, (unsigned int)parsed_bits,
					route_destination, sizeof(route_destination));
				if (route_status != 0) {
					status = route_status_accumulate(status, route_status);
					logmessage(LOGNAME,
						   "cannot normalize DHCP classless route %s/%ld on %s (error=%d)",
						   ipaddr, parsed_bits, ifname, route_status);
					continue;
				}
				bits = (int)parsed_bits;
				mask.s_addr = (bits == 0) ? 0 : htonl(0xffffffffU << (32 - bits));
				strcpy(netmask, inet_ntoa(mask));
				route_status = dhcp_route_add_owned(
					owner, ifname, metric, route_destination, gateway, netmask);
				if ((is_add && !dhcp_lease_route_add_is_ok(route_status)) ||
				    (!is_add && !dhcp_lease_route_delete_is_ok(route_status))) {
					status = route_status_accumulate(status, route_status);
					logmessage(LOGNAME, "failed to %s DHCP classless route %s/%d via %s on %s (error=%d)",
						   is_add ? "add" : "delete", ipaddr, bits, gateway,
						   ifname, route_status);
				}
			}
			free(routes);
		}
	}
	return status;
}

int
add_dhcp_routes(char *rt, char *rt_rfc, char *rt_ms, char *ifname, int metric)
{
	/* The direct wrapper is retained for the IPTV DHCP client. */
	return control_dhcp_routes("manv_", rt, rt_rfc, rt_ms,
				   ifname, metric, 1);
}

/*
 * Restore a captured DHCP route-option tuple without consulting live NVRAM.
 * This is used by lease rollback after an NVRAM transaction has only partly
 * restored its old values.
 */
int
add_dhcp_routes_from_snapshot(char *owner, char *rt, char *rt_rfc,
			      char *rt_ms, char *ifname, int metric)
{
	if (!owner || !owner[0] || !ifname || !ifname[0])
		return EINVAL;
	return control_dhcp_routes(owner, rt, rt_rfc, rt_ms, ifname, metric, 1);
}

static int
snapshot_dhcp_route_options(const char *prefix,
			    char *rt, size_t rt_size,
			    char *rt_rfc, size_t rt_rfc_size,
			    char *rt_ms, size_t rt_ms_size)
{
	struct nvram_transaction transaction;
	struct rc_wan_nvram_snapshot_field fields[3];
	char key_routes[NVRAM_MAX_PARAM_LEN];
	char key_routes_rfc[NVRAM_MAX_PARAM_LEN];
	char key_routes_ms[NVRAM_MAX_PARAM_LEN];
	int length;

	if (!prefix || !prefix[0] ||
	    !rt || rt_size == 0 ||
	    !rt_rfc || rt_rfc_size == 0 ||
	    !rt_ms || rt_ms_size == 0)
		return EINVAL;

	length = snprintf(key_routes, sizeof(key_routes), "%sroutes", prefix);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(key_routes))
		return ENAMETOOLONG;
	length = snprintf(key_routes_rfc, sizeof(key_routes_rfc),
			  "%sroutes_rfc", prefix);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(key_routes_rfc))
		return ENAMETOOLONG;
	length = snprintf(key_routes_ms, sizeof(key_routes_ms),
			  "%sroutes_ms", prefix);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(key_routes_ms))
		return ENAMETOOLONG;

	fields[0].param_name = key_routes;
	fields[0].destination = rt;
	fields[0].destination_size = rt_size;
	fields[1].param_name = key_routes_rfc;
	fields[1].destination = rt_rfc;
	fields[1].destination_size = rt_rfc_size;
	fields[2].param_name = key_routes_ms;
	fields[2].destination = rt_ms;
	fields[2].destination_size = rt_ms_size;

	/*
	 * These NVRAM values live in a reusable cache ring. Hold one transaction
	 * and copy each field before the next read can recycle its storage.
	 */
	return rc_wan_nvram_copy_snapshot(
		fields, 3,
		wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback,
		&transaction);
}


int
add_dhcp_routes_by_prefix(char *prefix, char *ifname, int metric)
{
	char rt[NVRAM_MAX_VALUE_LEN + 1];
	char rt_rfc[NVRAM_MAX_VALUE_LEN + 1];
	char rt_ms[NVRAM_MAX_VALUE_LEN + 1];
	int read_status;

	read_status = snapshot_dhcp_route_options(
		prefix, rt, sizeof(rt), rt_rfc, sizeof(rt_rfc),
		rt_ms, sizeof(rt_ms));
	if (read_status != 0) {
		logmessage(LOGNAME,
			   "cannot snapshot DHCP route settings for %s (error=%d)",
			   prefix ? prefix : "(null)", read_status);
		errno = read_status;
		return read_status;
	}
	return control_dhcp_routes(prefix, rt, rt_rfc, rt_ms,
				   ifname, metric, 1);
}

int
del_dhcp_routes_by_prefix(char *prefix, char *ifname, int metric)
{
	if (!prefix || !prefix[0] || !ifname || !ifname[0])
		return EINVAL;
	return control_dhcp_routes(prefix, NULL, NULL, NULL,
				   ifname, metric, 0);
}

/*
 * Remove a DHCP owner inventory while returning the exact entries that
 * rollback may restore. The manifest snapshot is authoritative; DHCP option
 * strings may describe routes that were never installed or are now absent.
 */
int
del_dhcp_routes_by_prefix_snapshot(
	char *prefix, char *ifname, int metric,
	struct dhcp_route_ownership_entry **snapshot_entries,
	size_t *snapshot_count)
{
	if (!dhcp_route_ownership_owner_is_valid(prefix) ||
	    !ifname || !ifname[0] || metric < 0 || metric == INT_MAX ||
	    !snapshot_entries || !snapshot_count)
		return EINVAL;
	return dhcp_route_cleanup_owned_snapshot(
		prefix, snapshot_entries, snapshot_count);
}

/*
 * Restore only manifest entries captured before a DHCP owner transition.
 * This preserves shared-route reference accounting and never replays the
 * configured DHCP route option strings.
 */
int
restore_dhcp_routes_from_ownership_snapshot(
	const struct dhcp_route_ownership_entry *snapshot_entries,
	size_t snapshot_count)
{
	size_t i;
	int status = 0, route_status, rollback_status;

	if (snapshot_count > DHCP_ROUTE_OWNERSHIP_MAX_RECORDS ||
	    (snapshot_count != 0 && !snapshot_entries))
		return EINVAL;
	for (i = 0; i < snapshot_count; ++i) {
		if (!dhcp_route_ownership_entry_is_valid(&snapshot_entries[i]))
			return EINVAL;
	}
	for (i = 0; i < snapshot_count; ++i) {
		rollback_status = 0;
		route_status = dhcp_route_ownership_add_ex(
			DHCP_ROUTE_OWNERSHIP_FILE, &snapshot_entries[i],
			dhcp_route_ownership_add_kernel_route,
			dhcp_route_ownership_delete_kernel_route, NULL,
			&rollback_status);
		status = route_status_accumulate(status, route_status);
		if (rollback_status != 0)
			logmessage(LOGNAME,
				   "failed to roll back DHCP route ownership for %s (status=%d)",
				   snapshot_entries[i].owner, rollback_status);
	}
	return status;
}

int
add_static_wan_routes(char *wan_ifname)
{
	return control_static_routes(SR_PREFIX_WAN, wan_ifname, 1);
}

int
del_static_wan_routes(char *wan_ifname)
{
	return control_static_routes(SR_PREFIX_WAN, wan_ifname, 0);
}

int
add_static_man_routes(char *man_ifname)
{
	return control_static_routes(SR_PREFIX_MAN, man_ifname, 1);
}

int
del_static_man_routes(char *man_ifname)
{
	return control_static_routes(SR_PREFIX_MAN, man_ifname, 0);
}

int
select_usb_modem_to_wan(void)
{
	int modem_devnum = 0;
	int selected_devnum = 0;
	int modem_priority = 0;
	int priority_status = 0, link_probe_status = 0;
	int is_apcli_wisp = 0, has_link = 0;
	int status;
#if defined (USE_USB_SUPPORT)
	int wisp_status;
	const char *wisp_ifname = NULL;
#endif

#if defined (USE_USB_SUPPORT)
	/* Read modem readiness and priority together; never clear WAN ownership
	 * just because the legacy get_modem_devnum() wrapper returned its 0 error
	 * sentinel after a failed NVRAM snapshot. */
	status = get_modem_wan_start_config_status(&modem_priority, &modem_devnum);
	if (status != 0) {
		logmessage(LOGNAME,
			   "aborting USB modem WAN selection because startup configuration is unavailable (status=%d)",
			   status);
		errno = status;
		return status;
	}
	if (modem_devnum) {
		priority_status = 0;
		if (priority_status == 0 && modem_priority == 2) {
			wisp_status = get_apcli_wisp_ifname_status(&wisp_ifname);
			if (wisp_status != 0) {
				logmessage(LOGNAME,
					   "aborting USB modem WAN selection because AP-client WISP configuration is unavailable (status=%d)",
					   wisp_status);
				errno = wisp_status;
				return wisp_status;
			}
			is_apcli_wisp = (wisp_ifname != NULL);
			if (!is_apcli_wisp) {
				errno = 0;
				has_link = get_wan_ether_link_direct(0);
				if (has_link < 0)
					link_probe_status = errno > 0 ? errno : EIO;
			}
		}

		status = modem_wan_select_device_status(
			modem_devnum, priority_status, modem_priority,
			is_apcli_wisp, link_probe_status, has_link,
			&selected_devnum);
		if (status != 0) {
			logmessage(LOGNAME,
				   "aborting USB modem WAN selection because priority or Ethernet link state is unavailable (status=%d)",
				   status);
			errno = status;
			return status;
		}
		modem_devnum = selected_devnum;
	}
#endif
	status = set_usb_modem_dev_wan(0, modem_devnum);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot publish selected USB modem device for WAN0 (devnum=%d, status=%d)",
			   modem_devnum, status);
		return status;
	}
	return 0;
}
int
get_wan_ether_link_direct(int is_ap_mode)
{
	int ret = 0, wan_src_phy = SWAPI_PORT_WAN;
	int status;
	unsigned int phy_link = 0;

	if (!is_ap_mode) {
		status = get_nvram_int_checked_status("wan_src_phy", &wan_src_phy);
		if (status != 0) {
			errno = status;
			return -1;
		}
	}

	status = wan_src_phy_resolve(wan_src_phy, &wan_src_phy);
	if (status != 0) {
		errno = status;
		return -1;
	}

	errno = 0;
	ret = phy_status_port_link(wan_src_phy, &phy_link);
	if (ret != 0) {
		if (errno <= 0)
			errno = EIO;
		return -1;
	}

	return (phy_link) ? 1 : 0;
}

static int
get_wan_dns_static_status(int *is_static)
{
	struct nvram_transaction transaction;
	int status;

	if (!is_static)
		return EINVAL;
	*is_static = 0;
	status = wan_dns_static_snapshot_read_with(
		0, IPV4_WAN_PROTO_PPPOE, IPV4_WAN_PROTO_PPTP,
		IPV4_WAN_PROTO_L2TP, IPV4_WAN_PROTO_IPOE_DHCP,
		IPV4_WAN_PROTO_IPOE_STATIC,
		wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback,
		&transaction, is_static);
	if (status != 0)
		errno = status;
	return status;
}

int
get_wan_dns_static(void)
{
	int is_static = 0;
	int status = get_wan_dns_static_status(&is_static);

	if (status != 0)
		errno = status;
	return is_static;
}

int
get_wan_wisp_active_status(int *p_is_active, int *p_has_link)
{
	int unit = 0;
	int read_status, validation_status = 0;
	int is_wisp = 0, status;
	char man_ifname[16], man_ifname_nvram[16];

	if (!p_is_active)
		return EINVAL;
	*p_is_active = 0;
	if (p_has_link)
		*p_has_link = 0;
	man_ifname[0] = '\0';
	man_ifname_nvram[0] = '\0';

	read_status = get_wan_unit_value_copy_status(
		unit, "ifname", man_ifname_nvram, sizeof(man_ifname_nvram));
	if (read_status == 0 && man_ifname_nvram[0]) {
		validation_status = wan_ifname_copy(
			man_ifname, sizeof(man_ifname), man_ifname_nvram);
		if (validation_status == 0)
			is_wisp = is_man_wisp(man_ifname);
	}

	status = rc_wan_nvram_wisp_active_status(
		read_status, validation_status, is_wisp, p_is_active);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "cannot determine manual WISP interface status (read=%d, validation=%d)",
			   read_status, validation_status);
		return status;
	}

	if (*p_is_active && p_has_link) {
		status = get_apcli_connected_status(man_ifname, p_has_link);
		if (status != 0) {
			errno = status;
			logmessage(LOGNAME,
				   "cannot verify AP-client association on %s (status=%d)",
				   man_ifname, status);
			return status;
		}
	}
	return 0;
}

/*
 * Preserve the legacy boolean ABI conservatively: unknown MAN identity must
 * not be interpreted as "not WISP" by a caller that cannot handle errno.
 */
int
get_wan_wisp_active(int *p_has_link)
{
	int is_active = 0;
	int status;

	status = get_wan_wisp_active_status(&is_active, p_has_link);
	if (status != 0) {
		if (p_has_link)
			*p_has_link = 0;
		errno = status;
		return 1;
	}
	return is_active;
}

int
get_wan_ifname(char wan_ifname[16])
{
	struct nvram_transaction transaction;
	char modem_key[32], ifname_temp[16], modem_dev_text[32];
	char modem_type_text[32], proto_text[32], manual_ifname[16];
	const char *selected_ifname = NULL;
	int status, api_result, saved_errno, end_status;
	int transaction_started = 0, modem_devnum = 0, modem_type = 0;
	int is_usb_modem, is_ndis_modem = 0, is_usbnet;
	int configured_ppp_index, wan_proto = 0, source;

	if (!wan_ifname) {
		errno = EINVAL;
		return EINVAL;
	}
	wan_ifname[0] = '\0';
	ifname_temp[0] = '\0';
	modem_dev_text[0] = '\0';
	modem_type_text[0] = '\0';
	proto_text[0] = '\0';
	manual_ifname[0] = '\0';

	status = usb_modem_wan_format_nvram_key(0, modem_key, sizeof(modem_key));
	if (status != 0)
		goto failed;

	errno = 0;
	api_result = wan_nvram_transaction_begin_callback(&transaction);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		goto failed;
	transaction_started = 1;

	/* Keep modem assignment, transport, PPP interface and protocol coherent. */
	status = rc_wan_nvram_copy_value(
		wan_nvram_transaction_get_callback, &transaction,
		"wan0_ifname_t", ifname_temp, sizeof(ifname_temp));
	if (status == 0)
		status = rc_wan_nvram_copy_value(
			wan_nvram_transaction_get_callback, &transaction,
			modem_key, modem_dev_text, sizeof(modem_dev_text));
	if (status == 0)
		status = usb_modem_wan_parse_devnum_status(
			1, 0, modem_dev_text, &modem_devnum);

	is_usb_modem = modem_devnum != 0;
	is_usbnet = is_usbnet_interface(ifname_temp);
	configured_ppp_index = ppp_ifindex(ifname_temp);
	if (status == 0 && is_usb_modem) {
		status = rc_wan_nvram_copy_value(
			wan_nvram_transaction_get_callback, &transaction,
			"modem_type", modem_type_text, sizeof(modem_type_text));
		if (status == 0)
			status = rc_wan_nvram_legacy_int_range_status(
				1, 0, modem_type_text, 0, INT_MAX, 0, &modem_type);
		if (status == 0)
			status = rc_wan_nvram_modem_is_ndis_status(
				0, modem_type, &is_ndis_modem);
	} else if (status == 0) {
		status = rc_wan_nvram_copy_value(
			wan_nvram_transaction_get_callback, &transaction,
			"wan0_proto", proto_text, sizeof(proto_text));
		if (status == 0)
			status = wan_ipv4_startup_protocol_parse(
				proto_text, IPV4_WAN_PROTO_PPPOE, IPV4_WAN_PROTO_PPTP,
				IPV4_WAN_PROTO_L2TP, IPV4_WAN_PROTO_IPOE_DHCP,
				IPV4_WAN_PROTO_IPOE_STATIC, &wan_proto);
	}

	if (status == 0)
		status = wan_ifname_source_resolve(
			is_usb_modem, 0, is_ndis_modem, is_usbnet,
			configured_ppp_index, RAS_PPP_UNIT, WAN_PPP_UNIT,
			0, wan_proto, IPV4_WAN_PROTO_PPPOE,
			IPV4_WAN_PROTO_PPTP, IPV4_WAN_PROTO_L2TP, &source);

	if (status == 0) {
		switch (source) {
		case WAN_IFNAME_SOURCE_CONFIGURED:
			selected_ifname = ifname_temp;
			break;
		case WAN_IFNAME_SOURCE_RAS:
			selected_ifname = IFNAME_RAS;
			break;
		case WAN_IFNAME_SOURCE_PPP:
			selected_ifname = IFNAME_PPP;
			break;
		case WAN_IFNAME_SOURCE_MANUAL:
			status = rc_wan_nvram_copy_value(
				wan_nvram_transaction_get_callback, &transaction,
				"wan0_ifname", manual_ifname, sizeof(manual_ifname));
			if (status == 0)
				selected_ifname = manual_ifname;
			break;
		default:
			status = EINVAL;
			break;
		}
	}

	errno = 0;
	api_result = wan_nvram_transaction_end_callback(&transaction);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	transaction_started = 0;
	if (status == 0)
		status = end_status;
	if (status != 0)
		goto failed;

	status = wan_ifname_copy(wan_ifname, 16, selected_ifname);
	if (status != 0)
		goto failed;
	errno = 0;
	return 0;

failed:
	if (transaction_started) {
		errno = 0;
		api_result = wan_nvram_transaction_end_callback(&transaction);
		saved_errno = errno;
		end_status = rc_wan_nvram_write_status(api_result, saved_errno);
		if (status == 0)
			status = end_status;
	}
	if (status <= 0)
		status = EIO;
	wan_ifname[0] = '\0';
	errno = status;
	return status;
}

in_addr_t
get_wan_ip4(int only_broadband_wan)
{
	struct nvram_transaction transaction;
	char modem_key[32];
	char ifname_temp[16], modem_dev_text[32], proto_text[32];
	char manual_ifname_nvram[16], manual_ifname[16];
	char *route_mode_value = NULL;
	const char *ifname = NULL;
	int status, api_result, saved_errno, end_status;
	int transaction_started = 0, is_ap_mode = 0;
	int modem_devnum = 0, is_usb_modem = 0, wan_proto = 0;
	int is_ppp_protocol = 0, configured_ppp_index = -1;
	int source = WAN_IPV4_IP_INTERFACE_MANUAL;

	ifname_temp[0] = '\0';
	modem_dev_text[0] = '\0';
	proto_text[0] = '\0';
	manual_ifname_nvram[0] = '\0';
	manual_ifname[0] = '\0';
	status = usb_modem_wan_format_nvram_key(0, modem_key, sizeof(modem_key));
	if (status != 0)
		goto failed;

	errno = 0;
	api_result = wan_nvram_transaction_begin_callback(&transaction);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		goto failed;
	transaction_started = 1;

	/* AP/router mode and WAN identity must belong to one NVRAM generation. */
	errno = 0;
	api_result = wan_nvram_transaction_get_callback(
		&transaction, "wan_route_x", &route_mode_value);
	saved_errno = errno;
	status = rc_ap_mode_read_status(api_result, saved_errno,
					route_mode_value, &is_ap_mode);
	if (status == 0 && !is_ap_mode)
		status = rc_wan_nvram_copy_value(
			wan_nvram_transaction_get_callback, &transaction,
			"wan0_ifname_t", ifname_temp, sizeof(ifname_temp));
	if (status == 0 && !is_ap_mode && !only_broadband_wan)
		status = rc_wan_nvram_copy_value(
			wan_nvram_transaction_get_callback, &transaction,
			modem_key, modem_dev_text, sizeof(modem_dev_text));
	if (status == 0 && !is_ap_mode && !only_broadband_wan)
		status = usb_modem_wan_parse_devnum_status(
			1, 0, modem_dev_text, &modem_devnum);
	if (status == 0 && !is_ap_mode)
		is_usb_modem = modem_devnum != 0;

	if (status == 0 && !is_ap_mode &&
	    (only_broadband_wan || !is_usb_modem)) {
		status = rc_wan_nvram_copy_value(
			wan_nvram_transaction_get_callback, &transaction,
			"wan0_proto", proto_text, sizeof(proto_text));
		if (status == 0)
			status = wan_ipv4_startup_protocol_parse(
				proto_text, IPV4_WAN_PROTO_PPPOE, IPV4_WAN_PROTO_PPTP,
				IPV4_WAN_PROTO_L2TP, IPV4_WAN_PROTO_IPOE_DHCP,
				IPV4_WAN_PROTO_IPOE_STATIC, &wan_proto);
		if (status == 0)
			is_ppp_protocol =
				wan_proto == IPV4_WAN_PROTO_PPPOE ||
				wan_proto == IPV4_WAN_PROTO_PPTP ||
				wan_proto == IPV4_WAN_PROTO_L2TP;
	}
	if (status == 0 && !is_ap_mode) {
		configured_ppp_index = ppp_ifindex(ifname_temp);
		status = wan_ipv4_ip_interface_source_resolve(
			only_broadband_wan != 0, is_usb_modem,
			is_ppp_protocol, configured_ppp_index, &source);
	}
	if (status == 0 && !is_ap_mode) {
		switch (source) {
		case WAN_IPV4_IP_INTERFACE_CONFIGURED:
			ifname = ifname_temp;
			break;
		case WAN_IPV4_IP_INTERFACE_PPP:
			ifname = IFNAME_PPP;
			break;
		case WAN_IPV4_IP_INTERFACE_MANUAL:
			status = rc_wan_nvram_copy_value(
				wan_nvram_transaction_get_callback, &transaction,
				"wan0_ifname", manual_ifname_nvram,
				sizeof(manual_ifname_nvram));
			if (status == 0)
				status = wan_ifname_copy(manual_ifname,
					sizeof(manual_ifname), manual_ifname_nvram);
			if (status == 0)
				ifname = manual_ifname;
			break;
		default:
			status = EINVAL;
			break;
		}
	}
	if (status == 0 && !is_ap_mode && !ifname)
		status = EINVAL;

	errno = 0;
	api_result = wan_nvram_transaction_end_callback(&transaction);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	transaction_started = 0;
	if (status == 0)
		status = end_status;
	if (status != 0)
		goto failed;
	if (is_ap_mode) {
		errno = 0;
		return INADDR_ANY;
	}
	errno = 0;
	return get_interface_addr4(ifname);

failed:
	if (transaction_started) {
		errno = 0;
		api_result = wan_nvram_transaction_end_callback(&transaction);
		saved_errno = errno;
		end_status = rc_wan_nvram_write_status(api_result, saved_errno);
		if (status == 0)
			status = end_status;
	}
	if (status <= 0)
		status = EIO;
	errno = status;
	return INADDR_ANY;
}
int
get_wan_ip4_available_status(int only_broadband_wan, int *available)
{
	in_addr_t address;
	int lookup_status, status;

	if (!available)
		return EINVAL;
	*available = 0;

	errno = 0;
	address = get_wan_ip4(only_broadband_wan);
	lookup_status = (address == INADDR_ANY && errno > 0) ? errno : 0;
	status = wan_ipv4_address_lookup_status(
		lookup_status, address != INADDR_ANY, available);
	if (status != 0)
		errno = status;
	else
		errno = 0;
	return status;
}


int
get_wan_gateway_available_status(int *available)
{
	char gateway[16];
	int read_status, status, is_gateway;

	if (!available)
		return EINVAL;
	*available = 0;
	gateway[0] = '\0';

	read_status = get_wan_unit_value_copy_status(
		0, "gateway", gateway, sizeof(gateway));
	is_gateway = (read_status == 0) ? dhcp_lease_ipv4_gateway_is_valid(gateway) : 0;
	status = wan_ipv4_gateway_lookup_status(
		read_status, is_gateway, available);
	if (status != 0)
		errno = status;
	else
		errno = 0;
	return status;
}


int
has_wan_ip4(int only_broadband_wan)
{
	int available = 0;
	int status;

	status = get_wan_ip4_available_status(only_broadband_wan, &available);
	if (status != 0) {
		errno = status;
		return 0;
	}
	return available;
}


int
has_wan_gw4(void)
{
	int available = 0;
	int status;

	status = get_wan_gateway_available_status(&available);
	if (status != 0) {
		errno = status;
		return 0;
	}
	return available;
}

static int
udhcpc_deconfig(char *wan_ifname, int is_zcip)
{
	int identity_status;
	int unit, wan_proto = 0, is_man, proto_status = 0;
	int interface_status = 0, reset_man_address = 0;
	int conntrack_status = 0;
	int cleanup_status, callback_status;
	int first_failure_errno = 0;
	char log_prefix[32], *udhcpc_state;

	/*
	 * The applet entrypoint guard can become stale while a detached DHCP
	 * client is being drained. Revalidate the current WAN mode and interface
	 * before clearing its address, routes, conntrack or lease state.
	 */
	identity_status = wan_interface_callback_status(wan_ifname, is_zcip);
	if (identity_status != 0) {
		logmessage(LOGNAME,
			   "refusing stale %s WAN deconfig on %s (status=%d)",
			   is_zcip ? "ZeroConf" : "DHCP",
			   wan_ifname ? wan_ifname : "", identity_status);
		errno = identity_status;
		return identity_status;
	}

	unit = get_wan_unit(wan_ifname);
	proto_status = get_wan_unit_proto_checked_status(unit, &wan_proto);
	is_man = rc_wan_nvram_manual_underlay_required(
		proto_status, is_usbnet_interface(wan_ifname), wan_proto,
		IPV4_WAN_PROTO_PPPOE, IPV4_WAN_PROTO_PPTP, IPV4_WAN_PROTO_L2TP);

	snprintf(log_prefix, sizeof(log_prefix), "%s %s Client", (is_zcip) ? "ZeroConf" : "DHCP", (is_man) ? "MAN" : "WAN");
	udhcpc_state = "deconfig";

	if (proto_status != 0) {
		logmessage(log_prefix,
			   "cannot verify MAN protocol on %s (status=%d); preserving underlay address",
			   wan_ifname, proto_status);
		errno = proto_status;
	}

	if (is_man && (proto_status != 0 ||
	               wan_proto == IPV4_WAN_PROTO_PPTP ||
	               wan_proto == IPV4_WAN_PROTO_L2TP))
	{
		/* fix hang-up issue */
//		logmessage(log_prefix, "skipping resetting IP address to 0.0.0.0");
		;
	}
	else
	{
		errno = 0;
		interface_status = ifconfig(wan_ifname, IFUP, "0.0.0.0", NULL);
		first_failure_errno = rc_service_start_first_negative_errno(
			proto_status, first_failure_errno, interface_status, errno);
		if (interface_status != 0)
			logmessage(log_prefix, "failed to clear address on %s (error=%d); continuing lease cleanup",
				   wan_ifname, interface_status);

		if (is_man) {
			char man_addr[INET_ADDRSTRLEN];
			int man_addr_status;

			/*
			 * Do not silently skip stale MAN conntrack cleanup when the NVRAM
			 * backend is unavailable. A missing key remains an empty address.
			 */
			man_addr_status = rc_wan_nvram_copy_value(
				wan_nvram_checked_get_callback, NULL, "wanx_ipaddr",
				man_addr, sizeof(man_addr));
			if (man_addr_status != 0) {
				conntrack_status = man_addr_status;
				logmessage(log_prefix,
					   "cannot read MAN old address for conntrack cleanup (status=%d)",
					   man_addr_status);
			} else if (is_valid_ipv4(man_addr)) {
				conntrack_status = flush_conntrack_table(man_addr);
				if (conntrack_status != 0)
					logmessage(log_prefix, "MAN conntrack cleanup failed (status=%d)",
						   conntrack_status);
			}

			/* man_down_internal() needs the old address to remove its host route. */
			reset_man_address = (interface_status == 0);
		}
	}

	logmessage(log_prefix, "%s (%s): lease is lost",
		udhcpc_state, wan_ifname);

	errno = 0;
	if (is_man)
		cleanup_status = man_down_internal(wan_ifname, unit, reset_man_address);
	else
		cleanup_status = wan_down_internal(wan_ifname, unit, 0, 0);
	first_failure_errno = rc_service_start_first_negative_errno(
		route_status_accumulate(
			route_status_accumulate(proto_status, interface_status),
			conntrack_status),
		first_failure_errno, cleanup_status, errno);

	if (cleanup_status != 0)
		logmessage(log_prefix, "route teardown incomplete on %s (error=%d)",
			   wan_ifname, cleanup_status);

	callback_status = route_status_accumulate(
		route_status_accumulate(
			route_status_accumulate(proto_status, interface_status),
			conntrack_status),
		cleanup_status);
	if (callback_status < 0 && first_failure_errno > 0)
		rc_service_lifecycle_restore_errno(first_failure_errno);
	return callback_status;
}

struct wan_dhcp_interface_context {
	char *ifname;
};

static int
wan_dhcp_interface_clear(void *opaque)
{
	struct wan_dhcp_interface_context *context =
		(struct wan_dhcp_interface_context *)opaque;

	return ifconfig(context->ifname, IFUP, "0.0.0.0", NULL);
}

static int
wan_dhcp_interface_set(void *opaque, const char *ipaddr,
		       const char *netmask)
{
	struct wan_dhcp_interface_context *context =
		(struct wan_dhcp_interface_context *)opaque;

	return ifconfig(context->ifname, IFUP, (char *)ipaddr, (char *)netmask);
}

static const struct dhcp_wan_interface_ops wan_dhcp_interface_ops = {
	wan_dhcp_interface_clear,
	wan_dhcp_interface_set
};


struct wan_dhcp_route_transition_context {
	struct wan_dhcp_interface_context *interface_context;
	const char *prefix;
	const char *old_gateway;
	const char *old_ip;
	const char *old_mask;
	const char *old_routes;
	const char *old_routes_rfc;
	const char *old_routes_ms;
	struct dhcp_route_ownership_entry *owned_route_snapshot;
	size_t owned_route_snapshot_count;
	int route_metric;
	int restore_host_route;
	int allow_direct_gateway;
	int remove_dhcp_routes;
	int old_host_route_removed;
	int old_default_route_removed;
};

static void
wan_dhcp_route_transition_snapshot_release(
	struct wan_dhcp_route_transition_context *context)
{
	if (!context)
		return;
	free(context->owned_route_snapshot);
	context->owned_route_snapshot = NULL;
	context->owned_route_snapshot_count = 0;
}

static int
wan_dhcp_delete_old_host_route(void *opaque)
{
	struct wan_dhcp_route_transition_context *context =
		(struct wan_dhcp_route_transition_context *)opaque;
	int status;

	status = route_del(context->interface_context->ifname,
			   context->route_metric, (char *)context->old_gateway,
			   NULL, "255.255.255.255");
	if (dhcp_wan_route_transition_delete_removed(status))
		context->old_host_route_removed = 1;
	return status;
}

static int
wan_dhcp_delete_old_default_route(void *opaque)
{
	struct wan_dhcp_route_transition_context *context =
		(struct wan_dhcp_route_transition_context *)opaque;

	/*
	 * Classless defaults are removed by the DHCP owner manifest below.
	 * A raw route_del here would bypass shared-owner reference accounting.
	 */
	if (context->remove_dhcp_routes &&
	    dhcp_wan_route_transition_old_default_is_manifest_direct(
		    context->old_gateway, context->old_routes_rfc,
		    context->old_routes_ms))
		return 0;

	{
		int status = route_del(context->interface_context->ifname,
				       context->route_metric, "0.0.0.0",
				       (char *)context->old_gateway, "0.0.0.0");
		if (dhcp_wan_route_transition_delete_removed(status))
			context->old_default_route_removed = 1;
		return status;
	}
}

static int
wan_dhcp_delete_old_dhcp_routes(void *opaque)
{
	struct wan_dhcp_route_transition_context *context =
		(struct wan_dhcp_route_transition_context *)opaque;

	if (!context)
		return EINVAL;
	return dhcp_route_cleanup_owned_snapshot(
		context->prefix, &context->owned_route_snapshot,
		&context->owned_route_snapshot_count);
}

static int
wan_dhcp_restore_old_address(void *opaque)
{
	struct wan_dhcp_route_transition_context *context =
		(struct wan_dhcp_route_transition_context *)opaque;

	if (wan_ipv4_legacy_literal_is_usable_unicast(context->old_ip) &&
	    dhcp_lease_netmask_is_valid(context->old_mask))
		return wan_dhcp_interface_set(context->interface_context,
					      context->old_ip, context->old_mask);
	return wan_dhcp_interface_clear(context->interface_context);
}

static int
wan_dhcp_restore_old_routes(void *opaque)
{
	struct wan_dhcp_route_transition_context *context =
		(struct wan_dhcp_route_transition_context *)opaque;
	char *ifname;
	size_t i;
	int status = 0, route_status, rollback_status;
	int old_default_is_manifest_direct;

	if (!context || !context->interface_context)
		return EINVAL;
	ifname = context->interface_context->ifname;
	old_default_is_manifest_direct =
		context->remove_dhcp_routes &&
		dhcp_wan_route_transition_old_default_is_manifest_direct(
			context->old_gateway, context->old_routes_rfc,
			context->old_routes_ms);
	if (context->allow_direct_gateway ?
	    dhcp_wan_route_transition_old_gateway_is_valid_or_direct(context->old_gateway) :
	    dhcp_wan_route_transition_old_gateway_is_valid(context->old_gateway)) {
		if (context->restore_host_route && context->old_host_route_removed &&
		    wan_ipv4_legacy_literal_is_usable_unicast(context->old_ip) &&
		    dhcp_lease_netmask_is_valid(context->old_mask) &&
		    !is_same_subnet((char *)context->old_gateway,
				    (char *)context->old_ip,
				    (char *)context->old_mask)) {
			route_status = route_add(ifname, context->route_metric,
						  (char *)context->old_gateway,
						  NULL, "255.255.255.255");
			if (!dhcp_lease_route_add_is_ok(route_status))
				status = route_status_accumulate(status, route_status);
		}
		if (context->old_default_route_removed &&
		    !old_default_is_manifest_direct) {
			route_status = route_add(ifname, context->route_metric,
						 "0.0.0.0", (char *)context->old_gateway,
						 "0.0.0.0");
			if (!dhcp_lease_route_add_is_ok(route_status))
				status = route_status_accumulate(status, route_status);
		}
	}
	/*
	 * Restore only entries actually recorded for this owner before teardown.
	 * The saved DHCP option strings do not prove prior installation state.
	 */
	for (i = 0; context->remove_dhcp_routes &&
		    i < context->owned_route_snapshot_count; ++i) {
		rollback_status = 0;
		route_status = dhcp_route_ownership_add_ex(
			DHCP_ROUTE_OWNERSHIP_FILE,
			&context->owned_route_snapshot[i],
			dhcp_route_ownership_add_kernel_route,
			dhcp_route_ownership_delete_kernel_route, NULL,
			&rollback_status);
		status = route_status_accumulate(status, route_status);
		if (rollback_status != 0)
			logmessage(LOGNAME,
				   "failed to roll back DHCP route ownership for %s (status=%d)",
				   context->prefix ? context->prefix : "(unknown)",
				   rollback_status);
	}
	return status;
}

static const struct dhcp_wan_route_transition_ops wan_dhcp_route_transition_ops = {
	wan_dhcp_delete_old_host_route,
	wan_dhcp_delete_old_default_route,
	wan_dhcp_delete_old_dhcp_routes,
	wan_dhcp_restore_old_address,
	wan_dhcp_restore_old_routes
};

enum {
	WAN_DHCP_BOUND_IPADDR = 0,
	WAN_DHCP_BOUND_NETMASK,
	WAN_DHCP_BOUND_DNS,
	WAN_DHCP_BOUND_WINS,
	WAN_DHCP_BOUND_MTU,
	WAN_DHCP_BOUND_ROUTES,
	WAN_DHCP_BOUND_ROUTES_MS,
	WAN_DHCP_BOUND_ROUTES_RFC,
	WAN_DHCP_BOUND_DOMAIN,
	WAN_DHCP_BOUND_LEASE,
	WAN_DHCP_BOUND_GATEWAY,
	WAN_DHCP_BOUND_DLTIME,
	WAN_DHCP_BOUND_SNAPSHOT_COUNT
};

#define WAN_DHCP_BOUND_SNAPSHOT_VALUE_MAX 2049
#define WAN_DHCP_BOUND_SNAPSHOT_KEY_MAX 32

static const char *const wan_dhcp_bound_snapshot_params[] = {
	"ipaddr", "netmask", "dns", "wins", "mtu", "routes",
	"routes_ms", "routes_rfc", "domain", "lease", "gateway", "dltime"
};

enum {
	WAN_DHCP_VIPTV_SNAPSHOT_COUNT = 7
};

static const char *const wan_dhcp_viptv_snapshot_params[] = {
	"manv_ipaddr", "manv_netmask", "manv_gateway", "manv_routes",
	"manv_routes_ms", "manv_routes_rfc", "manv_mtu"
};

enum {
	WAN_ZCIP_SNAPSHOT_NETMASK = 0,
	WAN_ZCIP_SNAPSHOT_GATEWAY,
	WAN_ZCIP_SNAPSHOT_DNS,
	WAN_ZCIP_SNAPSHOT_IPADDR,
	WAN_ZCIP_SNAPSHOT_ROUTES,
	WAN_ZCIP_SNAPSHOT_ROUTES_MS,
	WAN_ZCIP_SNAPSHOT_ROUTES_RFC,
	WAN_ZCIP_SNAPSHOT_COUNT
};

static const char *const wan_zcip_snapshot_params[] = {
	"wanx_netmask", "wanx_gateway", "wanx_dns", "wanx_ipaddr",
	"wanx_routes", "wanx_routes_ms", "wanx_routes_rfc"
};

enum {
	WAN_ZCIP_VIPTV_SNAPSHOT_NETMASK = 0,
	WAN_ZCIP_VIPTV_SNAPSHOT_GATEWAY,
	WAN_ZCIP_VIPTV_SNAPSHOT_IPADDR,
	WAN_ZCIP_VIPTV_SNAPSHOT_ROUTES,
	WAN_ZCIP_VIPTV_SNAPSHOT_ROUTES_MS,
	WAN_ZCIP_VIPTV_SNAPSHOT_ROUTES_RFC,
	WAN_ZCIP_VIPTV_SNAPSHOT_COUNT
};

static const char *const wan_zcip_viptv_snapshot_params[] = {
	"manv_netmask", "manv_gateway", "manv_ipaddr",
	"manv_routes", "manv_routes_ms", "manv_routes_rfc"
};

static int
wan_dhcp_nvram_state_publish(
	const struct dhcp_lease_nvram_value *values, size_t count,
	int *rollback_status);

static int
wan_callback_nvram_key(char *key, size_t key_size, int unit,
		       const char *suffix);



static int
wan_dhcp_bound_snapshot_add(struct dhcp_lease_nvram_value *values,
			    size_t *count, const char *name,
			    const char *value, const char *previous_value);

static int
udhcpc_bound(char *wan_ifname, int is_renew_mode)
{
	char *value, *lan_ip, *lan_nm, *wan_ip, *wan_nm;
	char tmp[100], prefix[16], log_prefix[32], *udhcpc_state;
	char gateway_buf[INET_ADDRSTRLEN], old_gateway[INET_ADDRSTRLEN];
	char old_ip[INET_ADDRSTRLEN], old_mask[INET_ADDRSTRLEN];
	char lan_ipaddr_snapshot[INET_ADDRSTRLEN];
	char lan_netmask_snapshot[INET_ADDRSTRLEN];
	char *lease_ip, *lease_netmask;
	const char *lease_dns, *lease_wins, *lease_domain;
	char lease_netmask_storage[INET_ADDRSTRLEN];
	char *lease_routes, *lease_routes_ms, *lease_routes_rfc;
	char bound_names[WAN_DHCP_BOUND_SNAPSHOT_COUNT][WAN_DHCP_BOUND_SNAPSHOT_KEY_MAX];
	char previous_text[WAN_DHCP_BOUND_SNAPSHOT_COUNT][WAN_DHCP_BOUND_SNAPSHOT_VALUE_MAX];
	char mtu_text[16], lease_text[16], dltime_text[16];
	unsigned int parsed_value;
	size_t i, snapshot_count, previous_snapshot_count;
	int unit, is_man, is_changed, i_err, lease_dur, dhcp_mtu, overlaps_lan;
	int previous_overlaps_lan;
	int has_routes_ms, has_routes_rfc;
	int mtu_supported, optional_value_valid, previous_optional_value_valid;
	int wan_proto = 0, modem_unit_id = 0, identity_status, route_result, route_metric;
	int interface_status, rollback_status, route_setup_status, mtu_status;
	int interface_failure_errno = 0;
	int route_failure_errno = 0;
	int mtu_failure_errno = 0;
	int publish_failure_errno = 0;
	int lan_config_status;
	int remove_old_host_route, remove_old_dhcp_routes;
	int route_cleanup_status, route_rollback_status;
	int key_length, snapshot_status, snapshot_rollback_status;
	int netmask_read_status;
	int snapshot_abort_status, callback_status, publish_status;
	int dltime_length, snapshot_published = 0;
	int snapshot_restore_status = 0, snapshot_restore_rollback_status = 0;
	struct dhcp_lease_nvram_value snapshot_values[WAN_DHCP_BOUND_SNAPSHOT_COUNT];
	struct dhcp_lease_nvram_value rollback_values[WAN_DHCP_BOUND_SNAPSHOT_COUNT];
	struct nvram_transaction previous_transaction;
	struct nvram_transaction lan_transaction;
	struct rc_wan_nvram_snapshot_field previous_snapshot_fields[WAN_DHCP_BOUND_SNAPSHOT_COUNT];
	struct rc_wan_nvram_snapshot_field lan_snapshot_fields[2];
	struct wan_dhcp_interface_context interface_context;
	struct wan_dhcp_route_transition_context route_context;

	unit = get_wan_unit(wan_ifname);
	identity_status = wan_modem_identity_snapshot_status(
		wan_ifname, unit, USB_MODEM_WAN_IDENTITY_DHCP_CALLBACK,
		&modem_unit_id, &wan_proto, &is_man);
	if (identity_status != 0) {
		logmessage(LOGNAME,
			   "refusing DHCP bound callback on %s because WAN identity snapshot cannot be read (status=%d)",
			   wan_ifname, identity_status);
		errno = identity_status;
		return identity_status;
	}
	route_setup_status = 0;
	mtu_status = 0;

	if (is_man) {
		strcpy(prefix, "wanx_");
	} else {
		snprintf(prefix, sizeof(prefix), "wan%d_", unit);
		/* Capture callback time now; publish only with an accepted lease. */
		dltime_length = snprintf(dltime_text, sizeof(dltime_text),
					 "%ld", uptime());
		if (dltime_length < 0)
			return errno ? errno : EIO;
		if ((size_t)dltime_length >= sizeof(dltime_text))
			return EOVERFLOW;
		snprintf(tmp, sizeof(tmp), "%ld", uptime());
	}

	snprintf(log_prefix, sizeof(log_prefix), "%s %s Client", "DHCP", (is_man) ? "MAN" : "WAN");
	udhcpc_state = (is_renew_mode) ? "renew" : "bound";

	/* Reject a malformed lease before it can reach NVRAM or ifconfig. */
	value = getenv("ip");
	lease_ip = value ? trim_r(value) : "";
	value = getenv("subnet");
	if (value) {
		lease_netmask = trim_r(value);
	} else {
		netmask_read_status = rc_wan_nvram_copy_value(
			wan_nvram_checked_get_callback, NULL,
			strcat_r(prefix, "netmask", tmp),
			lease_netmask_storage, sizeof(lease_netmask_storage));
		if (netmask_read_status != 0) {
			logmessage(log_prefix,
				   "cannot read fallback DHCP netmask on %s (status=%d)",
				   wan_ifname, netmask_read_status);
			errno = netmask_read_status;
			return netmask_read_status;
		}
		lease_netmask = lease_netmask_storage;
	}
	if (!dhcp_lease_ipv4_host_is_valid(lease_ip, lease_netmask)) {
		logmessage(log_prefix, "%s (%s) rejected invalid DHCP address/netmask",
			udhcpc_state, wan_ifname);
		return EINVAL;
	}

	/*
	 * BusyBox exports option 51 only when present, while its own lease timer
	 * uses a one-hour default when the server omits it. Resolve that same
	 * effective duration before any interface/route mutation so a failed
	 * callback cannot publish or retain stale WAN lease metadata.
	 */
	value = getenv("lease");
	snapshot_status = dhcp_lease_effective_duration_seconds(
		value ? trim_r(value) : NULL, &parsed_value);
	if (snapshot_status != 0) {
		logmessage(log_prefix,
			   "%s (%s) rejected invalid DHCP lease duration (status=%d)",
			   udhcpc_state, wan_ifname, snapshot_status);
		errno = snapshot_status;
		return snapshot_status;
	}
	lease_dur = (int)parsed_value;
	snprintf(lease_text, sizeof(lease_text), "%d", lease_dur);

	/* Preflight every optional DHCP route list before changing the address or
	 * deleting the previous lease's route inventory. Options 121 and 249 are
	 * classless and supersede legacy option 33. */
	value = getenv("staticroutes");
	has_routes_rfc = value != NULL;
	lease_routes_rfc = value ? value : "";
	if (!dhcp_lease_classless_route_list_is_valid(lease_routes_rfc, 128U, 1)) {
		logmessage(log_prefix, "%s (%s) rejected invalid DHCP classless routes option",
			   udhcpc_state, wan_ifname);
		return EINVAL;
	}
	value = getenv("msstaticroutes");
	has_routes_ms = !has_routes_rfc && value != NULL;
	lease_routes_ms = dhcp_lease_effective_ms_route_list(has_routes_rfc, value);
	if (!has_routes_rfc &&
	    !dhcp_lease_classless_route_list_is_valid(lease_routes_ms, 128U, 1)) {
		logmessage(log_prefix, "%s (%s) rejected invalid DHCP Microsoft routes option",
			   udhcpc_state, wan_ifname);
		return EINVAL;
	}
	value = getenv("routes");
	lease_routes = dhcp_lease_effective_legacy_route_list(
		has_routes_rfc || has_routes_ms, value ? value : "");
	if (!has_routes_rfc && !has_routes_ms &&
	    !dhcp_lease_legacy_route_list_is_valid(lease_routes, 128U, 1)) {
		logmessage(log_prefix, "%s (%s) rejected invalid DHCP routes option",
			   udhcpc_state, wan_ifname);
		return EINVAL;
	}
	/* RFC3442 option 121 is authoritative over Router option 3.
	 * If only Microsoft option 249 is supplied, use its default route too. */
	value = getenv("router");
	route_result = dhcp_lease_gateway_option_select(
		value ? trim_r(value) : NULL,
		has_routes_rfc ? lease_routes_rfc : NULL,
		has_routes_ms ? lease_routes_ms : NULL,
		gateway_buf, sizeof(gateway_buf));
	if (route_result != 0) {
		logmessage(log_prefix,
			   "%s (%s) rejected invalid DHCP gateway/route options (status=%d)",
			   udhcpc_state, wan_ifname, route_result);
		return route_result;
	}

	/*
	 * Capture the complete previous lease before changing the interface or
	 * deleting routes. Route options can be 2048 bytes; refuse an oversized
	 * old value rather than risk a truncated rollback snapshot.
	 */
	previous_snapshot_count = 0;
	for (i = 0; i < WAN_DHCP_BOUND_SNAPSHOT_COUNT; ++i) {
		/* MAN uses a separate metadata namespace and has no WAN dltime. */
		if (is_man && i == WAN_DHCP_BOUND_DLTIME) {
			previous_text[i][0] = '\0';
			continue;
		}
		key_length = snprintf(bound_names[i], sizeof(bound_names[i]),
				      "%s%s", prefix,
				      wan_dhcp_bound_snapshot_params[i]);
		if (key_length < 0 ||
		    (size_t)key_length >= sizeof(bound_names[i]))
			return ENAMETOOLONG;
		previous_snapshot_fields[previous_snapshot_count].param_name =
			bound_names[i];
		previous_snapshot_fields[previous_snapshot_count].destination =
			previous_text[i];
		previous_snapshot_fields[previous_snapshot_count].destination_size =
			sizeof(previous_text[i]);
		++previous_snapshot_count;
	}
	snapshot_status = rc_wan_nvram_copy_snapshot(
		previous_snapshot_fields, (unsigned int)previous_snapshot_count,
		wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &previous_transaction);
	if (snapshot_status != 0) {
		logmessage(log_prefix,
			   "%s (%s) cannot snapshot previous DHCP NVRAM tuple (status=%d)",
			   udhcpc_state, wan_ifname, snapshot_status);
		errno = snapshot_status;
		return snapshot_status;
	}
	if (!dhcp_lease_text_fits_buffer(previous_text[WAN_DHCP_BOUND_GATEWAY], sizeof(old_gateway)) ||
	    !dhcp_lease_text_fits_buffer(previous_text[WAN_DHCP_BOUND_IPADDR], sizeof(old_ip)) ||
	    !dhcp_lease_text_fits_buffer(previous_text[WAN_DHCP_BOUND_NETMASK], sizeof(old_mask))) {
		logmessage(log_prefix, "%s (%s) rejected oversized previous DHCP address snapshot", udhcpc_state, wan_ifname);
		return ENAMETOOLONG;
	}
	snprintf(old_gateway, sizeof(old_gateway), "%s",
	 previous_text[WAN_DHCP_BOUND_GATEWAY]);
	snapshot_status = dhcp_wan_route_transition_old_gateway_snapshot_status(
		old_gateway, 1);
	if (snapshot_status != 0) {
		logmessage(log_prefix,
			   "%s (%s) rejected malformed stored DHCP gateway (status=%d); preserving previous lease and routes",
			   udhcpc_state, wan_ifname, snapshot_status);
		errno = snapshot_status;
		return snapshot_status;
	}
	snprintf(old_ip, sizeof(old_ip), "%s",
	 previous_text[WAN_DHCP_BOUND_IPADDR]);
	snprintf(old_mask, sizeof(old_mask), "%s",
	 previous_text[WAN_DHCP_BOUND_NETMASK]);
	route_metric = is_man ? 2 : 1;

	/*
	 * Configure the candidate address before removing the previous lease's
	 * routes or publishing new NVRAM state. A failed ioctl must leave the
	 * last-known-good lease and its routes available for the next callback.
	 */
	is_changed = strcmp(old_ip, lease_ip) != 0;
	i_err = 0;
	wan_ip = lease_ip;
	wan_nm = lease_netmask;
	/*
	 * The WAN/LAN overlap decision must use one published LAN subnet
	 * generation. Independent reads can pair an old address with a newer
	 * broader netmask while the LAN configuration is being committed.
	 */
	lan_snapshot_fields[0].param_name = "lan_ipaddr";
	lan_snapshot_fields[0].destination = lan_ipaddr_snapshot;
	lan_snapshot_fields[0].destination_size = sizeof(lan_ipaddr_snapshot);
	lan_snapshot_fields[1].param_name = "lan_netmask";
	lan_snapshot_fields[1].destination = lan_netmask_snapshot;
	lan_snapshot_fields[1].destination_size = sizeof(lan_netmask_snapshot);
	lan_config_status = rc_wan_nvram_copy_snapshot(
		lan_snapshot_fields, 2,
		wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &lan_transaction);
	if (lan_config_status != 0) {
		logmessage(log_prefix,
			   "cannot snapshot LAN subnet before WAN DHCP overlap check on %s (status=%d)",
			   wan_ifname, lan_config_status);
		errno = lan_config_status;
		return lan_config_status;
	}
	lan_ip = lan_ipaddr_snapshot;
	lan_nm = lan_netmask_snapshot;

	/* Latch the retry intent before touching the candidate address or routes.
	 * If NVRAM cannot retain this guard, leave the current lease untouched. */
	publish_status = dhcp_wan_bound_retry_markers_prepare(
		wan_dhcp_retry_marker_write, prefix);
	if (publish_status != 0) {
		logmessage(log_prefix,
			   "cannot latch DHCP retry state before applying lease on %s (status=%d); preserving current network state",
			   wan_ifname, publish_status);
		errno = publish_status;
		return publish_status;
	}

	interface_context.ifname = wan_ifname;

	overlaps_lan = is_same_subnet2(wan_ip, lan_ip, wan_nm, lan_nm);
	/* Missing or malformed prior metadata is UNKNOWN, never "safe". */
	previous_overlaps_lan = -1;
	if (dhcp_lease_ipv4_host_is_valid(old_ip, old_mask) &&
	    dhcp_lease_ipv4_host_is_valid(lan_ip, lan_nm)) {
		previous_overlaps_lan = is_same_subnet2(
			old_ip, lan_ip, old_mask, lan_nm);
	}
	if (dhcp_wan_bound_overlap_is_rejected_renewal(
		overlaps_lan, is_renew_mode, previous_overlaps_lan)) {
		logmessage(log_prefix,
			   "%s (%s) rejected DHCP renewal overlapping LAN; preserving last-known-good address, lease and routes (retry remains pending)",
			   udhcpc_state, wan_ifname);
		return 0;
	}

	if (overlaps_lan) {
		errno = 0;
		interface_status = wan_dhcp_interface_clear(&interface_context);
		interface_failure_errno = rc_service_start_first_negative_errno(
			0, 0, interface_status, errno);
		if (interface_status != 0) {
			logmessage(log_prefix,
				   "failed to clear conflicting DHCP address on %s (status=%d)",
				   wan_ifname, interface_status);
			if (interface_failure_errno > 0)
				errno = interface_failure_errno;
			return interface_status;
		}
		i_err = 1;
		logmessage(log_prefix,
			   "%s (%s). ERROR! Obtained IP [%s/%s] in LAN subnet [%s/%s]. Need change LAN subnet!",
			   udhcpc_state, wan_ifname, wan_ip, wan_nm, lan_ip, lan_nm);
	} else {
		errno = 0;
		interface_status = dhcp_wan_interface_apply(
			old_ip, old_mask, lease_ip, lease_netmask, is_changed,
			&wan_dhcp_interface_ops, &interface_context, &rollback_status);
		interface_failure_errno = rc_service_start_first_negative_errno(
			0, 0, interface_status, errno);
		if (interface_status != 0) {
			logmessage(log_prefix,
				   "failed to apply DHCP address on %s (status=%d); preserving previous lease and routes",
				   wan_ifname, interface_status);
			if (rollback_status != 0)
				logmessage(log_prefix,
					   "failed to restore previous DHCP address on %s (status=%d)",
					   wan_ifname, rollback_status);
			if (interface_failure_errno > 0)
				errno = interface_failure_errno;
			return interface_status;
		}
	}

	/* The old route inventory is still in NVRAM here. Do not publish a
	 * replacement lease if deleting that inventory fails: restore the old
	 * interface address and every route, then let udhcpc retry the callback. */
	remove_old_host_route = dhcp_wan_route_transition_old_gateway_is_valid(old_gateway) &&
		wan_ipv4_legacy_literal_is_usable_unicast(old_ip) &&
		dhcp_lease_netmask_is_valid(old_mask) &&
		!is_same_subnet(old_gateway, old_ip, old_mask);
	remove_old_dhcp_routes = is_man || modem_unit_id == 2 ||
		(!modem_unit_id && wan_proto == IPV4_WAN_PROTO_IPOE_DHCP);
	memset(&route_context, 0, sizeof(route_context));
	route_context.interface_context = &interface_context;
	route_context.prefix = prefix;
	route_context.old_gateway = old_gateway;
	route_context.old_ip = old_ip;
	route_context.old_mask = old_mask;
	route_context.old_routes = previous_text[WAN_DHCP_BOUND_ROUTES];
	route_context.old_routes_rfc = previous_text[WAN_DHCP_BOUND_ROUTES_RFC];
	route_context.old_routes_ms = previous_text[WAN_DHCP_BOUND_ROUTES_MS];
	route_context.route_metric = route_metric;
	route_context.restore_host_route = remove_old_host_route;
	route_context.allow_direct_gateway = 0;
	route_context.remove_dhcp_routes = remove_old_dhcp_routes;
	route_cleanup_status = dhcp_wan_route_transition_apply(
		remove_old_host_route,
		dhcp_wan_route_transition_old_gateway_is_valid(old_gateway),
		remove_old_dhcp_routes, &wan_dhcp_route_transition_ops,
		&route_context, &route_rollback_status);
	if (route_cleanup_status != 0) {
		logmessage(log_prefix,
			   "failed to remove previous DHCP route inventory on %s (status=%d); preserving old lease",
			   wan_ifname, route_cleanup_status);
		if (route_rollback_status != 0)
			logmessage(log_prefix,
				   "failed to restore previous DHCP route inventory on %s (status=%d)",
				   wan_ifname, route_rollback_status);
		wan_dhcp_route_transition_snapshot_release(&route_context);
		errno = route_cleanup_status;
		return route_cleanup_status;
	}

	dhcp_mtu = 0;
	snapshot_count = 0;
	snapshot_rollback_status = 0;

	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count,
		bound_names[WAN_DHCP_BOUND_IPADDR], lease_ip,
		previous_text[WAN_DHCP_BOUND_IPADDR]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;
	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count,
		bound_names[WAN_DHCP_BOUND_NETMASK], lease_netmask,
		previous_text[WAN_DHCP_BOUND_NETMASK]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;

	value = getenv("dns");
	lease_dns = value ? trim_r(value) : NULL;
	optional_value_valid = lease_dns &&
		dhcp_lease_ipv4_list_is_valid(lease_dns, 255, 16, 1);
	previous_optional_value_valid = dhcp_lease_ipv4_list_is_valid(
		previous_text[WAN_DHCP_BOUND_DNS], 255, 16, 1);
	if (lease_dns && !optional_value_valid)
		logmessage(log_prefix, "ignoring invalid DHCP DNS list on %s", wan_ifname);
	lease_dns = dhcp_lease_optional_value_select(
		lease_dns, previous_text[WAN_DHCP_BOUND_DNS],
		optional_value_valid, previous_optional_value_valid);
	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count, bound_names[WAN_DHCP_BOUND_DNS],
		lease_dns, previous_text[WAN_DHCP_BOUND_DNS]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;

	value = getenv("wins");
	lease_wins = value ? trim_r(value) : NULL;
	optional_value_valid = lease_wins &&
		dhcp_lease_ipv4_list_is_valid(lease_wins, 255, 16, 1);
	previous_optional_value_valid = dhcp_lease_ipv4_list_is_valid(
		previous_text[WAN_DHCP_BOUND_WINS], 255, 16, 1);
	if (lease_wins && !optional_value_valid)
		logmessage(log_prefix, "ignoring invalid DHCP WINS list on %s", wan_ifname);
	lease_wins = dhcp_lease_optional_value_select(
		lease_wins, previous_text[WAN_DHCP_BOUND_WINS],
		optional_value_valid, previous_optional_value_valid);
	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count, bound_names[WAN_DHCP_BOUND_WINS],
		lease_wins, previous_text[WAN_DHCP_BOUND_WINS]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;

	value = getenv("mtu");
	if (value)
		value = trim_r(value);
	snapshot_status = dhcp_lease_mtu_option_value(
		value, &dhcp_mtu, &mtu_supported);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;
	if (value && !mtu_supported)
		logmessage(log_prefix, "ignoring invalid DHCP MTU on %s", wan_ifname);
	snprintf(mtu_text, sizeof(mtu_text), "%d", dhcp_mtu);
	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count,
		bound_names[WAN_DHCP_BOUND_MTU], mtu_text,
		previous_text[WAN_DHCP_BOUND_MTU]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;

	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count,
		bound_names[WAN_DHCP_BOUND_ROUTES], lease_routes,
		previous_text[WAN_DHCP_BOUND_ROUTES]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;

	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count,
		bound_names[WAN_DHCP_BOUND_ROUTES_MS], lease_routes_ms,
		previous_text[WAN_DHCP_BOUND_ROUTES_MS]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;

	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count,
		bound_names[WAN_DHCP_BOUND_ROUTES_RFC], lease_routes_rfc,
		previous_text[WAN_DHCP_BOUND_ROUTES_RFC]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;

	value = getenv("domain");
	lease_domain = value ? trim_r(value) : NULL;
	optional_value_valid = !lease_domain || !*lease_domain ||
		dnsmasq_valid_server_domain(lease_domain);
	previous_optional_value_valid =
		!previous_text[WAN_DHCP_BOUND_DOMAIN][0] ||
		dnsmasq_valid_server_domain(previous_text[WAN_DHCP_BOUND_DOMAIN]);
	if (lease_domain && !optional_value_valid)
		logmessage(log_prefix, "ignoring invalid DHCP domain on %s", wan_ifname);
	lease_domain = dhcp_lease_optional_value_select(
		lease_domain, previous_text[WAN_DHCP_BOUND_DOMAIN],
		optional_value_valid, previous_optional_value_valid);
	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count, bound_names[WAN_DHCP_BOUND_DOMAIN],
		lease_domain, previous_text[WAN_DHCP_BOUND_DOMAIN]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;

	/* Always publish the effective duration, including BusyBox's default
	 * when option 51 is absent; do not preserve a stale prior lease time. */
	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count,
		bound_names[WAN_DHCP_BOUND_LEASE], lease_text,
		previous_text[WAN_DHCP_BOUND_LEASE]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;

	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count,
		bound_names[WAN_DHCP_BOUND_GATEWAY], gateway_buf,
		previous_text[WAN_DHCP_BOUND_GATEWAY]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;

	if (!is_man) {
		snapshot_status = wan_dhcp_bound_snapshot_add(
			snapshot_values, &snapshot_count,
			bound_names[WAN_DHCP_BOUND_DLTIME], dltime_text,
			previous_text[WAN_DHCP_BOUND_DLTIME]);
		if (snapshot_status != 0)
			goto snapshot_publication_failed;
	}

	/*
	 * Do not expose a mixed lease tuple after the old route inventory has
	 * been removed. On any failed setter/close, restore the complete old
	 * NVRAM tuple under a fresh transaction, then restore the old address
	 * and routes before returning the original publication error.
	 */
	snapshot_status = wan_dhcp_nvram_state_publish(
		snapshot_values, snapshot_count, &snapshot_rollback_status);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;
	snapshot_published = 1;

#if defined (USE_IPV6)
	value = getenv("ip6rd");
	if (value) {
		snapshot_status = store_ip6rd_from_dhcp_status(value, prefix);
		if (snapshot_status != 0)
			goto snapshot_publication_failed;
	}
#endif

	if (!i_err) {
		if (wan_dhcp_mtu_is_supported(dhcp_mtu)) {
			errno = 0;
			mtu_status = set_interface_mtu(wan_ifname, dhcp_mtu);
			mtu_failure_errno = rc_service_start_first_negative_errno(
				0, mtu_failure_errno, mtu_status, errno);
			if (mtu_status != 0)
				logmessage(log_prefix, "%s (%s) MTU setup incomplete (status=%d)",
					   udhcpc_state, wan_ifname, mtu_status);
		}

		/* Log the gateway selected from this callback's validated lease snapshot. */
		logmessage(log_prefix,
			"%s (%s), IP: %s, GW: %s, lease time: %d",
			udhcpc_state, wan_ifname, wan_ip, gateway_buf, lease_dur);

		errno = 0;
		if (is_man)
			(void)man_up_internal_with_route_status(
				wan_ifname, unit, 0, NULL, &route_setup_status);
		else
			(void)wan_up_internal_with_route_status(
				wan_ifname, unit, 0, &route_setup_status);
		route_failure_errno = rc_service_start_first_negative_errno(
				0, route_failure_errno, route_setup_status, errno);
		if (route_setup_status != 0)
			logmessage(log_prefix,
				   "%s (%s) accepted but route setup is incomplete (error=%d)",
				   udhcpc_state, wan_ifname, route_setup_status);
	}

	callback_status = dhcp_bound_callback_status(route_setup_status, mtu_status);
	errno = 0;
	publish_status = dhcp_wan_bound_retry_markers_publish(
		i_err, route_setup_status, mtu_status,
		wan_dhcp_retry_marker_write, prefix);
	publish_failure_errno = rc_service_start_first_negative_errno(
		0, publish_failure_errno, publish_status, errno);
	callback_status = route_status_accumulate(callback_status, publish_status);
	if (publish_status != 0)
		logmessage(log_prefix,
			   "cannot publish complete DHCP retry-marker tuple on %s (status=%d)",
			   wan_ifname, publish_status);

	wan_dhcp_route_transition_snapshot_release(&route_context);
	if (callback_status != 0)
		rc_service_lifecycle_restore_errno(dhcp_bound_callback_errno(
			route_setup_status, route_failure_errno,
			mtu_status, mtu_failure_errno,
			publish_status, publish_failure_errno));
	return callback_status;

snapshot_publication_failed:
	if (snapshot_published) {
		/*
		 * The later optional 6rd write failed after the IPv4 tuple was
		 * committed. Compare-and-restore only while every current field
		 * still matches this callback's committed lease; never undo a
		 * newer DHCP callback.
		 */
		snapshot_restore_status = dhcp_lease_nvram_reverse_snapshot(
			snapshot_values, snapshot_count, rollback_values);
		if (snapshot_restore_status != 0) {
			logmessage(log_prefix,
				   "cannot prepare reverse DHCP lease snapshot on %s (status=%d); preserving current interface/routes",
				   wan_ifname, snapshot_restore_status);
			wan_dhcp_route_transition_snapshot_release(&route_context);
			errno = snapshot_status;
			return snapshot_status;
		}
		snapshot_restore_status = wan_dhcp_nvram_state_publish(
			rollback_values, snapshot_count,
			&snapshot_restore_rollback_status);
		if (snapshot_restore_status != 0) {
			logmessage(log_prefix,
				   "cannot restore committed DHCP lease snapshot after 6rd failure on %s (status=%d, rollback=%d); preserving current interface/routes",
				   wan_ifname, snapshot_restore_status,
				   snapshot_restore_rollback_status);
			wan_dhcp_route_transition_snapshot_release(&route_context);
			errno = snapshot_status;
			return snapshot_status;
		}
		snapshot_published = 0;
	}
	logmessage(log_prefix,
		   "%s (%s) cannot publish complete DHCP lease snapshot (status=%d)",
		   udhcpc_state, wan_ifname, snapshot_status);
	if (snapshot_rollback_status != 0)
		logmessage(log_prefix,
			   "DHCP lease snapshot restoration incomplete on %s (status=%d); replaying the captured pre-transition DHCP route snapshot instead of reading possibly mixed NVRAM",
			   wan_ifname, snapshot_rollback_status);
	route_rollback_status = 0;
	snapshot_abort_status = dhcp_wan_route_transition_abort_snapshot(
		snapshot_status, &wan_dhcp_route_transition_ops, &route_context,
		&route_rollback_status);
	if (route_rollback_status != 0)
		logmessage(log_prefix,
			   "failed to restore previous DHCP address/routes on %s after snapshot error (status=%d)",
			   wan_ifname, route_rollback_status);
	wan_dhcp_route_transition_snapshot_release(&route_context);
	errno = snapshot_abort_status;
	return snapshot_abort_status;
}

static int
udhcpc_viptv_bound(char *man_ifname, int is_renew_mode)
{
	char log_prefix[32];
	const char *udhcpc_state;
	char *value, *lan_ip, *lan_nm, *ip, *nm, *gw, *rt, *rt_ms, *rt_rfc;
	char gateway_buf[INET_ADDRSTRLEN], old_gateway[INET_ADDRSTRLEN];
	char old_ip[INET_ADDRSTRLEN], old_mask[INET_ADDRSTRLEN];
	char lan_ipaddr_snapshot[INET_ADDRSTRLEN];
	char lan_netmask_snapshot[INET_ADDRSTRLEN];
	char previous_text[WAN_DHCP_VIPTV_SNAPSHOT_COUNT][WAN_DHCP_BOUND_SNAPSHOT_VALUE_MAX];
	char viptv_mode_text[32], viptv_ifname_text[24], published_viptv_ifname[24];
	char mtu_text[16];
	unsigned int parsed_value;
	size_t i, snapshot_count, previous_snapshot_count;
	int lease_dur, is_changed, i_err, dhcp_mtu, mtu_seen, route_result, overlaps_lan;
	int previous_overlaps_lan;
	int has_routes_ms, has_routes_rfc;
	int mtu_supported;
	int interface_status, rollback_status, route_setup_status, mtu_status;
	int interface_failure_errno = 0;
	int route_failure_errno = 0;
	int mtu_failure_errno = 0;
	int publish_failure_errno = 0;
	int lan_config_status;
	int route_cleanup_status, route_rollback_status, multicast_status = 0;
	int snapshot_status, snapshot_rollback_status, snapshot_abort_status;
	int callback_status, publish_status;
	int configured_viptv_mode;
	struct dhcp_lease_nvram_value snapshot_values[WAN_DHCP_VIPTV_SNAPSHOT_COUNT];
	struct nvram_transaction previous_transaction;
	struct nvram_transaction lan_transaction;
	struct rc_wan_nvram_snapshot_field previous_snapshot_fields[WAN_DHCP_VIPTV_SNAPSHOT_COUNT + 2];
	struct rc_wan_nvram_snapshot_field lan_snapshot_fields[2];
	struct wan_dhcp_interface_context interface_context;
	struct wan_dhcp_route_transition_context route_context;

	snprintf(log_prefix, sizeof(log_prefix), "%s %s Client", "DHCP", "IPTV");
	udhcpc_state = (is_renew_mode) ? "renew" : "bound";

	value = getenv("ip");
	ip = value ? trim_r(value) : "";
	value = getenv("subnet");
	nm = value ? trim_r(value) : "255.255.0.0";
	if (!dhcp_lease_ipv4_host_is_valid(ip, nm)) {
		logmessage(log_prefix, "%s (%s) rejected invalid DHCP address/netmask",
			udhcpc_state, man_ifname);
		return EINVAL;
	}

	value = getenv("staticroutes");
	has_routes_rfc = value != NULL;
	rt_rfc = value ? trim_r(value) : "";
	if (!dhcp_lease_classless_route_list_is_valid(rt_rfc, 128U, 1)) {
		logmessage(log_prefix, "%s (%s) rejected invalid IPTV DHCP classless route option",
			   udhcpc_state, man_ifname);
		return EINVAL;
	}
	value = getenv("msstaticroutes");
	has_routes_ms = !has_routes_rfc && value != NULL;
	rt_ms = dhcp_lease_effective_ms_route_list(
		has_routes_rfc, value ? trim_r(value) : NULL);
	if (!has_routes_rfc &&
	    !dhcp_lease_classless_route_list_is_valid(rt_ms, 128U, 1)) {
		logmessage(log_prefix, "%s (%s) rejected invalid IPTV DHCP Microsoft route option",
			   udhcpc_state, man_ifname);
		return EINVAL;
	}
	value = getenv("routes");
	rt = dhcp_lease_effective_legacy_route_list(
		has_routes_rfc || has_routes_ms, value ? value : "");
	if (!has_routes_rfc && !has_routes_ms)
		rt = trim_r(rt);
	if (!has_routes_rfc && !has_routes_ms &&
	    !dhcp_lease_legacy_route_list_is_valid(rt, 128U, 1)) {
		logmessage(log_prefix, "%s (%s) rejected invalid IPTV DHCP route option",
			   udhcpc_state, man_ifname);
		return EINVAL;
	}

	/* RFC3442 option 121 wins over Router option 3; option 249 is
	 * used only when option 121 is absent. A present list without /0 means
	 * there is no default gateway to publish. */
	value = getenv("router");
	route_result = dhcp_lease_gateway_option_select(
		value ? trim_r(value) : NULL,
		has_routes_rfc ? rt_rfc : NULL,
		has_routes_ms ? rt_ms : NULL,
		gateway_buf, sizeof(gateway_buf));
	if (route_result != 0) {
		logmessage(log_prefix,
			   "%s (%s) rejected invalid IPTV gateway/route options (status=%d)",
			   udhcpc_state, man_ifname, route_result);
		return route_result;
	}
	gw = gateway_buf[0] ? gateway_buf : "";

	/*
	 * Preserve every published IPTV field before touching the interface or
	 * route table. Route text is bounded to the full DHCP option size so an
	 * unsuccessful publication can restore the exact old lease tuple.
	 */
	previous_snapshot_count = 0;
	for (i = 0; i < WAN_DHCP_VIPTV_SNAPSHOT_COUNT; ++i) {
		previous_snapshot_fields[previous_snapshot_count].param_name =
			wan_dhcp_viptv_snapshot_params[i];
		previous_snapshot_fields[previous_snapshot_count].destination =
			previous_text[i];
		previous_snapshot_fields[previous_snapshot_count].destination_size =
			sizeof(previous_text[i]);
		++previous_snapshot_count;
	}
	viptv_mode_text[0] = '\0';
	viptv_ifname_text[0] = '\0';
	published_viptv_ifname[0] = '\0';
	previous_snapshot_fields[previous_snapshot_count].param_name = "viptv_mode";
	previous_snapshot_fields[previous_snapshot_count].destination = viptv_mode_text;
	previous_snapshot_fields[previous_snapshot_count++].destination_size =
		sizeof(viptv_mode_text);
	previous_snapshot_fields[previous_snapshot_count].param_name = "viptv_ifname";
	previous_snapshot_fields[previous_snapshot_count].destination = viptv_ifname_text;
	previous_snapshot_fields[previous_snapshot_count++].destination_size =
		sizeof(viptv_ifname_text);
	snapshot_status = rc_wan_nvram_copy_snapshot(
		previous_snapshot_fields, (unsigned int)previous_snapshot_count,
		wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &previous_transaction);
	if (snapshot_status != 0) {
		logmessage(log_prefix,
			   "%s (%s) cannot snapshot previous IPTV DHCP NVRAM tuple (status=%d)",
			   udhcpc_state, man_ifname, snapshot_status);
		errno = snapshot_status;
		return snapshot_status;
	}
	configured_viptv_mode = 0;
	if (viptv_mode_text[0]) {
		snapshot_status = rc_wan_nvram_parse_int_value(
			viptv_mode_text, &configured_viptv_mode);
		if (snapshot_status != 0)
			goto viptv_identity_failed;
	}
	if (!dhcp_viptv_callback_mode_matches(configured_viptv_mode, 0) ||
	    !viptv_ifname_text[0]) {
		snapshot_status = ENODEV;
		goto viptv_identity_failed;
	}
	snapshot_status = wan_ifname_copy(
		published_viptv_ifname, sizeof(published_viptv_ifname),
		viptv_ifname_text);
	if (snapshot_status != 0)
		goto viptv_identity_failed;
	if (!dhcp_viptv_callback_interface_matches(
		    man_ifname, published_viptv_ifname)) {
		snapshot_status = ENODEV;
		goto viptv_identity_failed;
	}
	if (!dhcp_lease_text_fits_buffer(previous_text[2], sizeof(old_gateway)) ||
	    !dhcp_lease_text_fits_buffer(previous_text[0], sizeof(old_ip)) ||
	    !dhcp_lease_text_fits_buffer(previous_text[1], sizeof(old_mask))) {
		logmessage(log_prefix, "%s (%s) rejected oversized previous IPTV address snapshot", udhcpc_state, man_ifname);
		return ENAMETOOLONG;
	}
	snprintf(old_gateway, sizeof(old_gateway), "%s", previous_text[2]);
	snapshot_status = dhcp_wan_route_transition_old_gateway_snapshot_status(
		old_gateway, 1);
	if (snapshot_status != 0) {
		logmessage(log_prefix,
			   "%s (%s) rejected malformed stored IPTV DHCP gateway (status=%d); preserving previous lease and routes",
			   udhcpc_state, man_ifname, snapshot_status);
		errno = snapshot_status;
		return snapshot_status;
	}
	snprintf(old_ip, sizeof(old_ip), "%s", previous_text[0]);
	snprintf(old_mask, sizeof(old_mask), "%s", previous_text[1]);
	interface_context.ifname = man_ifname;
	is_changed = strcmp(old_ip, ip) != 0;


	dhcp_mtu = 0;
	mtu_seen = 0;
	value = getenv("lease");
	snapshot_status = dhcp_lease_effective_duration_seconds(
		value ? trim_r(value) : NULL, &parsed_value);
	if (snapshot_status != 0) {
		logmessage(log_prefix,
			   "%s (%s) rejected invalid DHCP lease duration (status=%d)",
			   udhcpc_state, man_ifname, snapshot_status);
		errno = snapshot_status;
		return snapshot_status;
	}
	lease_dur = (int)parsed_value;
	value = getenv("mtu");
	mtu_seen = 1;
	if (value)
		value = trim_r(value);
	snapshot_status = dhcp_lease_mtu_option_value(
		value, &dhcp_mtu, &mtu_supported);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;
	if (value && !mtu_supported)
		logmessage(log_prefix, "ignoring invalid DHCP MTU on %s", man_ifname);

	/*
	 * The IPTV/LAN overlap decision requires one coherent LAN subnet.
	 * Separate reads can combine an old address with a newly broadened
	 * netmask while the administrator is changing the LAN configuration.
	 */
	lan_snapshot_fields[0].param_name = "lan_ipaddr";
	lan_snapshot_fields[0].destination = lan_ipaddr_snapshot;
	lan_snapshot_fields[0].destination_size = sizeof(lan_ipaddr_snapshot);
	lan_snapshot_fields[1].param_name = "lan_netmask";
	lan_snapshot_fields[1].destination = lan_netmask_snapshot;
	lan_snapshot_fields[1].destination_size = sizeof(lan_netmask_snapshot);
	lan_config_status = rc_wan_nvram_copy_snapshot(
		lan_snapshot_fields, 2,
		wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &lan_transaction);
	if (lan_config_status != 0) {
		logmessage(log_prefix,
			   "cannot snapshot LAN subnet before IPTV DHCP overlap check on %s (status=%d)",
			   man_ifname, lan_config_status);
		errno = lan_config_status;
		return lan_config_status;
	}
	lan_ip = lan_ipaddr_snapshot;
	lan_nm = lan_netmask_snapshot;

	/* As with WAN, never mutate IPTV state until a future-RENEW retry is
	 * durably represented in the complete marker tuple. */
	publish_status = dhcp_wan_bound_retry_markers_prepare(
		wan_dhcp_retry_marker_write, "manv_");
	if (publish_status != 0) {
		logmessage(log_prefix,
			   "cannot latch IPTV DHCP retry state before applying lease on %s (status=%d); preserving current network state",
			   man_ifname, publish_status);
		errno = publish_status;
		return publish_status;
	}

	i_err = 0;
	overlaps_lan = is_same_subnet2(ip, lan_ip, nm, lan_nm);
	/* Missing or malformed prior metadata is UNKNOWN, never "safe". */
	previous_overlaps_lan = -1;
	if (dhcp_lease_ipv4_host_is_valid(old_ip, old_mask) &&
	    dhcp_lease_ipv4_host_is_valid(lan_ip, lan_nm)) {
		previous_overlaps_lan = is_same_subnet2(
			old_ip, lan_ip, old_mask, lan_nm);
	}
	if (dhcp_wan_bound_overlap_is_rejected_renewal(
		overlaps_lan, is_renew_mode, previous_overlaps_lan)) {
		logmessage(log_prefix,
			   "%s (%s) rejected IPTV DHCP renewal overlapping LAN; preserving last-known-good address, lease and routes (retry remains pending)",
			   udhcpc_state, man_ifname);
		return 0;
	}

	if (overlaps_lan) {
		errno = 0;
		interface_status = wan_dhcp_interface_clear(&interface_context);
		interface_failure_errno = rc_service_start_first_negative_errno(
			0, 0, interface_status, errno);
		if (interface_status != 0) {
			logmessage(log_prefix,
				"failed to clear conflicting IPTV DHCP address on %s (error=%d)",
				man_ifname, interface_status);
			if (interface_failure_errno > 0)
				errno = interface_failure_errno;
			return interface_status;
		}

		i_err = 1;
		logmessage(log_prefix,
			"%s (%s). ERROR! Obtained IP [%s/%s] in LAN subnet [%s/%s]. Need change LAN subnet!",
			udhcpc_state, man_ifname, ip, nm, lan_ip, lan_nm);
	} else {
		/*
		 * Do not publish a lease or discard old routes until the new
		 * interface address is confirmed. Restore the last-known-good
		 * address if either address operation fails.
		 */
		errno = 0;
		interface_status = dhcp_wan_interface_apply(
			old_ip, old_mask, ip, nm, is_changed,
			&wan_dhcp_interface_ops, &interface_context, &rollback_status);
		interface_failure_errno = rc_service_start_first_negative_errno(
			0, 0, interface_status, errno);
		if (interface_status != 0) {
			logmessage(log_prefix,
				"failed to apply IPTV DHCP address on %s (error=%d); preserving previous lease and routes",
				man_ifname, interface_status);
			if (rollback_status != 0)
				logmessage(log_prefix,
					"failed to restore previous IPTV DHCP address on %s (error=%d)",
					man_ifname, rollback_status);
			if (interface_failure_errno > 0)
				errno = interface_failure_errno;
			return interface_status;
		}
	}

	/*
	 * Keep the old IPTV lease as a recoverable unit. If any old route cannot
	 * be removed, restore both its address and route inventory before retry.
	 */
	memset(&route_context, 0, sizeof(route_context));
	route_context.interface_context = &interface_context;
	route_context.prefix = "manv_";
	route_context.old_gateway = old_gateway;
	route_context.old_ip = old_ip;
	route_context.old_mask = old_mask;
	route_context.old_routes = previous_text[3];
	route_context.old_routes_rfc = previous_text[5];
	route_context.old_routes_ms = previous_text[4];
	route_context.route_metric = 10;
	route_context.restore_host_route = 0;
	route_context.allow_direct_gateway = 1;
	route_context.remove_dhcp_routes = 1;
	route_cleanup_status = dhcp_wan_route_transition_apply(
		0, dhcp_wan_route_transition_old_gateway_is_valid_or_direct(old_gateway), 1,
		&wan_dhcp_route_transition_ops, &route_context,
		&route_rollback_status);
	if (route_cleanup_status != 0) {
		logmessage(log_prefix,
			"previous IPTV route teardown incomplete on %s (error=%d); preserving previous lease and route inventory",
			man_ifname, route_cleanup_status);
		if (route_rollback_status != 0)
			logmessage(log_prefix,
				"failed to restore previous IPTV route inventory on %s (error=%d)",
				man_ifname, route_rollback_status);
		wan_dhcp_route_transition_snapshot_release(&route_context);
		errno = route_cleanup_status;
		return route_cleanup_status;
	}

	/*
	 * Publish the new IPTV lease as one checked NVRAM tuple. If a setter or
	 * transaction close fails, restore the old tuple and then restore its
	 * address/routes before allowing udhcpc to retry.
	 */
	snapshot_count = 0;
	snapshot_rollback_status = 0;
	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count, wan_dhcp_viptv_snapshot_params[0],
		ip, previous_text[0]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;
	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count, wan_dhcp_viptv_snapshot_params[1],
		nm, previous_text[1]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;
	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count, wan_dhcp_viptv_snapshot_params[2],
		gw, previous_text[2]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;
	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count, wan_dhcp_viptv_snapshot_params[3],
		rt, previous_text[3]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;
	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count, wan_dhcp_viptv_snapshot_params[4],
		rt_ms, previous_text[4]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;
	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count, wan_dhcp_viptv_snapshot_params[5],
		rt_rfc, previous_text[5]);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;
	if (mtu_seen) {
		snprintf(mtu_text, sizeof(mtu_text), "%d", dhcp_mtu);
		snapshot_status = wan_dhcp_bound_snapshot_add(
			snapshot_values, &snapshot_count,
			wan_dhcp_viptv_snapshot_params[6], mtu_text,
			previous_text[6]);
		if (snapshot_status != 0)
			goto snapshot_publication_failed;
	}
	snapshot_status = wan_dhcp_nvram_state_publish(
		snapshot_values, snapshot_count, &snapshot_rollback_status);
	if (snapshot_status != 0)
		goto snapshot_publication_failed;

	route_setup_status = 0;
	mtu_status = 0;
	if (!i_err) {
		if (wan_dhcp_mtu_is_supported(dhcp_mtu)) {
			errno = 0;
			mtu_status = set_interface_mtu(man_ifname, dhcp_mtu);
			mtu_failure_errno = rc_service_start_first_negative_errno(
				0, mtu_failure_errno, mtu_status, errno);
			if (mtu_status != 0)
				logmessage(log_prefix, "%s (%s) MTU setup incomplete (status=%d)",
					   udhcpc_state, man_ifname, mtu_status);
		}

		logmessage(log_prefix,
			"%s (%s), IP: %s, GW: %s, lease time: %d",
			udhcpc_state, man_ifname, ip, gw, lease_dur);

		if (*rt || *rt_rfc || *rt_ms) {
			errno = 0;
			route_result = add_dhcp_routes(rt, rt_rfc, rt_ms, man_ifname, 0);
			route_failure_errno = rc_service_start_first_negative_errno(
				0, route_failure_errno, route_result, errno);
			route_setup_status = route_status_accumulate(route_setup_status, route_result);
		}

		/* Default route via IPTV gateway (metric 10). */
		if (dhcp_lease_ipv4_is_valid(gw)) {
			errno = 0;
			route_result = route_add(man_ifname, 10, "0.0.0.0", gw, "0.0.0.0");
			route_failure_errno = rc_service_start_first_negative_errno(
				0, route_failure_errno, route_result, errno);
			route_result = route_status_idempotent_add(route_result);
			route_setup_status = route_status_accumulate(route_setup_status, route_result);
			if (route_result != 0)
				logmessage(log_prefix, "failed to add IPTV default route via %s (error=%d)",
					gw, route_result);
		}

		if (route_setup_status != 0)
			logmessage(log_prefix,
				"%s (%s) accepted but route setup is incomplete (error=%d)",
				udhcpc_state, man_ifname, route_setup_status);
		multicast_status = start_igmpproxy(man_ifname);
		if (multicast_status != 0)
			logmessage(log_prefix,
				"%s (%s) multicast startup is incomplete (error=%d)",
				udhcpc_state, man_ifname, multicast_status);
	}

	/* Keep route retry state independent from the IPTV proxy lifecycle. */
	callback_status = dhcp_bound_callback_status(route_setup_status, mtu_status);
	errno = 0;
	publish_status = dhcp_wan_bound_retry_markers_publish(
		i_err, route_setup_status, mtu_status,
		wan_dhcp_retry_marker_write, "manv_");
	publish_failure_errno = rc_service_start_first_negative_errno(
		0, publish_failure_errno, publish_status, errno);
	callback_status = route_status_accumulate(callback_status, publish_status);
	if (publish_status != 0)
		logmessage(log_prefix,
			   "cannot publish complete IPTV DHCP retry-marker tuple (status=%d)",
			   publish_status);

	wan_dhcp_route_transition_snapshot_release(&route_context);
	if (callback_status != 0)
		rc_service_lifecycle_restore_errno(dhcp_bound_callback_errno(
			route_setup_status, route_failure_errno,
			mtu_status, mtu_failure_errno,
			publish_status, publish_failure_errno));
	return callback_status;

snapshot_publication_failed:
	logmessage(log_prefix,
		   "%s (%s) cannot publish complete IPTV DHCP snapshot (status=%d)",
		   udhcpc_state, man_ifname, snapshot_status);
	if (snapshot_rollback_status != 0)
		logmessage(log_prefix,
			   "IPTV DHCP snapshot restoration incomplete on %s (status=%d); replaying the captured pre-transition route snapshot instead of reading possibly mixed NVRAM",
			   man_ifname, snapshot_rollback_status);
	route_rollback_status = 0;
	snapshot_abort_status = dhcp_wan_route_transition_abort_snapshot(
		snapshot_status, &wan_dhcp_route_transition_ops, &route_context,
		&route_rollback_status);
	if (route_rollback_status != 0)
		logmessage(log_prefix,
			   "failed to restore previous IPTV address/routes on %s after snapshot error (status=%d)",
			   man_ifname, route_rollback_status);
	wan_dhcp_route_transition_snapshot_release(&route_context);
	errno = snapshot_abort_status;
	return snapshot_abort_status;
viptv_identity_failed:
	logmessage(log_prefix,
		   "%s (%s) refusing stale IPTV callback because the current mode or published interface changed (status=%d)",
		   udhcpc_state, man_ifname, snapshot_status);
	if (snapshot_status <= 0)
		snapshot_status = EIO;
	errno = snapshot_status;
	return snapshot_status;

}

static int
zcip_bound(char *man_ifname)
{
	char *value, *ip;
	char log_prefix[32];
	const char *udhcpc_state;
	char old_ip[INET_ADDRSTRLEN], old_mask[INET_ADDRSTRLEN];
	char previous_text[WAN_ZCIP_SNAPSHOT_COUNT][WAN_DHCP_BOUND_SNAPSHOT_VALUE_MAX];
	char ifname_key[32], ifname_t_key[32], proto_key[32];
	char manual_mode_key[32], manual_address_key[32];
	char ifname_text[16], ifname_t_text[16], proto_text[32];
	char manual_mode_text[16], manual_address[16];
	char configured_ifname[16], configured_transport_ifname[16];
	char *zeroconf_mask = "255.255.0.0";
	size_t i, snapshot_count, previous_snapshot_count;
	int unit, interface_status, rollback_status, route_setup_status;
	int interface_failure_errno = 0;
	int snapshot_status, snapshot_rollback_status, interface_rollback_status;
	int pppoe_manual_mode = 0, manual_address_valid;
	struct dhcp_lease_nvram_value snapshot_values[WAN_ZCIP_SNAPSHOT_COUNT];
	struct nvram_transaction previous_transaction;
	struct rc_wan_nvram_snapshot_field previous_snapshot_fields[WAN_ZCIP_SNAPSHOT_COUNT + 5];
	struct wan_dhcp_interface_context interface_context;

	snprintf(log_prefix, sizeof(log_prefix), "%s %s Client", "ZeroConf", "WAN");
	udhcpc_state = "bound";

	value = getenv("ip");
	if (!value) {
		logmessage(LOGNAME, "ZeroConf received no address on %s", man_ifname);
		return EINVAL;
	}
	ip = trim_r(value);
	if (!dhcp_lease_ipv4_is_valid(ip)) {
		logmessage(LOGNAME, "ZeroConf rejected invalid address on %s", man_ifname);
		return EINVAL;
	}

	/*
	 * Revalidate the dynamic interface identity in the same snapshot as the
	 * previous ZeroConf lease. The entrypoint check is only a launch-time
	 * fence; this config callback may run after a WAN mode/interface change.
	 */
	unit = get_wan_unit(man_ifname);
	snapshot_status = wan_callback_nvram_key(
		ifname_key, sizeof(ifname_key), unit, "ifname");
	if (snapshot_status == 0)
		snapshot_status = wan_callback_nvram_key(
			ifname_t_key, sizeof(ifname_t_key), unit, "ifname_t");
	if (snapshot_status == 0)
		snapshot_status = wan_callback_nvram_key(
			proto_key, sizeof(proto_key), unit, "proto");
	if (snapshot_status == 0)
		snapshot_status = wan_callback_nvram_key(
			manual_mode_key, sizeof(manual_mode_key), unit, "pppoe_man");
	if (snapshot_status == 0)
		snapshot_status = wan_callback_nvram_key(
			manual_address_key, sizeof(manual_address_key), unit, "man_ipaddr");
	if (snapshot_status != 0) {
		logmessage(LOGNAME,
			   "cannot prepare ZeroConf WAN identity snapshot on %s (status=%d)",
			   man_ifname, snapshot_status);
		errno = snapshot_status;
		return snapshot_status;
	}
	ifname_text[0] = '\0';
	ifname_t_text[0] = '\0';
	proto_text[0] = '\0';
	manual_mode_text[0] = '\0';
	manual_address[0] = '\0';
	configured_ifname[0] = '\0';
	configured_transport_ifname[0] = '\0';

	/* Capture every lease and identity field before any interface mutation. */
	previous_snapshot_count = 0;
	for (i = 0; i < WAN_ZCIP_SNAPSHOT_COUNT; ++i) {
		previous_snapshot_fields[previous_snapshot_count].param_name =
			wan_zcip_snapshot_params[i];
		previous_snapshot_fields[previous_snapshot_count].destination =
			previous_text[i];
		previous_snapshot_fields[previous_snapshot_count].destination_size =
			sizeof(previous_text[i]);
		++previous_snapshot_count;
	}
	previous_snapshot_fields[previous_snapshot_count].param_name = ifname_key;
	previous_snapshot_fields[previous_snapshot_count].destination = ifname_text;
	previous_snapshot_fields[previous_snapshot_count++].destination_size =
		sizeof(ifname_text);
	previous_snapshot_fields[previous_snapshot_count].param_name = ifname_t_key;
	previous_snapshot_fields[previous_snapshot_count].destination = ifname_t_text;
	previous_snapshot_fields[previous_snapshot_count++].destination_size =
		sizeof(ifname_t_text);
	previous_snapshot_fields[previous_snapshot_count].param_name = proto_key;
	previous_snapshot_fields[previous_snapshot_count].destination = proto_text;
	previous_snapshot_fields[previous_snapshot_count++].destination_size =
		sizeof(proto_text);
	previous_snapshot_fields[previous_snapshot_count].param_name = manual_mode_key;
	previous_snapshot_fields[previous_snapshot_count].destination = manual_mode_text;
	previous_snapshot_fields[previous_snapshot_count++].destination_size =
		sizeof(manual_mode_text);
	previous_snapshot_fields[previous_snapshot_count].param_name = manual_address_key;
	previous_snapshot_fields[previous_snapshot_count].destination = manual_address;
	previous_snapshot_fields[previous_snapshot_count++].destination_size =
		sizeof(manual_address);
	snapshot_status = rc_wan_nvram_copy_snapshot(
		previous_snapshot_fields, (unsigned int)previous_snapshot_count,
		wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &previous_transaction);
	if (snapshot_status != 0) {
		logmessage(log_prefix,
			   "%s (%s) cannot snapshot previous ZeroConf WAN NVRAM tuple (status=%d)",
			   udhcpc_state, man_ifname, snapshot_status);
		return snapshot_status;
	}
	if (dhcp_wan_callback_manual_selector_required(proto_text)) {
		snapshot_status = rc_wan_nvram_parse_int_value(
			manual_mode_text, &pppoe_manual_mode);
		if (snapshot_status != 0) {
			logmessage(LOGNAME,
				   "cannot parse ZeroConf WAN manual selector on %s (status=%d)",
				   man_ifname, snapshot_status);
			errno = snapshot_status;
			return snapshot_status;
		}
	}
	manual_address_valid =
		dhcp_wan_manual_endpoint_address_is_valid(manual_address);
	if (ifname_text[0]) {
		snapshot_status = wan_ifname_copy(
			configured_ifname, sizeof(configured_ifname), ifname_text);
		if (snapshot_status != 0)
			goto zero_conf_identity_failed;
	}
	if (ifname_t_text[0]) {
		snapshot_status = wan_ifname_copy(
			configured_transport_ifname,
			sizeof(configured_transport_ifname), ifname_t_text);
		if (snapshot_status != 0)
			goto zero_conf_identity_failed;
	}
	if (!dhcp_wan_callback_mode_matches(
		    proto_text, pppoe_manual_mode, manual_address_valid, 1) ||
	    !dhcp_wan_callback_interface_matches(
		    man_ifname, configured_ifname, configured_transport_ifname)) {
		snapshot_status = ENODEV;
		goto zero_conf_identity_failed;
	}

	if (!dhcp_lease_text_fits_buffer(previous_text[WAN_ZCIP_SNAPSHOT_IPADDR], sizeof(old_ip)) ||
	    !dhcp_lease_text_fits_buffer(previous_text[WAN_ZCIP_SNAPSHOT_NETMASK], sizeof(old_mask))) {
		logmessage(LOGNAME, "ZeroConf rejected oversized previous WAN address snapshot on %s", man_ifname);
		return ENAMETOOLONG;
	}
	snprintf(old_ip, sizeof(old_ip), "%s",
		 previous_text[WAN_ZCIP_SNAPSHOT_IPADDR]);
	snprintf(old_mask, sizeof(old_mask), "%s",
		 previous_text[WAN_ZCIP_SNAPSHOT_NETMASK]);

	snapshot_status = dhcp_wan_route_transition_zero_conf_previous_state_status(
		previous_text[WAN_ZCIP_SNAPSHOT_GATEWAY],
		previous_text[WAN_ZCIP_SNAPSHOT_DNS],
		previous_text[WAN_ZCIP_SNAPSHOT_ROUTES],
		previous_text[WAN_ZCIP_SNAPSHOT_ROUTES_MS],
		previous_text[WAN_ZCIP_SNAPSHOT_ROUTES_RFC]);
	if (snapshot_status != 0) {
		logmessage(log_prefix,
			   "%s (%s) refusing ZeroConf takeover while prior DHCP route metadata remains (status=%d)",
			   udhcpc_state, man_ifname, snapshot_status);
		errno = snapshot_status;
		return snapshot_status;
	}

	interface_context.ifname = man_ifname;
	errno = 0;
	interface_status = dhcp_wan_interface_apply(old_ip, old_mask, ip, zeroconf_mask, 1,
		&wan_dhcp_interface_ops, &interface_context, &rollback_status);
	interface_failure_errno = rc_service_start_first_negative_errno(
		0, 0, interface_status, errno);
	if (interface_status != 0) {
		logmessage(LOGNAME, "failed to apply ZeroConf address on %s (error=%d)", man_ifname, interface_status);
		if (rollback_status != 0)
			logmessage(LOGNAME, "failed to restore previous ZeroConf WAN address on %s (error=%d)", man_ifname, rollback_status);
		if (interface_failure_errno > 0)
			errno = interface_failure_errno;
		return interface_status;
	}

	/*
	 * Commit the address, empty gateway/DNS and mask together. If the NVRAM
	 * transaction fails, restore the previous interface address before the
	 * MAN route setup can observe a mixed lease.
	 */
	snapshot_count = 0;
	snapshot_rollback_status = 0;
	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count, wan_zcip_snapshot_params[WAN_ZCIP_SNAPSHOT_NETMASK],
		zeroconf_mask, previous_text[WAN_ZCIP_SNAPSHOT_NETMASK]);
	if (snapshot_status == 0)
		snapshot_status = wan_dhcp_bound_snapshot_add(
			snapshot_values, &snapshot_count, wan_zcip_snapshot_params[WAN_ZCIP_SNAPSHOT_GATEWAY],
			"", previous_text[WAN_ZCIP_SNAPSHOT_GATEWAY]);
	if (snapshot_status == 0)
		snapshot_status = wan_dhcp_bound_snapshot_add(
			snapshot_values, &snapshot_count, wan_zcip_snapshot_params[WAN_ZCIP_SNAPSHOT_DNS],
			"", previous_text[WAN_ZCIP_SNAPSHOT_DNS]);
	if (snapshot_status == 0)
		snapshot_status = wan_dhcp_bound_snapshot_add(
			snapshot_values, &snapshot_count, wan_zcip_snapshot_params[WAN_ZCIP_SNAPSHOT_IPADDR],
			ip, previous_text[WAN_ZCIP_SNAPSHOT_IPADDR]);
	if (snapshot_status == 0)
		snapshot_status = wan_dhcp_nvram_state_publish(
			snapshot_values, snapshot_count, &snapshot_rollback_status);
	if (snapshot_status != 0) {
		logmessage(LOGNAME,
			   "cannot publish complete ZeroConf WAN snapshot on %s (status=%d)",
			   man_ifname, snapshot_status);
		interface_rollback_status = dhcp_wan_interface_restore_previous(
			old_ip, old_mask, &wan_dhcp_interface_ops, &interface_context);
		if (interface_rollback_status != 0)
			logmessage(LOGNAME,
				   "failed to restore previous ZeroConf WAN address on %s (error=%d)",
				   man_ifname, interface_rollback_status);
		if (snapshot_rollback_status != 0)
			logmessage(LOGNAME,
				   "ZeroConf WAN NVRAM snapshot restoration incomplete on %s (status=%d)",
				   man_ifname, snapshot_rollback_status);
		return snapshot_status;
	}

	route_setup_status = man_up_internal(man_ifname, unit, 0, NULL);
	if (route_setup_status != 0)
		logmessage(LOGNAME, "ZeroConf address on %s is active but MAN route setup is incomplete (error=%d)", man_ifname, route_setup_status);
	/* A live link-local address is monitorable; route setup can be retried separately. */
	return 0;

zero_conf_identity_failed:
	logmessage(LOGNAME,
		   "refusing stale ZeroConf WAN callback on %s because current interface identity or mode does not match (status=%d)",
		   man_ifname, snapshot_status);
	errno = snapshot_status > 0 ? snapshot_status : EIO;
	return snapshot_status > 0 ? snapshot_status : EIO;
}

static int
zcip_viptv_bound(char *man_ifname)
{
	char *value, *ip;
	char log_prefix[32];
	const char *udhcpc_state;
	char old_ip[INET_ADDRSTRLEN], old_mask[INET_ADDRSTRLEN];
	char previous_text[WAN_ZCIP_VIPTV_SNAPSHOT_COUNT][WAN_DHCP_BOUND_SNAPSHOT_VALUE_MAX];
	char viptv_mode_text[32], viptv_ifname_text[24], published_viptv_ifname[24];
	char *zeroconf_mask = "255.255.0.0";
	size_t i, snapshot_count, previous_snapshot_count;
	int interface_status, rollback_status;
	int interface_failure_errno = 0;
	int snapshot_status, snapshot_rollback_status, interface_rollback_status;
	int multicast_status, configured_viptv_mode;
	struct dhcp_lease_nvram_value snapshot_values[WAN_ZCIP_VIPTV_SNAPSHOT_COUNT];
	struct nvram_transaction previous_transaction;
	struct rc_wan_nvram_snapshot_field previous_snapshot_fields[WAN_ZCIP_VIPTV_SNAPSHOT_COUNT + 2];
	struct wan_dhcp_interface_context interface_context;

	snprintf(log_prefix, sizeof(log_prefix), "%s %s Client", "ZeroConf", "IPTV");
	udhcpc_state = "bound";

	value = getenv("ip");
	if (!value) {
		logmessage(LOGNAME, "ZeroConf IPTV received no address on %s", man_ifname);
		return EINVAL;
	}
	ip = trim_r(value);
	if (!dhcp_lease_ipv4_is_valid(ip)) {
		logmessage(LOGNAME, "ZeroConf IPTV rejected invalid address on %s", man_ifname);
		return EINVAL;
	}

	previous_snapshot_count = 0;
	for (i = 0; i < WAN_ZCIP_VIPTV_SNAPSHOT_COUNT; ++i) {
		previous_snapshot_fields[previous_snapshot_count].param_name =
			wan_zcip_viptv_snapshot_params[i];
		previous_snapshot_fields[previous_snapshot_count].destination =
			previous_text[i];
		previous_snapshot_fields[previous_snapshot_count].destination_size =
			sizeof(previous_text[i]);
		++previous_snapshot_count;
	}
	viptv_mode_text[0] = '\0';
	viptv_ifname_text[0] = '\0';
	published_viptv_ifname[0] = '\0';
	previous_snapshot_fields[previous_snapshot_count].param_name = "viptv_mode";
	previous_snapshot_fields[previous_snapshot_count].destination = viptv_mode_text;
	previous_snapshot_fields[previous_snapshot_count++].destination_size =
		sizeof(viptv_mode_text);
	previous_snapshot_fields[previous_snapshot_count].param_name = "viptv_ifname";
	previous_snapshot_fields[previous_snapshot_count].destination = viptv_ifname_text;
	previous_snapshot_fields[previous_snapshot_count++].destination_size =
		sizeof(viptv_ifname_text);
	snapshot_status = rc_wan_nvram_copy_snapshot(
		previous_snapshot_fields, (unsigned int)previous_snapshot_count,
		wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &previous_transaction);
	if (snapshot_status != 0) {
		logmessage(log_prefix,
			   "%s (%s) cannot snapshot previous ZeroConf IPTV NVRAM tuple (status=%d)",
			   udhcpc_state, man_ifname, snapshot_status);
		return snapshot_status;
	}
	configured_viptv_mode = 0;
	if (viptv_mode_text[0]) {
		snapshot_status = rc_wan_nvram_parse_int_value(
			viptv_mode_text, &configured_viptv_mode);
		if (snapshot_status != 0)
			goto viptv_identity_failed;
	}
	if (!dhcp_viptv_callback_mode_matches(configured_viptv_mode, 1) ||
	    !viptv_ifname_text[0]) {
		snapshot_status = ENODEV;
		goto viptv_identity_failed;
	}
	snapshot_status = wan_ifname_copy(
		published_viptv_ifname, sizeof(published_viptv_ifname),
		viptv_ifname_text);
	if (snapshot_status != 0)
		goto viptv_identity_failed;
	if (!dhcp_viptv_callback_interface_matches(
		    man_ifname, published_viptv_ifname)) {
		snapshot_status = ENODEV;
		goto viptv_identity_failed;
	}
	if (!dhcp_lease_text_fits_buffer(previous_text[WAN_ZCIP_VIPTV_SNAPSHOT_IPADDR], sizeof(old_ip)) ||
	    !dhcp_lease_text_fits_buffer(previous_text[WAN_ZCIP_VIPTV_SNAPSHOT_NETMASK], sizeof(old_mask))) {
		logmessage(LOGNAME, "ZeroConf rejected oversized previous IPTV address snapshot on %s", man_ifname);
		return ENAMETOOLONG;
	}
	snprintf(old_ip, sizeof(old_ip), "%s",
		 previous_text[WAN_ZCIP_VIPTV_SNAPSHOT_IPADDR]);
	snprintf(old_mask, sizeof(old_mask), "%s",
		 previous_text[WAN_ZCIP_VIPTV_SNAPSHOT_NETMASK]);

	snapshot_status = dhcp_wan_route_transition_zero_conf_previous_state_status(
		previous_text[WAN_ZCIP_VIPTV_SNAPSHOT_GATEWAY],
		"", previous_text[WAN_ZCIP_VIPTV_SNAPSHOT_ROUTES],
		previous_text[WAN_ZCIP_VIPTV_SNAPSHOT_ROUTES_MS],
		previous_text[WAN_ZCIP_VIPTV_SNAPSHOT_ROUTES_RFC]);
	if (snapshot_status != 0) {
		logmessage(log_prefix,
			   "%s (%s) refusing ZeroConf IPTV takeover while prior DHCP route metadata remains (status=%d)",
			   udhcpc_state, man_ifname, snapshot_status);
		errno = snapshot_status;
		return snapshot_status;
	}

	interface_context.ifname = man_ifname;
	errno = 0;
	interface_status = dhcp_wan_interface_apply(old_ip, old_mask, ip, zeroconf_mask, 1,
		&wan_dhcp_interface_ops, &interface_context, &rollback_status);
	interface_failure_errno = rc_service_start_first_negative_errno(
		0, 0, interface_status, errno);
	if (interface_status != 0) {
		logmessage(LOGNAME, "failed to apply ZeroConf IPTV address on %s (error=%d)", man_ifname, interface_status);
		if (rollback_status != 0)
			logmessage(LOGNAME, "failed to restore previous ZeroConf IPTV address on %s (error=%d)", man_ifname, rollback_status);
		if (interface_failure_errno > 0)
			errno = interface_failure_errno;
		return interface_status;
	}

	snapshot_count = 0;
	snapshot_rollback_status = 0;
	snapshot_status = wan_dhcp_bound_snapshot_add(
		snapshot_values, &snapshot_count, wan_zcip_viptv_snapshot_params[WAN_ZCIP_VIPTV_SNAPSHOT_NETMASK],
		zeroconf_mask, previous_text[WAN_ZCIP_VIPTV_SNAPSHOT_NETMASK]);
	if (snapshot_status == 0)
		snapshot_status = wan_dhcp_bound_snapshot_add(
			snapshot_values, &snapshot_count, wan_zcip_viptv_snapshot_params[WAN_ZCIP_VIPTV_SNAPSHOT_GATEWAY],
			"", previous_text[WAN_ZCIP_VIPTV_SNAPSHOT_GATEWAY]);
	if (snapshot_status == 0)
		snapshot_status = wan_dhcp_bound_snapshot_add(
			snapshot_values, &snapshot_count, wan_zcip_viptv_snapshot_params[WAN_ZCIP_VIPTV_SNAPSHOT_IPADDR],
			ip, previous_text[WAN_ZCIP_VIPTV_SNAPSHOT_IPADDR]);
	if (snapshot_status == 0)
		snapshot_status = wan_dhcp_nvram_state_publish(
			snapshot_values, snapshot_count, &snapshot_rollback_status);
	if (snapshot_status != 0) {
		logmessage(LOGNAME,
			   "cannot publish complete ZeroConf IPTV snapshot on %s (status=%d)",
			   man_ifname, snapshot_status);
		interface_rollback_status = dhcp_wan_interface_restore_previous(
			old_ip, old_mask, &wan_dhcp_interface_ops, &interface_context);
		if (interface_rollback_status != 0)
			logmessage(LOGNAME,
				   "failed to restore previous ZeroConf IPTV address on %s (error=%d)",
				   man_ifname, interface_rollback_status);
		if (snapshot_rollback_status != 0)
			logmessage(LOGNAME,
				   "ZeroConf IPTV NVRAM snapshot restoration incomplete on %s (status=%d)",
				   man_ifname, snapshot_rollback_status);
		return snapshot_status;
	}
	multicast_status = start_igmpproxy(man_ifname);
	if (multicast_status != 0)
		logmessage(log_prefix,
			   "ZeroConf IPTV address on %s is active but multicast startup is incomplete (status=%d)",
			   man_ifname, multicast_status);
	/* Multicast startup does not decide whether the link-local address is owned. */
	return 0;
viptv_identity_failed:
	logmessage(log_prefix,
		   "%s (%s) refusing stale IPTV callback because the current mode or published interface changed (status=%d)",
		   udhcpc_state, man_ifname, snapshot_status);
	if (snapshot_status <= 0)
		snapshot_status = EIO;
	errno = snapshot_status;
	return snapshot_status;

}

static int
wan_dhcp_nvram_transaction_set(void *opaque, const char *name,
			       const char *value)
{
	struct nvram_transaction *transaction =
		(struct nvram_transaction *)opaque;
	int result;

	if (!transaction || !name || !value)
		return EINVAL;
	errno = 0;
	result = nvram_transaction_set(transaction, name, (char *)value, 1);
	if (result < 0)
		return errno ? errno : EIO;
	return result;
}

static int
wan_dhcp_nvram_restore_values(
	const struct dhcp_lease_nvram_value *values, size_t count,
	const char *const *expected_current_values, int *rollback_status)
{
	struct nvram_transaction transaction;
	int status, end_status, restore_attempted = 0, restore_detail = 0;

	if (rollback_status)
		*rollback_status = 0;
	if (!values || count == 0 ||
	    count > WAN_DHCP_BOUND_SNAPSHOT_COUNT || !expected_current_values)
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
		wan_dhcp_nvram_transaction_get_value,
		wan_dhcp_nvram_transaction_set, &transaction,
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
wan_dhcp_nvram_state_publish(
	const struct dhcp_lease_nvram_value *values, size_t count,
	int *rollback_status)
{
	struct nvram_transaction transaction;
	char current_text[WAN_DHCP_BOUND_SNAPSHOT_COUNT]
		[WAN_DHCP_BOUND_SNAPSHOT_VALUE_MAX];
	const char *current_values[WAN_DHCP_BOUND_SNAPSHOT_COUNT];
	int status, end_status, recovery_status, recovery_detail = 0;
	int publish_attempted = 0, publish_rollback_status = 0;
	int snapshot_status = 0;

	if (rollback_status)
		*rollback_status = 0;
	if (!values || count == 0 || count > WAN_DHCP_BOUND_SNAPSHOT_COUNT)
		return EINVAL;
	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0)
		return errno ? errno : EIO;
	status = dhcp_lease_nvram_publish_if_current(
		values, count, wan_dhcp_nvram_transaction_get_value,
		wan_dhcp_nvram_transaction_set, &transaction,
		&publish_attempted, &publish_rollback_status);
	if (publish_attempted) {
		/* Capture the exact partial-compensation result before releasing lock. */
		snapshot_status = dhcp_lease_nvram_snapshot_copy(
			values, count, wan_dhcp_nvram_transaction_get_value,
			&transaction, &current_text[0][0],
			sizeof(current_text[0]), current_values);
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
			logmessage(LOGNAME,
				   "cannot snapshot failed WAN DHCP NVRAM tuple for guarded recovery (status=%d)",
				   snapshot_status);
		} else {
			/* Retry only the exact partial tuple while it remains unchanged. */
			recovery_status = wan_dhcp_nvram_restore_values(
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

static int
wan_dhcp_bound_snapshot_add(struct dhcp_lease_nvram_value *values,
			    size_t *count, const char *name,
			    const char *value, const char *previous_value)
{
	if (!values || !count || *count >= WAN_DHCP_BOUND_SNAPSHOT_COUNT ||
	    !name || !name[0] || !value || !previous_value)
		return EINVAL;

	values[*count].name = name;
	values[*count].value = value;
	values[*count].previous_value = previous_value;
	++*count;
	return 0;
}


static int
wan_dhcp_nvram_publish_values(const char *const *names,
			      const char *const *new_values, size_t count)
{
	struct nvram_transaction transaction;
	struct dhcp_lease_nvram_value snapshot_values[WAN_DHCP_BOUND_SNAPSHOT_COUNT];
	char previous_values[WAN_DHCP_BOUND_SNAPSHOT_COUNT][WAN_DHCP_BOUND_SNAPSHOT_VALUE_MAX];
	char current_text[WAN_DHCP_BOUND_SNAPSHOT_COUNT][WAN_DHCP_BOUND_SNAPSHOT_VALUE_MAX];
	const char *current_values[WAN_DHCP_BOUND_SNAPSHOT_COUNT];
	char *previous_value;
	size_t i, snapshot_count = 0;
	int status = 0, read_status, end_status, snapshot_status = 0;
	int rollback_status = 0, recovery_status, recovery_detail = 0;
	int publish_attempted = 0;

	if (!names || !new_values || count == 0 ||
	    count > WAN_DHCP_BOUND_SNAPSHOT_COUNT)
		return EINVAL;
	for (i = 0; i < count; ++i) {
		if (!names[i] || !names[i][0] || !new_values[i])
			return EINVAL;
	}

	/*
	 * Read the prior tuple and publish/compensate it under the same exclusive
	 * lease. Separate nvram_safe_get() calls could snapshot different writers'
	 * states, then restore stale values over a newer committed lease.
	 */
	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0)
		return errno ? errno : EIO;

	for (i = 0; i < count; ++i) {
		previous_value = NULL;
		errno = 0;
		read_status = nvram_transaction_get(
			&transaction, names[i], &previous_value);
		if (read_status < 0) {
			status = errno ? errno : EIO;
			break;
		}
		if (read_status == 0 || !previous_value)
			previous_value = "";
		if (!dhcp_lease_text_fits_buffer(
			    previous_value, sizeof(previous_values[i]))) {
			logmessage(LOGNAME,
				   "IPTV deconfig rejected oversized prior NVRAM field %s",
				   names[i]);
			status = ENAMETOOLONG;
			break;
		}
		snprintf(previous_values[i], sizeof(previous_values[i]), "%s",
			 previous_value);
		status = wan_dhcp_bound_snapshot_add(
			snapshot_values, &snapshot_count, names[i], new_values[i],
			previous_values[i]);
		if (status != 0)
			break;
	}

	if (status == 0) {
		publish_attempted = 1;
		status = dhcp_lease_nvram_publish(
			snapshot_values, snapshot_count,
			wan_dhcp_nvram_transaction_set, &transaction,
			&rollback_status);
	}
	if (publish_attempted) {
		/* Record exact compensation state before a newer writer can commit. */
		snapshot_status = dhcp_lease_nvram_snapshot_copy(
			snapshot_values, snapshot_count,
			wan_dhcp_nvram_transaction_get_value, &transaction,
			&current_text[0][0], sizeof(current_text[0]), current_values);
	}

	errno = 0;
	if (nvram_transaction_end(&transaction) != 0) {
		end_status = errno ? errno : EIO;
		if (status == 0)
			status = end_status;
		else if (rollback_status == 0)
			rollback_status = end_status;
	}

	if (publish_attempted && status != 0) {
		if (snapshot_status != 0) {
			recovery_status = snapshot_status;
			logmessage(LOGNAME,
				   "cannot snapshot IPTV NVRAM tuple for guarded recovery (status=%d)",
				   snapshot_status);
		} else {
			/* Restore only if the observed post-compensation tuple is unchanged. */
			recovery_status = wan_dhcp_nvram_restore_values(
				snapshot_values, snapshot_count, current_values,
				&recovery_detail);
		}
		rollback_status = recovery_status != 0 ?
			(recovery_detail != 0 ? recovery_detail : recovery_status) : 0;
	}
	if (status != 0)
		logmessage(LOGNAME,
			   "IPTV NVRAM snapshot publication failed (status=%d, rollback=%d)",
			   status, rollback_status);
	return status;
}


static int
wan_dhcp_renew_lan_overlap_status(char *lease_ip, char *lease_netmask,
                                  int *overlaps_lan)
{
	char lan_ipaddr[INET_ADDRSTRLEN];
	char lan_netmask[INET_ADDRSTRLEN];
	struct rc_wan_nvram_snapshot_field fields[2];
	struct nvram_transaction transaction;
	int status;

	if (!lease_ip || !lease_netmask || !overlaps_lan)
		return EINVAL;
	*overlaps_lan = 0;

	fields[0].param_name = "lan_ipaddr";
	fields[0].destination = lan_ipaddr;
	fields[0].destination_size = sizeof(lan_ipaddr);
	fields[1].param_name = "lan_netmask";
	fields[1].destination = lan_netmask;
	fields[1].destination_size = sizeof(lan_netmask);
	status = rc_wan_nvram_copy_snapshot(
		fields, 2, wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &transaction);
	if (status != 0)
		return status;

	if (!dhcp_lease_ipv4_host_is_valid(lease_ip, lease_netmask) ||
	    !dhcp_lease_ipv4_host_is_valid(lan_ipaddr, lan_netmask))
		return EINVAL;

	*overlaps_lan = is_same_subnet2(
		lease_ip, lan_ipaddr, lease_netmask, lan_netmask);
	return 0;
}


static int
udhcpc_renew(char *wan_ifname)
{
	char *value, *lease_ip, *lease_netmask;
	const char *lease_dns, *lease_wins, *lease_domain;
	const char *lease_routes_effective, *lease_routes_ms, *lease_routes_ms_effective, *lease_routes_rfc;
	char prefix[16], log_prefix[32];
	char key_dns[32], key_domain[32], key_wins[32], key_lease[32];
	char lease_text[16], gateway_buf[INET_ADDRSTRLEN];
	char dltime_name[32], dltime_text[16];
	const char *dltime_names[1], *dltime_values[1];
	unsigned int parsed_value;
	size_t renew_count = 0;
	int unit, is_man, resolver_changed = 0;
	int modem_unit_id = 0, wan_proto = 0, identity_status;
	int nvram_status, rollback_status = 0;
	int lan_overlap_status, overlaps_lan;
	int lease_snapshot_status, lease_publish_status = 0;
	int lease_error = 0, route_error = 0, mtu_error = 0, retry_required = 0;
	int lease_error_read_status, route_error_read_status, mtu_error_read_status;
	int stored_mtu = DHCP_LEASE_DEFAULT_MTU, dhcp_mtu, mtu_supported, mtu_changed;
	int dltime_length, optional_value_valid, previous_optional_value_valid;
	struct dhcp_lease_nvram_value renew_values[4];
	struct wan_dhcp_renew_nvram_state previous_state;

	unit = get_wan_unit(wan_ifname);
	identity_status = wan_modem_identity_snapshot_status(
		wan_ifname, unit, USB_MODEM_WAN_IDENTITY_DHCP_CALLBACK,
		&modem_unit_id, &wan_proto, &is_man);
	if (identity_status != 0) {
		logmessage(LOGNAME,
			   "refusing DHCP renew callback on %s because WAN identity snapshot cannot be read (status=%d)",
			   wan_ifname, identity_status);
		errno = identity_status;
		return identity_status;
	}
	if (is_man) {
		strcpy(prefix, "wanx_");
	} else {
		snprintf(prefix, sizeof(prefix), "wan%d_", unit);
		/* Capture time but defer publication until renewal validation succeeds. */
		dltime_length = snprintf(dltime_text, sizeof(dltime_text),
					 "%ld", uptime());
		if (dltime_length < 0)
			return errno ? errno : EIO;
		if ((size_t)dltime_length >= sizeof(dltime_text))
			return EOVERFLOW;
	}
	snprintf(log_prefix, sizeof(log_prefix), "%s %s Client", "DHCP", (is_man) ? "MAN" : "WAN");

	lease_snapshot_status = wan_dhcp_renew_state_snapshot(
		prefix, 1, &previous_state);
	if (lease_snapshot_status != 0) {
		logmessage(LOGNAME,
			   "cannot snapshot previous DHCP lease state on %s (status=%d)",
			   wan_ifname, lease_snapshot_status);
		return lease_snapshot_status;
	}
	lease_error_read_status = rc_wan_nvram_parse_int_value(
		previous_state.lease_error, &lease_error);
	route_error_read_status = rc_wan_nvram_parse_int_value(
		previous_state.route_error, &route_error);
	mtu_error_read_status = rc_wan_nvram_parse_int_value(
		previous_state.mtu_error, &mtu_error);
	nvram_status = dhcp_wan_bound_retry_decide(
		lease_error_read_status, route_error_read_status,
		mtu_error_read_status, lease_error, route_error, mtu_error,
		&retry_required);
	if (nvram_status != 0) {
		logmessage(LOGNAME,
			   "cannot verify previous DHCP retry state on %s (status=%d)",
			   wan_ifname, nvram_status);
		return nvram_status;
	}
	if (retry_required) {
		logmessage(log_prefix,
			   "retrying DHCP lease/address/route/MTU application on %s (lease_error=%d, route_error=%d, mtu_error=%d)",
			   wan_ifname, lease_error, route_error, mtu_error);
		return udhcpc_bound(wan_ifname, 1);
	}

#if defined (USE_IPV6)
	{
		int sixrd_changed = 0;

		value = getenv("ip6rd");
		nvram_status = wan6_sixrd_dhcp_option_changed_status(
			value, prefix, &sixrd_changed);
		if (nvram_status != 0) {
			logmessage(log_prefix,
				   "cannot compare DHCP 6rd renewal configuration on %s (status=%d)",
				   wan_ifname, nvram_status);
			return nvram_status;
		}
		if (sixrd_changed) {
			logmessage(log_prefix,
				   "DHCP 6rd configuration changed on %s; reapplying lease and WAN IPv6 state",
				   wan_ifname);
			return udhcpc_bound(wan_ifname, 1);
		}
	}
#endif

	value = getenv("subnet");
	lease_netmask = value ? trim_r(value) : "";
	if (dhcp_lease_required_option_is_missing_or_changed(
		previous_state.netmask, value ? lease_netmask : NULL))
		return udhcpc_bound(wan_ifname, 1);
	value = getenv("ip");
	lease_ip = value ? trim_r(value) : "";
	if (dhcp_lease_required_option_is_missing_or_changed(
		previous_state.ipaddr, value ? lease_ip : NULL))
		return udhcpc_bound(wan_ifname, 1);

	/*
	 * LAN may have been reconfigured while the WAN lease stayed unchanged.
	 * Re-check that relationship on every fast-path renewal; a newly
	 * overlapping active address must enter BOUND so it can be withdrawn.
	 */
	lan_overlap_status = wan_dhcp_renew_lan_overlap_status(
		lease_ip, lease_netmask, &overlaps_lan);
	if (lan_overlap_status != 0) {
		logmessage(log_prefix,
			   "cannot verify LAN subnet before WAN DHCP renewal on %s (status=%d)",
			   wan_ifname, lan_overlap_status);
		errno = lan_overlap_status;
		return lan_overlap_status;
	}
	if (overlaps_lan) {
		logmessage(log_prefix,
			   "LAN subnet now overlaps the active WAN DHCP lease on %s; forcing lease reconciliation",
			   wan_ifname);
		return udhcpc_bound(wan_ifname, 1);
	}

	/* Changed route options must re-run WAN setup after removing old routes. */
	lease_routes_rfc = safe_getenv("staticroutes");
	if (lease_routes_rfc && !dhcp_lease_route_text_is_safe(lease_routes_rfc))
		return udhcpc_bound(wan_ifname, 1);
	if (!dhcp_lease_route_text_snapshot_matches(
		    previous_state.routes_rfc,
		    lease_routes_rfc ? lease_routes_rfc : ""))
		return udhcpc_bound(wan_ifname, 1);
	value = safe_getenv("msstaticroutes");
	lease_routes_ms = value;
	lease_routes_ms_effective = dhcp_lease_effective_ms_route_list(
		lease_routes_rfc != NULL, value);
	if (!lease_routes_rfc && value && !dhcp_lease_route_text_is_safe(value))
		return udhcpc_bound(wan_ifname, 1);
	if (!dhcp_lease_route_text_snapshot_matches(
		    previous_state.routes_ms, lease_routes_ms_effective))
		return udhcpc_bound(wan_ifname, 1);
	value = safe_getenv("routes");
	lease_routes_effective = dhcp_lease_effective_legacy_route_list(
		lease_routes_rfc != NULL || lease_routes_ms != NULL, value);
	if (!lease_routes_rfc && !lease_routes_ms && value &&
	    !dhcp_lease_route_text_is_safe(value))
		return udhcpc_bound(wan_ifname, 1);
	if (!dhcp_lease_route_text_snapshot_matches(
		    previous_state.routes, lease_routes_effective))
		return udhcpc_bound(wan_ifname, 1);
	value = getenv("router");
	nvram_status = dhcp_lease_gateway_option_select(
		value ? trim_r(value) : NULL, lease_routes_rfc, lease_routes_ms,
		gateway_buf, sizeof(gateway_buf));
	if (nvram_status != 0 ||
	    strcmp(previous_state.gateway, gateway_buf) != 0)
		return udhcpc_bound(wan_ifname, 1);
	value = getenv("mtu");
	if (value)
		value = trim_r(value);
	nvram_status = dhcp_lease_mtu_option_value(
		value, &dhcp_mtu, &mtu_supported);
	if (nvram_status != 0) {
		logmessage(log_prefix,
			   "cannot determine current DHCP MTU on %s (status=%d)",
			   wan_ifname, nvram_status);
		return nvram_status;
	}
	if (value && !mtu_supported)
		logmessage(log_prefix, "ignoring invalid DHCP MTU on %s", wan_ifname);
	stored_mtu = DHCP_LEASE_DEFAULT_MTU;
	if (previous_state.mtu[0]) {
		nvram_status = rc_wan_nvram_parse_int_value(
			previous_state.mtu, &stored_mtu);
		if (nvram_status != 0) {
			logmessage(log_prefix,
				   "cannot parse stored DHCP MTU on %s (status=%d)",
				   wan_ifname, nvram_status);
			return nvram_status;
		}
	}
	nvram_status = dhcp_lease_mtu_should_reapply(
		stored_mtu, previous_state.mtu[0] != '\0',
		dhcp_mtu, &mtu_changed);
	if (nvram_status != 0)
		return nvram_status;
	if (mtu_changed)
		return udhcpc_bound(wan_ifname, 1);

	snprintf(key_dns, sizeof(key_dns), "%sdns", prefix);
	snprintf(key_domain, sizeof(key_domain), "%sdomain", prefix);
	snprintf(key_wins, sizeof(key_wins), "%swins", prefix);
	snprintf(key_lease, sizeof(key_lease), "%slease", prefix);

	value = getenv("dns");
	lease_dns = value ? trim_r(value) : NULL;
	optional_value_valid = lease_dns &&
		dhcp_lease_ipv4_list_is_valid(lease_dns, 255, 16, 1);
	previous_optional_value_valid = dhcp_lease_ipv4_list_is_valid(
		previous_state.dns, 255, 16, 1);
	if (lease_dns && !optional_value_valid)
		logmessage(log_prefix, "ignoring invalid DHCP DNS list on %s", wan_ifname);
	lease_dns = dhcp_lease_optional_value_select(
		lease_dns, previous_state.dns,
		optional_value_valid, previous_optional_value_valid);
	if (strcmp(previous_state.dns, lease_dns) != 0) {
		renew_values[renew_count].name = key_dns;
		renew_values[renew_count].value = lease_dns;
		renew_values[renew_count].previous_value = previous_state.dns;
		++renew_count;
		resolver_changed = 1;
	}

	value = getenv("domain");
	lease_domain = value ? trim_r(value) : NULL;
	optional_value_valid = !lease_domain || !*lease_domain ||
		dnsmasq_valid_server_domain(lease_domain);
	previous_optional_value_valid = !previous_state.domain[0] ||
		dnsmasq_valid_server_domain(previous_state.domain);
	if (lease_domain && !optional_value_valid)
		logmessage(log_prefix, "ignoring invalid DHCP domain on %s", wan_ifname);
	lease_domain = dhcp_lease_optional_value_select(
		lease_domain, previous_state.domain,
		optional_value_valid, previous_optional_value_valid);
	if (strcmp(previous_state.domain, lease_domain) != 0) {
		renew_values[renew_count].name = key_domain;
		renew_values[renew_count].value = lease_domain;
		renew_values[renew_count].previous_value = previous_state.domain;
		++renew_count;
		resolver_changed = 1;
	}

	value = getenv("wins");
	lease_wins = value ? trim_r(value) : NULL;
	optional_value_valid = lease_wins &&
		dhcp_lease_ipv4_list_is_valid(lease_wins, 255, 16, 1);
	previous_optional_value_valid = dhcp_lease_ipv4_list_is_valid(
		previous_state.wins, 255, 16, 1);
	if (lease_wins && !optional_value_valid)
		logmessage(log_prefix, "ignoring invalid DHCP WINS list on %s", wan_ifname);
	lease_wins = dhcp_lease_optional_value_select(
		lease_wins, previous_state.wins,
		optional_value_valid, previous_optional_value_valid);
	if (strcmp(previous_state.wins, lease_wins) != 0) {
		renew_values[renew_count].name = key_wins;
		renew_values[renew_count].value = lease_wins;
		renew_values[renew_count].previous_value = previous_state.wins;
		++renew_count;
	}

	/*
	 * BusyBox starts a one-hour lease timer when option 51 is omitted.
	 * Publish that same effective duration instead of retaining a stale
	 * value from the previous lease. Reject malformed present values just
	 * as the initial bound callback does.
	 */
	value = getenv("lease");
	if (value)
		value = trim_r(value);
	nvram_status = dhcp_lease_effective_duration_seconds(value, &parsed_value);
	if (nvram_status != 0) {
		logmessage(log_prefix,
			   "rejecting invalid DHCP lease duration on %s (status=%d)",
			   wan_ifname, nvram_status);
		return nvram_status;
	}
	snprintf(lease_text, sizeof(lease_text), "%u", parsed_value);
	if (strcmp(previous_state.lease, lease_text) != 0) {
		renew_values[renew_count].name = key_lease;
		renew_values[renew_count].value = lease_text;
		renew_values[renew_count].previous_value = previous_state.lease;
		++renew_count;
	}

	if (renew_count != 0) {
		lease_publish_status = wan_dhcp_nvram_state_publish(
			renew_values, renew_count, &rollback_status);
		if (lease_publish_status != 0) {
			logmessage(log_prefix,
				   "cannot publish complete DHCP renewal option snapshot on %s (status=%d)",
				   wan_ifname, lease_publish_status);
			if (rollback_status != 0)
				logmessage(log_prefix,
					   "DHCP renewal option restoration incomplete on %s (status=%d)",
					   wan_ifname, rollback_status);
			return lease_publish_status;
		}
	}
	if (dhcp_lease_resolver_refresh_required(
		    lease_snapshot_status, lease_publish_status)) {
		if (resolver_changed)
			logmessage(log_prefix,
				   "renew (%s), DNS/domain configuration changed",
				   wan_ifname);
		else
			logmessage(log_prefix,
				   "renew (%s), reconciling unchanged DNS/domain lease",
				   wan_ifname);
		/*
		 * NVRAM may already contain this lease after a previous resolver
		 * publication or dnsmasq reload failed. Rebuild on every accepted
		 * renewal, including unchanged DNS, so that failure is retryable.
		 */
		refresh_resolvconf_nonfatal("WAN DHCP renewal", 0);
	}

	if (!is_man) {
		dltime_length = snprintf(dltime_name, sizeof(dltime_name),
					 "%sdltime", prefix);
		if (dltime_length < 0)
			return errno ? errno : EIO;
		if ((size_t)dltime_length >= sizeof(dltime_name))
			return ENAMETOOLONG;

		dltime_names[0] = dltime_name;
		dltime_values[0] = dltime_text;
		nvram_status = wan_dhcp_nvram_publish_values(
			dltime_names, dltime_values, 1);
		if (nvram_status != 0) {
			logmessage(log_prefix,
				   "cannot publish successful DHCP renewal timestamp on %s (status=%d)",
				   wan_ifname, nvram_status);
			return nvram_status;
		}
	}
	return 0;
}


static int
udhcpc_viptv_renew(char *man_ifname)
{
	char *value, *lease_ip, *lease_netmask;
	char prefix[16], gateway_buf[INET_ADDRSTRLEN];
	const char *lease_routes_effective, *lease_routes_ms, *lease_routes_ms_effective, *lease_routes_rfc;
	unsigned int parsed_value;
	int nvram_status, stored_mtu = DHCP_LEASE_DEFAULT_MTU;
	int lan_overlap_status, overlaps_lan;
	int mtu_supported, mtu_changed, dhcp_mtu = DHCP_LEASE_DEFAULT_MTU;
	int lease_error = 0, route_error = 0, mtu_error = 0, retry_required = 0;
	int lease_error_read_status, route_error_read_status, mtu_error_read_status;
	struct wan_dhcp_renew_nvram_state previous_state;

	strcpy(prefix, "manv_");
	nvram_status = wan_dhcp_renew_state_snapshot(prefix, 0, &previous_state);
	if (nvram_status != 0) {
		logmessage(LOGNAME,
			   "cannot snapshot previous IPTV DHCP lease state on %s (status=%d)",
			   man_ifname, nvram_status);
		return nvram_status;
	}

	lease_error_read_status = rc_wan_nvram_parse_int_value(
		previous_state.lease_error, &lease_error);
	route_error_read_status = rc_wan_nvram_parse_int_value(
		previous_state.route_error, &route_error);
	mtu_error_read_status = rc_wan_nvram_parse_int_value(
		previous_state.mtu_error, &mtu_error);
	nvram_status = dhcp_wan_bound_retry_decide(
		lease_error_read_status, route_error_read_status,
		mtu_error_read_status, lease_error, route_error, mtu_error,
		&retry_required);
	if (nvram_status != 0) {
		logmessage(LOGNAME,
			   "cannot verify previous DHCP retry state on %s (status=%d)",
			   man_ifname, nvram_status);
		return nvram_status;
	}
	if (retry_required) {
		logmessage(LOGNAME,
			   "retrying IPTV lease/address/route/MTU application on %s (lease_error=%d, route_error=%d, mtu_error=%d)",
			   man_ifname, lease_error, route_error, mtu_error);
		return udhcpc_viptv_bound(man_ifname, 1);
	}

	value = getenv("subnet");
	lease_netmask = value ? trim_r(value) : "";
	if (dhcp_lease_required_option_is_missing_or_changed(
		previous_state.netmask, value ? lease_netmask : NULL))
		return udhcpc_viptv_bound(man_ifname, 1);

	value = getenv("ip");
	lease_ip = value ? trim_r(value) : "";
	if (dhcp_lease_required_option_is_missing_or_changed(
		previous_state.ipaddr, value ? lease_ip : NULL))
		return udhcpc_viptv_bound(man_ifname, 1);

	lan_overlap_status = wan_dhcp_renew_lan_overlap_status(
		lease_ip, lease_netmask, &overlaps_lan);
	if (lan_overlap_status != 0) {
		logmessage(LOGNAME,
			   "cannot verify LAN subnet before IPTV DHCP renewal on %s (status=%d)",
			   man_ifname, lan_overlap_status);
		errno = lan_overlap_status;
		return lan_overlap_status;
	}
	if (overlaps_lan) {
		logmessage(LOGNAME,
			   "LAN subnet now overlaps the active IPTV DHCP lease on %s; forcing lease reconciliation",
			   man_ifname);
		return udhcpc_viptv_bound(man_ifname, 1);
	}

	lease_routes_rfc = safe_getenv("staticroutes");
	if (lease_routes_rfc && !dhcp_lease_route_text_is_safe(lease_routes_rfc))
		return udhcpc_viptv_bound(man_ifname, 1);
	if (!dhcp_lease_route_text_snapshot_matches(
		    previous_state.routes_rfc,
		    lease_routes_rfc ? lease_routes_rfc : ""))
		return udhcpc_viptv_bound(man_ifname, 1);

	value = safe_getenv("msstaticroutes");
	lease_routes_ms = value;
	lease_routes_ms_effective = dhcp_lease_effective_ms_route_list(
		lease_routes_rfc != NULL, value);
	if (!lease_routes_rfc && value && !dhcp_lease_route_text_is_safe(value))
		return udhcpc_viptv_bound(man_ifname, 1);
	if (!dhcp_lease_route_text_snapshot_matches(
		    previous_state.routes_ms, lease_routes_ms_effective))
		return udhcpc_viptv_bound(man_ifname, 1);

	value = safe_getenv("routes");
	lease_routes_effective = dhcp_lease_effective_legacy_route_list(
		lease_routes_rfc != NULL || lease_routes_ms != NULL, value);
	if (!lease_routes_rfc && !lease_routes_ms && value &&
	    !dhcp_lease_route_text_is_safe(value))
		return udhcpc_viptv_bound(man_ifname, 1);
	if (!dhcp_lease_route_text_snapshot_matches(
		    previous_state.routes, lease_routes_effective))
		return udhcpc_viptv_bound(man_ifname, 1);

	value = getenv("router");
	nvram_status = dhcp_lease_gateway_option_select(
		value ? trim_r(value) : NULL, lease_routes_rfc, lease_routes_ms,
		gateway_buf, sizeof(gateway_buf));
	if (nvram_status != 0 ||
	    strcmp(previous_state.gateway, gateway_buf) != 0)
		return udhcpc_viptv_bound(man_ifname, 1);

	value = getenv("mtu");
	if (value)
		value = trim_r(value);
	nvram_status = dhcp_lease_mtu_option_value(
		value, &dhcp_mtu, &mtu_supported);
	if (nvram_status != 0)
		return nvram_status;
	if (value && !mtu_supported)
		logmessage(LOGNAME, "ignoring invalid IPTV DHCP MTU on %s", man_ifname);
	stored_mtu = DHCP_LEASE_DEFAULT_MTU;
	if (previous_state.mtu[0]) {
		nvram_status = rc_wan_nvram_parse_int_value(
			previous_state.mtu, &stored_mtu);
		if (nvram_status != 0) {
			logmessage(LOGNAME,
				   "cannot parse stored IPTV MTU on %s (status=%d)",
				   man_ifname, nvram_status);
			return nvram_status;
		}
	}
	nvram_status = dhcp_lease_mtu_should_reapply(
		stored_mtu, previous_state.mtu[0] != '\0',
		dhcp_mtu, &mtu_changed);
	if (nvram_status != 0)
		return nvram_status;
	if (mtu_changed)
		return udhcpc_viptv_bound(man_ifname, 1);

	return 0;
}


static int
udhcpc_leasefail(char *wan_ifname)
{
	/* DHCP failed for INET */
	return 0;
}

static int
udhcpc_viptv_leasefail(char *man_ifname)
{
	/* DHCP failed for IPTV */
	return 0;
}

static int
udhcpc_noack(char *wan_ifname)
{
	int unit, is_man;
	char log_prefix[32];

	unit = get_wan_unit(wan_ifname);
	is_man = is_ifunit_man(wan_ifname, unit);

	snprintf(log_prefix, sizeof(log_prefix), "%s %s Client", "DHCP", (is_man) ? "MAN" : "WAN");
	logmessage(log_prefix, "Received NAK for %s", wan_ifname);
	return 0;
}

static int
udhcpc_viptv_noack(char *man_ifname)
{
	char log_prefix[32];

	snprintf(log_prefix, sizeof(log_prefix), "%s %s Client", "DHCP", "IPTV");
	logmessage(log_prefix, "Received NAK for %s", man_ifname);
	return 0;
}

static int
wan_callback_nvram_key(char *key, size_t key_size, int unit,
		       const char *suffix)
{
	int length;

	if (!key || key_size == 0 || unit < 0 || !suffix || !suffix[0])
		return EINVAL;
	length = snprintf(key, key_size, "wan%d_%s", unit, suffix);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= key_size)
		return ENAMETOOLONG;
	return 0;
}

static int
wan_interface_callback_status(const char *callback_ifname, int required_mode)
{
	char ifname_key[32], ifname_t_key[32], proto_key[32];
	char manual_mode_key[32], manual_address_key[32];
	char ifname_text[16], ifname_t_text[16], proto_text[32];
	char manual_mode_text[16], manual_address[16];
	char configured_ifname[16], configured_transport_ifname[16];
	struct rc_wan_nvram_snapshot_field fields[5];
	struct nvram_transaction transaction;
	int unit, status, pppoe_manual_mode = 0;
	int manual_address_valid;

	if (!dhcp_wan_interface_name_is_valid(callback_ifname) ||
	    required_mode < 0 || required_mode > 1)
		return EINVAL;

	/*
	 * Interface identity, protocol selector and MAN fallback address are one
	 * callback generation. Checking only the interface lets an old DHCP or
	 * ZeroConf process publish after the same NIC has switched to static mode.
	 */
	unit = get_wan_unit((char *)callback_ifname);
	status = wan_callback_nvram_key(
		ifname_key, sizeof(ifname_key), unit, "ifname");
	if (status == 0)
		status = wan_callback_nvram_key(
			ifname_t_key, sizeof(ifname_t_key), unit, "ifname_t");
	if (status == 0)
		status = wan_callback_nvram_key(
			proto_key, sizeof(proto_key), unit, "proto");
	if (status == 0)
		status = wan_callback_nvram_key(
			manual_mode_key, sizeof(manual_mode_key), unit, "pppoe_man");
	if (status == 0)
		status = wan_callback_nvram_key(
			manual_address_key, sizeof(manual_address_key), unit, "man_ipaddr");
	if (status != 0)
		goto failed;

	fields[0].param_name = ifname_key;
	fields[0].destination = ifname_text;
	fields[0].destination_size = sizeof(ifname_text);
	fields[1].param_name = ifname_t_key;
	fields[1].destination = ifname_t_text;
	fields[1].destination_size = sizeof(ifname_t_text);
	fields[2].param_name = proto_key;
	fields[2].destination = proto_text;
	fields[2].destination_size = sizeof(proto_text);
	fields[3].param_name = manual_mode_key;
	fields[3].destination = manual_mode_text;
	fields[3].destination_size = sizeof(manual_mode_text);
	fields[4].param_name = manual_address_key;
	fields[4].destination = manual_address;
	fields[4].destination_size = sizeof(manual_address);
	status = rc_wan_nvram_copy_snapshot(
		fields, 5, wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &transaction);
	if (status != 0)
		goto failed;

	if (dhcp_wan_callback_manual_selector_required(proto_text)) {
		status = rc_wan_nvram_parse_int_value(
			manual_mode_text, &pppoe_manual_mode);
		if (status != 0)
			goto failed;
	}
	manual_address_valid = dhcp_wan_manual_endpoint_address_is_valid(manual_address);
	if (!dhcp_wan_callback_mode_matches(
		    proto_text, pppoe_manual_mode, manual_address_valid,
		    required_mode)) {
		status = ENODEV;
		goto failed;
	}

	configured_ifname[0] = '\0';
	configured_transport_ifname[0] = '\0';
	if (ifname_text[0]) {
		status = wan_ifname_copy(
			configured_ifname, sizeof(configured_ifname), ifname_text);
		if (status != 0)
			goto failed;
	}
	if (ifname_t_text[0]) {
		status = wan_ifname_copy(
			configured_transport_ifname,
			sizeof(configured_transport_ifname), ifname_t_text);
		if (status != 0)
			goto failed;
	}
	if (!dhcp_wan_callback_interface_matches(
		    callback_ifname, configured_ifname,
		    configured_transport_ifname)) {
		status = ENODEV;
		goto failed;
	}
	errno = 0;
	return 0;

failed:
	if (status <= 0)
		status = EIO;
	errno = status;
	return status;
}

int
udhcpc_main(int argc, char **argv)
{
	int ret = 0, identity_status;
	char *wan_ifname = safe_getenv("interface");

	if (argc < 2 || !argv[1] || !dhcp_wan_interface_name_is_valid(wan_ifname))
		return EINVAL;

	identity_status = wan_interface_callback_status(wan_ifname, 0);
	if (identity_status != 0) {
		logmessage(LOGNAME,
			   "refusing WAN DHCP callback on %s because current interface identity is not verified (status=%d)",
			   wan_ifname, identity_status);
		errno = identity_status;
		return identity_status;
	}

	umask(0000);

	if (!strcmp(argv[1], "deconfig"))
		ret = udhcpc_deconfig(wan_ifname, 0);
	else if (!strcmp(argv[1], "bound"))
		ret = udhcpc_bound(wan_ifname, 0);
	else if (!strcmp(argv[1], "renew"))
		ret = udhcpc_renew(wan_ifname);
	else if (!strcmp(argv[1], "leasefail"))
		ret = udhcpc_leasefail(wan_ifname);
	else if (!strcmp(argv[1], "nak"))
		ret = udhcpc_noack(wan_ifname);

	return ret;
}

#define WAN_MAN_DHCP_ROUTE_SNAPSHOT_SIZE 2049

static int
manv_route_deconfig(char *man_ifname)
{
	struct nvram_transaction transaction;
	struct rc_wan_nvram_snapshot_field fields[4];
	char old_gateway[INET_ADDRSTRLEN];
	char route_storage[3][WAN_MAN_DHCP_ROUTE_SNAPSHOT_SIZE];
	int route_status, route_result;

	if (!man_ifname || !man_ifname[0])
		return EINVAL;

	/*
	 * Snapshot the gateway and all three DHCP route inventories under one
	 * NVRAM lease. Copy cache-backed values before the next read so renewal
	 * cannot make route deletion operate on a mixed old/new tuple.
	 */
	fields[0].param_name = "manv_gateway";
	fields[0].destination = old_gateway;
	fields[0].destination_size = sizeof(old_gateway);
	fields[1].param_name = "manv_routes";
	fields[1].destination = route_storage[0];
	fields[1].destination_size = sizeof(route_storage[0]);
	fields[2].param_name = "manv_routes_rfc";
	fields[2].destination = route_storage[1];
	fields[2].destination_size = sizeof(route_storage[1]);
	fields[3].param_name = "manv_routes_ms";
	fields[3].destination = route_storage[2];
	fields[3].destination_size = sizeof(route_storage[2]);

	route_status = rc_wan_nvram_copy_snapshot(
		fields, 4, wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &transaction);
	if (route_status != 0) {
		logmessage(LOGNAME,
			   "cannot snapshot IPTV DHCP route inventory on %s (status=%d); preserving lease metadata",
			   man_ifname, route_status);
		return route_status;
	}

	route_status = dhcp_wan_route_transition_old_gateway_snapshot_status(
		old_gateway, 1);
	if (route_status != 0)
		logmessage(LOGNAME,
			   "invalid persisted IPTV DHCP gateway on %s (status=%d); retaining lease metadata for retry",
			   man_ifname, route_status);

	/* The owner manifest, not the saved option text, drives route cleanup. */
	route_result = control_dhcp_routes(
		"manv_", route_storage[0], route_storage[1], route_storage[2],
		man_ifname, 0, 0);
	route_status = route_status_accumulate(route_status, route_result);
	if (route_result != 0)
		logmessage(LOGNAME,
			   "failed to delete IPTV DHCP routes on %s (error=%d)",
			   man_ifname, route_result);

	if (dhcp_wan_route_transition_old_gateway_is_valid_or_direct(old_gateway) &&
	    !dhcp_wan_route_transition_old_default_is_manifest_direct(old_gateway, route_storage[1], route_storage[2])) {
		route_result = route_del(
			man_ifname, 10, "0.0.0.0", old_gateway, "0.0.0.0");
		if (!dhcp_lease_route_delete_is_ok(route_result)) {
			route_status = route_status_accumulate(route_status, route_result);
			logmessage(LOGNAME,
				   "failed to delete IPTV default route via %s (error=%d)",
				   old_gateway, route_result);
		}
	}

	if (route_status != 0)
		logmessage(LOGNAME,
			   "IPTV DHCP route teardown incomplete on %s (error=%d); preserving lease metadata for retry",
			   man_ifname, route_status);
	return route_status;
}


struct udhcpc_viptv_deconfig_context {
	char *ifname;
};

static int
udhcpc_viptv_deconfig_clear_address(void *opaque)
{
	struct udhcpc_viptv_deconfig_context *context =
		(struct udhcpc_viptv_deconfig_context *)opaque;

	return ifconfig(context->ifname, IFUP, "0.0.0.0", NULL);
}

static int
udhcpc_viptv_deconfig_delete_routes(void *opaque)
{
	struct udhcpc_viptv_deconfig_context *context =
		(struct udhcpc_viptv_deconfig_context *)opaque;

	return manv_route_deconfig(context->ifname);
}

static int
manv_viptv_deconfig_publish_empty_metadata(void *opaque)
{
	static const char *const names[] = {
		"manv_ipaddr", "manv_gateway", "manv_routes",
		"manv_routes_ms", "manv_routes_rfc"
	};
	static const char *const values[] = { "0.0.0.0", "", "", "", "" };

	(void)opaque;
	return wan_dhcp_nvram_publish_values(names, values, 5);
}

static int
udhcpc_viptv_deconfig(char *man_ifname)
{
	struct udhcpc_viptv_deconfig_context context;
	static const struct dhcp_lease_viptv_deconfig_ops ops = {
		udhcpc_viptv_deconfig_clear_address,
		udhcpc_viptv_deconfig_delete_routes,
		manv_viptv_deconfig_publish_empty_metadata
	};
	int status, multicast_status, first_failure_errno = 0;
	int identity_status;

	/*
	 * The applet entrypoint check can become stale while a detached DHCP
	 * client is being drained. Revalidate before clearing the address,
	 * routes, lease metadata, or multicast service.
	 */
	identity_status = wan_viptv_callback_interface_status(man_ifname, 0);
	if (identity_status != 0) {
		logmessage(LOGNAME,
			   "refusing stale IPTV DHCP deconfig on %s (status=%d)",
			   man_ifname, identity_status);
		errno = identity_status;
		return identity_status;
	}

	context.ifname = man_ifname;
	errno = 0;
	status = dhcp_lease_viptv_deconfig_apply(&ops, &context);
	first_failure_errno = rc_service_start_first_negative_errno(
		0, first_failure_errno, status, errno);
	if (status != 0)
		logmessage(LOGNAME,
			   "IPTV DHCP deconfig incomplete on %s (status=%d); retaining lease metadata for retry",
			   man_ifname, status);

	/* Always stop multicast service, even when address or route cleanup failed. */
	errno = 0;
	multicast_status = stop_igmpproxy(man_ifname);
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, multicast_status, errno);
	status = route_status_accumulate(status, multicast_status);
	if (multicast_status != 0)
		logmessage(LOGNAME,
			   "IPTV DHCP multicast teardown incomplete on %s (status=%d)",
			   man_ifname, multicast_status);
	if (status < 0 && first_failure_errno > 0)
		rc_service_lifecycle_restore_errno(first_failure_errno);
	return status;
}

static int
wan_viptv_callback_interface_status(const char *callback_ifname,
				    int required_mode)
{
	struct nvram_transaction transaction;
	char published_text[24], published_ifname[24];
	int configured_mode, status, end_status;

	if (!dhcp_wan_interface_name_is_valid(callback_ifname) ||
	    required_mode < 0 || required_mode > 1)
		return EINVAL;

	/*
	 * viptv_ifname and viptv_mode jointly identify the callback target.
	 * Snapshot them together so a detached DHCP/ZeroConf process cannot keep
	 * writing a VLAN lease after the UI switches to another mode on that VLAN.
	 */
	status = wan_vlan_nvram_snapshot_begin(&transaction);
	if (status != 0)
		goto failed;
	status = wan_vlan_nvram_snapshot_read_integer(
		wan_vlan_nvram_snapshot_get, &transaction, "viptv_mode",
		&configured_mode);
	if (status == 0)
		status = wan_vlan_nvram_snapshot_read_text(
			wan_vlan_nvram_snapshot_get, &transaction, "viptv_ifname",
			published_text, sizeof(published_text));
	end_status = wan_vlan_nvram_snapshot_end(&transaction);
	if (status == 0)
		status = end_status;
	if (status != 0)
		goto failed;

	if (!dhcp_viptv_callback_mode_matches(configured_mode, required_mode)) {
		status = ENODEV;
		goto failed;
	}
	if (!published_text[0]) {
		status = ENODEV;
		goto failed;
	}
	status = wan_ifname_copy(
		published_ifname, sizeof(published_ifname), published_text);
	if (status != 0)
		goto failed;
	if (!dhcp_viptv_callback_interface_matches(
		    callback_ifname, published_ifname)) {
		status = ENODEV;
		goto failed;
	}
	errno = 0;
	return 0;

failed:
	if (status <= 0)
		status = EIO;
	errno = status;
	return status;
}

int
udhcpc_viptv_main(int argc, char **argv)
{
	int ret = 0, identity_status;
	char *man_ifname = safe_getenv("interface");

	if (argc < 2 || !argv[1] || !dhcp_wan_interface_name_is_valid(man_ifname))
		return EINVAL;

	identity_status = wan_viptv_callback_interface_status(man_ifname, 0);
	if (identity_status != 0) {
		logmessage(LOGNAME,
			   "refusing IPTV DHCP callback on %s because the published interface identity does not match (status=%d)",
			   man_ifname, identity_status);
		errno = identity_status;
		return identity_status;
	}
	umask(0000);
	if (!strcmp(argv[1], "deconfig"))
		ret = udhcpc_viptv_deconfig(man_ifname);
	else if (!strcmp(argv[1], "bound"))
		ret = udhcpc_viptv_bound(man_ifname, 0);
	else if (!strcmp(argv[1], "renew"))
		ret = udhcpc_viptv_renew(man_ifname);
	else if (!strcmp(argv[1], "leasefail"))
		ret = udhcpc_viptv_leasefail(man_ifname);
	else if (!strcmp(argv[1], "nak"))
		ret = udhcpc_viptv_noack(man_ifname);
	return ret;
}

int
zcip_main(int argc, char **argv)
{
	int ret = 0, identity_status;
	char *man_ifname = safe_getenv("interface");

	if (argc < 2 || !argv[1] || !dhcp_wan_interface_name_is_valid(man_ifname))
		return EINVAL;

	identity_status = wan_interface_callback_status(man_ifname, 1);
	if (identity_status != 0) {
		logmessage(LOGNAME,
			   "refusing WAN ZeroConf callback on %s because current interface identity is not verified (status=%d)",
			   man_ifname, identity_status);
		errno = identity_status;
		return identity_status;
	}

	umask(0000);

	if (!strcmp(argv[1], "deconfig"))
		ret = udhcpc_deconfig(man_ifname, 1);
	else if (!strcmp(argv[1], "config"))
		ret = zcip_bound(man_ifname);

	return ret;
}

static int
zcip_viptv_deconfig(char *man_ifname)
{
	int interface_status, route_status, metadata_status = 0, multicast_status;
	int status = 0, first_failure_errno = 0;
	int identity_status;

	/*
	 * The applet entrypoint check can become stale while a detached
	 * ZeroConf client is being drained. Do not tear down a newer mode's
	 * address, routes, lease metadata, or multicast service.
	 */
	identity_status = wan_viptv_callback_interface_status(man_ifname, 1);
	if (identity_status != 0) {
		logmessage(LOGNAME,
			   "refusing stale IPTV ZeroConf deconfig on %s (status=%d)",
			   man_ifname, identity_status);
		errno = identity_status;
		return identity_status;
	}

	errno = 0;
	interface_status = ifconfig(man_ifname, IFUP, "0.0.0.0", NULL);
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, interface_status, errno);
	status = route_status_accumulate(status, interface_status);
	if (interface_status != 0)
		logmessage(LOGNAME, "failed to clear ZeroConf IPTV address on %s (error=%d)", man_ifname, interface_status);

	errno = 0;
	route_status = manv_route_deconfig(man_ifname);
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, route_status, errno);
	status = route_status_accumulate(status, route_status);
	if (interface_status == 0 && route_status == 0) {
		errno = 0;
		metadata_status = manv_viptv_deconfig_publish_empty_metadata(NULL);
		first_failure_errno = rc_service_start_first_negative_errno(
			status, first_failure_errno, metadata_status, errno);
		status = route_status_accumulate(status, metadata_status);
		if (metadata_status != 0)
			logmessage(LOGNAME,
				   "ZeroConf IPTV lease metadata clear failed on %s (status=%d)",
				   man_ifname, metadata_status);
	} else {
		logmessage(LOGNAME, "ZeroConf IPTV deconfig incomplete on %s (interface=%d route=%d); preserving lease identity", man_ifname, interface_status, route_status);
	}

	errno = 0;
	multicast_status = stop_igmpproxy(man_ifname);
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, multicast_status, errno);
	status = route_status_accumulate(status, multicast_status);
	if (multicast_status != 0)
		logmessage(LOGNAME, "ZeroConf IPTV multicast teardown incomplete on %s (error=%d)",
			   man_ifname, multicast_status);
	if (status < 0 && first_failure_errno > 0)
		rc_service_lifecycle_restore_errno(first_failure_errno);
	return status;
}

int
zcip_viptv_main(int argc, char **argv)
{
	int ret = 0, identity_status;
	char *man_ifname = safe_getenv("interface");

	if (argc < 2 || !argv[1] || !dhcp_wan_interface_name_is_valid(man_ifname))
		return EINVAL;
	identity_status = wan_viptv_callback_interface_status(man_ifname, 1);
	if (identity_status != 0) {
		logmessage(LOGNAME,
			   "refusing IPTV ZeroConf callback on %s because the published interface identity does not match (status=%d)",
			   man_ifname, identity_status);
		errno = identity_status;
		return identity_status;
	}
	umask(0000);
	if (!strcmp(argv[1], "deconfig"))
		ret = zcip_viptv_deconfig(man_ifname);
	else if (!strcmp(argv[1], "config"))
		ret = zcip_viptv_bound(man_ifname);
	return ret;
}

int start_udhcpc_wan(char *wan_ifname, int unit, int wait_lease)
{
	struct nvram_transaction option_transaction;
	struct rc_wan_udhcpc_option_snapshot option_snapshot;
	int index, is_man, option_status, key_length;
#if defined (USE_IPV6)
	int ipv6_type, ipv6_type_status;
#endif

	char log_prefix[32], pidfile[32] = {0};
	char hostname_key[32], vendor_class_key[32];
	char *dhcp_argv[] = {
		"/sbin/udhcpc",
		"-i", wan_ifname,
		"-s", SCRIPT_UDHCPC_WAN,
		"-p", pidfile,
		"-t4",
		"-T4",
		NULL,
		NULL, NULL,	/* -x hostname:hostname */
		NULL, NULL,	/* -V vendorclass	*/
		NULL,		/* -O mtu		*/
		NULL,		/* -O routes		*/
		NULL,		/* -O staticroutes	*/
		NULL,		/* -O msstaticroutes	*/
#if defined (USE_IPV6)
		NULL,		/* -O 6rd		*/
		NULL,		/* -O comcast6rd	*/
#endif
		NULL
	};

	index = 9;		/* first NULL index	*/

	snprintf(pidfile, sizeof(pidfile), "/var/run/udhcpc%d.pid", unit);

	if (is_man_wisp(wan_ifname) || is_usbnet_interface(wan_ifname))
		dhcp_argv[7] = "-t6";

	if (wait_lease)
		dhcp_argv[index++] = "-b";	/* Background if lease is not obtained (timeout 4*4 sec) */
	else
		dhcp_argv[index++] = "-d";	/* Background after run (new patch for udhcpc) */

	/*
	 * These three keys determine the command-line option set as one startup
	 * decision. Do not combine separate getters from different NVRAM states.
	 */
	if (unit < 0) {
		errno = EINVAL;
		return EINVAL;
	}
	key_length = snprintf(hostname_key, sizeof(hostname_key),
			      "wan%d_hostname", unit);
	if (key_length < 0 || (size_t)key_length >= sizeof(hostname_key)) {
		option_status = key_length < 0 ? (errno ? errno : EIO) : ENAMETOOLONG;
		errno = option_status;
		return option_status;
	}
	key_length = snprintf(vendor_class_key, sizeof(vendor_class_key),
			      "wan%d_vci", unit);
	if (key_length < 0 || (size_t)key_length >= sizeof(vendor_class_key)) {
		option_status = key_length < 0 ? (errno ? errno : EIO) : ENAMETOOLONG;
		errno = option_status;
		return option_status;
	}
	option_status = rc_wan_udhcpc_option_snapshot_read_with(
		hostname_key, vendor_class_key, "dr_enable_x", &option_snapshot,
		wan_nvram_transaction_begin_callback,
		wan_nvram_transaction_get_callback,
		wan_nvram_transaction_end_callback, &option_transaction);
	if (option_status != 0) {
		logmessage(LOGNAME,
			   "cannot read coherent WAN DHCP option snapshot for unit %d (status=%d)",
			   unit, option_status);
		errno = option_status;
		return option_status;
	}

	if (option_snapshot.hostname[0]) {
		dhcp_argv[index++] = "-H";
		dhcp_argv[index++] = sanity_hostname(option_snapshot.hostname);
	}

	if (option_snapshot.vendor_class[0]) {
		dhcp_argv[index++] = "-V";
		dhcp_argv[index++] = option_snapshot.vendor_class;
	}

	dhcp_argv[index++] = "-O26";	/* "mtu" */

	if (option_snapshot.request_dynamic_routes) {
		dhcp_argv[index++] = "-O33";	/* "routes" */
		dhcp_argv[index++] = "-O121";	/* "staticroutes" */
		dhcp_argv[index++] = "-O249";	/* "msstaticroutes" */
	}

#if defined (USE_IPV6)
	ipv6_type_status = get_ipv6_type_status(&ipv6_type);
	if (ipv6_type_status != 0) {
		errno = ipv6_type_status;
		logmessage(LOGNAME,
			   "cannot determine 6rd DHCP option policy; refusing WAN DHCP start (status=%d)",
			   ipv6_type_status);
		return ipv6_type_status;
	}
	if (ipv6_type == IPV6_6RD) {
		dhcp_argv[index++] = "-O212";	/* "6rd" */
		dhcp_argv[index++] = "-O150";	/* "comcast6rd" */
	}
#endif

	is_man = is_ifunit_man(wan_ifname, unit);
	snprintf(log_prefix, sizeof(log_prefix), "%s %s Client", "DHCP", (is_man) ? "MAN" : "WAN");
	return udhcpc_start_and_verify(dhcp_argv, pidfile, wan_ifname, log_prefix);
}

int start_udhcpc_viptv(char *man_ifname)
{
	int dr_enable_value = 0;
	int dr_enable_status;

	int index;
	char log_prefix[32], pidfile[32] = {0};
	char *dhcp_argv[] = {
		"/sbin/udhcpc",
		"-i", man_ifname,
		"-s", SCRIPT_UDHCPC_VIPTV,
		"-p", pidfile,
		"-t4",
		"-T4",
		"-d",		/* Background after run (new patch for udhcpc) */
		NULL,		/* -O mtu		*/
		NULL,		/* -O routes		*/
		NULL,		/* -O staticroutes	*/
		NULL,		/* -O msstaticroutes	*/
		NULL
	};

	index = 10;		/* first NULL index	*/

	snprintf(pidfile, sizeof(pidfile), "/var/run/udhcpc_viptv.pid");

	dhcp_argv[index++] = "-O26";	/* "mtu" */

	dr_enable_status = get_nvram_match_checked_status(
		"dr_enable_x", "1", &dr_enable_value);
	if (dr_enable_status != 0) {
		logmessage(LOGNAME,
			   "cannot read dynamic-route enable flag before DHCP option setup (status=%d)",
			   dr_enable_status);
		errno = dr_enable_status;
		return dr_enable_status;
	}
	if (dr_enable_value) {
		dhcp_argv[index++] = "-O33";	/* "routes" */
		dhcp_argv[index++] = "-O121";	/* "staticroutes" */
		dhcp_argv[index++] = "-O249";	/* "msstaticroutes" */
	}

	snprintf(log_prefix, sizeof(log_prefix), "%s %s Client", "DHCP", "IPTV");
	return udhcpc_start_and_verify(dhcp_argv,
				       "/var/run/udhcpc_viptv.pid",
				       man_ifname, log_prefix);
}

int start_zcip_wan(char *wan_ifname)
{
	int command_status;

	errno = 0;
	command_status = eval("/sbin/zcip", wan_ifname, SCRIPT_ZCIP_WAN);
	return rc_service_eval_failure_errno(command_status, errno);
}

int start_zcip_viptv(char *man_ifname)
{
	char log_prefix[32];
	int command_status;

	snprintf(log_prefix, sizeof(log_prefix), "%s %s Client", "ZeroConf", "IPTV");
	logmessage(log_prefix, "starting on %s ...", man_ifname);

	errno = 0;
	command_status = eval("/sbin/zcip", "-q", "-i", man_ifname, SCRIPT_ZCIP_VIPTV);
	return rc_service_eval_failure_errno(command_status, errno);
}

static int
wan_udhcpc_read_expected_ifname(int unit, char ifname[16])
{
	char configured_ifname[16];
	int status;

	if (!ifname) {
		errno = EINVAL;
		return EINVAL;
	}
	status = get_wan_unit_value_copy_status(
		unit, "ifname", configured_ifname, sizeof(configured_ifname));
	if (status != 0)
		goto failed;
	if (!configured_ifname[0]) {
		status = ENOENT;
		goto failed;
	}
	status = wan_ifname_copy(ifname, 16, configured_ifname);
	if (status != 0)
		goto failed;
	errno = 0;
	return 0;

failed:
	if (status <= 0)
		status = EIO;
	errno = status;
	return status;
}

static int
stop_udhcpc_pidfile(const char *path, const char *expected_ifname)
{
	const char *pidfiles[2];
	int signal_status, signal_errno, wait_status = 0, status;

	if (!path || !path[0] || !expected_ifname || !expected_ifname[0]) {
		errno = EINVAL;
		return -1;
	}
	pidfiles[0] = path;
	pidfiles[1] = NULL;

	/*
	 * WAN and IPTV clients are not started with -R. SIGTERM alone exits a
	 * BOUND BusyBox client without running deconfig, leaving its address,
	 * routes and lease metadata installed. Request RELEASE/deconfig first.
	 * The PID-file authority must also match the interface passed as argv[2].
	 */
	errno = 0;
	signal_status = signal_services_with_pidfiles_argv2(
		pidfiles, "udhcpc", expected_ifname, SIGUSR2);
	signal_errno = errno;
	if (udhcpc_stop_release_wait_required(signal_status)) {
		wait_status = service_wait_microseconds(UDHCPC_STOP_DECONFIG_GRACE_US);
		if (wait_status != 0)
			wait_status = errno > 0 ? errno : EIO;
	}
	status = udhcpc_stop_release_status(
		signal_status, signal_errno, wait_status);
	if (status != 0) {
		if (signal_status != 0) {
			if (signal_errno <= 0)
				signal_errno = EIO;
			errno = signal_errno;
			logmessage(LOGNAME,
				   "refusing DHCP client stop for %s on %s: PID identity is unknown (errno=%d)",
				   path, expected_ifname, signal_errno);
			rc_service_lifecycle_restore_errno(signal_errno);
			return -1;
		}
		errno = status;
		logmessage(LOGNAME,
			   "refusing DHCP client stop for %s on %s: deconfig grace wait failed (status=%d)",
			   path, expected_ifname, status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}

	/* Never SIGKILL udhcpc while its lease cleanup may be retrying. */
	return kill_services_with_pidfiles_argv2(
		NULL, pidfiles, "udhcpc", expected_ifname, 0, 30, 0);
}

static int
signal_udhcpc_wan(int unit, int signal_number)
{
	char pidfile[32], wan_ifname[16];
	const char *pidfiles[2];
	int length, status;

	if (signal_number != SIGUSR1 && signal_number != SIGUSR2) {
		errno = EINVAL;
		return EINVAL;
	}
	length = snprintf(pidfile, sizeof(pidfile), "/var/run/udhcpc%d.pid", unit);
	if (length < 0 || length >= (int)sizeof(pidfile)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	status = wan_udhcpc_read_expected_ifname(unit, wan_ifname);
	if (status != 0)
		return status;
	pidfiles[0] = pidfile;
	pidfiles[1] = NULL;
	return signal_services_with_pidfiles_argv2(
		pidfiles, "udhcpc", wan_ifname, signal_number);
}

int renew_udhcpc_wan(int unit)
{
	return signal_udhcpc_wan(unit, SIGUSR1);
}

int release_udhcpc_wan(int unit)
{
	return signal_udhcpc_wan(unit, SIGUSR2);
}

int stop_udhcpc_wan(int unit)
{
	char pidfile[32], wan_ifname[16];
	int length, status;

	length = snprintf(pidfile, sizeof(pidfile), "/var/run/udhcpc%d.pid", unit);
	if (length < 0 || length >= (int)sizeof(pidfile)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	status = wan_udhcpc_read_expected_ifname(unit, wan_ifname);
	if (status != 0)
		return status;
	return stop_udhcpc_pidfile(pidfile, wan_ifname);
}

static int
stop_udhcpc_viptv_on_interface(const char *ifname)
{
	char validated_ifname[24];
	int status;

	if (!ifname || !ifname[0]) {
		errno = EINVAL;
		return EINVAL;
	}
	status = wan_ifname_copy(
		validated_ifname, sizeof(validated_ifname), ifname);
	if (status != 0) {
		errno = status;
		return status;
	}
	return stop_udhcpc_pidfile(
		"/var/run/udhcpc_viptv.pid", validated_ifname);
}

int stop_udhcpc_viptv(void)
{
	char ifname_nvram[24], ifname[24];
	int status;

	status = rc_wan_nvram_copy_value(
		wan_nvram_checked_get_callback, NULL, "viptv_ifname",
		ifname_nvram, sizeof(ifname_nvram));
	if (status != 0) {
		errno = status;
		return status;
	}
	if (!ifname_nvram[0]) {
		errno = 0;
		return 0;
	}
	status = wan_ifname_copy(ifname, sizeof(ifname), ifname_nvram);
	if (status != 0) {
		errno = status;
		return status;
	}
	return stop_udhcpc_viptv_on_interface(ifname);
}
