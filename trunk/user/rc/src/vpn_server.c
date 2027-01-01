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
#include <fcntl.h>

#include "rc.h"
#include "service_start_status.h"
#include "firewall_ppp_interface_policy.h"
#include "vpn_server_lease_policy.h"
#include "vpn_server_route_acl_policy.h"
#include "vpn_server_lease_lock.h"
#include "config_file_sync.h"
#include "vpn_server_lifecycle_lock.h"
#include "vpn_server_restart_policy.h"
#include "vpn_server_callback_policy.h"
#include "bridge_init_policy.h"
#include "vpn_server_config_policy.h"
#include "firmware_update_vpn_service.h"
#include "vpn_ap_mode_policy.h"
#include "route_status_policy.h"
#include "ppp_options_file.h"
#include "ppp_callback_link_policy.h"
#include "process_presence_start_policy.h"
#include "xl2tpd_start_policy.h"
#include "detached_daemon_start_policy.h"
#include "service_wait_policy.h"
#include <process_inventory.h>
#include <process_pidfile.h>
#include <file_write_status.h>

#define VPNS_LOG_NAME		"VPN server"
#define VPN_SERVER_ACL_CREDENTIAL_MAX VPN_SERVER_ROUTE_ACL_USERNAME_MAX

struct vpn_server_acl_entry {
	char username[VPN_SERVER_ACL_CREDENTIAL_MAX + 1];
	char password[VPN_SERVER_ACL_CREDENTIAL_MAX + 1];
	unsigned int address;
	int present;
};

struct vpn_server_ppp_options {
	int auth;
	int mppe;
	int vuse;
	int dhcp_enabled;
	int mtu;
	int mru;
	int wins_enabled;
	char lan_ip[16];
	char dns1[16];
	char dns2[16];
	char wins[16];
};

struct vpn_server_route_acl_entry {
	char username[VPN_SERVER_ACL_CREDENTIAL_MAX + 1];
	char remote_network[16];
	char remote_mask[16];
	int present;
};

struct vpn_server_route_acl_snapshot {
	char lan_ip[16];
	char lan_mask[16];
	int entry_count;
	struct vpn_server_route_acl_entry entries[MAX_CLIENTS_NUM];
};

static int
vpn_server_read_ppp_options_snapshot(struct vpn_server_ppp_options *options);

#define VPNS_PPP_UP_SCRIPT	"/tmp/ppp/ip-up.vpns"
#define VPNS_PPP_DW_SCRIPT	"/tmp/ppp/ip-down.vpns"

static int xl2tpd_stop_attempted_vpns = 0;
static int restore_shared_xl2tpd_locked(const char *phase, int allow_server_listener);
static int vpn_server_stop_with_shared_restore_locked(const char *phase);

static int
vpn_server_stop_after_policy_read_failure_locked(const char *phase,
                                                 int read_status)
{
	int saved_errno, stop_status, stop_errno;

	saved_errno = vpn_server_restart_read_failure_errno(read_status, errno);
	stop_status = vpn_server_stop_with_shared_restore_locked(phase);
	if (stop_status != 0) {
		stop_errno = errno > 0 ? errno : EIO;
		logmessage(VPNS_LOG_NAME,
			   "VPN server containment after %s failed (status=%d, errno=%d)",
			   phase, stop_status, stop_errno);
	}
	errno = saved_errno;
	return -1;
}

/* Keep the VPN lease index root-private even though the caller uses umask(0000).
 * O_NOFOLLOW, descriptor checks and fchmod prevent shared-/tmp replacement and
 * world-writable lease entries from becoming firewall policy input. */
/* Truncate only the exact lease inode opened before a failed append. */
static int
rollback_vpns_lease_append(const struct stat *original, off_t expected_size)
{
	int fd, saved_errno, close_status, close_errno;
	struct stat current;
	fd = rc_io_open_with_retry(VPN_SERVER_LEASE_FILE, O_WRONLY | O_NOFOLLOW,
			   rc_io_system_open, NULL);
	if (fd < 0)
		return -1;
	if (fstat(fd, &current) != 0)
		goto failed;
	if (!S_ISREG(current.st_mode) || current.st_uid != 0 ||
	    current.st_nlink != 1 || current.st_dev != original->st_dev ||
	    current.st_ino != original->st_ino || current.st_size != expected_size) {
		errno = ESTALE;
		goto failed;
	}
	if (ftruncate(fd, original->st_size) != 0 ||
	    vpn_server_lease_fsync_with_retry(fd) != 0)
		goto failed;
	if (close(fd) != 0)
		return -1;
	return 0;
failed:
	saved_errno = errno > 0 ? errno : EIO;
	close_status = close(fd);
	if (close_status != 0) {
		close_errno = errno > 0 ? errno : EIO;
		logmessage(VPNS_LOG_NAME,
			   "cannot close VPN lease rollback descriptor (errno=%d)",
			   close_errno);
	}
	errno = saved_errno;
	return -1;
}

static int
append_vpns_lease_record(const char *record, size_t record_length)
{
	int fd = -1, read_fd = -1, append_started = 0;
	int saved_errno, close_status, line_status, match_status;
	int cleanup_status, cleanup_errno, rollback_status;
	int already_present = 0;
	FILE *reader = NULL;
	struct stat original;
	struct vpn_server_lease_record candidate, existing;
	off_t expected_size;
	char line[VPN_SERVER_LEASE_LINE_SIZE];
	size_t line_length, record_count = 0;

	if (vpn_server_lease_parse_record(record, record_length, &candidate) != 0)
		return -1;
	fd = rc_io_open_with_mode_retry(VPN_SERVER_LEASE_FILE,
			O_RDWR | O_APPEND | O_CREAT | O_NOFOLLOW,
			S_IRUSR | S_IWUSR,
			rc_io_system_open_with_mode, NULL);
	if (fd < 0)
		return -1;
	if (fstat(fd, &original) != 0)
		goto failed;
	if (!S_ISREG(original.st_mode) || original.st_uid != 0 ||
	    original.st_nlink != 1 || original.st_size < 0) {
		errno = EPERM;
		goto failed;
	}
	if (fchmod(fd, S_IRUSR | S_IWUSR) != 0)
		goto failed;
	read_fd = dup(fd);
	if (read_fd < 0)
		goto failed;
	reader = fdopen(read_fd, "r");
	if (!reader)
		goto failed;
	read_fd = -1;
	while ((line_status = vpn_server_lease_read_line(
			reader, line, sizeof(line), &line_length)) > 0) {
		if (vpn_server_lease_record_count_increment(&record_count,
							    MAX_CLIENTS_NUM) != 0)
			goto failed;
		if (vpn_server_lease_parse_record(line, line_length, &existing) != 0)
			goto failed;
		if (!firewall_ppp_interface_is_safe(existing.ifname, VPN_SERVER_PPP_UNIT)) {
			errno = EINVAL;
			goto failed;
		}
		match_status = vpn_server_lease_record_match_status(&existing, &candidate);
		if (match_status < 0)
			goto failed;
		if (match_status > 0)
			already_present = 1;
	}
	if (line_status < 0)
		goto failed;
	if (fclose(reader) != 0) {
		reader = NULL;
		if (errno == 0)
			errno = EIO;
		goto failed;
	}
	reader = NULL;

	/* Replay is a successful no-op: no second lease row is published. */
	if (already_present) {
		close_status = close(fd);
		fd = -1;
		if (close_status != 0) {
			errno = errno ? errno : EIO;
			return -1;
		}
		return 1;
	}
	if (record_count >= MAX_CLIENTS_NUM) {
		errno = EOVERFLOW;
		goto failed;
	}
	expected_size = original.st_size + (off_t)record_length;
	if (expected_size < original.st_size) {
		errno = EOVERFLOW;
		goto failed;
	}
	append_started = 1;
	if (vpn_server_lease_append_record(fd, record, record_length) != 0)
		goto failed;
	close_status = close(fd);
	fd = -1;
	if (close_status != 0) {
		saved_errno = errno ? errno : EIO;
		if (rollback_vpns_lease_append(&original, expected_size) != 0)
			logmessage(VPNS_LOG_NAME,
				   "cannot roll back uncertain VPN lease append (errno=%d)",
				   errno ? errno : EIO);
		errno = saved_errno;
		return -1;
	}
	return 0;
failed:
	saved_errno = errno > 0 ? errno : EIO;
	if (reader) {
		cleanup_status = fclose(reader);
		reader = NULL;
		if (cleanup_status != 0) {
			cleanup_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(
				saved_errno, cleanup_errno);
			logmessage(VPNS_LOG_NAME,
				   "cannot close VPN lease reader after append failure (errno=%d)",
				   cleanup_errno);
		}
	}
	if (read_fd >= 0) {
		cleanup_status = close(read_fd);
		read_fd = -1;
		if (cleanup_status != 0) {
			cleanup_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(
				saved_errno, cleanup_errno);
			logmessage(VPNS_LOG_NAME,
				   "cannot close duplicated VPN lease descriptor after append failure (errno=%d)",
				   cleanup_errno);
		}
	}
	if (fd >= 0) {
		if (append_started) {
			rollback_status = ftruncate(fd, original.st_size);
			if (rollback_status == 0)
				rollback_status = vpn_server_lease_fsync_with_retry(fd);
			if (rollback_status != 0) {
				cleanup_errno = errno > 0 ? errno : EIO;
				saved_errno = vpn_server_callback_first_errno(
					saved_errno, cleanup_errno);
				logmessage(VPNS_LOG_NAME,
					   "cannot roll back failed VPN lease append (errno=%d)",
					   cleanup_errno);
			}
		}
		cleanup_status = close(fd);
		fd = -1;
		if (cleanup_status != 0) {
			cleanup_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(
				saved_errno, cleanup_errno);
			logmessage(VPNS_LOG_NAME,
				   "cannot close VPN lease descriptor after append failure (errno=%d)",
				   cleanup_errno);
		}
	}
	errno = saved_errno;
	return -1;
}

static int vpns_firewall_permission(char *ifname, int add, int *changed);

static int
vpn_server_cleanup_lease_record(const struct vpn_server_lease_record *record,
                                void *context)
{
	char ifname[VPN_SERVER_LEASE_IFNAME_SIZE];
	int status, saved_errno;
	(void)context;
	if (!record ||
	    !firewall_ppp_interface_is_safe(record->ifname, VPN_SERVER_PPP_UNIT)) {
		errno = EINVAL;
		return -1;
	}
	memcpy(ifname, record->ifname, sizeof(ifname));
	status = vpns_firewall_permission(ifname, 0, NULL);
	if (status != 0) {
		saved_errno = vpn_server_callback_command_failure_errno(status, errno);
		logmessage(VPNS_LOG_NAME,
			   "cannot remove VPN firewall permission for %s (status=%d)",
			   record->ifname, status);
		errno = saved_errno;
		return -1;
	}
	status = vpns_route_to_remote_lan(record->peer_name, ifname, NULL, 0);
	if (status != 0) {
		saved_errno = status > 0 ? status : (errno ? errno : EIO);
		logmessage(VPNS_LOG_NAME,
			   "cannot remove remote-LAN route for peer %s on %s (status=%d)",
			   record->peer_name, record->ifname, status);
		errno = saved_errno;
		return -1;
	}
	return 0;
}

/* Caller holds lifecycle lock. Preserve lifecycle -> lease lock order and
 * retain peer identifiers until every cleanup side effect has succeeded. */
static int
clear_vpns_lease_file(void)
{
	int lock_fd, lease_fd = -1, result = 0, saved_errno = 0;
	int cleanup_status, cleanup_errno, lock_release_status;
	FILE *input = NULL;
	struct stat lease_stat;
	struct vpn_server_lease_record records[MAX_CLIENTS_NUM];
	size_t record_count = 0;

	lock_fd = vpn_server_lease_lock_acquire(VPN_SERVER_LEASE_LOCK_FILE);
	if (lock_fd < 0)
		return -1;
	lease_fd = rc_io_open_with_retry(VPN_SERVER_LEASE_FILE,
					 O_RDONLY | O_NOFOLLOW | O_CLOEXEC,
					 rc_io_system_open, NULL);
	if (lease_fd < 0) {
		if (errno != ENOENT)
			goto failed;
	} else {
		if (fstat(lease_fd, &lease_stat) != 0)
			goto failed;
		if (!S_ISREG(lease_stat.st_mode) || lease_stat.st_uid != 0 ||
		    lease_stat.st_nlink != 1 || (lease_stat.st_mode & 077) != 0) {
			errno = EPERM;
			goto failed;
		}
		if (lease_stat.st_size < 0 ||
		    lease_stat.st_size > (off_t)MAX_CLIENTS_NUM * VPN_SERVER_LEASE_LINE_SIZE) {
			errno = EOVERFLOW;
			goto failed;
		}
		input = fdopen(lease_fd, "r");
		if (!input)
			goto failed;
		lease_fd = -1;
		if (vpn_server_lease_read_records(input, records, MAX_CLIENTS_NUM,
						  &record_count) != 0)
			goto failed;
		if (fclose(input) != 0) {
			input = NULL;
			if (errno == 0)
				errno = EIO;
			goto failed;
		}
		input = NULL;
		if (vpn_server_lease_cleanup_records(records, record_count,
						     vpn_server_cleanup_lease_record, NULL) != 0)
			goto failed;
	}
#if defined(APP_OPENVPN)
	if (config_file_unlink_staged(VPN_SERVER_OPENVPN_PID_FILE) != 0)
		goto failed;
#endif
	if (config_file_unlink_staged(VPN_SERVER_LEASE_FILE) != 0)
		goto failed;
	goto out;
failed:
	saved_errno = errno ? errno : EIO;
	result = -1;
out:
	if (input) {
		cleanup_status = fclose(input);
		input = NULL;
		if (cleanup_status != 0) {
			cleanup_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(
				saved_errno, cleanup_errno);
			if (result == 0)
				result = -1;
			logmessage(VPNS_LOG_NAME,
				   "cannot close VPN lease inventory after cleanup (errno=%d)",
				   cleanup_errno);
		}
	}
	if (lease_fd >= 0) {
		cleanup_status = close(lease_fd);
		lease_fd = -1;
		if (cleanup_status != 0) {
			cleanup_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(
				saved_errno, cleanup_errno);
			if (result == 0)
				result = -1;
			logmessage(VPNS_LOG_NAME,
				   "cannot close VPN lease inventory descriptor after cleanup (errno=%d)",
				   cleanup_errno);
		}
	}
	lock_release_status = vpn_server_lease_lock_release(lock_fd);
	if (lock_release_status != 0) {
		cleanup_errno = errno > 0 ? errno : EIO;
		saved_errno = vpn_server_callback_first_errno(saved_errno, cleanup_errno);
		if (result == 0)
			result = -1;
		logmessage(VPNS_LOG_NAME,
			   "cannot release VPN lease lock after lease clear (errno=%d)",
			   cleanup_errno);
	}
	if (result != 0)
		rc_service_lifecycle_restore_errno(saved_errno);
	return result;
}

static int
vpn_server_read_xl2tpd_stop_set_status(int *xl2tpd_active)
{
	struct nvram_transaction transaction;
	char *value = NULL;
	int read_status, read_errno, status;
	int vpn_enabled = 0, vpn_type = 0, l2tp_server_enabled = 0;
	int result = -1, saved_errno = 0, end_status;

	if (!xl2tpd_active) {
		errno = EINVAL;
		return -1;
	}
	if (nvram_transaction_begin(&transaction) != 0)
		return -1;

	errno = 0;
	read_status = nvram_transaction_get(&transaction, "vpns_enable", &value);
	read_errno = errno;
	status = vpn_server_config_enable_status(read_status, read_errno,
						 value, &vpn_enabled);
	if (status != 0) {
		errno = status;
		goto finish_transaction;
	}

	value = NULL;
	errno = 0;
	read_status = nvram_transaction_get(&transaction, "vpns_type", &value);
	read_errno = errno;
	status = vpn_server_config_type_status(read_status, read_errno,
					       value, &vpn_type);
	if (status != 0) {
		errno = status;
		goto finish_transaction;
	}

	value = NULL;
	errno = 0;
	read_status = nvram_transaction_get(&transaction, "l2tp_srv_t", &value);
	read_errno = errno;
	status = vpn_server_config_enable_status(read_status, read_errno,
						 value, &l2tp_server_enabled);
	if (status != 0) {
		errno = status;
		goto finish_transaction;
	}
	result = 0;

finish_transaction:
	if (result != 0)
		saved_errno = errno ? errno : EIO;
	end_status = nvram_transaction_end(&transaction);
	if (end_status != 0 && result == 0) {
		result = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (result != 0) {
		errno = saved_errno;
		return -1;
	}

	*xl2tpd_active = vpn_server_xl2tpd_should_be_in_stop_set(
		vpn_enabled, vpn_type, l2tp_server_enabled);
	return 0;
}


static int
gen_vpns_pppd_options(int vpns_type)
{
	FILE *fp;
	struct vpn_server_ppp_options options;
	int i_mppe, i_auth, i_vuse, i_dhcp, i_items, saved_errno;
	int hostname_status;
	char *lanip, *wins, *dns1, *dns2, *hostname;
	const char *vpns_opt = VPN_SERVER_PPPD_OPTIONS;

	if (vpn_server_read_ppp_options_snapshot(&options) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME,
			   "cannot read PPP VPN options; refusing publication (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	i_auth = options.auth;
	i_mppe = options.mppe;
	i_vuse = options.vuse;
	i_dhcp = options.dhcp_enabled;
	lanip = options.lan_ip;
	dns1 = options.dns1;
	dns2 = options.dns2;
	wins = options.wins;

	hostname = get_our_hostname();
	if (!hostname) {
		saved_errno = errno > 0 ? errno : EIO;
		logmessage(VPNS_LOG_NAME,
			   "cannot read local PPP server name; refusing options publication (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
	hostname_status = vpn_server_config_hostname_status(hostname);
	if (hostname_status != 0) {
		logmessage(VPNS_LOG_NAME,
			   "refusing unsafe local PPP server name (status=%d)",
			   hostname_status);
		errno = hostname_status;
		return -1;
	}

	fp = ppp_options_file_open(vpns_opt);
	if (!fp) {
		logmessage(VPNS_LOG_NAME, "cannot safely open PPP VPN options (errno=%d)",
			   errno ? errno : EIO);
		return -1;
	}

	fprintf(fp, "name %s\n", hostname);
	fprintf(fp, "auth\n");
	fprintf(fp, "refuse-eap\n");
	fprintf(fp, "refuse-pap\n");
	fprintf(fp, "refuse-mschap\n");

	if (i_auth == 0) {
		fprintf(fp, "refuse-chap\n");
		fprintf(fp, "require-mschap-v2\n");
	}

	fprintf(fp, "default-asyncmap\n");

	/* looks like pptp also likes them */
	fprintf(fp, "nopcomp noaccomp\n");

	/* ccp should still be enabled - mppe/mppc requires this */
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

	// DNS Server
	i_items = 0;
	if (i_dhcp) {
		if (is_valid_ipv4(dns1)) {
			i_items++;
			fprintf(fp, "ms-dns %s\n", dns1);
		}
		if (is_valid_ipv4(dns2) && strcmp(dns2, dns1)) {
			i_items++;
			fprintf(fp, "ms-dns %s\n", dns2);
		}
	}

	if (i_items < 1)
		fprintf(fp, "ms-dns %s\n", lanip);

	// WINS Server
	i_items = 0;
	if (i_dhcp) {
		if (is_valid_ipv4(wins)) {
			i_items++;
			fprintf(fp, "ms-wins %s\n", wins);
		}
	}

#if defined(APP_SMBD) || defined(APP_NMBD)
	if ((i_items < 1) && options.wins_enabled)
		fprintf(fp, "ms-wins %s\n", lanip);
#endif

	fprintf(fp, "mtu %d\n", options.mtu);
	fprintf(fp, "mru %d\n", options.mru);
	fprintf(fp, "ipcp-accept-remote ipcp-accept-local\n");
	fprintf(fp, "nodefaultroute\n");

	if (i_vuse == 0)
		fprintf(fp, "proxyarp\n");

	if (vpns_type == 1) {
		// L2TP: Don't wait for LCP term responses; exit immediately when killed
		fprintf(fp, "lcp-max-terminate %d\n", 0);
	}

	/* echo failures (6*20s) */
	fprintf(fp, "lcp-echo-interval %d\n", 20);
	fprintf(fp, "lcp-echo-failure %d\n", 6);
	fprintf(fp, "lcp-echo-adaptive\n");

	fprintf(fp, "ip-up-script %s\n", VPNS_PPP_UP_SCRIPT);
	fprintf(fp, "ip-down-script %s\n", VPNS_PPP_DW_SCRIPT);
	fprintf(fp, "minunit %d\n", VPN_SERVER_PPP_UNIT);

	if (ppp_options_file_finish(fp, vpns_opt) != 0) {
		int saved_errno = errno ? errno : EIO;

		if (ppp_options_file_remove(vpns_opt) != 0)
			logmessage(VPNS_LOG_NAME,
				   "PPP VPN options cleanup remains pending at '%s' (errno=%d)",
				   vpns_opt, errno ? errno : EIO);
		logmessage(VPNS_LOG_NAME, "cannot flush or close PPP VPN options (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
	if (chmod(vpns_opt, 0644) != 0) {
		logmessage(VPNS_LOG_NAME, "cannot set PPP VPN options permissions (errno=%d)",
			   errno ? errno : EIO);
		return -1;
	}

	return 0;
}

static int
vpn_server_read_enabled_status(int *enabled)
{
	char *value = NULL;
	int read_status, read_errno;

	errno = 0;
	read_status = nvram_get_checked("vpns_enable", &value);
	read_errno = errno;
	return vpn_server_config_enable_status(read_status, read_errno, value, enabled);
}

static int
vpn_server_read_type_status(int *type)
{
	char *value = NULL;
	int read_status, read_errno, status;

	errno = 0;
	read_status = nvram_get_checked("vpns_type", &value);
	read_errno = errno;
	status = vpn_server_config_type_status(read_status, read_errno, value, type);
	if (status != 0)
		return status;
#if defined(APP_OPENVPN)
	status = vpn_server_config_type_supported(*type, 1);
#else
	status = vpn_server_config_type_supported(*type, 0);
#endif
	if (status != 0)
		errno = status;
	return status;
}

/*
 * Startup/reapply must not combine vpns_enable from one NVRAM generation
 * with vpns_type from another. The initial enable-only read in each caller
 * preserves the fast disabled path; this final gate is authoritative and
 * runs before listener or daemon side effects.
 */
static int
vpn_server_read_start_config_snapshot_status(int *enabled, int *type)
{
	struct nvram_transaction transaction;
	char *enable_value = NULL, *type_value = NULL;
	int enable_read_status, enable_read_errno;
	int type_read_status = 0, type_read_errno = 0;
	int parsed_enabled = 0, parsed_type = 0;
	int openvpn_available, result, end_status, saved_errno = 0;

	if (!enabled || !type) {
		errno = EINVAL;
		return EINVAL;
	}
	if (nvram_transaction_begin(&transaction) != 0) {
		result = errno > 0 ? errno : EIO;
		errno = result;
		return result;
	}
	errno = 0;
	enable_read_status = nvram_transaction_get(&transaction,
						   "vpns_enable", &enable_value);
	enable_read_errno = errno;
	result = vpn_server_config_enable_status(enable_read_status,
						 enable_read_errno,
						 enable_value, &parsed_enabled);
	if (result == 0 && parsed_enabled) {
		errno = 0;
		type_read_status = nvram_transaction_get(&transaction,
							 "vpns_type", &type_value);
		type_read_errno = errno;
	}
#if defined(APP_OPENVPN)
	openvpn_available = 1;
#else
	openvpn_available = 0;
#endif
	if (result == 0)
		result = vpn_server_config_start_snapshot_status(
			enable_read_status, enable_read_errno, enable_value,
			type_read_status, type_read_errno, type_value,
			openvpn_available, &parsed_enabled, &parsed_type);
	if (result != 0)
		saved_errno = result;
	end_status = nvram_transaction_end(&transaction);
	if (end_status != 0 && result == 0) {
		result = errno > 0 ? errno : EIO;
		saved_errno = result;
	}
	if (result != 0) {
		errno = saved_errno > 0 ? saved_errno : result;
		return result;
	}
	*enabled = parsed_enabled;
	*type = parsed_type;
	return 0;
}


static int
vpn_server_transaction_copy_text(struct nvram_transaction *transaction,
				     const char *name, char *buffer,
				     size_t buffer_size)
{
	char *value = NULL;
	const unsigned char *cursor;
	size_t length;
	int read_status, read_errno;

	if (!transaction || !name || !buffer || buffer_size < 1) {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	read_status = nvram_transaction_get(transaction, name, &value);
	read_errno = errno;
	if (read_status < 0) {
		errno = read_errno > 0 ? read_errno : EIO;
		return -1;
	}
	if (read_status == 0) {
		buffer[0] = '\0';
		return 0;
	}
	if (read_status != 1 || !value) {
		errno = EIO;
		return -1;
	}

	length = strlen(value);
	if (length >= buffer_size) {
		errno = EOVERFLOW;
		return -1;
	}
	for (cursor = (const unsigned char *)value; *cursor; ++cursor) {
		if (*cursor < 0x20 || *cursor == 0x7f ||
		    *cursor == '"' || *cursor == '\\') {
			errno = EINVAL;
			return -1;
		}
	}
	memcpy(buffer, value, length + 1);
	return 0;
}

static int
vpn_server_read_acl_snapshot(struct vpn_server_acl_entry *entries,
			     int *entry_count)
{
	struct nvram_transaction transaction;
	char *value = NULL;
	char key[32];
	int key_length, read_status, read_errno, parse_status;
	int parsed_count = 0, parsed_address, i, username_status;
	int active_username_count = 0;
	const char *active_usernames[MAX_CLIENTS_NUM];
	int end_status, result = -1, saved_errno = 0;

	if (!entries || !entry_count) {
		errno = EINVAL;
		return -1;
	}
	memset(entries, 0, sizeof(*entries) * MAX_CLIENTS_NUM);
	*entry_count = 0;

	if (nvram_transaction_begin(&transaction) != 0)
		return -1;

	errno = 0;
	read_status = nvram_transaction_get(&transaction, "vpns_num_x", &value);
	read_errno = errno;
	parse_status = vpn_server_config_int_status(read_status, read_errno,
						    value, 0, 0,
						    MAX_CLIENTS_NUM, &parsed_count);
	if (parse_status != 0) {
		errno = parse_status;
		goto finish_transaction;
	}

	for (i = 0; i < parsed_count; ++i) {
		key_length = snprintf(key, sizeof(key), "vpns_user_x%d", i);
		if (key_length < 0 || (size_t)key_length >= sizeof(key)) {
			errno = EOVERFLOW;
			goto finish_transaction;
		}
		if (vpn_server_transaction_copy_text(&transaction, key,
							  entries[i].username,
							  sizeof(entries[i].username)) != 0)
			goto finish_transaction;

		key_length = snprintf(key, sizeof(key), "vpns_pass_x%d", i);
		if (key_length < 0 || (size_t)key_length >= sizeof(key)) {
			errno = EOVERFLOW;
			goto finish_transaction;
		}
		if (vpn_server_transaction_copy_text(&transaction, key,
							  entries[i].password,
							  sizeof(entries[i].password)) != 0)
			goto finish_transaction;

		/* Preserve legacy behavior: incomplete credential pairs are ignored. */
		if (!entries[i].username[0] || !entries[i].password[0])
			continue;

		active_usernames[active_username_count++] = entries[i].username;
		username_status = vpn_server_acl_usernames_unique(
			active_usernames, (size_t)active_username_count,
			MAX_CLIENTS_NUM);
		if (username_status != 0) {
			errno = username_status;
			goto finish_transaction;
		}

		key_length = snprintf(key, sizeof(key), "vpns_addr_x%d", i);
		if (key_length < 0 || (size_t)key_length >= sizeof(key)) {
			errno = EOVERFLOW;
			goto finish_transaction;
		}
		value = NULL;
		errno = 0;
		read_status = nvram_transaction_get(&transaction, key, &value);
		read_errno = errno;
		parse_status = vpn_server_config_int_status(read_status, read_errno,
							    value, 0, 0, 254,
							    &parsed_address);
		if (parse_status != 0) {
			errno = parse_status;
			goto finish_transaction;
		}
		entries[i].address = (unsigned int)parsed_address;
		entries[i].present = 1;
	}

	*entry_count = parsed_count;
	result = 0;

finish_transaction:
	if (result != 0)
		saved_errno = errno ? errno : EIO;
	end_status = nvram_transaction_end(&transaction);
	if (end_status != 0 && result == 0) {
		result = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (result != 0)
		errno = saved_errno;
	return result;
}


static int
vpn_server_set_l2tp_server_marker(int enabled)
{
	int api_result, saved_errno, status;

	if (enabled != 0 && enabled != 1) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	api_result = nvram_set_int_temp("l2tp_srv_t", enabled);
	saved_errno = errno;
	status = vpn_server_config_write_status(api_result, saved_errno);
	if (status != 0)
		errno = status;
	return status;
}

static enum process_presence
vpn_server_pptpd_presence(int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence presence;

	presence = process_inventory_scan("pptpd", &snapshot);
	if (scan_error)
		*scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	return presence;
}


static int
vpn_server_pptpd_rollback_stop(void *context)
{
	char *svcs[] = { "pptpd", NULL };

	(void)context;
	/* Do not call stop_vpn_server_locked(): it also owns shared xl2tpd. */
	return kill_services(svcs, 3, 1);
}

static enum process_presence
vpn_server_pptpd_rollback_scan(void *context, int *scan_error)
{
	(void)context;
	/* Reconcile from a fresh full process inventory after the targeted stop. */
	return vpn_server_pptpd_presence(scan_error);
}

static int
vpn_server_pptpd_rollback_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static int
vpn_server_pptpd_start_failure_recover(const char *phase)
{
	int failure_errno = errno > 0 ? errno : EIO;
	int stop_status = 0, scan_error = 0;
	enum process_presence final_state = PROCESS_PRESENCE_UNKNOWN;

	(void)detached_daemon_start_rollback_with_grace_ops(
		-1, failure_errno, vpn_server_pptpd_rollback_stop,
		vpn_server_pptpd_rollback_scan, vpn_server_pptpd_rollback_wait,
		NULL, PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS, 3U,
		&stop_status, &final_state, &scan_error);
	if (final_state == PROCESS_PRESENCE_ABSENT) {
		logmessage(VPNS_LOG_NAME,
			   "PPTP %s failed; targeted daemon rollback confirmed absence (stop_status=%d)",
			   phase, stop_status);
	} else {
		logmessage(VPNS_LOG_NAME,
			   "PPTP %s rollback incomplete (primary_errno=%d, stop_status=%d, process_state=%d, scan_error=%d)",
			   phase, failure_errno, stop_status, final_state, scan_error);
	}
	/* Cleanup is secondary: retain the launch/readiness error for PID 1. */
	errno = failure_errno;
	return -1;
}

enum process_presence
firmware_update_vpn_server_presence(int *scan_error)
{
	struct nvram_transaction transaction;
	struct process_snapshot process;
	enum process_presence presence;
	char *value = NULL;
	int enabled = 0, type = 0, l2tp_marker = 0;
	int read_status, read_errno, status, end_status, saved_errno = 0;

	if (scan_error)
		*scan_error = 0;
	if (nvram_transaction_begin(&transaction) != 0) {
		if (scan_error)
			*scan_error = errno > 0 ? errno : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	errno = 0;
	read_status = nvram_transaction_get(&transaction, "vpns_enable", &value);
	read_errno = errno;
	status = vpn_server_config_enable_status(
		read_status, read_errno, value, &enabled);
	if (status == 0) {
		value = NULL;
		errno = 0;
		read_status = nvram_transaction_get(&transaction, "vpns_type", &value);
		read_errno = errno;
		status = vpn_server_config_type_status(
			read_status, read_errno, value, &type);
	}
	if (status == 0) {
		value = NULL;
		errno = 0;
		read_status = nvram_transaction_get(&transaction, "l2tp_srv_t", &value);
		read_errno = errno;
		status = vpn_server_config_enable_status(
			read_status, read_errno, value, &l2tp_marker);
	}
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

	if (l2tp_marker && type != 1) {
		if (scan_error)
			*scan_error = EINVAL;
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (!enabled && !l2tp_marker)
		return PROCESS_PRESENCE_ABSENT;

#if defined(APP_OPENVPN)
	if (enabled && type == 2)
		return firmware_update_openvpn_server_presence(scan_error);
#else
	if (enabled && type == 2) {
		if (scan_error)
			*scan_error = ENOTSUP;
		errno = ENOTSUP;
		return PROCESS_PRESENCE_UNKNOWN;
	}
#endif

	if (type == 1 || l2tp_marker) {
		if (!l2tp_marker)
			return PROCESS_PRESENCE_ABSENT;
		presence = process_inventory_scan("xl2tpd", &process);
		saved_errno = process.error;
		process_snapshot_release(&process);
		presence = firmware_update_vpn_server_l2tp_presence(
			enabled, type, l2tp_marker, presence);
		if (presence == PROCESS_PRESENCE_UNKNOWN && saved_errno <= 0)
			saved_errno = EIO;
	} else if (enabled) {
		presence = vpn_server_pptpd_presence(&saved_errno);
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

static int
vpn_server_pptpd_wait_for_start(void)
{
	int attempt, scan_error, saved_errno;
	enum process_presence process_state;

	if (service_wait_seconds(PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS) != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		logmessage(VPNS_LOG_NAME,
			   "PPTP startup probe wait failed (errno=%d)", saved_errno);
		errno = saved_errno;
		return -1;
	}

	for (attempt = 0; attempt < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; ++attempt) {
		scan_error = 0;
		process_state = vpn_server_pptpd_presence(&scan_error);
		if (process_presence_start_postcondition(0, process_state) == 0)
			return 0;
		if (process_state == PROCESS_PRESENCE_UNKNOWN) {
			saved_errno = scan_error > 0 ? scan_error : EIO;
			if (!process_presence_start_retryable_unknown(
				    process_state, saved_errno)) {
				logmessage(VPNS_LOG_NAME,
					   "cannot verify PPTP daemon startup (process_state=%d, scan_error=%d)",
					   process_state, saved_errno);
				errno = saved_errno;
				return -1;
			}
		} else if (process_state != PROCESS_PRESENCE_ABSENT) {
			saved_errno = EIO;
			logmessage(VPNS_LOG_NAME,
				   "invalid PPTP daemon startup state (process_state=%d)",
				   process_state);
			errno = saved_errno;
			return -1;
		}
		if (attempt + 1 < PROCESS_PRESENCE_START_PROBE_ATTEMPTS) {
			if (service_wait_seconds(PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS) != 0) {
				saved_errno = errno > 0 ? errno : EIO;
				logmessage(VPNS_LOG_NAME,
					   "PPTP startup retry wait failed (errno=%d)", saved_errno);
				errno = saved_errno;
				return -1;
			}
		}
	}

	logmessage(VPNS_LOG_NAME, "pptpd did not remain running after launch");
	errno = ETIMEDOUT;
	return -1;
}

static int vpn_server_stop_with_shared_restore_locked(const char *phase);

static int
start_vpn_server_locked(void)
{
	FILE *fp;
	int i, i_type, xl2tpd_status, pptpd_status, saved_errno;
	int scan_error, openvpn_preflight_status;
	int openvpn_start_status, openvpn_start_errno;
	enum process_presence process_state;
	int marker_status, rollback_status;
	int enabled, config_status, acl_count = 0;
	int acl_address_status, ap_mode = 0, should_run_router_service;
	unsigned int acl_addresses[MAX_CLIENTS_NUM];
	struct vpn_server_acl_entry acl_entries[MAX_CLIENTS_NUM];
	char *vpns_cfg = "/etc/pptpd.conf";
	const char *vpns_sec = "/tmp/ppp/chap-secrets";
	unsigned int vaddr, vmask, vp_b, vp_e;
	struct in_addr pool_in;

	config_status = vpn_server_read_enabled_status(&enabled);
	if (config_status != 0) {
		logmessage(VPNS_LOG_NAME,
			   "cannot read VPN server enable state; refusing startup (errno=%d)",
			   config_status);
		return vpn_server_stop_after_policy_read_failure_locked(
			"after VPN server enable-state read failure", config_status);
	}
	if (!enabled)
		return vpn_server_stop_with_shared_restore_locked(
			"after disabled VPN start");

	config_status = get_ap_mode_status(&ap_mode);
	config_status = vpn_ap_mode_router_service_status(
		config_status, ap_mode, &should_run_router_service);
	if (config_status != 0) {
		logmessage(VPNS_LOG_NAME,
			   "cannot determine router/AP mode; refusing VPN server operation (status=%d)",
			   config_status);
		return vpn_server_stop_after_policy_read_failure_locked(
			"after VPN server AP-mode read failure", config_status);
	}
	if (!should_run_router_service)
		return vpn_server_stop_with_shared_restore_locked(
			"after AP-mode start rejection");

	config_status = vpn_server_read_start_config_snapshot_status(
		&enabled, &i_type);
	if (config_status != 0) {
		logmessage(VPNS_LOG_NAME,
			   "cannot read or validate VPN server configuration snapshot; refusing startup (errno=%d)",
			   config_status);
		return vpn_server_stop_after_policy_read_failure_locked(
			"after VPN server configuration snapshot failure", config_status);
	}
	if (!enabled)
		return vpn_server_stop_with_shared_restore_locked(
			"after disabled VPN start");

	config_status = services_remote_listener_start_status("VPN server");
	if (config_status != 0) {
		saved_errno = config_status;
		if (vpn_server_stop_with_shared_restore_locked(
			    "after remote VPN authorization rejection") != 0)
			logmessage(VPNS_LOG_NAME,
				   "VPN server containment after remote authorization rejection failed (status=%d)",
			   errno ? errno : EIO);
		errno = saved_errno;
		return -1;
	}

#if defined(APP_OPENVPN)
	if (i_type == 2) {
		openvpn_preflight_status = openvpn_server_start_preflight();
		if (openvpn_preflight_status > 0)
			return 0;
		if (openvpn_preflight_status < 0)
			return -1;
		if (clear_vpns_lease_file() != 0) {
			saved_errno = errno > 0 ? errno : EIO;
			logmessage(VPNS_LOG_NAME, "cannot clear VPN lease inventory safely (errno=%d)", saved_errno);
			errno = saved_errno;
			return -1;
		}
		/* start_openvpn_server() still has legacy positive boolean failures. */
		errno = 0;
		openvpn_start_status = start_openvpn_server();
		openvpn_start_errno = errno;
		openvpn_start_status = vpn_server_openvpn_start_status_normalize(
			openvpn_start_status, openvpn_start_errno, &saved_errno);
		if (openvpn_start_status != 0)
			errno = saved_errno;
		return openvpn_start_status;
	}
#endif

	if (i_type != 1) {
		scan_error = 0;
		process_state = vpn_server_pptpd_presence(&scan_error);
		switch (process_presence_start_action_for_state(process_state)) {
		case PROCESS_PRESENCE_START_NEW:
			break;
		case PROCESS_PRESENCE_START_NOTIFY:
			logmessage(VPNS_LOG_NAME,
				   "PPTP daemon is already running; leaving it untouched");
			return 0;
		case PROCESS_PRESENCE_START_ABORT:
		default:
			saved_errno = scan_error > 0 ? scan_error : EIO;
			logmessage(VPNS_LOG_NAME,
				   "cannot verify PPTP daemon state; refusing config/start operation (errno=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}
	}

	if (vpn_server_read_acl_snapshot(acl_entries, &acl_count) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME,
			   "cannot read VPN client credential policy; refusing startup (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	for (i = 0; i < acl_count; ++i)
		acl_addresses[i] = acl_entries[i].present ? acl_entries[i].address : 0;
	acl_address_status = vpn_server_acl_static_addresses_unique(
		acl_addresses, (size_t)acl_count, MAX_CLIENTS_NUM);
	if (acl_address_status != 0) {
		logmessage(VPNS_LOG_NAME,
			   "duplicate static VPN client address; refusing credential publication (status=%d)",
			   acl_address_status);
		errno = acl_address_status;
		return -1;
	}

	if (clear_vpns_lease_file() != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "cannot clear VPN lease inventory safely (errno=%d)", saved_errno);
		errno = saved_errno;
		return -1;
	}

	if (ppp_options_directory_ready("/tmp/ppp") != 0 ||
	    ppp_options_symlink_ready(VPNS_PPP_UP_SCRIPT, "/sbin/rc") != 0 ||
	    ppp_options_symlink_ready(VPNS_PPP_DW_SCRIPT, "/sbin/rc") != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME,
			   "refusing VPN server startup because PPP callback directory/links are unsafe (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	if (get_vpns_pool(&vaddr, &vmask, &vp_b, &vp_e) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME,
			   "cannot read or validate VPN client address pool; refusing startup (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	if (i_type != 1) {
		fp = ppp_options_file_open(vpns_cfg);
		if (!fp) {
			saved_errno = errno ? errno : EIO;
			logmessage(VPNS_LOG_NAME, "cannot safely open PPTP configuration (errno=%d)", saved_errno);
			errno = saved_errno;
			return -1;
		}

		fprintf(fp, "option %s\n", VPN_SERVER_PPPD_OPTIONS);
		fprintf(fp, "connections %d\n", MAX_CLIENTS_NUM);
		pool_in.s_addr = htonl(vaddr);
		fprintf(fp, "localip %s\n", inet_ntoa(pool_in));
		pool_in.s_addr = htonl((vaddr & vmask) | vp_b);
		fprintf(fp, "remoteip %s-%u\n", inet_ntoa(pool_in), vp_e);

		if (ppp_options_file_finish(fp, vpns_cfg) != 0) {
			int saved_errno = errno ? errno : EIO;

			if (ppp_options_file_remove(vpns_cfg) != 0)
				logmessage(VPNS_LOG_NAME,
					   "PPTP configuration cleanup remains pending at '%s' (errno=%d)",
					   vpns_cfg, errno ? errno : EIO);
			logmessage(VPNS_LOG_NAME, "cannot flush or close PPTP configuration (errno=%d)", saved_errno);
			errno = saved_errno;
			return -1;
		}
		if (chmod(vpns_cfg, 0644) != 0) {
			saved_errno = errno ? errno : EIO;
			logmessage(VPNS_LOG_NAME, "cannot set PPTP configuration permissions (errno=%d)", saved_errno);
			errno = saved_errno;
			return -1;
		}
	}

	if (gen_vpns_pppd_options(i_type) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "cannot publish PPP VPN options; server startup aborted (errno=%d)", saved_errno);
		errno = saved_errno;
		return -1;
	}

	/* Credential files must be private before they are opened/truncated. */
	fp = ppp_options_file_open(vpns_sec);
	if (!fp) {
		saved_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "cannot safely open private CHAP secrets (errno=%d)", saved_errno);
		errno = saved_errno;
		return -1;
	}
	{
		char acl_addr[32];
		unsigned int vp_a;

		for (i = 0; i < acl_count; ++i) {
			if (!acl_entries[i].present)
				continue;
			vp_a = acl_entries[i].address;
			if (vp_a >= vp_b && vp_a <= vp_e) {
				pool_in.s_addr = htonl((vaddr & vmask) | vp_a);
				snprintf(acl_addr, sizeof(acl_addr), "%s", inet_ntoa(pool_in));
			} else {
				snprintf(acl_addr, sizeof(acl_addr), "*");
			}
			fprintf(fp, "\"%s\"\t*\t\"%s\"\t%s\n",
				acl_entries[i].username, acl_entries[i].password,
				acl_addr);
		}
		if (ppp_options_file_finish(fp, vpns_sec) != 0) {
			int saved_errno = errno ? errno : EIO;

			if (ppp_options_file_remove(vpns_sec) != 0)
				logmessage(VPNS_LOG_NAME,
					   "CHAP secrets cleanup remains pending at '%s' (errno=%d)",
					   vpns_sec, errno ? errno : EIO);
			logmessage(VPNS_LOG_NAME, "cannot flush or close private CHAP secrets (errno=%d)", saved_errno);
			errno = saved_errno;
			return -1;
		}
	}

	if (i_type == 1) {
		marker_status = vpn_server_set_l2tp_server_marker(1);
		if (marker_status != 0) {
			saved_errno = marker_status;
			rollback_status = vpn_server_set_l2tp_server_marker(0);
			if (rollback_status != 0)
				logmessage(VPNS_LOG_NAME,
					   "cannot roll back L2TP server ownership marker after failed publication (status=%d)",
					   rollback_status);
			logmessage(VPNS_LOG_NAME,
				   "refusing L2TP server startup: cannot publish ownership marker (status=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}

		xl2tpd_status = safe_start_xl2tpd_locked();
		if (xl2tpd_status < 0) {
			saved_errno = errno ? errno : EIO;
			if (xl2tpd_status != XL2TPD_START_STATUS_UNKNOWN) {
				rollback_status = vpn_server_set_l2tp_server_marker(0);
				if (rollback_status != 0)
					logmessage(VPNS_LOG_NAME,
						   "cannot roll back L2TP server ownership marker after daemon-start failure (status=%d)",
						   rollback_status);
			} else {
				logmessage(VPNS_LOG_NAME,
					   "retaining L2TP server ownership marker because xl2tpd presence is unknown (errno=%d)",
					   saved_errno);
			}
			errno = saved_errno;
			return -1;
		}
	} else {
		marker_status = vpn_server_set_l2tp_server_marker(0);
		if (marker_status != 0) {
			saved_errno = marker_status;
			logmessage(VPNS_LOG_NAME,
				   "refusing PPTP server startup: cannot clear L2TP server ownership marker (status=%d)",
				   saved_errno);
			errno = saved_errno;
			return -1;
		}

		/* eval() sees the daemonizing parent; verify the detached child. */
		errno = 0;
		pptpd_status = eval("/usr/sbin/pptpd", "-c", vpns_cfg);
		if (pptpd_status != 0) {
			saved_errno = errno > 0 ? errno : EIO;
			logmessage(VPNS_LOG_NAME,
				   "pptpd launcher failed (status=%d, errno=%d)",
				   pptpd_status, saved_errno);
			errno = saved_errno;
			return vpn_server_pptpd_start_failure_recover("launcher");
		}
		pptpd_status = vpn_server_pptpd_wait_for_start();
		if (pptpd_status != 0) {
			saved_errno = errno > 0 ? errno : EIO;
			errno = saved_errno;
			return vpn_server_pptpd_start_failure_recover("readiness");
		}
		return 0;
	}

	return 0;
}

int
start_vpn_server(void)
{
	int lock_fd, result, saved_errno, lock_errno;

	lock_fd = vpn_server_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		lock_errno = errno > 0 ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "cannot lock VPN server lifecycle for start (errno=%d)", lock_errno);
		errno = lock_errno;
		return -1;
	}
	result = start_vpn_server_locked();
	saved_errno = errno;
	if (vpn_server_lifecycle_lock_release(lock_fd) != 0) {
		int release_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "cannot release VPN server lifecycle lock after start (errno=%d)", release_errno);
		if (result == 0) {
			result = -1;
			saved_errno = release_errno;
		}
	}
	if (result != 0 && saved_errno != 0)
		errno = saved_errno;
	return result;
}

static int
stop_vpn_server_locked(void)
{
	int i, xl2tpd_active, path_length, config_status, saved_errno;
	int marker_status;
	char pppd_pidfiles[MAX_CLIENTS_NUM][64];
	const char *pidfile_paths[MAX_CLIENTS_NUM + 1];
	char *svcs[] = { "bcrelay", "pptpd", NULL, NULL };

	config_status = vpn_server_read_xl2tpd_stop_set_status(&xl2tpd_active);
	if (config_status != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME,
			   "cannot determine shared xl2tpd ownership; refusing partial VPN teardown (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
	if (xl2tpd_active)
		svcs[2] = "xl2tpd";
	for (i = 0; i < MAX_CLIENTS_NUM; i++) {
		path_length = snprintf(pppd_pidfiles[i], sizeof(pppd_pidfiles[i]),
				       "/var/run/ppp%d.pid", VPN_SERVER_PPP_UNIT + i);
		if (path_length < 0 || path_length >= (int)sizeof(pppd_pidfiles[i])) {
			errno = ENAMETOOLONG;
			return -1;
		}
		pidfile_paths[i] = pppd_pidfiles[i];
	}
	pidfile_paths[MAX_CLIENTS_NUM] = NULL;

	/* Record the attempt before stopping the complete target set: the stop
	 * transaction can partially succeed before reporting a later failure.
	 * The failing caller must restore the daemon for any remaining WAN/VPN client. */
	xl2tpd_stop_attempted_vpns = xl2tpd_active;
	/* All daemons and every possible client PPP session are captured and
	 * identity-checked before the first TERM; PPPD targets remain force-only. */
	if (kill_services_with_pidfiles(svcs, pidfile_paths, "pppd", 1, 5, 1) != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		errno = saved_errno;
		logmessage(VPNS_LOG_NAME,
			   "refusing VPN server teardown: daemon or client PPP identity is unknown/active (errno=%d)",
			   saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
	/* The stop-attempt flag was set before the transaction so a partial
	 * stop failure also triggers restoration from restart_vpn_server(). */

#if defined(APP_OPENVPN)
	if (stop_openvpn_server() != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		errno = saved_errno;
		logmessage(VPNS_LOG_NAME,
			   "refusing VPN server cleanup because OpenVPN stop is incomplete (errno=%d)",
			   saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
#endif

	saved_errno = 0;
	marker_status = vpn_server_set_l2tp_server_marker(0);
	if (marker_status != 0) {
		saved_errno = marker_status;
		logmessage(VPNS_LOG_NAME,
			   "cannot clear L2TP server ownership marker during VPN stop (status=%d)",
			   marker_status);
	}

	if (ppp_callback_link_remove_from_directory(
		    "/tmp/ppp", "/sbin/rc", VPNS_PPP_UP_SCRIPT) != 0) {
		int link_errno = errno ? errno : EIO;
		if (saved_errno == 0)
			saved_errno = link_errno;
		logmessage(VPNS_LOG_NAME,
			   "cannot safely remove VPN up callback link (status=%d)",
			   link_errno);
	}
	if (ppp_callback_link_remove_from_directory(
		    "/tmp/ppp", "/sbin/rc", VPNS_PPP_DW_SCRIPT) != 0) {
		int link_errno = errno ? errno : EIO;
		if (saved_errno == 0)
			saved_errno = link_errno;
		logmessage(VPNS_LOG_NAME,
			   "cannot safely remove VPN down callback link (status=%d)",
			   link_errno);
	}

	if (clear_vpns_lease_file() != 0) {
		if (saved_errno == 0)
			saved_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "cannot clear VPN lease inventory safely (errno=%d)", errno);
	}
	if (saved_errno != 0) {
		errno = saved_errno;
		return -1;
	}
	return 0;
}

/*
 * The caller already owns vpn_server_lifecycle_lock. Do not call the public
 * stop_vpn_server() wrapper here: F_SETLK locks are process-associated, so an
 * inner unlock/close would release the caller's outer lock as well.
 */
int
stop_vpn_server_under_lifecycle_lock(void)
{
	return vpn_server_stop_with_shared_restore_locked(
		"after firmware VPN teardown");
}

int
stop_vpn_server(void)
{
	int lock_fd, result, saved_errno;

	lock_fd = vpn_server_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "cannot lock VPN server lifecycle for stop (errno=%d)", saved_errno);
		errno = saved_errno;
		return -1;
	}
	result = vpn_server_stop_with_shared_restore_locked(
		"after public VPN teardown");
	saved_errno = errno;
	if (vpn_server_lifecycle_lock_release(lock_fd) != 0) {
		int release_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "cannot release VPN server lifecycle lock after stop (errno=%d)", release_errno);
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
vpn_server_read_shared_xl2tpd_dependencies(int *wan_l2tp_enabled,
					   int *vpnc_l2tp_enabled)
{
	struct nvram_transaction transaction;
	char *value = NULL;
	int read_status, read_errno, status;
	int wan_enabled = 0, vpnc_enabled = 0;
	int result = -1, saved_errno = 0, end_status;

	if (!wan_l2tp_enabled || !vpnc_l2tp_enabled) {
		errno = EINVAL;
		return -1;
	}
	if (nvram_transaction_begin(&transaction) != 0)
		return -1;

	errno = 0;
	read_status = nvram_transaction_get(&transaction, "l2tp_wan_t", &value);
	read_errno = errno;
	status = vpn_server_config_int_status(read_status, read_errno,
					      value, 0, 0, 1, &wan_enabled);
	if (status != 0) {
		errno = status;
		goto finish_transaction;
	}

	value = NULL;
	errno = 0;
	read_status = nvram_transaction_get(&transaction, "l2tp_cli_t", &value);
	read_errno = errno;
	status = vpn_server_config_int_status(read_status, read_errno,
					      value, 0, 0, 1, &vpnc_enabled);
	if (status != 0) {
		errno = status;
		goto finish_transaction;
	}
	result = 0;

finish_transaction:
	if (result != 0)
		saved_errno = errno ? errno : EIO;
	end_status = nvram_transaction_end(&transaction);
	if (end_status != 0 && result == 0) {
		result = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (result != 0) {
		errno = saved_errno;
		return -1;
	}

	*wan_l2tp_enabled = wan_enabled;
	*vpnc_l2tp_enabled = vpnc_enabled;
	return 0;
}

static int
restore_shared_xl2tpd_locked(const char *phase, int allow_server_listener)
{
	int dependency_status, saved_errno = 0;
	int wan_l2tp_enabled = 0, vpnc_l2tp_enabled = 0;
	int restore_status, restore_errno = 0;

	if (allow_server_listener != 0 && allow_server_listener != 1) {
		errno = EINVAL;
		return EINVAL;
	}
	if (!xl2tpd_stop_attempted_vpns)
		return 0;

	dependency_status = vpn_server_read_shared_xl2tpd_dependencies(
		&wan_l2tp_enabled, &vpnc_l2tp_enabled);
	if (dependency_status != 0)
		saved_errno = errno ? errno : EIO;

	if (!vpn_server_restart_should_attempt_restore_shared_xl2tpd(
		    xl2tpd_stop_attempted_vpns, dependency_status,
		    wan_l2tp_enabled, vpnc_l2tp_enabled))
		return 0;

	/* If dependency state is unreadable, restore rather than leave a potentially
	 * shared transport down; still report the configuration-read failure. */
	/*
	 * A plain VPN stop and a restart whose core firewall/start failed may
	 * restore WAN/VPNC clients, but must not re-publish the VPN server LNS.
	 */
	/* The dependency-read error is already saved separately above. Clear errno
	 * so a failed start cannot inherit a stale value from that read. */
	errno = 0;
	restore_status = allow_server_listener ? safe_start_xl2tpd_locked() :
		safe_start_xl2tpd_clients_locked();
	if (restore_status < 0) {
		restore_errno = vpn_server_restart_restore_failure_errno(
			restore_status, errno);
		logmessage(VPNS_LOG_NAME,
			   "cannot restore shared xl2tpd daemon %s (status=%d, errno=%d)",
			   phase, restore_status, restore_errno);
		rc_service_lifecycle_restore_errno(restore_errno);
	}
	if (dependency_status != 0) {
		logmessage(VPNS_LOG_NAME,
			   "cannot verify shared xl2tpd dependencies %s; restoration was attempted (errno=%d)",
			   phase, saved_errno);
		errno = saved_errno;
		return -1;
	}
	return restore_status < 0 ? restore_status : 0;
}

/*
 * Run the private teardown and shared-transport reconciliation under the
 * caller's lifecycle lock. Reset the attempt marker first so a previous
 * restart cannot authorize restoration for this stop. The policy runner
 * always executes restoration after stop, including partial stop failures.
 */
struct vpn_server_stop_restore_context {
	const char *phase;
	int stop_status;
	int stop_errno;
	int restore_errno;
};

static int
vpn_server_stop_restore_stop(void *context)
{
	struct vpn_server_stop_restore_context *state = context;

	if (!state) {
		errno = EINVAL;
		return EINVAL;
	}
	xl2tpd_stop_attempted_vpns = 0;
	errno = 0;
	state->stop_status = stop_vpn_server_locked();
	if (state->stop_status != 0)
		state->stop_errno = errno > 0 ? errno : EIO;
	return state->stop_status;
}

static int
vpn_server_stop_restore_shared(void *context)
{
	struct vpn_server_stop_restore_context *state = context;
	int status;

	if (!state) {
		errno = EINVAL;
		return EINVAL;
	}
	errno = 0;
	status = restore_shared_xl2tpd_locked(state->phase, 0);
	if (status != 0)
		state->restore_errno = errno > 0 ? errno : EIO;
	return status;
}

static int
vpn_server_stop_with_shared_restore_locked(const char *phase)
{
	struct vpn_server_stop_restore_context state;
	int status;

	if (!phase) {
		errno = EINVAL;
		return EINVAL;
	}
	memset(&state, 0, sizeof(state));
	state.phase = phase;
	status = vpn_server_stop_restore_run(
		vpn_server_stop_restore_stop,
		vpn_server_stop_restore_shared, &state);
	if (status != 0) {
		if (state.stop_status != 0)
			errno = state.stop_errno > 0 ? state.stop_errno : EIO;
		else
			errno = state.restore_errno > 0 ? state.restore_errno : EIO;
	}
	return status;
}


int
restart_vpn_server(void)
{
	int lock_fd, start_status = -1, stop_status, saved_errno = 0, restore_status;
	int restore_server_listener = 0;
	int release_status, restart_status = 0, release_errno, firewall_status;
	int firewall_rules_status = 0;
	int ap_mode = 0, ap_mode_status, should_run_router_service;
#if defined(APP_NFSD)
	int nfs_reload_status;
#endif

	lock_fd = vpn_server_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "cannot lock VPN server lifecycle for restart (errno=%d)", saved_errno);
		errno = saved_errno;
		return -1;
	}

	ap_mode_status = get_ap_mode_status(&ap_mode);
	ap_mode_status = vpn_ap_mode_router_service_status(
		ap_mode_status, ap_mode, &should_run_router_service);
	if (ap_mode_status != 0) {
		saved_errno = vpn_server_restart_read_failure_errno(
			ap_mode_status, errno);
		logmessage(VPNS_LOG_NAME,
			   "cannot determine router/AP mode; refusing VPN server restart (status=%d)",
			   ap_mode_status);
		restart_status = vpn_server_stop_after_policy_read_failure_locked(
			"after VPN server restart AP-mode read failure", ap_mode_status);
		release_status = vpn_server_lifecycle_lock_release(lock_fd);
		if (release_status != 0)
			logmessage(VPNS_LOG_NAME,
				   "cannot release VPN server lifecycle lock after AP-mode read failure (errno=%d)",
				   errno ? errno : EIO);
		errno = saved_errno;
		return vpn_server_restart_first_error(
			restart_status, release_status == 0 ? 0 : -1);
	}

	if (!should_run_router_service) {
		restart_status = vpn_server_stop_with_shared_restore_locked(
			"after AP-mode restart rejection");
		if (restart_status != 0)
			saved_errno = errno > 0 ? errno : EIO;
		release_status = vpn_server_lifecycle_lock_release(lock_fd);
		if (release_status != 0) {
			release_errno = errno ? errno : EIO;
			logmessage(VPNS_LOG_NAME,
				   "cannot release VPN server lifecycle lock after AP-mode stop (errno=%d)",
				   release_errno);
			if (restart_status == 0)
				saved_errno = release_errno;
		}
		if (saved_errno != 0)
			errno = saved_errno;
		return vpn_server_restart_first_error(
			restart_status, release_status == 0 ? 0 : -1);
	}

	xl2tpd_stop_attempted_vpns = 0;
	/* Keep teardown, config publication and service restoration atomic across
	 * independent RC applets and PID 1 notifications. */
	stop_status = stop_vpn_server_locked();
	if (stop_status != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "VPN server restart aborted because stop was incomplete (errno=%d)", saved_errno);
		/* stop_vpn_server_locked() can stop xl2tpd before a later daemon,
		 * script or lease cleanup fails. Restore shared L2TP clients even
		 * when restart cannot proceed to the normal start phase. */
		restart_status = vpn_server_restart_first_error(stop_status,
			restore_shared_xl2tpd_locked("after incomplete VPN teardown", 1));
		release_status = vpn_server_lifecycle_lock_release(lock_fd);
		if (release_status != 0)
			logmessage(VPNS_LOG_NAME, "cannot release VPN server lifecycle lock after aborted restart (errno=%d)",
				   errno ? errno : EIO);
		errno = saved_errno;
		return vpn_server_restart_first_error(restart_status,
						      release_status == 0 ? 0 : -1);
	}
	/* Apply and verify the core firewall before exposing a replacement VPN listener.
	 * The aggregate result can also contain a non-fatal UPnP refresh error, so
	 * keep the core firewall status separate for the start decision. */
	firewall_status = restart_firewall_with_upnp_lifecycle_lock_status(
		&firewall_rules_status);
	if (firewall_status != 0) {
		saved_errno = vpn_server_restart_first_errno(
			restart_status, saved_errno,
			errno ? errno : (firewall_status > 0 ? firewall_status : EIO));
		logmessage(VPNS_LOG_NAME,
			   "VPN server firewall/UPnP refresh incomplete (status=%d, core firewall=%d)",
			   firewall_status, firewall_rules_status);
	}
	restart_status = vpn_server_restart_first_error(restart_status, firewall_status);

	if (vpn_server_restart_firewall_allows_start(firewall_rules_status)) {
		start_status = start_vpn_server_locked();
		if (start_status != 0) {
			saved_errno = vpn_server_restart_first_errno(
				restart_status, saved_errno, errno);
			logmessage(VPNS_LOG_NAME, "VPN server restart failed (status=%d, errno=%d)",
				   start_status, saved_errno);
		}
		restart_status = vpn_server_restart_first_error(restart_status, start_status);
	} else {
		logmessage(VPNS_LOG_NAME,
			   "VPN server startup skipped because firewall rules were not verified (status=%d)",
			   firewall_rules_status);
	}
	restore_server_listener =
		vpn_server_restart_restore_allows_server_listener(
			firewall_rules_status, start_status);
#if defined(APP_NFSD)
	nfs_reload_status = reload_nfsd();
	if (nfs_reload_status != 0) {
		int nfs_reload_errno = errno ? errno : EIO;

		if (restart_status == 0)
			saved_errno = nfs_reload_errno;
		logmessage(VPNS_LOG_NAME,
			   "VPN server restarted but NFS export/share reload failed (status=%d, errno=%d)",
			   nfs_reload_status, nfs_reload_errno);
	}
	restart_status = vpn_server_restart_first_error(restart_status,
						 nfs_reload_status);
#endif
	/* Restore L2TP WAN client/VPNC before releasing the lifecycle lock. */
	restore_status = restore_shared_xl2tpd_locked(
		"after VPN server restart", restore_server_listener);
	if (restore_status < 0) {
		if (restart_status == 0)
			saved_errno = errno ? errno : EIO;
		restart_status = vpn_server_restart_first_error(restart_status, restore_status);
	}

	release_status = vpn_server_lifecycle_lock_release(lock_fd);
	if (release_status != 0) {
		release_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "cannot release VPN server lifecycle lock after restart (errno=%d)",
			   release_errno);
		if (restart_status == 0)
			saved_errno = release_errno;
		restart_status = vpn_server_restart_first_error(restart_status, -1);
	}

	if (restart_status != 0 && saved_errno != 0)
		errno = saved_errno;
	return restart_status;
}

static int
reapply_vpn_server_locked(void)
{
	int i_type, enabled, config_status;
	int ap_mode = 0, should_run_router_service = 0;

	config_status = vpn_server_read_enabled_status(&enabled);
	if (config_status != 0) {
		logmessage(VPNS_LOG_NAME,
			   "cannot read VPN server enable state; refusing reapply (errno=%d)",
			   config_status);
		return vpn_server_stop_after_policy_read_failure_locked(
			"after VPN server reapply enable-state read failure", config_status);
	}
	if (!enabled)
		return vpn_server_stop_with_shared_restore_locked(
			"after disabled VPN reapply");

	config_status = get_ap_mode_status(&ap_mode);
	config_status = vpn_ap_mode_router_service_status(
		config_status, ap_mode, &should_run_router_service);
	if (config_status != 0) {
		logmessage(VPNS_LOG_NAME,
			   "cannot determine router/AP mode; refusing VPN server operation (status=%d)",
			   config_status);
		return vpn_server_stop_after_policy_read_failure_locked(
			"after VPN server reapply AP-mode read failure", config_status);
	}
	if (!should_run_router_service)
		return vpn_server_stop_with_shared_restore_locked(
			"after AP-mode reapply rejection");

	config_status = vpn_server_read_start_config_snapshot_status(
		&enabled, &i_type);
	if (config_status != 0) {
		logmessage(VPNS_LOG_NAME,
			   "cannot read or validate VPN server configuration snapshot; refusing reapply (errno=%d)",
			   config_status);
		return vpn_server_stop_after_policy_read_failure_locked(
			"after VPN server reapply configuration snapshot failure", config_status);
	}
	if (!enabled)
		return vpn_server_stop_with_shared_restore_locked(
			"after disabled VPN reapply");
#if defined(APP_OPENVPN)
	if (i_type == 2) {
		config_status = services_remote_listener_start_status("VPN server");
		if (config_status != 0) {
			int saved_errno = config_status;

			if (vpn_server_stop_with_shared_restore_locked(
				    "after remote VPN reapply authorization rejection") != 0)
				logmessage(VPNS_LOG_NAME,
					   "VPN server containment after reapply authorization rejection failed (status=%d)",
					   errno ? errno : EIO);
			errno = saved_errno;
			return -1;
		}
		return restart_openvpn_server();
	} else
#endif
		return gen_vpns_pppd_options(i_type);
}

int
reapply_vpn_server(void)
{
	int lock_fd, result, release_status, saved_errno = 0, release_errno;

	lock_fd = vpn_server_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "cannot lock VPN server lifecycle for reapply (errno=%d)", saved_errno);
		errno = saved_errno;
		return -1;
	}

	result = reapply_vpn_server_locked();
	if (result != 0)
		saved_errno = errno ? errno : EIO;

	release_status = vpn_server_lifecycle_lock_release(lock_fd);
	if (release_status != 0) {
		release_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "cannot release VPN server lifecycle lock after reapply (errno=%d)",
			   release_errno);
		if (result == 0)
			saved_errno = release_errno;
		result = vpn_server_restart_first_error(result, -1);
	}

	if (result != 0 && saved_errno != 0)
		errno = saved_errno;
	return result;
}


/* The pppd callback is accepted only while its daemon is still the direct
 * parent and its per-interface pid file names that same process. An orphaned
 * callback waits for lifecycle teardown, then fails this identity check. */
static int
vpns_callback_session_is_current(const char *ifname)
{
	const char *pid_text;
	pid_t callback_pid, parent_pid;
	char pidfile[64];
	struct process_identity identity;
	enum process_presence state;
	int path_length;

	if (!firewall_ppp_interface_is_safe(ifname, VPN_SERVER_PPP_UNIT)) {
		errno = EINVAL;
		return -1;
	}
	pid_text = safe_getenv("PPPD_PID");
	if (vpn_server_callback_pid_parse(pid_text, &callback_pid) != 0)
		return 0;

	parent_pid = getppid();
	if (parent_pid <= (pid_t)1 || callback_pid != parent_pid)
		return 0;
	path_length = snprintf(pidfile, sizeof(pidfile), "/var/run/%s.pid", ifname);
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
	return vpn_server_callback_pids_match(callback_pid, parent_pid, identity.pid);
}

/* The lifecycle lock remains held across all callback side effects. */
static int
vpns_callback_lifecycle_enter(const char *ifname, int *lifecycle_fd)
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
	current = vpns_callback_session_is_current(ifname);
	if (current != 1) {
		saved_errno = errno > 0 ? errno : EIO;
		if (vpn_server_lifecycle_lock_release(fd) != 0) {
			release_errno = errno > 0 ? errno : EIO;
			logmessage(VPNS_LOG_NAME,
				   "cannot release VPN lifecycle lock after callback identity rejection (errno=%d)",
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
vpns_firewall_permission(char *ifname, int add, int *changed)
{
	char *argv[8];
	int status, command_errno;

	if (changed)
		*changed = 0;
	if (!firewall_ppp_interface_is_safe(ifname, VPN_SERVER_PPP_UNIT)) {
		logmessage(VPNS_LOG_NAME, "rejecting invalid VPN firewall interface token");
		rc_service_lifecycle_restore_errno(EINVAL);
		return -1;
	}
	argv[0] = "/bin/iptables";
	argv[2] = IPT_CHAIN_NAME_VPN_LIST;
	argv[3] = "-i";
	argv[4] = ifname;
	argv[5] = "-j";
	argv[6] = "ACCEPT";
	argv[7] = NULL;

	/* Both directions are idempotent; ip-up replays must not duplicate ACCEPT rules. */
	argv[1] = "-C";
	errno = 0; /* _eval child exit codes are not errno; discard stale caller state. */
	status = _eval(argv, NULL, 0, NULL);
	if ((add && status == 0) || (!add && status == 1))
		return 0;
	if ((add && status != 1) || (!add && status != 0)) {
		command_errno = vpn_server_callback_command_failure_errno(status, errno);
		logmessage(VPNS_LOG_NAME,
			   "cannot verify VPN firewall permission for %s before %s (status %d)",
			   ifname, add ? "add" : "remove", status);
		rc_service_lifecycle_restore_errno(command_errno);
		return status;
	}

	argv[1] = add ? "-A" : "-D";
	errno = 0;
	status = _eval(argv, NULL, 0, NULL);
	if (status != 0) {
		command_errno = vpn_server_callback_command_failure_errno(status, errno);
		logmessage(VPNS_LOG_NAME,
			   "failed to %s firewall permission for %s (status %d)",
			   add ? "add" : "remove", ifname, status);
		rc_service_lifecycle_restore_errno(command_errno);
		return status;
	}
	if (changed && add)
		*changed = 1;
	return 0;
}

/* Caller holds VPN_SERVER_LEASE_LOCK_FILE across firewall deletion and pruning. */
static int
vpns_prune_lease_file(const char *disconnected_ifname, int *remaining_clients)
{
	int lease_fd = -1, temp_fd = -1, line_status, saved_errno, temp_created = 0;
	int cleanup_status, cleanup_errno;
	FILE *input = NULL, *output = NULL;
	struct stat lease_stat;
	char temp_path[] = "/tmp/.vpns.leases.XXXXXX";
	char line[VPN_SERVER_LEASE_LINE_SIZE];
	char ifname[VPN_SERVER_LEASE_IFNAME_SIZE];
	size_t line_length, record_count = 0;

	if (!disconnected_ifname || !remaining_clients ||
	    !firewall_ppp_interface_is_safe(disconnected_ifname, VPN_SERVER_PPP_UNIT)) {
		errno = EINVAL;
		return -1;
	}
	*remaining_clients = 0;

	/* Never turn a missing/unreadable source into an empty active-client list. */
	lease_fd = rc_io_open_with_retry(VPN_SERVER_LEASE_FILE,
					 O_RDONLY | O_NOFOLLOW,
					 rc_io_system_open, NULL);
	if (lease_fd < 0)
		goto failed;
	if (fstat(lease_fd, &lease_stat) != 0)
		goto failed;
	if (!S_ISREG(lease_stat.st_mode) || lease_stat.st_uid != 0 ||
	    lease_stat.st_nlink != 1 || (lease_stat.st_mode & 077) != 0) {
		errno = EPERM;
		goto failed;
	}
	input = fdopen(lease_fd, "r");
	if (!input)
		goto failed;
	lease_fd = -1;

	/* Do not create a replacement until the source inode passed validation. */
	temp_fd = mkstemp(temp_path);
	if (temp_fd < 0)
		goto failed;
	temp_created = 1;
	if (fchmod(temp_fd, S_IRUSR | S_IWUSR) != 0)
		goto failed;
	output = fdopen(temp_fd, "w");
	if (!output)
		goto failed;
	temp_fd = -1;

	for (;;) {
		line_status = vpn_server_lease_read_line(input, line, sizeof(line),
						 &line_length);
		if (line_status == 0)
			break;
		if (line_status < 0)
			goto failed;
		if (vpn_server_lease_record_count_increment(&record_count,
							    MAX_CLIENTS_NUM) != 0)
			goto failed;
		if (vpn_server_lease_parse_line(line, line_length, ifname,
						 sizeof(ifname)) != 0 ||
		    !firewall_ppp_interface_is_safe(ifname, VPN_SERVER_PPP_UNIT)) {
			errno = EINVAL;
			goto failed;
		}
		if (vpn_server_lease_should_keep(ifname, disconnected_ifname)) {
			if (fwrite(line, 1, line_length, output) != line_length) {
				if (errno == 0)
					errno = EIO;
				goto failed;
			}
			++(*remaining_clients);
		}
	}
	if (ferror(input)) {
		if (errno == 0)
			errno = EIO;
		goto failed;
	}
	if (fclose(input) != 0) {
		input = NULL;
		if (errno == 0)
			errno = EIO;
		goto failed;
	}
	input = NULL;

	if (fflush(output) != 0 || ferror(output)) {
		if (errno == 0)
			errno = EIO;
		goto failed;
	}
	if (fclose(output) != 0) {
		output = NULL;
		if (errno == 0)
			errno = EIO;
		goto failed;
	}
	output = NULL;

	if (rename(temp_path, VPN_SERVER_LEASE_FILE) != 0)
		goto failed;
	temp_path[0] = '\0';
	return 0;

failed:
	saved_errno = errno > 0 ? errno : EIO;
	if (input) {
		cleanup_status = fclose(input);
		input = NULL;
		if (cleanup_status != 0) {
			cleanup_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(
				saved_errno, cleanup_errno);
			logmessage(VPNS_LOG_NAME,
				   "cannot close VPN lease source after prune failure (errno=%d)",
				   cleanup_errno);
		}
	}
	if (output) {
		cleanup_status = fclose(output);
		output = NULL;
		if (cleanup_status != 0) {
			cleanup_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(
				saved_errno, cleanup_errno);
			logmessage(VPNS_LOG_NAME,
				   "cannot close VPN lease temporary stream after prune failure (errno=%d)",
				   cleanup_errno);
		}
	}
	if (lease_fd >= 0) {
		cleanup_status = close(lease_fd);
		lease_fd = -1;
		if (cleanup_status != 0) {
			cleanup_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(
				saved_errno, cleanup_errno);
			logmessage(VPNS_LOG_NAME,
				   "cannot close VPN lease source descriptor after prune failure (errno=%d)",
				   cleanup_errno);
		}
	}
	if (temp_fd >= 0) {
		cleanup_status = close(temp_fd);
		temp_fd = -1;
		if (cleanup_status != 0) {
			cleanup_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(
				saved_errno, cleanup_errno);
			logmessage(VPNS_LOG_NAME,
				   "cannot close VPN lease temporary descriptor after prune failure (errno=%d)",
				   cleanup_errno);
		}
	}
	if (temp_created && temp_path[0] &&
	    config_file_unlink_staged(temp_path) != 0) {
		cleanup_errno = errno > 0 ? errno : EIO;
		saved_errno = vpn_server_callback_first_errno(saved_errno, cleanup_errno);
		logmessage(VPNS_LOG_NAME,
			   "cannot remove temporary VPN lease inventory %s (errno=%d)",
			   temp_path, cleanup_errno);
	}
	*remaining_clients = 0;
	rc_service_lifecycle_restore_errno(saved_errno);
	return -1;
}

static int
vpn_server_transaction_get_int(struct nvram_transaction *transaction,
				const char *name, int default_value,
				int minimum, int maximum, int *result)
{
	char *value = NULL;
	int read_status, read_errno;
	if (!transaction || !name || !result) {
		errno = EINVAL;
		return -1;
	}
	errno = 0;
	read_status = nvram_transaction_get(transaction, name, &value);
	read_errno = errno;
	return vpn_server_config_int_status(read_status, read_errno,
					    value, default_value,
					    minimum, maximum, result);
}

static int
vpn_server_read_ppp_options_snapshot(struct vpn_server_ppp_options *options)
{
	struct nvram_transaction transaction;
	uint32_t lan_address;
	int result = -1, saved_errno = 0, end_status, dhcp_status;

	if (!options) {
		errno = EINVAL;
		return -1;
	}
	memset(options, 0, sizeof(*options));

	/* The DHCP helper has its own checked reads; do not nest it under the
	 * NVRAM transaction lock. */
	dhcp_status = is_dhcpd_enabled_status(0, &options->dhcp_enabled);
	if (dhcp_status != 0) {
		errno = dhcp_status;
		return -1;
	}
	if (nvram_transaction_begin(&transaction) != 0)
		return -1;

	if (vpn_server_transaction_get_int(&transaction, "vpns_auth",
					   0, 0, 1, &options->auth) != 0 ||
	    vpn_server_transaction_get_int(&transaction, "vpns_mppe",
					   0, 0, 3, &options->mppe) != 0 ||
	    vpn_server_transaction_get_int(&transaction, "vpns_vuse",
					   0, 0, 2, &options->vuse) != 0 ||
	    vpn_server_transaction_get_int(&transaction, "vpns_mtu",
					   1450, 1000, 1460, &options->mtu) != 0 ||
	    vpn_server_transaction_get_int(&transaction, "vpns_mru",
					   1450, 1000, 1460, &options->mru) != 0)
		goto finish_transaction;

	if (vpn_server_transaction_copy_text(&transaction, "lan_ipaddr",
					     options->lan_ip,
					     sizeof(options->lan_ip)) != 0 ||
	    vpn_server_pool_parse_ipv4(options->lan_ip, &lan_address) != 0) {
		if (errno == 0)
			errno = EINVAL;
		goto finish_transaction;
	}

	if (options->dhcp_enabled) {
		if (vpn_server_transaction_copy_text(&transaction, "dhcp_dns1_x",
						     options->dns1,
						     sizeof(options->dns1)) != 0 ||
		    vpn_server_transaction_copy_text(&transaction, "dhcp_dns2_x",
						     options->dns2,
						     sizeof(options->dns2)) != 0 ||
		    vpn_server_transaction_copy_text(&transaction, "dhcp_wins_x",
						     options->wins,
						     sizeof(options->wins)) != 0)
			goto finish_transaction;
	}
#if defined(APP_SMBD) || defined(APP_NMBD)
	if (vpn_server_transaction_get_int(&transaction, "wins_enable",
					   0, 0, 1, &options->wins_enabled) != 0)
		goto finish_transaction;
#endif

	result = 0;

finish_transaction:
	if (result != 0)
		saved_errno = errno ? errno : EIO;
	end_status = nvram_transaction_end(&transaction);
	if (end_status != 0 && result == 0) {
		result = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (result != 0) {
		errno = saved_errno;
		return -1;
	}
	return 0;
}

int
get_vpns_pool(unsigned int *ip_v, unsigned int *ip_m,
	      unsigned int *vp_b, unsigned int *vp_e)
{
	struct nvram_transaction transaction;
	char lan_ip_text[16], lan_mask_text[16], virtual_net_text[16];
	uint32_t lan_address, lan_mask, virtual_address;
	uint32_t local_address, result_mask, client_start, client_end;
	int vuse, cli_start = 245, cli_end = 254;
	int result = -1, saved_errno = 0, end_status;

	if (!ip_v || !ip_m || !vp_b || !vp_e) {
		errno = EINVAL;
		return -1;
	}
	if (nvram_transaction_begin(&transaction) != 0)
		return -1;

	if (vpn_server_transaction_get_int(&transaction, "vpns_vuse",
					   0, 0, 2, &vuse) != 0)
		goto finish_transaction;
	if (vpn_server_transaction_copy_text(&transaction, "lan_ipaddr",
					     lan_ip_text, sizeof(lan_ip_text)) != 0 ||
	    vpn_server_transaction_copy_text(&transaction, "lan_netmask",
					     lan_mask_text, sizeof(lan_mask_text)) != 0)
		goto finish_transaction;
	if (vpn_server_pool_parse_ipv4(lan_ip_text, &lan_address) != 0 ||
	    vpn_server_pool_parse_ipv4(lan_mask_text, &lan_mask) != 0) {
		errno = EINVAL;
		goto finish_transaction;
	}

	if (vuse == 0) {
		if (vpn_server_transaction_get_int(&transaction, "vpns_cli0",
						   245, 1, 254, &cli_start) != 0 ||
		    vpn_server_transaction_get_int(&transaction, "vpns_cli1",
						   254, 2, 254, &cli_end) != 0)
			goto finish_transaction;
		if (vpn_server_pool_resolve_lan(lan_address, lan_mask,
						cli_start, cli_end, 50,
						&local_address, &result_mask,
						&client_start, &client_end) != 0)
			goto finish_transaction;
	} else {
		if (vpn_server_transaction_copy_text(&transaction, "vpns_vnet",
						     virtual_net_text,
						     sizeof(virtual_net_text)) != 0)
			goto finish_transaction;
		if (vpn_server_pool_parse_ipv4(virtual_net_text, &virtual_address) != 0) {
			errno = EINVAL;
			goto finish_transaction;
		}
		if (vpn_server_pool_resolve_virtual(virtual_address, lan_address,
						    lan_mask, MAX_CLIENTS_NUM,
						    &local_address, &result_mask,
						    &client_start, &client_end) != 0)
			goto finish_transaction;
	}

	result = 0;

finish_transaction:
	if (result != 0)
		saved_errno = errno ? errno : EIO;
	end_status = nvram_transaction_end(&transaction);
	if (end_status != 0 && result == 0) {
		result = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (result != 0) {
		errno = saved_errno;
		return -1;
	}

	*ip_v = (unsigned int)local_address;
	*ip_m = (unsigned int)result_mask;
	*vp_b = (unsigned int)client_start;
	*vp_e = (unsigned int)client_end;
	return 0;
}



static int
vpn_server_read_callback_mode_snapshot(int *virtual_mode, int *cast_mode)
{
	struct nvram_transaction transaction;
	int next_virtual_mode = 0, next_cast_mode = 0;
	int status, result = -1, saved_errno = 0, end_status;

	if (!virtual_mode || !cast_mode) {
		errno = EINVAL;
		return -1;
	}
	if (nvram_transaction_begin(&transaction) != 0)
		return -1;

	status = vpn_server_transaction_get_int(&transaction, "vpns_vuse",
						 0, 0, 2, &next_virtual_mode);
	if (status != 0) {
		errno = status;
		goto finish_transaction;
	}
	status = vpn_server_transaction_get_int(&transaction, "vpns_cast",
						 0, 0, 3, &next_cast_mode);
	if (status != 0) {
		errno = status;
		goto finish_transaction;
	}
	result = 0;

finish_transaction:
	if (result != 0)
		saved_errno = errno ? errno : EIO;
	end_status = nvram_transaction_end(&transaction);
	if (end_status != 0 && result == 0) {
		result = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (result != 0) {
		errno = saved_errno;
		return -1;
	}
	*virtual_mode = next_virtual_mode;
	*cast_mode = next_cast_mode;
	return 0;
}

static int
vpn_server_read_route_acl_snapshot(struct vpn_server_route_acl_snapshot *snapshot)
{
	struct nvram_transaction transaction;
	char *unused = NULL;
	char key[32];
	uint32_t lan_address, lan_mask, remote_address, remote_mask;
	uint32_t lan_network, lan_broadcast;
	int key_length, i, status, result = -1, saved_errno = 0;
	int end_status;

	if (!snapshot) {
		errno = EINVAL;
		return -1;
	}
	memset(snapshot, 0, sizeof(*snapshot));
	if (nvram_transaction_begin(&transaction) != 0)
		return -1;

	if (vpn_server_transaction_get_int(&transaction, "vpns_num_x",
					   0, 0, MAX_CLIENTS_NUM,
					   &snapshot->entry_count) != 0)
		goto finish_transaction;
	if (vpn_server_transaction_copy_text(&transaction, "lan_ipaddr",
					     snapshot->lan_ip,
					     sizeof(snapshot->lan_ip)) != 0 ||
	    vpn_server_transaction_copy_text(&transaction, "lan_netmask",
					     snapshot->lan_mask,
					     sizeof(snapshot->lan_mask)) != 0)
		goto finish_transaction;
	if (vpn_server_pool_parse_ipv4(snapshot->lan_ip, &lan_address) != 0 ||
	    vpn_server_pool_parse_ipv4(snapshot->lan_mask, &lan_mask) != 0 ||
	    vpn_server_pool_validate_lan(lan_address, lan_mask,
					 &lan_network, &lan_broadcast) != 0) {
		errno = EINVAL;
		goto finish_transaction;
	}

	for (i = 0; i < snapshot->entry_count; ++i) {
		key_length = snprintf(key, sizeof(key), "vpns_user_x%d", i);
		if (key_length < 0 || (size_t)key_length >= sizeof(key)) {
			errno = EOVERFLOW;
			goto finish_transaction;
		}
		if (vpn_server_transaction_copy_text(&transaction, key,
						     snapshot->entries[i].username,
						     sizeof(snapshot->entries[i].username)) != 0)
			goto finish_transaction;

		key_length = snprintf(key, sizeof(key), "vpns_rnet_x%d", i);
		if (key_length < 0 || (size_t)key_length >= sizeof(key)) {
			errno = EOVERFLOW;
			goto finish_transaction;
		}
		if (vpn_server_transaction_copy_text(&transaction, key,
						     snapshot->entries[i].remote_network,
					     sizeof(snapshot->entries[i].remote_network)) != 0)
			goto finish_transaction;

		key_length = snprintf(key, sizeof(key), "vpns_rmsk_x%d", i);
		if (key_length < 0 || (size_t)key_length >= sizeof(key)) {
			errno = EOVERFLOW;
			goto finish_transaction;
		}
		if (vpn_server_transaction_copy_text(&transaction, key,
						     snapshot->entries[i].remote_mask,
					     sizeof(snapshot->entries[i].remote_mask)) != 0)
			goto finish_transaction;

		/* Empty/partial rows were ignored by the legacy callback too. */
		if (!snapshot->entries[i].username[0] ||
		    !snapshot->entries[i].remote_network[0] ||
		    !snapshot->entries[i].remote_mask[0])
			continue;
		if (vpn_server_pool_parse_ipv4(snapshot->entries[i].remote_network,
					       &remote_address) != 0 ||
		    vpn_server_pool_parse_ipv4(snapshot->entries[i].remote_mask,
					       &remote_mask) != 0 ||
		    vpn_server_route_netmask_status(remote_mask) != 0)
			continue;

		/* Normalize the route destination exactly as the web form does. */
		remote_address &= remote_mask;
		{
			struct in_addr normalized;
			normalized.s_addr = htonl(remote_address);
			if (!inet_ntop(AF_INET, &normalized,
				       snapshot->entries[i].remote_network,
				       sizeof(snapshot->entries[i].remote_network))) {
				errno = EINVAL;
				goto finish_transaction;
			}
		}
		snapshot->entries[i].present = 1;
	}

	(void)unused;
	result = 0;

finish_transaction:
	if (result != 0)
		saved_errno = errno ? errno : EIO;
	end_status = nvram_transaction_end(&transaction);
	if (end_status != 0 && result == 0) {
		result = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (result != 0)
		errno = saved_errno;
	return result;
}


int
vpns_route_to_remote_lan(const char *cname, char *ifname, char *gw, int add)
{
	struct vpn_server_route_acl_snapshot snapshot;
	int i, route_status, peer_lookup_status;
	int saved_errno;

	if (!ifname || !ifname[0]) {
		errno = EINVAL;
		return EINVAL;
	}
	peer_lookup_status = vpn_server_route_acl_peer_lookup_status(cname);
	if (peer_lookup_status < 0)
		return EINVAL;
	/* A longer valid peer name cannot match the bounded ACL username field. */
	if (peer_lookup_status == 0)
		return 0;

	if (vpn_server_read_route_acl_snapshot(&snapshot) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(VPNS_LOG_NAME,
			   "cannot read remote-LAN route ACL snapshot for peer %s (errno=%d)",
			   cname, saved_errno);
		errno = saved_errno;
		return saved_errno;
	}

	for (i = 0; i < snapshot.entry_count; ++i) {
		if (!snapshot.entries[i].present ||
		    strcmp(snapshot.entries[i].username, cname) != 0)
			continue;
		if (!is_same_subnet2(snapshot.entries[i].remote_network,
				    snapshot.lan_ip,
				    snapshot.entries[i].remote_mask,
				    snapshot.lan_mask)) {
			route_status = add ?
				route_add(ifname, 0,
					  snapshot.entries[i].remote_network,
					  gw, snapshot.entries[i].remote_mask) :
				route_del(ifname, 0,
					  snapshot.entries[i].remote_network,
					  gw, snapshot.entries[i].remote_mask);
			if (add)
				route_status = route_status_idempotent_add(route_status);
			else
				route_status = route_status_idempotent_delete(route_status);
			if (route_status != 0)
				logmessage(VPNS_LOG_NAME,
					   "remote-LAN route %s failed for peer %s on %s (status=%d)",
					   add ? "add" : "delete", cname, ifname,
					   route_status);
			return route_status;
		}
		break;
	}

	/* No matching remote-LAN ACL, or the network is directly connected. */
	return 0;
}

int
ipup_vpns_main(int argc, char **argv)
{
	int i_cast, i_vuse, lock_fd, firewall_status, lifecycle_fd, callback_state;
	int cleanup_failed = 0, saved_errno = 0, record_length;
	int release_status, release_errno;
	int bridge_readiness_status, bridge_start_error, command_errno;
	int firewall_added = 0, lease_status;
	int scan_error, stop_status, relay_status, route_status, hook_status, ifconfig_status;
	struct process_snapshot snapshot;
	enum process_presence presence;
	enum process_presence_start_action relay_action;
	char *peer_name;
	char lease_record[VPN_SERVER_LEASE_LINE_SIZE];
	struct vpn_server_lease_record lease_candidate;
	char *svcs[] = { "bcrelay", NULL };
	const char *script_name = VPN_SERVER_UPDOWN_SCRIPT;

	if (argc < 7 || !argv || !argv[1] || !argv[5] || !argv[6]) {
		errno = EINVAL;
		return -1;
	}
	if (!firewall_ppp_interface_is_safe(argv[1], VPN_SERVER_PPP_UNIT)) {
		logmessage(VPNS_LOG_NAME, "rejecting VPN up event with invalid PPP interface token");
		rc_service_lifecycle_restore_errno(EINVAL);
		return -1;
	}
	callback_state = vpns_callback_lifecycle_enter(argv[1], &lifecycle_fd);
	if (callback_state <= 0) {
		if (callback_state == 0) {
			logmessage(VPNS_LOG_NAME, "ignoring stale VPN up callback for %s", argv[1]);
			return 0;
		}
		saved_errno = errno > 0 ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "cannot authenticate VPN up callback for %s (errno=%d)",
			   argv[1], saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
	peer_name = safe_getenv("PEERNAME");
	if (!vpn_server_lease_peer_name_valid(peer_name)) {
		logmessage(VPNS_LOG_NAME, "rejecting VPN up event without a peer name");
		saved_errno = EINVAL;
		release_status = vpn_server_lifecycle_lock_release(lifecycle_fd);
		if (release_status != 0) {
			release_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);
			logmessage(VPNS_LOG_NAME,
				   "cannot release VPN lifecycle lock after peer-name validation failure (errno=%d)",
				   release_errno);
		}
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
	record_length = snprintf(lease_record, sizeof(lease_record), "%s %s %s %s\n",
				 argv[1], argv[5], argv[6], peer_name);
	if (record_length < 0 || (size_t)record_length >= sizeof(lease_record) ||
	    vpn_server_lease_parse_record(lease_record, (size_t)record_length,
					  &lease_candidate) != 0 ||
	    strcmp(lease_candidate.ifname, argv[1]) != 0 ||
	    strcmp(lease_candidate.peer_name, peer_name) != 0) {
		logmessage(VPNS_LOG_NAME,
			   "rejecting malformed or non-roundtrippable VPN lease identity for %s",
			   argv[1]);
		saved_errno = EINVAL;
		release_status = vpn_server_lifecycle_lock_release(lifecycle_fd);
		if (release_status != 0) {
			release_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);
			logmessage(VPNS_LOG_NAME,
				   "cannot release VPN lifecycle lock after malformed lease identity (errno=%d)",
				   release_errno);
		}
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
	if (vpn_server_read_callback_mode_snapshot(&i_vuse, &i_cast) != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		logmessage(VPNS_LOG_NAME,
			   "cannot read VPN callback mode; refusing connection setup (errno=%d)",
			   saved_errno);
		release_status = vpn_server_lifecycle_lock_release(lifecycle_fd);
		if (release_status != 0) {
			release_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);
			logmessage(VPNS_LOG_NAME,
				   "cannot release VPN lifecycle lock after callback-mode snapshot failure (errno=%d)",
				   release_errno);
		}
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
	logmessage(VPNS_LOG_NAME, "peer %s (%s) connected - ifname: %s, local IP: %s",
		   argv[6], peer_name, argv[1], argv[5]);
	umask(0000);

	lock_fd = vpn_server_lease_lock_acquire(VPN_SERVER_LEASE_LOCK_FILE);
	if (lock_fd < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "cannot lock VPN lease inventory for connection (errno=%d)", saved_errno);
		release_status = vpn_server_lifecycle_lock_release(lifecycle_fd);
		if (release_status != 0) {
			release_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);
			logmessage(VPNS_LOG_NAME,
				   "cannot release VPN lifecycle lock after lease-lock acquisition failure (errno=%d)",
				   release_errno);
		}
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
	firewall_status = vpns_firewall_permission(argv[1], 1, &firewall_added);
	if (firewall_status != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		release_status = vpn_server_lease_lock_release(lock_fd);
		if (release_status != 0) {
			release_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);
			logmessage(VPNS_LOG_NAME, "cannot release VPN lease lock after firewall-add failure (errno=%d)", release_errno);
		}
		release_status = vpn_server_lifecycle_lock_release(lifecycle_fd);
		if (release_status != 0) {
			release_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);
			logmessage(VPNS_LOG_NAME, "cannot release VPN lifecycle lock after firewall-add failure (errno=%d)", release_errno);
		}
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
	lease_status = append_vpns_lease_record(lease_record, (size_t)record_length);
	if (lease_status < 0) {
		saved_errno = errno ? errno : EIO;
		/* Do not remove a firewall rule that predated this callback. */
		if (firewall_added &&
		    vpns_firewall_permission(argv[1], 0, NULL) != 0)
			logmessage(VPNS_LOG_NAME, "cannot roll back newly added VPN firewall permission for %s", argv[1]);
		release_status = vpn_server_lease_lock_release(lock_fd);
		if (release_status != 0) {
			release_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);
			logmessage(VPNS_LOG_NAME, "cannot release VPN lease lock after append failure (errno=%d)", release_errno);
		}
		release_status = vpn_server_lifecycle_lock_release(lifecycle_fd);
		if (release_status != 0) {
			release_errno = errno > 0 ? errno : EIO;
			saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);
			logmessage(VPNS_LOG_NAME, "cannot release VPN lifecycle lock after append failure (errno=%d)", release_errno);
		}
		logmessage(VPNS_LOG_NAME, "cannot persist VPN lease record for %s (errno=%d)", argv[1], saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
	if (vpn_server_lease_lock_release(lock_fd) != 0) {
		saved_errno = vpn_server_callback_first_errno(saved_errno, errno);
		logmessage(VPNS_LOG_NAME, "cannot release VPN lease lock after successful connection record (errno=%d)", saved_errno);
		cleanup_failed = 1;
	}

	if (i_vuse) {
		char *ifconfig_argv[] = { "ifconfig", argv[1], "-multicast", NULL };
		errno = 0;
		ifconfig_status = _eval(ifconfig_argv, NULL, 0, NULL);
		if (ifconfig_status != 0) {
			command_errno = vpn_server_callback_command_failure_errno(
				ifconfig_status, errno);
			saved_errno = vpn_server_callback_first_errno(
				saved_errno, command_errno);
			logmessage(VPNS_LOG_NAME,
				   "cannot disable multicast on VPN interface %s (status=%d)",
				   argv[1], ifconfig_status);
			cleanup_failed = 1;
		}
	}
	route_status = vpns_route_to_remote_lan(peer_name, argv[1], NULL, 1);
	if (route_status != 0) {
		saved_errno = vpn_server_callback_first_errno(saved_errno, route_status);
		logmessage(VPNS_LOG_NAME, "cannot install remote-LAN route for peer %s (status=%d)",
			   peer_name, route_status);
		cleanup_failed = 1;
	}
	set_vpn_balancing(argv[1], 1);
	if (i_cast == 0 || i_vuse == 0) {
		presence = process_inventory_scan("bcrelay", &snapshot);
		scan_error = snapshot.error;
		if (presence != PROCESS_PRESENCE_RUNNING &&
		    presence != PROCESS_PRESENCE_ABSENT) {
			scan_error = process_inventory_presence_errno(
				presence, scan_error, errno);
			saved_errno = vpn_server_callback_first_errno(
				saved_errno, scan_error);
		}
		process_snapshot_release(&snapshot);
		relay_action = process_presence_start_action_for_state(presence);
		if (relay_action == PROCESS_PRESENCE_START_ABORT) {
			logmessage(VPNS_LOG_NAME,
				   "skipping broadcast relay management because process inventory is unknown (error=%d)",
				   scan_error ? scan_error : EIO);
			cleanup_failed = 1;
		} else if (relay_action == PROCESS_PRESENCE_START_NOTIFY) {
			if (i_cast == 0) {
				errno = 0;
				stop_status = kill_services(svcs, 3, 1);
				if (stop_status != 0) {
					saved_errno = vpn_server_callback_first_errno(
						saved_errno, errno);
					logmessage(VPNS_LOG_NAME,
						   "cannot stop broadcast relay after VPN client connect (status=%d, errno=%d)",
						   stop_status, saved_errno);
					cleanup_failed = 1;
				}
			}
		} else if (relay_action == PROCESS_PRESENCE_START_NEW && i_vuse == 0) {
			/* bcrelay binds one side of its relay to br0. Do not launch it
			 * while LAN bridge readiness is unknown or has failed. */
			if (i_cast == 1 || i_cast == 2 || i_cast == 3) {
				bridge_readiness_status = lan_interface_readiness_status();
				if (!rc_lan_interface_bound_services_start_allowed(
					    bridge_readiness_status)) {
					bridge_start_error = bridge_readiness_status > 0 ?
						bridge_readiness_status : EIO;
					saved_errno = vpn_server_callback_first_errno(
						saved_errno, bridge_start_error);
					errno = bridge_start_error;
					logmessage(VPNS_LOG_NAME,
						   "skipping bcrelay startup because br0 readiness is not confirmed (status=%d)",
						   bridge_start_error);
					cleanup_failed = 1;
				} else {
					if (i_cast == 1 || i_cast == 3) {
						errno = 0;
						relay_status = eval("/usr/sbin/bcrelay", "-d", "-i", IFNAME_BR, "-o", "ppp[1-5][0-9]", "-n");
						if (relay_status != 0) {
							command_errno = vpn_server_callback_command_failure_errno(
								relay_status, errno);
							saved_errno = vpn_server_callback_first_errno(
								saved_errno, command_errno);
							logmessage(VPNS_LOG_NAME,
								   "cannot start bridge-to-client bcrelay after VPN client connect (status=%d)",
								   relay_status);
							cleanup_failed = 1;
						}
					}
					if (i_cast == 2 || i_cast == 3) {
						errno = 0;
						relay_status = eval("/usr/sbin/bcrelay", "-d", "-i", "ppp[1-5][0-9]", "-o", IFNAME_BR, "-n");
						if (relay_status != 0) {
							command_errno = vpn_server_callback_command_failure_errno(
								relay_status, errno);
							saved_errno = vpn_server_callback_first_errno(
								saved_errno, command_errno);
							logmessage(VPNS_LOG_NAME,
								   "cannot start client-to-bridge bcrelay after VPN client connect (status=%d)",
								   relay_status);
							cleanup_failed = 1;
						}
					}
				}
			}
		}
	}
	if (check_if_file_exist(script_name)) {
		char *hook_argv[] = {
			(char *)script_name, "up", argv[1], argv[5], argv[6], peer_name, NULL
		};
		errno = 0;
		hook_status = _eval(hook_argv, NULL, 0, NULL);
		if (hook_status != 0) {
			command_errno = vpn_server_callback_command_failure_errno(
				hook_status, errno);
			saved_errno = vpn_server_callback_first_errno(
				saved_errno, command_errno);
			logmessage(VPNS_LOG_NAME, "VPN up hook failed for peer %s (status=%d)",
				   peer_name, hook_status);
			cleanup_failed = 1;
		}
	}
	if (vpn_server_lifecycle_lock_release(lifecycle_fd) != 0) {
		saved_errno = vpn_server_callback_first_errno(saved_errno, errno);
		logmessage(VPNS_LOG_NAME, "cannot release VPN lifecycle lock after connection callback (errno=%d)", saved_errno);
		cleanup_failed = 1;
	}
	if (cleanup_failed && saved_errno > 0)
		rc_service_lifecycle_restore_errno(saved_errno);
	return cleanup_failed ? -1 : 0;
}

int
ipdown_vpns_main(int argc, char **argv)
{
	int i_clients = 0, firewall_status = -1, lease_status = -1;
	int cleanup_failed = 0, lock_fd, lifecycle_fd, callback_state;
	int scan_error, stop_status, route_status, hook_status, command_errno;
	int i_vuse = 0, i_cast = 0, mode_status, saved_errno = 0;
	struct process_snapshot snapshot;
	enum process_presence presence;
	enum process_presence_start_action relay_action;
	char *peer_name;
	char *svcs[] = { "bcrelay", NULL };
	const char *script_name = VPN_SERVER_UPDOWN_SCRIPT;

	if (argc < 7 || !argv || !argv[1] || !argv[5] || !argv[6]) {
		errno = EINVAL;
		return -1;
	}
	if (!firewall_ppp_interface_is_safe(argv[1], VPN_SERVER_PPP_UNIT)) {
		logmessage(VPNS_LOG_NAME, "rejecting VPN down event with invalid PPP interface token");
		rc_service_lifecycle_restore_errno(EINVAL);
		return -1;
	}
	callback_state = vpns_callback_lifecycle_enter(argv[1], &lifecycle_fd);
	if (callback_state <= 0) {
		if (callback_state == 0) {
			logmessage(VPNS_LOG_NAME, "ignoring stale VPN down callback for %s", argv[1]);
			return 0;
		}
		saved_errno = errno > 0 ? errno : EIO;
		logmessage(VPNS_LOG_NAME, "cannot authenticate VPN down callback for %s (errno=%d)",
			   argv[1], saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
	errno = 0;
	mode_status = vpn_server_read_callback_mode_snapshot(&i_vuse, &i_cast);
	if (mode_status != 0) {
		saved_errno = vpn_server_callback_first_errno(saved_errno, errno);
		logmessage(VPNS_LOG_NAME,
			   "cannot read VPN callback mode; skipping optional relay management (errno=%d)",
			   saved_errno);
		cleanup_failed = 1;
	}
	peer_name = safe_getenv("PEERNAME");
	umask(0000);
	if (!vpn_server_lease_peer_name_valid(peer_name)) {
		route_status = EINVAL;
		saved_errno = vpn_server_callback_first_errno(saved_errno, route_status);
		logmessage(VPNS_LOG_NAME,
			   "VPN down callback has no valid peer name; preserving route lease for %s",
			   argv[1]);
		cleanup_failed = 1;
	} else {
		logmessage(VPNS_LOG_NAME, "peer %s (%s) disconnected", argv[6], peer_name);
		route_status = vpns_route_to_remote_lan(peer_name, argv[1], NULL, 0);
		if (route_status != 0) {
			saved_errno = vpn_server_callback_first_errno(saved_errno, route_status);
			logmessage(VPNS_LOG_NAME, "cannot remove remote-LAN route for peer %s (status=%d)",
				   peer_name, route_status);
			cleanup_failed = 1;
		}
	}
	lock_fd = vpn_server_lease_lock_acquire(VPN_SERVER_LEASE_LOCK_FILE);
	if (lock_fd < 0) {
		saved_errno = vpn_server_callback_first_errno(saved_errno, errno);
		logmessage(VPNS_LOG_NAME, "cannot lock VPN lease inventory for disconnect (errno=%d)", saved_errno);
		cleanup_failed = 1;
	} else {
		firewall_status = vpns_firewall_permission(argv[1], 0, NULL);
		if (firewall_status != 0) {
			saved_errno = vpn_server_callback_first_errno(
				saved_errno,
				vpn_server_callback_command_failure_errno(firewall_status, errno));
			cleanup_failed = 1;
		}
		if (route_status == 0 && firewall_status == 0) {
			lease_status = vpns_prune_lease_file(argv[1], &i_clients);
			if (lease_status != 0) {
				saved_errno = vpn_server_callback_first_errno(saved_errno, errno);
				logmessage(VPNS_LOG_NAME,
					   "cannot safely prune VPN lease inventory (errno=%d); preserving existing file",
					   saved_errno);
				cleanup_failed = 1;
			}
		} else {
			lease_status = -1;
			logmessage(VPNS_LOG_NAME,
				   "preserving VPN lease row for %s until firewall and route cleanup succeed",
				   argv[1]);
		}
		if (vpn_server_lease_lock_release(lock_fd) != 0) {
			saved_errno = vpn_server_callback_first_errno(saved_errno, errno);
			logmessage(VPNS_LOG_NAME, "cannot release VPN lease lock after disconnect (errno=%d)", saved_errno);
			cleanup_failed = 1;
		}
	}
	if (vpn_server_lease_peer_name_valid(peer_name) &&
	    check_if_file_exist(script_name)) {
		char *hook_argv[] = {
			(char *)script_name, "down", argv[1], argv[5], argv[6], peer_name, NULL
		};
		errno = 0;
		hook_status = _eval(hook_argv, NULL, 0, NULL);
		if (hook_status != 0) {
			command_errno = vpn_server_callback_command_failure_errno(
				hook_status, errno);
			saved_errno = vpn_server_callback_first_errno(
				saved_errno, command_errno);
			logmessage(VPNS_LOG_NAME, "VPN down hook failed for peer %s (status=%d)",
				   peer_name, hook_status);
			cleanup_failed = 1;
		}
	}
	if ((lease_status == 0 && i_clients == 0) ||
	    (mode_status == 0 && i_cast == 0)) {
		presence = process_inventory_scan("bcrelay", &snapshot);
		scan_error = snapshot.error;
		if (presence != PROCESS_PRESENCE_RUNNING &&
		    presence != PROCESS_PRESENCE_ABSENT) {
			scan_error = process_inventory_presence_errno(
				presence, scan_error, errno);
			saved_errno = vpn_server_callback_first_errno(
				saved_errno, scan_error);
		}
		process_snapshot_release(&snapshot);
		relay_action = process_presence_start_action_for_state(presence);
		if (relay_action == PROCESS_PRESENCE_START_ABORT) {
			logmessage(VPNS_LOG_NAME,
				   "cannot confirm broadcast relay state after VPN client disconnect (error=%d)",
				   scan_error ? scan_error : EIO);
			cleanup_failed = 1;
		} else if (relay_action == PROCESS_PRESENCE_START_NOTIFY) {
			errno = 0;
			stop_status = kill_services(svcs, 3, 1);
			if (stop_status != 0) {
				saved_errno = vpn_server_callback_first_errno(
					saved_errno, errno);
				logmessage(VPNS_LOG_NAME,
					   "cannot stop broadcast relay after last VPN client disconnect (status=%d, errno=%d)",
					   stop_status, saved_errno);
				cleanup_failed = 1;
			}
		}
	}
	if (vpn_server_lifecycle_lock_release(lifecycle_fd) != 0) {
		saved_errno = vpn_server_callback_first_errno(saved_errno, errno);
		logmessage(VPNS_LOG_NAME, "cannot release VPN lifecycle lock after disconnect callback (errno=%d)", saved_errno);
		cleanup_failed = 1;
	}
	if (cleanup_failed) {
		if (saved_errno > 0)
			rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
	return 0;
}

