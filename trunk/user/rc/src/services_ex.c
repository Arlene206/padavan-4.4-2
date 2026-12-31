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
#include <stdbool.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>
#include <time.h>
#include <dirent.h>
#include <syslog.h>
#include <sys/fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <net/ethernet.h>
#include <net/if.h>

#include "rc.h"
#include "nvram_linux.h"
#include "ipv4_netmask_policy.h"
#include "storage_operation_lock.h"
#include "upnp_restart_policy.h"
#include "dnsmasq_file.h"
#include "dnsmasq_dhcp_range_policy.h"
#include "dnsmasq_static_host_policy.h"
#include "dnsmasq_static_host_nvram_policy.h"
#include "dnsmasq_domain_policy.h"
#include "dnsmasq_resolv_file_policy.h"
#include "inadyn_config_file.h"
#include "wan_nvram_status_policy.h"
#include "ddns_fqdn_policy.h"
#include "inadyn_lifecycle_lock.h"
#include "ddns_restart_policy.h"
#include "detached_daemon_start_policy.h"
#include "dnsmasq_lifecycle_lock.h"
#include "dnsmasq_restart_policy.h"
#include "dnsmasq_nvram_option_policy.h"
#include "dnsmasq_reload_policy.h"
#include "process_inventory.h"
#include "process_presence_start_policy.h"
#include "service_lifecycle_policy.h"
#include "service_start_status.h"
#include "bridge_init_policy.h"
#include "inadyn_daemon_policy.h"
#include "ddns_enabled_policy.h"
#include "manual_ddns_hostname_policy.h"
#include "miniupnpd_config_file.h"
#include "miniupnpd_daemon_policy.h"
#include "ether_addr_parse_policy.h"
#include "miniupnpd_firewall_restart_policy.h"
#include "miniupnpd_presentation_url.h"
#include "miniupnpd_lifecycle_lock.h"
#include "miniupnpd_lan_interface_policy.h"
#include "wan_ifname_policy.h"
#include "miniupnpd_wanif_change_policy.h"
#include "service_wait_policy.h"
#include "samba_config_value_policy.h"
#if defined(APP_SMBD) || defined(APP_NMBD)
#include "shutils.h"
#include "bin_sem_asus.h"
#include "samba_config_file.h"
#include "samba_daemon_policy.h"
#include "samba_process_policy.h"
#include "samba_config_transaction.h"
#include "samba_config_mode_policy.h"
#include "wan_nvram_status_policy.h"
#include <arpa/inet.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <syslog.h>
#include <unistd.h>
#endif

#define DHCPD_STATIC_MAX	64
#define DHCPD_MULTIMAC_MAX	8
#define DHCPD_RANGE_DEF_TAG	"lan"
#define DHCPD_HOSTS_DIR		"/etc/dnsmasq/dhcp"
#define DHCPD_LEASE_FILE	"/tmp/dnsmasq.leases"
#define UPNPD_LEASE_FILE	"/tmp/miniupnpd.leases"
#define INADYN_USER_DIR		"/etc/storage/inadyn"

static int
service_start_wait_one_second(const char *service_name)
{
	int status;

	if (service_wait_seconds(1) == 0)
		return 0;
	status = errno ? errno : EIO;
	logmessage(LOGNAME, "%s startup wait failed (errno=%d)", service_name, status);
	errno = status;
	return status;
}


static int
simple_dhcp_range(const char *ip, char *dip1, char *dip2, const char *mask)
{
	struct in_addr ina;
	uint32_t new_start, new_end;

	if (!is_valid_ipv4(ip) || !is_valid_ipv4(mask) ||
	    !dnsmasq_dhcp_range_default_pool(ntohl(inet_addr_safe(ip)),
					     ntohl(inet_addr_safe(mask)),
					     &new_start, &new_end))
		return 0;

	ina.s_addr = htonl(new_start);
	strcpy(dip1, inet_ntoa(ina));
	ina.s_addr = htonl(new_end);
	strcpy(dip2, inet_ntoa(ina));
	return 1;
}

static int
chk_valid_subnet_pool(const char *ip, char *dip1, char *dip2, const char *mask)
{
	if (is_valid_ipv4(ip) && is_valid_ipv4(mask) &&
	    is_valid_ipv4(dip1) && is_valid_ipv4(dip2) &&
	    dnsmasq_dhcp_range_pool_is_valid(ntohl(inet_addr_safe(ip)),
					     ntohl(inet_addr_safe(mask)),
					     ntohl(inet_addr_safe(dip1)),
					     ntohl(inet_addr_safe(dip2))))
		return 0;

	return simple_dhcp_range(ip, dip1, dip2, mask) ? 1 : -1;
}

static int
arpbind_ethers_snapshot_read(struct dnsmasq_static_arp_snapshot *snapshot)
{
	FILE *fp;
	char buffer[128];
	size_t length;
	int status = 0;
	int saved_errno;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	fp = dnsmasq_file_open_safe_read("/etc/ethers");
	if (!fp) {
		saved_errno = errno ? errno : EIO;
		/* A first boot has no previous generated static-host bindings. */
		if (saved_errno == ENOENT)
			return 0;
		return saved_errno;
	}

	errno = 0;
	while (fgets(buffer, sizeof(buffer), fp)) {
		length = strlen(buffer);
		if (length == 0 || buffer[length - 1] != '\n') {
			status = EIO;
			break;
		}
		buffer[length - 1] = '\0';
		status = dnsmasq_static_arp_snapshot_add_ethers_record(snapshot, buffer);
		if (status != 0)
			break;
	}
	if (ferror(fp) && status == 0)
		status = errno ? errno : EIO;
	if (fclose(fp) != 0 && status == 0)
		status = errno ? errno : EIO;
	if (status != 0)
		memset(snapshot, 0, sizeof(*snapshot));
	return status;
}

static int
arpbind_clear(const struct dnsmasq_static_arp_snapshot *owned)
{
	FILE *fp;
	char buffer[256], arp_ip[16], arp_if[32];
	char *line_end;
	unsigned int arp_flags;
	int result = 0;

	if (!owned)
		return EINVAL;
	/* No saved /etc/ethers records means there are no provably owned entries. */
	if (owned->count == 0)
		return 0;

	fp = fopen("/proc/net/arp", "r");
	if (!fp)
		return errno ? errno : EIO;

	/* A missing, truncated or malformed header is not a complete view. */
	if (!fgets(buffer, sizeof(buffer), fp)) {
		result = ferror(fp) ? (errno ? errno : EIO) : EIO;
		goto done;
	}
	line_end = strchr(buffer, '\n');
	if (!line_end) {
		result = EIO;
		logmessage(LOGNAME,
			   "truncated /proc/net/arp header; static ARP cleanup is incomplete");
		goto done;
	}
	*line_end = '\0';
	if (!dnsmasq_static_arp_header_is_valid(buffer)) {
		result = EIO;
		logmessage(LOGNAME,
			   "malformed /proc/net/arp header; static ARP cleanup is incomplete");
		goto done;
	}

	while (fgets(buffer, sizeof(buffer), fp)) {
		int command_status, command_errno, arp_errno, parse_status;

		line_end = strchr(buffer, '\n');
		if (!line_end) {
			parse_status = EIO;
		} else {
			*line_end = '\0';
			parse_status = dnsmasq_static_arp_record_parse(
				buffer, arp_ip, sizeof(arp_ip), &arp_flags,
				arp_if, sizeof(arp_if));
		}
		if (parse_status != 0) {
			if (!result)
				result = parse_status;
			logmessage(LOGNAME,
				   "malformed or truncated /proc/net/arp row; static ARP cleanup is incomplete (status=%d)",
				   parse_status);
			break;
		}
		if (!(arp_flags & 0x04) || strcmp(arp_if, IFNAME_BR) != 0 ||
		    !dnsmasq_static_arp_snapshot_contains_record(owned, buffer))
			continue;

		errno = 0;
		command_status = doSystem("arp -i %s -d %s", IFNAME_BR, arp_ip);
		command_errno = errno;
		arp_errno = dnsmasq_static_arp_command_errno(command_status,
							       command_errno);
		if (arp_errno) {
			if (!result)
				result = arp_errno;
			logmessage(LOGNAME,
				   "cannot remove owned static ARP binding %s (status=%d errno=%d)",
				   arp_ip, command_status, command_errno);
		}
	}
	if (ferror(fp) && !result)
		result = errno ? errno : EIO;

done:
	if (fclose(fp) != 0 && !result)
		result = errno ? errno : EIO;
	return result;
}

/* BusyBox arp reports success only after SIOCSARP succeeds. A failed add is
 * not included in rollback: deleting that target could destroy an older entry. */
static int
dnsmasq_static_arp_command(const char *ip, const char *mac, int add, void *context)
{
	int command_status, command_errno, arp_errno;

	(void)context;
	errno = 0;
	if (add)
		command_status = doSystem("arp -i %s -s %s %s", IFNAME_BR, ip, mac);
	else
		command_status = doSystem("arp -i %s -d %s", IFNAME_BR, ip);
	command_errno = errno;
	arp_errno = dnsmasq_static_arp_command_errno(command_status, command_errno);
	if (arp_errno)
		logmessage(LOGNAME, "cannot %s static ARP binding %s (status=%d errno=%d)",
			   add ? "install" : "remove", ip, command_status, command_errno);
	return arp_errno;
}

/*
 * Reapply a validated /etc/ethers ownership snapshot. Keep this immutable
 * copy until ARP application and generated-file publication both commit.
 */
static int
arpbind_apply_ethers_snapshot(
	const struct dnsmasq_static_arp_snapshot *snapshot)
{
	return dnsmasq_static_arp_snapshot_apply(
		snapshot, dnsmasq_static_arp_command, NULL);
}

/*
 * Restoring the last known-good set is compensating recovery, not a new
 * generation transaction: keep successful entries and continue attempting
 * all remaining entries if one kernel ARP add fails.
 */
static int
arpbind_restore_ethers_snapshot(
	const struct dnsmasq_static_arp_snapshot *snapshot)
{
	return dnsmasq_static_arp_snapshot_restore(
		snapshot, dnsmasq_static_arp_command, NULL);
}

struct ip4_items_t {
	in_addr_t ip4;
	int count;
	char *hname;
	char *mac[DHCPD_MULTIMAC_MAX];
};

static void
free_static_ethers_items(struct ip4_items_t *ip4_list)
{
	int i, j;

	for (i = 0; i < DHCPD_STATIC_MAX; i++) {
		struct ip4_items_t *item = &ip4_list[i];

		for (j = 0; j < DHCPD_MULTIMAC_MAX; j++) {
			if (item->mac[j])
				free(item->mac[j]);
		}
		if (item->hname)
			free(item->hname);
	}
}

/*
 * Prepare every generated file beside its destination and publish each only
 * after the complete in-memory configuration has been written.  A failure
 * prevents DNSMasq from starting/restarting; existing running instances keep
 * their last loaded configuration.  The three renames are individually
 * atomic, not a cross-filesystem multi-file transaction.
 */
static int
dnsmasq_static_host_nvram_begin(void *context)
{
	return nvram_transaction_begin((struct nvram_transaction *)context);
}


static int
dnsmasq_static_host_nvram_get(void *context, const char *param_name,
			      char **value)
{
	return nvram_transaction_get((struct nvram_transaction *)context,
				     param_name, value);
}


static int
dnsmasq_static_host_nvram_end(void *context)
{
	return nvram_transaction_end((struct nvram_transaction *)context);
}


static int
fill_static_ethers(const char *lan_ip, const char *lan_mask)
{
	FILE *fp[3] = { NULL, NULL, NULL };
	in_addr_t ip4, ip4_lan;
	struct ip4_items_t ip4_list[DHCPD_STATIC_MAX];
	struct dnsmasq_static_host_nvram_snapshot nvram_snapshot;
	struct nvram_transaction nvram_transaction;
	int i, j, i_max_items, i_arp_bind;
	int path_length, result = 0;
	int directory_status, close_status, close_errno, publish_cleanup_status;
	char dh_fn[64] = {0}, dhcp_hosts_stage[96] = "";
	char dhcp_hosts_backup[128] = "";
	char ethers_stage[] = "/etc/ethers.XXXXXX";
	char ethers_backup[] = "/etc/ethers.rollback.XXXXXX";
	char hosts_static_stage[] = "/tmp/hosts.static.XXXXXX";
	char hosts_static_backup[] = "/tmp/hosts.static.rollback.XXXXXX";
	char *smac, *sip4, *shname, *copy;
	struct in_addr in;
	const char *destinations[3];
	char *staged_paths[3];
	char *backup_paths[3];

	memset(ip4_list, 0, sizeof(ip4_list));
	i_arp_bind = 0;

	/* Snapshot every configured value before opening staging files. A backend
	 * error must not replace last-known-good DHCP host/ethers configuration. */
	result = dnsmasq_static_host_nvram_snapshot_read(
		&nvram_snapshot, dnsmasq_static_host_nvram_begin,
		dnsmasq_static_host_nvram_get, dnsmasq_static_host_nvram_end,
		&nvram_transaction);
	if (result != 0) {
		logmessage(LOGNAME,
			   "cannot read static DHCP host configuration; refusing DNSMasq publication (errno=%d)",
			   result);
		errno = result;
		return result;
	}

	staged_paths[0] = dhcp_hosts_stage;
	staged_paths[1] = ethers_stage;
	staged_paths[2] = hosts_static_stage;
	backup_paths[0] = dhcp_hosts_backup;
	backup_paths[1] = ethers_backup;
	backup_paths[2] = hosts_static_backup;
	destinations[1] = "/etc/ethers";
	destinations[2] = "/tmp/hosts.static";

	/* Verify every directory component without following symlinks before
	 * publishing generated DHCP host data under /etc/dnsmasq/dhcp. */
	directory_status = dnsmasq_static_host_directory_prepare(
		"/etc", "/etc/dnsmasq", geteuid());
	if (directory_status == 0)
		directory_status = dnsmasq_static_host_directory_prepare(
			"/etc/dnsmasq", DHCPD_HOSTS_DIR, geteuid());
	if (directory_status != 0) {
		result = directory_status;
		/* No rollback snapshots exist yet; clear template names so early
		 * failure cleanup does not report nonexistent recovery files. */
		backup_paths[0][0] = '\0';
		backup_paths[1][0] = '\0';
		backup_paths[2][0] = '\0';
		logmessage(LOGNAME,
			   "unsafe or unavailable DNSMasq static-host directory (errno=%d); preserving current files",
			   result);
		errno = result;
		goto failed;
	}
	path_length = snprintf(dh_fn, sizeof(dh_fn), "%s/dhcp-hosts.rc",
			       DHCPD_HOSTS_DIR);
	if (path_length < 0 || path_length >= (int)sizeof(dh_fn)) {
		errno = ENAMETOOLONG;
		goto failed;
	}
	destinations[0] = dh_fn;
	path_length = snprintf(dhcp_hosts_backup, sizeof(dhcp_hosts_backup),
			       "%s.rollback.XXXXXX", dh_fn);
	if (path_length < 0 || path_length >= (int)sizeof(dhcp_hosts_backup)) {
		errno = ENAMETOOLONG;
		goto failed;
	}
	path_length = snprintf(dhcp_hosts_stage, sizeof(dhcp_hosts_stage),
			       "%s.XXXXXX", dh_fn);
	if (path_length < 0 || path_length >= (int)sizeof(dhcp_hosts_stage)) {
		errno = ENAMETOOLONG;
		goto failed;
	}

	fp[0] = dnsmasq_file_open(dhcp_hosts_stage);
	if (!fp[0])
		goto failed;
	fp[1] = dnsmasq_file_open(ethers_stage);
	if (!fp[1])
		goto failed;
	fp[2] = dnsmasq_file_open(hosts_static_stage);
	if (!fp[2])
		goto failed;

	if (nvram_snapshot.enabled == 1) {
		ip4_lan = inet_addr_safe(lan_ip);
		i_arp_bind = nvram_snapshot.arp_enabled;
		i_max_items = (int)nvram_snapshot.item_count;

		/* First pass: allocate a complete normalized snapshot. */
		for (j = 0; j < i_max_items; j++) {
			smac = nvram_snapshot.entries[j].mac;
			if (!dnsmasq_static_mac_is_valid(smac)) {
				logmessage(LOGNAME,
					   "ignoring invalid static DHCP MAC at index %d", j);
				continue;
			}
			sip4 = nvram_snapshot.entries[j].ip;
			ip4 = inet_addr_safe(sip4);
			if (ip4 == INADDR_ANY || ip4 == INADDR_NONE || ip4 == ip4_lan)
				continue;
			if (!is_same_subnet(sip4, lan_ip, lan_mask))
				continue;
			shname = nvram_snapshot.entries[j].hostname;

			for (i = 0; i < DHCPD_STATIC_MAX; i++) {
				struct ip4_items_t *ipl = &ip4_list[i];

				if (!ipl->ip4) {
					copy = strdup(smac);
					if (!copy) {
						errno = ENOMEM;
						goto failed;
					}
					ipl->ip4 = ip4;
					ipl->count = 1;
					ipl->mac[0] = copy;
					if (is_valid_hostname(shname)) {
						copy = strdup(shname);
						if (!copy) {
							errno = ENOMEM;
							goto failed;
						}
						ipl->hname = copy;
					}
					break;
				}
				if (ipl->ip4 == ip4) {
					if (ipl->count < DHCPD_MULTIMAC_MAX) {
						copy = strdup(smac);
						if (!copy) {
							errno = ENOMEM;
							goto failed;
						}
						ipl->mac[ipl->count] = copy;
						ipl->count++;
					}
					if (!ipl->hname && is_valid_hostname(shname)) {
						copy = strdup(shname);
						if (!copy) {
							errno = ENOMEM;
							goto failed;
						}
						ipl->hname = copy;
					}
					break;
				}
			}
		}

		/* Second pass: write only to private staging files. */
		for (i = 0; i < DHCPD_STATIC_MAX; i++) {
			struct ip4_items_t *ipl = &ip4_list[i];

			if (!ipl->ip4)
				break;

			in.s_addr = ipl->ip4;
			sip4 = inet_ntoa(in);
			if (ipl->count > 0) {
				for (j = 0; j < ipl->count; j++) {
					smac = ipl->mac[j];
					if (!smac)
						continue;
					fprintf(fp[0], "%c%c:%c%c:%c%c:%c%c:%c%c:%c%c,",
						smac[0], smac[1], smac[2], smac[3], smac[4], smac[5],
						smac[6], smac[7], smac[8], smac[9], smac[10], smac[11]);
				}
				fprintf(fp[0], "set:%s,%s\n", DHCPD_RANGE_DEF_TAG, sip4);
			}

			/* Keep /etc/ethers coherent with the same staged lease snapshot. */
			if (i_arp_bind && ipl->count == 1 && ipl->mac[0]) {
				smac = ipl->mac[0];
				fprintf(fp[1], "%c%c:%c%c:%c%c:%c%c:%c%c:%c%c %s\n",
					smac[0], smac[1], smac[2], smac[3], smac[4], smac[5],
					smac[6], smac[7], smac[8], smac[9], smac[10], smac[11], sip4);
			}

			if (ipl->hname)
				fprintf(fp[2], "%s %s\n", sip4, sanity_hostname(ipl->hname));
		}
	}

	/* Keep DHCP hosts, ethers and named-host snapshots in one rollback set. */
	if (dnsmasq_file_publish_set_with_cleanup_status(
		    fp, staged_paths, destinations, backup_paths,
		    ARRAY_SIZE(fp), 0644, &publish_cleanup_status) != 0) {
		result = errno ? errno : EIO;
		if (publish_cleanup_status != 0) {
			close_errno = publish_cleanup_status;
			result = dnsmasq_static_host_cleanup_errno(
				result, -1, close_errno);
			logmessage(LOGNAME,
				   "cannot close unprocessed staged static DHCP streams after publication failure (errno=%d)",
				   close_errno);
		}
		goto failed;
	}

	/* The set helper tries once; retry snapshots while the path buffers are
	 * live, but never undo already-published outputs for a cleanup warning. */
	for (i = 0; i < ARRAY_SIZE(backup_paths); i++) {
		if (dnsmasq_file_backup_discard(backup_paths[i]) != 0)
			logmessage(LOGNAME,
				   "cannot remove DHCP rollback snapshot '%s' after publish (errno=%d)",
				   backup_paths[i], errno ? errno : EIO);
	}

	/*
	 * Kernel ARP state is updated by the lifecycle caller only after it has
	 * confirmed the old daemon is absent. Publishing files must not alter
	 * bindings while a failed refresh is keeping the current daemon alive.
	 */
	goto cleanup;

failed:
	if (!result)
		result = errno ? errno : EIO;
	for (i = 0; i < ARRAY_SIZE(fp); i++) {
		if (fp[i]) {
			close_status = fclose(fp[i]);
			fp[i] = NULL;
			if (close_status != 0) {
				close_errno = errno > 0 ? errno : EIO;
				result = dnsmasq_static_host_cleanup_errno(
					result, close_status, close_errno);
				logmessage(LOGNAME,
					   "cannot close staged static DHCP file '%s' after preparation failure (errno=%d)",
					   staged_paths[i], close_errno);
			}
		}
		if (dnsmasq_file_discard(staged_paths[i]) != 0)
			logmessage(LOGNAME, "cannot remove staged static DHCP file '%s' (errno=%d)",
				   staged_paths[i], errno ? errno : EIO);
		if (backup_paths[i] && backup_paths[i][0])
			logmessage(LOGNAME, "retaining DHCP rollback snapshot '%s' for recovery",
				   backup_paths[i]);
	}

cleanup:
	free_static_ethers_items(ip4_list);
	if (result != 0) {
		logmessage(LOGNAME,
			   "cannot complete static DHCP host/ethers preparation; refusing DNSMasq update (errno=%d)",
			   result);
		errno = result;
		return result;
	}
	return 0;
}

static int
dnsmasq_split_dns_transaction_begin(void *context)
{
	return nvram_transaction_begin((struct nvram_transaction *)context);
}

static int
dnsmasq_split_dns_transaction_get(void *context, const char *name, char **value)
{
	return nvram_transaction_get((struct nvram_transaction *)context, name, value);
}

static int
dnsmasq_split_dns_transaction_end(void *context)
{
	return nvram_transaction_end((struct nvram_transaction *)context);
}

int
fill_dnsmasq_servers_status(int *changed)
{
	FILE *fp;
	int lock, saved_errno, snapshot_status;
	char word[256], *next, *wan_dns, *wan_dom;
	char servers_path[] = "/tmp/dnsmasq.servers.XXXXXX";
	const char *storage_dir = "/etc/storage/dnsmasq";
	struct nvram_transaction transaction;
	struct dnsmasq_split_dns_nvram_snapshot nvram_snapshot;

	if (changed)
		*changed = 0;

	lock = file_lock("dservers");
	if (lock < 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot acquire DNS server snapshot lock; refusing publication (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	/* Snapshot complete split-DNS policy before creating a replacement. */
	memset(&transaction, 0, sizeof(transaction));
	transaction.lock_fd = -1;
	snapshot_status = dnsmasq_split_dns_nvram_snapshot_read(
		&nvram_snapshot, dnsmasq_split_dns_transaction_begin,
		dnsmasq_split_dns_transaction_get,
		dnsmasq_split_dns_transaction_end, &transaction);
	if (snapshot_status != 0) {
		saved_errno = snapshot_status > 0 ? snapshot_status : EIO;
		logmessage(LOGNAME,
			   "cannot snapshot VPN/MAN domain-specific DNS routing policy; preserving existing server file (status=%d)",
			   saved_errno);
		file_unlock(lock);
		errno = saved_errno;
		return -1;
	}

	fp = dnsmasq_file_open(servers_path);
	if (!fp) {
		saved_errno = errno ? errno : EIO;
		if (dnsmasq_file_discard(servers_path) != 0)
			logmessage(LOGNAME, "cannot remove DNS server snapshot stage '%s' after open failure (errno=%d)",
				   servers_path, errno ? errno : EIO);
		logmessage(LOGNAME, "cannot stage DNS server snapshot (errno=%d)", saved_errno);
		file_unlock(lock);
		errno = saved_errno;
		return -1;
	}

	/* add DNS servers (via specific domain) for static VPN client */
	if (nvram_snapshot.vpn_private_dns_enabled) {
		wan_dom = nvram_snapshot.vpn_domain;
		wan_dns = nvram_snapshot.vpn_dns_servers;
		if (dnsmasq_valid_server_domain(wan_dom) && strlen(wan_dns) > 6) {
			foreach(word, wan_dns, next) {
				if (is_valid_ipv4(word))
					fprintf(fp, "server=/%s/%s\n", wan_dom, word);
			}
		} else if (wan_dom[0]) {
			logmessage(LOGNAME, "ignoring invalid domain-specific DNS routing domain");
		}
	}

	/* add DNS servers (via specific domain) for MAN subnet */
	wan_dom = nvram_snapshot.man_domain;
	wan_dns = nvram_snapshot.man_dns_servers;
	if (dnsmasq_valid_server_domain(wan_dom) && strlen(wan_dns) > 6) {
		foreach(word, wan_dns, next) {
			if (is_valid_ipv4(word))
				fprintf(fp, "server=/%s/%s\n", wan_dom, word);
		}
	} else if (wan_dom[0]) {
		logmessage(LOGNAME, "ignoring invalid domain-specific DNS routing domain");
	}

	snapshot_status = load_user_config(fp, storage_dir, "dnsmasq.servers", NULL);
	if (snapshot_status != 0) {
		saved_errno = snapshot_status > 0 ? snapshot_status : EIO;
		if (fclose(fp) != 0)
			logmessage(LOGNAME, "cannot close failed DNS server snapshot stage (errno=%d)",
				   errno ? errno : EIO);
		if (dnsmasq_file_discard(servers_path) != 0)
			logmessage(LOGNAME, "cannot remove DNS server snapshot stage after user overlay failure (errno=%d)",
				   errno ? errno : EIO);
		logmessage(LOGNAME,
			   "cannot append user DNSMasq server overlay; preserving existing server file (status=%d)",
			   saved_errno);
		file_unlock(lock);
		errno = saved_errno;
		return -1;
	}

	/* Compare only after flushing the stdio buffer. */
	if (fflush(fp) != 0 || ferror(fp)) {
		saved_errno = errno ? errno : EIO;
		if (fclose(fp) != 0)
			logmessage(LOGNAME, "cannot close failed DNS server snapshot stage (errno=%d)",
				   errno ? errno : EIO);
		if (dnsmasq_file_discard(servers_path) != 0)
			logmessage(LOGNAME, "cannot remove failed DNS server snapshot stage '%s' (errno=%d)",
				   servers_path, errno ? errno : EIO);
		logmessage(LOGNAME, "cannot flush DNS server snapshot stage (errno=%d)", saved_errno);
		file_unlock(lock);
		errno = saved_errno;
		return -1;
	}

	/*
	 * Split DNS rules are consumed separately from resolv.conf. Avoid
	 * replacing the active file for an identical snapshot; callers can then
	 * distinguish a real upstream change from a routine DHCP refresh.
	 */
	if (dnsmasq_file_contents_equal(DNS_SERVERS_FILE, servers_path)) {
		if (fclose(fp) != 0) {
			saved_errno = errno ? errno : EIO;
			if (dnsmasq_file_discard(servers_path) != 0)
				logmessage(LOGNAME, "cannot remove unchanged DNS server stage '%s' (errno=%d)",
					   servers_path, errno ? errno : EIO);
			logmessage(LOGNAME, "cannot close unchanged DNS server snapshot stage (errno=%d)",
				   saved_errno);
			file_unlock(lock);
			errno = saved_errno;
			return -1;
		}
		if (dnsmasq_file_discard(servers_path) != 0) {
			saved_errno = errno ? errno : EIO;
			logmessage(LOGNAME, "cannot remove unchanged DNS server stage '%s' (errno=%d)",
				   servers_path, saved_errno);
			file_unlock(lock);
			errno = saved_errno;
			return -1;
		}
		file_unlock(lock);
		return 0;
	}

	/*
	 * update_resolvconf() is invoked by short-lived DHCP callback applets.
	 * Persist the reload request in volatile NVRAM before publishing so a
	 * later callback can retry even when the staged bytes are now identical.
	 */
	if (changed) {
		errno = 0;
		if (nvram_set_int_temp(DNSMASQ_RELOAD_PENDING, 1) != 0) {
			saved_errno = errno ? errno : EIO;
			if (fclose(fp) != 0)
				logmessage(LOGNAME, "cannot close DNS server stage after pending-marker failure (errno=%d)",
					   errno ? errno : EIO);
			if (dnsmasq_file_discard(servers_path) != 0)
				logmessage(LOGNAME, "cannot remove DNS server stage after pending-marker failure (errno=%d)",
					   errno ? errno : EIO);
			file_unlock(lock);
			errno = saved_errno;
			return -1;
		}
	}

	if (dnsmasq_file_publish(fp, servers_path, DNS_SERVERS_FILE, 0644) != 0) {
		saved_errno = errno ? errno : EIO;
		if (dnsmasq_file_discard(servers_path) != 0)
			logmessage(LOGNAME, "cannot remove failed DNS server snapshot stage '%s' after publish failure (errno=%d)",
				   servers_path, errno ? errno : EIO);
		logmessage(LOGNAME, "cannot publish DNS server snapshot (errno=%d)", saved_errno);
		file_unlock(lock);
		errno = saved_errno;
		return -1;
	}

	if (changed)
		*changed = 1;
	file_unlock(lock);
	return 0;
}

int
fill_dnsmasq_servers(void)
{
	return fill_dnsmasq_servers_status(NULL);
}

///////////////////////////////////////////////////////////////////////
// dnsmasq
///////////////////////////////////////////////////////////////////////

int
is_dns_dhcpd_run(void)
{
	return pids("dnsmasq");
}

#define DNSMASQ_START_WAIT_ATTEMPTS	4

static enum process_presence
dnsmasq_process_presence(int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence presence;
	int saved_error;

	presence = process_inventory_scan("dnsmasq", &snapshot);
	saved_error = dnsmasq_reload_presence_error(presence, snapshot.error, errno);
	if (scan_error)
		*scan_error = saved_error;
	process_snapshot_release(&snapshot);
	/* free()/snapshot cleanup is not allowed to erase the scan failure. */
	errno = saved_error;
	return presence;
}

/* Public status contract for callers outside services_ex.c:
 * 1 = RUNNING, 0 = ABSENT, -1 = UNKNOWN (errno and scan_error preserved). */
int
dnsmasq_process_status(int *scan_error)
{
	enum process_presence presence;
	int status;

	presence = dnsmasq_process_presence(scan_error);
	status = dnsmasq_reload_notification_decision(presence);
	if (status < 0) {
		int saved_error = dnsmasq_reload_status_errno(
			scan_error ? *scan_error : 0, errno);
		errno = saved_error;
	}
	return status;
}

static int
dnsmasq_require_absent(const char *stage)
{
	int scan_error = 0;
	int status;
	enum process_presence presence;

	presence = dnsmasq_process_presence(&scan_error);
	status = dnsmasq_start_policy_preflight(presence);
	if (presence == PROCESS_PRESENCE_UNKNOWN) {
		int saved_error = scan_error ? scan_error : EIO;
		logmessage(LOGNAME,
			   "cannot verify DNSMasq process state %s; refusing start (scan_error=%d)",
			   stage, saved_error);
		return saved_error;
	}
	if (presence == PROCESS_PRESENCE_RUNNING) {
		logmessage(LOGNAME,
			   "refusing DNSMasq start %s while a previous instance is active",
			   stage);
	}
	return status;
}

static int
dnsmasq_confirm_started(int launch_status)
{
	int attempt;
	int scan_error = 0;
	enum process_presence presence = PROCESS_PRESENCE_ABSENT;

	if (launch_status != 0)
		return dnsmasq_start_policy_status(launch_status,
					   PROCESS_PRESENCE_ABSENT);

	/* dnsmasq daemonizes: eval() waits for its launcher, not the daemon child.
	 * Only a complete RUNNING inventory proves that the child is available. */
	for (attempt = 0; attempt < DNSMASQ_START_WAIT_ATTEMPTS; attempt++) {
		presence = dnsmasq_process_presence(&scan_error);
		if (presence == PROCESS_PRESENCE_RUNNING)
			return dnsmasq_start_policy_status(launch_status, presence);
		if (presence == PROCESS_PRESENCE_UNKNOWN &&
		    !process_presence_start_retryable_unknown(presence, scan_error)) {
			logmessage(LOGNAME,
				   "cannot verify DNSMasq startup postcondition (scan_error=%d)",
				   scan_error ? scan_error : EIO);
			break;
		}
		if (attempt + 1 < DNSMASQ_START_WAIT_ATTEMPTS) {
			int wait_status = service_start_wait_one_second("DNSMasq");
			if (wait_status != 0)
				return wait_status;
		}
	}

	if (presence == PROCESS_PRESENCE_UNKNOWN)
		return scan_error > 0 ? scan_error : EIO;
	return dnsmasq_start_policy_status(launch_status, presence);
}

static int
dnsmasq_read_boolean_option(const char *param_name, int *enabled)
{
	char *value = NULL;
	int api_result, saved_errno, status;

	if (!param_name || !param_name[0] || !enabled) {
		errno = EINVAL;
		return EINVAL;
	}

	/* Compare the checked-get cache value before making another NVRAM call. */
	errno = 0;
	api_result = nvram_get_checked(param_name, &value);
	saved_errno = errno;
	status = dnsmasq_nvram_option_status(api_result, saved_errno,
					     value, 0, enabled);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read DNSMasq option '%s'; preserving last-known-good configuration (errno=%d)",
			   param_name, status);
		errno = status;
	}
	return status;
}

static int
dnsmasq_read_integer_range_option(const char *param_name, int missing_value,
				  int minimum, int maximum, int *value)
{
	char *text = NULL;
	int api_result, saved_errno, status;

	if (!param_name || !param_name[0] || !value || minimum > maximum) {
		errno = EINVAL;
		return EINVAL;
	}
	errno = 0;
	api_result = nvram_get_checked(param_name, &text);
	saved_errno = errno;
	status = dnsmasq_nvram_integer_range_status(
		api_result, saved_errno, text, missing_value,
		minimum, maximum, value);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read or validate DNSMasq integer option '%s'; preserving last-known-good configuration (errno=%d)",
			   param_name, status);
		errno = status;
	}
	return status;
}

#if defined(APP_SMBD) || defined(APP_NMBD)
static int
dnsmasq_read_integer_boolean_option(const char *param_name, int *enabled)
{
	char *value = NULL;
	int api_result, saved_errno, status;

	if (!param_name || !param_name[0] || !enabled) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	api_result = nvram_get_checked(param_name, &value);
	saved_errno = errno;
	status = dnsmasq_nvram_integer_boolean_status(api_result, saved_errno,
						       value, 0, enabled);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read integer DNSMasq option '%s'; preserving last-known-good configuration (errno=%d)",
			   param_name, status);
		errno = status;
	}
	return status;
}
#endif

static int
dnsmasq_read_string_option(const char *param_name, const char *missing_value,
			   char *destination, size_t destination_size)
{
	char *value = NULL;
	int api_result, saved_errno, status;

	if (!param_name || !param_name[0] || !destination || destination_size == 0) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	api_result = nvram_get_checked(param_name, &value);
	saved_errno = errno;
	status = dnsmasq_nvram_string_status(api_result, saved_errno, value,
					     missing_value, destination,
					     destination_size);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read DNSMasq string option '%s'; preserving last-known-good configuration (errno=%d)",
			   param_name, status);
		errno = status;
	}
	return status;
}

static int
dnsmasq_read_invmatch_option(const char *param_name, const char *match_value,
			     int missing_matches, int *matches)
{
	char *value = NULL;
	int api_result, saved_errno, status;

	if (!param_name || !param_name[0] || !match_value || !matches ||
	    (missing_matches != 0 && missing_matches != 1)) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	api_result = nvram_get_checked(param_name, &value);
	saved_errno = errno;
	status = dnsmasq_nvram_invmatch_status(api_result, saved_errno,
					       value, match_value,
					       missing_matches, matches);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read DNSMasq inverse-match option '%s'; preserving last-known-good configuration (errno=%d)",
			   param_name, status);
		errno = status;
	}
	return status;
}

int
is_dhcpd_enabled_status(int is_ap_mode, int *enabled)
{
	int lan_dhcp_enabled = 0;
	int lan_proto_not_dhcp = 0;
	int status;

	if (!enabled) {
		errno = EINVAL;
		return EINVAL;
	}
	*enabled = 0;

	if (!is_ap_mode)
		return dnsmasq_read_boolean_option("dhcp_enable_x", enabled);

	status = dnsmasq_read_boolean_option("lan_dhcpd_x", &lan_dhcp_enabled);
	if (status != 0)
		return status;
	if (!lan_dhcp_enabled)
		return 0;

	/*
	 * Preserve nvram_invmatch() semantics: a missing lan_proto_x key is
	 * false, just like nvram_get() returning NULL in the original helper.
	 */
	status = dnsmasq_read_invmatch_option("lan_proto_x", "1", 0,
					      &lan_proto_not_dhcp);
	if (status != 0)
		return status;

	*enabled = lan_proto_not_dhcp;
	return 0;
}

/* Keep the original exported boolean entry point for ABI compatibility. */
int
is_dhcpd_enabled(int is_ap_mode)
{
	int enabled = 0;
	int status;

	status = is_dhcpd_enabled_status(is_ap_mode, &enabled);
	if (status != 0) {
		errno = status;
		return 0;
	}
	return enabled;
}

static int
prepare_dns_dhcpd(int is_ap_mode, int *service_enabled)
{
	FILE *fp;
	int i_verbose, i_dhcp_enable, is_dhcp_used, is_dns_used;
	int dhcp_lease = 0;
	int dhcp_filter_aaaa_enabled = 0, dhcp_all_servers_enabled = 0;
	int dhcp_strict_order_enabled = 0, dhcp_stop_dns_rebind_enabled = 0;
	int dhcp_proxy_dnssec_enabled = 0, option_status;
#if defined(APP_SMBD) || defined(APP_NMBD)
	int wins_enabled = 0;
#endif
	int saved_errno, validation_errno, pool_status, pool_rollback_failed;
	int resolv_create_status, resolv_status;
	char config_path[] = "/etc/dnsmasq.conf.XXXXXX";
	char dhcp_start[32], dhcp_end[32], old_dhcp_start[32], old_dhcp_end[32];
	char dns_all[64], dnsv6[40];
	char *ipaddr, *netmask, *gw, *dns1, *dns2, *dns3, *wins, *domain, *dns6, *dns61;
	struct dnsmasq_dhcp_config_nvram_snapshot dhcp_nvram_snapshot;
	struct nvram_transaction dhcp_nvram_transaction;
#if defined(USE_IPV6)
	int radv_enabled = 0, dhcp6_mode = 0, dhcp6_irt = 600;
	int dhcp6_status;
	struct dnsmasq_dhcp6_nvram_snapshot dhcp6_snapshot;
#endif
#if defined(APP_VLMCSD)
	int vlmcsd_mode = 0;
#endif
	const char *storage_dir = "/etc/storage/dnsmasq";

	if (!service_enabled) {
		errno = EINVAL;
		return EINVAL;
	}
	*service_enabled = 0;

	/*
	 * Read every optional resolver policy before touching generated hosts,
	 * resolver or dnsmasq configuration files. A failed NVRAM read must not
	 * silently publish a configuration with security options omitted.
	 */
	if (!is_ap_mode) {
		option_status = dnsmasq_read_boolean_option(
			"dhcp_filter_aaaa", &dhcp_filter_aaaa_enabled);
		if (option_status != 0)
			return option_status;
		option_status = dnsmasq_read_boolean_option(
			"dhcp_all_servers", &dhcp_all_servers_enabled);
		if (option_status != 0)
			return option_status;
		option_status = dnsmasq_read_boolean_option(
			"dhcp_strict_order", &dhcp_strict_order_enabled);
		if (option_status != 0)
			return option_status;
		option_status = dnsmasq_read_boolean_option(
			"dhcp_stop_dns_rebind", &dhcp_stop_dns_rebind_enabled);
		if (option_status != 0)
			return option_status;
		option_status = dnsmasq_read_boolean_option(
			"dhcp_proxy_dnssec", &dhcp_proxy_dnssec_enabled);
		if (option_status != 0)
			return option_status;
	}

	option_status = is_dhcpd_enabled_status(is_ap_mode, &i_dhcp_enable);
	if (option_status != 0)
		return option_status;
	if (i_dhcp_enable) {
		/* The DHCP UI permits lease durations from 120 to 604800 seconds.
		 * Validate the setting before touching any generated files. */
		option_status = dnsmasq_read_integer_range_option(
			"dhcp_lease", 0, 120, 604800, &dhcp_lease);
		if (option_status != 0)
			return option_status;

	}
	option_status = dnsmasq_read_integer_range_option(
		"dhcp_verbose", 0, 0, 3, &i_verbose);
	if (option_status != 0)
		return option_status;

#if defined(USE_IPV6)
	/* Check RA/DHCPv6 state and snapshot every DHCPv6 option before staging. */
	if (!is_ap_mode) {
		dhcp6_status = get_lan_radv_enabled_status(&radv_enabled);
		if (dhcp6_status != 0) {
			logmessage(LOGNAME,
				   "cannot determine LAN router-advertisement state; preserving last-known-good DNSMasq config (status=%d)",
				   dhcp6_status);
			errno = dhcp6_status;
			return dhcp6_status;
		}
		if (radv_enabled) {
			dhcp6_status = get_lan_dhcp6s_mode_status(&dhcp6_mode);
			/*
			 * RA-only mode also derives its preferred lifetime from the
			 * static/dynamic LAN address selector. Verify that selector before
			 * staging any files instead of turning a read error into 600.
			 */
			if (dhcp6_status == 0)
				dhcp6_status = get_lan_dhcp6s_irt_status(&dhcp6_irt);
			if (dhcp6_status == 0)
				dhcp6_status = dnsmasq_dhcp6_nvram_snapshot_read(
					&dhcp6_snapshot, dhcp6_mode,
					dnsmasq_static_host_nvram_begin,
					dnsmasq_static_host_nvram_get,
					dnsmasq_static_host_nvram_end,
					&dhcp_nvram_transaction);
			if (dhcp6_status != 0) {
				logmessage(LOGNAME,
					   "cannot read/validate DHCPv6 configuration snapshot; preserving last-known-good DNSMasq config (status=%d)",
					   dhcp6_status);
				errno = dhcp6_status;
				return dhcp6_status;
			}
		}
	}
#endif

	/* Snapshot every LAN/IPv4-DHCP string before generated files are touched. */
	option_status = dnsmasq_dhcp_config_nvram_snapshot_read(
		&dhcp_nvram_snapshot, i_dhcp_enable,
		dnsmasq_static_host_nvram_begin, dnsmasq_static_host_nvram_get,
		dnsmasq_static_host_nvram_end, &dhcp_nvram_transaction);
	if (option_status != 0) {
		logmessage(LOGNAME,
			   "cannot read DNSMasq LAN/DHCP configuration snapshot; preserving last-known-good files (errno=%d)",
			   option_status);
		errno = option_status;
		return option_status;
	}

	ipaddr = dhcp_nvram_snapshot.lan_ipaddr;
	netmask = dhcp_nvram_snapshot.lan_netmask;
	domain = dhcp_nvram_snapshot.lan_domain;
	wins = dhcp_nvram_snapshot.dhcp_wins;
#if defined(APP_SMBD) || defined(APP_NMBD)
	if (i_dhcp_enable && !is_valid_ipv4(wins)) {
		option_status = dnsmasq_read_integer_boolean_option("wins_enable",
								    &wins_enabled);
		if (option_status != 0)
			return option_status;
	}
#endif
#if defined(APP_VLMCSD)
	if (i_dhcp_enable) {
		option_status = dnsmasq_read_integer_range_option(
			"vlmcsd_enable", 0, INT_MIN, INT_MAX, &vlmcsd_mode);
		if (option_status != 0)
			return option_status;
	}
#endif

	/* This value is emitted as a raw dnsmasq directive in both router and
	 * AP mode. Reject control characters and option separators before any
	 * generated host/ARP file is changed. */
	if (!domain || (*domain && !dnsmasq_valid_server_domain(domain))) {
		logmessage(LOGNAME, "refusing invalid DNSMasq LAN domain");
		errno = EINVAL;
		return EINVAL;
	}

	/* Validate the DHCP pool before changing generated host/ARP files. */
	if (i_dhcp_enable) {
		snprintf(dhcp_start, sizeof(dhcp_start), "%s", dhcp_nvram_snapshot.dhcp_start);
		snprintf(dhcp_end, sizeof(dhcp_end), "%s", dhcp_nvram_snapshot.dhcp_end);
		snprintf(old_dhcp_start, sizeof(old_dhcp_start), "%s", dhcp_start);
		snprintf(old_dhcp_end, sizeof(old_dhcp_end), "%s", dhcp_end);
		pool_status = chk_valid_subnet_pool(ipaddr, dhcp_start, dhcp_end, netmask);
		if (pool_status < 0) {
			logmessage(LOGNAME, "refusing DNSMasq DHCP configuration with invalid LAN IPv4 subnet");
			errno = EINVAL;
			return EINVAL;
		}
		if (pool_status > 0) {
			pool_rollback_failed = 0;
			if (dnsmasq_dhcp_range_store_nvram_pair(old_dhcp_start, old_dhcp_end,
							 dhcp_start, dhcp_end, nvram_set,
							 &pool_rollback_failed) != 0) {
				saved_errno = errno ? errno : EIO;
					if (pool_rollback_failed)
						logmessage(LOGNAME, "DHCP pool NVRAM update failed and its rollback was incomplete (errno=%d)", saved_errno);
					else
						logmessage(LOGNAME, "cannot persist corrected DHCP pool; refusing DNSMasq preparation (errno=%d)", saved_errno);
					errno = saved_errno;
					return saved_errno;
			}
			logmessage(LOGNAME, "adjusted DHCP pool to exclude the router LAN address");
		}
	}

	/* Stage DHCP hosts and ARP inputs before allowing DNSMasq to start.
	 * A failed output keeps the previous daemon/configuration in service. */
	if (fill_static_ethers(ipaddr, netmask) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "cannot publish static DHCP host inputs; refusing DNSMasq preparation (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return saved_errno;
	}

	if (is_ap_mode) {
		/* start_lan() populates the temporary AP lease fields before DNSMasq
		 * startup. Re-publish here as a fail-closed preparation gate so an
		 * earlier best-effort hostname write cannot leave stale host data. */
		if (update_hosts_ap() != 0) {
			saved_errno = errno ? errno : EIO;
			logmessage(LOGNAME,
				   "cannot publish AP hostname files; refusing DNSMasq preparation (errno=%d)",
				   saved_errno);
			errno = saved_errno;
			return saved_errno;
		}
	} else {
		/* create /etc/hosts (run after fill_static_ethers!) */
		if (update_hosts_router(ipaddr) != 0) {
			saved_errno = errno ? errno : EIO;
			logmessage(LOGNAME,
				   "cannot publish router hostname files; refusing DNSMasq preparation (errno=%d)",
				   saved_errno);
			errno = saved_errno;
			return saved_errno;
		}
		
		/*
		 * DNSMasq is configured with resolv-file=DNS_RESOLV_CONF. Do not
		 * publish or launch a configuration whose resolver input could not
		 * be created; otherwise startup may appear successful while every
		 * forwarded lookup has no usable upstream snapshot.
		 */
		errno = 0;
		resolv_create_status = create_file(DNS_RESOLV_CONF);
		resolv_status = dnsmasq_resolv_file_error(resolv_create_status, errno);
		if (resolv_status != 0) {
			logmessage(LOGNAME,
				   "cannot prepare DNSMasq resolver file '%s'; refusing startup (errno=%d)",
				   DNS_RESOLV_CONF, resolv_status);
			errno = resolv_status;
			return resolv_status;
		}
	}

	/* Stage a complete configuration beside the live file.  A failed write,
	 * flush or close must not destroy the last-known-good dnsmasq.conf. */
	fp = dnsmasq_file_open(config_path);
	if (!fp) {
		saved_errno = errno ? errno : EIO;
		if (dnsmasq_file_discard(config_path) != 0)
			logmessage(LOGNAME, "cannot remove DNSMasq config stage '%s' after open failure (errno=%d)",
				   config_path, errno ? errno : EIO);
		logmessage(LOGNAME, "cannot stage DNSMasq configuration (errno=%d)", saved_errno);
		errno = saved_errno;
		return saved_errno;
	}

	fprintf(fp, "user=%s\n"
		    "resolv-file=%s\n"
		    "no-poll\n"
		    "bogus-priv\n"
		    "no-negcache\n"
		    "clear-on-reload\n"
		    "bind-dynamic\n"
		    "interface=%s\n",
		    SYS_USER_NOBODY,
		    DNS_RESOLV_CONF,
		    IFNAME_BR);

	if (!is_ap_mode) {
		/* listen DNS queries from clients of VPN server */
		fprintf(fp, "listen-address=%s\n", ipaddr);
	}
	if (!is_ap_mode && dhcp_filter_aaaa_enabled) {
		/* Don't include IPv6 addresses in DNS answers */
		fprintf(fp, "filter-AAAA\n");
	}
	if (!is_ap_mode && dhcp_all_servers_enabled) {
		/* DNS queries for all servers */
		fprintf(fp, "all-servers\n");
	}
	if (!is_ap_mode && dhcp_strict_order_enabled) {
		/* Name servers strictly in the order listed */
		fprintf(fp, "strict-order\n");
	}
	if (!is_ap_mode && dhcp_stop_dns_rebind_enabled) {
		/* Stop DNS rebinding and Allows upstream 127.0.0.0/8 responses */
		fprintf(fp, "rebind-localhost-ok\n" "stop-dns-rebind\n");
	}
	if (!is_ap_mode && dhcp_proxy_dnssec_enabled) {
		/* Proxy DNSSEC validation results from upstream nameservers */
		fprintf(fp, "proxy-dnssec\n");
	}
	if (!is_ap_mode) {
		is_dns_used = 1;
		fprintf(fp, "min-port=%d\n", 4096);
		fprintf(fp, "cache-size=%d\n", DNS_RELAY_CACHE_MAX);
		//remove it for overwrite // simonchen - 2023-2-16
		//fprintf(fp, "dns-forward-max=%d\n", DNS_RELAY_QUERIES_MAX);
		fprintf(fp, "addn-hosts=%s/hosts\n", storage_dir);
		fprintf(fp, "servers-file=%s\n", DNS_SERVERS_FILE);
		fprintf(fp, "dhcp-hostsfile=%s/dhcp.conf\n", storage_dir);
	} else {
		is_dns_used = 0;
		fprintf(fp, "cache-size=%d\n", 0);
		fprintf(fp, "port=%d\n", 0);
	}

	if (strlen(domain) > 0) {
		fprintf(fp, "domain=%s\n"
			    "expand-hosts\n", domain);
	}

	is_dhcp_used = 0;
	if (i_dhcp_enable) {
		fprintf(fp, "dhcp-range=set:%s,%s,%s,%s,%d\n",
			DHCPD_RANGE_DEF_TAG, dhcp_start, dhcp_end, netmask, dhcp_lease);
		
		/* GATEWAY */
		gw = dhcp_nvram_snapshot.dhcp_gateway;
		if (!is_valid_ipv4(gw))
			gw = (!is_ap_mode) ? ipaddr : NULL;
		if (gw)
			fprintf(fp, "dhcp-option=tag:%s,%d,%s\n", DHCPD_RANGE_DEF_TAG, 3, gw);
		
		/* DNS server */
		memset(dns_all, 0, sizeof(dns_all));
		dns1 = dhcp_nvram_snapshot.dhcp_dns1;
		dns2 = dhcp_nvram_snapshot.dhcp_dns2;
		dns3 = dhcp_nvram_snapshot.dhcp_dns3;
		
		if (is_valid_ipv4(dns1))
			strcat(dns_all, dns1);
		if (is_valid_ipv4(dns2) && (strcmp(dns2, dns1))) {
			if (strlen(dns_all) > 0)
				strcat(dns_all, ",");
			strcat(dns_all, dns2);
		}
		if (is_valid_ipv4(dns3) && (strcmp(dns3, dns1) && strcmp(dns3, dns2))) {
			if (strlen(dns_all) > 0)
				strcat(dns_all, ",");
			strcat(dns_all, dns3);
		}
		if (strlen(dns_all) == 0 && !is_ap_mode)
			strcat(dns_all, ipaddr);
		if (strlen(dns_all) > 0)
			fprintf(fp, "dhcp-option=tag:%s,%d,%s\n", DHCPD_RANGE_DEF_TAG, 6, dns_all);
		
		/* DOMAIN search */
		if (strlen(domain) > 0)
			fprintf(fp, "dhcp-option=tag:%s,%d,%s\n", DHCPD_RANGE_DEF_TAG, 15, domain);
		
		/* WINS */
		if (is_valid_ipv4(wins))
			fprintf(fp, "dhcp-option=tag:%s,%d,%s\n", DHCPD_RANGE_DEF_TAG, 44, wins);
#if defined(APP_SMBD) || defined(APP_NMBD)
		else if (wins_enabled)
			fprintf(fp, "dhcp-option=tag:%s,%d,%s\n", DHCPD_RANGE_DEF_TAG, 44, ipaddr);
#endif
#if defined(APP_VLMCSD)
		if (vlmcsd_mode == 1)	
			fprintf(fp, "srv-host=%s.%s,%s,%d\n", "_VLMCS", "_tcp", ipaddr, 1688);
#endif
		if (i_verbose == 0 || i_verbose == 2)
			fprintf(fp, "quiet-dhcp\n");
		
		is_dhcp_used |= DNSMASQ_DHCP_FEATURE_LEASES;
	}

#if defined (USE_IPV6)
	if (radv_enabled) {
		
		fprintf(fp, "enable-ra\n");
		if (i_verbose == 0 || i_verbose == 1)
			fprintf(fp, "quiet-ra\n");
		fprintf(fp, "ra-param=%s,%d,%d\n", IFNAME_BR, 30, 1800);
		
		is_dhcp_used |= DNSMASQ_DHCP_FEATURE_RA;
		
		if (dhcp6_mode == 0) {
			int i_pref_lifetime = dhcp6_irt;
			
			/* Router Advertisement only, disable Stateful, disable SLAAC */
			fprintf(fp, "dhcp-range=set:%s,::,constructor:%s%s,%d,%d\n",
				DHCPD_RANGE_DEF_TAG, IFNAME_BR, ",ra-only,ra-names", 64, i_pref_lifetime);
		} else {
			/* DHCPv6 information-refresh time was checked before config staging. */
			
			if (dhcp6_mode == 1) {
				fprintf(fp, "dhcp-range=set:%s,::,constructor:%s%s,%d,%d\n",
					DHCPD_RANGE_DEF_TAG, IFNAME_BR, ",ra-stateless,ra-names", 64, dhcp6_irt);
			} else {
				const char *range_mode = "";
				int i_sflt = dhcp6_snapshot.valid_lifetime;
				int i_sfps = dhcp6_snapshot.start_port;
				int i_sfpe = dhcp6_snapshot.end_port;
				
				if (i_sfpe < i_sfps)
					i_sfpe = i_sfps;
				
				if (dhcp6_mode > 2)
					range_mode = ",slaac,ra-names";
				
				/* Enable Stateful, Enable/Disable SLAAC */
				fprintf(fp, "dhcp-range=set:%s,::%x,::%x,constructor:%s%s,%d,%d\n",
					DHCPD_RANGE_DEF_TAG, i_sfps, i_sfpe, IFNAME_BR, range_mode, 64, i_sflt);
			}
			
			/* DNS server */
			memset(dnsv6, 0, sizeof(dnsv6));
			dns6 = dhcp6_snapshot.dns_server;
			if (is_valid_ipv6(dns6)) {
				strcpy(dnsv6, dns6);
				fprintf(fp, "dhcp-option=tag:%s,option6:%d,%s\n", DHCPD_RANGE_DEF_TAG, 23, dnsv6);
			} else {
				// strcpy(dnsv6, "[::]");
				fprintf(fp, "dhcp-option=tag:%s,option6:%d\n", DHCPD_RANGE_DEF_TAG, 23);
			}
			
			/* DOMAIN search */
			if (strlen(domain) > 0)
				fprintf(fp, "dhcp-option=tag:%s,option6:%d,%s\n", DHCPD_RANGE_DEF_TAG, 24, domain);
			
			/* Information Refresh Time */
			fprintf(fp, "dhcp-option=tag:%s,option6:%d,%d\n", DHCPD_RANGE_DEF_TAG, 32, dhcp6_irt);
			
			if (i_verbose == 0 || i_verbose == 1)
				fprintf(fp, "quiet-dhcp6\n");
			
			is_dhcp_used |= DNSMASQ_DHCP_FEATURE_LEASES;
		}
	}
#endif

	if (dnsmasq_lease_file_required(is_dhcp_used)) {
		/* Only validate/create the lease path when this configuration will
		 * actually make dnsmasq open it. DNS-only and RA-only modes do not. */
		if (dnsmasq_lease_file_ensure(DHCPD_LEASE_FILE) != 0) {
			saved_errno = errno ? errno : EIO;
			if (fclose(fp) != 0)
				logmessage(LOGNAME, "error closing DNSMasq staging file after lease-path rejection (errno=%d)", errno ? errno : EIO);
			if (dnsmasq_file_discard(config_path) != 0)
				logmessage(LOGNAME, "cannot remove rejected DNSMasq config stage '%s' (errno=%d)",
					   config_path, errno ? errno : EIO);
			logmessage(LOGNAME, "refusing DNSMasq lease configuration with unsafe lease file (errno=%d)", saved_errno);
			errno = saved_errno;
			return saved_errno;
		}
		fprintf(fp, "dhcp-hostsfile=%s\n", DHCPD_HOSTS_DIR);
		fprintf(fp, "dhcp-leasefile=%s\n", DHCPD_LEASE_FILE);
		fprintf(fp, "dhcp-authoritative\n");
	}

#if (BOARD_NUM_USB_PORTS > 0)
	fprintf(fp, "tftp-no-fail\n");
#endif

	fprintf(fp, "conf-file=%s/dnsmasq.conf\n", storage_dir);

	/* Validate the DNS upstream snapshot before publishing its matching main
	 * configuration.  Fatal preparation failures leave the active daemon and
	 * its last-known-good main configuration untouched. */
	if (is_dns_used && fill_dnsmasq_servers() != 0) {
		saved_errno = errno ? errno : EIO;
		if (dnsmasq_file_is_safe_regular(DNS_SERVERS_FILE) != 0) {
			validation_errno = errno ? errno : EPERM;
			if (fclose(fp) != 0)
				logmessage(LOGNAME, "error closing rejected DNSMasq staging file (errno=%d)", errno ? errno : EIO);
			if (dnsmasq_file_discard(config_path) != 0)
				logmessage(LOGNAME, "cannot remove rejected DNSMasq config stage '%s' (errno=%d)",
					   config_path, errno ? errno : EIO);
			logmessage(LOGNAME, "refusing DNSMasq start with unsafe DNS server snapshot (errno=%d)", validation_errno);
			return validation_errno;
		}
		logmessage(LOGNAME, "DNS server snapshot refresh failed; retaining last-known-good file (errno=%d)", saved_errno);
	}

	if (dnsmasq_file_publish(fp, config_path, "/etc/dnsmasq.conf", 0644) != 0) {
		saved_errno = errno ? errno : EIO;
		if (dnsmasq_file_discard(config_path) != 0)
			logmessage(LOGNAME, "cannot remove failed DNSMasq config stage '%s' after publish failure (errno=%d)",
				   config_path, errno ? errno : EIO);
		logmessage(LOGNAME, "cannot publish DNSMasq configuration (errno=%d)", saved_errno);
		errno = saved_errno;
		return saved_errno;
	}

	*service_enabled = (is_dns_used || is_dhcp_used);
	return 0;
}

/*
 * The *_locked entry points are for callers already holding the DNSMasq
 * lifecycle lock (currently full_restart_lan). Public RC APIs acquire the
 * cross-process lock before process checks, config publication, stop, launch
 * or cache reload.
 */
static int
dnsmasq_lifecycle_lock_finish(int lock_fd, int operation_status, const char *operation)
{
	int lock_errno;
	int operation_errno = operation_status != 0 ?
		dnsmasq_primary_error_errno(operation_status, errno) : 0;

	if (dnsmasq_lifecycle_lock_release(lock_fd) == 0) {
		errno = operation_errno;
		return operation_status;
	}
	lock_errno = errno ? errno : EIO;
	logmessage(LOGNAME, "cannot release DNSMasq lifecycle lock after %s (errno=%d)",
		   operation, lock_errno);
	if (operation_status != 0) {
		errno = operation_errno;
		return operation_status;
	}
	errno = lock_errno;
	return lock_errno;
}


#define DNSMASQ_GENERATED_OUTPUT_COUNT 5

struct dnsmasq_generated_files_snapshot {
	char destinations[DNSMASQ_GENERATED_OUTPUT_COUNT][256];
	char backups[DNSMASQ_GENERATED_OUTPUT_COUNT][320];
	unsigned char restore_states[DNSMASQ_GENERATED_OUTPUT_COUNT];
	int active;
};

static int
dnsmasq_generated_files_snapshot_begin(
	struct dnsmasq_generated_files_snapshot *snapshot)
{
	const char *destinations[DNSMASQ_GENERATED_OUTPUT_COUNT];
	char *backups[DNSMASQ_GENERATED_OUTPUT_COUNT];
	int length;

	if (!snapshot) {
		errno = EINVAL;
		return EINVAL;
	}
	memset(snapshot, 0, sizeof(*snapshot));
	length = snprintf(snapshot->destinations[0],
			  sizeof(snapshot->destinations[0]),
			  "%s/dhcp-hosts.rc", DHCPD_HOSTS_DIR);
	if (length < 0 || length >= (int)sizeof(snapshot->destinations[0])) {
		errno = ENAMETOOLONG;
		return ENAMETOOLONG;
	}
	strcpy(snapshot->destinations[1], "/etc/ethers");
	strcpy(snapshot->destinations[2], "/tmp/hosts.static");
	strcpy(snapshot->destinations[3], "/etc/dnsmasq.conf");
	strcpy(snapshot->destinations[4], DNS_SERVERS_FILE);

	length = snprintf(snapshot->backups[0], sizeof(snapshot->backups[0]),
			  "%s.lifecycle.rollback.XXXXXX",
			  snapshot->destinations[0]);
	if (length < 0 || length >= (int)sizeof(snapshot->backups[0])) {
		errno = ENAMETOOLONG;
		return ENAMETOOLONG;
	}
	length = snprintf(snapshot->backups[1], sizeof(snapshot->backups[1]),
			  "%s.lifecycle.rollback.XXXXXX",
			  snapshot->destinations[1]);
	if (length < 0 || length >= (int)sizeof(snapshot->backups[1])) {
		errno = ENAMETOOLONG;
		return ENAMETOOLONG;
	}
	length = snprintf(snapshot->backups[2], sizeof(snapshot->backups[2]),
			  "%s.lifecycle.rollback.XXXXXX",
			  snapshot->destinations[2]);
	if (length < 0 || length >= (int)sizeof(snapshot->backups[2])) {
		errno = ENAMETOOLONG;
		return ENAMETOOLONG;
	}
	length = snprintf(snapshot->backups[3], sizeof(snapshot->backups[3]),
			  "%s.lifecycle.rollback.XXXXXX",
			  snapshot->destinations[3]);
	if (length < 0 || length >= (int)sizeof(snapshot->backups[3])) {
		errno = ENAMETOOLONG;
		return ENAMETOOLONG;
	}
	length = snprintf(snapshot->backups[4], sizeof(snapshot->backups[4]),
			  "%s.lifecycle.rollback.XXXXXX",
			  snapshot->destinations[4]);
	if (length < 0 || length >= (int)sizeof(snapshot->backups[4])) {
		errno = ENAMETOOLONG;
		return ENAMETOOLONG;
	}

	destinations[0] = snapshot->destinations[0];
	destinations[1] = snapshot->destinations[1];
	destinations[2] = snapshot->destinations[2];
	destinations[3] = snapshot->destinations[3];
	destinations[4] = snapshot->destinations[4];
	backups[0] = snapshot->backups[0];
	backups[1] = snapshot->backups[1];
	backups[2] = snapshot->backups[2];
	backups[3] = snapshot->backups[3];
	backups[4] = snapshot->backups[4];
	if (dnsmasq_file_snapshot_set_create(destinations, backups,
					     snapshot->restore_states,
					     DNSMASQ_GENERATED_OUTPUT_COUNT) != 0) {
		int saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "cannot snapshot generated DNSMasq outputs before preparation (errno=%d)",
			   saved_errno);
		if (dnsmasq_file_snapshot_set_discard_retry(
				destinations, backups,
				DNSMASQ_GENERATED_OUTPUT_COUNT) != 0) {
			logmessage(LOGNAME,
				   "DNSMasq generated-output snapshot cleanup failed; retained paths: '%s', '%s', '%s', '%s', '%s'",
				   snapshot->backups[0], snapshot->backups[1],
				   snapshot->backups[2], snapshot->backups[3],
				   snapshot->backups[4]);
		}
		errno = saved_errno;
		return saved_errno;
	}

	snapshot->active = 1;
	return 0;
}

static int
dnsmasq_generated_files_snapshot_restore(
	struct dnsmasq_generated_files_snapshot *snapshot)
{
	const char *destinations[DNSMASQ_GENERATED_OUTPUT_COUNT];
	char *backups[DNSMASQ_GENERATED_OUTPUT_COUNT];
	int status, restore_errno = 0;

	if (!snapshot || !snapshot->active)
		return 0;
	destinations[0] = snapshot->destinations[0];
	destinations[1] = snapshot->destinations[1];
	destinations[2] = snapshot->destinations[2];
	destinations[3] = snapshot->destinations[3];
	destinations[4] = snapshot->destinations[4];
	backups[0] = snapshot->backups[0];
	backups[1] = snapshot->backups[1];
	backups[2] = snapshot->backups[2];
	backups[3] = snapshot->backups[3];
	backups[4] = snapshot->backups[4];
	status = dnsmasq_file_snapshot_set_restore_retry(
		destinations, backups, snapshot->restore_states,
		DNSMASQ_GENERATED_OUTPUT_COUNT);
	if (status == 0) {
		snapshot->active = 0;
	} else {
		restore_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "DNSMasq preparation rollback could not restore every generated output; rollback links retained (errno=%d)",
			   restore_errno);
		logmessage(LOGNAME, "DNSMasq generated-output rollback paths: '%s', '%s', '%s', '%s', '%s'",
			   snapshot->backups[0], snapshot->backups[1],
			   snapshot->backups[2], snapshot->backups[3],
			   snapshot->backups[4]);
		errno = restore_errno;
	}
	return status == 0 ? 0 : restore_errno;
}

static int
dnsmasq_generated_files_snapshot_restore_preserving_primary(
	struct dnsmasq_generated_files_snapshot *snapshot,
	int primary_status, const char *operation)
{
	int primary_errno = dnsmasq_primary_error_errno(primary_status, errno);
	int rollback_status;

	rollback_status = dnsmasq_generated_files_snapshot_restore(snapshot);
	if (rollback_status != 0)
		logmessage(LOGNAME,
			   "DNSMasq %s failed and generated-file rollback was incomplete (primary=%d rollback=%d)",
			   operation, primary_status, rollback_status);
	errno = primary_errno;
	return primary_status;
}

static void
dnsmasq_generated_files_snapshot_commit(
	struct dnsmasq_generated_files_snapshot *snapshot)
{
	const char *destinations[DNSMASQ_GENERATED_OUTPUT_COUNT];
	char *backups[DNSMASQ_GENERATED_OUTPUT_COUNT];

	if (!snapshot || !snapshot->active)
		return;
	destinations[0] = snapshot->destinations[0];
	destinations[1] = snapshot->destinations[1];
	destinations[2] = snapshot->destinations[2];
	destinations[3] = snapshot->destinations[3];
	destinations[4] = snapshot->destinations[4];
	backups[0] = snapshot->backups[0];
	backups[1] = snapshot->backups[1];
	backups[2] = snapshot->backups[2];
	backups[3] = snapshot->backups[3];
	backups[4] = snapshot->backups[4];
	if (dnsmasq_file_snapshot_set_discard_retry(
		destinations, backups, DNSMASQ_GENERATED_OUTPUT_COUNT) != 0) {
		logmessage(LOGNAME,
			   "DNSMasq committed generated outputs but could not discard every rollback link (errno=%d)",
			   errno ? errno : EIO);
		logmessage(LOGNAME, "remaining DNSMasq generated-output rollback paths: '%s', '%s', '%s', '%s', '%s'",
			   snapshot->backups[0], snapshot->backups[1],
			   snapshot->backups[2], snapshot->backups[3],
			   snapshot->backups[4]);
	}
	snapshot->active = 0;
}

/*
 * Restore previous generated files and kernel ownership after a failed
 * generated DNSMasq state. Try all recovery steps and report the first error.
 */
static int
dnsmasq_generated_state_restore_previous(
	struct dnsmasq_generated_files_snapshot *files,
	const struct dnsmasq_static_arp_snapshot *previous,
	const struct dnsmasq_static_arp_snapshot *current)
{
	int result = 0;
	int file_status, clear_status = 0, arp_status;

	file_status = dnsmasq_generated_files_snapshot_restore(files);
	if (file_status != 0) {
		result = file_status;
		logmessage(LOGNAME, "cannot restore previous generated DNSMasq files (status=%d)", file_status);
	}
	if (current) {
		clear_status = arpbind_clear(current);
		if (clear_status != 0) {
			if (!result)
				result = clear_status;
			logmessage(LOGNAME, "cannot remove partially applied new static ARP ownership (status=%d)", clear_status);
		}
	}
	arp_status = arpbind_restore_ethers_snapshot(previous);
	if (arp_status != 0) {
		if (!result)
			result = arp_status;
		logmessage(LOGNAME, "cannot fully restore previous static ARP ownership (status=%d)", arp_status);
	}
	if (result != 0)
		errno = result;
	return result;
}

static int
dnsmasq_restore_previous_daemon_if_stopped(
	int was_running, enum process_presence final_presence)
{
	int launch_status, start_status, launch_errno;

	if (!was_running || final_presence != PROCESS_PRESENCE_ABSENT)
		return 0;
	errno = 0;
	launch_status = eval("/usr/sbin/dnsmasq");
	launch_errno = errno;
	if (launch_status != 0) {
		start_status = rc_service_eval_failure_errno(launch_status, launch_errno);
		errno = start_status;
	} else {
		start_status = dnsmasq_confirm_started(launch_status);
	}
	if (start_status != 0) {
		logmessage(LOGNAME,
			   "could not restore previous DNSMasq daemon after generated-state rollback (launch=%d status=%d)",
			   launch_status, start_status);
		errno = start_status;
	} else {
		errno = 0;
	}
	return start_status;
}

static int dnsmasq_rollback_failed_start(
	int start_status, int start_errno, int was_running, const char *operation,
	struct dnsmasq_generated_files_snapshot *files,
	const struct dnsmasq_static_arp_snapshot *previous,
	const struct dnsmasq_static_arp_snapshot *current);

int
start_dns_dhcpd_locked(int is_ap_mode)
{
	int service_enabled = 0;
	int status, arp_status, rollback_status, launch_status, launch_errno, start_errno, lan_status;
	struct dnsmasq_static_arp_snapshot previous_ethers, current_ethers;
	struct dnsmasq_generated_files_snapshot static_hosts_snapshot;

	status = dnsmasq_require_absent("before configuration preparation");
	if (status != 0)
		return status;
	arp_status = arpbind_ethers_snapshot_read(&previous_ethers);
	if (arp_status != 0) {
		logmessage(LOGNAME, "cannot snapshot previous DNSMasq static ARP ownership (status=%d)", arp_status);
		return arp_status;
	}
	status = dnsmasq_generated_files_snapshot_begin(&static_hosts_snapshot);
	if (status != 0)
		return status;
	status = prepare_dns_dhcpd(is_ap_mode, &service_enabled);
	if (status != 0)
		return dnsmasq_generated_files_snapshot_restore_preserving_primary(
			&static_hosts_snapshot, status, "start preparation");
	if (!service_enabled) {
		arp_status = arpbind_clear(&previous_ethers);
		if (arp_status != 0) {
			rollback_status = dnsmasq_generated_state_restore_previous(&static_hosts_snapshot, &previous_ethers, NULL);
			if (rollback_status != 0)
				logmessage(LOGNAME, "disabled DNSMasq start rollback incomplete (primary=%d rollback=%d)", arp_status, rollback_status);
			errno = arp_status;
			return arp_status;
		}
		dnsmasq_generated_files_snapshot_commit(&static_hosts_snapshot);
		return 0;
	}

	lan_status = rc_lan_interface_failure_status(lan_interface_readiness_status(), 0);
	if (lan_status != 0) {
		logmessage(LOGNAME,
			   "DNSMasq start refused because LAN bridge interface readiness is not confirmed (status=%d)",
			   lan_status);
		return dnsmasq_generated_files_snapshot_restore_preserving_primary(
			&static_hosts_snapshot, lan_status, "LAN interface readiness preflight");
	}

	status = dnsmasq_require_absent("after configuration preparation");
	if (status != 0)
		return dnsmasq_generated_files_snapshot_restore_preserving_primary(
			&static_hosts_snapshot, status, "start process preflight");
	arp_status = arpbind_ethers_snapshot_read(&current_ethers);
	if (arp_status != 0)
		return dnsmasq_generated_files_snapshot_restore_preserving_primary(
			&static_hosts_snapshot, arp_status, "start ARP snapshot");
	arp_status = arpbind_clear(&previous_ethers);
	if (arp_status != 0) {
		logmessage(LOGNAME, "cannot clear stale static ARP bindings before DNSMasq start (status=%d)", arp_status);
		rollback_status = dnsmasq_generated_state_restore_previous(&static_hosts_snapshot, &previous_ethers, NULL);
		if (rollback_status != 0)
			logmessage(LOGNAME, "DNSMasq start ARP-clear rollback incomplete (primary=%d rollback=%d)", arp_status, rollback_status);
		errno = arp_status;
		return arp_status;
	}
	arp_status = arpbind_apply_ethers_snapshot(&current_ethers);
	if (arp_status != 0) {
		logmessage(LOGNAME, "DNSMasq start static ARP application failed (status=%d)", arp_status);
		rollback_status = dnsmasq_generated_state_restore_previous(&static_hosts_snapshot, &previous_ethers, &current_ethers);
		if (rollback_status != 0)
			logmessage(LOGNAME, "DNSMasq start static ARP rollback incomplete (primary=%d rollback=%d)", arp_status, rollback_status);
		errno = arp_status;
		return arp_status;
	}
	errno = 0;
	launch_status = eval("/usr/sbin/dnsmasq");
	launch_errno = errno;
	status = dnsmasq_confirm_started(launch_status);
	if (status != 0) {
		start_errno = launch_status != 0 ?
			rc_service_eval_failure_errno(launch_status, launch_errno) :
			rc_service_start_failure_errno(status, errno);
		if (launch_status != 0)
			status = start_errno;
		if (launch_status != 0)
			logmessage(LOGNAME, "cannot launch DNSMasq after configuration publication (status=%d)", launch_status);
		else
			logmessage(LOGNAME, "DNSMasq launch returned success but no running process appeared within %d seconds",
				   DNSMASQ_START_WAIT_ATTEMPTS - 1);
		status = dnsmasq_rollback_failed_start(
			status, start_errno, 0, "start", &static_hosts_snapshot,
			&previous_ethers, &current_ethers);
		return status;
	}
	dnsmasq_generated_files_snapshot_commit(&static_hosts_snapshot);
	return 0;
}

int
start_dns_dhcpd(int is_ap_mode)
{
	int lock_fd, status, lock_errno;
	lock_fd = dnsmasq_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		lock_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot acquire DNSMasq lifecycle lock; refusing start (errno=%d)", lock_errno);
		errno = lock_errno;
		return lock_errno;
	}
	status = start_dns_dhcpd_locked(is_ap_mode);
	return dnsmasq_lifecycle_lock_finish(lock_fd, status, "start");
}

static int
stop_dns_dhcpd_locked_with_snapshot(
	const struct dnsmasq_static_arp_snapshot *previous_ethers,
	int snapshot_status, int restore_arp_on_cleanup_failure)
{
	char* svcs[] = { "dnsmasq", NULL };
	int status, stop_status, stop_errno;
	int arp_status = 0, arp_errno = 0, operation_errno;
	int arp_restore_status = 0, arp_restore_errno = 0;

	/* kill_services() can return a negative lifecycle result with errno. */
	errno = 0;
	stop_status = kill_services(svcs, 3, 1);
	stop_errno = errno;
	status = stop_status;
	if (dnsmasq_stop_policy_should_clear_arp(status)) {
		if (snapshot_status) {
			arp_status = snapshot_status;
		} else {
			errno = 0;
			arp_status = arpbind_clear(previous_ethers);
			arp_errno = errno;
		}
		if (arp_status != 0) {
			logmessage(LOGNAME,
				   "DNSMasq stopped but owned static ARP cleanup was incomplete (errno=%d)",
				   arp_status);
			/*
			 * A direct stop has no higher-level generated-state rollback.
			 * If cleanup partially removed the saved set, restore it so a
			 * failed stop cannot leave a partially dismantled ARP generation.
			 * Restart and failed-start callers perform their own broader
			 * rollback and explicitly disable this local compensation.
			 */
			if (restore_arp_on_cleanup_failure &&
			    dnsmasq_stop_policy_should_restore_arp(
				    stop_status, snapshot_status, arp_status)) {
				errno = 0;
				arp_restore_status =
					arpbind_restore_ethers_snapshot(previous_ethers);
				if (arp_restore_status != 0) {
					arp_restore_errno = dnsmasq_primary_error_errno(
						arp_restore_status, errno);
					logmessage(LOGNAME,
						   "DNSMasq stop could not restore the previous static ARP set after partial cleanup (status=%d errno=%d)",
						   arp_restore_status, arp_restore_errno);
				}
			}
		}
		status = dnsmasq_stop_policy_cleanup_status(status, arp_status);
	} else {
		logmessage(LOGNAME, "DNSMasq did not stop cleanly; retaining static ARP bindings");
	}
	operation_errno = dnsmasq_stop_result_errno(
		stop_status, stop_errno, arp_status, arp_errno);
	if (status != 0)
		errno = operation_errno;
	else
		errno = 0;
	return status;
}

static int
stop_dns_dhcpd_locked_internal(int restore_arp_on_cleanup_failure)
{
	struct dnsmasq_static_arp_snapshot previous_ethers;
	int snapshot_status;

	/* Capture ownership before stopping; a failed read must never widen cleanup. */
	snapshot_status = arpbind_ethers_snapshot_read(&previous_ethers);
	if (snapshot_status != 0)
		logmessage(LOGNAME,
			   "cannot read DNSMasq-owned /etc/ethers snapshot; preserving permanent ARP entries (errno=%d)",
			   snapshot_status);
	return stop_dns_dhcpd_locked_with_snapshot(
		snapshot_status == 0 ? &previous_ethers : NULL, snapshot_status,
		restore_arp_on_cleanup_failure);
}

int
stop_dns_dhcpd_locked(void)
{
	return stop_dns_dhcpd_locked_internal(1);
}

static int
dnsmasq_rollback_stop(void *context)
{
	(void)context;
	return stop_dns_dhcpd_locked_internal(0);
}

static enum process_presence
dnsmasq_rollback_scan(void *context, int *scan_error)
{
	(void)context;
	return dnsmasq_process_presence(scan_error);
}

static int
dnsmasq_rollback_wait(void *context, unsigned int seconds)
{
	int wait_errno;

	(void)context;
	if (service_wait_seconds(seconds) == 0)
		return 0;
	wait_errno = errno > 0 ? errno : EIO;
	logmessage(LOGNAME,
		   "DNSMasq failed-start rollback grace wait failed (errno=%d)",
		   wait_errno);
	errno = wait_errno;
	return -1;
}

static int
dnsmasq_rollback_failed_start(
	int start_status, int start_errno, int was_running, const char *operation,
	struct dnsmasq_generated_files_snapshot *files,
	const struct dnsmasq_static_arp_snapshot *previous,
	const struct dnsmasq_static_arp_snapshot *current)
{
	int stop_status = 0, snapshot_status, restore_daemon_status;
	int scan_error = 0;
	enum process_presence presence = PROCESS_PRESENCE_UNKNOWN;

	(void)detached_daemon_start_rollback_with_grace_ops(
		start_status, start_errno, dnsmasq_rollback_stop,
		dnsmasq_rollback_scan, dnsmasq_rollback_wait, NULL, 1U, 3U,
		&stop_status, &presence, &scan_error);
	if (dnsmasq_failed_start_may_leave_daemon(presence)) {
		/*
		 * Do not replace config or ARP state while a daemon may still be
		 * using the failed generation. Retain private rollback links and
		 * log their paths for manual recovery instead of discarding them.
		 */
		logmessage(LOGNAME,
			   "DNSMasq may remain active after failed %s (start_status=%d, rollback_status=%d, state=%d, scan_error=%d); preserving current generated files and ARP state",
			   operation, start_status, stop_status, presence,
			   scan_error);
		if (files && files->active)
			logmessage(LOGNAME,
				   "DNSMasq failed-start rollback links retained: '%s', '%s', '%s', '%s', '%s'",
				   files->backups[0], files->backups[1],
				   files->backups[2], files->backups[3],
				   files->backups[4]);
	} else {
		/*
		 * Only a complete ABSENT snapshot proves the new daemon is gone.
		 * Restore generated files and the exact pre-start kernel ARP set
		 * only after that postcondition, for both start and restart.
		 */
		snapshot_status = dnsmasq_generated_state_restore_previous(
			files, previous, current);
		if (snapshot_status != 0)
			logmessage(LOGNAME,
				   "DNSMasq failed-start rollback could not fully restore previous generated DNSMasq/ARP state (status=%d)",
				   snapshot_status);
		else {
			/*
			 * A nonzero stop command is diagnostic once the complete inventory
			 * proves absence and the previous generated files/ARP state are
			 * restored. Do not leave a previously running resolver offline
			 * solely because its cleanup command reported a compensated error.
			 */
			if (stop_status != 0)
				logmessage(LOGNAME,
					   "DNSMasq is absent and previous generated DNSMasq/ARP state restored after failed %s; stop reported status=%d",
					   operation, stop_status);
			if (dnsmasq_failed_start_should_restore_previous_daemon(
				 was_running, presence, snapshot_status)) {
				/*
				 * Restore the old generated files and ARP ownership before starting
				 * the daemon that served the previous known-good generation.
				 */
				restore_daemon_status = dnsmasq_restore_previous_daemon_if_stopped(
					was_running, presence);
				if (restore_daemon_status != 0)
					logmessage(LOGNAME,
						   "DNSMasq previous daemon could not be restored after failed %s (status=%d)",
						   operation, restore_daemon_status);
			}
		}
	}
	/* Keep stop/rollback diagnostics from replacing the startup failure. */
	errno = start_errno;
	return start_status;
}

int
stop_dns_dhcpd(void)
{
	int lock_fd, status, lock_errno;
	lock_fd = dnsmasq_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		lock_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot acquire DNSMasq lifecycle lock; refusing stop (errno=%d)", lock_errno);
		errno = lock_errno;
		return lock_errno;
	}
	status = stop_dns_dhcpd_locked();
	return dnsmasq_lifecycle_lock_finish(lock_fd, status, "stop");
}

static int
restart_dhcpd_locked(void)
{
	int was_running, service_enabled = 0;
	int is_ap_mode, ap_mode_status, prepare_status;
	int stop_status, stop_errno, stop_postcondition, arp_status;
	int rollback_status, restore_daemon_status;
	int scan_error = 0, launch_status, launch_errno, start_status, start_errno;
	struct dnsmasq_static_arp_snapshot previous_ethers, current_ethers;
	struct dnsmasq_generated_files_snapshot static_hosts_snapshot;
	enum process_presence initial_presence, final_presence;
	enum dnsmasq_restart_action action;

	initial_presence = dnsmasq_process_presence(&scan_error);
	if (initial_presence == PROCESS_PRESENCE_UNKNOWN) {
		int saved_error = scan_error ? scan_error : EIO;
		logmessage(LOGNAME, "cannot verify DNSMasq state before restart preparation (scan_error=%d)", saved_error);
		return saved_error;
	}
	was_running = (initial_presence == PROCESS_PRESENCE_RUNNING);
	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	if (ap_mode_status != 0) {
		logmessage(LOGNAME, "DNSMasq restart aborted because AP/router mode cannot be verified (status=%d)", ap_mode_status);
		return ap_mode_status;
	}
	arp_status = arpbind_ethers_snapshot_read(&previous_ethers);
	if (arp_status != 0) {
		logmessage(LOGNAME, "DNSMasq restart cannot snapshot previous static ARP ownership (status=%d)", arp_status);
		return arp_status;
	}
	arp_status = dnsmasq_generated_files_snapshot_begin(&static_hosts_snapshot);
	if (arp_status != 0)
		return arp_status;
	prepare_status = prepare_dns_dhcpd(is_ap_mode, &service_enabled);
	action = dnsmasq_restart_policy_action(was_running, prepare_status, service_enabled);
	if (action == DNSMASQ_RESTART_KEEP_RUNNING) {
		logmessage(LOGNAME, "DNSMasq refresh preparation failed (status=%d); keeping the running daemon", prepare_status);
		return dnsmasq_generated_files_snapshot_restore_preserving_primary(
			&static_hosts_snapshot, prepare_status, "refresh preparation");
	}
	if (action == DNSMASQ_RESTART_ABORT)
		return dnsmasq_generated_files_snapshot_restore_preserving_primary(
			&static_hosts_snapshot, prepare_status, "restart preparation");
	if (action != DNSMASQ_RESTART_STOP_ONLY) {
		arp_status = arpbind_ethers_snapshot_read(&current_ethers);
		if (arp_status != 0)
			return dnsmasq_generated_files_snapshot_restore_preserving_primary(
				&static_hosts_snapshot, arp_status, "restart ARP snapshot");
	}

	stop_status = stop_dns_dhcpd_locked_with_snapshot(&previous_ethers, 0, 0);
	stop_errno = stop_status != 0 ?
		dnsmasq_primary_error_errno(stop_status, errno) : 0;
	final_presence = dnsmasq_process_presence(&scan_error);
	stop_postcondition = dnsmasq_restart_policy_stop_status(stop_status, final_presence);
	if (stop_postcondition != 0) {
		if (final_presence == PROCESS_PRESENCE_UNKNOWN && scan_error != 0)
			stop_postcondition = scan_error;
		else if (stop_status != 0)
			stop_postcondition = dnsmasq_primary_error_errno(
				stop_status, stop_errno);
		logmessage(LOGNAME,
			   "DNSMasq stop incomplete (stop_status=%d, presence=%d, scan_error=%d); refusing duplicate launch",
			   stop_status, final_presence, scan_error);
		/*
		 * current_ethers is only a file snapshot at this point. Its kernel
		 * entries have not been applied yet, so clearing them here could
		 * delete a matching ARP entry owned by another subsystem.
		 */
		rollback_status = dnsmasq_generated_state_restore_previous(
			&static_hosts_snapshot, &previous_ethers, NULL);
		if (rollback_status == 0 && was_running && final_presence == PROCESS_PRESENCE_ABSENT) {
			restore_daemon_status = dnsmasq_restore_previous_daemon_if_stopped(was_running, final_presence);
			if (restore_daemon_status != 0)
				logmessage(LOGNAME, "DNSMasq stop rollback restored generated files/ARP but relaunch failed (status=%d)", restore_daemon_status);
		} else if (rollback_status != 0) {
			logmessage(LOGNAME, "DNSMasq stop rollback incomplete (primary=%d rollback=%d)", stop_postcondition, rollback_status);
		}
		errno = stop_postcondition;
		return stop_postcondition;
	}
	if (action == DNSMASQ_RESTART_STOP_ONLY) {
		dnsmasq_generated_files_snapshot_commit(&static_hosts_snapshot);
		return 0;
	}

	arp_status = arpbind_apply_ethers_snapshot(&current_ethers);
	if (arp_status != 0) {
		logmessage(LOGNAME, "DNSMasq restart static ARP application failed (status=%d)", arp_status);
		rollback_status = dnsmasq_generated_state_restore_previous(&static_hosts_snapshot, &previous_ethers, &current_ethers);
		if (rollback_status == 0 && was_running) {
			restore_daemon_status = dnsmasq_restore_previous_daemon_if_stopped(was_running, final_presence);
			if (restore_daemon_status != 0)
				logmessage(LOGNAME, "DNSMasq ARP rollback restored files/ownership but relaunch failed (status=%d)", restore_daemon_status);
		} else if (rollback_status != 0) {
			logmessage(LOGNAME, "DNSMasq ARP restart rollback incomplete (primary=%d rollback=%d)", arp_status, rollback_status);
		}
		errno = arp_status;
		return arp_status;
	}
	errno = 0;
	launch_status = eval("/usr/sbin/dnsmasq");
	launch_errno = errno;
	start_status = dnsmasq_confirm_started(launch_status);
	if (start_status != 0) {
		start_errno = launch_status != 0 ?
			rc_service_eval_failure_errno(launch_status, launch_errno) :
			rc_service_start_failure_errno(start_status, errno);
		if (launch_status != 0)
			start_status = start_errno;
		if (launch_status != 0)
			logmessage(LOGNAME, "DNSMasq restart launch failed (status=%d); no unvalidated fallback attempted", launch_status);
		else
			logmessage(LOGNAME, "DNSMasq restart returned success but no running process appeared within %d seconds",
				   DNSMASQ_START_WAIT_ATTEMPTS - 1);
		start_status = dnsmasq_rollback_failed_start(
			start_status, start_errno, was_running, "restart", &static_hosts_snapshot,
			&previous_ethers, &current_ethers);
		return start_status;
	}
	dnsmasq_generated_files_snapshot_commit(&static_hosts_snapshot);
	return 0;
}

int
restart_dhcpd(void)
{
	int lock_fd, status, lock_errno;
	lock_fd = dnsmasq_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		lock_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot acquire DNSMasq lifecycle lock; refusing restart (errno=%d)", lock_errno);
		errno = lock_errno;
		return lock_errno;
	}
	status = restart_dhcpd_locked();
	return dnsmasq_lifecycle_lock_finish(lock_fd, status, "restart");
}

static enum process_presence
dnsmasq_reload_validate_identity(void *context,
				const struct process_identity *identity)
{
	(void)context;
	return process_identity_validate("dnsmasq", identity);
}

static int
dnsmasq_reload_send_signal(void *context, pid_t pid, int signal_number)
{
	(void)context;
	return kill(pid, signal_number);
}

int
restart_dns(void)
{
	int lock_fd, status, lock_errno, scan_error, reload_decision;
	int post_scan_error;
	enum process_presence presence, post_presence;
	struct process_snapshot snapshot, post_snapshot;

	lock_fd = dnsmasq_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		lock_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot acquire DNSMasq lifecycle lock; refusing cache reload (errno=%d)", lock_errno);
		errno = lock_errno;
		return lock_errno;
	}

	presence = process_inventory_scan("dnsmasq", &snapshot);
	scan_error = snapshot.error;
	reload_decision = dnsmasq_reload_notification_decision(presence);
	if (reload_decision < 0) {
		status = scan_error ? scan_error : EIO;
		logmessage(LOGNAME,
			   "cannot verify DNSMasq identities; refusing cache reload (scan_error=%d)",
			   status);
	} else if (reload_decision == 0) {
		/* A confirmed absent daemon has no cache to reload. */
		status = 0;
	} else {
		status = dnsmasq_reload_signal_snapshot(&snapshot,
				dnsmasq_reload_validate_identity,
				dnsmasq_reload_send_signal, NULL);
		if (status == ESRCH) {
			/* The last snapshot PID may exit after identity validation but
			 * before kill(SIGHUP). Treat that as a no-op only if a fresh,
			 * complete inventory confirms that no replacement is running. */
			post_presence = process_inventory_scan("dnsmasq", &post_snapshot);
			post_scan_error = post_snapshot.error;
			status = dnsmasq_reload_post_signal_status(status,
							    post_presence, post_scan_error);
			process_snapshot_release(&post_snapshot);
		}
		if (status != 0)
			logmessage(LOGNAME,
				   "DNSMasq cache reload was not confirmed (status=%d)",
				   status);
	}
	process_snapshot_release(&snapshot);
	return dnsmasq_lifecycle_lock_finish(lock_fd, status, "cache reload");
}

///////////////////////////////////////////////////////////////////////
// WINS (nmbd)
///////////////////////////////////////////////////////////////////////

#if defined(APP_SMBD) || defined(APP_NMBD)
static enum process_presence
samba_ex_daemon_is_running(void *context, const char *daemon)
{
	struct process_snapshot snapshot;
	enum process_presence state;
	int scan_error;

	(void)context;
	memset(&snapshot, 0, sizeof(snapshot));
	state = process_inventory_scan(daemon, &snapshot);
	scan_error = process_inventory_presence_errno(
		state, snapshot.error, errno);
	process_snapshot_release(&snapshot);
	errno = scan_error;
	return state;
}

static enum process_presence
samba_ex_validate_identity(void *context,
			   const struct process_identity *identity)
{
	const char *daemon = (const char *)context;

	if (!daemon || !identity) {
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	return process_identity_validate(daemon, identity);
}

static int
samba_ex_send_signal(void *context, pid_t pid, int signal_number)
{
	(void)context;
	return kill(pid, signal_number);
}

static int
samba_ex_require_absent(const char *daemon, const char *stage)
{
	struct process_snapshot snapshot;
	enum process_presence state;
	int scan_error;
	int failure_errno;

	memset(&snapshot, 0, sizeof(snapshot));
	state = process_inventory_scan(daemon, &snapshot);
	scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	if (state == PROCESS_PRESENCE_ABSENT)
		return 0;

	if (state == PROCESS_PRESENCE_UNKNOWN)
		failure_errno = scan_error ? scan_error : EIO;
	else if (state == PROCESS_PRESENCE_RUNNING)
		failure_errno = EBUSY;
	else
		failure_errno = EIO;
	errno = failure_errno;
	logmessage("Samba Server",
		   "%s state is not confirmed ABSENT %s (presence=%d, errno=%d)",
		   daemon, stage ? stage : "", state, failure_errno);
	rc_service_lifecycle_restore_errno(failure_errno);
	return -1;
}

static int
samba_ex_daemon_sleep(void *context, unsigned int microseconds)
{
	(void)context;
	return service_wait_microseconds(microseconds);
}

static int
samba_ex_wait_for_daemon(const char *daemon)
{
	static const struct samba_daemon_wait_ops ops = {
		samba_ex_daemon_is_running,
		samba_ex_daemon_sleep
	};

	return samba_daemon_wait_for_stable_presence(daemon, 30, &ops, NULL);
}

static int
samba_ex_read_boolean_status(const char *name, int missing_value,
			     int *enabled);

static int
samba_ex_read_local_master_status(int *local_master)
{
	char *value = NULL;
	int api_result, saved_errno, read_status, parsed = 0;
	int status;

	if (!local_master) {
		errno = EINVAL;
		return -1;
	}
	*local_master = 0;
	errno = 0;
	api_result = nvram_get_checked("st_samba_lmb", &value);
	saved_errno = errno;
	read_status = rc_wan_nvram_read_int_status(
		api_result, saved_errno, value, 0, &parsed);
	status = samba_local_master_value_status(
		read_status, parsed, local_master);
	if (status != 0)
		errno = status;
	return status == 0 ? 0 : -1;
}

static int
samba_ex_nvram_get(void *context, const char *param_name, char **value)
{
	(void)context;
	return nvram_get_checked(param_name, value);
}


static int
samba_ex_copy_nvram_value(const char *param_name, char *destination,
			  size_t destination_size)
{
	return rc_wan_nvram_copy_value(samba_ex_nvram_get, NULL, param_name,
				       destination, destination_size);
}

int
write_smb_conf_header(FILE *fp)
{
	int i_lmb, i_wins_enable;
	int dhcp_enabled = 0, dhcp_status;
	int is_ap_mode, ap_mode_status, value_status;
	char workgroup[NVRAM_MAX_VALUE_LEN + 1];
	char computer_name[NVRAM_MAX_VALUE_LEN + 1];
	char wins_server[NVRAM_MAX_VALUE_LEN + 1];
	char *p_computer_name, *p_workgroup, *p_res_order;

	if (!fp)
		return -1;

	/* A backend failure must not silently disable WINS in the published file. */
	if (samba_ex_read_boolean_status("wins_enable", 0,
					 &i_wins_enable) != 0) {
		int read_error = errno ? errno : EIO;

		logmessage("Samba Server",
			   "cannot read WINS enable state; refusing smb.conf header publication (errno %d)",
			   read_error);
		errno = read_error;
		return -1;
	}

	if (!i_wins_enable) {
		ap_mode_status = get_ap_mode_status(&is_ap_mode);
		if (ap_mode_status != 0) {
			logmessage("Samba Server",
				   "cannot determine AP/router mode; refusing smb.conf header publication (errno %d)",
				   ap_mode_status);
			errno = ap_mode_status;
			return -1;
		}
		dhcp_status = is_dhcpd_enabled_status(is_ap_mode, &dhcp_enabled);
		if (dhcp_status != 0) {
			logmessage("Samba Server",
				   "cannot read DHCP enable state; refusing smb.conf header publication (errno %d)",
				   dhcp_status);
			errno = dhcp_status;
			return -1;
		}
	}

	if (samba_ex_read_local_master_status(&i_lmb) != 0) {
		int read_error = errno ? errno : EIO;

		logmessage("Samba Server",
			   "cannot read or validate local-master mode; refusing smb.conf header publication (errno %d)",
			   read_error);
		errno = read_error;
		return -1;
	}

	/* Copy cache-backed values before the next NVRAM lookup overwrites them. */
	value_status = samba_ex_copy_nvram_value("st_samba_workgroup",
						 workgroup, sizeof(workgroup));
	if (value_status != 0) {
		logmessage("Samba Server",
			   "cannot read workgroup; refusing smb.conf header publication (status=%d)",
			   value_status);
		errno = value_status;
		return -1;
	}
	value_status = rc_wan_nvram_copy_text(get_our_hostname(),
					      computer_name, sizeof(computer_name));
	if (value_status != 0) {
		logmessage("Samba Server",
			   "cannot copy computer name; refusing smb.conf header publication (status=%d)",
			   value_status);
		errno = value_status;
		return -1;
	}
	if (!i_wins_enable && dhcp_enabled) {
		value_status = samba_ex_copy_nvram_value("dhcp_wins_x",
							 wins_server, sizeof(wins_server));
		if (value_status != 0) {
			logmessage("Samba Server",
				   "cannot read DHCP WINS server; refusing smb.conf header publication (status=%d)",
				   value_status);
			errno = value_status;
			return -1;
		}
	}
	p_workgroup = workgroup;
	p_computer_name = computer_name;

	/* NVRAM/hostname data must not inject additional smb.conf directives. */
	if (!samba_config_value_is_safe(p_workgroup))
		p_workgroup = "";
	if (!samba_config_value_is_safe(p_computer_name) || !*p_computer_name)
		p_computer_name = "Padavan";

	p_res_order = "lmhosts hosts bcast";

	fprintf(fp, "[global]\n");
	if (strlen(p_workgroup) > 0)
		fprintf(fp, "workgroup = %s\n", p_workgroup);
	fprintf(fp, "netbios name = %s\n", p_computer_name);
	fprintf(fp, "server string = %s\n", p_computer_name);

	if (i_lmb == 0) {
		fprintf(fp, "local master = %s\n", "no");
	} else if (i_lmb == 1) {
		fprintf(fp, "local master = %s\n", "yes");
		fprintf(fp, "os level = %d\n", 128);
	} else {
		fprintf(fp, "local master = %s\n", "yes");
		fprintf(fp, "domain master = %s\n", "yes");
		fprintf(fp, "preferred master = %s\n", "yes");
		fprintf(fp, "os level = %d\n", 128);
	}

	if (i_wins_enable) {
		fprintf(fp, "wins support = %s\n", "yes");
	} else if (dhcp_enabled) {
		if (is_valid_ipv4(wins_server)) {
			fprintf(fp, "wins server = %s\n", wins_server);
			p_res_order = "lmhosts wins hosts bcast";
		}
	}

	fprintf(fp, "name resolve order = %s\n", p_res_order);
	fprintf(fp, "log file = %s\n", "/var/log/samba.log");
	fprintf(fp, "log level = 0\n");
	fprintf(fp, "max log size = 5\n");
	fprintf(fp, "socket options = TCP_NODELAY SO_KEEPALIVE\n");
	fprintf(fp, "unix charset = UTF8\n");
	fprintf(fp, "display charset = UTF8\n");
	fprintf(fp, "bind interfaces only = %s\n", "yes");
	fprintf(fp, "interfaces = %s\n", IFNAME_BR);
	fprintf(fp, "unix extensions = no\n");
	fprintf(fp, "encrypt passwords = yes\n");
	fprintf(fp, "pam password change = no\n");
	fprintf(fp, "obey pam restrictions = no\n");
	fprintf(fp, "host msdfs = no\n");
	fprintf(fp, "disable spoolss = yes\n");
#if defined (APP_SMBD36)
	fprintf(fp, "max protocol = SMB2\n");
	fprintf(fp, "passdb backend = smbpasswd\n");
	fprintf(fp, "security = USER\n");
	fprintf(fp, "username level = 8\n");
#endif

	return ferror(fp) ? -1 : 0;
}

int
stop_nmbd(void)
{
	char* svcs[] = { "nmbd", NULL };
	int status, stop_errno;

	errno = 0;
	status = kill_services(svcs, 3, 1);
	stop_errno = rc_service_stop_failure_errno(status, errno);
	if (status != 0) {
		logmessage("Samba Server", "nmbd did not stop cleanly");
		rc_service_lifecycle_restore_errno(stop_errno);
	}
	return status;
}

static int
samba_nmbd_rollback_stop(void *context)
{
	(void)context;
	return stop_nmbd();
}

static enum process_presence
samba_nmbd_rollback_scan(void *context, int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence presence;

	(void)context;
	memset(&snapshot, 0, sizeof(snapshot));
	presence = process_inventory_scan("nmbd", &snapshot);
	if (scan_error)
		*scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	return presence;
}

static int
samba_nmbd_rollback_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static void
samba_rollback_failed_nmbd_start(int start_errno, const char *operation)
{
	int stop_status = 0;
	int scan_error = 0;
	enum process_presence presence = PROCESS_PRESENCE_UNKNOWN;

	(void)detached_daemon_start_rollback_with_grace_ops(
		-1, start_errno, samba_nmbd_rollback_stop,
		samba_nmbd_rollback_scan, samba_nmbd_rollback_wait, NULL,
		1U, 3U, &stop_status, &presence, &scan_error);
		if (samba_failed_start_may_leave_daemon(presence)) {
			logmessage("Samba Server",
				   "nmbd may remain active after failed %s (rollback_status=%d, state=%d, scan_error=%d)",
				   operation, stop_status, presence, scan_error);
		} else if (stop_status != 0) {
			logmessage("Samba Server",
				   "nmbd is absent after failed %s rollback but stop reported status=%d",
				   operation, stop_status);
		}
	errno = start_errno > 0 ? start_errno : EIO;
}

int
samba_require_lan_interface_ready(const char *operation)
{
	int readiness_status;
	int error_status;

	readiness_status = lan_interface_readiness_status();
	if (rc_lan_interface_bound_services_start_allowed(readiness_status))
		return 0;

	error_status = readiness_status > 0 ? readiness_status : EIO;
	logmessage("Samba Server",
		   "refusing %s while br0 readiness is not confirmed (status=%d)",
		   operation ? operation : "nmbd transition", error_status);
	errno = error_status;
	return -1;
}


static int
samba_ex_read_boolean_status(const char *name, int missing_value, int *enabled)
{
	char *value = NULL;
	int api_result, saved_errno, read_status, status;
	int parsed = 0;

	if (!name || !enabled)
		return EINVAL;
	*enabled = 0;
	errno = 0;
	api_result = nvram_get_checked(name, &value);
	saved_errno = errno;
	read_status = rc_wan_nvram_read_int_status(api_result, saved_errno,
						   value, missing_value,
						   &parsed);
	status = samba_boolean_value_status(read_status, parsed, enabled);
	if (status != 0)
		errno = status;
	return status == 0 ? 0 : -1;
}


int
start_wins(void)
{
	FILE *fp = NULL;
	char staged_path[64];
	int command_status, lock_fd = -1, account_lock_fd = -1, result = -1;
	int scan_error, wins_enabled;
	int launched_new_daemon = 0;
	int failure_errno;
	int operation_errno = 0, release_errno = 0, release_status = 0;
	int final_errno = 0;
	int transaction_active = 0;
	int passdb_had_original = 0, config_had_original = 0;
	int is_committed = 0, state_result;
	enum process_presence nmbd_presence;
	struct process_snapshot nmbd_snapshot;

	if (samba_ex_read_boolean_status("wins_enable", 1,
					 &wins_enabled) != 0) {
		int read_error = errno ? errno : EIO;

		logmessage("Samba Server",
			   "cannot read WINS enable state; refusing startup (errno %d)",
			   read_error);
		errno = read_error;
		return -1;
	}
	if (!wins_enabled)
		return 0;
	if (samba_require_lan_interface_ready("WINS startup") != 0)
		return -1;

	/*
	 * WINS publishes smb.conf through the same passdb/config journal as
	 * run_samba(). Serialize its passdb snapshot with boot and Samba account
	 * publication, then acquire the Samba lock in the established lock order.
	 */
	account_lock_fd = file_lock(PASSWD_ACCOUNT_TRANSACTION_LOCK_TAG);
	if (account_lock_fd < 0) {
		scan_error = errno ? errno : EIO;
		logmessage("Samba Server",
			   "cannot lock Unix account database for WINS publication (errno %d)",
			   scan_error);
		errno = scan_error;
		return -1;
	}

	memset(&nmbd_snapshot, 0, sizeof(nmbd_snapshot));
	lock_fd = samba_config_transaction_lock_acquire(
		SAMBA_CONFIG_TRANSACTION_LOCK_FILE);
	if (lock_fd < 0) {
		scan_error = errno ? errno : EIO;
		logmessage("Samba Server", "cannot lock WINS configuration publication (errno %d)",
			   scan_error);
		errno = scan_error;
		goto out;
	}
	/* UNKNOWN must block transaction recovery and all subsequent publication. */
	nmbd_presence = process_inventory_scan("nmbd", &nmbd_snapshot);
	if (nmbd_presence == PROCESS_PRESENCE_UNKNOWN) {
		scan_error = nmbd_snapshot.error ? nmbd_snapshot.error : EIO;
		errno = scan_error;
		logmessage("Samba Server", "nmbd inventory UNKNOWN; refusing WINS config publication (errno %d)",
			   scan_error);
		goto out;
	}
	if (nmbd_presence != PROCESS_PRESENCE_ABSENT &&
	    nmbd_presence != PROCESS_PRESENCE_RUNNING) {
		errno = EIO;
		goto out;
	}

	if (samba_config_transaction_prepare_parent_directory(
		SAMBA_CONFIG_BASE_DIRECTORY) != 0) {
		scan_error = errno ? errno : EIO;
		errno = scan_error;
		logmessage("Samba Server",
			   "unsafe or unavailable Samba state directory; refusing WINS startup (errno %d)",
			   scan_error);
		goto out;
	}
	if (samba_config_transaction_recover(
		SAMBA_CONFIG_TRANSACTION_DIRECTORY,
		SAMBA_CONFIG_TRANSACTION_PASSDB,
		SAMBA_CONFIG_TRANSACTION_CONFIG) != 0) {
		logmessage("Samba Server", "cannot recover interrupted Samba passdb/config publication (errno %d)",
			   errno ? errno : EIO);
		goto out;
	}
	if (samba_config_transaction_begin(
		SAMBA_CONFIG_TRANSACTION_DIRECTORY,
		SAMBA_CONFIG_TRANSACTION_PASSDB,
		SAMBA_CONFIG_TRANSACTION_CONFIG) != 0) {
		scan_error = errno ? errno : EIO;
		logmessage("Samba Server",
			   "cannot journal WINS configuration publication (errno %d)",
			   scan_error);
		errno = scan_error;
		goto out;
	}
	transaction_active = 1;

	staged_path[0] = '\0';
	if (samba_config_file_open(SAMBA_CONF, staged_path,
				   sizeof(staged_path), &fp) != 0 ||
	    write_smb_conf_header(fp) != 0 ||
	    samba_config_file_publish(&fp, staged_path, SAMBA_CONF) != 0) {
		failure_errno = errno ? errno : EIO;
		if (samba_config_file_discard(&fp, staged_path) != 0)
			logmessage("Samba Server",
				   "cannot remove failed WINS configuration stage %s (errno %d)",
				   staged_path[0] ? staged_path : "(path unavailable)",
				   errno ? errno : EIO);
		logmessage("Samba Server", "cannot publish WINS configuration; nmbd transition skipped");
		errno = failure_errno;
		goto out;
	}

	{
		int commit_status = samba_config_transaction_commit(
			SAMBA_CONFIG_TRANSACTION_DIRECTORY,
			SAMBA_CONFIG_TRANSACTION_PASSDB,
			SAMBA_CONFIG_TRANSACTION_CONFIG);

		if (commit_status < 0) {
			failure_errno = errno ? errno : EIO;
			logmessage("Samba Server",
				   "cannot commit WINS configuration publication (errno %d)",
				   failure_errno);
			errno = failure_errno;
			goto out;
		}
		transaction_active = 0;
		if (commit_status > 0)
			logmessage("Samba Server",
				   "WINS configuration committed; transaction snapshot cleanup will be retried");
	}

	if (nmbd_presence == PROCESS_PRESENCE_RUNNING) {
		command_status = samba_daemon_signal_snapshot(
			&nmbd_snapshot, SIGHUP, samba_ex_validate_identity,
			samba_ex_send_signal, (void *)"nmbd");
	} else {
		if (samba_ex_require_absent("nmbd", "before WINS launch") != 0)
			goto out;
		errno = 0;
		launched_new_daemon = 1;
		command_status = eval("/sbin/nmbd", "-D", "-s", "/etc/smb.conf");
	}

	if (command_status != 0) {
		logmessage("Samba Server", "nmbd %s command failed (status %d, errno %d)",
			   nmbd_presence == PROCESS_PRESENCE_RUNNING ? "reload" : "start",
			   command_status, errno ? errno : EIO);
		if (launched_new_daemon) {
			failure_errno = errno ? errno : EIO;
			samba_rollback_failed_nmbd_start(failure_errno, "WINS start");
		}
		goto out;
	}
	if (samba_ex_wait_for_daemon("nmbd") != 0) {
		failure_errno = errno ? errno : ETIMEDOUT;
		logmessage("Samba Server", "nmbd did not remain running after WINS start/reload (errno %d)",
			   failure_errno);
		if (launched_new_daemon)
			samba_rollback_failed_nmbd_start(failure_errno, "WINS start");
		goto out;
	}

	result = 0;
out:
	operation_errno = result != 0 ? (errno > 0 ? errno : EIO) : 0;
	if (transaction_active) {
		int saved_errno = operation_errno > 0 ? operation_errno :
			(errno > 0 ? errno : EIO);

		state_result = samba_config_transaction_read_state(
			SAMBA_CONFIG_TRANSACTION_DIRECTORY,
			&passdb_had_original, &config_had_original, &is_committed);
		if (samba_config_transaction_abort(
			SAMBA_CONFIG_TRANSACTION_DIRECTORY,
			SAMBA_CONFIG_TRANSACTION_PASSDB,
			SAMBA_CONFIG_TRANSACTION_CONFIG) != 0)
			logmessage("Samba Server",
				   "CRITICAL: WINS passdb/config recovery failed; journal and snapshots remain at %s (errno %d)",
				   SAMBA_CONFIG_TRANSACTION_DIRECTORY, errno ? errno : EIO);
		else if (state_result == 1 && is_committed)
			logmessage("Samba Server",
				   "WINS configuration remains committed; recovery journal cleanup completed");
		else if (state_result == 1)
			logmessage("Samba Server", "WINS configuration publication rolled back");
		else
			logmessage("Samba Server",
				   "WINS configuration recovery completed; prior transaction outcome is unavailable (state=%d)",
				   state_result);
		errno = saved_errno;
	}
	process_snapshot_release(&nmbd_snapshot);
	/* Release the Samba lock before the shared account lock. */
	if (lock_fd >= 0) {
		errno = 0;
		release_status = samba_config_transaction_lock_release(lock_fd);
		release_errno = errno;
	}
	result = samba_config_transaction_merge_cleanup_status(
		result, operation_errno, release_status, release_errno, &final_errno);
	if (release_status != 0)
		logmessage("Samba Server", "cannot release WINS configuration lock (errno %d)",
			   release_errno > 0 ? release_errno : EIO);
	if (result != 0)
		errno = final_errno;
	if (account_lock_fd >= 0) {
		int result_errno = result != 0 ? final_errno : 0;

		file_unlock(account_lock_fd);
		if (result != 0)
			errno = result_errno;
	}
	return result;
}

int
reload_nmbd(void)
{
	struct process_snapshot snapshot;
	enum process_presence state;
	int result = 0, scan_error;

	if (samba_require_lan_interface_ready("nmbd reload") != 0)
		return -1;

	memset(&snapshot, 0, sizeof(snapshot));
	state = process_inventory_scan("nmbd", &snapshot);
	scan_error = snapshot.error;
	if (state == PROCESS_PRESENCE_UNKNOWN) {
		errno = scan_error ? scan_error : EIO;
		logmessage("Samba Server", "nmbd inventory UNKNOWN; refusing reload (errno %d)",
			   errno);
		result = -1;
	} else if (state == PROCESS_PRESENCE_RUNNING) {
		result = samba_daemon_signal_snapshot(
			&snapshot, SIGHUP, samba_ex_validate_identity,
			samba_ex_send_signal, (void *)"nmbd");
		if (result != 0) {
			logmessage("Samba Server", "nmbd identity-bound reload failed (errno %d)",
				   errno ? errno : EIO);
			result = -1;
		} else if (samba_ex_wait_for_daemon("nmbd") != 0) {
			result = -1;
		}
	} else if (state != PROCESS_PRESENCE_ABSENT) {
		result = -1;
		errno = EIO;
	}

	process_snapshot_release(&snapshot);
	return result;
}

int
restart_nmbd(void)
{
	int result = -1, scan_error, command_status;
	int storage_lock, result_errno = 0;
#if defined(APP_SMBD)
	int launched_new_daemon = 0;
	int failure_errno;
#endif
	struct process_snapshot nmbd_snapshot;
	enum process_presence nmbd_presence;
#if defined(APP_SMBD)
	struct process_snapshot smbd_snapshot;
	enum process_presence smbd_presence;
#endif

	/*
	 * nmbd/smbd are restricted to br0 by smb.conf. Do not stop or republish
	 * them while LAN initialization has not confirmed that bridge.
	 */
	if (samba_require_lan_interface_ready("nmbd restart") != 0)
		return -1;

	/*
	 * Network notifications can republish Samba configuration and restart
	 * daemons while USB hotplug or safe removal is changing share mounts.
	 * Hold the common eject barrier through the entire process transition.
	 */
	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock < 0) {
		result_errno = errno > 0 ? errno : EIO;
		logmessage("Samba Server", "cannot acquire storage operation lock; refusing nmbd restart");
		errno = result_errno;
		return -1;
	}

	memset(&nmbd_snapshot, 0, sizeof(nmbd_snapshot));
#if defined(APP_SMBD)
	memset(&smbd_snapshot, 0, sizeof(smbd_snapshot));
#endif
	nmbd_presence = process_inventory_scan("nmbd", &nmbd_snapshot);
	if (nmbd_presence == PROCESS_PRESENCE_UNKNOWN) {
		scan_error = nmbd_snapshot.error ? nmbd_snapshot.error : EIO;
		result_errno = scan_error;
		errno = result_errno;
		logmessage("Samba Server", "nmbd inventory UNKNOWN; refusing restart (errno %d)", scan_error);
		goto out;
	}
	if (nmbd_presence != PROCESS_PRESENCE_ABSENT &&
	    nmbd_presence != PROCESS_PRESENCE_RUNNING) {
		result_errno = EIO;
		errno = result_errno;
		goto out;
	}

#if defined(APP_SMBD)
	smbd_presence = process_inventory_scan("smbd", &smbd_snapshot);
	if (smbd_presence == PROCESS_PRESENCE_UNKNOWN) {
		scan_error = smbd_snapshot.error ? smbd_snapshot.error : EIO;
		result_errno = scan_error;
		errno = result_errno;
		logmessage("Samba Server", "smbd inventory UNKNOWN; refusing config publication/restart (errno %d)",
			   scan_error);
		goto out;
	}
	if (smbd_presence != PROCESS_PRESENCE_ABSENT &&
	    smbd_presence != PROCESS_PRESENCE_RUNNING) {
		result_errno = EIO;
		errno = result_errno;
		goto out;
	}
	if (smbd_presence == PROCESS_PRESENCE_RUNNING) {
		errno = 0;
		if (write_smb_conf() != 0) {
			result_errno = errno > 0 ? errno : EIO;
			logmessage("Samba Server", "configuration publication failed; nmbd/smbd reload skipped");
			goto out;
		}
		command_status = stop_nmbd();
		if (samba_ex_require_absent("nmbd", "after stop and before restart") != 0) {
			result_errno = errno > 0 ? errno : EIO;
			goto out;
		}
		if (samba_stop_error_compensated_by_absence(
			    command_status, PROCESS_PRESENCE_ABSENT))
			logmessage("Samba Server",
				   "nmbd stop command reported status=%d, but process inventory confirms absence; continuing restart",
				   command_status);
		errno = 0;
		launched_new_daemon = 1;
		command_status = eval("/sbin/nmbd", "-D", "-s", "/etc/smb.conf");
		if (command_status != 0) {
			failure_errno = errno ? errno : EIO;
			result_errno = failure_errno;
			logmessage("Samba Server", "nmbd start command failed after configuration publication (status %d)",
				   command_status);
			samba_rollback_failed_nmbd_start(failure_errno, "restart");
			goto out;
		}
		if (samba_ex_wait_for_daemon("nmbd") != 0) {
			failure_errno = errno ? errno : ETIMEDOUT;
			result_errno = failure_errno;
			logmessage("Samba Server", "nmbd did not remain running after restart (errno %d)",
				   failure_errno);
			samba_rollback_failed_nmbd_start(failure_errno, "restart");
			goto out;
		}
		command_status = samba_daemon_signal_snapshot(
			&smbd_snapshot, SIGHUP, samba_ex_validate_identity,
			samba_ex_send_signal, (void *)"smbd");
		if (command_status != 0) {
			result_errno = errno > 0 ? errno : EIO;
			logmessage("Samba Server", "smbd identity-bound reload failed after nmbd restart (errno %d)",
				   result_errno);
			goto out;
		}
		if (samba_ex_wait_for_daemon("smbd") != 0) {
			result_errno = errno > 0 ? errno : ETIMEDOUT;
			logmessage("Samba Server", "smbd did not remain running after reload (errno %d)",
				   result_errno);
			goto out;
		}
		result = 0;
		goto out;
	}
#endif

	command_status = stop_nmbd();
	if (samba_ex_require_absent("nmbd", "after stop and before WINS start") != 0) {
		result_errno = errno > 0 ? errno : EIO;
		goto out;
	}
	if (samba_stop_error_compensated_by_absence(
		    command_status, PROCESS_PRESENCE_ABSENT))
		logmessage("Samba Server",
			   "nmbd stop command reported status=%d, but process inventory confirms absence; continuing restart",
			   command_status);
	result = start_wins();
	if (result != 0)
		result_errno = result > 0 ? result : (errno > 0 ? errno : EIO);

out:
	if (result != 0 && result_errno == 0)
		result_errno = result > 0 ? result : (errno > 0 ? errno : EIO);
	process_snapshot_release(&nmbd_snapshot);
#if defined(APP_SMBD)
	process_snapshot_release(&smbd_snapshot);
#endif
	file_unlock(storage_lock);
	if (result != 0)
		errno = result_errno;
	return result;
}
#endif

///////////////////////////////////////////////////////////////////////
// miniupnpd
///////////////////////////////////////////////////////////////////////

static int
miniupnpd_lifecycle_lock_finish(int lock_fd, int operation_status,
                                const char *operation)
{
	int lock_errno;
	int saved_errno = miniupnpd_operation_errno(operation_status, errno);

	if (miniupnpd_lifecycle_lock_release(lock_fd) == 0) {
		errno = saved_errno;
		return operation_status;
	}
	lock_errno = errno ? errno : EIO;
	logmessage(LOGNAME, "cannot release miniupnpd lifecycle lock after %s (errno=%d)",
		   operation, lock_errno);
	if (operation_status != 0) {
		errno = saved_errno;
		return operation_status;
	}
	errno = lock_errno;
	return lock_errno;
}

static enum process_presence
miniupnpd_process_presence(int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence state;

	state = process_inventory_scan("miniupnpd", &snapshot);
	{
		int saved_error = process_inventory_presence_errno(
			state, snapshot.error, errno);
		if (scan_error)
			*scan_error = saved_error;
		process_snapshot_release(&snapshot);
		errno = saved_error;
	}
	return state;
}

static enum process_presence
miniupnpd_validate_identity(void *context,
			    const struct process_identity *identity)
{
	(void)context;
	return process_identity_validate("miniupnpd", identity);
}

static int
miniupnpd_send_signal(void *context, pid_t pid, int signal_number)
{
	(void)context;
	return kill(pid, signal_number);
}

int
is_upnp_run(void)
{
	return miniupnpd_process_presence(NULL) == PROCESS_PRESENCE_RUNNING;
}

static int
miniupnpd_confirm_started(int launch_status)
{
	int attempt;
	int daemon_running = 0;
	int scan_error;
	int start_errno;
	int wait_status;
	enum process_presence state;

	if (launch_status != 0)
		return miniupnpd_start_policy_status(launch_status, 0);

	/* Let the detached child finish socket initialization before probing. */
	wait_status = service_start_wait_one_second("miniupnpd");
	if (wait_status != 0)
		return wait_status;
	for (attempt = 0; attempt < MINIUPNPD_START_WAIT_ATTEMPTS; attempt++) {
		state = miniupnpd_process_presence(&scan_error);
		if (state == PROCESS_PRESENCE_RUNNING) {
			daemon_running = 1;
			break;
		}
		if (state == PROCESS_PRESENCE_UNKNOWN) {
			start_errno = miniupnpd_presence_error(state, scan_error);
			if (!process_presence_start_retryable_unknown(state, start_errno)) {
				errno = start_errno;
				logmessage(LOGNAME,
					   "miniupnpd startup inventory became unknown (errno %d)",
					   start_errno);
				return start_errno;
			}
		} else if (state != PROCESS_PRESENCE_ABSENT) {
			errno = miniupnpd_presence_error(state, scan_error);
			logmessage(LOGNAME,
				   "miniupnpd startup inventory became invalid (errno %d)",
				   errno);
			return errno;
		}
		if (attempt + 1 < MINIUPNPD_START_WAIT_ATTEMPTS) {
			wait_status = service_start_wait_one_second("miniupnpd");
			if (wait_status != 0)
				return wait_status;
		}
	}

	if (state == PROCESS_PRESENCE_UNKNOWN) {
		start_errno = miniupnpd_presence_error(state, scan_error);
		logmessage(LOGNAME,
			   "miniupnpd startup inventory remained unknown after %d probes (errno %d)",
			   MINIUPNPD_START_WAIT_ATTEMPTS, start_errno);
		return start_errno;
	}
	return miniupnpd_start_policy_status(launch_status, daemon_running);
}

struct miniupnpd_config_data {
	const char *wan_ifname;
	const char *lan_url;
	const char *proto_upnp;
	const char *proto_npmp;
	const char *secured;
	const char *lan_class;
	int clean_min;
	int clean_int;
	int iport_min;
	int iport_max;
	int eport_min;
	int eport_max;
	uint8_t lan_mac[6];
};

static int
miniupnpd_write_config(FILE *fp, void *opaque)
{
	struct miniupnpd_config_data *config = (struct miniupnpd_config_data *)opaque;

	if (fprintf(fp, "# automatically generated\n") < 0)
		return errno ? errno : EIO;
	if (fprintf(fp,
		"ext_ifname=%s\n"
		"listening_ip=%s\n"
		"port=%d\n"
		"enable_upnp=%s\n"
		"enable_natpmp=%s\n"
		"upnp_forward_chain=%s\n"
		"upnp_nat_chain=%s\n"
		"upnp_nat_postrouting_chain=%s\n"
		"secure_mode=%s\n"
		"lease_file=%s\n"
		"presentation_url=http://%s/\n"
		"system_uptime=yes\n"
		"notify_interval=%d\n"
		"clean_ruleset_interval=%d\n"
		"clean_ruleset_threshold=%d\n"
		"uuid=75802409-bccb-40e7-8e6c-%02x%02x%02x%02x%02x%02x\n"
		"friendly_name=%s\n"
		"manufacturer_name=%s\n"
		"manufacturer_url=%s\n"
		"model_name=%s\n"
		"model_description=%s\n"
		"model_url=%s\n"
		"model_number=%s\n"
		"serial=%s\n"
		"bitrate_up=%d\n"
		"bitrate_down=%d\n"
		"allow %d-%d %s %d-%d\n"
		"deny 0-65535 0.0.0.0/0 0-65535\n",
		config->wan_ifname,
		IFNAME_BR, /*lan_addr, lan_mask,*/
		0,
		config->proto_upnp,
		config->proto_npmp,
		MINIUPNPD_CHAIN_IP4_FORWARD,
		MINIUPNPD_CHAIN_IP4_NAT,
		MINIUPNPD_CHAIN_IP4_NAT_POST,
		config->secured,
		UPNPD_LEASE_FILE,
		config->lan_url,
		60,
		config->clean_int,
		config->clean_min,
		config->lan_mac[0], config->lan_mac[1], config->lan_mac[2],
		config->lan_mac[3], config->lan_mac[4], config->lan_mac[5],
		BOARD_DESC,
		BOARD_VENDOR_NAME,
		BOARD_VENDOR_URL,
		"Wireless Router",
		BOARD_DESC,
		BOARD_MODEL_URL,
		BOARD_NAME,
		"1.0",
		100000000,
		100000000,
		config->eport_min, config->eport_max, config->lan_class,
		config->iport_min, config->iport_max) < 0)
		return errno ? errno : EIO;

	return 0;
}

static int
miniupnpd_read_transaction_int(struct nvram_transaction *transaction,
				const char *name, int *number)
{
	char *value = NULL;
	int api_result, saved_errno;

	if (!transaction || !name || !number)
		return EINVAL;
	errno = 0;
	api_result = nvram_transaction_get(transaction, name, &value);
	saved_errno = errno;
	return miniupnpd_nvram_int_status(api_result, saved_errno,
					  value, 0, number);
}

static int
miniupnpd_read_transaction_bridge(struct nvram_transaction *transaction,
				  int *bridged)
{
	char *value = NULL;
	int api_result, saved_errno;

	if (!transaction || !bridged)
		return EINVAL;
	errno = 0;
	api_result = nvram_transaction_get(transaction, "wan_route_x", &value);
	saved_errno = errno;
	return miniupnpd_nvram_bridge_status(api_result, saved_errno,
					     value, bridged);
}

/*
 * Read the service enablement tuple under one NVRAM lock. An unreadable
 * setting must not be treated as disabled and must never stop a live daemon.
 */
static int
miniupnpd_read_stop_policy(int *should_stop)
{
	struct nvram_transaction transaction;
	int upnp_enabled = 0, nat_enabled = 0, bridged = 0;
	int local_should_stop = 0;
	int status, end_result, end_errno;

	if (!should_stop)
		return EINVAL;
	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0) {
		status = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "cannot begin UPnP service-policy NVRAM transaction (errno=%d)",
			   status);
		errno = status;
		return status;
	}

	status = miniupnpd_read_transaction_int(&transaction,
						"upnp_enable_x", &upnp_enabled);
	if (status == 0)
		status = miniupnpd_read_transaction_int(&transaction,
							"wan_nat_x", &nat_enabled);
	if (status == 0)
		status = miniupnpd_read_transaction_bridge(&transaction, &bridged);
	if (status == 0)
		status = miniupnpd_update_status(0, upnp_enabled, 0, nat_enabled,
						 0, bridged, &local_should_stop);

	errno = 0;
	end_result = nvram_transaction_end(&transaction);
	end_errno = errno;
	if (status == 0 && end_result != 0)
		status = end_errno > 0 ? end_errno : EIO;
	if (status != 0) {
		logmessage(LOGNAME,
			   "UPnP service-policy NVRAM read failed; preserving daemon state (errno=%d)",
			   status);
		errno = status;
		return status;
	}

	*should_stop = local_should_stop;
	return 0;
}

static int stop_upnp_locked(void);

static int
miniupnpd_transaction_nvram_get_checked(void *context, const char *param_name,
					char **value)
{
	return nvram_transaction_get((struct nvram_transaction *)context,
				     param_name, value);
}

static int
miniupnpd_lan_snapshot_begin(void *context)
{
	return nvram_transaction_begin((struct nvram_transaction *)context);
}

static int
miniupnpd_lan_snapshot_copy(void *context, const char *name,
			    char *destination, size_t destination_size)
{
	return rc_wan_nvram_copy_value(
		miniupnpd_transaction_nvram_get_checked, context,
		name, destination, destination_size);
}

static int
miniupnpd_lan_snapshot_end(void *context)
{
	return nvram_transaction_end((struct nvram_transaction *)context);
}

static int
miniupnpd_lan_identity_snapshot(char *lan_addr, size_t lan_addr_size,
				char *lan_mask, size_t lan_mask_size,
				char *lan_hwaddr, size_t lan_hwaddr_size,
				char *lan_ifname, size_t lan_ifname_size)
{
	static const struct miniupnpd_lan_snapshot_ops ops = {
		miniupnpd_lan_snapshot_begin,
		miniupnpd_lan_snapshot_copy,
		miniupnpd_lan_snapshot_end
	};
	struct nvram_transaction transaction;

	return miniupnpd_lan_identity_snapshot_with(
		&ops, &transaction, lan_addr, lan_addr_size,
		lan_mask, lan_mask_size, lan_hwaddr, lan_hwaddr_size,
		lan_ifname, lan_ifname_size);
}


static int
miniupnpd_read_nvram_integer(const char *name, int default_value,
                             int minimum, int maximum, int *result)
{
	char *value = NULL;
	int api_result, saved_errno, status;

	errno = 0;
	api_result = nvram_get_checked(name, &value);
	saved_errno = errno;
	status = miniupnpd_config_file_read_integer_status(
		api_result, saved_errno, value, default_value, minimum, maximum,
		result);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read or validate MiniUPnP option %s (status=%d)",
			   name, status);
		errno = status;
	}
	return status;
}


static int
miniupnpd_lan_interface_close_probe_socket(int socket_fd, int primary_errno,
                                           const char *operation)
{
	int close_status, close_errno, result_errno;

	close_status = close(socket_fd);
	close_errno = close_status != 0 ? (errno > 0 ? errno : EIO) : 0;
	if (close_status != 0)
		logmessage(LOGNAME,
			   "cannot close MiniUPnP LAN probe socket after %s (errno=%d)",
			   operation, close_errno);
	result_errno = miniupnpd_lan_interface_cleanup_errno(
		primary_errno, close_status, close_errno);
	errno = result_errno;
	return close_status;
}

static enum miniupnpd_lan_interface_status
miniupnpd_lan_interface_check_live(const char *ifname, const char *expected_ip)
{
	enum miniupnpd_lan_interface_status index_status;
	struct in_addr configured_address;
	struct sockaddr_in *interface_address;
	struct ifreq request;
	unsigned int interface_index;
	unsigned int interface_flags;
	uint32_t actual_address;
	int socket_fd, close_status;
	enum miniupnpd_lan_interface_status status;

	if (!miniupnpd_lan_ifname_is_valid(ifname) || !expected_ip ||
	    inet_aton(expected_ip, &configured_address) == 0 ||
	    configured_address.s_addr == 0)
		return MINIUPNPD_LAN_INTERFACE_INVALID;

	errno = 0;
	interface_index = if_nametoindex(ifname);
	index_status = miniupnpd_lan_interface_index_status(
		interface_index, errno);
	if (index_status != MINIUPNPD_LAN_INTERFACE_READY) {
		if (index_status == MINIUPNPD_LAN_INTERFACE_UNAVAILABLE)
			errno = errno > 0 ? errno : EIO;
		return index_status;
	}

	socket_fd = socket(AF_INET, SOCK_DGRAM, 0);
	if (socket_fd < 0)
		return MINIUPNPD_LAN_INTERFACE_UNAVAILABLE;

	memset(&request, 0, sizeof(request));
	strncpy(request.ifr_name, ifname, sizeof(request.ifr_name) - 1);
	if (ioctl(socket_fd, SIOCGIFFLAGS, &request) < 0) {
		int saved_errno = errno > 0 ? errno : EIO;
		(void)miniupnpd_lan_interface_close_probe_socket(
			socket_fd, saved_errno, "SIOCGIFFLAGS ioctl failure");
		return MINIUPNPD_LAN_INTERFACE_UNAVAILABLE;
	}
	interface_flags = (unsigned int)(unsigned short)request.ifr_flags;

	memset(&request, 0, sizeof(request));
	strncpy(request.ifr_name, ifname, sizeof(request.ifr_name) - 1);
	if (ioctl(socket_fd, SIOCGIFADDR, &request) < 0) {
		int saved_errno = errno > 0 ? errno : EIO;
		(void)miniupnpd_lan_interface_close_probe_socket(
			socket_fd, saved_errno, "SIOCGIFADDR ioctl failure");
		return MINIUPNPD_LAN_INTERFACE_UNAVAILABLE;
	}
	interface_address = (struct sockaddr_in *)&request.ifr_addr;
	if (interface_address->sin_family != AF_INET) {
		(void)miniupnpd_lan_interface_close_probe_socket(
			socket_fd, EAFNOSUPPORT, "non-IPv4 interface address");
		return MINIUPNPD_LAN_INTERFACE_UNAVAILABLE;
	}
	actual_address = interface_address->sin_addr.s_addr;
	status = miniupnpd_lan_interface_readiness_status(
		ifname, 1, interface_flags, 1, actual_address,
		configured_address.s_addr);
	close_status = miniupnpd_lan_interface_close_probe_socket(
		socket_fd, 0, "LAN interface readiness check");
	status = miniupnpd_lan_interface_close_readiness_status(
		status, close_status);
	return status;
}

static int
miniupnpd_lan_interface_status_error(
	enum miniupnpd_lan_interface_status status)
{
	switch (status) {
	case MINIUPNPD_LAN_INTERFACE_MISSING:
		return ENODEV;
	case MINIUPNPD_LAN_INTERFACE_DOWN:
		return ENETDOWN;
	case MINIUPNPD_LAN_INTERFACE_NO_IPV4:
	case MINIUPNPD_LAN_INTERFACE_ADDRESS_MISMATCH:
		return EADDRNOTAVAIL;
	case MINIUPNPD_LAN_INTERFACE_UNAVAILABLE:
		return errno > 0 ? errno : EIO;
	default:
		return EINVAL;
	}
}

/*
 * A running miniupnpd instance is bound to the LAN identity captured at
 * startup. Check the replacement identity before restart_upnp() stops that
 * instance, so a bridge/address transition cannot turn a recoverable restart
 * into an avoidable service outage. Disabled or absent daemons need no LAN
 * preflight; an unknown process inventory remains fail-closed.
 */
static int
miniupnpd_restart_preflight_locked(void)
{
	char lan_addr[NVRAM_MAX_VALUE_LEN + 1];
	char lan_ifname[IFNAMSIZ];
	char lan_mask[NVRAM_MAX_VALUE_LEN + 1];
	char lan_hwaddr[NVRAM_MAX_VALUE_LEN + 1];
	unsigned char lan_mac[6];
	int should_stop = 0;
	int status;
	int scan_error = 0;
	enum process_presence state;
	enum miniupnpd_lan_interface_status lan_status;

	status = miniupnpd_read_stop_policy(&should_stop);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "miniupnpd restart aborted before stop: service configuration is unreadable (status=%d)",
			   status);
		return status;
	}
	if (should_stop)
		return 0;

	state = miniupnpd_process_presence(&scan_error);
	if (state == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (state != PROCESS_PRESENCE_RUNNING) {
		status = miniupnpd_presence_error(state, scan_error);
		errno = status;
		logmessage(LOGNAME,
			   "miniupnpd restart aborted before stop: process inventory is unknown (status=%d)",
			   status);
		return status;
	}

	if ((status = miniupnpd_lan_identity_snapshot(
		     lan_addr, sizeof(lan_addr),
		     lan_mask, sizeof(lan_mask),
		     lan_hwaddr, sizeof(lan_hwaddr),
		     lan_ifname, sizeof(lan_ifname))) != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "miniupnpd restart aborted before stop: cannot read complete LAN identity (status=%d)",
			   status);
		return status;
	}
	if (!is_valid_ipv4(lan_addr) || !is_valid_ipv4(lan_mask) ||
	    !ipv4_netmask_is_contiguous(lan_mask)) {
		errno = EINVAL;
		logmessage(LOGNAME,
			   "miniupnpd restart aborted before stop: LAN IPv4 identity is invalid");
		return EINVAL;
	}

	status = miniupnpd_lan_hwaddr_status(lan_hwaddr, lan_mac);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "miniupnpd restart aborted before stop: LAN hardware address is invalid (status=%d)",
			   status);
		return status;
	}

	lan_status = miniupnpd_lan_interface_check_live(lan_ifname, lan_addr);
	if (lan_status != MINIUPNPD_LAN_INTERFACE_READY) {
		status = miniupnpd_lan_interface_status_error(lan_status);
		errno = status;
		logmessage(LOGNAME,
			   "miniupnpd restart aborted before stop: live LAN interface %s is not ready (status=%d, errno=%d)",
			   lan_ifname, lan_status, status);
		return status;
	}
	return 0;
}

static int
miniupnpd_rollback_stop(void *context)
{
	(void)context;
	return stop_upnp_locked();
}

static enum process_presence
miniupnpd_rollback_scan(void *context, int *scan_error)
{
	(void)context;
	return miniupnpd_process_presence(scan_error);
}

static int
miniupnpd_rollback_wait(void *context, unsigned int seconds)
{
	int wait_errno;

	(void)context;
	if (service_wait_seconds(seconds) == 0)
		return 0;
	wait_errno = errno > 0 ? errno : EIO;
	logmessage(LOGNAME,
		   "MiniUPnP failed-start rollback grace wait failed (errno=%d)",
		   wait_errno);
	errno = wait_errno;
	return -1;
}

static int
start_upnp_locked(void)
{
	int ret, launch_status, launch_errno, start_status, start_errno, read_status;
	int lan_identity_status;
	int rollback_status, rollback_scan_error = 0;
	int i_proto_use, i_upnp_secure, i_http_lanport;
	int i_clean_min, i_clean_int, i_iports[2], i_eports[2];
	enum process_presence rollback_presence;
	enum miniupnpd_lan_interface_status lan_status;
	int scan_error, presence_error;
	int url_error;
	int service_policy_status, should_stop;
	enum process_presence state;
	char lan_addr[NVRAM_MAX_VALUE_LEN + 1];
	char lan_ifname[IFNAMSIZ];
	char lan_mask[NVRAM_MAX_VALUE_LEN + 1];
	char lan_hwaddr[NVRAM_MAX_VALUE_LEN + 1];
	char *lan_url, *proto_upnp, *proto_npmp, *secured;
	char var[100];
	char wan_ifname[16];
	char lan_class[24];
	uint8_t lan_mac[16];
	struct miniupnpd_config_data config;

	service_policy_status = miniupnpd_read_stop_policy(&should_stop);
	if (service_policy_status != 0) {
		errno = service_policy_status;
		logmessage(LOGNAME,
			   "miniupnpd start aborted: service configuration is unreadable (errno=%d)",
			   service_policy_status);
		return service_policy_status;
	}
	if (should_stop)
		return 0;

	service_policy_status = services_upnp_start_authorization_status();
	if (service_policy_status != 0) {
		errno = service_policy_status;
		return service_policy_status;
	}

	state = miniupnpd_process_presence(&scan_error);
	if (state == PROCESS_PRESENCE_RUNNING) {
		logmessage(LOGNAME, "miniupnpd is already running; duplicate start skipped");
		return 0;
	}
	if (!miniupnpd_start_allowed(state)) {
		presence_error = miniupnpd_presence_error(state, scan_error);
		errno = presence_error;
		logmessage(LOGNAME,
			   "miniupnpd start aborted: process inventory is not ABSENT (errno %d)",
			   presence_error);
		return presence_error;
	}

	/*
	 * Protocol, security, presentation-port and mapping-range settings define
	 * the exposure boundary. Cleanup timers also participate in the published
	 * daemon configuration. Never substitute a permissive default on a backend
	 * error, malformed value or out-of-range policy.
	 */
	if ((read_status = miniupnpd_read_nvram_integer("upnp_proto", 0, 0, 2,
						       &i_proto_use)) != 0 ||
	    (read_status = miniupnpd_read_nvram_integer("upnp_secure", 0, 0, 1,
						       &i_upnp_secure)) != 0 ||
	    (read_status = miniupnpd_read_nvram_integer("http_lanport", 0, 0, 65535,
						       &i_http_lanport)) != 0 ||
	    (read_status = miniupnpd_read_nvram_integer("upnp_clean_min", 10, 1, 999,
						       &i_clean_min)) != 0 ||
	    (read_status = miniupnpd_read_nvram_integer("upnp_clean_int", 600, 0, 86400,
						       &i_clean_int)) != 0 ||
	    (read_status = miniupnpd_read_nvram_integer("upnp_iport_min", 21, 1, 65535,
						       &i_iports[0])) != 0 ||
	    (read_status = miniupnpd_read_nvram_integer("upnp_iport_max", 65535, 1, 65535,
						       &i_iports[1])) != 0 ||
	    (read_status = miniupnpd_read_nvram_integer("upnp_eport_min", 21, 1, 65535,
						       &i_eports[0])) != 0 ||
	    (read_status = miniupnpd_read_nvram_integer("upnp_eport_max", 65535, 1, 65535,
						       &i_eports[1])) != 0) {
		errno = read_status;
		logmessage(LOGNAME,
			   "miniupnpd start aborted: protocol/security/HTTP/port/cleanup policy is unreadable (status=%d)",
			   read_status);
		return read_status;
	}

	if (i_iports[0] > i_iports[1])
		i_iports[0] = i_iports[1];
	if (i_eports[0] > i_eports[1])
		i_eports[0] = i_eports[1];

	ret = get_wan_ifname(wan_ifname);
	if (ret != 0) {
		errno = ret;
		logmessage(LOGNAME, "miniupnpd start aborted: invalid WAN interface name (status=%d)",
			   ret);
		return ret;
	}

	/*
	 * These four fields form one LAN identity. Keep the NVRAM transaction
	 * open across every read so concurrent reconfiguration cannot mix epochs.
	 */
	if ((lan_identity_status = miniupnpd_lan_identity_snapshot(
		     lan_addr, sizeof(lan_addr),
		     lan_mask, sizeof(lan_mask),
		     lan_hwaddr, sizeof(lan_hwaddr),
		     lan_ifname, sizeof(lan_ifname))) != 0) {
		errno = lan_identity_status;
		logmessage(LOGNAME,
			   "miniupnpd start aborted: cannot read complete LAN identity (status=%d)",
			   lan_identity_status);
		return lan_identity_status;
	}
	if (!is_valid_ipv4(lan_addr) || !is_valid_ipv4(lan_mask) ||
	    !ipv4_netmask_is_contiguous(lan_mask)) {
		logmessage(LOGNAME, "miniupnpd start aborted: invalid LAN IPv4 address or non-contiguous netmask");
		errno = EINVAL;
		return EINVAL;
	}
	lan_status = miniupnpd_lan_interface_check_live(lan_ifname, lan_addr);
	if (lan_status != MINIUPNPD_LAN_INTERFACE_READY) {
		lan_identity_status = miniupnpd_lan_interface_status_error(lan_status);
		logmessage(LOGNAME,
			   "miniupnpd start aborted: live LAN interface %s is not ready (status=%d, errno=%d)",
			   lan_ifname, lan_status, lan_identity_status);
		return lan_identity_status;
	}
	ip2class(lan_addr, lan_mask, lan_class, sizeof(lan_class));
	lan_identity_status = miniupnpd_lan_hwaddr_status(lan_hwaddr, lan_mac);
	if (lan_identity_status != 0) {
		errno = lan_identity_status;
		logmessage(LOGNAME,
			   "miniupnpd start aborted: LAN hardware address is not a valid six-octet MAC (status=%d)",
			   lan_identity_status);
		return lan_identity_status;
	}

	if (miniupnpd_format_lan_url(lan_addr, i_http_lanport, var, sizeof(var)) != 0) {
		url_error = errno > 0 ? errno : EIO;
		logmessage(LOGNAME, "miniupnpd start aborted: cannot format LAN presentation URL (errno %d)",
			   url_error);
		return url_error;
	}
	lan_url = var;

	if (i_proto_use == 2) {
		proto_upnp = "yes";
		proto_npmp = "yes";
	} else if (i_proto_use == 1) {
		proto_upnp = "no";
		proto_npmp = "yes";
	} else {
		proto_upnp = "yes";
		proto_npmp = "no";
	}

	secured = i_upnp_secure ? "yes" : "no";

	memset(&config, 0, sizeof(config));
	config.wan_ifname = wan_ifname;
	config.lan_url = lan_url;
	config.proto_upnp = proto_upnp;
	config.proto_npmp = proto_npmp;
	config.secured = secured;
	config.lan_class = lan_class;
	config.clean_min = i_clean_min;
	config.clean_int = i_clean_int;
	config.iport_min = i_iports[0];
	config.iport_max = i_iports[1];
	config.eport_min = i_eports[0];
	config.eport_max = i_eports[1];
	memcpy(config.lan_mac, lan_mac, sizeof(config.lan_mac));

	{
		char *retained_stage_path = NULL;

		ret = miniupnpd_config_publish("/etc/miniupnpd.conf",
					       miniupnpd_write_config, &config,
					       &retained_stage_path);
		if (ret != 0) {
			if (retained_stage_path) {
				if (miniupnpd_config_file_remove(retained_stage_path) != 0)
					logmessage(LOGNAME,
						   "cannot remove failed MiniUPnP staging file '%s' (errno=%d)",
						   retained_stage_path, errno ? errno : EIO);
				free(retained_stage_path);
			}
			logmessage(LOGNAME, "miniupnpd configuration publication failed (status %d)", ret);
			return ret;
		}
	}

	state = miniupnpd_process_presence(&scan_error);
	if (state != PROCESS_PRESENCE_ABSENT) {
		presence_error = miniupnpd_presence_error(state, scan_error);
		if (presence_error == 0)
			presence_error = EBUSY;
		errno = presence_error;
		logmessage(LOGNAME,
			   "miniupnpd launch aborted: daemon appeared during configuration (state=%d, errno=%d)",
			   state, presence_error);
		return presence_error;
	}

	errno = 0;
	launch_status = eval("/usr/bin/miniupnpd");
	launch_errno = errno;
	start_status = miniupnpd_confirm_started(launch_status);
	if (start_status != 0) {
		/*
		 * eval() only reports the launcher result. The detached daemon may
		 * already be active even when the startup wait/inventory fails.
		 * Roll it back under the already-held MiniUPnP lifecycle lock.
		 */
		start_errno = launch_status != 0 ?
			rc_service_eval_failure_errno(launch_status, launch_errno) :
			rc_service_start_failure_errno(start_status, errno);
		/*
		 * The launcher can leave a child that becomes visible after the first
		 * stop/ABSENT sample. Keep the lifecycle lock across a bounded grace
		 * window and require stable, complete ABSENT observations before the
		 * failed-start caller is allowed to treat rollback as complete.
		 */
		(void)detached_daemon_start_rollback_with_grace_ops(
			start_errno, start_errno, miniupnpd_rollback_stop,
			miniupnpd_rollback_scan, miniupnpd_rollback_wait,
			NULL, 1U, 3U, &rollback_status, &rollback_presence,
			&rollback_scan_error);
		if (miniupnpd_failed_start_may_leave_daemon(rollback_presence)) {
			logmessage(LOGNAME,
				   "miniupnpd may remain active after failed start (start_status=%d, rollback_status=%d, state=%d, scan_error=%d)",
				   start_status, rollback_status, rollback_presence,
				   rollback_scan_error);
		} else if (rollback_status != 0) {
			logmessage(LOGNAME,
				   "miniupnpd is absent after failed-start rollback but stop reported status=%d",
				   rollback_status);
		}
		/* Rollback diagnostics must never replace the original start error. */
		errno = start_errno;
		ret = start_errno;
	} else {
		ret = 0;
	}
	return ret;
}

int
start_upnp(void)
{
	int lock_fd, status, lock_errno;

	lock_fd = miniupnpd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		lock_errno = errno > 0 ? errno : EIO;
		logmessage(LOGNAME, "cannot acquire miniupnpd lifecycle lock; refusing start (errno=%d)",
			   lock_errno);
		return miniupnpd_lock_failure_restore_errno(lock_errno);
	}
	status = start_upnp_locked();
	return miniupnpd_lifecycle_lock_finish(lock_fd, status, "start");
}

static int
stop_upnp_locked(void)
{
	char* svcs[] = { "miniupnpd", NULL };
	int ret, command_status, command_errno, failure_errno;
	int scan_error;
	enum process_presence state;

	errno = 0;
	command_status = kill_services(svcs, 3, 1);
	command_errno = errno;
	ret = command_status;
	state = miniupnpd_process_presence(&scan_error);
	if (ret == 0) {
		ret = miniupnpd_presence_error(state, scan_error);
		if (ret == 0)
			ret = miniupnpd_stop_policy_status(0,
						   state == PROCESS_PRESENCE_RUNNING);
	}
	if (ret != 0) {
		/* Keep the stop command's error ahead of the secondary inventory scan. */
		if (command_status != 0)
			failure_errno = miniupnpd_operation_errno(
				command_status, command_errno);
		else
			failure_errno = miniupnpd_operation_errno(ret, errno);
		logmessage(LOGNAME, "miniupnpd did not stop cleanly (status %d)", ret);
		errno = failure_errno;
	}

	return ret;
}

int
stop_upnp(void)
{
	int lock_fd, status, lock_errno;

	lock_fd = miniupnpd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		lock_errno = errno > 0 ? errno : EIO;
		logmessage(LOGNAME, "cannot acquire miniupnpd lifecycle lock; refusing stop (errno=%d)",
			   lock_errno);
		return miniupnpd_lock_failure_restore_errno(lock_errno);
	}
	status = stop_upnp_locked();
	return miniupnpd_lifecycle_lock_finish(lock_fd, status, "stop");
}

static int
check_upnp_wanif_changed_locked(char *wan_ifname)
{
	char requested_wan_ifname[IFNAMSIZ];
	char active_wan_ifname[IFNAMSIZ];
	char checked_active_wan_ifname[IFNAMSIZ];
	int scan_error;
	int presence_error;
	int ifname_status;
	int should_stop = 0;
	enum process_presence state;

	state = miniupnpd_process_presence(&scan_error);
	presence_error = miniupnpd_presence_error(state, scan_error);
	if (presence_error != 0) {
		errno = presence_error;
		logmessage(LOGNAME, "UPnP WAN transition aborted: process inventory unknown (errno %d)",
			   presence_error);
		return presence_error;
	}
	if (state == PROCESS_PRESENCE_ABSENT)
		return 0;

	/*
	 * A failed NVRAM read is not evidence that the WAN interface changed.
	 * Keep the running daemon until both interface identities can be verified.
	 */
	ifname_status = wan_ifname_copy(requested_wan_ifname,
					 sizeof(requested_wan_ifname), wan_ifname);
	if (ifname_status == 0)
		ifname_status = get_wan_unit_value_copy_status(
			0, "ifname_t", active_wan_ifname, sizeof(active_wan_ifname));
	if (ifname_status == 0)
		ifname_status = wan_ifname_copy(checked_active_wan_ifname,
						 sizeof(checked_active_wan_ifname),
						 active_wan_ifname);
	ifname_status = miniupnpd_wanif_change_decide(
		ifname_status, requested_wan_ifname, checked_active_wan_ifname,
		&should_stop);
	if (ifname_status != 0) {
		errno = ifname_status;
		logmessage(LOGNAME,
			   "UPnP WAN transition aborted: cannot verify active WAN interface (status=%d); keeping daemon active",
			   ifname_status);
		return ifname_status;
	}

	if (should_stop)
		return stop_upnp_locked();

	return 0;
}

int
check_upnp_wanif_changed(char *wan_ifname)
{
	int lock_fd, status, lock_errno;

	lock_fd = miniupnpd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		lock_errno = errno > 0 ? errno : EIO;
		logmessage(LOGNAME, "cannot acquire miniupnpd lifecycle lock; refusing WAN check (errno=%d)",
			   lock_errno);
		return miniupnpd_lock_failure_restore_errno(lock_errno);
	}
	status = check_upnp_wanif_changed_locked(wan_ifname);
	return miniupnpd_lifecycle_lock_finish(lock_fd, status, "WAN check");
}

static int
update_upnp_locked(int allow_start)
{
	struct process_snapshot snapshot;
	enum process_presence state;
	enum miniupnpd_daemon_action action;
	int scan_error;
	int result;
	int saved_errno;
	int service_policy_status, should_stop;
	int lease_file_status, lease_file_exists = 0;

	state = process_inventory_scan("miniupnpd", &snapshot);
	action = miniupnpd_action_for_presence(state, allow_start);
	if (action == MINIUPNPD_DAEMON_ABORT) {
		scan_error = snapshot.error > 0 ? snapshot.error : EIO;
		process_snapshot_release(&snapshot);
		saved_errno = miniupnpd_presence_error(state, scan_error);
		errno = saved_errno;
		logmessage(LOGNAME,
			   "UPnP update aborted: process inventory unknown (errno %d)",
			   saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return saved_errno;
	}
	if (action == MINIUPNPD_DAEMON_SKIP) {
		process_snapshot_release(&snapshot);
		logmessage(LOGNAME,
			   "UPnP update skipped: daemon is absent and automatic start is not permitted");
		return 0;
	}
	if (action == MINIUPNPD_DAEMON_START) {
		process_snapshot_release(&snapshot);
		return start_upnp_locked();
	}

	service_policy_status = services_upnp_start_authorization_status();
	if (service_policy_status != 0) {
		if (state != PROCESS_PRESENCE_RUNNING) {
			process_snapshot_release(&snapshot);
			errno = miniupnpd_presence_error(state, EIO);
			return errno;
		}
		process_snapshot_release(&snapshot);
		result = stop_upnp_locked();
		if (result != 0)
			return result;
		errno = service_policy_status;
		logmessage(LOGNAME,
			   "UPnP update refused and daemon stopped because boot firewall/WAN authorization was denied (status=%d)",
			   service_policy_status);
		rc_service_lifecycle_restore_errno(service_policy_status);
		return service_policy_status;
	}

	service_policy_status = miniupnpd_read_stop_policy(&should_stop);
	if (service_policy_status != 0) {
		process_snapshot_release(&snapshot);
		errno = service_policy_status;
		logmessage(LOGNAME,
			   "UPnP update aborted: service configuration is unreadable; daemon remains active (errno=%d)",
			   service_policy_status);
		rc_service_lifecycle_restore_errno(service_policy_status);
		return service_policy_status;
	}
	if (should_stop) {
		process_snapshot_release(&snapshot);
		return stop_upnp_locked();
	}

	/* Refresh firewall-resident pinholes and replay persistent v4 NAT leases. */
	lease_file_status = check_if_file_exist_status(
		UPNPD_LEASE_FILE, &lease_file_exists);
	if (lease_file_status != 0) {
		if (lease_file_status < 0)
			lease_file_status = errno > 0 ? errno : EIO;
		process_snapshot_release(&snapshot);
		errno = lease_file_status;
		logmessage(LOGNAME,
			   "UPnP mapping reload aborted: cannot inspect lease file (errno=%d); keeping existing mappings",
			   lease_file_status);
		rc_service_lifecycle_restore_errno(lease_file_status);
		return lease_file_status;
	}
	if (!lease_file_exists)
		logmessage(LOGNAME,
			   "UPnP lease file is absent; still requesting IPv6 pinhole firewall refresh");

	result = miniupnpd_signal_snapshot(&snapshot, SIGUSR1,
					   miniupnpd_validate_identity,
					   miniupnpd_send_signal, NULL);
	saved_errno = errno;
	process_snapshot_release(&snapshot);
	if (result != 0) {
		saved_errno = saved_errno ? saved_errno : EIO;
		errno = saved_errno;
		logmessage(LOGNAME, "miniupnpd mapping reload signal failed (errno %d)", saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}

	return 0;
}

/*
 * Keep MiniUPnP's dynamic NAT chains coherent with a firewall table rebuild.
 * Serialize the complete rebuild and post-restore lease refresh with daemon
 * start/stop/update operations. If procfs cannot establish whether the daemon
 * is active, do not flush its live mappings.
 */
int
restart_firewall_with_upnp_lifecycle_lock_status(int *firewall_rules_status_out)
{
	int lock_fd, lock_errno;
	int scan_error = 0;
	int preflight_status;
	int firewall_status;
	int upnp_status;
	int upnp_errno = 0;
	int saved_errno = 0;
	int vpn_revoke_status = 0, vpn_revoke_errno = 0;
	int vpn_grant_status = 0, vpn_grant_errno = 0;
	int firewall_errno = 0;
	int status;
	int is_ap_mode = 0;
	int mode_status, mode_errno = 0;
	int router_mode = 0;
	enum process_presence presence;

	if (firewall_rules_status_out)
		*firewall_rules_status_out = EIO;
	lock_fd = miniupnpd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		lock_errno = errno > 0 ? errno : EIO;
		logmessage(LOGNAME,
			   "cannot acquire miniupnpd lifecycle lock; refusing firewall restart (errno=%d)",
			   lock_errno);
		if (firewall_rules_status_out)
			*firewall_rules_status_out = lock_errno;
		return miniupnpd_lock_failure_restore_errno(lock_errno);
	}

	errno = 0;
	mode_status = get_ap_mode_status(&is_ap_mode);
	mode_errno = errno;
	mode_status = rc_upnp_firewall_restart_router_mode_status(
		mode_status, is_ap_mode, &router_mode);
	if (mode_status != 0 || !router_mode) {
		/* Close both listener gates before mode-denial containment. */
		services_set_upnp_runtime_start_allowed(0);
		errno = 0;
		vpn_revoke_status = services_set_vpn_server_runtime_start_allowed(0);
		vpn_revoke_errno = rc_service_start_status_errno(
			vpn_revoke_status, errno);
		if (mode_status != 0)
			logmessage(LOGNAME,
				   "cannot verify AP/router mode during UPnP firewall restart (status=%d errno=%d); attempting containment",
				   mode_status, mode_errno);
		firewall_status = mode_status;
		if (firewall_rules_status_out)
			*firewall_rules_status_out = firewall_status;
		if (firewall_status != 0)
			saved_errno = mode_errno > 0 ? mode_errno :
				(firewall_status > 0 ? firewall_status : EIO);
		errno = 0;
		upnp_status = rc_upnp_firewall_restart_stop_if_not_router_mode(
			router_mode, stop_upnp_locked);
		upnp_errno = errno;
		if (upnp_status != 0)
			logmessage(LOGNAME,
				   "UPnP containment failed while router mode was denied or unreadable (status=%d)",
				   upnp_status);
		status = rc_service_start_status_with_errno(
			firewall_status, vpn_revoke_status, vpn_revoke_errno);
		status = rc_service_start_status_with_errno(
			status, upnp_status, upnp_errno);
		if (firewall_status != 0)
			errno = saved_errno;
		else if (vpn_revoke_status != 0)
			errno = vpn_revoke_errno;
		else if (upnp_status != 0)
			errno = upnp_errno;
		return miniupnpd_lifecycle_lock_finish(
			lock_fd, status, "firewall restart mode preflight");
	}

	presence = miniupnpd_process_presence(&scan_error);
	preflight_status = miniupnpd_firewall_restart_preflight_status(
		presence, scan_error);
	if (preflight_status != 0) {
		if (firewall_rules_status_out)
			*firewall_rules_status_out = preflight_status;
		errno = preflight_status;
		logmessage(LOGNAME,
			   "firewall restart aborted before table restore: miniupnpd process inventory is not trustworthy (state=%d, errno=%d); preserving existing UPnP mappings",
			   presence, preflight_status);
		return miniupnpd_lifecycle_lock_finish(
			lock_fd, preflight_status, "firewall restart preflight");
	}

	/* Suppress new remote listeners until the ruleset is fully restored. */
	services_set_upnp_runtime_start_allowed(0);
	errno = 0;
	vpn_revoke_status = services_set_vpn_server_runtime_start_allowed(0);
	vpn_revoke_errno = rc_service_start_status_errno(
		vpn_revoke_status, errno);
	errno = 0;
	firewall_status = restart_firewall_rules(&router_mode);
	firewall_errno = rc_service_start_status_errno(firewall_status, errno);
	services_set_upnp_runtime_start_allowed(
		router_mode == 1 && firewall_status == 0);
	errno = 0;
	vpn_grant_status = services_set_vpn_server_runtime_start_allowed(
		router_mode == 1 && firewall_status == 0 && vpn_revoke_status == 0);
	vpn_grant_errno = rc_service_start_status_errno(vpn_grant_status, errno);
	if (firewall_rules_status_out)
		*firewall_rules_status_out = firewall_status;
	if (firewall_status != 0)
		saved_errno = errno ? errno : firewall_status;
	if (!router_mode) {
		/* AP mode and unreadable mode both revoke UPnP under the lifecycle lock. */
		errno = 0;
		upnp_status = rc_upnp_firewall_restart_stop_if_not_router_mode(
			router_mode, stop_upnp_locked);
		upnp_errno = errno;
		if (upnp_status != 0)
			logmessage(LOGNAME,
				   "UPnP containment failed after AP/unknown-mode firewall refresh (status=%d)",
				   upnp_status);
		status = rc_first_service_start_status(
			vpn_revoke_status, rc_first_service_start_status(
				firewall_status, rc_first_service_start_status(
					vpn_grant_status, upnp_status)));
		if (vpn_revoke_status != 0)
			errno = vpn_revoke_errno;
		else if (firewall_status != 0)
			errno = firewall_errno;
		else if (vpn_grant_status != 0)
			errno = vpn_grant_errno;
		else if (upnp_status != 0)
			errno = upnp_errno;
		return miniupnpd_lifecycle_lock_finish(
			lock_fd, status, "firewall restart");
	}

	/* Never launch MiniUPnP after a partial firewall restore. */
	upnp_status = firewall_status == 0 ?
		update_upnp_locked(1) : update_upnp_locked(0);
	if (upnp_status != 0)
		logmessage(LOGNAME,
			   "UPnP forward refresh incomplete after firewall restart (status=%d)",
			   upnp_status);

	if (firewall_status != 0)
		logmessage(LOGNAME, "Firewall rule refresh incomplete (status=%d)",
			   firewall_status);
	status = rc_first_service_start_status(
		vpn_revoke_status, rc_first_service_start_status(
			firewall_status, rc_first_service_start_status(
				vpn_grant_status, upnp_status)));
	if (vpn_revoke_status != 0)
		errno = vpn_revoke_errno;
	else if (firewall_status != 0)
		errno = firewall_errno;
	else if (vpn_grant_status != 0)
		errno = vpn_grant_errno;
	else if (upnp_status != 0)
		errno = upnp_errno;
	return miniupnpd_lifecycle_lock_finish(
		lock_fd, status, "firewall restart");
}

int
restart_firewall_with_upnp_lifecycle_lock(void)
{
	return restart_firewall_with_upnp_lifecycle_lock_status(NULL);
}

static int
update_upnp_with_start_policy(int allow_start)
{
	int lock_fd, status, lock_errno;

	if (allow_start != 0 && allow_start != 1) {
		errno = EINVAL;
		return EINVAL;
	}
	lock_fd = miniupnpd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		lock_errno = errno > 0 ? errno : EIO;
		logmessage(LOGNAME, "cannot acquire miniupnpd lifecycle lock; refusing update (errno=%d)",
			   lock_errno);
		return miniupnpd_lock_failure_restore_errno(lock_errno);
	}
	status = update_upnp_locked(allow_start);
	return miniupnpd_lifecycle_lock_finish(
		lock_fd, status, allow_start ? "update" : "no-start update");
}

int
update_upnp(void)
{
	return update_upnp_with_start_policy(1);
}

int
update_upnp_no_start(void)
{
	return update_upnp_with_start_policy(0);
}

static int
restart_firewall_locked(void)
{
	int router_mode = 0;
	int firewall_status, firewall_errno = 0;
	int vpn_revoke_status, vpn_revoke_errno;
	int vpn_grant_status, vpn_grant_errno;
	int upnp_status, upnp_errno;
	int status;

	/* Suppress new remote listeners until the ruleset is fully restored. */
	services_set_upnp_runtime_start_allowed(0);
	errno = 0;
	vpn_revoke_status = services_set_vpn_server_runtime_start_allowed(0);
	vpn_revoke_errno = rc_service_start_status_errno(
		vpn_revoke_status, errno);
	errno = 0;
	firewall_status = restart_firewall_rules(&router_mode);
	firewall_errno = rc_service_start_status_errno(firewall_status, errno);
	services_set_upnp_runtime_start_allowed(
		router_mode == 1 && firewall_status == 0);
	errno = 0;
	vpn_grant_status = services_set_vpn_server_runtime_start_allowed(
		router_mode == 1 && firewall_status == 0 && vpn_revoke_status == 0);
	vpn_grant_errno = rc_service_start_status_errno(vpn_grant_status, errno);
	errno = 0;
	upnp_status = rc_upnp_restart_after_firewall_locked(
		firewall_status, router_mode, start_upnp_locked);
	upnp_errno = rc_service_start_status_errno(upnp_status, errno);
	status = rc_first_service_start_status(
		vpn_revoke_status, rc_first_service_start_status(
			firewall_status, rc_first_service_start_status(
				vpn_grant_status, upnp_status)));
	if (vpn_revoke_status != 0)
		errno = vpn_revoke_errno;
	else if (firewall_status != 0)
		errno = firewall_errno;
	else if (vpn_grant_status != 0)
		errno = vpn_grant_errno;
	else if (upnp_status != 0)
		errno = upnp_errno;
	return status;
}

int
restart_upnp(void)
{
	int lock_fd, ret, lock_errno;

	lock_fd = miniupnpd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		lock_errno = errno > 0 ? errno : EIO;
		logmessage(LOGNAME, "cannot acquire miniupnpd lifecycle lock; refusing restart (errno=%d)",
			   lock_errno);
		return miniupnpd_lock_failure_restore_errno(lock_errno);
	}
	ret = rc_upnp_restart_run_with_preflight(
		miniupnpd_restart_preflight_locked,
		stop_upnp_locked, restart_firewall_locked);
	if (ret != 0)
		logmessage(LOGNAME, "MiniUPnP restart sequence did not complete (status=%d)", ret);
	return miniupnpd_lifecycle_lock_finish(lock_fd, ret, "restart");
}

///////////////////////////////////////////////////////////////////////
// inadyn
///////////////////////////////////////////////////////////////////////

int
ddns_updated_main(int argc, char *argv[])
{
	int restart_status;
	int scan_error = 0;
	enum process_presence dnsmasq_presence;
	enum dnsmasq_ddns_cache_purge_action cache_action;

	/* The cache purge is best effort; do not fail the DDNS update callback. */
	if (getenv("INADYN_IP")) {
		dnsmasq_presence = dnsmasq_process_presence(&scan_error);
		cache_action = dnsmasq_ddns_cache_purge_action_for_presence(dnsmasq_presence);
		if (cache_action == DNSMASQ_DDNS_CACHE_PURGE_RESTART) {
			restart_status = restart_dns();
			if (restart_status != 0)
				logmessage(LOGNAME, "DDNS update completed but DNSMasq cache purge failed (status=%d)",
					   restart_status);
		} else if (cache_action == DNSMASQ_DDNS_CACHE_PURGE_UNKNOWN) {
			logmessage(LOGNAME,
				   "skipping DNSMasq cache purge after DDNS update because process state is unknown (scan_error=%d)",
				   scan_error ? scan_error : EIO);
		}
	}

	return 0;
}


static enum process_presence
inadyn_process_inventory_scan(struct process_snapshot *snapshot);
static enum process_presence
inadyn_validate_identity(void *context,
			 const struct process_identity *identity);
static enum process_presence
inadyn_lifecycle_scan(void *context, const char *service_name,
			     struct process_snapshot *snapshot);
static enum process_presence
inadyn_lifecycle_validate(void *context, const char *service_name,
				  const struct process_identity *identity);
static int
inadyn_lifecycle_send_signal(void *context,
			     const struct process_identity *identity,
			     int signal_number);
static int
inadyn_lifecycle_sleep(void *context, unsigned int seconds);

static const struct service_lifecycle_ops inadyn_service_lifecycle_ops = {
	inadyn_lifecycle_scan,
	inadyn_lifecycle_validate,
	inadyn_lifecycle_send_signal,
	inadyn_lifecycle_sleep,
	NULL
};

static int
stop_ddns_locked(void)
{
	char* svcs[] = { "inadyn", NULL };
	enum service_lifecycle_result result;
	int saved_errno;

	errno = 0;
	result = service_lifecycle_stop(svcs, 3, 1,
				       &inadyn_service_lifecycle_ops, NULL);
	saved_errno = service_lifecycle_result_errno(result, errno);
	if (result != SERVICE_LIFECYCLE_STOPPED) {
		logmessage(LOGNAME,
			   "identity-bound Inadyn stop incomplete (status=%d)",
			   result);
		rc_service_lifecycle_restore_errno(saved_errno);
	}
	return (int)result;
}

static int
inadyn_lifecycle_lock_acquire_status(const char *operation, int *lock_fd)
{
	*lock_fd = inadyn_lifecycle_lock_acquire();
	if (*lock_fd >= 0)
		return 0;
	{
		int lock_error = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot acquire Inadyn %s lifecycle lock (status=%d)",
			   operation, lock_error);
		rc_service_lifecycle_restore_errno(lock_error);
		return lock_error;
	}
}

static int
inadyn_lifecycle_lock_finish(int lock_fd, int operation_status,
			     const char *operation)
{
	int saved_errno = operation_status == 0 ? 0 :
		(operation_status > 0 ? operation_status :
		 (errno > 0 ? errno : EIO));

	if (inadyn_lifecycle_lock_release(lock_fd) != 0) {
		int release_error = errno ? errno : EIO;
		logmessage(LOGNAME, "Inadyn %s lifecycle lock release failed (status=%d)",
			   operation, release_error);
		if (operation_status == 0) {
			operation_status = release_error;
			saved_errno = release_error;
		}
	}
	errno = saved_errno;
	return operation_status;
}

int
stop_ddns(void)
{
	int lock_fd, lock_status, status;
	lock_status = inadyn_lifecycle_lock_acquire_status("stop", &lock_fd);
	if (lock_status != 0)
		return lock_status;
	status = stop_ddns_locked();
	return inadyn_lifecycle_lock_finish(lock_fd, status, "stop");
}

static int start_ddns_locked(int clear_cache);

static int
inadyn_restart_read_ap_mode(void *context, int *ap_mode)
{
	int status;

	(void)context;
	status = get_ap_mode_status(ap_mode);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "DDNS restart skipped because AP/router mode cannot be verified (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
	}
	return status;
}

static int
inadyn_restart_read_enabled(void *context, int *enabled)
{
	int api_result, saved_errno, status;
	char *value = NULL;

	(void)context;
	if (!enabled) {
		errno = EINVAL;
		return EINVAL;
	}
	errno = 0;
	api_result = nvram_get_checked("ddns_enable_x", &value);
	saved_errno = errno;
	status = inadyn_ddns_enabled_status(api_result, saved_errno,
					    value, enabled);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "DDNS restart skipped because enable state cannot be read (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
	}
	return status;
}

/*
 * Keep selector reads and the selected stop/start under one Inadyn lifecycle
 * lock. Otherwise a stale disabled/AP decision can stop a newly-enabled client.
 */
int
restart_ddns(void)
{
	int lock_fd, lock_status, status;

	lock_status = inadyn_lifecycle_lock_acquire_status("restart", &lock_fd);
	if (lock_status != 0)
		return lock_status;
	status = rc_ddns_restart_checked(inadyn_restart_read_ap_mode,
					 inadyn_restart_read_enabled,
					 start_ddns_locked, stop_ddns_locked, NULL);
	return inadyn_lifecycle_lock_finish(lock_fd, status, "restart");
}


static const struct inadyn_system_t {
	const char *alias;
	const char *system;
} inadyn_systems[] = {
	{ "WWW.DYNDNS.ORG",       "default@dyndns.org"         },
	{ "WWW.ZONEEDIT.COM",     "default@zoneedit.com"       },
	{ "WWW.EASYDNS.COM",      "default@easydns.com"        },
	{ "WWW.NO-IP.COM",        "default@no-ip.com"          },
	{ "WWW.DNSOMATIC.COM",    "default@dnsomatic.com"      },
	{ "WWW.DNSEXIT.COM",      "default@dnsexit.com"        },
	{ "WWW.CHANGEIP.COM",     "default@changeip.com"       },
	{ "WWW.SITELUTIONS.COM",  "default@sitelutions.com"    },
	{ "WWW.DHIS.ORG",         "default@dhis.org"           },
	{ "WWW.DUCKDNS.ORG",      "default@duckdns.org"        },
	{ "WWW.OVH.COM",          "default@ovh.com"            },
	{ "WWW.LOOPIA.COM",       "default@loopia.com"         },
	{ "WWW.DUIADNS.NET",      "default@duiadns.net"        },
	{ "WWW.TUNNELBROKER.NET", "default@tunnelbroker.net"   },
	{ "DNS.HE.NET",           "dyndns@he.net"              },
	{ "DDNSS.DE",             "default@ddnss.de"           },
	{ "HOMESERVER.GIRA.DE",   "default@gira.de"            },
	{ "DOMAINS.GOOGLE.COM",   "default@domains.google.com" },
	{ "IPV4.DYNV6.COM",       "default@ipv4.dynv6.com"     },
	{ "DYNV6.COM",            "default@dynv6.com"          },
	{ "TB.NETASSIST.UA",      "ipv6tb@netassist.ua"        },
	{ "IPV4.NSUPDATE.INFO",   "ipv4@nsupdate.info"         },
	{ "FREEDNS.AFRAID.ORG",   "default@freedns.afraid.org" },
	{ "FREEMYIP.COM",         "default@freemyip.com"       },
	{ "SPDYN.DE",             "default@spdyn.de"           },
	{ "WWW.STRATO.DE",        "default@strato.com"         },
	{ "CLOUDXNS.NET",         "default@cloudxns.net"       },
	{ "3322.ORG",             "dyndns@3322.org"            },
	{ "DNSPOD.CN",            "default@dnspod.cn"          },
	{ "DYNU.COM",             "default@dynu.com"           },
	{ "SELFHOST.DE",          "default@selfhost.de"        },
	{ "PDD.YANDEX.RU",        "default@pdd.yandex.ru"      },
	{ "CLOUDFLARE.COM",       "default@cloudflare.com"     },
	{ "ORAY.COM",             "default@oray.com"           },
	{ "CUSTOM",               "custom"                     },
	{ NULL, NULL }
};

static const struct _inadyn_checkip_url {
	const char* server;
	const char* path;
	bool  ssl;
} checkip_urls[] = {
	{ "",                         ""      , false },
	{ "checkip.dyndns.org",       "/"     , false },	/* v4 only */
	{ "checkip.dyndns.org:8245",  "/"     , false },	/* v4 only */
	{ "ip.dnsexit.com",           "/"     , false },	/* v4 only */
	{ "ip.changeip.com",          "/"     , true  },	/* v4 only */
	{ "myip.dnsomatic.com",       "/"     , true  },	/* v4 only */
	{ "ip1.dynupdate.no-ip.com",  "/"     , false },	/* v4 only */
	{ "checkip.dns.he.net",       "/"     , true  },	/* dual stack */
	{ "checkip.two-dns.de",       "/"     , false },	/* v4 only */
	{ "ip.3322.net",              "/"     , false },	/* v4 only */
	{ "myip.ipip.net",            "/s"    , true  },	/* v4 only */
	{ "api.myip.la",              "/"     , true  },	/* dual stack */
	{ "ipv4.wtfismyip.com",       "/text" , true  },
	{ "ipv6.wtfismyip.com",       "/text" , true  },
	{ "ipv4.nsupdate.info",       "/myip" , true  },
	{ "ipv6.nsupdate.info",       "/myip" , true  },
	{ "api-ipv4.ip.sb",           "/ip"   , true  },
	{ "api-ipv6.ip.sb",           "/ip"   , true  },
	{ "v4.ident.me",              "/"     , true  },
	{ "v6.ident.me",              "/"     , true  },
	{ "api4.my-ip.io",            "/ip"   , true  },
	{ "api6.my-ip.io",            "/ip"   , true  },
	{ "api.ipify.org",            "/"     , true  },
	{ "api6.ipify.org",           "/"     , true  },
	{ "ipv4.duiadns.net",         "/"     , true  },
	{ "ipv6.duiadns.net",         "/"     , true  },
	{ "checkip4.spdyn.de",        "/"     , false },
	{ "checkip6.spdyn.de",        "/"     , false },
	{ "v4.ipv6-test.com",         "/api/myip.php", true },
	{ "v6.ipv6-test.com",         "/api/myip.php", true },
};

static const char *
get_inadyn_system(const char *alias)
{
	const struct inadyn_system_t *inadyn;
	const char *system = NULL;

	for (inadyn = &inadyn_systems[0]; inadyn->alias; inadyn++) {
		if (strcmp(alias, inadyn->alias) == 0) {
			system = inadyn->system;
			break;
		}
	}

	return system;
}

enum inadyn_config_nvram_field {
	INADYN_CFG_DDNS_PERIOD = 0,
	INADYN_CFG_DDNS_FORCED,
	INADYN_CFG_DDNS_SOURCE,
	INADYN_CFG_DDNS_IPV6,
	INADYN_CFG_DDNS_SSL,
	INADYN_CFG_DDNS_WILDCARD,
	INADYN_CFG_DDNS2_SSL,
	INADYN_CFG_DDNS2_WILDCARD,
	INADYN_CFG_DDNS_CHECKIP,
	INADYN_CFG_DDNS2_CHECKIP,
	INADYN_CFG_DDNS_SERVER,
	INADYN_CFG_DDNS_HOSTNAME,
	INADYN_CFG_DDNS_HOSTNAME2,
	INADYN_CFG_DDNS_HOSTNAME3,
	INADYN_CFG_DDNS_USERNAME,
	INADYN_CFG_DDNS_PASSWORD,
	INADYN_CFG_DDNS_CUSTOM_SERVER,
	INADYN_CFG_DDNS_CUSTOM_URL,
	INADYN_CFG_DDNS2_SERVER,
	INADYN_CFG_DDNS2_HOSTNAME,
	INADYN_CFG_DDNS2_USERNAME,
	INADYN_CFG_DDNS2_PASSWORD,
	INADYN_CFG_MAN_IFNAME,
	INADYN_CFG_FIELD_COUNT
};

#define INADYN_CONFIG_VALUE_SIZE (NVRAM_MAX_VALUE_LEN + 1)

static const char *const inadyn_config_nvram_names[INADYN_CFG_FIELD_COUNT] = {
	"ddns_period", "ddns_forced", "ddns_source", "ddns_ipv6",
	"ddns_ssl", "ddns_wildcard_x", "ddns2_ssl", "ddns2_wildcard_x",
	"ddns_checkip", "ddns2_checkip", "ddns_server_x", "ddns_hostname_x",
	"ddns_hostname2_x", "ddns_hostname3_x", "ddns_username_x",
	"ddns_passwd_x", "ddns_cst_svr", "ddns_cst_url", "ddns2_server",
	"ddns2_hname", "ddns2_user", "ddns2_pass",
	"wan0_ifname"
};

static int
inadyn_nvram_snapshot_begin(void *context)
{
	return nvram_transaction_begin((struct nvram_transaction *)context);
}

static int
inadyn_nvram_snapshot_get(void *context, const char *name, char **value)
{
	return nvram_transaction_get((struct nvram_transaction *)context,
				     name, value);
}

static int
inadyn_nvram_snapshot_end(void *context)
{
	return nvram_transaction_end((struct nvram_transaction *)context);
}

/*
 * Read the management interface only when DDNS uses the MAN address source.
 * The selector and interface name must come from the same locked NVRAM
 * generation; get_man_ifname() uses nvram_safe_get() and hides backend errors.
 */
static int
inadyn_config_nvram_snapshot_read(char **config_value)
{
	struct nvram_transaction transaction;
	size_t field_index;
	int begin_result, begin_errno, status, end_result, end_errno, end_status;
	int ddns_source = 0;

	if (!config_value)
		return EINVAL;
	for (field_index = 0; field_index < INADYN_CFG_FIELD_COUNT; field_index++) {
		if (!config_value[field_index])
			return EINVAL;
		config_value[field_index][0] = '\0';
	}

	memset(&transaction, 0, sizeof(transaction));
	transaction.lock_fd = -1;
	errno = 0;
	begin_result = inadyn_nvram_snapshot_begin(&transaction);
	begin_errno = errno;
	status = rc_wan_nvram_write_status(begin_result, begin_errno);
	if (status != 0) {
		errno = status;
		return status;
	}

	for (field_index = 0; field_index < INADYN_CFG_FIELD_COUNT; field_index++) {
		if (field_index == INADYN_CFG_MAN_IFNAME)
			continue;
		status = rc_wan_nvram_copy_value(
			inadyn_nvram_snapshot_get, &transaction,
			inadyn_config_nvram_names[field_index],
			config_value[field_index], INADYN_CONFIG_VALUE_SIZE);
		if (status != 0)
			break;
	}

	if (status == 0)
		status = inadyn_config_file_read_integer_status(
			1, 0, config_value[INADYN_CFG_DDNS_SOURCE], 0, 0, 2,
			&ddns_source);
	if (status == 0 && ddns_source == 2) {
		status = rc_wan_nvram_copy_value(
			inadyn_nvram_snapshot_get, &transaction,
			inadyn_config_nvram_names[INADYN_CFG_MAN_IFNAME],
			config_value[INADYN_CFG_MAN_IFNAME],
			INADYN_CONFIG_VALUE_SIZE);
	}

	errno = 0;
	end_result = inadyn_nvram_snapshot_end(&transaction);
	end_errno = errno;
	end_status = rc_wan_nvram_write_status(end_result, end_errno);
	if (status == 0)
		status = end_status;

	if (status != 0) {
		for (field_index = 0; field_index < INADYN_CFG_FIELD_COUNT; field_index++)
			config_value[field_index][0] = '\0';
		errno = status;
	}
	return status;
}

static int
inadyn_parse_config_integer(const char *name, const char *value,
			    int default_value, int minimum, int maximum,
			    int *result)
{
	int status;

	status = inadyn_config_file_read_integer_status(
		1, 0, value, default_value, minimum, maximum, result);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot validate Inadyn option %s (status=%d)",
			   name, status);
		errno = status;
	}
	return status;
}

static int
write_inadyn_conf(const char *conf_file)
{
	FILE *fp = NULL;
	char staged_path[PATH_MAX] = { 0 };
	char *config_storage;
	char *config_value[INADYN_CFG_FIELD_COUNT];
	size_t field_index;
	int saved_errno = 0, interface_status, read_status, user_config_status;
	int i_max, i_ddns_source, i_ddns_period, i_ddns_forced, i_ddns_ipv6;
	int i_ddns1_ssl, i_ddns1_checkip, i_ddns1_wildcard;
	int i_ddns2_ssl, i_ddns2_checkip, i_ddns2_wildcard;
	char *ddns1_hname[3], *ddns1_user, *ddns1_pass, *ddns1_svr, *ddns1_url;
	char *ddns2_hname,    *ddns2_user, *ddns2_pass;
	const char *ddns1_svc, *ddns2_svc;
	char wan_ifname[16];

	config_storage = (char *)calloc(INADYN_CFG_FIELD_COUNT,
					INADYN_CONFIG_VALUE_SIZE);
	if (!config_storage) {
		errno = ENOMEM;
		logmessage(LOGNAME, "cannot allocate Inadyn NVRAM snapshot");
		return 0;
	}
	for (field_index = 0; field_index < INADYN_CFG_FIELD_COUNT; field_index++)
		config_value[field_index] = config_storage +
			field_index * INADYN_CONFIG_VALUE_SIZE;
	read_status = inadyn_config_nvram_snapshot_read(config_value);
	if (read_status != 0) {
		saved_errno = read_status;
		logmessage(LOGNAME,
			   "cannot snapshot Inadyn configuration NVRAM (status=%d)",
			   saved_errno);
		goto failed;
	}

	/* Parse every numeric option from one copied NVRAM generation. */
	if ((read_status = inadyn_parse_config_integer("ddns_period",
			config_value[INADYN_CFG_DDNS_PERIOD], 0, INT_MIN, INT_MAX,
			&i_ddns_period)) != 0 ||
	    (read_status = inadyn_parse_config_integer("ddns_forced",
			config_value[INADYN_CFG_DDNS_FORCED], 0, INT_MIN, INT_MAX,
			&i_ddns_forced)) != 0 ||
	    (read_status = inadyn_parse_config_integer("ddns_source",
			config_value[INADYN_CFG_DDNS_SOURCE], 0, 0, 2,
			&i_ddns_source)) != 0 ||
	    (read_status = inadyn_parse_config_integer("ddns_ipv6",
			config_value[INADYN_CFG_DDNS_IPV6], 0, 0, 1,
			&i_ddns_ipv6)) != 0 ||
	    (read_status = inadyn_parse_config_integer("ddns_ssl",
			config_value[INADYN_CFG_DDNS_SSL], 0, 0, 1,
			&i_ddns1_ssl)) != 0 ||
	    (read_status = inadyn_parse_config_integer("ddns_wildcard_x",
			config_value[INADYN_CFG_DDNS_WILDCARD], 0, 0, 1,
			&i_ddns1_wildcard)) != 0 ||
	    (read_status = inadyn_parse_config_integer("ddns2_ssl",
			config_value[INADYN_CFG_DDNS2_SSL], 0, 0, 1,
			&i_ddns2_ssl)) != 0 ||
	    (read_status = inadyn_parse_config_integer("ddns2_wildcard_x",
			config_value[INADYN_CFG_DDNS2_WILDCARD], 0, 0, 1,
			&i_ddns2_wildcard)) != 0) {
		saved_errno = read_status;
		goto failed;
	}

	if (i_ddns_period < 0 || i_ddns_period > 72)
		i_ddns_period = 24;
	i_ddns_period *= 3600;
	if (i_ddns_period < 600)
		i_ddns_period = 600; // 10 min
	if (i_ddns_forced < 3 || i_ddns_forced > 50)
		i_ddns_forced = 10;
	i_ddns_forced *= (24 * 3600);

	wan_ifname[0] = 0;
	if (i_ddns_source == 1) {
		interface_status = get_wan_ifname(wan_ifname);
		if (interface_status != 0) {
			saved_errno = interface_status;
			logmessage(LOGNAME, "Inadyn config rejected: unsafe WAN interface name (status=%d)",
				   interface_status);
			goto failed;
		}
	} else if (i_ddns_source == 2) {
		const char *management_ifname =
			config_value[INADYN_CFG_MAN_IFNAME];

		if (management_ifname[0] != '\0') {
			interface_status = wan_ifname_copy(wan_ifname, sizeof(wan_ifname),
							 management_ifname);
			if (interface_status != 0) {
				saved_errno = interface_status;
				logmessage(LOGNAME, "Inadyn config rejected: unsafe management interface name (status=%d)",
					   interface_status);
				goto failed;
			}
		}
	}

	i_max = ARRAY_SIZE(checkip_urls) - 1;
	if ((read_status = inadyn_parse_config_integer("ddns_checkip",
			config_value[INADYN_CFG_DDNS_CHECKIP], 0, 0, i_max,
			&i_ddns1_checkip)) != 0 ||
	    (read_status = inadyn_parse_config_integer("ddns2_checkip",
			config_value[INADYN_CFG_DDNS2_CHECKIP], 0, 0, i_max,
			&i_ddns2_checkip)) != 0) {
		saved_errno = read_status;
		goto failed;
	}

	ddns1_svc = get_inadyn_system(config_value[INADYN_CFG_DDNS_SERVER]);
	if (!ddns1_svc) {
		ddns1_svc = inadyn_systems[0].system;
		if (nvram_set("ddns_server_x", inadyn_systems[0].alias) != 0) {
			saved_errno = errno ? errno : EIO;
			logmessage(LOGNAME, "cannot persist fallback Inadyn provider (errno=%d)", saved_errno);
			errno = saved_errno;
			goto failed;
		}
	}

	ddns1_hname[0] = config_value[INADYN_CFG_DDNS_HOSTNAME];
	ddns1_hname[1] = config_value[INADYN_CFG_DDNS_HOSTNAME2];
	ddns1_hname[2] = config_value[INADYN_CFG_DDNS_HOSTNAME3];
	ddns1_user     = config_value[INADYN_CFG_DDNS_USERNAME];
	ddns1_pass     = config_value[INADYN_CFG_DDNS_PASSWORD];
	ddns1_svr      = config_value[INADYN_CFG_DDNS_CUSTOM_SERVER];
	ddns1_url      = config_value[INADYN_CFG_DDNS_CUSTOM_URL];

	ddns2_svc = get_inadyn_system(config_value[INADYN_CFG_DDNS2_SERVER]);
	ddns2_hname = config_value[INADYN_CFG_DDNS2_HOSTNAME];
	ddns2_user  = config_value[INADYN_CFG_DDNS2_USERNAME];
	ddns2_pass  = config_value[INADYN_CFG_DDNS2_PASSWORD];

	fp = inadyn_config_file_open(conf_file, staged_path, sizeof(staged_path));
	if (!fp) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot stage Inadyn configuration (errno=%d)", saved_errno);
		goto failed;
	}
	if (strlen(wan_ifname) > 0)
		fprintf(fp, "iface = %s\n", wan_ifname);
	fprintf(fp, "period = %d\n", i_ddns_period);
	fprintf(fp, "forced-update = %d\n", i_ddns_forced);
	fprintf(fp, "allow-ipv6 = %s\n", i_ddns_ipv6 ? "true" : "false");
	fprintf(fp, "secure-ssl = false\n");
	fprintf(fp, "broken-rtc = true\n");

	/* DDNS 1*/
	if (strcmp(ddns1_svc, "custom") == 0) {
		fprintf(fp, "custom %s:1 {\n", "http_srv_basic_auth");
	} else {
		fprintf(fp, "provider %s:1 {\n", ddns1_svc);
	}
	fprintf(fp, "  ssl = %s\n", i_ddns1_ssl ? "true" : "false");
	fprintf(fp, "  wildcard = %s\n", i_ddns1_wildcard ? "true" : "false");
	if (strlen(ddns1_user) > 0 &&
	    inadyn_config_file_write_quoted_setting(fp, "  username = \"", ddns1_user,
					    "\"\n") != 0)
		goto write_failed;
	if (strlen(ddns1_pass) > 0 &&
	    inadyn_config_file_write_quoted_setting(fp, "  password = \"", ddns1_pass,
					    "\"\n") != 0)
		goto write_failed;
	if (ddns1_svr && *ddns1_svr && ddns1_url && *ddns1_url) {
		/* custom ddns server */
		if (inadyn_config_file_write_quoted_setting(fp, "  ddns-server = \"", ddns1_svr,
						    "\"\n") != 0 ||
		    inadyn_config_file_write_quoted_setting(fp, "  ddns-path = \"/",
						    ddns1_url, "\"\n") != 0)
			goto write_failed;
	}
	if (i_ddns_source == 0 && strlen(checkip_urls[i_ddns1_checkip].server) > 0) {
		fprintf(fp, "  checkip-server = \"%s\"\n", checkip_urls[i_ddns1_checkip].server);
		fprintf(fp, "  checkip-path = \"%s\"\n", checkip_urls[i_ddns1_checkip].path);
		fprintf(fp, "  checkip-ssl = \"%s\"\n", checkip_urls[i_ddns1_checkip].ssl ? "true" : "false");
	}
	if (inadyn_config_file_write_quoted_setting(fp, "  hostname = { \"", ddns1_hname[0],
					    "\" }\n") != 0)
		goto write_failed;
	if (strlen(ddns1_hname[1]) > 2 &&
	    inadyn_config_file_write_quoted_setting(fp, "  hostname += { \"", ddns1_hname[1],
					    "\" }\n") != 0)
		goto write_failed;
	if (strlen(ddns1_hname[2]) > 2 &&
	    inadyn_config_file_write_quoted_setting(fp, "  hostname += { \"", ddns1_hname[2],
					    "\" }\n") != 0)
		goto write_failed;
	fprintf(fp, "}\n");

	/* DDNS 2*/
	if (ddns2_svc) {
		fprintf(fp, "provider %s:2 {\n", ddns2_svc);
		fprintf(fp, "  ssl = %s\n", i_ddns2_ssl ? "true" : "false");
		fprintf(fp, "  wildcard = %s\n", i_ddns2_wildcard ? "true" : "false");
		if (i_ddns_source == 0 && strlen(checkip_urls[i_ddns2_checkip].server) > 0) {
			fprintf(fp, "  checkip-server = \"%s\"\n", checkip_urls[i_ddns2_checkip].server);
			fprintf(fp, "  checkip-path = \"%s\"\n", checkip_urls[i_ddns2_checkip].path);
			fprintf(fp, "  checkip-ssl = \"%s\"\n", checkip_urls[i_ddns2_checkip].ssl ? "true" : "false");
		}
		if (strlen(ddns2_user) > 0 &&
		    inadyn_config_file_write_quoted_setting(fp, "  username = \"", ddns2_user,
						    "\"\n") != 0)
			goto write_failed;
		if (strlen(ddns2_pass) > 0 &&
		    inadyn_config_file_write_quoted_setting(fp, "  password = \"", ddns2_pass,
						    "\"\n") != 0)
			goto write_failed;
		if (inadyn_config_file_write_quoted_setting(fp, "  hostname = \"", ddns2_hname,
						    "\"\n") != 0)
			goto write_failed;
		fprintf(fp, "}\n");
	}

	user_config_status = load_user_config(fp, INADYN_USER_DIR, "inadyn.conf", NULL);
	if (user_config_status != 0) {
		saved_errno = user_config_status > 0 ? user_config_status : EIO;
		logmessage(LOGNAME,
			   "cannot copy user Inadyn configuration overlay; preserving existing configuration (status=%d)",
			   saved_errno);
		goto failed;
	}

	if (inadyn_config_file_publish(fp, staged_path, conf_file) != 0) {
		saved_errno = errno ? errno : EIO;
		fp = NULL;
		logmessage(LOGNAME, "cannot publish Inadyn configuration (errno=%d)", saved_errno);
		goto failed;
	}
	fp = NULL;
	inadyn_config_file_clear_sensitive(
		config_storage, INADYN_CFG_FIELD_COUNT * INADYN_CONFIG_VALUE_SIZE);
	free(config_storage);
	return 1;

write_failed:
	saved_errno = errno ? errno : EIO;
	logmessage(LOGNAME, "refusing unsafe or unwriteable Inadyn configuration value (errno=%d)",
		   saved_errno);

failed:
	if (!saved_errno)
		saved_errno = errno ? errno : EIO;
	if (fp) {
		if (inadyn_config_file_discard(fp, staged_path) != 0)
			logmessage(LOGNAME, "cannot discard incomplete Inadyn configuration (errno=%d)",
				   errno ? errno : EIO);
		fp = NULL;
	} else if (staged_path[0] &&
		   inadyn_config_file_discard(NULL, staged_path) != 0) {
		logmessage(LOGNAME, "cannot remove incomplete Inadyn configuration (errno=%d)",
			   errno ? errno : EIO);
	}
	inadyn_config_file_clear_sensitive(
		config_storage, INADYN_CFG_FIELD_COUNT * INADYN_CONFIG_VALUE_SIZE);
	free(config_storage);
	errno = saved_errno;
	return 0;
}

static enum process_presence
inadyn_process_inventory_scan(struct process_snapshot *snapshot)
{
	enum process_presence state;
	size_t i, retained = 0;

	if (!snapshot) {
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	state = process_inventory_scan("inadyn", snapshot);
	if (state == PROCESS_PRESENCE_ABSENT)
		return PROCESS_PRESENCE_ABSENT;
	if (state != PROCESS_PRESENCE_RUNNING ||
	    snapshot->state != PROCESS_PRESENCE_RUNNING ||
	    !snapshot->items || snapshot->count == 0) {
		if (state != PROCESS_PRESENCE_UNKNOWN) {
			snapshot->state = PROCESS_PRESENCE_UNKNOWN;
			snapshot->error = EIO;
		}
		if (snapshot->error <= 0)
			snapshot->error = errno ? errno : EIO;
		errno = snapshot->error;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	/*
	 * Filter same-name decoys out of every inventory snapshot, including
	 * repeated stop probes. An unreadable executable remains UNKNOWN and
	 * blocks every signal rather than being mistaken for an absent daemon.
	 */
	for (i = 0; i < snapshot->count; i++) {
		state = inadyn_validate_identity(NULL, &snapshot->items[i]);
		if (state == PROCESS_PRESENCE_RUNNING) {
			if (retained != i)
				snapshot->items[retained] = snapshot->items[i];
			retained++;
			continue;
		}
		if (state == PROCESS_PRESENCE_UNKNOWN) {
			snapshot->state = PROCESS_PRESENCE_UNKNOWN;
			snapshot->error = errno ? errno : EIO;
			errno = snapshot->error;
			return PROCESS_PRESENCE_UNKNOWN;
		}
	}
	return inadyn_process_snapshot_filter_result(snapshot, retained);
}

static enum process_presence
inadyn_process_presence(int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence state;

	state = inadyn_process_inventory_scan(&snapshot);
	{
		int saved_error = process_inventory_presence_errno(
			state, snapshot.error, errno);
		if (scan_error)
			*scan_error = saved_error;
		process_snapshot_release(&snapshot);
		errno = saved_error;
	}
	return state;
}

static int
inadyn_confirm_started(int launch_status)
{
	int attempt;
	int scan_error = 0;
	int status;
	enum process_presence state = PROCESS_PRESENCE_ABSENT;

	if (launch_status != 0)
		return inadyn_start_status(launch_status, state, 0);

	/* Inadyn daemonizes by default. The launcher exit status does not prove
	 * that the detached process survived startup; --no-pidfile means procfs
	 * inventory is the postcondition source.
	 */
	for (attempt = 0; attempt < INADYN_START_WAIT_ATTEMPTS; attempt++) {
		state = inadyn_process_presence(&scan_error);
		status = inadyn_start_status(launch_status, state, scan_error);
		if (state == PROCESS_PRESENCE_RUNNING)
			return 0;
		if (state == PROCESS_PRESENCE_UNKNOWN) {
			if (!process_presence_start_retryable_unknown(state, status)) {
				logmessage(LOGNAME,
					   "cannot verify Inadyn startup process inventory (errno=%d)",
					   status);
				return status;
			}
		} else if (state != PROCESS_PRESENCE_ABSENT) {
			return status;
		}
		if (attempt + 1 < INADYN_START_WAIT_ATTEMPTS) {
			status = service_start_wait_one_second("Inadyn");
			if (status != 0)
				return status;
		}
	}

	status = inadyn_start_status(launch_status, state, scan_error);
	if (state == PROCESS_PRESENCE_UNKNOWN) {
		logmessage(LOGNAME,
			   "cannot verify Inadyn startup process inventory after %d probes (errno=%d)",
			   INADYN_START_WAIT_ATTEMPTS, status);
	} else {
		logmessage(LOGNAME,
			   "Inadyn launcher returned success but no daemon appeared within %d seconds",
			   INADYN_START_WAIT_ATTEMPTS - 1);
	}
	return status;
}

static int
inadyn_cache_clear_cb(void *context, const char *path)
{
	int command_status;

	(void)context;
	command_status = doSystem("rm -rf %s", path);
	return inadyn_cache_command_status(command_status, errno);
}

static int
inadyn_cache_mkdir_cb(void *context, const char *path, mode_t mode)
{
	(void)context;
	return mkdir(path, mode);
}

static int
inadyn_cache_lstat_cb(void *context, const char *path, struct stat *st)
{
	(void)context;
	return lstat(path, st);
}

static int
inadyn_cache_chmod_cb(void *context, const char *path, mode_t mode)
{
	(void)context;
	return chmod(path, mode);
}

/*
 * Cache/config preparation can fail after the old Inadyn daemon has been
 * stopped. The config writer is atomic, so these pre-launch failures leave
 * the last-known-good file intact; restore its daemon before returning.
 */
static int
inadyn_restore_previous_instance(int previous_running, int verbose_idx)
{
	struct stat config_stat, cache_stat;
	enum process_presence state;
	enum inadyn_restore_action action;
	int scan_error = 0, status, launch_status, launch_errno;
	char *ddns_verbose_str[] = { "err", "notice", "debug" };
	char *startup_delay;

	if (!previous_running)
		return 0;
	if (verbose_idx < 0 || verbose_idx > 2) {
		errno = EINVAL;
		return EINVAL;
	}

	state = inadyn_process_presence(&scan_error);
	action = inadyn_restore_action_for_state(previous_running, state);
	if (action == INADYN_RESTORE_NOOP)
		return 0;
	if (action == INADYN_RESTORE_ABORT) {
		status = inadyn_presence_error(state, scan_error);
		errno = status;
		logmessage(LOGNAME,
			   "cannot safely restore previous Inadyn daemon (presence=%d, status=%d)",
			   state, status);
		return status;
	}

	if (lstat(DDNS_CONF_FILE, &config_stat) != 0) {
		status = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "cannot restore previous Inadyn daemon: last-known-good config is unavailable (errno=%d)",
			   status);
		errno = status;
		return status;
	}
	if (!S_ISREG(config_stat.st_mode) || config_stat.st_uid != geteuid() ||
	    config_stat.st_nlink != 1 || (config_stat.st_mode & 077) != 0) {
		errno = EPERM;
		logmessage(LOGNAME,
			   "cannot restore previous Inadyn daemon: config is not a private regular file");
		return EPERM;
	}


	if (lstat(DDNS_CACHE_DIR, &cache_stat) != 0) {
		status = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "cannot restore previous Inadyn daemon: cache directory is unavailable (errno=%d)",
			   status);
		errno = status;
		return status;
	}
	if (!S_ISDIR(cache_stat.st_mode) || cache_stat.st_uid != geteuid() ||
	    (cache_stat.st_mode & 0777) != 0700) {
		errno = !S_ISDIR(cache_stat.st_mode) ? ENOTDIR : EPERM;
		logmessage(LOGNAME,
			   "cannot restore previous Inadyn daemon: cache path is not a private owned directory");
		return errno;
	}
	startup_delay = (!is_ntpc_updated()) ? "30" : "3";
	errno = 0;
	launch_status = eval("/bin/inadyn",
		"--no-pidfile",
		"-l", ddns_verbose_str[verbose_idx],
		"-t", startup_delay,
		"-f", DDNS_CONF_FILE,
		"--cache-dir", DDNS_CACHE_DIR,
		"-e", DDNS_DONE_SCRIPT,
		"--exec-mode", "compat");
	launch_errno = errno;
	if (launch_status != 0) {
		status = rc_service_eval_failure_errno(launch_status, launch_errno);
		errno = status;
	} else {
		status = inadyn_confirm_started(launch_status);
	}
	if (status != 0) {
		logmessage(LOGNAME,
			   "previous Inadyn daemon restoration failed (status=%d)", status);
		errno = status;
	} else {
		logmessage(LOGNAME,
			   "restored previous Inadyn daemon after an unsuccessful configuration refresh");
		errno = 0;
	}
	return status;
}

/*
 * The previous daemon was confirmed absent before the fresh launch. If the
 * detached launcher or its readiness wait fails, remove only this attempt,
 * then verify absence. UNKNOWN remains fail-closed and the original error is
 * preserved for rc's caller.
 */
static int
inadyn_rollback_stop(void *context)
{
	(void)context;
	return stop_ddns_locked();
}

static enum process_presence
inadyn_rollback_scan(void *context, int *scan_error)
{
	(void)context;
	return inadyn_process_presence(scan_error);
}

static int
inadyn_rollback_wait(void *context, unsigned int seconds)
{
	int wait_errno;

	(void)context;
	if (service_wait_seconds(seconds) == 0)
		return 0;
	wait_errno = errno > 0 ? errno : EIO;
	logmessage(LOGNAME,
		   "Inadyn failed-start rollback grace wait failed (errno=%d)",
		   wait_errno);
	errno = wait_errno;
	return -1;
}

static int
inadyn_rollback_failed_start(int start_status, int start_errno,
			     const char *operation, int previous_running,
			     int verbose_idx,
			     struct inadyn_config_file_snapshot *config_snapshot)
{
	int stop_status;
	int scan_error = 0;
	int restore_status;
	enum process_presence presence;

	/*
	 * Inadyn daemonizes after its launcher exits. A child can become visible
	 * after the first stop and ABSENT sample, so keep the lifecycle lock while
	 * retrying stop/scan through the shared bounded grace window. Config and
	 * previous-instance rollback are safe only after stable confirmed absence.
	 */
	(void)detached_daemon_start_rollback_with_grace_ops(
		start_status, start_errno, inadyn_rollback_stop,
		inadyn_rollback_scan, inadyn_rollback_wait, NULL, 1U, 3U,
		&stop_status, &presence, &scan_error);
	if (inadyn_failed_start_may_leave_daemon(presence)) {
		logmessage(LOGNAME,
			   "Inadyn may remain active after failed %s (start_status=%d, rollback_status=%d, state=%d, scan_error=%d); preserving current config",
			   operation, start_status, stop_status, presence,
			   scan_error);
		if (config_snapshot && config_snapshot->active) {
			if (config_snapshot->backup_path[0])
				logmessage(LOGNAME,
					   "Inadyn previous config snapshot retained for manual recovery: %s",
					   config_snapshot->backup_path);
			else
				logmessage(LOGNAME,
					   "Inadyn had no previous config file; new config retained while daemon state is uncertain");
		}
	} else {
		restore_status = inadyn_config_file_snapshot_restore(
			DDNS_CONF_FILE, config_snapshot);
		if (restore_status != 0)
			logmessage(LOGNAME,
				   "Inadyn failed-start config rollback failed (status=%d, snapshot=%s)",
				   restore_status,
				   config_snapshot ? config_snapshot->backup_path : "");
		else if (previous_running) {
			restore_status = inadyn_restore_previous_instance(previous_running, verbose_idx);
			if (restore_status != 0)
				logmessage(LOGNAME,
					   "Inadyn remains stopped after failed %s; previous instance restore failed (status=%d)",
					   operation, restore_status);
		}
		if (stop_status != 0)
			logmessage(LOGNAME,
				   "Inadyn is absent after failed %s and previous config restore was attempted, but stop reported status=%d",
				   operation, stop_status);
	}
	errno = start_errno > 0 ? start_errno : EIO;
	return start_status;
}

static int
start_ddns_locked(int clear_cache)
{
	int verbose_idx = 0;
	char* ddns_verbose_str[] = { "err", "notice", "debug" };
	char* startup_delay;
	int stop_status;
	int stop_errno;
	int cache_status;
	int launch_status;
	int launch_errno;
	int start_status;
	int start_errno;
	int previous_running = 0;
	int scan_error = 0;
	int restore_status;
	int snapshot_status;
	int saved_status;
	struct inadyn_config_file_snapshot config_snapshot;
	int is_ap_mode, ap_mode_status;
	int enabled_api_result, enabled_status, ddns_enabled;
	int verbose_api_result, verbose_status, verbose_saved_errno;
	int saved_errno;
	char *enabled_value = NULL;
	char *verbose_value = NULL;
	enum process_presence previous_presence;

	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	if (ap_mode_status != 0) {
		errno = ap_mode_status;
		logmessage(LOGNAME,
			   "Inadyn start aborted because AP/router mode cannot be verified (status=%d)",
			   ap_mode_status);
		rc_service_lifecycle_restore_errno(ap_mode_status);
		return ap_mode_status;
	}
	/*
	 * AP mode never runs the WAN DDNS client. A direct start request must
	 * still remove a stale instance left by a router-to-AP mode transition.
	 */
	if (is_ap_mode)
		return stop_ddns_locked();

	/*
	 * Read the enable flag before stopping the existing daemon. An NVRAM
	 * backend error must not masquerade as "disabled" and take DDNS offline.
	 * A confirmed disabled value stops the existing daemon and is a successful
	 * no-op, rather than being reported as a failed start request.
	 */
	errno = 0;
	enabled_api_result = nvram_get_checked("ddns_enable_x", &enabled_value);
	saved_errno = errno;
	enabled_status = inadyn_ddns_enabled_status(
		enabled_api_result, saved_errno, enabled_value, &ddns_enabled);
	if (enabled_status != 0) {
		errno = enabled_status;
		logmessage(LOGNAME,
			   "Inadyn start aborted because enable state cannot be read (status=%d)",
			   enabled_status);
		rc_service_lifecycle_restore_errno(enabled_status);
		return enabled_status;
	}

	if (!ddns_enabled)
		return stop_ddns_locked();

	/*
	 * Read the verbosity selector through the checked API before any daemon
	 * stop. Preserve the legacy zero fallback for absent/malformed values,
	 * but never convert an NVRAM backend error into an apparently valid level.
	 */
	errno = 0;
	verbose_api_result = nvram_get_checked("ddns_verbose", &verbose_value);
	verbose_saved_errno = errno;
	verbose_status = inadyn_config_file_read_verbose_status(
		verbose_api_result, verbose_saved_errno, verbose_value, &verbose_idx);
	if (verbose_status != 0) {
		errno = verbose_status;
		logmessage(LOGNAME,
			   "Inadyn start aborted because verbosity state cannot be read (status=%d)",
			   verbose_status);
		rc_service_lifecycle_restore_errno(verbose_status);
		return verbose_status;
	}

	/* Do not destroy the current DDNS service when its state is unknown. */
	previous_presence = inadyn_process_presence(&scan_error);
	if (previous_presence == PROCESS_PRESENCE_UNKNOWN) {
		saved_status = inadyn_presence_error(previous_presence, scan_error);
		errno = saved_status;
		logmessage(LOGNAME,
			   "Inadyn start aborted: cannot verify previous daemon state (status=%d)",
			   saved_status);
		rc_service_lifecycle_restore_errno(saved_status);
		return saved_status;
	}
	if (previous_presence != PROCESS_PRESENCE_ABSENT &&
	    previous_presence != PROCESS_PRESENCE_RUNNING) {
		errno = EIO;
		return EIO;
	}
	previous_running = (previous_presence == PROCESS_PRESENCE_RUNNING);

	stop_status = stop_ddns_locked();
	if (stop_status != 0) {
		stop_errno = rc_service_start_failure_errno(stop_status, errno);
		logmessage(LOGNAME,
			   "inadyn start aborted because previous instance did not stop (status %d)",
			   stop_status);
		rc_service_lifecycle_restore_errno(stop_errno);
		return stop_status;
	}

	cache_status = inadyn_prepare_cache_directory(
		clear_cache, DDNS_CACHE_DIR, inadyn_cache_clear_cb,
		inadyn_cache_mkdir_cb, inadyn_cache_lstat_cb,
		inadyn_cache_chmod_cb, NULL);
	if (cache_status != 0) {
		saved_status = cache_status > 0 ? cache_status : (errno ? errno : EIO);
		logmessage(LOGNAME,
			   "Inadyn cache preparation failed (status=%d, errno=%d)",
			   cache_status, saved_status);
		if (previous_running) {
			restore_status = inadyn_restore_previous_instance(previous_running, verbose_idx);
			if (restore_status != 0)
				logmessage(LOGNAME,
					   "Inadyn remains stopped after cache failure (restore status=%d)",
					   restore_status);
		}
		errno = saved_status;
		return cache_status;
	}

	snapshot_status = inadyn_config_file_snapshot_begin(
		DDNS_CONF_FILE, &config_snapshot);
	if (snapshot_status != 0) {
		saved_status = errno ? errno : EIO;
		if (config_snapshot.backup_path[0] &&
		    inadyn_config_file_snapshot_discard_failed_begin(&config_snapshot) != 0)
			logmessage(LOGNAME,
				   "Inadyn snapshot cleanup remains pending: %s (errno=%d)",
				   config_snapshot.backup_path, errno ? errno : EIO);
		if (previous_running) {
			restore_status = inadyn_restore_previous_instance(previous_running, verbose_idx);
			if (restore_status != 0)
				logmessage(LOGNAME,
					   "Inadyn remains stopped after config snapshot failure (restore status=%d)",
					   restore_status);
		}
		errno = saved_status;
		return -1;
	}
	if (!write_inadyn_conf(DDNS_CONF_FILE)) {
		saved_status = errno ? errno : EIO;
		restore_status = inadyn_config_file_snapshot_restore(
			DDNS_CONF_FILE, &config_snapshot);
		if (restore_status != 0)
			logmessage(LOGNAME,
				   "Inadyn config write failed and previous file restore failed (status=%d, snapshot=%s)",
				   restore_status, config_snapshot.backup_path);
		else if (previous_running) {
			restore_status = inadyn_restore_previous_instance(previous_running, verbose_idx);
			if (restore_status != 0)
				logmessage(LOGNAME,
					   "Inadyn remains stopped after config failure (restore status=%d)",
					   restore_status);
		}
		errno = saved_status;
		return -1;
	}

	startup_delay = (!is_ntpc_updated()) ? "30" : "3";

	errno = 0;
	launch_status = eval("/bin/inadyn",
		"--no-pidfile",
		"-l", ddns_verbose_str[verbose_idx],
		"-t", startup_delay,
		"-f", DDNS_CONF_FILE,
		"--cache-dir", DDNS_CACHE_DIR,
		"-e", DDNS_DONE_SCRIPT,
		"--exec-mode", "compat");
	launch_errno = errno;
	if (launch_status != 0) {
		start_errno = rc_service_eval_failure_errno(launch_status, launch_errno);
		logmessage(LOGNAME, "Inadyn launcher failed (status=%d)", launch_status);
		return inadyn_rollback_failed_start(
			start_errno, start_errno, "launcher",
			previous_running, verbose_idx, &config_snapshot);
	}

	start_status = inadyn_confirm_started(launch_status);
	if (start_status != 0) {
		start_errno = errno > 0 ? errno :
			(start_status > 0 ? start_status : EIO);
		return inadyn_rollback_failed_start(
			start_status, start_errno, "startup confirmation",
			previous_running, verbose_idx, &config_snapshot);
	}
	snapshot_status = inadyn_config_file_snapshot_commit(
		DDNS_CONF_FILE, &config_snapshot);
	if (snapshot_status != 0)
		logmessage(LOGNAME,
			   "Inadyn started but previous config snapshot could not be fully retired (status=%d, path=%s)",
			   snapshot_status, config_snapshot.backup_path);
	return 0;
}

int
start_ddns(int clear_cache)
{
	int lock_fd, lock_status, status;
	lock_status = inadyn_lifecycle_lock_acquire_status("start", &lock_fd);
	if (lock_status != 0)
		return lock_status;
	status = start_ddns_locked(clear_cache);
	return inadyn_lifecycle_lock_finish(lock_fd, status, "start");
}

static enum process_presence
inadyn_base_identity_validate(void *context,
			      const struct process_identity *identity)
{
	(void)context;
	return process_identity_validate("inadyn", identity);
}

static int
inadyn_read_executable_path(void *context, pid_t pid,
			    char *path, size_t path_size)
{
	char proc_path[64];
	int length;
	ssize_t read_length;

	(void)context;
	if (pid <= 0 || !path || path_size < 2) {
		errno = EINVAL;
		return -1;
	}
	length = snprintf(proc_path, sizeof(proc_path), "/proc/%ld/exe",
			  (long)pid);
	if (length < 0 || length >= (int)sizeof(proc_path)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	read_length = readlink(proc_path, path, path_size - 1);
	if (read_length < 0)
		return -1;
	if ((size_t)read_length >= path_size - 1) {
		errno = ENAMETOOLONG;
		return -1;
	}
	path[read_length] = '\0';
	return 0;
}

static enum process_presence
inadyn_validate_identity(void *context,
			 const struct process_identity *identity)
{
	return inadyn_executable_identity_validate(
		identity, "/bin/inadyn", inadyn_base_identity_validate,
		inadyn_read_executable_path, context);
}

static enum process_presence
inadyn_lifecycle_scan(void *context, const char *service_name,
			     struct process_snapshot *snapshot)
{
	(void)context;
	if (!service_name || strcmp(service_name, "inadyn") != 0) {
		if (snapshot) {
			memset(snapshot, 0, sizeof(*snapshot));
			snapshot->state = PROCESS_PRESENCE_UNKNOWN;
			snapshot->error = EINVAL;
		}
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	return inadyn_process_inventory_scan(snapshot);
}

static enum process_presence
inadyn_lifecycle_validate(void *context, const char *service_name,
			  const struct process_identity *identity)
{
	if (!service_name || strcmp(service_name, "inadyn") != 0) {
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	return inadyn_validate_identity(context, identity);
}

static int
inadyn_lifecycle_send_signal(void *context,
			     const struct process_identity *identity,
			     int signal_number)
{
	(void)context;
	if (!identity || identity->pid <= 0 ||
	    (signal_number != SIGTERM && signal_number != SIGKILL)) {
		errno = EINVAL;
		return -1;
	}
	/* ESRCH is revalidated by service_lifecycle_signal_targets(). */
	return kill(identity->pid, signal_number);
}

static int
inadyn_lifecycle_sleep(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static int
inadyn_send_signal(void *context, pid_t pid, int signal_number)
{
	(void)context;
	return kill(pid, signal_number);
}

static int
notify_ddns_update_locked(void)
{
	struct process_snapshot snapshot;
	struct inadyn_config_file_snapshot config_snapshot;
	enum process_presence state;
	enum inadyn_daemon_action action;
	int scan_error;
	int result;
	int saved_errno;
	int snapshot_status, restore_status, restore_errno;
	int ap_mode_status, is_ap_mode;
	int enabled_api_result, enabled_status, ddns_enabled;
	char *enabled_value = NULL;

	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	if (ap_mode_status != 0) {
		errno = ap_mode_status;
		logmessage(LOGNAME,
			   "DDNS update aborted because AP/router mode cannot be verified (status=%d)",
			   ap_mode_status);
		return ap_mode_status;
	}
	errno = 0;
	enabled_api_result = nvram_get_checked("ddns_enable_x", &enabled_value);
	saved_errno = errno;
	enabled_status = inadyn_ddns_enabled_status(
		enabled_api_result, saved_errno, enabled_value, &ddns_enabled);
	if (enabled_status != 0) {
		errno = enabled_status;
		logmessage(LOGNAME,
			   "DDNS update aborted because enable state cannot be read (status=%d)",
			   enabled_status);
		return enabled_status;
	}
	if (!inadyn_update_should_run(ddns_enabled, is_ap_mode))
		return 0;

	state = inadyn_process_inventory_scan(&snapshot);
	action = inadyn_action_for_presence(state);
	if (action == INADYN_DAEMON_ABORT) {
		scan_error = snapshot.error > 0 ? snapshot.error : EIO;
		process_snapshot_release(&snapshot);
		saved_errno = inadyn_presence_error(state, scan_error);
		errno = saved_errno;
		logmessage(LOGNAME,
			   "DDNS update aborted: inadyn process inventory unknown (errno %d)",
			   saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
	if (action == INADYN_DAEMON_START) {
		process_snapshot_release(&snapshot);
		return start_ddns_locked(0);
	}

	if (inadyn_validate_snapshot(&snapshot, inadyn_validate_identity, NULL) != 0) {
		saved_errno = errno ? errno : EIO;
		process_snapshot_release(&snapshot);
		errno = saved_errno;
		logmessage(LOGNAME, "DDNS update aborted: inadyn identity preflight failed (errno %d)",
			   saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}

	/*
	 * Keep the last-known-good config until the reload signal is accepted and
	 * the replacement directory entry is durable. A failed write is rolled
	 * back immediately; an uncertain/partial signal keeps the private snapshot
	 * for manual recovery instead of discarding the only known-good generation.
	 */
	snapshot_status = inadyn_config_file_snapshot_begin(
		DDNS_CONF_FILE, &config_snapshot);
	if (snapshot_status != 0) {
		saved_errno = errno ? errno : EIO;
		if (config_snapshot.backup_path[0] &&
		    inadyn_config_file_snapshot_discard_failed_begin(&config_snapshot) != 0)
			logmessage(LOGNAME,
				   "DDNS update snapshot cleanup remains pending: %s (errno=%d)",
				   config_snapshot.backup_path, errno ? errno : EIO);
		process_snapshot_release(&snapshot);
		errno = saved_errno;
		logmessage(LOGNAME,
			   "DDNS update aborted: cannot snapshot last-known-good Inadyn config (errno=%d)",
			   saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}

	if (!write_inadyn_conf(DDNS_CONF_FILE)) {
		saved_errno = errno ? errno : EIO;
		restore_status = inadyn_config_file_snapshot_restore(
			DDNS_CONF_FILE, &config_snapshot);
		if (restore_status != 0) {
			restore_errno = errno ? errno : EIO;
			if (config_snapshot.backup_path[0])
				logmessage(LOGNAME,
					   "Inadyn config rollback failed (errno=%d); recovery snapshot retained: %s",
					   restore_errno, config_snapshot.backup_path);
			else
				logmessage(LOGNAME,
					   "Inadyn config rollback failed without a prior file snapshot (errno=%d)",
					   restore_errno);
		}
		process_snapshot_release(&snapshot);
		errno = saved_errno;
		return -1;
	}

	result = inadyn_signal_snapshot(&snapshot, SIGHUP, inadyn_validate_identity,
					inadyn_send_signal, NULL);
	saved_errno = errno;
	process_snapshot_release(&snapshot);
	if (result != 0) {
		saved_errno = saved_errno ? saved_errno : EIO;
		errno = saved_errno;
		if (config_snapshot.backup_path[0])
			logmessage(LOGNAME,
				   "Inadyn reload signal failed (errno=%d); last-known-good config snapshot retained: %s",
				   saved_errno, config_snapshot.backup_path);
		else
			logmessage(LOGNAME,
				   "Inadyn reload signal failed (errno=%d); no previous config file was available for rollback",
				   saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}

	if (inadyn_config_file_snapshot_commit(DDNS_CONF_FILE,
					       &config_snapshot) != 0) {
		saved_errno = errno ? errno : EIO;
		if (config_snapshot.backup_path[0])
			logmessage(LOGNAME,
				   "Inadyn reload was signalled but config durability commit failed (errno=%d); recovery snapshot retained: %s",
				   saved_errno, config_snapshot.backup_path);
		else
			logmessage(LOGNAME,
				   "Inadyn reload was signalled but config directory durability is unconfirmed (errno=%d)",
				   saved_errno);
		errno = saved_errno;
		return -1;
	}

	return 0;
}

int
notify_ddns_update(void)
{
	int lock_fd, lock_status, status;
	lock_status = inadyn_lifecycle_lock_acquire_status("update", &lock_fd);
	if (lock_status != 0)
		return lock_status;
	status = notify_ddns_update_locked();
	return inadyn_lifecycle_lock_finish(lock_fd, status, "update");
}

/*
 * Manual UI refresh sends SIGUSR1 only to identities captured by the process
 * inventory. ABSENT remains a no-op; UNKNOWN must fail closed.
 */
static int
notify_ddns_manual_update_locked(void)
{
	struct process_snapshot snapshot;
	enum process_presence state;
	int result;
	int saved_errno;

	state = inadyn_process_inventory_scan(&snapshot);
	if (state == PROCESS_PRESENCE_UNKNOWN) {
		saved_errno = snapshot.error > 0 ? snapshot.error : EIO;
		process_snapshot_release(&snapshot);
		errno = saved_errno;
		logmessage(LOGNAME,
			   "manual DDNS refresh aborted: inadyn inventory unknown (errno %d)",
			   saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
	if (state == PROCESS_PRESENCE_ABSENT) {
		process_snapshot_release(&snapshot);
		return 0;
	}
	if (state != PROCESS_PRESENCE_RUNNING) {
		process_snapshot_release(&snapshot);
		errno = EINVAL;
		return -1;
	}
	if (inadyn_validate_snapshot(&snapshot, inadyn_validate_identity, NULL) != 0) {
		saved_errno = errno ? errno : EIO;
		process_snapshot_release(&snapshot);
		errno = saved_errno;
		logmessage(LOGNAME,
			   "manual DDNS refresh aborted: inadyn identity preflight failed (errno %d)",
			   saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
	result = inadyn_signal_snapshot(&snapshot, SIGUSR1, inadyn_validate_identity,
					inadyn_send_signal, NULL);
	saved_errno = errno;
	process_snapshot_release(&snapshot);
	if (result != 0) {
		saved_errno = saved_errno ? saved_errno : EIO;
		errno = saved_errno;
		logmessage(LOGNAME, "manual DDNS refresh signal failed (errno %d)", saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}
	return 0;
}

int
notify_ddns_manual_update(void)
{
	int lock_fd, lock_status, status;
	lock_status = inadyn_lifecycle_lock_acquire_status("manual update", &lock_fd);
	if (lock_status != 0)
		return lock_status;
	status = notify_ddns_manual_update_locked();
	return inadyn_lifecycle_lock_finish(lock_fd, status, "manual update");
}

int
get_ddns_fqdn_status(char *destination, size_t destination_size)
{
	struct nvram_transaction transaction;
	char ddns_enabled[INADYN_CONFIG_VALUE_SIZE] = {0};
	char ddns_server[INADYN_CONFIG_VALUE_SIZE] = {0};
	char ddns_hostname[INADYN_CONFIG_VALUE_SIZE] = {0};
	char ddns_hostname2[INADYN_CONFIG_VALUE_SIZE] = {0};
	char ddns_hostname3[INADYN_CONFIG_VALUE_SIZE] = {0};
	char ddns2_server[INADYN_CONFIG_VALUE_SIZE] = {0};
	char ddns2_hostname[INADYN_CONFIG_VALUE_SIZE] = {0};
	struct rc_wan_nvram_snapshot_field fields[] = {
		{ "ddns_enable_x", ddns_enabled, sizeof(ddns_enabled) },
		{ "ddns_server_x", ddns_server, sizeof(ddns_server) },
		{ "ddns_hostname_x", ddns_hostname, sizeof(ddns_hostname) },
		{ "ddns_hostname2_x", ddns_hostname2, sizeof(ddns_hostname2) },
		{ "ddns_hostname3_x", ddns_hostname3, sizeof(ddns_hostname3) },
		{ "ddns2_server", ddns2_server, sizeof(ddns2_server) },
		{ "ddns2_hname", ddns2_hostname, sizeof(ddns2_hostname) }
	};
	const char *primary_system, *secondary_system;
	int status;

	if (!destination || destination_size == 0)
		return EINVAL;
	destination[0] = '\0';
	memset(&transaction, 0, sizeof(transaction));
	transaction.lock_fd = -1;

	status = rc_wan_nvram_copy_snapshot(
		fields, ARRAY_SIZE(fields),
		inadyn_nvram_snapshot_begin, inadyn_nvram_snapshot_get,
		inadyn_nvram_snapshot_end, &transaction);
	if (status != 0) {
		errno = status;
		return status;
	}

	primary_system = get_inadyn_system(ddns_server);
	secondary_system = get_inadyn_system(ddns2_server);
	status = ddns_fqdn_select_status(
		strcmp(ddns_enabled, "1") == 0,
		primary_system,
		ddns_hostname, ddns_hostname2, ddns_hostname3,
		secondary_system, ddns2_hostname,
		destination, destination_size);
	if (status != 0)
		errno = status;
	return status;
}


/* Preserve the legacy API, but never expose a pointer into the NVRAM cache. */
char *
get_ddns_fqdn(void)
{
	static char ddns_fqdn[INADYN_CONFIG_VALUE_SIZE];
	int status;

	status = get_ddns_fqdn_status(ddns_fqdn, sizeof(ddns_fqdn));
	if (status != 0) {
		errno = status;
		return NULL;
	}
	return ddns_fqdn[0] ? ddns_fqdn : NULL;
}

int
manual_ddns_hostname_check(void)
{
	int status = rc_manual_ddns_publish_unsupported(nvram_set_temp);

	if (status != 0) {
		if (errno <= 0)
			errno = EIO;
		logmessage(LOGNAME,
			   "Manual DDNS hostname status publication failed (status=%d, errno=%d)",
			   status, errno);
	}

	return status;
}

