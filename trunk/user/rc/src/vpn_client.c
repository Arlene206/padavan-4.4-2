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
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdint.h>
#include <fcntl.h>

#include "rc.h"
#include "service_start_status.h"
#include <nvram_linux.h>
#include <process_inventory.h>
#include "process_presence_start_policy.h"
#include "detached_daemon_start_policy.h"
#include "vpn_client_restart_policy.h"
#include "vpn_client_nvram_policy.h"
#include "vpn_ap_mode_policy.h"
#include "route_status_policy.h"
#include "ppp_options_file.h"
#include "ppp_callback_link_policy.h"
#include "ppp_option_value_policy.h"
#include "vpn_server_lifecycle_lock.h"
#include "vpn_server_callback_policy.h"
#include "vpn_client_callback_policy.h"
#include "vpn_client_route_lease_file.h"
#include <process_pidfile.h>
#include "service_wait_policy.h"
#include "vpn_client_pppd_start_policy.h"
#include "vpn_client_control_fifo.h"
#include "xl2tpd_control_policy.h"
#include "firmware_update_vpn_service.h"
#include "xl2tpd_start_policy.h"

#define VPN_CLIENT_CONTROL_FIFO_PATH "/var/run/xl2tpd-control"
#define VPN_CLIENT_CONTROL_FIFO_OPEN_ATTEMPTS 50U
#define VPN_CLIENT_CONTROL_FIFO_RETRY_DELAY_US 100000U

#define VPNC_LOG_NAME		"VPN client"
#define VPNC_PPP_LINK_NAME	"vpnc"
#define VPNC_PPP_LINK_PIDFILE "/var/run/ppp-" VPNC_PPP_LINK_NAME ".pid"
#define VPNC_PPP_UP_SCRIPT	"/tmp/ppp/ip-up.vpnc"
#define VPNC_PPP_DW_SCRIPT	"/tmp/ppp/ip-down.vpnc"

static int xl2tpd_killed_vpnc = 0;

static int
restart_vpn_client_locked(void);

static int
stop_vpn_client_locked(void);

static int
vpn_client_route_lease_replay_saved(void);

static int
control_xl2tpd(const char *cmd, const char *lac)
{
	char buf[32], response_path[] = XL2TPD_CONTROL_RESPONSE_PATH_TEMPLATE;
	char response[128];
	int length, request_sent = 0, transport_status, parse_status = -1;
	int response_status = 0, saved_errno = 0, result;
	int delete_is_idempotent;

	if (!cmd || !lac ||
	    (strcmp(cmd, "c") != 0 && strcmp(cmd, "d") != 0) ||
	    strcmp(lac, "VPNC") != 0) {
		errno = EINVAL;
		return -1;
	}
	length = snprintf(buf, sizeof(buf), "%s %s", cmd, lac);
	if (length < 0 || length >= (int)sizeof(buf)) {
		errno = EMSGSIZE;
		return -1;
	}
	if (xl2tpd_control_prepare_response_directory() != 0)
		return -1;

	transport_status = vpn_client_control_fifo_request_file_response(
		VPN_CLIENT_CONTROL_FIFO_PATH, response_path, buf,
		response, sizeof(response),
		VPN_CLIENT_CONTROL_FIFO_OPEN_ATTEMPTS,
		VPN_CLIENT_CONTROL_FIFO_RETRY_DELAY_US, 60U, 50000U,
		&request_sent);
	if (transport_status != 0) {
		saved_errno = errno ? errno : EIO;
	} else {
		parse_status = xl2tpd_control_parse_response(response, &response_status);
		if (parse_status != 0)
			saved_errno = errno ? errno : EPROTO;
		else
			saved_errno = xl2tpd_control_response_errno(response_status);
	}
	delete_is_idempotent = strcmp(cmd, "d") == 0;
	result = xl2tpd_control_policy_command_result(
		transport_status, request_sent, parse_status, response_status,
		delete_is_idempotent, XL2TPD_START_STATUS_UNKNOWN);
	if (result != 0) {
		if (saved_errno <= 0)
			saved_errno = EIO;
		logmessage(VPNC_LOG_NAME,
			   "xl2tpd %s VPNC control command failed (status=%d, request-sent=%d, errno=%d)",
			   delete_is_idempotent ? "delete" : "connect",
			   response_status, request_sent, saved_errno);
		errno = saved_errno;
		return result;
	}
	return 0;
}

static int
vpn_client_read_transaction_int(struct nvram_transaction *transaction,
                                const char *name, int default_value,
                                int minimum, int maximum, int *result)
{
	char *value = NULL;
	int api_result, saved_errno, status;

	errno = 0;
	api_result = nvram_transaction_get(transaction, name, &value);
	saved_errno = errno;
	status = vpn_client_nvram_read_int_status(
		api_result, saved_errno, value, default_value,
		minimum, maximum, result);
	if (status != 0)
		errno = status;
	return status;
}

static int
vpn_client_read_transaction_clamped_int(struct nvram_transaction *transaction,
                                        const char *name, int default_value,
                                        int minimum, int maximum, int *result)
{
	char *value = NULL;
	int api_result, saved_errno, status;

	errno = 0;
	api_result = nvram_transaction_get(transaction, name, &value);
	saved_errno = errno;
	status = vpn_client_nvram_read_clamped_int_status(
		api_result, saved_errno, value, default_value,
		minimum, maximum, result);
	if (status != 0)
		errno = status;
	return status;
}

static int
vpn_client_read_transaction_text(struct nvram_transaction *transaction,
                                 const char *name, char *destination,
                                 size_t destination_size)
{
	char *value = NULL;
	int api_result, saved_errno, status;

	errno = 0;
	api_result = nvram_transaction_get(transaction, name, &value);
	saved_errno = errno;
	status = vpn_client_nvram_copy_status(
		api_result, saved_errno, value, destination, destination_size);
	if (status != 0)
		errno = status;
	return status;
}

static int
vpn_client_read_transaction_alloc_text(struct nvram_transaction *transaction,
                                       const char *name, char **destination)
{
	char *value = NULL;
	char *copy;
	int api_result, saved_errno, status;

	if (!transaction || !name || !destination) {
		errno = EINVAL;
		return EINVAL;
	}
	*destination = NULL;
	errno = 0;
	api_result = nvram_transaction_get(transaction, name, &value);
	saved_errno = errno;
	status = vpn_client_nvram_read_status(
		api_result, saved_errno, api_result == 1 && value != NULL);
	if (status != 0) {
		errno = status;
		return status;
	}
	copy = strdup(api_result == 1 ? value : "");
	if (!copy) {
		status = errno ? errno : ENOMEM;
		errno = status;
		return status;
	}
	*destination = copy;
	return 0;
}

struct vpn_client_start_config {
	int enabled;
	int type;
	int auth;
	int mppe;
	int mtu;
	int mru;
	int default_route;
	char peer[256];
	char peer_line[256];
	char user_line[256];
	char pass_line[256];
	char *pppd_options;
};

/* Read every PPP selector and credential from one checked NVRAM snapshot. */
static int
vpn_client_read_start_config_snapshot(struct vpn_client_start_config *config)
{
	struct nvram_transaction transaction;
	struct vpn_client_start_config pending;
	char user[256], password[256], *custom_options = NULL;
	int status = 0, result = -1, saved_errno = 0, end_status;

	if (!config) {
		errno = EINVAL;
		return -1;
	}
	memset(&pending, 0, sizeof(pending));
	if (nvram_transaction_begin(&transaction) != 0)
		return -1;

	status = vpn_client_read_transaction_int(
		&transaction, "vpnc_enable", 0, 0, 1, &pending.enabled);
	if (status != 0)
		goto finish_transaction;
	if (!pending.enabled) {
		result = 0;
		goto finish_transaction;
	}
	status = vpn_client_read_transaction_int(
		&transaction, "vpnc_type", 0, 0, 2, &pending.type);
	if (status != 0)
		goto finish_transaction;
#if defined(APP_OPENVPN)
	if (pending.type == 2) {
		result = 0;
		goto finish_transaction;
	}
#endif
	status = vpn_client_read_transaction_int(
		&transaction, "vpnc_auth", 0, 0, 3, &pending.auth);
	if (status != 0)
		goto finish_transaction;
	status = vpn_client_read_transaction_int(
		&transaction, "vpnc_mppe", 0, 0, 3, &pending.mppe);
	if (status != 0)
		goto finish_transaction;
	status = vpn_client_read_transaction_clamped_int(
		&transaction, "vpnc_mtu", 1450, 1000, 1460, &pending.mtu);
	if (status != 0)
		goto finish_transaction;
	status = vpn_client_read_transaction_clamped_int(
		&transaction, "vpnc_mru", 1450, 1000, 1460, &pending.mru);
	if (status != 0)
		goto finish_transaction;
	status = vpn_client_read_transaction_int(
		&transaction, "vpnc_dgw", 0, 0, 1, &pending.default_route);
	if (status != 0)
		goto finish_transaction;
	status = vpn_client_read_transaction_text(
		&transaction, "vpnc_peer", pending.peer, sizeof(pending.peer));
	if (status != 0)
		goto finish_transaction;
	status = vpn_client_read_transaction_text(
		&transaction, "vpnc_user", user, sizeof(user));
	if (status != 0)
		goto finish_transaction;
	status = vpn_client_read_transaction_text(
		&transaction, "vpnc_pass", password, sizeof(password));
	if (status != 0)
		goto finish_transaction;
	status = vpn_client_read_transaction_alloc_text(
		&transaction, "vpnc_pppd", &custom_options);
	if (status != 0)
		goto finish_transaction;

	if (!pending.peer[0]) {
		status = EINVAL;
		errno = status;
		goto finish_transaction;
	}
	if (ppp_option_value_escape(pending.peer, pending.peer_line,
				    sizeof(pending.peer_line)) != 0 ||
	    ppp_option_value_escape(user, pending.user_line,
				    sizeof(pending.user_line)) != 0 ||
	    ppp_option_value_escape(password, pending.pass_line,
				    sizeof(pending.pass_line)) != 0 ||
	    ppp_option_text_escape_alloc(custom_options,
					  &pending.pppd_options) != 0) {
		status = errno ? errno : EINVAL;
		goto finish_transaction;
	}
	result = 0;

finish_transaction:
	if (result != 0)
		saved_errno = errno ? errno : (status ? status : EIO);
	end_status = nvram_transaction_end(&transaction);
	if (end_status != 0 && result == 0) {
		result = -1;
		saved_errno = errno ? errno : EIO;
	}
	free(custom_options);
	if (result != 0) {
		free(pending.pppd_options);
		memset(user, 0, sizeof(user));
		memset(password, 0, sizeof(password));
		errno = saved_errno;
		return -1;
	}
	memset(user, 0, sizeof(user));
	memset(password, 0, sizeof(password));
	*config = pending;
	return 0;
}

/* Capture all selectors before touching the shared daemon or PPP state. */
static int
get_xl2tpd_vpnc_active(int *active)
{
	struct nvram_transaction transaction;
	int enabled = 0, type = 0, l2tp_client = 0;
	int status, saved_errno = 0, end_status;

	if (!active) {
		errno = EINVAL;
		return -1;
	}
	if (nvram_transaction_begin(&transaction) != 0)
		return -1;

	status = vpn_client_read_transaction_int(
		&transaction, "vpnc_enable", 0, 0, 1, &enabled);
	if (status == 0)
		status = vpn_client_read_transaction_int(
			&transaction, "vpnc_type", 0, 0, 2, &type);
	if (status == 0)
		status = vpn_client_read_transaction_int(
			&transaction, "l2tp_cli_t", 0, 0, 1, &l2tp_client);
	if (status != 0)
		saved_errno = status;

	end_status = nvram_transaction_end(&transaction);
	if (status == 0 && end_status != 0)
		saved_errno = errno ? errno : EIO;
	if (saved_errno != 0) {
		errno = saved_errno;
		return -1;
	}

	*active = (enabled && type == 1) || l2tp_client;
	return 0;
}

enum process_presence
firmware_update_vpn_client_presence(int *scan_error)
{
	struct nvram_transaction transaction;
	struct process_snapshot process;
	struct process_identity identity;
	enum process_presence presence;
	int enabled = 0, type = 0, l2tp_marker = 0, connected = 0;
	int status, saved_errno = 0, end_status;

	if (scan_error)
		*scan_error = 0;
	if (nvram_transaction_begin(&transaction) != 0) {
		if (scan_error)
			*scan_error = errno > 0 ? errno : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	status = vpn_client_read_transaction_int(
		&transaction, "vpnc_enable", 0, 0, 1, &enabled);
	if (status == 0)
		status = vpn_client_read_transaction_int(
			&transaction, "vpnc_type", 0, 0, 2, &type);
	if (status == 0)
		status = vpn_client_read_transaction_int(
			&transaction, "l2tp_cli_t", 0, 0, 1, &l2tp_marker);
	if (status == 0 && (type == 1 || l2tp_marker))
		status = vpn_client_read_transaction_int(
			&transaction, "vpnc_state_t", 0, 0, 1, &connected);
	if (status != 0)
		saved_errno = status;
	end_status = nvram_transaction_end(&transaction);
	if (status == 0 && end_status != 0)
		saved_errno = errno > 0 ? errno : EIO;
	if (saved_errno != 0) {
		if (scan_error)
			*scan_error = saved_errno;
		errno = saved_errno;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	/* A live L2TP ownership marker must belong to an L2TP profile. */
	if (l2tp_marker && type != 1) {
		if (scan_error)
			*scan_error = EINVAL;
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (!enabled && !l2tp_marker && !connected)
		return PROCESS_PRESENCE_ABSENT;

#if defined(APP_OPENVPN)
	if (enabled && type == 2)
		return firmware_update_openvpn_client_presence(scan_error);
#else
	if (enabled && type == 2) {
		if (scan_error)
			*scan_error = ENOTSUP;
		errno = ENOTSUP;
		return PROCESS_PRESENCE_UNKNOWN;
	}
#endif

	if (type == 1 || l2tp_marker || connected) {
		if (!l2tp_marker && !connected)
			return PROCESS_PRESENCE_ABSENT;
		presence = process_inventory_scan("xl2tpd", &process);
		saved_errno = process.error;
		process_snapshot_release(&process);
		presence = firmware_update_vpn_client_l2tp_presence(
			enabled, type, l2tp_marker, connected, presence);
		if (presence == PROCESS_PRESENCE_UNKNOWN && saved_errno <= 0)
			saved_errno = EIO;
	} else if (enabled) {
		errno = 0;
		presence = process_pidfile_read_identity(
			VPNC_PPP_LINK_PIDFILE, "pppd", &identity);
		saved_errno = presence == PROCESS_PRESENCE_UNKNOWN ?
			(errno > 0 ? errno : EIO) : 0;
	} else {
		return PROCESS_PRESENCE_ABSENT;
	}

	if (presence == PROCESS_PRESENCE_UNKNOWN) {
		if (saved_errno <= 0)
			saved_errno = EIO;
		if (scan_error)
			*scan_error = saved_errno;
		errno = saved_errno;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	return presence;
}

int
vpn_client_nvram_set_temp_status(void *context, const char *name,
				 const char *value)
{
	int api_result, saved_errno, status;

	(void)context;
	errno = 0;
	api_result = nvram_set_temp(name, value);
	saved_errno = errno;
	status = vpn_client_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		errno = status;
	return status;
}

int
vpn_client_clear_runtime_state_status(void)
{
	int status = vpn_client_nvram_clear_runtime_state(
		vpn_client_nvram_set_temp_status, NULL);

	if (status != 0)
		errno = status;
	return status;
}


static enum process_presence
vpn_client_pppd_start_identity(void *context, int *scan_error)
{
	const char *pidfile = (const char *)context;
	struct process_identity identity;
	enum process_presence state;

	if (!pidfile || !*pidfile) {
		errno = EINVAL;
		if (scan_error)
			*scan_error = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	errno = 0;
	state = process_pidfile_read_identity(pidfile, "pppd", &identity);
	if (scan_error)
		*scan_error = state == PROCESS_PRESENCE_UNKNOWN ?
			(errno > 0 ? errno : EIO) : 0;
	return state;
}

static int
vpn_client_pppd_start_wait(unsigned int seconds, void *context)
{
	(void)context;
	if (service_wait_seconds(seconds) == 0)
		return 0;
	return errno > 0 ? errno : EIO;
}

static int
vpn_client_pppd_start_rollback
	(void *context);
static int
vpn_client_pppd_start_rollback_with_grace
	(void *context);

static int
vpn_client_pppd_start_replay_route_lease(void *context)
{
	(void)context;
	return vpn_client_route_lease_replay_saved();
}

static int
vpn_client_stop_for_router_gate(const char *phase, int primary_status)
{
	int stop_status, saved_errno, stop_errno;

	if (!phase) {
		errno = EINVAL;
		return -1;
	}
	saved_errno = primary_status > 0 ? primary_status :
		(primary_status < 0 ? EIO : 0);
	errno = 0;
	stop_status = stop_vpn_client_locked();
	if (stop_status != 0) {
		stop_errno = errno > 0 ? errno :
			(stop_status > 0 ? stop_status : EIO);
		logmessage(VPNC_LOG_NAME,
			   "VPN client containment failed %s (status=%d, errno=%d)",
			   phase, stop_status, stop_errno);
		if (saved_errno == 0)
			saved_errno = stop_errno;
	}
	if (saved_errno != 0) {
		errno = saved_errno;
		return -1;
	}
	errno = 0;
	return 0;
}

static int
start_vpn_client_locked(void)
{
	FILE *fp;
	int i_type, i_mppe, i_auth, xl2tpd_status, saved_errno, cleanup_status;
	int control_status, stop_status;
	int route_cleanup_status, already_running;
	int pppd_scan_error, l2tp_scan_error;
#if defined(APP_OPENVPN)
	int openvpn_owner_scan_error = 0;
	int openvpn_start_status, openvpn_start_errno;
#endif
	int pppd_wait_status, pppd_launch_status, pppd_launch_errno;
	int ap_mode = 0, ap_mode_status, stop_for_ap_mode;
	int pppd_rollback_status;
	enum process_presence pppd_state, l2tp_state;
#if defined(APP_OPENVPN)
	enum process_presence openvpn_owner_state;
#endif
	struct vpn_client_start_config config;
	char *vpnc_opt;

	ap_mode_status = get_ap_mode_status(&ap_mode);
	ap_mode_status = vpn_ap_mode_router_service_stop_required(
		ap_mode_status, ap_mode, &stop_for_ap_mode);
	if (ap_mode_status != 0) {
		saved_errno = ap_mode_status;
		logmessage(VPNC_LOG_NAME,
			   "cannot determine router/AP mode; refusing VPN client startup (status=%d)",
			   saved_errno);
		(void)vpn_client_stop_for_router_gate(
			"after AP-mode read failure before startup", saved_errno);
		return -1;
	}
	if (stop_for_ap_mode) {
		stop_status = vpn_client_stop_for_router_gate(
			"after AP-mode startup rejection", 0);
		return stop_status == 0 ? 1 : -1;
	}
	if (vpn_client_read_start_config_snapshot(&config) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(VPNC_LOG_NAME,
			   "cannot read/validate VPN client startup configuration; refusing startup (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
	i_type = config.type;

	/*
	 * Reconcile every VPN-client protocol before replaying a saved PPP route
	 * lease or launching a replacement. The OpenVPN client is an independent
	 * owner: its PID identity must still block a PPTP/L2TP start even when the
	 * selected NVRAM protocol has changed since that daemon was launched.
	 * RUNNING wins over an unrelated UNKNOWN probe; otherwise uncertainty
	 * blocks destructive route cleanup and every new launch.
	 */
#if defined(APP_OPENVPN)
	openvpn_owner_state = firmware_update_openvpn_client_presence(
		&openvpn_owner_scan_error);
#endif
	pppd_scan_error = 0;
	l2tp_scan_error = 0;
	pppd_state = vpn_client_pppd_start_identity(
		(void *)VPNC_PPP_LINK_PIDFILE, &pppd_scan_error);
	l2tp_state = firmware_update_vpn_client_presence(&l2tp_scan_error);
	pppd_state = vpn_client_pppd_start_policy_combine_presence_with_openvpn(
		pppd_state, l2tp_state,
#if defined(APP_OPENVPN)
		openvpn_owner_state
#else
		PROCESS_PRESENCE_ABSENT
#endif
		);
	route_cleanup_status =
		vpn_client_pppd_start_policy_prepare_route_lease(
			pppd_state, vpn_client_pppd_start_replay_route_lease,
			NULL, &already_running);
	if (already_running) {
		free(config.pppd_options);
		logmessage(VPNC_LOG_NAME,
			   "VPN client process is already running; leaving its route lease and configuration untouched");
		return 1;
	}
	if (route_cleanup_status != 0) {
		if (pppd_state != PROCESS_PRESENCE_ABSENT &&
		    pppd_state != PROCESS_PRESENCE_RUNNING) {
#if defined(APP_OPENVPN)
			saved_errno = pppd_scan_error > 0 ? pppd_scan_error :
				(l2tp_scan_error > 0 ? l2tp_scan_error :
				 (openvpn_owner_scan_error > 0 ?
				  openvpn_owner_scan_error : route_cleanup_status));
#else
			saved_errno = pppd_scan_error > 0 ? pppd_scan_error :
				(l2tp_scan_error > 0 ? l2tp_scan_error :
				 route_cleanup_status);
#endif
			logmessage(VPNC_LOG_NAME,
				   "cannot verify VPN client process ownership; refusing startup (status=%d)",
				   saved_errno);
		} else {
			saved_errno = route_cleanup_status;
			logmessage(VPNC_LOG_NAME,
				   "refusing VPN client startup while previous route lease cleanup is pending (status=%d)",
				   saved_errno);
		}
		free(config.pppd_options);
		errno = saved_errno;
		return -1;
	}

	if (!config.enabled) {
		free(config.pppd_options);
		return 1;
	}

#if defined(APP_OPENVPN)
	if (i_type == 2) {
		enum process_presence openvpn_state;
		enum process_presence_start_action openvpn_action;
		int openvpn_scan_error = 0;

		openvpn_state = firmware_update_openvpn_client_presence(
			&openvpn_scan_error);
		openvpn_action =
			process_presence_start_action_for_state(openvpn_state);
		if (openvpn_action == PROCESS_PRESENCE_START_NOTIFY) {
			free(config.pppd_options);
			logmessage(VPNC_LOG_NAME,
				   "OpenVPN client is already running; leaving its credentials and configuration untouched");
			return 1;
		}
		if (openvpn_action != PROCESS_PRESENCE_START_NEW) {
			saved_errno = openvpn_scan_error > 0 ?
				openvpn_scan_error : EIO;
			free(config.pppd_options);
			logmessage(VPNC_LOG_NAME,
				   "cannot verify OpenVPN client process identity; refusing duplicate startup (errno=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}
		free(config.pppd_options);
		/* Normalize OpenVPN's legacy positive config-failure result. */
		errno = 0;
		openvpn_start_status = start_openvpn_client();
		openvpn_start_errno = errno;
		openvpn_start_status = vpn_client_openvpn_start_status_normalize(
			openvpn_start_status, openvpn_start_errno, &saved_errno);
		if (openvpn_start_status != 0)
			errno = saved_errno;
		return openvpn_start_status;
	}
#endif

	cleanup_status = vpn_client_clear_runtime_state_status();
	if (cleanup_status != 0) {
		free(config.pppd_options);
		logmessage(VPNC_LOG_NAME,
			   "refusing VPN client startup: cannot clear stale runtime DNS/state (status=%d)",
			   cleanup_status);
		errno = cleanup_status;
		return -1;
	}

	vpnc_opt = VPN_CLIENT_PPPD_OPTIONS;
	if (ppp_options_directory_ready("/tmp/ppp") != 0 ||
	    ppp_options_symlink_ready(VPNC_PPP_UP_SCRIPT, "/sbin/rc") != 0 ||
	    ppp_options_symlink_ready(VPNC_PPP_DW_SCRIPT, "/sbin/rc") != 0) {
		saved_errno = errno ? errno : EIO;
		free(config.pppd_options);
		logmessage(VPNC_LOG_NAME,
			   "refusing PPP VPN startup because callback directory/links are unsafe (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	i_auth = config.auth;
	i_mppe = config.mppe;
	fp = ppp_options_file_open(vpnc_opt);
	if (!fp) {
		saved_errno = errno ? errno : EIO;
		free(config.pppd_options);
		logmessage(VPNC_LOG_NAME, "cannot safely open private PPP options (errno=%d)", saved_errno);
		errno = saved_errno;
		return -1;
	}

	fprintf(fp, "noauth\n");
	fprintf(fp, "user '%s'\n", config.user_line);
	fprintf(fp, "password '%s'\n", config.pass_line);
	fprintf(fp, "refuse-eap\n");
	if (i_auth == 1) {
		fprintf(fp, "refuse-pap\n");
		fprintf(fp, "refuse-chap\n");
		fprintf(fp, "refuse-mschap\n");
	} else if (i_auth == 2) {
		fprintf(fp, "refuse-pap\n");
		fprintf(fp, "refuse-mschap\n");
		fprintf(fp, "refuse-mschap-v2\n");
	} else if (i_auth == 3) {
		fprintf(fp, "refuse-chap\n");
		fprintf(fp, "refuse-mschap\n");
		fprintf(fp, "refuse-mschap-v2\n");
	}
	if (i_type != 1) {
		fprintf(fp, "plugin pptp.so\n");
		fprintf(fp, "pptp_server '%s'\n", config.peer_line);
		fprintf(fp, "route_rdgw %d\n", config.default_route ? 2 : 0);
		fprintf(fp, "persist\n");
		fprintf(fp, "linkname %s\n", VPNC_PPP_LINK_NAME);
	}
	fprintf(fp, "mtu %d\n", config.mtu);
	fprintf(fp, "mru %d\n", config.mru);
	fprintf(fp, "maxfail %d\n", 0);		// pppd re-call count (0=infinite)
	fprintf(fp, "holdoff %d\n", 10);	// pppd re-call time (10s)
	fprintf(fp, "ipcp-accept-remote ipcp-accept-local\n");
	fprintf(fp, "noipdefault\n");
	fprintf(fp, "usepeerdns\n");
	fprintf(fp, "default-asyncmap\n");
	fprintf(fp, "nopcomp noaccomp\n");
	fprintf(fp, "novj nobsdcomp nodeflate\n");
	if (i_mppe == 3) {
		fprintf(fp, "nomppe nomppc\n");
	} else {
		if (i_mppe == 1) {
			fprintf(fp, "+mppe\n");
			fprintf(fp, "-mppe-40\n");
			fprintf(fp, "+mppe-128\n");
		} else if (i_mppe == 2) {
			fprintf(fp, "+mppe\n");
			fprintf(fp, "+mppe-40\n");
			fprintf(fp, "-mppe-128\n");
		} else {
			fprintf(fp, "+mppe-40\n");
			fprintf(fp, "+mppe-128\n");
		}
		fprintf(fp, "nomppe-stateful\n");
	}
	if (i_type == 1)
		fprintf(fp, "lcp-max-terminate %d\n", 0);
	fprintf(fp, "lcp-echo-interval %d\n", 20);
	fprintf(fp, "lcp-echo-failure %d\n", 6);
	fprintf(fp, "lcp-echo-adaptive\n");
	fprintf(fp, "ip-up-script %s\n", VPNC_PPP_UP_SCRIPT);
	fprintf(fp, "ip-down-script %s\n", VPNC_PPP_DW_SCRIPT);
	fprintf(fp, "minunit %d\n", VPNC_PPP_UNIT);
	fprintf(fp, "ktune\n");
	fprintf(fp, "%s\n", config.pppd_options);

	if (ppp_options_file_finish(fp, vpnc_opt) != 0) {
		int saved_errno = errno ? errno : EIO;

		if (ppp_options_file_remove(vpnc_opt) != 0)
			logmessage(VPNC_LOG_NAME,
				   "PPP options cleanup remains pending at '%s' (errno=%d)",
				   vpnc_opt, errno ? errno : EIO);
		free(config.pppd_options);
		logmessage(VPNC_LOG_NAME, "cannot flush or close private PPP options (errno=%d)", saved_errno);
		errno = saved_errno;
		return -1;
	}
	free(config.pppd_options);
	config.pppd_options = NULL;

	if (i_type == 1) {
		saved_errno = vpn_client_nvram_set_temp_status(
			NULL, "l2tp_cli_t", "1");
		if (saved_errno != 0) {
			logmessage(VPNC_LOG_NAME,
				   "refusing L2TP VPN client startup: cannot publish client ownership marker (status=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}
		errno = 0;
		xl2tpd_status = safe_start_xl2tpd_locked();
		/*
		 * Status 0 means this call launched xl2tpd and confirmed its child;
		 * status 1 means a shared daemon was already running. Both states
		 * require the VPNC connect request. A failed/unknown start must not
		 * proceed as if the tunnel were attached.
		 */
		if (xl2tpd_start_policy_vpnc_connect_required(xl2tpd_status)) {
			errno = 0;
			control_status = control_xl2tpd("c", "VPNC");
			if (control_status != 0) {
				saved_errno = errno ? errno : EIO;
				if (control_status != XL2TPD_START_STATUS_UNKNOWN) {
					cleanup_status = vpn_client_nvram_set_temp_status(
						NULL, "l2tp_cli_t", "0");
					if (cleanup_status != 0)
						logmessage(VPNC_LOG_NAME,
							   "cannot roll back L2TP client ownership marker (status=%d)",
							   cleanup_status);
				} else {
					logmessage(VPNC_LOG_NAME,
						   "retaining VPNC marker because xl2tpd connect outcome is unknown (errno=%d)",
						   saved_errno);
				}
				logmessage(VPNC_LOG_NAME,
					   "cannot connect VPNC tunnel through xl2tpd control FIFO (errno=%d)",
					   saved_errno);
				errno = saved_errno;
				return -1;
			}
		} else {
			saved_errno = errno ? errno : EIO;
			if (xl2tpd_status != XL2TPD_START_STATUS_UNKNOWN) {
				cleanup_status = vpn_client_nvram_set_temp_status(
					NULL, "l2tp_cli_t", "0");
				if (cleanup_status != 0)
					logmessage(VPNC_LOG_NAME,
						   "cannot roll back L2TP client ownership marker (status=%d)",
						   cleanup_status);
			} else {
				logmessage(VPNC_LOG_NAME,
					   "retaining L2TP client ownership marker because xl2tpd presence is unknown (errno=%d)",
					   saved_errno);
			}
			logmessage(VPNC_LOG_NAME,
				   "cannot start or verify shared xl2tpd daemon (errno=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}
	} else {
		saved_errno = vpn_client_nvram_set_temp_status(
			NULL, "l2tp_cli_t", "0");
		if (saved_errno != 0) {
			logmessage(VPNC_LOG_NAME,
				   "refusing PPP VPN client startup: cannot clear L2TP ownership marker (status=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}
		errno = 0;
		pppd_launch_status = eval("/usr/sbin/pppd", "file", vpnc_opt);
		pppd_launch_errno = errno;
		if (pppd_launch_status != 0) {
			saved_errno = rc_service_eval_failure_errno(
				pppd_launch_status, pppd_launch_errno);
			logmessage(VPNC_LOG_NAME,
				   "pppd launcher failed (status=%d, errno=%d)",
				   pppd_launch_status, saved_errno);
			errno = saved_errno;
			return -1;
		}
		if (vpn_client_pppd_start_policy_wait_for_identity_with_rollback(
			    vpn_client_pppd_start_identity,
			    vpn_client_pppd_start_wait,
			    vpn_client_pppd_start_rollback_with_grace,
			    (void *)VPNC_PPP_LINK_PIDFILE, &pppd_wait_status,
			    &pppd_rollback_status) != 0) {
			saved_errno = pppd_wait_status > 0 ? pppd_wait_status : EIO;
			if (pppd_rollback_status != 0)
				logmessage(VPNC_LOG_NAME,
					   "pppd startup rollback incomplete (status=%d)",
					   pppd_rollback_status);
			logmessage(VPNC_LOG_NAME,
				   "pppd did not reach confirmed running state (errno=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}
		return 0;
	}
	return 0;
}

int
start_vpn_client(void)
{
	int lock_fd, result, saved_errno;

	lock_fd = vpn_server_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		logmessage(VPNC_LOG_NAME, "cannot lock VPN server lifecycle for client start (errno=%d)", errno);
		return -1;
	}
	result = start_vpn_client_locked();
	saved_errno = errno;
	if (vpn_server_lifecycle_lock_release(lock_fd) != 0) {
		int release_errno = errno ? errno : EIO;
		logmessage(VPNC_LOG_NAME, "cannot release VPN server lifecycle lock after client start (errno=%d)",
			   release_errno);
		if (result >= 0) {
			result = -1;
			saved_errno = release_errno;
		}
	}
	if (result < 0 && saved_errno)
		errno = saved_errno;
	return result;
}

static int
stop_vpn_client_ppp(int stop_xl2tpd)
{
	char pidfile[64];
	const char *pidfile_paths[2];
	char *svcs[] = { "xl2tpd", NULL };
	int length;

	length = snprintf(pidfile, sizeof(pidfile), "/var/run/ppp-%s.pid",
			  VPNC_PPP_LINK_NAME);
	if (length < 0 || length >= (int)sizeof(pidfile)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	pidfile_paths[0] = pidfile;
	pidfile_paths[1] = NULL;
	return kill_services_with_pidfiles(stop_xl2tpd ? svcs : NULL,
					   pidfile_paths, "pppd", 0, 5, 1);
}

static int
vpn_client_pppd_start_rollback(void *context)
{
	const char *pidfile = (const char *)context;
	int stop_status;

	if (!pidfile || strcmp(pidfile, VPNC_PPP_LINK_PIDFILE) != 0) {
		errno = EINVAL;
		return EINVAL;
	}
	stop_status = stop_vpn_client_ppp(0);
	if (stop_status == 0)
		return 0;
	if (stop_status > 0)
		return stop_status;
	return errno > 0 ? errno : EIO;
}

static int
vpn_client_pppd_start_grace_wait(void *context, unsigned int seconds)
{
	(void)context;
	if (service_wait_seconds(seconds) == 0)
		return 0;
	return errno > 0 ? errno : EIO;
}

/*
 * The caller holds the VPN lifecycle lock. A PID-file stop can finish with an
 * empty target set when pppd has not published its linkname PID file yet.
 * Keep checking that exact PID-file identity so a late detached child is
 * stopped before a failed startup returns.
 */
static int
vpn_client_pppd_start_rollback_with_grace(void *context)
{
	const char *pidfile = (const char *)context;
	int start_errno = errno > 0 ? errno : EIO;
	int stop_status = 0, scan_error = 0;
	enum process_presence final_state = PROCESS_PRESENCE_UNKNOWN;

	if (!pidfile || strcmp(pidfile, VPNC_PPP_LINK_PIDFILE) != 0) {
		errno = EINVAL;
		return EINVAL;
	}
	(void)detached_daemon_start_rollback_with_grace_ops(
		-1, start_errno, vpn_client_pppd_start_rollback,
		vpn_client_pppd_start_identity, vpn_client_pppd_start_grace_wait,
		context, 1U, 3U, &stop_status, &final_state, &scan_error);
	if (final_state == PROCESS_PRESENCE_ABSENT)
		return stop_status;
	if (final_state == PROCESS_PRESENCE_RUNNING)
		return EBUSY;
	return scan_error > 0 ? scan_error : EIO;
}

static int
stop_vpn_client_locked(void)
{
	int stop_status, scan_error, control_status;
	int cleanup_status = 0, route_status, config_status, route_cleanup_status;
	int xl2tpd_vpnc_active = 0;
	struct process_snapshot snapshot;
	enum process_presence presence;
	enum process_presence_start_action action;

	/* Unknown NVRAM ownership is just as unsafe as unknown process presence. */
	config_status = get_xl2tpd_vpnc_active(&xl2tpd_vpnc_active);
	if (config_status != 0) {
		int saved_errno = errno ? errno : EIO;
		logmessage(VPNC_LOG_NAME,
			   "refusing VPN client cleanup: xl2tpd ownership is unknown (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
	action = PROCESS_PRESENCE_START_NEW;
	if (xl2tpd_vpnc_active) {
		presence = process_inventory_scan("xl2tpd", &snapshot);
		scan_error = snapshot.error;
		process_snapshot_release(&snapshot);
		action = process_presence_start_action_for_state(presence);
		if (action == PROCESS_PRESENCE_START_ABORT) {
			int saved_errno = scan_error ? scan_error : EIO;
			logmessage(VPNC_LOG_NAME,
				   "refusing VPN client cleanup because xl2tpd process inventory is unknown (errno=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}
	}

	stop_status = stop_vpn_client_ppp(0);
	if (stop_status != 0) {
		logmessage(VPNC_LOG_NAME,
			   "refusing VPN client cleanup: PPP link PID identity is unknown or active (status=%d)",
			   stop_status);
		return stop_status;
	}
	if (action == PROCESS_PRESENCE_START_NOTIFY) {
		control_status = control_xl2tpd("d", "VPNC");
		if (control_status != 0) {
			int saved_errno = errno ? errno : EIO;
			logmessage(VPNC_LOG_NAME,
				   "cannot disconnect VPNC tunnel through xl2tpd control FIFO (errno=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}
	}

#if defined(APP_OPENVPN)
	stop_status = stop_openvpn_client();
	if (stop_status != 0) {
		logmessage(VPNC_LOG_NAME,
			   "refusing VPN client cleanup because OpenVPN stop is incomplete (status=%d, errno=%d)",
			   stop_status, errno ? errno : EIO);
		return stop_status;
	}
#endif

	route_cleanup_status = vpn_client_route_lease_replay_saved();
	cleanup_status = route_status_accumulate(cleanup_status, route_cleanup_status);
	if (route_cleanup_status != 0)
		logmessage(VPNC_LOG_NAME,
			   "cannot remove exact VPN client route lease after PPP teardown; retaining session markers (status=%d)",
			   route_cleanup_status);

	route_status = restore_dns_from_vpnc();
	cleanup_status = route_status_accumulate(cleanup_status, route_status);
	if (route_status != 0)
		logmessage(VPNC_LOG_NAME,
			   "cannot restore DNS state after VPN client stop (status=%d)",
			   route_status);

	if (route_cleanup_status == 0) {
		route_status = vpn_client_nvram_set_temp_status(
			NULL, "l2tp_cli_t", "0");
		cleanup_status = route_status_accumulate(cleanup_status, route_status);
		if (route_status != 0)
			logmessage(VPNC_LOG_NAME,
				   "cannot clear L2TP VPN client ownership marker after stop (status=%d)",
				   route_status);

		route_status = vpn_client_nvram_set_temp_status(
			NULL, "vpnc_state_t", "0");
		cleanup_status = route_status_accumulate(cleanup_status, route_status);
		if (route_status != 0)
			logmessage(VPNC_LOG_NAME,
				   "cannot clear VPN client state after stop (status=%d)",
				   route_status);
	}

	if (ppp_callback_link_remove_from_directory(
		    "/tmp/ppp", "/sbin/rc", VPNC_PPP_UP_SCRIPT) != 0) {
		route_status = errno ? errno : EIO;
		cleanup_status = route_status_accumulate(cleanup_status, route_status);
		logmessage(VPNC_LOG_NAME,
			   "cannot safely remove VPN up callback link (status=%d)",
			   route_status);
	}
	if (ppp_callback_link_remove_from_directory(
		    "/tmp/ppp", "/sbin/rc", VPNC_PPP_DW_SCRIPT) != 0) {
		route_status = errno ? errno : EIO;
		cleanup_status = route_status_accumulate(cleanup_status, route_status);
		logmessage(VPNC_LOG_NAME,
			   "cannot safely remove VPN down callback link (status=%d)",
			   route_status);
	}
	return cleanup_status;
}

/*
 * The caller already owns vpn_server_lifecycle_lock. Do not call the public
 * stop_vpn_client() wrapper here: POSIX F_SETLK locks are process-associated,
 * so an inner F_UNLCK/close would release the caller's outer lock too.
 */
int
stop_vpn_client_under_lifecycle_lock(void)
{
	int stop_status, restart_status, saved_errno;

	stop_status = stop_vpn_client_locked();
	if (stop_status != 0) {
		/*
		 * The locked stop may already have torn down PPP before a later
		 * L2TP control or OpenVPN cleanup step fails. Firmware preparation
		 * must not leave the configured VPN client half-stopped on abort.
		 */
		saved_errno = errno ? errno : EIO;
		restart_status = restart_vpn_client_locked();
		if (restart_status != 0)
			logmessage(LOGNAME,
				   "VPN client stop failed and rollback restart was incomplete (status=%d, errno=%d)",
				   restart_status, errno ? errno : EIO);
		/* Keep the original stop error authoritative for the firmware caller. */
		errno = saved_errno;
	}
	return stop_status;
}

int
stop_vpn_client(void)
{
	int lock_fd, result, saved_errno;

	lock_fd = vpn_server_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		errno = saved_errno;
		logmessage(VPNC_LOG_NAME,
			   "cannot lock VPN server lifecycle for client stop (errno=%d)",
			   saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
	result = stop_vpn_client_locked();
	saved_errno = errno;
	if (vpn_server_lifecycle_lock_release(lock_fd) != 0) {
		int release_errno = errno ? errno : EIO;
		logmessage(VPNC_LOG_NAME,
			   "cannot release VPN server lifecycle lock after client stop (errno=%d)",
			   release_errno);
		if (result == 0) {
			result = -1;
			saved_errno = release_errno;
		}
	}
	if (result != 0 && saved_errno)
		errno = saved_errno;
	return result;
}

static int
stop_vpn_client_force(void)
{
	int stop_status, config_status, xl2tpd_vpnc_active = 0;

	config_status = get_xl2tpd_vpnc_active(&xl2tpd_vpnc_active);
	if (config_status != 0) {
		int saved_errno = errno ? errno : EIO;
		logmessage(VPNC_LOG_NAME,
			   "refusing forced VPN client restart: xl2tpd ownership is unknown (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
	if (!xl2tpd_vpnc_active)
		return 0;
	stop_status = stop_vpn_client_ppp(1);
	if (stop_status != 0) {
		logmessage(VPNC_LOG_NAME,
			   "refusing forced VPN client restart: PPP/xl2tpd identity preflight failed (status=%d)",
			   stop_status);
		return stop_status;
	}
	xl2tpd_killed_vpnc = 1;
	return 0;
}

static int
vpn_client_read_shared_xl2tpd_dependencies(int *wan_l2tp_enabled,
                                           int *vpn_server_l2tp_enabled)
{
	struct nvram_transaction transaction;
	int wan_enabled = 0, server_enabled = 0;
	int status, saved_errno = 0, end_status;

	if (!wan_l2tp_enabled || !vpn_server_l2tp_enabled) {
		errno = EINVAL;
		return -1;
	}
	if (nvram_transaction_begin(&transaction) != 0)
		return -1;

	status = vpn_client_read_transaction_int(
		&transaction, "l2tp_wan_t", 0, 0, 1, &wan_enabled);
	if (status == 0)
		status = vpn_client_read_transaction_int(
			&transaction, "l2tp_srv_t", 0, 0, 1, &server_enabled);
	if (status != 0)
		saved_errno = status;

	end_status = nvram_transaction_end(&transaction);
	if (status == 0 && end_status != 0)
		saved_errno = errno ? errno : EIO;
	if (saved_errno != 0) {
		errno = saved_errno;
		return -1;
	}

	*wan_l2tp_enabled = wan_enabled;
	*vpn_server_l2tp_enabled = server_enabled;
	return 0;
}

static int
vpn_client_restore_shared_xl2tpd_locked(const char *phase, int allow_server_listener)
{
	int dependency_status, saved_errno = 0;
	int wan_l2tp_enabled = 0, vpn_server_l2tp_enabled = 0;
	int restore_status;

	if (allow_server_listener != 0 && allow_server_listener != 1) {
		errno = EINVAL;
		return EINVAL;
	}
	if (!xl2tpd_killed_vpnc)
		return 0;

	dependency_status = vpn_client_read_shared_xl2tpd_dependencies(
		&wan_l2tp_enabled, &vpn_server_l2tp_enabled);
	if (dependency_status != 0)
		saved_errno = errno ? errno : EIO;

	if (!vpn_client_restart_should_attempt_restore_shared_xl2tpd(
		    xl2tpd_killed_vpnc, dependency_status,
		    wan_l2tp_enabled, vpn_server_l2tp_enabled))
		return 0;

	/* Unknown dependency state requires conservative daemon restoration. */
	/* A client restart must not bypass the shared VPN server firewall gate. */
	restore_status = allow_server_listener ? safe_start_xl2tpd_locked() :
		safe_start_xl2tpd_clients_locked();
	if (restore_status < 0)
		logmessage(VPNC_LOG_NAME,
			   "cannot restore shared xl2tpd daemon %s (status=%d, errno=%d)",
			   phase, restore_status, errno ? errno : EIO);
	if (dependency_status != 0) {
		logmessage(VPNC_LOG_NAME,
			   "cannot verify shared xl2tpd dependencies %s; restoration was attempted (errno=%d)",
			   phase, saved_errno);
		errno = saved_errno;
		return -1;
	}
	return restore_status < 0 ? restore_status : 0;
}

static int
restart_vpn_client_locked(void)
{
	int stop_status, start_status, restore_status, firewall_status;
	int saved_errno = 0;
	int ap_mode = 0, ap_mode_status, stop_for_ap_mode;

	ap_mode_status = get_ap_mode_status(&ap_mode);
	ap_mode_status = vpn_ap_mode_router_service_stop_required(
		ap_mode_status, ap_mode, &stop_for_ap_mode);
	if (ap_mode_status != 0) {
		saved_errno = ap_mode_status;
		logmessage(VPNC_LOG_NAME,
			   "cannot determine router/AP mode; refusing VPN client restart (status=%d)",
			   saved_errno);
		(void)vpn_client_stop_for_router_gate(
			"after AP-mode read failure during restart", saved_errno);
		return -1;
	}
	if (stop_for_ap_mode)
		return vpn_client_stop_for_router_gate(
			"after AP-mode restart rejection", 0);

	xl2tpd_killed_vpnc = 0;
	stop_status = stop_vpn_client_force();
	if (stop_status != 0)
		return stop_status;
	stop_status = stop_vpn_client_locked();
	if (stop_status != 0) {
		saved_errno = errno ? errno : EIO;
		/*
		 * Forced stop may already have removed the shared xl2tpd daemon.
		 * Restore on unreadable dependency state as well as active users.
		 */
		restore_status = vpn_client_restore_shared_xl2tpd_locked(
			"after incomplete VPN client teardown", 1);
		if (restore_status < 0) {
			int restore_errno = errno ? errno : EIO;
			logmessage(VPNC_LOG_NAME,
				   "cannot restore shared xl2tpd after incomplete VPN client teardown (status=%d, errno=%d)",
				   restore_status, restore_errno);
		}
		errno = saved_errno;
		return stop_status;
	}

	/* Preserve the stop/start settling interval when sleep is interrupted. */
	xl2tpd_start_policy_wait_full_delay(1, sleep);
	start_status = start_vpn_client_locked();
	if (start_status != 0)
		saved_errno = errno ? errno : EIO;
	firewall_status = restart_firewall();
	if (start_status == 0 && firewall_status != 0) {
		start_status = firewall_status;
		saved_errno = errno ? errno : EIO;
		logmessage(VPNC_LOG_NAME,
			   "VPN client restarted but firewall/UPnP refresh failed (status=%d)",
			   firewall_status);
	}

	/* Recreate shared xl2tpd when dependencies are present or unreadable. */
	restore_status = vpn_client_restore_shared_xl2tpd_locked(
		"after VPN client restart",
		vpn_client_restart_restore_allows_server_listener(firewall_status));
	if (restore_status < 0 && start_status == 0) {
		start_status = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (start_status != 0 && saved_errno != 0)
		errno = saved_errno;
	return start_status;
}

int
restart_vpn_client(void)
{
	int lock_fd, result, saved_errno;

	lock_fd = vpn_server_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		logmessage(VPNC_LOG_NAME, "cannot lock VPN server lifecycle for client restart (errno=%d)", errno);
		return -1;
	}
	result = restart_vpn_client_locked();
	saved_errno = errno;
	if (vpn_server_lifecycle_lock_release(lock_fd) != 0) {
		int release_errno = errno ? errno : EIO;
		logmessage(VPNC_LOG_NAME, "cannot release VPN server lifecycle lock after client restart (errno=%d)",
			   release_errno);
		if (result == 0) {
			result = -1;
			saved_errno = release_errno;
		}
	}
	if (result != 0 && saved_errno)
		errno = saved_errno;
	return result;
}

int
restore_dns_from_vpnc(void)
{
	char *vpnc_dns = NULL;
	int api_result, saved_errno, status, snapshot_read_status;
	int snapshot_clear_status = 0, domain_status, refresh_status;

	errno = 0;
	api_result = nvram_get_checked("vpnc_dns_t", &vpnc_dns);
	saved_errno = errno;
	status = vpn_client_nvram_read_status(api_result, saved_errno,
					     vpnc_dns != NULL);
	snapshot_read_status = status;
	if (snapshot_read_status != 0) {
		logmessage(VPNC_LOG_NAME,
			   "cannot read VPN DNS snapshot for resolver cleanup (status=%d)",
			   snapshot_read_status);
	} else {
		if (api_result == 1 && vpnc_dns[0] != '\0') {
			snapshot_clear_status = vpn_client_nvram_set_temp_status(
				NULL, "vpnc_dns_t", "");
			if (snapshot_clear_status != 0) {
				logmessage(VPNC_LOG_NAME,
					   "cannot clear VPN DNS snapshot before resolver rebuild (status=%d)",
					   snapshot_clear_status);
				status = route_status_accumulate(status,
								 snapshot_clear_status);
			}
		}

		/*
		 * Rebuild even when the snapshot is already empty. A previous
		 * attempt may have cleared NVRAM successfully but failed to
		 * publish the resolver file; without this reconciliation retry,
		 * stale VPN DNS entries would survive every later down/stop call.
		 * Do not rebuild if clearing a non-empty snapshot failed, or the
		 * still-published VPN servers would simply be added again.
		 */
		if (vpn_client_dns_restore_refresh_required(
			    snapshot_read_status, snapshot_clear_status)) {
			refresh_status = refresh_resolvconf_nonfatal(
				"VPN client DNS restoration", 0);
			status = route_status_accumulate(status, refresh_status);
		}
	}

	/* Domain state is independent: attempt cleanup even after DNS errors. */
	domain_status = vpn_client_nvram_clear_domain_snapshot(
		vpn_client_nvram_set_temp_status, NULL);
	if (domain_status != 0)
		logmessage(VPNC_LOG_NAME,
			   "cannot clear VPN domain snapshot (status=%d)",
			   domain_status);
	status = route_status_accumulate(status, domain_status);
	if (status != 0)
		errno = status;
	return status;
}

/* NVRAM getter pointers may share a cache buffer; copy before the next read.
 * Missing string keys keep the legacy empty-value behavior. */
static int
vpn_client_route_nvram_begin(void *context)
{
	return nvram_transaction_begin((struct nvram_transaction *)context);
}

static int
vpn_client_route_nvram_get(void *context, const char *name, char **value)
{
	return nvram_transaction_get((struct nvram_transaction *)context,
				     name, value);
}

static int
vpn_client_route_nvram_end(void *context)
{
	return nvram_transaction_end((struct nvram_transaction *)context);
}

static int
vpn_client_route_lease_build_record(
	const char *ifname, const char *gateway,
	struct vpn_client_route_lease_record *record)
{
	struct nvram_transaction transaction;
	struct vpn_client_nvram_snapshot_field fields[5];
	char default_gateway[8];
	char remote_network[VPN_CLIENT_ROUTE_IPV4_SIZE];
	char remote_netmask[VPN_CLIENT_ROUTE_IPV4_SIZE];
	char local_address[64];
	char local_netmask[64];
	int status, default_route = 0, remote_configured = 0;

	if (!record || !vpn_client_callback_interface_is_valid(ifname) ||
	    !vpn_client_route_lease_ipv4_valid(gateway)) {
		errno = EINVAL;
		return EINVAL;
	}
	memset(record, 0, sizeof(*record));
	snprintf(record->ifname, sizeof(record->ifname), "%s", ifname);
	snprintf(record->gateway, sizeof(record->gateway), "%s", gateway);
	snprintf(record->remote_network, sizeof(record->remote_network), "0.0.0.0");
	snprintf(record->remote_netmask, sizeof(record->remote_netmask), "0.0.0.0");

	fields[0].name = "vpnc_dgw";
	fields[0].destination = default_gateway;
	fields[0].destination_size = sizeof(default_gateway);
	fields[1].name = "vpnc_rnet";
	fields[1].destination = remote_network;
	fields[1].destination_size = sizeof(remote_network);
	fields[2].name = "vpnc_rmsk";
	fields[2].destination = remote_netmask;
	fields[2].destination_size = sizeof(remote_netmask);
	fields[3].name = "lan_ipaddr";
	fields[3].destination = local_address;
	fields[3].destination_size = sizeof(local_address);
	fields[4].name = "lan_netmask";
	fields[4].destination = local_netmask;
	fields[4].destination_size = sizeof(local_netmask);

	status = vpn_client_nvram_copy_snapshot(
		fields, (unsigned int)(sizeof(fields) / sizeof(fields[0])),
		vpn_client_route_nvram_begin, vpn_client_route_nvram_get,
		vpn_client_route_nvram_end, &transaction);
	if (status != 0) {
		errno = status;
		logmessage(VPNC_LOG_NAME,
			   "cannot snapshot VPN client route configuration (status=%d)",
			   status);
		return status;
	}
	status = vpn_client_route_lease_default_route_config_status(
		default_gateway, &default_route);
	if (status != 0) {
		errno = status;
		logmessage(VPNC_LOG_NAME,
			   "invalid VPN client default-route selector (status=%d)",
			   status);
		return status;
	}
	record->default_route = default_route ? 1U : 0U;

	status = vpn_client_route_lease_remote_config_status(
		remote_network, remote_netmask, &remote_configured);
	if (status != 0) {
		errno = status;
		return status;
	}
	if (!remote_configured)
		return 0;

	status = vpn_client_route_lease_lan_config_status(
		local_address, local_netmask);
	if (status != 0) {
		errno = status;
		return status;
	}
	if (!is_same_subnet2(remote_network, local_address,
			     remote_netmask, local_netmask)) {
		record->remote_route = 1U;
		snprintf(record->remote_network, sizeof(record->remote_network),
			 "%s", remote_network);
		snprintf(record->remote_netmask, sizeof(record->remote_netmask),
			 "%s", remote_netmask);
	}
	return 0;
}

static int
vpn_client_route_lease_system_operation(
	void *context, const char *ifname, const char *destination,
	const char *gateway, const char *netmask, int add)
{
	(void)context;
	if (add)
		return route_add((char *)ifname, 0, (char *)destination,
				 (char *)gateway, (char *)netmask);
	return route_del((char *)ifname, 0, (char *)destination,
			 (char *)gateway, (char *)netmask);
}

static int
vpn_client_route_lease_apply_record(
	const struct vpn_client_route_lease_record *record, int add)
{
	/*
	 * Let the policy validate the complete journal record before treating an
	 * empty route intent as a successful no-op. Bypassing apply() here would
	 * accept malformed route-less records that never reach its validation.
	 */
	return vpn_client_route_lease_apply(
		record, add, vpn_client_route_lease_system_operation, NULL);
}

static int
vpn_client_route_lease_publish_record_ex(
	const struct vpn_client_route_lease_record *record, int *published)
{
	if (published)
		*published = 0;
	if (!record)
		return EINVAL;
	if (vpn_client_route_lease_file_publish_ex(
		    VPN_CLIENT_ROUTE_LEASE_FILE, record, published) != 0)
		return errno ? errno : EIO;
	return 0;
}

static int
vpn_client_route_lease_replay_saved(void)
{
	struct vpn_client_route_lease_record record;
	int present = 0, status;

	if (vpn_client_route_lease_file_read(
		    VPN_CLIENT_ROUTE_LEASE_FILE, &record, &present) != 0)
		return errno ? errno : EIO;
	if (!present)
		return 0;
	status = vpn_client_route_lease_apply_record(&record, 0);
	if (status != 0)
		return status;
	if (vpn_client_route_lease_file_remove(
		    VPN_CLIENT_ROUTE_LEASE_FILE) != 0)
		return errno ? errno : EIO;
	return 0;
}

/*
 * A PPP callback runs in a child of pppd and may outlive a client stop.
 * Serialize with client/WAN/server lifecycle transitions, then authenticate
 * both the direct parent and its current per-interface identity pidfile.
 */
static int
vpn_client_callback_session_is_current(const char *ifname)
{
	const char *pid_text;
	pid_t parent_pid;
	char pidfile[64];
	struct process_identity identity;
	enum process_presence state;
	int path_length;

	if (!vpn_client_callback_interface_is_valid(ifname)) {
		errno = EINVAL;
		return -1;
	}

	pid_text = safe_getenv("PPPD_PID");
	parent_pid = getppid();
	path_length = snprintf(pidfile, sizeof(pidfile),
			       "/var/run/%s.pid", ifname);
	if (path_length < 0 || path_length >= (int)sizeof(pidfile)) {
		errno = ENAMETOOLONG;
		return -1;
	}

	state = process_pidfile_read_identity(pidfile, "pppd", &identity);
	if (state != PROCESS_PRESENCE_RUNNING) {
		if (state == PROCESS_PRESENCE_ABSENT)
			errno = ESRCH;
		else if (!errno)
			errno = EIO;
		return -1;
	}

	return vpn_client_callback_session_matches(
		ifname, pid_text, parent_pid, identity.pid);
}

/* Hold the same inode lock as start/stop/restart through every side effect. */
static int
vpn_client_callback_lifecycle_enter(const char *ifname, int *lifecycle_fd)
{
	int fd, current, saved_errno, release_errno;

	if (!lifecycle_fd) {
		errno = EINVAL;
		return -1;
	}
	*lifecycle_fd = -1;
	fd = vpn_server_lifecycle_lock_acquire();
	if (fd < 0)
		return -1;

	current = vpn_client_callback_session_is_current(ifname);
	if (current != 1) {
		saved_errno = errno > 0 ? errno : EIO;
		if (vpn_server_lifecycle_lock_release(fd) != 0) {
			release_errno = errno > 0 ? errno : EIO;
			logmessage(VPNC_LOG_NAME,
				   "cannot release VPN client lifecycle lock after callback identity rejection (errno=%d)",
				   release_errno);
			errno = rc_service_callback_gate_release_errno(
				current, saved_errno, release_errno);
			return -1;
		}
		if (current < 0)
			errno = saved_errno;
		return current;
	}

	*lifecycle_fd = fd;
	return 1;
}

static int
vpn_client_callback_script_status(const char *script_name, const char *action)
{
	int wait_status, command_errno, status;

	errno = 0;
	wait_status = doSystem("%s %s", script_name, action);
	command_errno = errno;
	status = rc_service_system_command_status(wait_status, command_errno);
	if (status != 0)
		errno = status;
	return status;
}

int
ipup_vpnc_main(int argc, char **argv)
{
	int status = 0, route_status, refresh_status, api_result, read_errno;
	int pdns_status, vpnc_pdns = 0;
	int lifecycle_fd, callback_state, route_cleanup_status;
	int route_lease_published = 0;
	struct vpn_client_route_lease_record route_lease;
	char *pdns_value = NULL;
	char buf[256];
	char *script_name = VPN_CLIENT_UPDOWN_SCRIPT;
	char *ifname = safe_getenv("IFNAME");
	char *gw = getenv("IPREMOTE");

	if (argc < 2 || !argv || !argv[1] || !ifname ||
	    strcmp(argv[1], ifname) != 0) {
		errno = EINVAL;
		return -1;
	}
	callback_state = vpn_client_callback_lifecycle_enter(
		argv[1], &lifecycle_fd);
	if (callback_state <= 0) {
		if (callback_state == 0)
			logmessage(VPNC_LOG_NAME,
				   "ignoring stale VPN client up callback for %s", argv[1]);
		else {
			int callback_errno = errno > 0 ? errno : EIO;

			logmessage(VPNC_LOG_NAME,
				   "cannot authenticate VPN client up callback for %s (errno=%d)",
				   argv[1], callback_errno);
			rc_service_lifecycle_restore_errno(callback_errno);
		}
		return callback_state == 0 ? 0 : -1;
	}

	umask(0000);

	route_cleanup_status = vpn_client_route_lease_replay_saved();
	if (route_cleanup_status != 0) {
		status = route_status_accumulate(status, route_cleanup_status);
		logmessage(VPNC_LOG_NAME,
			   "refusing VPN up callback while prior route lease cleanup is pending (status=%d)",
			   route_cleanup_status);
		goto release_lifecycle;
	}
	route_status = vpn_client_route_lease_build_record(ifname, gw, &route_lease);
	if (route_status != 0) {
		status = route_status_accumulate(status, route_status);
		logmessage(VPNC_LOG_NAME,
			   "cannot build checked VPN client route lease (status=%d)",
			   route_status);
		goto release_lifecycle;
	}
	route_status = vpn_client_route_lease_publish_record_ex(
		&route_lease, &route_lease_published);
	if (route_status != 0) {
		status = route_status_accumulate(status, route_status);
		if (!route_lease_published) {
			logmessage(VPNC_LOG_NAME,
				   "cannot persist VPN route lease before route setup (status=%d)",
				   route_status);
			goto release_lifecycle;
		}
		logmessage(VPNC_LOG_NAME,
			   "VPN route lease was renamed but directory sync failed; continuing route setup to match the visible lease (status=%d)",
			   route_status);
	}
	route_status = vpn_client_route_lease_apply_record(&route_lease, 1);
	status = route_status_accumulate(status, route_status);

	set_vpn_balancing(ifname, 0);

	route_status = vpn_client_nvram_set_temp_status(
		NULL, "vpnc_state_t", "1");
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(VPNC_LOG_NAME,
			   "cannot publish VPN client up state (status=%d)", route_status);

	/* A failed policy read must not erase the previous DNS snapshot. */
	errno = 0;
	api_result = nvram_get_checked("vpnc_pdns", &pdns_value);
	read_errno = errno;
	pdns_status = vpn_client_nvram_read_dns_policy_status(
		api_result, read_errno, pdns_value, &vpnc_pdns);
	if (pdns_status != 0) {
		status = route_status_accumulate(status, pdns_status);
		logmessage(VPNC_LOG_NAME,
			   "cannot read VPN DNS push policy; preserving existing resolver state (status=%d)",
			   pdns_status);
	}

	buf[0] = 0;
	if (pdns_status == 0) {
		if (vpnc_pdns > 0) {
			char *value;

			value = getenv("DNS1");
			if (value)
				snprintf(buf, sizeof(buf), "%s", value);
			value = getenv("DNS2");
			if (value && strcmp(value, buf) != 0) {
				int buf_len = strlen(buf);
				snprintf(buf + buf_len, sizeof(buf) - buf_len, "%s%s", (buf_len) ? " " : "", value);
			}
		}

		route_status = vpn_client_nvram_set_temp_status(
			NULL, "vpnc_dns_t", buf);
		status = route_status_accumulate(status, route_status);
		if (route_status == 0) {
			refresh_status = refresh_resolvconf_nonfatal(
				"VPN client DNS update", 0);
			status = route_status_accumulate(status, refresh_status);
			if (refresh_status != 0)
				logmessage(VPNC_LOG_NAME,
					   "VPN client DNS resolver reconciliation failed (status=%d)",
					   refresh_status);
		} else
			logmessage(VPNC_LOG_NAME,
				   "cannot publish VPN client DNS snapshot (status=%d)",
				   route_status);
	}

	{
		int script_exists = 0, run_script = 0;

		route_status = check_if_file_exist_status(script_name, &script_exists);
		route_status = vpn_client_callback_optional_script_status(
			route_status, script_exists, &run_script);
		if (route_status != 0) {
			status = route_status_accumulate(status, route_status);
			logmessage(VPNC_LOG_NAME, "cannot inspect VPN client up hook (status=%d)",
				   route_status);
		} else if (run_script) {
			route_status = vpn_client_callback_script_status(script_name, "up");
			status = route_status_accumulate(status, route_status);
			if (route_status != 0)
				logmessage(VPNC_LOG_NAME, "VPN client up hook failed (status=%d)", route_status);
		}
	}

	release_lifecycle:
	if (vpn_server_lifecycle_lock_release(lifecycle_fd) != 0) {
		int release_errno = errno ? errno : EIO;

		logmessage(VPNC_LOG_NAME,
			   "cannot release VPN client lifecycle lock after up callback (errno=%d)",
			   release_errno);
		if (status == 0) {
			status = -1;
			errno = release_errno;
		}
	}
	return status;
}
int
ipdown_vpnc_main(int argc, char **argv)
{
	int status = 0, route_status, route_cleanup_status;
	int route_lease_present = 0, route_lease_published = 0;
	int route_lease_publish_status = 0;
	int lifecycle_fd, callback_state;
	struct vpn_client_route_lease_record route_lease;
	char *script_name = VPN_CLIENT_UPDOWN_SCRIPT;
	char *ifname = safe_getenv("IFNAME");
	char *gw = getenv("IPREMOTE");

	if (argc < 2 || !argv || !argv[1] || !ifname ||
	    strcmp(argv[1], ifname) != 0) {
		errno = EINVAL;
		return -1;
	}
	callback_state = vpn_client_callback_lifecycle_enter(
		argv[1], &lifecycle_fd);
	if (callback_state <= 0) {
		if (callback_state == 0)
			logmessage(VPNC_LOG_NAME,
				   "ignoring stale VPN client down callback for %s", argv[1]);
		else {
			int callback_errno = errno > 0 ? errno : EIO;

			logmessage(VPNC_LOG_NAME,
				   "cannot authenticate VPN client down callback for %s (errno=%d)",
				   argv[1], callback_errno);
			rc_service_lifecycle_restore_errno(callback_errno);
		}
		return callback_state == 0 ? 0 : -1;
	}

	umask(0000);

	route_cleanup_status = vpn_client_route_lease_file_read(
		VPN_CLIENT_ROUTE_LEASE_FILE, &route_lease, &route_lease_present);
	if (route_cleanup_status != 0)
		route_cleanup_status = errno ? errno : EIO;
	if (route_cleanup_status == 0 && !route_lease_present) {
		/* Compatibility path for an older session without a route journal. */
		route_cleanup_status = vpn_client_route_lease_build_record(
			ifname, gw, &route_lease);
		if (route_cleanup_status == 0) {
			route_lease_publish_status = vpn_client_route_lease_publish_record_ex(
				&route_lease, &route_lease_published);
			if (route_lease_publish_status != 0 && !route_lease_published)
				route_cleanup_status = route_lease_publish_status;
			else {
				status = route_status_accumulate(
					status, route_lease_publish_status);
				if (route_lease_publish_status != 0)
					logmessage(VPNC_LOG_NAME,
						   "VPN route lease is visible but directory sync failed; continuing down cleanup (status=%d)",
						   route_lease_publish_status);
				route_lease_present = 1;
			}
		}
	}
	if (route_cleanup_status == 0 && route_lease_present) {
		if (strcmp(route_lease.ifname, ifname) != 0 ||
		    (gw && gw[0] && strcmp(route_lease.gateway, gw) != 0)) {
			route_cleanup_status = EINVAL;
		} else {
			route_cleanup_status = vpn_client_route_lease_apply_record(
				&route_lease, 0);
			if (route_cleanup_status == 0 &&
			    vpn_client_route_lease_file_remove(
				VPN_CLIENT_ROUTE_LEASE_FILE) != 0)
				route_cleanup_status = errno ? errno : EIO;
		}
	}
	status = route_status_accumulate(status, route_cleanup_status);
	if (route_cleanup_status == 0) {
		route_status = vpn_client_nvram_set_temp_status(
			NULL, "vpnc_state_t", "0");
		status = route_status_accumulate(status, route_status);
		if (route_status != 0)
			logmessage(VPNC_LOG_NAME,
				   "cannot clear VPN client up state (status=%d)",
				   route_status);
	} else {
		logmessage(VPNC_LOG_NAME,
			   "VPN down callback retained route lease and session state for retry (status=%d)",
			   route_cleanup_status);
	}

	route_status = restore_dns_from_vpnc();
	status = route_status_accumulate(status, route_status);

	{
		int script_exists = 0, run_script = 0;

		route_status = check_if_file_exist_status(script_name, &script_exists);
		route_status = vpn_client_callback_optional_script_status(
			route_status, script_exists, &run_script);
		if (route_status != 0) {
			status = route_status_accumulate(status, route_status);
			logmessage(VPNC_LOG_NAME, "cannot inspect VPN client down hook (status=%d)",
				   route_status);
		} else if (run_script) {
			route_status = vpn_client_callback_script_status(script_name, "down");
			status = route_status_accumulate(status, route_status);
			if (route_status != 0)
				logmessage(VPNC_LOG_NAME, "VPN client down hook failed (status=%d)", route_status);
		}
	}

	if (vpn_server_lifecycle_lock_release(lifecycle_fd) != 0) {
		int release_errno = errno ? errno : EIO;

		logmessage(VPNC_LOG_NAME,
			   "cannot release VPN client lifecycle lock after down callback (errno=%d)",
			   release_errno);
		if (status == 0) {
			status = -1;
			errno = release_errno;
		}
	}
	return status;
}

