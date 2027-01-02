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
#include <unistd.h>
#include <string.h>
#include <net/route.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <ctype.h>

#include "rc.h"
#include "service_start_status.h"
#include <nvram_linux.h>
#include "vpn_server_lifecycle_lock.h"
#include "route_status_policy.h"
#include "ppp_options_file.h"
#include "ppp_wan_executable_preflight_policy.h"
#include "ppp_wan_option_policy.h"
#include "wan_ifname_policy.h"
#include "ppp_option_value_policy.h"
#include "ppp_callback_identity_policy.h"
#include "ppp_callback_generation_policy.h"
#include "ppp_callback_state_file.h"
#include "ppp_wan_ipup_policy.h"
#include "dhcp_lease_policy.h"
#include "wan_nvram_status_policy.h"
#include <process_inventory.h>
#include <process_pidfile.h>
#include "vpn_client_control_fifo.h"
#include "vpn_client_pppd_start_policy.h"
#include "xl2tpd_control_policy.h"
#include "xl2tpd_start_policy.h"
#include "service_wait_policy.h"
#include "l2tp_config_file.h"

#define PPP_WAN_SESSION_STATE_FILE "/tmp/ppp/wan-session.state"
#define PPP_WAN_SESSION_LOCK_FILE "/tmp/ppp/wan-session.lock"
#define PPP_WAN_SESSION_LOCK_ATTEMPTS 500
#define PPP_WAN_MWAN_MAX_LINKS 255U
#define PPP_WAN_MWAN_PIDFILE_PATH_SIZE 32
#define PPP_WAN_MWAN_OPTIONS_PATH_SIZE 64

struct ppp_wan_mwan_start_context {
	char pidfile_storage[PPP_WAN_MWAN_MAX_LINKS][PPP_WAN_MWAN_PIDFILE_PATH_SIZE];
	const char *pidfiles[PPP_WAN_MWAN_MAX_LINKS];
	char options_file_storage[PPP_WAN_MWAN_MAX_LINKS][PPP_WAN_MWAN_OPTIONS_PATH_SIZE];
	const char *options_files[PPP_WAN_MWAN_MAX_LINKS];
	unsigned int count;
};

/* Keep the lock inode stable while generation state is atomically replaced. */
static int
ppp_wan_session_state_lock(unsigned long *generation, int allow_empty)
{
	if (ppp_options_directory_ready("/tmp/ppp") != 0)
		return -1;
	return ppp_callback_state_file_lock(PPP_WAN_SESSION_LOCK_FILE,
					    PPP_WAN_SESSION_STATE_FILE,
					    generation, allow_empty,
					    PPP_WAN_SESSION_LOCK_ATTEMPTS);
}

static int
ppp_wan_session_state_unlock(int fd)
{
	return ppp_callback_state_file_unlock(fd);
}

/*
 * A new generation is published after old PPP processes are stopped. Check
 * the directory, lock inode and existing state first so a malformed or
 * inaccessible callback-state path cannot strand a working WAN session.
 */
static int
ppp_wan_session_state_preflight(void)
{
	int fd, saved_errno;
	unsigned long current_generation, next_generation;

	fd = ppp_wan_session_state_lock(&current_generation, 1);
	if (fd < 0)
		return -1;
	if (ppp_callback_generation_next(current_generation, &next_generation) != 0) {
		saved_errno = errno ? errno : ERANGE;
		(void)ppp_wan_session_state_unlock(fd);
		errno = saved_errno;
		return -1;
	}
	return ppp_wan_session_state_unlock(fd);
}

static int
ppp_wan_session_generation_change(unsigned long *generation_out)
{
	int fd, saved_errno;
	unsigned long current, next;

	fd = ppp_wan_session_state_lock(&current, 1);
	if (fd < 0)
		return -1;
	if (ppp_callback_generation_next(current, &next) != 0)
		goto failed_locked;
	if (ppp_callback_state_file_publish(PPP_WAN_SESSION_STATE_FILE, next) != 0)
		goto failed_locked;
	if (ppp_wan_session_state_unlock(fd) != 0)
		return -1;
	if (generation_out)
		*generation_out = next;
	return 0;

failed_locked:
	saved_errno = errno ? errno : EIO;
	(void)ppp_wan_session_state_unlock(fd);
	errno = saved_errno;
	return -1;
}

int
invalidate_wan_ppp_callback_session(void)
{
	if (ppp_wan_session_generation_change(NULL) != 0) {
		logmessage(LOGNAME,
			   "refusing WAN teardown: cannot invalidate PPP callback session (errno=%d)",
			   errno ? errno : EIO);
		return -1;
	}
	return 0;
}

static int
ppp_wan_callback_session_enter(int argc, char **argv, int *state_fd)
{
	int fd;
	unsigned long current;

	if (!state_fd) {
		errno = EINVAL;
		return -1;
	}
	*state_fd = -1;
	if (argc < 7 || !argv || !argv[6] || !argv[6][0]) {
		errno = EINVAL;
		return -1;
	}
	fd = ppp_wan_session_state_lock(&current, 0);
	if (fd < 0)
		return -1;
	if (!ppp_callback_generation_matches(argv[6], current)) {
		if (ppp_wan_session_state_unlock(fd) != 0)
			return -1;
		return 0;
	}
	*state_fd = fd;
	return 1;
}


static int
get_wan_ppp_peer_copy(int unit, char *peer, size_t peer_size)
{
	int status;

	status = get_wan_unit_value_copy_status(unit, "ppp_peer", peer, peer_size);
	if (status != 0) {
		errno = status;
		return status;
	}
	if (peer[0])
		return 0;
	status = get_wan_unit_value_copy_status(unit, "man_gateway", peer, peer_size);
	if (status != 0)
		errno = status;
	return status;
}


#define XL2TPD_CONFIG_VALUE_SIZE 256

struct xl2tpd_config_snapshot {
	char vpns_enable[XL2TPD_CONFIG_VALUE_SIZE];
	char vpns_type[XL2TPD_CONFIG_VALUE_SIZE];
	char vpnc_enable[XL2TPD_CONFIG_VALUE_SIZE];
	char vpnc_type[XL2TPD_CONFIG_VALUE_SIZE];
	char vpnc_dgw[XL2TPD_CONFIG_VALUE_SIZE];
	char wan_l2tpd[XL2TPD_CONFIG_VALUE_SIZE];
	char vpnc_peer[XL2TPD_CONFIG_VALUE_SIZE];
	char vpnc_user[XL2TPD_CONFIG_VALUE_SIZE];
	char vpnc_marker[XL2TPD_CONFIG_VALUE_SIZE];
};

static int
xl2tpd_snapshot_transaction_begin(void *context)
{
	return nvram_transaction_begin((struct nvram_transaction *)context);
}

static int
xl2tpd_snapshot_transaction_get(void *context, const char *param_name,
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
xl2tpd_snapshot_transaction_end(void *context)
{
	return nvram_transaction_end((struct nvram_transaction *)context);
}

static int
xl2tpd_read_config_snapshot(struct xl2tpd_config_snapshot *snapshot)
{
	static const char *const names[9] = {
		"vpns_enable", "vpns_type", "vpnc_enable", "vpnc_type",
		"vpnc_dgw", "wan_l2tpd", "vpnc_peer", "vpnc_user",
		"l2tp_cli_t"
	};
	struct rc_wan_nvram_snapshot_field fields[9];
	struct nvram_transaction transaction;
	char *destinations[9];
	unsigned int i;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	destinations[0] = snapshot->vpns_enable;
	destinations[1] = snapshot->vpns_type;
	destinations[2] = snapshot->vpnc_enable;
	destinations[3] = snapshot->vpnc_type;
	destinations[4] = snapshot->vpnc_dgw;
	destinations[5] = snapshot->wan_l2tpd;
	destinations[6] = snapshot->vpnc_peer;
	destinations[7] = snapshot->vpnc_user;
	destinations[8] = snapshot->vpnc_marker;
	for (i = 0; i < 9; ++i) {
		fields[i].param_name = names[i];
		fields[i].destination = destinations[i];
		fields[i].destination_size = XL2TPD_CONFIG_VALUE_SIZE;
		}

	return rc_wan_nvram_copy_snapshot(
		fields, 9, xl2tpd_snapshot_transaction_begin,
		xl2tpd_snapshot_transaction_get,
		xl2tpd_snapshot_transaction_end, &transaction);
}


static int
ppp_wan_launch_snapshot_transaction_begin(void *context)
{
	return nvram_transaction_begin((struct nvram_transaction *)context);
}

static int
ppp_wan_launch_snapshot_transaction_get(void *context,
					const char *param_name,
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
ppp_wan_launch_snapshot_transaction_end(void *context)
{
	return nvram_transaction_end((struct nvram_transaction *)context);
}

static int
ppp_wan_launch_mode_snapshot_read(int wan_proto,
				  struct ppp_wan_launch_mode *mode)
{
	char multiwan_value[8];
#if defined (APP_RPL2TP)
	char wan_l2tpd_value[8];
#endif
	struct rc_wan_nvram_snapshot_field fields[2];
	struct nvram_transaction transaction;
	unsigned int field_count = 1;
	int status;

	if (!mode) {
		errno = EINVAL;
		return EINVAL;
	}
	memset(mode, 0, sizeof(*mode));
	multiwan_value[0] = '\0';
	fields[0].param_name = "pppoemwan_enable";
	fields[0].destination = multiwan_value;
	fields[0].destination_size = sizeof(multiwan_value);
#if defined (APP_RPL2TP)
	wan_l2tpd_value[0] = '\0';
	if (wan_proto == IPV4_WAN_PROTO_L2TP) {
		fields[1].param_name = "wan_l2tpd";
		fields[1].destination = wan_l2tpd_value;
		fields[1].destination_size = sizeof(wan_l2tpd_value);
		field_count = 2;
	}
#else
	(void)wan_proto;
#endif

	status = rc_wan_nvram_copy_snapshot(
		fields, field_count,
		ppp_wan_launch_snapshot_transaction_begin,
		ppp_wan_launch_snapshot_transaction_get,
		ppp_wan_launch_snapshot_transaction_end, &transaction);
	if (status != 0) {
		errno = status;
		return status;
	}

#if defined (APP_RPL2TP)
	status = ppp_wan_launch_mode_resolve(
		0, multiwan_value, wan_l2tpd_value, 1,
		(wan_proto == IPV4_WAN_PROTO_L2TP), mode);
#else
	status = ppp_wan_launch_mode_resolve(
		0, multiwan_value, NULL, 0, 0, mode);
#endif
	if (status != 0)
		errno = status;
	return status;
}

static int
ppp_l2tp_runtime_marker_set_status(const char *name, int enabled)
{
	int api_result, saved_errno, status;

	if (!name ||
	    (strcmp(name, "l2tp_cli_t") != 0 &&
	     strcmp(name, "l2tp_wan_t") != 0) ||
	    (enabled != 0 && enabled != 1)) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	api_result = nvram_set_int_temp(name, enabled);
	saved_errno = errno;
	status = xl2tpd_start_policy_write_status(api_result, saved_errno);
	if (status != 0)
		errno = status;
	return status;
}

struct xl2tpd_config_writer_context {
	int unit;
	int use_vpn_server;
	int use_wan_lac;
	int use_vpnc;
	int vpnc_default_route;
	unsigned int vpn_server_address;
	unsigned int vpn_server_mask;
	unsigned int vpn_pool_start;
	unsigned int vpn_pool_end;
	const char *hostname;
	const char *wan_peer;
	const char *wan_user;
	const char *vpnc_peer;
	const char *vpnc_user;
};

static int
xl2tpd_config_write(FILE *fp, void *opaque)
{
	const struct xl2tpd_config_writer_context *config = opaque;
	char sa_v[INET_ADDRSTRLEN], sp_b[INET_ADDRSTRLEN], sp_e[INET_ADDRSTRLEN];
	char options[64], lac_name[8];
	struct in_addr pool_in;
	int length;

	if (!fp || !config) {
		errno = EINVAL;
		return -1;
	}
	if (fprintf(fp,
		    "[global]\n"
		    "port = 1701\n"
		    "access control = no\n"
		    "rand source = dev\n\n") < 0)
		return -1;

	if (config->use_vpn_server) {
		pool_in.s_addr = htonl(config->vpn_server_address);
		strcpy(sa_v, inet_ntoa(pool_in));
		pool_in.s_addr = htonl((config->vpn_server_address &
					config->vpn_server_mask) |
				       config->vpn_pool_start);
		strcpy(sp_b, inet_ntoa(pool_in));
		pool_in.s_addr = htonl((config->vpn_server_address &
					config->vpn_server_mask) |
				       config->vpn_pool_end);
		strcpy(sp_e, inet_ntoa(pool_in));

		if (fprintf(fp,
			    "[lns default]\n"
			    "hostname = %s\n"
			    "local ip = %s\n"
			    "ip range = %s-%s\n"
			    "pppoptfile = %s\n"
			    "require authentication = no\n"
			    "tunnel rws = %d\n"
			    "pass peer = yes\n"
			    "exclusive = yes\n"
			    "hidden bit = no\n"
			    "length bit = yes\n"
			    "require chap = yes\n"
			    "refuse pap = yes\n\n",
			    config->hostname, sa_v, sp_b, sp_e,
			    VPN_SERVER_PPPD_OPTIONS, 8) < 0)
			return -1;
	}

	if (config->use_wan_lac) {
		length = snprintf(lac_name, sizeof(lac_name), "ISP%d", config->unit);
		if (length < 0 || (size_t)length >= sizeof(lac_name)) {
			errno = ENAMETOOLONG;
			return -1;
		}
		length = snprintf(options, sizeof(options),
				  "/tmp/ppp/options.wan%d", config->unit);
		if (length < 0 || (size_t)length >= sizeof(options)) {
			errno = ENAMETOOLONG;
			return -1;
		}
		if (fprintf(fp,
			    "[lac %s]\n"
			    "pppoptfile = %s\n"
			    "lns = %s\n"
			    "name = %s\n"
			    "require authentication = no\n"
			    "tunnel rws = %d\n"
			    "route_rdgw = %d\n"
			    "autodial = yes\n"
			    "redial = yes\n"
			    "redial timeout = 15\n"
			    "tx bps = 100000000\n"
			    "rx bps = 100000000\n\n",
			    lac_name, options, config->wan_peer, config->wan_user,
			    8, 1) < 0)
			return -1;
	}

	if (config->use_vpnc) {
		if (fprintf(fp,
			    "[lac VPNC]\n"
			    "pppoptfile = %s\n"
			    "lns = %s\n"
			    "name = %s\n"
			    "require authentication = no\n"
			    "tunnel rws = %d\n"
			    "route_rdgw = %d\n"
			    "autodial = yes\n"
			    "redial = yes\n"
			    "redial timeout = 15\n"
			    "tx bps = 100000000\n"
			    "rx bps = 100000000\n\n",
			    VPN_CLIENT_PPPD_OPTIONS, config->vpnc_peer,
			    config->vpnc_user, 8, config->vpnc_default_route) < 0)
			return -1;
	}

	if (ferror(fp)) {
		if (!errno)
			errno = EIO;
		return -1;
	}
	return 0;
}

static enum process_presence
xl2tpd_start_process_presence(void *context, int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence presence;

	(void)context;
	presence = process_inventory_scan("xl2tpd", &snapshot);
	if (scan_error)
		*scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	return presence;
}

static int
xl2tpd_start_process_wait(unsigned int seconds, void *context)
{
	(void)context;
	if (service_wait_seconds(seconds) == 0)
		return 0;
	return errno > 0 ? errno : EIO;
}


static int
xl2tpd_refresh_lns_config(void)
{
	char response_path[] = XL2TPD_CONTROL_RESPONSE_PATH_TEMPLATE;
	const char command[] = "n";
	char response[128];
	int command_status, saved_errno = 0, request_sent = 0;

	if (xl2tpd_control_prepare_response_directory() != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "cannot prepare private xl2tpd LNS response directory (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
	if (vpn_client_control_fifo_request_file_response(
		    XL2TPD_CONTROL_FIFO_PATH, response_path, command,
		    response, sizeof(response), 50U, 100000U, 60U, 50000U,
		    &request_sent) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "xl2tpd live default-LNS update received no acknowledgement (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return request_sent ? XL2TPD_START_STATUS_UNKNOWN : -1;
	}
	if (xl2tpd_control_parse_response(response, &command_status) != 0) {
		saved_errno = errno ? errno : EPROTO;
		logmessage(LOGNAME,
			   "xl2tpd live default-LNS update returned malformed acknowledgement (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return XL2TPD_START_STATUS_UNKNOWN;
	}
	saved_errno = xl2tpd_control_response_errno(command_status);
	if (saved_errno != 0) {
		logmessage(LOGNAME,
			   "xl2tpd rejected live default-LNS update (status=%d, errno=%d): %s",
			   command_status, saved_errno, response);
		errno = saved_errno;
		return -1;
	}
	return 0;
}


static int
xl2tpd_refresh_vpnc_lac(const char *peer, const char *username,
			int default_route)
{
	char response_path[] = XL2TPD_CONTROL_RESPONSE_PATH_TEMPLATE;
	char command[XL2TPD_CONTROL_COMMAND_SIZE];
	char response[256];
	int command_status, saved_errno, request_sent;

	if (xl2tpd_control_build_vpnc_lac_add(
		    command, sizeof(command), peer, username, default_route) != 0)
		return -1;
	if (xl2tpd_control_prepare_response_directory() != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "cannot prepare private xl2tpd response directory (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
	if (vpn_client_control_fifo_request_file_response(
		    XL2TPD_CONTROL_FIFO_PATH, response_path, command,
		    response, sizeof(response), 50U, 100000U, 60U, 50000U,
		    &request_sent) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "xl2tpd live VPNC LAC update received no acknowledgement (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return request_sent ? XL2TPD_START_STATUS_UNKNOWN : -1;
	}
	if (xl2tpd_control_parse_response(response, &command_status) != 0) {
		saved_errno = errno ? errno : EPROTO;
		logmessage(LOGNAME,
			   "xl2tpd live VPNC LAC update returned malformed acknowledgement (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return XL2TPD_START_STATUS_UNKNOWN;
	}
	saved_errno = xl2tpd_control_response_errno(command_status);
	if (saved_errno != 0) {
		logmessage(LOGNAME,
			   "xl2tpd rejected live VPNC LAC update (status=%d, errno=%d): %s",
			   command_status, saved_errno, response);
		errno = saved_errno;
		return -1;
	}
	return 0;
}

static int
safe_start_xl2tpd_locked_with_policy(int allow_vpn_server)
{
	struct xl2tpd_config_writer_context writer_context;
	int unit, wan_proto;
	int use_vpn_server, use_wan_lac, use_vpnc;
	int saved_errno, scan_error, presence_status, launch_status, refresh_status;
	int wan_value_status, config_status, marker_status;
	int vpnc_marker_active = 0;
	int vpnc_marker_published = 0, vpnc_marker_rollback_status;
	int vpnc_default_route, final_scan_error;
	enum process_presence final_presence;
	struct xl2tpd_config_snapshot config_snapshot;
	struct xl2tpd_config_flags config_flags;
	/* These fields are copied even when the optional VPN server is disabled. */
	unsigned int vpn_server_address = 0, vpn_server_mask = 0;
	unsigned int vpn_pool_start = 0, vpn_pool_end = 0;
	struct process_snapshot process_snapshot;
	enum process_presence daemon_presence;
	const char *invalid_value = NULL;
	const char *l2tp_conf = "/etc/xl2tpd.conf";
	char hostname[256], wan_peer[256], wan_user[256], wan_value_check[256];
	char vpnc_peer[256], vpnc_user[256];

	if (allow_vpn_server != 0 && allow_vpn_server != 1) {
		errno = EINVAL;
		return -1;
	}
	hostname[0] = wan_peer[0] = wan_user[0] = '\0';
	vpnc_peer[0] = vpnc_user[0] = '\0';
	unit = 0; /* todo */
	config_status = xl2tpd_read_config_snapshot(&config_snapshot);
	if (config_status != 0) {
		saved_errno = config_status;
		logmessage(LOGNAME,
			   "cannot read coherent xl2tpd selector/credential snapshot; refusing config update (status=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
	/*
	 * A failed protocol read is not proof that the WAN is not L2TP. Refuse
	 * to replace the daemon configuration rather than silently omitting a
	 * required WAN access-concentrator section.
	 */
	wan_value_status = get_wan_unit_proto_checked_status(unit, &wan_proto);
	if (wan_value_status != 0) {
		saved_errno = wan_value_status;
		logmessage(LOGNAME,
			   "cannot read configured WAN protocol; refusing xl2tpd config update (status=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
	config_status = xl2tpd_start_policy_config_flags(
		0, wan_proto, IPV4_WAN_PROTO_L2TP,
#if defined (APP_RPL2TP)
		1,
#else
		0,
#endif
		config_snapshot.vpns_enable, config_snapshot.vpns_type,
		config_snapshot.vpnc_enable, config_snapshot.vpnc_type,
		config_snapshot.vpnc_dgw, config_snapshot.wan_l2tpd,
		&config_flags);
	if (config_status != 0) {
		errno = config_status;
		return -1;
	}
	use_vpn_server = config_flags.use_vpn_server && allow_vpn_server;
	use_wan_lac = config_flags.use_wan_lac;
	use_vpnc = config_flags.use_vpnc;
	vpnc_default_route = config_flags.vpnc_default_route;

	/*
	 * The client marker is part of the same transaction snapshot as its
	 * selectors. Only a clean zero means this invocation may acquire it;
	 * an existing one belongs to a caller/dependency that must be preserved.
	 */
	if (use_vpnc) {
		config_status = rc_wan_nvram_parse_int_value(
			config_snapshot.vpnc_marker, &vpnc_marker_active);
		if (config_status != 0 ||
		    (vpnc_marker_active != 0 && vpnc_marker_active != 1)) {
			saved_errno = config_status != 0 ? config_status : EINVAL;
			logmessage(LOGNAME,
				   "cannot validate existing VPN-client ownership marker; refusing xl2tpd start (status=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}
	}

	/* UNKNOWN cannot authorize config I/O or dependency-marker rollback. */
	daemon_presence = process_inventory_scan("xl2tpd", &process_snapshot);
	scan_error = process_snapshot.error;
	process_snapshot_release(&process_snapshot);
	presence_status = xl2tpd_start_policy_result(daemon_presence);
	if (presence_status < 0) {
		saved_errno = scan_error ? scan_error : EIO;
		logmessage(LOGNAME, "cannot verify xl2tpd process state; refusing config/start operation (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return XL2TPD_START_STATUS_UNKNOWN;
	}

	/* Validate all NVRAM-derived, line-oriented values before truncating
	 * the live daemon configuration. Printable credentials/spaces remain
	 * supported, but controls cannot inject additional L2TP options. */
	if (use_vpn_server &&
	    ppp_config_line_value_copy(get_our_hostname(), hostname, sizeof(hostname)) != 0)
		invalid_value = "hostname";
	if (!invalid_value && use_wan_lac) {
		wan_value_status = get_wan_ppp_peer_copy(unit, wan_peer, sizeof(wan_peer));
		if (wan_value_status != 0) {
			errno = wan_value_status;
			invalid_value = "wan peer";
		} else if (ppp_config_line_value_copy(wan_peer, wan_value_check,
						     sizeof(wan_value_check)) != 0) {
			invalid_value = "wan peer";
		}
	}
	if (!invalid_value && use_wan_lac) {
		wan_value_status = get_wan_unit_value_copy_status(
			unit, "pppoe_username", wan_user, sizeof(wan_user));
		if (wan_value_status != 0) {
			errno = wan_value_status;
			invalid_value = "wan username";
		} else if (ppp_config_line_value_copy(wan_user, wan_value_check,
						      sizeof(wan_value_check)) != 0) {
			invalid_value = "wan username";
		}
	}
	if (!invalid_value && use_vpnc &&
	    ppp_config_line_value_copy(config_snapshot.vpnc_peer, vpnc_peer, sizeof(vpnc_peer)) != 0)
		invalid_value = "VPN client peer";
	if (!invalid_value && use_vpnc &&
	    ppp_config_line_value_copy(config_snapshot.vpnc_user, vpnc_user, sizeof(vpnc_user)) != 0)
		invalid_value = "VPN client username";
	if (invalid_value) {
		saved_errno = errno ? errno : EINVAL;
		logmessage(LOGNAME, "refusing unsafe or oversized L2TP config value %s (errno=%d)",
			   invalid_value, saved_errno);
		errno = saved_errno;
		return -1;
	}

	/*
	 * Resolve the VPN server pool before opening the live configuration.
	 * The checked reader owns its NVRAM snapshot; a failure must not leave
	 * xl2tpd with a truncated or partially regenerated configuration.
	 */
	if (use_vpn_server &&
	    get_vpns_pool(&vpn_server_address, &vpn_server_mask,
			  &vpn_pool_start, &vpn_pool_end) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "cannot read or validate VPN server address pool; refusing xl2tpd config (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	memset(&writer_context, 0, sizeof(writer_context));
	writer_context.unit = unit;
	writer_context.use_vpn_server = use_vpn_server;
	writer_context.use_wan_lac = use_wan_lac;
	writer_context.use_vpnc = use_vpnc;
	writer_context.vpnc_default_route = vpnc_default_route;
	writer_context.vpn_server_address = vpn_server_address;
	writer_context.vpn_server_mask = vpn_server_mask;
	writer_context.vpn_pool_start = vpn_pool_start;
	writer_context.vpn_pool_end = vpn_pool_end;
	writer_context.hostname = hostname;
	writer_context.wan_peer = wan_peer;
	writer_context.wan_user = wan_user;
	writer_context.vpnc_peer = vpnc_peer;
	writer_context.vpnc_user = vpnc_user;
	if (l2tp_config_file_publish("/etc", "xl2tpd.conf",
				     xl2tpd_config_write, &writer_context) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "cannot atomically publish xl2tpd configuration (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
	if (xl2tpd_start_policy_vpnc_marker_publish_required(
		    use_vpnc, vpnc_marker_active)) {
		marker_status = ppp_l2tp_runtime_marker_set_status("l2tp_cli_t", 1);
		if (marker_status != 0) {
			saved_errno = marker_status;
			logmessage(LOGNAME,
				   "refusing xl2tpd launch: cannot publish VPN-client ownership marker (status=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}
		vpnc_marker_published = 1;
	}

	/*
	 * Keep the process-presence sentinel (1 = already running) distinct
	 * from eval()'s positive child exit statuses. A new launch is complete
	 * only after the detached xl2tpd process is observed running.
	 */
	launch_status = 0;
	if (presence_status == 0) {
		errno = 0;
		launch_status = eval("/usr/sbin/xl2tpd", "-c", (char *)l2tp_conf);
		if (launch_status != 0) {
			saved_errno = errno > 0 ? errno : EIO;
			logmessage(LOGNAME,
				   "xl2tpd launcher failed (status=%d, errno=%d)",
				   launch_status, saved_errno);
			final_scan_error = 0;
			final_presence = xl2tpd_start_process_presence(
				NULL, &final_scan_error);
			presence_status =
				xl2tpd_start_policy_presence_failure_result(final_presence);
			if (presence_status == XL2TPD_START_STATUS_UNKNOWN &&
			    saved_errno <= 0)
				saved_errno = final_scan_error > 0 ? final_scan_error : EIO;
			errno = saved_errno;
		} else {
			presence_status = xl2tpd_start_policy_completion_result(
				presence_status, launch_status);
			if (presence_status == 0 &&
			    xl2tpd_start_policy_wait_for_presence(
				    xl2tpd_start_process_presence,
				    xl2tpd_start_process_wait, NULL, &saved_errno,
				    &final_presence) != 0) {
				presence_status =
					xl2tpd_start_policy_presence_failure_result(final_presence);
				errno = saved_errno;
				logmessage(LOGNAME,
					   "xl2tpd did not reach confirmed running state (status=%d, final-presence=%d)",
					   saved_errno, (int)final_presence);
			}
		}
	} else {
		presence_status = xl2tpd_start_policy_completion_result(
			presence_status, launch_status);
		if (presence_status == 1) {
			refresh_status = xl2tpd_refresh_lns_config();
			if (refresh_status != 0) {
				saved_errno = errno ? errno : EIO;
				logmessage(LOGNAME,
					   "cannot synchronize live xl2tpd default-LNS configuration (errno=%d, request-outcome=%s)",
					   saved_errno,
					   refresh_status == XL2TPD_START_STATUS_UNKNOWN ?
					   "unknown" : "not-sent-or-rejected");
				presence_status = refresh_status;
				errno = saved_errno;
			}
		}
		if (presence_status == 1 && use_vpnc) {
			refresh_status = xl2tpd_refresh_vpnc_lac(
				writer_context.vpnc_peer, writer_context.vpnc_user,
				writer_context.vpnc_default_route);
			if (refresh_status != 0) {
				saved_errno = errno ? errno : EIO;
				logmessage(LOGNAME,
					   "cannot synchronize live xl2tpd VPNC LAC configuration (errno=%d, request-outcome=%s)",
					   saved_errno,
					   refresh_status == XL2TPD_START_STATUS_UNKNOWN ?
					   "unknown" : "not-sent-or-rejected");
				presence_status = refresh_status;
				errno = saved_errno;
			}
		}
	}
	if (presence_status < 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot prepare xl2tpd configuration/start (daemon-status=%d, errno=%d)",
			   presence_status, saved_errno);
		/*
		 * Roll back only a client marker newly acquired by this invocation;
		 * a pre-existing marker belongs to an active shared dependency.
		 */
		if (xl2tpd_start_policy_vpnc_marker_rollback_required(
			    vpnc_marker_published, presence_status)) {
			vpnc_marker_rollback_status =
				ppp_l2tp_runtime_marker_set_status("l2tp_cli_t", 0);
			if (vpnc_marker_rollback_status != 0)
				logmessage(LOGNAME,
					   "cannot roll back VPN-client xl2tpd ownership marker after daemon-start failure (status=%d)",
					   vpnc_marker_rollback_status);
		}
		errno = saved_errno;
		return presence_status;
	}
	return presence_status;
}

int
safe_start_xl2tpd_locked(void)
{
	return safe_start_xl2tpd_locked_with_policy(1);
}

int
safe_start_xl2tpd_clients_locked(void)
{
	return safe_start_xl2tpd_locked_with_policy(0);
}

int
safe_start_xl2tpd(void)
{
	int lock_fd, result, saved_errno;

	lock_fd = vpn_server_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		logmessage(LOGNAME, "cannot lock VPN server lifecycle for L2TP daemon start (errno=%d)", errno);
		return -1;
	}
	result = safe_start_xl2tpd_locked();
	saved_errno = errno;
	if (vpn_server_lifecycle_lock_release(lock_fd) != 0) {
		int release_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot release VPN server lifecycle lock after L2TP daemon start (errno=%d)",
			   release_errno);
		if (result >= 0) {
			result = XL2TPD_START_STATUS_UNKNOWN;
			saved_errno = release_errno;
		}
	}
	if (result < 0 && saved_errno)
		errno = saved_errno;
	return result;
}

#if defined (APP_RPL2TP)
struct rpl2tp_config_values {
	const char *options;
	const char *peer;
};

static int
rpl2tp_config_write(FILE *fp, void *opaque)
{
	const struct rpl2tp_config_values *config =
		(const struct rpl2tp_config_values *)opaque;

	if (!fp || !config || !config->options || !config->peer) {
		errno = EINVAL;
		return -1;
	}
	if (fprintf(fp,
		"# automatically generated\n"
		"global\n"
		"load-handler \"sync-pppd.so\"\n"
		"load-handler \"cmd.so\"\n\n"
		"section sync-pppd\n"
		"lac-pppd-opts \"file %s\"\n\n"
		"section peer\n"
		"peername %s\n"
		"lac-handler sync-pppd\n"
		"persist yes\n"
		"maxfail 0\n"
		"holdoff 15\n"
		"route_rdgw 1\n"
		"hide-avps no\n\n"
		"section cmd\n\n",
		config->options, config->peer) < 0) {
		if (!errno)
			errno = EIO;
		return -1;
	}
	return 0;
}

static int
start_rpl2tp(int unit)
{
	struct rpl2tp_config_values config;
	char options[64], peer[256], peer_check[256];
	int status, saved_errno, length;

	status = get_wan_ppp_peer_copy(unit, peer, sizeof(peer));
	if (status == 0 && ppp_config_line_value_copy(peer, peer_check, sizeof(peer_check)) != 0)
		status = errno ? errno : EINVAL;
	if (status != 0) {
		saved_errno = status > 0 ? status : EIO;
		logmessage(LOGNAME, "refusing unsafe or unreadable rp-l2tp peer (errno=%d)", saved_errno);
		errno = saved_errno;
		return -1;
	}

	length = snprintf(options, sizeof(options), "/tmp/ppp/options.wan%d", unit);
	if (length < 0 || (size_t)length >= sizeof(options)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	config.options = options;
	config.peer = peer;
	if (l2tp_config_file_publish("/etc/l2tp", "l2tp.conf",
				     rpl2tp_config_write, &config) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "cannot safely publish rp-l2tp configuration (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	/* Launch rp-l2tp only after the complete config is atomically published. */
	errno = 0;
	status = eval("/usr/sbin/l2tpd");
	if (status != 0) {
		saved_errno = rc_service_eval_failure_errno(status, errno);
		logmessage(LOGNAME,
			   "rp-l2tp daemon launch failed (status=%d, errno=%d)",
			   status, saved_errno);
		errno = saved_errno;
		return status;
	}

	/* A persistent signal storm must not hold rc indefinitely. If the
	 * required startup delay cannot complete, stop only the daemon launched
	 * above and preserve the interruption error for the caller.
	 */
	if (xl2tpd_start_policy_wait_full_delay(1, sleep) != 0) {
		char *svcs_l2tp[] = { "l2tpd", NULL };
		int stop_status;

		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "rp-l2tp startup delay interrupted repeatedly; stopping newly launched daemon (errno=%d)",
			   saved_errno);
		stop_status = kill_services(svcs_l2tp, 5, 1);
		if (stop_status != 0)
			logmessage(LOGNAME,
				   "rp-l2tp daemon rollback after startup-delay failure was incomplete (status=%d)",
				   stop_status);
		errno = saved_errno;
		return -1;
	}
	errno = 0;
	status = eval("/usr/sbin/l2tp-control", "start-session 0.0.0.0");
	if (xl2tpd_start_policy_rpl2tp_failure_requires_cleanup(status)) {
		char *svcs_l2tp[] = { "l2tpd", NULL };
		int stop_status;

		saved_errno = rc_service_eval_failure_errno(status, errno);
		logmessage(LOGNAME,
			   "rp-l2tp start-session failed (status=%d, errno=%d); stopping newly launched daemon",
			   status, saved_errno);
		stop_status = kill_services(svcs_l2tp, 5, 1);
		if (stop_status != 0)
			logmessage(LOGNAME,
				   "rp-l2tp daemon rollback after session failure was incomplete (status=%d)",
				   stop_status);
		status = xl2tpd_start_policy_rpl2tp_failure_status(status, stop_status);
		errno = saved_errno;
	}
	return status;
}
#endif

char *
safe_pppd_line(const char *line, char *buf, size_t buf_size)
{
	if (ppp_option_text_escape(line, buf, buf_size) != 0)
		return NULL;

	return buf;
}

static int
ppp_options_write_quoted(FILE *fp, const char *option, const char *value,
			 char *buf, size_t buf_size)
{
	if (!fp || !option || ppp_option_value_escape(value, buf, buf_size) != 0)
		return -1;

	if (fprintf(fp, "%s '%s'\n", option, buf) < 0) {
		if (!errno)
			errno = EIO;
		return -1;
	}
	return 0;
}

static int
ppp_options_write_text(FILE *fp, const char *value, char *buf, size_t buf_size)
{
	char *escaped;

	if (!fp)
		return -1;
	escaped = safe_pppd_line(value, buf, buf_size);
	if (!escaped)
		return -1;
	if (fprintf(fp, "%s\n", escaped) < 0) {
		if (!errno)
			errno = EIO;
		return -1;
	}
	return 0;
}

struct ppp_wan_option_snapshot_context {
	int unit;
	struct nvram_transaction transaction;
};

static int
ppp_wan_option_snapshot_param_name(void *context, const char *param_name,
				   char *wan_param, size_t wan_param_size)
{
	struct ppp_wan_option_snapshot_context *snapshot = context;
	int length;

	if (!snapshot || snapshot->unit < 0 || !param_name || !param_name[0] ||
	    !wan_param || wan_param_size == 0)
		return EINVAL;
	length = snprintf(wan_param, wan_param_size, "wan%d_%s",
			  snapshot->unit, param_name);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= wan_param_size)
		return ENAMETOOLONG;
	return 0;
}

static int
ppp_wan_option_snapshot_begin(void *context)
{
	struct ppp_wan_option_snapshot_context *snapshot = context;
	int result, saved_errno;

	if (!snapshot)
		return EINVAL;
	errno = 0;
	result = nvram_transaction_begin(&snapshot->transaction);
	saved_errno = errno;
	return rc_wan_nvram_write_status(result, saved_errno);
}

static int
ppp_wan_option_snapshot_get(void *context, const char *param_name,
			    char **value)
{
	struct ppp_wan_option_snapshot_context *snapshot = context;

	if (!snapshot || !param_name || !value) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_get(&snapshot->transaction, param_name, value);
}

static int
ppp_wan_option_read_int(void *context, const char *param_name, int *value)
{
	char wan_param[64];
	char *stored_value = NULL;
	int status, result, saved_errno;

	if (!value)
		return EINVAL;
	status = ppp_wan_option_snapshot_param_name(
		context, param_name, wan_param, sizeof(wan_param));
	if (status != 0)
		return status;
	errno = 0;
	result = ppp_wan_option_snapshot_get(context, wan_param, &stored_value);
	saved_errno = errno;
	return rc_wan_nvram_read_int_status(
		result, saved_errno, stored_value, 0, value);
}

static int
ppp_wan_option_read_text(void *context, const char *param_name,
			 char *value, size_t value_size)
{
	char wan_param[64];
	int status;

	status = ppp_wan_option_snapshot_param_name(
		context, param_name, wan_param, sizeof(wan_param));
	if (status != 0)
		return status;
	return rc_wan_nvram_copy_value(
		ppp_wan_option_snapshot_get, context,
		wan_param, value, value_size);
}

static int
ppp_wan_option_snapshot_end(void *context)
{
	struct ppp_wan_option_snapshot_context *snapshot = context;
	int result, saved_errno;

	if (!snapshot)
		return EINVAL;
	errno = 0;
	result = nvram_transaction_end(&snapshot->transaction);
	saved_errno = errno;
	return rc_wan_nvram_write_status(result, saved_errno);
}


/*
 * A successful pppd launcher status only confirms the daemonizing parent.
 * The linkname PID file is published by the detached child after fork, so
 * direct single-WAN starts must wait until that exact child identity is live.
 */
struct ppp_wan_pppd_start_context {
	const char *pidfile;
	const char *options_file;
};

/*
 * pppd is started as "pppd file <options>", so argv[2] binds the detached
 * process to the exact private options file created for this WAN unit.
 */
static enum process_presence
ppp_wan_pppd_start_identity(void *context, int *scan_error)
{
	struct ppp_wan_pppd_start_context *start =
		(struct ppp_wan_pppd_start_context *)context;
	struct process_identity identity;
	enum process_presence presence;

	if (!start || !start->pidfile || !*start->pidfile ||
	    !start->options_file || !*start->options_file) {
		errno = EINVAL;
		if (scan_error)
			*scan_error = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	errno = 0;
	presence = process_pidfile_read_identity_argv2(
		start->pidfile, "pppd", start->options_file, &identity);
	if (scan_error)
		*scan_error = presence == PROCESS_PRESENCE_UNKNOWN ?
			(errno > 0 ? errno : EIO) : 0;
	return presence;
}

static int
ppp_wan_pppd_start_wait(unsigned int seconds, void *context)
{
	(void)context;
	if (service_wait_seconds(seconds) == 0)
		return 0;
	return errno > 0 ? errno : EIO;
}

static int
ppp_wan_multiwan_start_rollback_fence(void *context)
{
	(void)context;
	return ppp_wan_session_generation_change(NULL);
}

static int
ppp_wan_multiwan_start_rollback_stop(void *context)
{
	char *services[] = { "pppd", NULL };
	int stop_status, route_cleanup_status, route_cleanup_errno;
	int cleanup_status, cleanup_errno;

	(void)context;
	stop_status = kill_services(services, 5, 1);
	if (stop_status != 0)
		return stop_status;

	/*
	 * The callback generation was fenced already, so stale ip-down hooks for
	 * partial PPP sessions are intentionally ignored. Remove their owner-tagged
	 * route/firewall state explicitly before deleting macvlans and credentials.
	 */
	errno = 0;
	route_cleanup_status = eval("/usr/bin/detect.sh", "--cleanup-only");
	route_cleanup_errno = rc_service_eval_failure_errno(
		route_cleanup_status, errno);
	if (route_cleanup_errno != 0)
		logmessage(LOGNAME,
			   "Multi-WAN route/firewall cleanup failed (wait_status=%d, errno=%d)",
			   route_cleanup_status, route_cleanup_errno);

	/* Keep secrets and macvlans until every partial PPP daemon has stopped. */
	errno = 0;
	cleanup_status = eval(
		"/usr/bin/mwan.sh", "--rc-lifecycle-locked", "--cleanup");
	cleanup_errno = rc_service_eval_failure_errno(cleanup_status, errno);
	if (cleanup_errno != 0)
		logmessage(LOGNAME,
			   "Multi-WAN macvlan/credential cleanup failed (wait_status=%d, errno=%d)",
			   cleanup_status, cleanup_errno);

	/* Attempt both independent cleanups, but retain the first failure. */
	if (route_cleanup_errno != 0) {
		errno = route_cleanup_errno;
		return route_cleanup_errno;
	}
	if (cleanup_errno != 0) {
		errno = cleanup_errno;
		return cleanup_errno;
	}
	return 0;
}

static int
ppp_wan_multiwan_start_rollback(void *context)
{
	int fence_status = 0, stop_status = 0, status;

	status = vpn_client_pppd_start_policy_rollback_after_fence(
		ppp_wan_multiwan_start_rollback_fence,
		ppp_wan_multiwan_start_rollback_stop, context,
		&fence_status, &stop_status);
	if (fence_status != 0)
		logmessage(LOGNAME,
			   "cannot fence callbacks after partial multi-WAN start; PPPD stop and macvlan cleanup skipped (status=%d)",
			   fence_status);
	else if (stop_status != 0)
		logmessage(LOGNAME,
			   "multi-WAN PPP stop or cleanup after callback fence failed (status=%d)",
			   stop_status);
	return status;
}

/*
 * mwan.sh numbers private options.wanN files and pppd linknames from zero.
 * Reconstruct the successful launch set from those protected files rather
 * than rereading mutable NVRAM or trusting daemonizing pppd parent exits.
 */
static int
ppp_wan_mwan_collect_link_pidfiles(struct ppp_wan_mwan_start_context *context)
{
	struct stat directory_status, options_status;
	char options_file[64];
	unsigned int unit;
	int length, gap_seen = 0, saved_errno;

	if (!context) {
		errno = EINVAL;
		return EINVAL;
	}
	memset(context, 0, sizeof(*context));
	if (lstat("/tmp/ppp", &directory_status) != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		errno = saved_errno;
		return saved_errno;
	}
	if (!S_ISDIR(directory_status.st_mode) ||
	    directory_status.st_uid != 0 ||
	    (directory_status.st_mode & (S_IWGRP | S_IWOTH)) != 0) {
		errno = EPERM;
		return EPERM;
	}

	for (unit = 0; unit < PPP_WAN_MWAN_MAX_LINKS; ++unit) {
		length = snprintf(options_file, sizeof(options_file),
				  "/tmp/ppp/options.wan%u", unit);
		if (length < 0) {
			errno = EIO;
			return EIO;
		}
		if ((size_t)length >= sizeof(options_file)) {
			errno = ENAMETOOLONG;
			return ENAMETOOLONG;
		}
		if (lstat(options_file, &options_status) != 0) {
			saved_errno = errno > 0 ? errno : EIO;
			if (saved_errno == ENOENT) {
				gap_seen = 1;
				continue;
			}
			errno = saved_errno;
			return saved_errno;
		}
		if (gap_seen) {
			errno = EINVAL;
			return EINVAL;
		}
		if (!S_ISREG(options_status.st_mode) ||
		    options_status.st_uid != 0 ||
		    options_status.st_nlink != 1 ||
		    (options_status.st_mode & 077) != 0) {
			errno = EPERM;
			return EPERM;
		}
		length = snprintf(
			context->options_file_storage[context->count],
			sizeof(context->options_file_storage[context->count]),
			"%s", options_file);
		if (length < 0) {
			errno = EIO;
			return EIO;
		}
		if ((size_t)length >=
		    sizeof(context->options_file_storage[context->count])) {
			errno = ENAMETOOLONG;
			return ENAMETOOLONG;
		}
		context->options_files[context->count] =
			context->options_file_storage[context->count];
		length = snprintf(context->pidfile_storage[context->count],
				  sizeof(context->pidfile_storage[context->count]),
				  "/var/run/ppp-wan%u.pid", unit);
		if (length < 0) {
			errno = EIO;
			return EIO;
		}
		if ((size_t)length >=
		    sizeof(context->pidfile_storage[context->count])) {
			errno = ENAMETOOLONG;
			return ENAMETOOLONG;
		}
		context->pidfiles[context->count] =
			context->pidfile_storage[context->count];
		context->count++;
	}

	/* PPP_COUNT is capped at 255, so valid link indices end at 254. */
	length = snprintf(options_file, sizeof(options_file),
			  "/tmp/ppp/options.wan%u", PPP_WAN_MWAN_MAX_LINKS);
	if (length < 0) {
		errno = EIO;
		return EIO;
	}
	if ((size_t)length >= sizeof(options_file)) {
		errno = ENAMETOOLONG;
		return ENAMETOOLONG;
	}
	if (lstat(options_file, &options_status) == 0) {
		errno = EOVERFLOW;
		return EOVERFLOW;
	}
	if (errno != ENOENT) {
		saved_errno = errno > 0 ? errno : EIO;
		errno = saved_errno;
		return saved_errno;
	}
	if (context->count == 0) {
		errno = EIO;
		return EIO;
	}
	errno = 0;
	return 0;
}

static enum process_presence
ppp_wan_mwan_start_identity(void *opaque, int *scan_error)
{
	struct ppp_wan_mwan_start_context *context =
		(struct ppp_wan_mwan_start_context *)opaque;

	if (!context || context->count == 0 ||
	    context->count > PPP_WAN_MWAN_MAX_LINKS) {
		errno = EINVAL;
		if (scan_error)
			*scan_error = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	return process_pidfile_read_identity_argv2_set(
		context->pidfiles, context->options_files, context->count,
		"pppd", scan_error);
}

static int
ppp_wan_pppd_start_rollback_fence(void *context)
{
	(void)context;
	return ppp_wan_session_generation_change(NULL);
}

static int
ppp_wan_pppd_start_rollback_stop(void *context)
{
	struct ppp_wan_pppd_start_context *start =
		(struct ppp_wan_pppd_start_context *)context;
	const char *pidfiles[2];

	if (!start || !start->pidfile || !*start->pidfile ||
	    !start->options_file || !*start->options_file) {
		errno = EINVAL;
		return EINVAL;
	}
	pidfiles[0] = start->pidfile;
	pidfiles[1] = NULL;
	return kill_services_with_pidfiles_argv2(
		NULL, pidfiles, "pppd", start->options_file, 0, 5, 1);
}

static int
ppp_wan_pppd_start_rollback(void *context)
{
	struct ppp_wan_pppd_start_context *start =
		(struct ppp_wan_pppd_start_context *)context;
	int fence_status = 0, stop_status = 0, status;

	if (!start || !start->pidfile || !*start->pidfile ||
	    !start->options_file || !*start->options_file) {
		errno = EINVAL;
		return EINVAL;
	}
	status = vpn_client_pppd_start_policy_rollback_after_fence(
		ppp_wan_pppd_start_rollback_fence,
		ppp_wan_pppd_start_rollback_stop, start,
		&fence_status, &stop_status);
	if (fence_status != 0)
		logmessage(LOGNAME,
			   "cannot fence WAN PPP callbacks before startup rollback; pppd stop skipped (errno=%d)",
			   fence_status);
	else if (stop_status != 0)
		logmessage(LOGNAME,
			   "cannot stop failed WAN PPP child after callback fence (status=%d)",
			   stop_status);
	return status;
}

static int
launch_wan_pppd_locked(int unit, int wan_proto,
		      const char *expected_ifname,
		      const struct ppp_wan_launch_mode *launch_mode)
{
	FILE *fp;
	struct ppp_wan_option_values option_values;
	struct ppp_wan_option_text_values text_values;
	struct ppp_wan_option_snapshot_context option_snapshot;
	int auth_type, mtu, mru, mtu_max, mtu_def, mru_def, mru_max;
	int option_status, saved_errno, launch_status, cleanup_status;
	int abort_close_status, abort_close_errno;
	int pppd_wait_status, pppd_failure_status, pppd_rollback_status;
	int link_pidfile_length, mwan_collect_status, mwan_rollback_status;
	struct ppp_wan_mwan_start_context mwan_start_context;
	struct ppp_wan_pppd_start_context pppd_start_context;
	int wan_marker_published = 0, marker_rollback_status;
	int ipv6cp_enabled = 0;
#if defined (USE_IPV6)
	int ipv6_service_status, ipv6_if_status = 0;
	int ipv6_is_sit = -1, ipv6_is_ppp = 0;
	int ipv6_option_status;
#endif
	unsigned long callback_generation;
	char callback_generation_text[sizeof(unsigned long) * CHAR_BIT + 1];
	char pppoe_ifname[16];
	const char *failed_option = "unknown";
	char options[64], tmp[256];
	char wan_link_pidfile[64];
	char *svcs[] = { NULL, NULL };
	char *svcs_pppd[] = { "pppd", NULL };

	if (unit < 0 || !launch_mode || !expected_ifname || !expected_ifname[0]) {
		errno = EINVAL;
		return -1;
	}
	link_pidfile_length = snprintf(
		wan_link_pidfile, sizeof(wan_link_pidfile),
		"/var/run/ppp-wan%d.pid", unit);
	if (link_pidfile_length < 0) {
		errno = EIO;
		return -1;
	}
	if ((size_t)link_pidfile_length >= sizeof(wan_link_pidfile)) {
		errno = ENAMETOOLONG;
		return -1;
	}

#if defined (USE_IPV6)
	/*
	 * Do not turn an unreadable IPv6 service/interface selector into an
	 * apparently valid PPP options file. The checked service read is needed
	 * for every mode; the interface selector is relevant only for native
	 * IPv6. Complete this snapshot before stopping daemons or fencing callbacks.
	 */
	ipv6_service_status = is_wan_ipv6_type_sit_status(&ipv6_is_sit);
	if (ipv6_service_status == 0 && ipv6_is_sit == 0)
		ipv6_if_status = is_wan_ipv6_if_ppp_status(&ipv6_is_ppp);
	ipv6_option_status = ppp_wan_ipv6cp_option_resolve(
		ipv6_service_status, ipv6_is_sit,
		ipv6_if_status, ipv6_is_ppp, &ipv6cp_enabled);
	if (ipv6_option_status != 0) {
		saved_errno = ipv6_option_status > 0 ? ipv6_option_status : EIO;
		logmessage(LOGNAME,
			   "refusing WAN PPP launch because IPv6CP configuration cannot be verified (status=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
#endif

	/*
	 * Resolve every integer that affects authentication, encryption, DNS or
	 * PPP negotiation before invalidating the previous session, stopping a
	 * transport daemon, or opening the shared options file.
	 */
	memset(&option_snapshot, 0, sizeof(option_snapshot));
	option_snapshot.unit = unit;
	option_status = ppp_wan_option_config_snapshot_read(
		(wan_proto == IPV4_WAN_PROTO_PPPOE),
		(wan_proto == IPV4_WAN_PROTO_PPTP),
		(wan_proto == IPV4_WAN_PROTO_L2TP),
		expected_ifname,
		ppp_wan_option_snapshot_begin,
		ppp_wan_option_read_int, ppp_wan_option_read_text,
		ppp_wan_option_snapshot_end, &option_snapshot,
		&option_values, &text_values);
	if (option_status != 0) {
		saved_errno = option_status > 0 ? option_status : EIO;
		logmessage(LOGNAME,
			   "refusing WAN PPP launch because the complete option snapshot failed (status=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	/* The nic-* line is parsed as a separate pppd option. Never allow an
	 * NVRAM interface name to inject another privileged PPP option. */
	if (wan_proto == IPV4_WAN_PROTO_PPPOE) {
		saved_errno = wan_ifname_snapshot_status(
			0, text_values.interface_name,
			pppoe_ifname, sizeof(pppoe_ifname));
		if (saved_errno != 0) {
			logmessage(LOGNAME,
				   "refusing PPPoE launch because interface snapshot is unavailable or invalid (status=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}
	}

	/*
	 * Check the actual pppd executable before stopping existing WAN sessions
	 * or invalidating their callback generation. The shell helper repeats the
	 * check immediately before launch, but it runs after this lifecycle gate.
	 */
	if (wan_proto != IPV4_WAN_PROTO_L2TP) {
		saved_errno = ppp_wan_executable_preflight_status("/usr/sbin/pppd");
		if (saved_errno != 0) {
			logmessage(LOGNAME,
				   "refusing WAN PPP launch because /usr/sbin/pppd is not a regular executable (errno=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}
	}

	/*
	 * Multi-WAN startup also depends on the packaged shell orchestrator. Check
	 * the exact command path before replacing a currently working PPP session.
	 */
	if (wan_proto != IPV4_WAN_PROTO_L2TP && launch_mode->multiwan_enabled) {
		saved_errno = ppp_wan_executable_preflight_status("/usr/bin/mwan.sh");
		if (saved_errno != 0) {
			logmessage(LOGNAME,
				   "refusing PPPoE-MWAN launch because /usr/bin/mwan.sh is not a regular executable (errno=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}
	}

	/*
	 * Validate shell applets, checked multi-WAN configuration and parent
	 * interface before the destructive process stop. This mode is read-only.
	 */
	if (wan_proto != IPV4_WAN_PROTO_L2TP &&
	    launch_mode->multiwan_enabled) {
		errno = 0;
		launch_status = eval("/usr/bin/mwan.sh",
				     "--rc-lifecycle-locked", "--preflight");
		if (launch_status != 0) {
			saved_errno = errno ? errno : EIO;
			logmessage(LOGNAME,
				   "refusing PPPoE-MWAN launch because dependency preflight failed (status=%d, errno=%d)",
				   launch_status, saved_errno);
			errno = saved_errno;
			return -1;
		}
	}

	/*
	 * Generation fencing after shutdown needs a valid private state directory,
	 * lock inode and readable current generation. Validate this path now while
	 * the existing PPP session is still intact; this does not advance the token.
	 */
	if (ppp_wan_session_state_preflight() != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "refusing WAN PPP launch because callback-state preflight failed (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	/*
	 * Stop the previous L2TP transport before opening/truncating the shared
	 * PPP options file. A surviving daemon may still read this file when it
	 * starts a session, so a failed stop must prevent all config publication.
	 */
	if (wan_proto == IPV4_WAN_PROTO_L2TP) {
#if defined (APP_RPL2TP)
		if (launch_mode->use_rpl2tp)
			svcs[0] = "l2tpd";
		else
#endif
			svcs[0] = "xl2tpd";

		if (kill_services(svcs, 5, 1) != 0) {
			saved_errno = EBUSY;
			logmessage(LOGNAME, "refusing L2TP WAN launch: %s did not stop", svcs[0]);
			errno = saved_errno;
			return -1;
		}
	}

	/*
	 * Multi-WAN startup replaces all current PPP sessions. Keep this broad
	 * process stop under the VPN lifecycle barrier: VPN server callbacks and
	 * server start/stop use the same lock and must not overlap the kill.
	 */
	if (wan_proto != IPV4_WAN_PROTO_L2TP &&
	    launch_mode->multiwan_enabled) {
		if (kill_services(svcs_pppd, 5, 1) != 0) {
			saved_errno = EBUSY;
			logmessage(LOGNAME, "refusing multi-WAN PPP launch: pppd did not stop");
			errno = saved_errno;
			return -1;
		}
	}

	/*
	 * Fence callbacks only after the previous L2TP/multi-WAN processes have
	 * stopped successfully. A failed stop must leave a surviving session's
	 * ipparam token valid. Keep this before publishing shared PPP options.
	 */
	if (ppp_wan_session_generation_change(&callback_generation) != 0 ||
	    ppp_callback_generation_format(callback_generation, callback_generation_text,
					   sizeof(callback_generation_text)) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot establish WAN PPP callback generation (errno=%d)", saved_errno);
		errno = saved_errno;
		return -1;
	}

	snprintf(options, sizeof(options), "/tmp/ppp/options.wan%d", unit);

	/* Keep the credential-bearing directory and file private before writing. */
	if (ppp_options_directory_ready("/tmp/ppp") != 0) {
		saved_errno = errno ? errno : EPERM;
		logmessage(LOGNAME, "refusing unsafe PPP options directory (errno=%d)", saved_errno);
		errno = saved_errno;
		return -1;
	}
	if (!(fp = ppp_options_file_open(options))) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot open private PPP options file (errno=%d)", saved_errno);
		errno = saved_errno;
		return -1;
	}

	/* do not authenticate peer and do not use eap */
	fprintf(fp, "noauth\n");
	failed_option = "user";
	if (ppp_options_write_quoted(fp, "user", text_values.username, tmp, sizeof(tmp)) != 0)
		goto invalid_options;
	failed_option = "password";
	if (ppp_options_write_quoted(fp, "password", text_values.password, tmp, sizeof(tmp)) != 0)
		goto invalid_options;
	fprintf(fp, "refuse-eap\n");

	auth_type = option_values.auth_type;
	if (auth_type == 3) {
		/* MS-CHAPv2 */
		fprintf(fp, "refuse-pap\n");
		fprintf(fp, "refuse-chap\n");
		fprintf(fp, "refuse-mschap\n");
	}
	else if (auth_type == 2) {
		/* CHAP */
		fprintf(fp, "refuse-pap\n");
		fprintf(fp, "refuse-mschap\n");
		fprintf(fp, "refuse-mschap-v2\n");
	}
	else if (auth_type == 1) {
		/* PAP */
		fprintf(fp, "refuse-chap\n");
		fprintf(fp, "refuse-mschap\n");
		fprintf(fp, "refuse-mschap-v2\n");
	}

	mtu     = 1492;
	mtu_def = 1492;
	mtu_max = 1492;

	mru     = 1492;
	mru_def = 1492;
	mru_max = 1492;

	if (wan_proto == IPV4_WAN_PROTO_PPTP) {
		mtu_def = 1400;
		mtu_max = 1476;
		mru_def = 1400;
		mru_max = 1500;
		mtu = option_values.mtu;
		mru = option_values.mru;
		
		fprintf(fp, "plugin pptp.so\n");
		failed_option = "pptp_server";
		if (ppp_options_write_quoted(fp, "pptp_server", text_values.peer, tmp, sizeof(tmp)) != 0)
			goto invalid_options;
		fprintf(fp, "route_rdgw %d\n", 1);
	}

	if (wan_proto == IPV4_WAN_PROTO_L2TP) {
		mtu_def = 1460;
		mtu_max = 1460;
		mru_def = 1460;
		mru_max = 1500;
		mtu = option_values.mtu;
		mru = option_values.mru;
		
		// L2TP: Don't wait for LCP term responses; exit immediately when killed
		fprintf(fp, "lcp-max-terminate %d\n", 0);
	}

	if (wan_proto == IPV4_WAN_PROTO_PPPOE) {
		int demand;
		char *pppoe_ac, *pppoe_sv;
		
		mtu = option_values.mtu;
		mru = option_values.mru;
		
		fprintf(fp, "plugin rp-pppoe.so\n");
		fprintf(fp, "nic-%s\n", pppoe_ifname);
		
		pppoe_ac = text_values.access_concentrator;
		if (*pppoe_ac) {
			failed_option = "rp_pppoe_ac";
			if (ppp_options_write_quoted(fp, "rp_pppoe_ac", pppoe_ac, tmp, sizeof(tmp)) != 0)
				goto invalid_options;
		}
		
		pppoe_sv = text_values.service;
		if (*pppoe_sv) {
			failed_option = "rp_pppoe_service";
			if (ppp_options_write_quoted(fp, "rp_pppoe_service", pppoe_sv, tmp, sizeof(tmp)) != 0)
				goto invalid_options;
		}
		
		demand = option_values.pppoe_idletime;
		if (demand > 0 && option_values.pppoe_demand > 0) {
			fprintf(fp, "idle %d ", demand);
			if (option_values.pppoe_txonly_x > 0)
				fprintf(fp, "tx_only ");
			fprintf(fp, "demand\n");
		}
	}

	if (wan_proto != IPV4_WAN_PROTO_L2TP)
		fprintf(fp, "persist\n");

	fprintf(fp, "maxfail %d\n", 0);		// pppd re-call count (0=infinite)
	fprintf(fp, "holdoff %d\n", 10);	// pppd re-call time(10s)

	fprintf(fp, "ipcp-accept-remote ipcp-accept-local\n");
	fprintf(fp, "noipdefault\n");

	if (mtu < 1000) mtu = mtu_def;
	if (mtu > mtu_max) mtu = mtu_max;
	if (mru < 1000) mru = mru_def;
	if (mru > mru_max) mru = mru_max;
	fprintf(fp, "mtu %d\n", mtu);
	fprintf(fp, "mru %d\n", mru);

	if (option_values.dnsenable_x > 0)
		fprintf(fp, "usepeerdns\n");

	fprintf(fp, "default-asyncmap\n");

	/* pppoe set these options automatically */
	/* looks like pptp also likes them */
	fprintf(fp, "nopcomp noaccomp\n");

	/* pppoe disables "vj bsdcomp deflate" automatically */
	/* ccp should still be enabled - mppe/mppc requires this */
	fprintf(fp, "novj nobsdcomp nodeflate\n");

	if (wan_proto != IPV4_WAN_PROTO_PPPOE) {
		int mppe_mode = option_values.mppe_mode;
		if (mppe_mode == 0) {
			fprintf(fp, "nomppe nomppc\n");
		} else {
			if (mppe_mode == 2) {
				fprintf(fp, "+mppe\n");
				fprintf(fp, "+mppe-40\n");
				fprintf(fp, "-mppe-128\n");
			} else if (mppe_mode == 3) {
				fprintf(fp, "+mppe\n");
				fprintf(fp, "-mppe-40\n");
				fprintf(fp, "+mppe-128\n");
			} else {
				fprintf(fp, "+mppe-40\n");
				fprintf(fp, "+mppe-128\n");
			}
			fprintf(fp, "nomppe-stateful\n");
		}
	} else {
		fprintf(fp, "nomppe nomppc\n");
	}

	if (option_values.lcp_echo > 0) {
		/* echo failures (6*20s) */
		fprintf(fp, "lcp-echo-interval %d\n", 20);
		fprintf(fp, "lcp-echo-failure %d\n", 6);
	}
	if (option_values.adaptive_lcp > 0)
		fprintf(fp, "lcp-echo-adaptive\n");

	fprintf(fp, "minunit %d\n", unit);
	
	fprintf(fp, "ktune\n");

	/* user specific options */
	failed_option = "ppp_pppd";
	if (ppp_options_write_text(fp, text_values.user_options, tmp, sizeof(tmp)) != 0)
		goto invalid_options;
	/*
	 * PPP callbacks and link pidfiles consume LINKNAME. Keep the RC-selected
	 * WAN identity authoritative even when custom text includes nested files.
	 */
	if (fprintf(fp, "linkname wan%d\n", unit) < 0) {
		if (!errno)
			errno = EIO;
		goto invalid_options;
	}
#if defined (USE_IPV6)
	/*
	 * Custom ppp_pppd text is parsed at the same pppd priority as generated
	 * options and may contain +ipv6/noipv6. Append the checked policy after
	 * that text so its last same-priority setting remains authoritative.
	 */
	{
		const char *ipv6cp_option =
			ppp_wan_ipv6cp_option_name(ipv6cp_enabled);

		if (!ipv6cp_option) {
			errno = EINVAL;
			goto invalid_options;
		}
		if (fprintf(fp, "%s\n", ipv6cp_option) < 0) {
			if (!errno)
				errno = EIO;
			goto invalid_options;
		}
	}
#endif
	if (fprintf(fp, "ipparam %s\n", callback_generation_text) < 0) {
		if (!errno)
			errno = EIO;
		goto invalid_options;
	}

	if (ppp_options_file_finish(fp, options) != 0) {
		saved_errno = errno ? errno : EIO;
		if (ppp_options_file_remove(options) != 0)
			logmessage(LOGNAME,
				   "PPP options cleanup remains pending at '%s' (errno=%d)",
				   options, errno ? errno : EIO);
		logmessage(LOGNAME, "cannot finalize PPP options file (errno=%d)", saved_errno);
		errno = saved_errno;
		return -1;
	}

	errno = 0;
	launch_status = 0;
	if (wan_proto == IPV4_WAN_PROTO_L2TP) {
#if defined (APP_RPL2TP)
		if (launch_mode->use_rpl2tp) {
			saved_errno = ppp_l2tp_runtime_marker_set_status("l2tp_wan_t", 0);
			if (saved_errno != 0) {
				logmessage(LOGNAME,
					   "refusing RPL2TP WAN launch: cannot clear xl2tpd ownership marker (status=%d)",
					   saved_errno);
				errno = saved_errno;
				launch_status = -1;
			} else {
				launch_status = start_rpl2tp(unit);
			}
		} else
#endif
		{
			saved_errno = ppp_l2tp_runtime_marker_set_status("l2tp_wan_t", 1);
			if (saved_errno != 0) {
				logmessage(LOGNAME,
					   "refusing xl2tpd WAN launch: cannot publish WAN ownership marker (status=%d)",
					   saved_errno);
				errno = saved_errno;
				launch_status = -1;
			} else {
				/* Publish before daemon start so shared-stop decisions see
				 * this dependency; undo it if this launch does not succeed. */
				wan_marker_published = 1;
				launch_status = xl2tpd_start_policy_wan_launch_result(
					safe_start_xl2tpd_locked());
			}
		}
	} else {
		if (launch_mode->multiwan_enabled)
			launch_status = eval("/usr/bin/mwan.sh", "--rc-lifecycle-locked",
				      callback_generation_text,
				      ipv6cp_enabled ? "1" : "0");
		else
			launch_status = eval("/usr/sbin/pppd", "file", options);
	}

	if (launch_status != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "WAN PPP launch command failed (status=%d, errno=%d)",
			   launch_status, saved_errno);
		/*
		 * Multi-WAN may have launched earlier PPP sessions before a later
		 * pppd invocation failed. Fence their callbacks before stopping any
		 * partial session: if the fence fails, leave both PPPD and macvlans
		 * intact rather than racing an in-flight callback.
		 */
		if (wan_proto != IPV4_WAN_PROTO_L2TP &&
		    launch_mode->multiwan_enabled) {
			cleanup_status = ppp_wan_multiwan_start_rollback(NULL);
			if (cleanup_status != 0)
				logmessage(LOGNAME,
					   "partial multi-WAN startup rollback incomplete (status=%d)",
					   cleanup_status);
		} else if (ppp_wan_session_generation_change(NULL) != 0) {
			logmessage(LOGNAME,
				   "failed to invalidate callback token after PPP launch failure (errno=%d)",
				   errno);
		}
		/*
		 * The WAN marker is published before xl2tpd start so concurrent
		 * lifecycle decisions preserve this dependency. Roll it back only
		 * when startup failure has a confirmed ABSENT process snapshot.
		 */
		if (launch_status == XL2TPD_START_STATUS_UNKNOWN &&
		    wan_marker_published)
			logmessage(LOGNAME,
				   "retaining WAN xl2tpd ownership marker because daemon presence is unknown (errno=%d)",
				   errno ? errno : EIO);
		if (xl2tpd_start_policy_wan_marker_rollback_required(
			    wan_marker_published, launch_status)) {
			marker_rollback_status = ppp_l2tp_runtime_marker_set_status(
				"l2tp_wan_t", 0);
			if (marker_rollback_status != 0)
				logmessage(LOGNAME,
					   "cannot roll back WAN xl2tpd ownership marker after launch failure (status=%d)",
					   marker_rollback_status);
		}
		errno = saved_errno;
		return -1;
	}

	/*
	 * Do not wait for PPP negotiation or WAN address assignment. Verify
	 * each detached child through its linkname PID file, including all links
	 * launched by mwan.sh.
	 */
	if (wan_proto != IPV4_WAN_PROTO_L2TP &&
	    launch_mode->multiwan_enabled) {
		mwan_collect_status =
			ppp_wan_mwan_collect_link_pidfiles(&mwan_start_context);
		if (mwan_collect_status != 0) {
			saved_errno = mwan_collect_status > 0 ?
				mwan_collect_status : EIO;
			mwan_rollback_status =
				ppp_wan_multiwan_start_rollback(&mwan_start_context);
			if (mwan_rollback_status != 0)
				logmessage(LOGNAME,
					   "Multi-WAN options/PID-file validation rollback incomplete (status=%d)",
					   mwan_rollback_status);
			logmessage(LOGNAME,
				   "Multi-WAN options/PID-file set could not be verified (errno=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}
		pppd_wait_status =
			vpn_client_pppd_start_policy_wait_for_identity_with_rollback(
				ppp_wan_mwan_start_identity,
				ppp_wan_pppd_start_wait,
				ppp_wan_multiwan_start_rollback,
				&mwan_start_context, &pppd_failure_status,
				&pppd_rollback_status);
		if (pppd_wait_status != 0) {
			saved_errno = pppd_failure_status > 0 ?
				pppd_failure_status : EIO;
			if (pppd_rollback_status != 0)
				logmessage(LOGNAME,
					   "Multi-WAN PPP startup rollback incomplete (status=%d)",
					   pppd_rollback_status);
			logmessage(LOGNAME,
				   "Multi-WAN pppd link identity set did not become ready (links=%u, errno=%d)",
				   mwan_start_context.count, saved_errno);
			errno = saved_errno;
			return -1;
		}
	} else if (wan_proto != IPV4_WAN_PROTO_L2TP) {
		pppd_start_context.pidfile = wan_link_pidfile;
		pppd_start_context.options_file = options;
		pppd_wait_status =
			vpn_client_pppd_start_policy_wait_for_identity_with_rollback(
				ppp_wan_pppd_start_identity,
				ppp_wan_pppd_start_wait,
				ppp_wan_pppd_start_rollback,
				&pppd_start_context, &pppd_failure_status,
				&pppd_rollback_status);
		if (pppd_wait_status != 0) {
			saved_errno = pppd_failure_status > 0 ?
				pppd_failure_status : EIO;
			if (pppd_rollback_status != 0)
				logmessage(LOGNAME,
					   "WAN PPP startup rollback incomplete for %s (status=%d)",
					   wan_link_pidfile, pppd_rollback_status);
			logmessage(LOGNAME,
				   "WAN pppd did not publish a verified link identity for %s (errno=%d)",
				   wan_link_pidfile, saved_errno);
			errno = saved_errno;
			return -1;
		}
	}

	return 0;

invalid_options:
	saved_errno = errno ? errno : EINVAL;
	abort_close_status = ppp_options_file_abort_close(
		&fp, saved_errno, &abort_close_errno);
	if (abort_close_status != 0)
		logmessage(LOGNAME,
			   "cannot close PPP options stream after rejecting %s (errno=%d)",
			   failed_option, abort_close_errno);
	if (ppp_options_file_remove(options) != 0)
		logmessage(LOGNAME,
			   "PPP options cleanup remains pending at '%s' (errno=%d)",
			   options, errno ? errno : EIO);
	logmessage(LOGNAME, "refusing unsafe or oversized PPP option %s (errno=%d)",
		   failed_option, saved_errno);
	errno = saved_errno;
	return -1;
}
int
launch_wan_pppd(int unit, int wan_proto, const char *expected_ifname)
{
	struct ppp_wan_launch_mode launch_mode;
	int lock_fd, result = -1, saved_errno, mode_status;

	if (!expected_ifname || !expected_ifname[0]) {
		errno = EINVAL;
		return -1;
	}

	mode_status = ppp_wan_launch_unit_status(unit);
	if (mode_status != 0) {
		errno = mode_status;
		return -1;
	}

	/*
	 * WAN teardown holds this same barrier while it stops pppd and advances
	 * the callback generation. Keep every PPP launch under the barrier too:
	 * otherwise a single-WAN PPPoE/PPTP child can be spawned after teardown
	 * has killed pppd and invalidated the token used by its ip-up/ip-down
	 * callbacks.
	 */
	lock_fd = vpn_server_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "cannot lock VPN server lifecycle for WAN PPP launch (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	/* Selectors and all launch side effects belong to the same lock epoch. */
	mode_status = ppp_wan_launch_mode_snapshot_read(wan_proto, &launch_mode);
	if (mode_status != 0) {
		saved_errno = mode_status > 0 ? mode_status : EIO;
		logmessage(LOGNAME,
			   "cannot read WAN PPP launch mode snapshot (status=%d)",
			   saved_errno);
	} else {
		result = launch_wan_pppd_locked(unit, wan_proto, expected_ifname, &launch_mode);
		saved_errno = errno;
	}

	if (vpn_server_lifecycle_lock_release(lock_fd) != 0) {
		int release_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "cannot release VPN server lifecycle lock after WAN PPP launch (errno=%d)",
			   release_errno);
		if (result == 0) {
			result = -1;
			saved_errno = release_errno;
		}
	}
	if (result != 0) {
		if (saved_errno <= 0)
			saved_errno = EIO;
		errno = saved_errno;
	}
	return result;
}

int
preset_wan_ppp_routes(char *ppp_ifname, int unit)
{
	int status = 0, route_status, pppoemwan_status;
	int pppoemwan_enabled = 0, primary = 0;

	pppoemwan_status = get_nvram_match_checked_status(
		"pppoemwan_enable", "1", &pppoemwan_enabled);
	if (pppoemwan_status != 0) {
		logmessage(LOGNAME,
			   "cannot read PPPoE-MWAN enable setting before restoring PPP routes (status=%d)",
			   pppoemwan_status);
		status = route_status_accumulate(status, pppoemwan_status);
	} else if (!route_status_legacy_ppp_default_route_add_allowed(
			   pppoemwan_status, pppoemwan_enabled)) {
		logmessage(LOGNAME,
			   "skipping legacy PPP default-route restoration on %s because PPPoE-MWAN owns the shared default",
			   ppp_ifname);
	} else {
		/* Outside PPPoE-MWAN, preserve the configured primary PPP default. */
		route_status = get_wan_unit_value_int_status(unit, "primary", &primary);
		if (route_status != 0) {
			logmessage(LOGNAME,
				   "cannot read WAN primary-route setting for unit %d (status=%d)",
				   unit, route_status);
			status = route_status_accumulate(status, route_status);
		} else if (primary == 1) {
			route_status = route_add(ppp_ifname, 1, "0.0.0.0", "0.0.0.0", "0.0.0.0");
			route_status = route_status_idempotent_add(route_status);
			status = route_status_accumulate(status, route_status);
			if (route_status != 0)
				logmessage(LOGNAME, "failed to restore PPP default route on %s (error=%d)",
					   ppp_ifname, route_status);
		}
	}

	/* Static routes remain independent and are attempted even when MWAN state is unreadable. */
	route_status = add_static_wan_routes(ppp_ifname);
	status = route_status_accumulate(status, route_status);
	if (route_status != 0)
		logmessage(LOGNAME, "failed to restore PPP static routes on %s (error=%d)",
			   ppp_ifname, route_status);

	return status;
}

int
ppp_ifindex(char *ifname)
{
	int index;

	if (ppp_callback_parse_index(
		ifname, "ppp", (unsigned int)INT_MAX + 1U, &index) != 0)
		return -1;

	return index;
}

static int
ppp_wan_unit(char *linkname)
{
	int unit;

	/*
	 * mwan.sh emits one LINKNAME per PPPoE macvlan (wan0..wan254). These
	 * are link identities, not independent NVRAM WAN units: map every valid
	 * link to the only logical WAN unit currently managed by start_wan().
	 */
	if (ppp_callback_parse_wan_link_unit(
		linkname, PPP_WAN_MWAN_MAX_LINKS, &unit) != 0)
		return -1;

	return unit;
}

static int
is_valid_wan_ppp_idx(int ifindex)
{
	if (ifindex < 0)
		return 0;
	return 1;
}

struct ppp_wan_ipup_context {
	char *ifname;
	int unit;
	char *remote_ip;
	char *dns;
	struct nvram_transaction *transaction;
};

static int
ppp_wan_ipup_set_interface_address(void *opaque, const char *ipaddr,
				   const char *netmask)
{
	struct ppp_wan_ipup_context *context =
		(struct ppp_wan_ipup_context *)opaque;

	return ifconfig(context->ifname, IFUP, (char *)ipaddr, (char *)netmask);
}

static int
ppp_wan_ipup_set_nvram_value_status(void *opaque, const char *param_name,
				    const char *value)
{
	struct ppp_wan_ipup_context *context =
		(struct ppp_wan_ipup_context *)opaque;
	char wan_param[64];
	int length, api_result, saved_errno;

	if (!context || !context->transaction || !param_name ||
	    !param_name[0] || !value)
		return EINVAL;
	length = snprintf(wan_param, sizeof(wan_param), "wan%d_%s",
			  context->unit, param_name);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(wan_param))
		return ENAMETOOLONG;
	errno = 0;
	api_result = nvram_transaction_set(context->transaction, wan_param,
					   (char *)value, 1);
	saved_errno = errno;
	if (api_result < 0)
		return saved_errno ? saved_errno : EIO;
	return api_result;
}

static int
ppp_wan_ipup_get_nvram_value(void *opaque, const char *param_name,
			     char **value)
{
	struct ppp_wan_ipup_context *context =
		(struct ppp_wan_ipup_context *)opaque;
	char wan_param[64];
	int length;

	if (!context || !context->transaction || !param_name ||
	    !param_name[0] || !value) {
		errno = EINVAL;
		return -1;
	}
	length = snprintf(wan_param, sizeof(wan_param), "wan%d_%s",
			  context->unit, param_name);
	if (length < 0)
		return -1;
	if ((size_t)length >= sizeof(wan_param)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	return nvram_transaction_get(context->transaction, wan_param, value);
}

/* Normalize NVRAM's tri-state getter for the guarded lease tuple helpers. */
static int
ppp_wan_ipup_get_nvram_value_checked(void *opaque, const char *param_name,
			             const char **value)
{
	char *stored_value = NULL;
	int api_result, saved_errno;

	if (!value) {
		errno = EINVAL;
		return EINVAL;
	}
	*value = NULL;
	errno = 0;
	api_result = ppp_wan_ipup_get_nvram_value(
		opaque, param_name, &stored_value);
	saved_errno = errno;
	if (api_result < 0)
		return saved_errno ? saved_errno : EIO;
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
ppp_wan_ipup_publish_address(void *opaque, const char *ipaddr,
			     const char *netmask)
{
	static const char *const param_names[] = {
		"ipaddr", "netmask", "ifname_t", "gateway", "dns"
	};
	struct ppp_wan_ipup_context *context =
		(struct ppp_wan_ipup_context *)opaque;
	struct dhcp_lease_nvram_value values[5];
	struct nvram_transaction transaction;
	char previous_text[5][256];
	char current_text[5][256];
	const char *current_values[5];
	unsigned int i;
	int status, end_status, rollback_status = 0, snapshot_status = 0;
	int publish_attempted = 0;
	int recovery_status, recovery_detail = 0, recovery_attempted = 0;

	if (!context || !context->ifname || !context->ifname[0] ||
	    !context->remote_ip || !context->dns)
		return EINVAL;
	values[0].value = ipaddr;
	values[1].value = netmask;
	values[2].value = context->ifname;
	values[3].value = context->remote_ip;
	values[4].value = context->dns;
	for (i = 0; i < 5; ++i) {
		values[i].name = param_names[i];
		values[i].previous_value = previous_text[i];
	}

	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0)
		return errno ? errno : EIO;
	context->transaction = &transaction;
	status = 0;
	for (i = 0; i < 5; ++i) {
		status = rc_wan_nvram_copy_value(
			ppp_wan_ipup_get_nvram_value, context, param_names[i],
			previous_text[i], sizeof(previous_text[i]));
		if (status != 0)
			break;
	}
	if (status == 0) {
		/* Keep the lock from the coherent old-tuple read through compare/publish. */
		status = dhcp_lease_nvram_publish_if_current(
			values, 5, ppp_wan_ipup_get_nvram_value_checked,
			ppp_wan_ipup_set_nvram_value_status, context,
			&publish_attempted, &rollback_status);
	}
	if (publish_attempted) {
		/* Preserve the precise post-compensation tuple before unlocking. */
		snapshot_status = dhcp_lease_nvram_snapshot_copy(
			values, 5, ppp_wan_ipup_get_nvram_value_checked, context,
			&current_text[0][0], sizeof(current_text[0]), current_values);
	}
	errno = 0;
	if (nvram_transaction_end(&transaction) != 0) {
		end_status = errno ? errno : EIO;
		if (status == 0)
			status = end_status;
		else if (publish_attempted && rollback_status == 0)
			rollback_status = end_status;
	}
	context->transaction = NULL;
	if (status == 0)
		return 0;
	if (!publish_attempted)
		return status;
	if (snapshot_status != 0) {
		recovery_status = snapshot_status;
		logmessage(LOGNAME,
			   "cannot snapshot failed PPP WAN NVRAM publication for guarded recovery on unit %d (status=%d)",
			   context->unit, snapshot_status);
	} else {
		/* Restore only if no later callback changed the complete tuple. */
		errno = 0;
		if (nvram_transaction_begin(&transaction) != 0) {
			recovery_status = errno ? errno : EIO;
		} else {
			context->transaction = &transaction;
			recovery_status = dhcp_lease_nvram_restore_if_current(
				values, 5, current_values,
				ppp_wan_ipup_get_nvram_value_checked,
				ppp_wan_ipup_set_nvram_value_status, context,
				&recovery_attempted, &recovery_detail);
			errno = 0;
			if (nvram_transaction_end(&transaction) != 0) {
				end_status = errno ? errno : EIO;
				if (recovery_status == 0)
					recovery_status = end_status;
				else if (recovery_detail == 0)
					recovery_detail = end_status;
			}
			context->transaction = NULL;
		}
	}
	if (recovery_status != 0)
		logmessage(LOGNAME,
			   "failed to restore previous PPP WAN NVRAM snapshot on unit %d after ip-up publication failure (publish=%d restore=%d attempted=%d detail=%d)",
			   context->unit, status, recovery_status, recovery_attempted,
			   recovery_detail);
	return status;
}

static int
ppp_wan_ipup_clear_interface_address(void *opaque)
{
	struct ppp_wan_ipup_context *context =
		(struct ppp_wan_ipup_context *)opaque;
	int status;

	if (!context || !context->ifname || !context->ifname[0])
		return EINVAL;
	status = ifconfig(context->ifname, 0, NULL, NULL);
	if (status != 0)
		logmessage(LOGNAME,
			   "failed to take down PPP interface %s after ip-up snapshot publication failure (status=%d)",
			   context->ifname, status);
	return status;
}

static const struct ppp_wan_ipup_ops ppp_wan_ipup_ops = {
	ppp_wan_ipup_set_interface_address,
	ppp_wan_ipup_publish_address,
	ppp_wan_ipup_clear_interface_address
};

int
ipup_main(int argc, char **argv)
{
	int unit, ppp_idx, dns_status, interface_status, route_status, unlock_status;
	int callback_fd, callback_state;
	struct ppp_wan_ipup_context interface_context;
	char buf[256], *local_ip, *remote_ip;
	char *ppp_ifname = safe_getenv("IFNAME");
	char *ppp_linkname = safe_getenv("LINKNAME");
	char *ppp_mask = "255.255.255.255";

	ppp_idx = ppp_ifindex(ppp_ifname);
	if (!is_valid_wan_ppp_idx(ppp_idx))
		return -1;

	unit = ppp_wan_unit(ppp_linkname);
	if (unit < 0)
		return -1;

	callback_state = ppp_wan_callback_session_enter(argc, argv, &callback_fd);
	if (callback_state <= 0)
		return callback_state == 0 ? 0 : -1;

	umask(0000);

	local_ip = getenv("IPLOCAL");
	remote_ip = getenv("IPREMOTE");
	dns_status = ppp_wan_ipup_dns_build(
		buf, sizeof(buf), getenv("DNS1"), getenv("DNS2"));
	if (dns_status == EINVAL) {
		/*
		 * DNS is optional to PPP link establishment. Drop malformed peer
		 * entries, keep any valid peer server, and let resolver fallback
		 * policy provide an upstream if neither entry is usable.
		 */
		logmessage(LOGNAME,
			   "ignored malformed peer-supplied PPP DNS entry; continuing ip-up");
	} else if (dns_status != 0) {
		logmessage(LOGNAME,
			   "refusing PPP ip-up because peer-supplied DNS list cannot be represented (status=%d)",
			   dns_status);
		unlock_status = ppp_wan_session_state_unlock(callback_fd);
		if (unlock_status != 0)
			return -1;
		errno = dns_status;
		return dns_status;
	}
	interface_context.ifname = ppp_ifname;
	interface_context.unit = unit;
	interface_context.remote_ip = remote_ip;
	interface_context.dns = buf;
	interface_context.transaction = NULL;
	interface_status = ppp_wan_ipup_apply_address(
		local_ip, remote_ip, ppp_mask, &ppp_wan_ipup_ops, &interface_context);
	if (interface_status != 0) {
		logmessage(LOGNAME,
			   "refusing PPP ip-up state publication on %s because interface setup or the complete NVRAM snapshot failed (status=%d)",
			   ppp_ifname, interface_status);
		if (ppp_wan_session_state_unlock(callback_fd) != 0)
			return -1;
		return interface_status;
	}

	route_status = wan_up(ppp_ifname, unit, 0);

	{
		int rps_status = set_pppoe_balancing();
		if (rps_status != 0)
			logmessage(get_wan_unit_value(unit, "proto_t"),
				   "PPPoE RPS balancing initialization incomplete (status=%d)",
				   rps_status);
	}

	if (route_status != 0)
		logmessage(get_wan_unit_value(unit, "proto_t"),
			   "Connected but WAN route setup is incomplete (status=%d)",
			   route_status);
	else
		logmessage(get_wan_unit_value(unit, "proto_t"), "Connected");

	unlock_status = ppp_wan_session_state_unlock(callback_fd);
	return ppp_wan_ipup_finish_status(route_status, unlock_status);
}

int
ipdown_main(int argc, char **argv)
{
	int unit, ppp_idx, teardown_status, restore_status;
	int route_status, unlock_status;
	int callback_fd, callback_state;
	char *ppp_ifname = safe_getenv("IFNAME");
	char *ppp_linkname = safe_getenv("LINKNAME");

	ppp_idx = ppp_ifindex(ppp_ifname);
	if (!is_valid_wan_ppp_idx(ppp_idx))
		return -1;

	unit = ppp_wan_unit(ppp_linkname);
	if (unit < 0)
		return -1;

	callback_state = ppp_wan_callback_session_enter(argc, argv, &callback_fd);
	if (callback_state <= 0)
		return callback_state == 0 ? 0 : -1;

	umask(0000);

	teardown_status = wan_down(ppp_ifname, unit, 0);
	restore_status = preset_wan_ppp_routes(ppp_ifname, unit);
	route_status = route_status_accumulate(teardown_status, restore_status);

	if (route_status != 0)
		logmessage(get_wan_unit_value(unit, "proto_t"),
			   "Disconnected but WAN route cleanup/restoration is incomplete (status=%d)",
			   route_status);
	else
		logmessage(get_wan_unit_value(unit, "proto_t"), "Disconnected");

	unlock_status = ppp_wan_session_state_unlock(callback_fd);
	return route_status_finish(route_status, unlock_status);
}

#if defined (USE_IPV6)
int
ipv6up_main(int argc, char **argv)
{
	int unit, ppp_idx, ipv6_status;
	int callback_fd, callback_state, interface_status, is_ppp = 0;
	int unlock_status, saved_errno;
	char *ppp_ifname = safe_getenv("IFNAME");
	char *ppp_linkname = safe_getenv("LINKNAME");

	ppp_idx = ppp_ifindex(ppp_ifname);
	if (!is_valid_wan_ppp_idx(ppp_idx))
		return -1;

	unit = ppp_wan_unit(ppp_linkname);
	if (unit < 0)
		return -1;

	callback_state = ppp_wan_callback_session_enter(argc, argv, &callback_fd);
	if (callback_state <= 0)
		return callback_state == 0 ? 0 : -1;

	/*
	 * This callback starts interface state. Unlike the compatibility wrapper,
	 * the checked selector must not treat an unreadable interface choice as
	 * PPP and configure IPv6 on a link whose ownership is unknown.
	 */
	interface_status = is_wan_ipv6_if_ppp_status(&is_ppp);
	if (interface_status != 0) {
		saved_errno = interface_status > 0 ? interface_status : EIO;
		logmessage(LOGNAME,
			   "refusing PPP IPv6 up callback because WAN interface selection cannot be read (status=%d)",
			   saved_errno);
		unlock_status = ppp_wan_session_state_unlock(callback_fd);
		if (unlock_status != 0)
			return -1;
		errno = saved_errno;
		return -1;
	}
	if (!is_ppp)
		return ppp_wan_session_state_unlock(callback_fd);

	umask(0000);

	ipv6_status = wan6_up(ppp_ifname, unit);

	if (ppp_wan_session_state_unlock(callback_fd) != 0)
		return -1;
	return ipv6_status;
}

int
ipv6down_main(int argc, char **argv)
{
	int unit, ppp_idx, ipv6_status, resolver_status;
	int callback_fd, callback_state;
	char *ppp_ifname = safe_getenv("IFNAME");
	char *ppp_linkname = safe_getenv("LINKNAME");

	ppp_idx = ppp_ifindex(ppp_ifname);
	if (!is_valid_wan_ppp_idx(ppp_idx))
		return -1;

	unit = ppp_wan_unit(ppp_linkname);
	if (unit < 0)
		return -1;

	callback_state = ppp_wan_callback_session_enter(argc, argv, &callback_fd);
	if (callback_state <= 0)
		return callback_state == 0 ? 0 : -1;

	/*
	 * The callback session identifies the PPP generation being torn down.
	 * ip6_wan_if may already describe the next configuration, so it must not
	 * gate cleanup of the previous runtime interface. wan6_down() prefers
	 * the persisted ifname6 owner and validates interface presence itself.
	 */
	umask(0000);

	ipv6_status = wan6_down_for_ppp_callback(ppp_ifname, unit);

	/* Keep IPv6 teardown committed, but report resolver rebuild failures. */
	resolver_status = refresh_resolvconf_nonfatal("PPP IPv6 down", 0);
	ipv6_status = route_status_accumulate(ipv6_status, resolver_status);

	if (ppp_wan_session_state_unlock(callback_fd) != 0)
		return -1;
	return ipv6_status;
}
#endif

