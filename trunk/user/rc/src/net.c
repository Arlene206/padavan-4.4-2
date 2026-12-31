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
#include <netinet/in.h>
#include <arpa/inet.h>
#include <net/if_arp.h>
#include <net/route.h>
#include <dirent.h>

#include "rc.h"
#include "network_sysctl.h"
#include "process_inventory.h"
#include "pppoe_relay_policy.h"
#include "bridge_init_policy.h"
#include "wan_ifname_policy.h"
#include "route_status_policy.h"
#include "static_route_policy.h"
#include "conntrack_flush_policy.h"
#include "igmpproxy_config_file.h"
#include "iptv_proxy_nvram_policy.h"
#include "iptv_proxy_enable_port_policy.h"
#include "iptv_proxy_udpxy_option_policy.h"
#include "iptv_proxy_udpxy_nvram_snapshot_policy.h"
#include "iptv_proxy_lifecycle_lock.h"
#include "service_start_status.h"
#include "vlan_interface_policy.h"
#include "service_wait_policy.h"
#include "rc_io_retry_policy.h"
#include "ipv4_forward_policy.h"
#include "wireless_module_load_policy.h"
#include "hwnat_config_policy.h"
#include "sfe_config_policy.h"
#include "network_sysctl_policy.h"
#include "tcp_tweaks_policy.h"
#include "libc_gai_policy.h"
#include "wan_nvram_status_policy.h"
#include "nat_helper_settings_policy.h"
#include "nat_offload_settings_policy.h"
#include "xupnpd_config_file.h"
#include "config_file_sync.h"
#include "xupnpd_config_directory_copy_policy.h"
#include "dnsmasq_file.h"
#include "xupnpd_daemon_policy.h"
#include "detached_daemon_start_policy.h"
#if defined (APP_MSD_LITE)
#include "msd_lite_config_file.h"
#endif

#define SR_BUF_LEN (8192)

static int
net_nvram_get_checked(void *context, const char *param_name, char **value)
{
	(void)context;
	return nvram_get_checked(param_name, value);
}

/* Copy cache-backed NVRAM strings before a subsequent read can reuse them. */
static int
net_nvram_copy_setting_status(const char *param_name, char *destination,
			      size_t destination_size)
{
	return rc_wan_nvram_copy_value(net_nvram_get_checked, NULL, param_name,
				       destination, destination_size);
}

static int
net_iptv_proxy_lifecycle_lock_acquire(const char *operation)
{
	int lock_fd;
	int lock_status;

	lock_fd = iptv_proxy_lifecycle_lock_acquire();
	if (lock_fd >= 0)
		return lock_fd;
	lock_status = errno > 0 ? errno : EIO;
	logmessage(LOGNAME,
		   "cannot acquire IPTV proxy lifecycle lock for %s (status=%d)",
		   operation, lock_status);
	errno = lock_status;
	return -1;
}

static int
net_iptv_proxy_lifecycle_lock_finish(int lock_fd, int status,
				     const char *operation)
{
	int saved_errno = errno;
	int release_errno;

	if (iptv_proxy_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			logmessage(LOGNAME,
				   "IPTV proxy %s failed: lifecycle lock release status=%d",
				   operation, release_errno);
			errno = release_errno;
			return -1;
		}
		logmessage(LOGNAME,
			   "IPTV proxy %s also failed to release lifecycle lock (release=%d primary=%d)",
			   operation, release_errno, status);
	}
	errno = saved_errno;
	return status;
}

/*
 * Match one checked setting without collapsing an ioctl/close failure into
 * the caller's legacy missing-key default.
 */


static int
iptv_proxy_bridge_preflight_status(void)
{
	int is_ap_mode = 0;
	int status;

	/*
	 * The interface-ready flag only confirms that br0 is configured and
	 * addressed; it does not prove the multicast bridge settings were
	 * applied. Do not touch bridge controls until the live interface is
	 * ready, then re-read operating mode and require config_bridge() itself
	 * to succeed before any bridge-bound proxy can start.
	 */
	status = iptv_proxy_bridge_start_status(
		0, lan_interface_readiness_status());
	if (status != 0) {
		errno = status;
		logmessage("IPTV",
			   "refusing proxy startup because LAN interface readiness is not confirmed (status=%d)",
			   status);
		return status;
	}

	status = get_ap_mode_status(&is_ap_mode);
	status = iptv_proxy_bridge_start_status(status, 0);
	if (status != 0) {
		errno = status;
		logmessage("IPTV",
			   "refusing proxy startup because AP/router mode cannot be verified (status=%d)",
			   status);
		return status;
	}

	status = config_bridge(is_ap_mode);
	status = iptv_proxy_bridge_start_status(status, 0);
	if (status != 0) {
		errno = status;
		logmessage("IPTV",
			   "refusing proxy startup because LAN bridge configuration is incomplete (status=%d)",
			   status);
	}
	return status;
}

static int
net_nvram_transaction_begin(void *context)
{
	return nvram_transaction_begin((struct nvram_transaction *)context);
}


static int
net_nvram_transaction_get(void *context, const char *param_name, char **value)
{
	return nvram_transaction_get((struct nvram_transaction *)context,
				     param_name, value);
}


static int
net_nvram_transaction_end(void *context)
{
	return nvram_transaction_end((struct nvram_transaction *)context);
}


static int
net_iptv_proxy_udpxy_nvram_snapshot_read(
	struct iptv_proxy_udpxy_nvram_snapshot *snapshot,
	int read_launch_options)
{
	struct nvram_transaction transaction;

	return iptv_proxy_udpxy_nvram_snapshot_read(
		snapshot, net_nvram_transaction_begin, net_nvram_transaction_get,
		net_nvram_transaction_end, &transaction, read_launch_options);
}


static int
net_iptv_nvram_copy_transaction(void *context, const char *name,
				char *destination, size_t destination_size)
{
	return rc_wan_nvram_copy_value(net_nvram_transaction_get, context, name,
				       destination, destination_size);
}

static int
net_iptv_nvram_match_transaction(void *context, const char *name,
				 const char *expected,
				 const char *missing_value, int *matches)
{
	char *value = NULL;
	int read_result, saved_errno, status;

	if (!context || !name || !name[0] || !expected || !missing_value ||
	    !matches) {
		errno = EINVAL;
		return EINVAL;
	}
	errno = 0;
	read_result = net_nvram_transaction_get(context, name, &value);
	saved_errno = errno;
	status = rc_wan_nvram_read_status(read_result, saved_errno);
	if (status != 0)
		return status;
	if (read_result == 0)
		value = (char *)missing_value;
	else if (!value)
		return EIO;
	return rc_wan_nvram_match_status(0, value, expected, matches);
}

static int
net_iptv_proxy_nvram_settings_read(
	struct iptv_proxy_nvram_settings *settings)
{
	struct nvram_transaction transaction;
	int status, end_status, saved_errno;

	if (!settings) {
		errno = EINVAL;
		return EINVAL;
	}
	memset(settings, 0, sizeof(*settings));
	errno = 0;
	if (net_nvram_transaction_begin(&transaction) != 0)
		return errno > 0 ? errno : EIO;

	status = iptv_proxy_nvram_settings_read(
		settings, net_iptv_nvram_copy_transaction,
		net_iptv_nvram_match_transaction, &transaction);
	errno = 0;
	end_status = net_nvram_transaction_end(&transaction);
	saved_errno = errno;
	if (end_status != 0 && status == 0)
		status = saved_errno > 0 ? saved_errno : EIO;
	if (status != 0) {
		memset(settings, 0, sizeof(*settings));
		errno = status;
		return status;
	}
	return 0;
}


static int
route_manip(int cmd, char *ifname, int metric, char *dst, char *gateway, char *genmask)
{
	int s, saved_errno;
	struct rtentry rt;

	/* Open a raw socket to the kernel. */
	s = socket(AF_INET, SOCK_DGRAM, 0);
	if (s < 0)
		return errno;

	/* Fill in rtentry. */
	memset(&rt, 0, sizeof(rt));
	if (dst && inet_aton(dst, &sin_addr(&rt.rt_dst)) == 0) {
		saved_errno = EINVAL;
		goto err;
	}
	if (gateway && inet_aton(gateway, &sin_addr(&rt.rt_gateway)) == 0) {
		saved_errno = EINVAL;
		goto err;
	}
	if (genmask && inet_aton(genmask, &sin_addr(&rt.rt_genmask)) == 0) {
		saved_errno = EINVAL;
		goto err;
	}
	rt.rt_metric = metric;
	rt.rt_flags = RTF_UP;
	if (sin_addr(&rt.rt_gateway).s_addr)
		rt.rt_flags |= RTF_GATEWAY;
	if (sin_addr(&rt.rt_genmask).s_addr == INADDR_BROADCAST)
		rt.rt_flags |= RTF_HOST;
	rt.rt_dev = ifname;

	/* Force address family to AF_INET. */
	rt.rt_dst.sa_family = AF_INET;
	rt.rt_gateway.sa_family = AF_INET;
	rt.rt_genmask.sa_family = AF_INET;

	if (ioctl(s, cmd, &rt) < 0) {
		saved_errno = errno;
		goto err;
	}

	close(s);
	return 0;

err:
	close(s);
	return saved_errno;
}
int
route_add(char *ifname, int metric, char *dst, char *gateway, char *genmask)
{
	if (metric < 0 || metric == INT_MAX)
		return EINVAL;
	return route_manip(SIOCADDRT, ifname, metric + 1, dst, gateway, genmask);
}

int
route_del(char *ifname, int metric, char *dst, char *gateway, char *genmask)
{
	if (metric < 0 || metric == INT_MAX)
		return EINVAL;
	return route_manip(SIOCDELRT, ifname, metric + 1, dst, gateway, genmask);
}

int
control_static_routes(char *ift, char *ifname, int is_add)
{
	char word[128], *next;
	char *route_buf;
	char *ipaddr, *netmask, *gateway, *metric;
	int metric_value;
	char *enable_value = NULL;
	int status = 0, route_status, api_result, saved_errno, enabled;

	if (is_add) {
		errno = 0;
		api_result = nvram_get_checked("sr_enable_x", &enable_value);
		saved_errno = errno;
		status = static_route_nvram_enabled_status(api_result, saved_errno,
						   enable_value, 0, &enabled);
		if (status != 0) {
			errno = status;
			logmessage(LOGNAME,
				   "cannot read static-route enable setting (errno=%d)",
				   status);
			return status;
		}
		if (!enabled)
			return 0;
	}
	if (!ifname || !*ifname)
		return EINVAL;
	route_buf = (char *)malloc(SR_BUF_LEN*sizeof(char));
	if (!route_buf) {
		logmessage(LOGNAME, "failed to allocate static route list (errno=%d)", ENOMEM);
		return ENOMEM;
	}
	status = fill_static_routes(route_buf, SR_BUF_LEN, ift);
	if (status != 0) {
		free(route_buf);
		return status;
	}
	status = 0;
	foreach(word, route_buf, next) {
		netmask = word;
		ipaddr = strsep(&netmask, ":");
		if (!ipaddr || !netmask)
			continue;
		gateway = netmask;
		netmask = strsep(&gateway, ":");
		if (!netmask || !gateway)
			continue;
		metric = gateway;
		gateway = strsep(&metric, ":");
		if (!gateway || !metric)
			continue;
		/* route_manip() uses inet_aton(), which accepts abbreviated and
		 * octal-looking IPv4 aliases. Reject them before either adding or
		 * deleting a route: a malformed persisted value must not be able
		 * to alias and remove a different kernel route. */
		if (!static_route_ipv4_address_is_valid(ipaddr) ||
		    !static_route_ipv4_netmask_is_valid(netmask) ||
		    !static_route_gateway_is_valid(gateway)) {
			route_status = EINVAL;
			status = route_status_accumulate(status, route_status);
			logmessage(LOGNAME,
				   "refusing invalid or ambiguous static route %s via %s (netmask %s)",
				   ipaddr, gateway, netmask);
			continue;
		}
		route_status = static_route_metric_parse(metric, &metric_value);
		if (route_status != 0) {
			status = route_status_accumulate(status, route_status);
			logmessage(LOGNAME,
				   "refusing invalid static route metric '%s' (error=%d)",
				   metric, route_status);
			continue;
		}
		route_status = is_add ?
			route_add(ifname, (int)metric_value, ipaddr, gateway, netmask) :
			route_del(ifname, (int)metric_value, ipaddr, gateway, netmask);
		if (is_add)
			route_status = route_status_idempotent_add(route_status);
		else
			route_status = route_status_idempotent_delete(route_status);
		status = route_status_accumulate(status, route_status);
		if (route_status != 0)
			logmessage(LOGNAME, "failed to %s static route %s via %s on %s (error=%d)",
				   is_add ? "add" : "delete", ipaddr, gateway, ifname,
				   route_status);
	}
	free(route_buf);
	return status;
}

char*
sanity_hostname(char *hname)
{
	char *c;

	for (c = hname; *c; c++) {
		if (*c == 0x20)
			*c = '_';
	}

	return hname;
}

char*
get_our_hostname(void)
{
	static char host_name[256];
	int status;

	status = rc_wan_nvram_copy_value(net_nvram_get_checked, NULL,
					 "computer_name", host_name,
					 sizeof(host_name));
	if (status != 0) {
		errno = status;
		return NULL;
	}
	if (!host_name[0] || !is_valid_hostname(host_name)) {
		status = rc_wan_nvram_copy_value(net_nvram_get_checked, NULL,
						 "productid", host_name,
						 sizeof(host_name));
		if (status != 0) {
			errno = status;
			return NULL;
		}
		/*
		 * computer_name was validated before this fallback, but productid is
		 * independent NVRAM data. Validate it before publishing to /etc/hosts.
		 */
		if (!host_name[0] || !is_valid_hostname(host_name)) {
			errno = EINVAL;
			return NULL;
		}
	}
	return sanity_hostname(host_name);
}

int
is_same_subnet(const char *ip1, const char *ip2, const char *msk)
{
	unsigned int addr1, addr2, mask;

	addr1 = ntohl(inet_addr(ip1));
	addr2 = ntohl(inet_addr(ip2));
	mask  = ntohl(inet_addr(msk));

	return (addr1 & mask) == (addr2 & mask);
}

int
is_same_subnet2(const char *ip1, const char *ip2, const char *msk1, const char *msk2)
{
	unsigned int addr1, addr2, mask, mask1, mask2;

	addr1 = ntohl(inet_addr(ip1));
	addr2 = ntohl(inet_addr(ip2));
	mask1 = ntohl(inet_addr(msk1));
	mask2 = ntohl(inet_addr(msk2));

	mask = (mask1 < mask2) ? mask1 : mask2;

	return (addr1 & mask) == (addr2 & mask);
}

static int
inspect_vlan_iface(const char *vlan_ifname, int *exists)
{
	int flags, probe_errno, status;

	if (!vlan_ifname || !*vlan_ifname || !exists) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	flags = get_interface_flags(vlan_ifname);
	probe_errno = errno;
	status = vlan_interface_probe_result(flags, probe_errno, exists);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME, "unable to inspect VLAN interface %s (status=%d)",
			   vlan_ifname, status);
	}

	return status;
}

static int
vlan_restore_admin_up(const char *ifname, int up)
{
	return ifconfig(ifname, up ? IFUP : 0, NULL, NULL);
}

static int
vlan_restore_mtu(const char *ifname, int mtu)
{
	return set_interface_mtu(ifname, mtu);
}

static int
vlan_restore_hwaddr(const char *ifname, const char *hwaddr)
{
	return set_interface_hwaddr(ifname, hwaddr);
}

static const vlan_interface_restore_ops_t vlan_restore_ops = {
	vlan_restore_admin_up,
	vlan_restore_mtu,
	vlan_restore_hwaddr
};

static int
create_vlan_iface_internal(const char *dev_ifname, int vid, int prio, int mtu,
			   const char *hwaddr, int do_up, int *created_out)
{
	char vlan_ifname[24], original_hwaddr_text[18];
	unsigned char original_hwaddr[6];
	int ret, saved_errno, created = 0, path_len;
	int vlan_exists, probe_status, original_flags = 0;
	int original_up = 0, original_mtu = 0;
	int restore_mtu = 0, restore_hwaddr = 0;
	int rollback_status, rollback_failures;

	if (created_out)
		*created_out = 0;
	if (!dev_ifname || !*dev_ifname || vid < 0 || vid > 4095) {
		errno = EINVAL;
		return EINVAL;
	}
	path_len = snprintf(vlan_ifname, sizeof(vlan_ifname), "%s.%d", dev_ifname, vid);
	if (path_len < 0 || path_len >= (int)sizeof(vlan_ifname)) {
		errno = ENAMETOOLONG;
		return ENAMETOOLONG;
	}

	probe_status = inspect_vlan_iface(vlan_ifname, &vlan_exists);
	if (probe_status != 0)
		return probe_status;
	if (!vlan_exists) {
		ret = vconfig_add_if(dev_ifname, (unsigned int)vid);
		if (ret != 0) {
			saved_errno = errno;
			probe_status = inspect_vlan_iface(vlan_ifname, &vlan_exists);
			if (probe_status != 0 || !vlan_exists) {
				errno = saved_errno;
				return ret;
			}
		} else
			created = 1;
	}

	/* Snapshot every requested attribute before mutating a reused VLAN. */
	if (!created) {
		original_flags = get_interface_flags(vlan_ifname);
		if (original_flags < 0) {
			saved_errno = errno ? errno : EIO;
			errno = saved_errno;
			return saved_errno;
		}
		original_up = (original_flags & IFF_UP) != 0;
		if (mtu >= 1280) {
			probe_status = get_interface_mtu_status(vlan_ifname, &original_mtu);
			if (probe_status != 0) {
				errno = probe_status;
				return probe_status;
			}
			restore_mtu = 1;
		}
		if (hwaddr) {
			probe_status = get_interface_hwaddr_status(vlan_ifname, original_hwaddr);
			if (probe_status != 0) {
				errno = probe_status;
				return probe_status;
			}
			path_len = snprintf(original_hwaddr_text, sizeof(original_hwaddr_text),
					    "%02X:%02X:%02X:%02X:%02X:%02X",
					    original_hwaddr[0], original_hwaddr[1],
					    original_hwaddr[2], original_hwaddr[3],
					    original_hwaddr[4], original_hwaddr[5]);
			if (path_len < 0 || path_len >= (int)sizeof(original_hwaddr_text)) {
				errno = EOVERFLOW;
				return EOVERFLOW;
			}
			restore_hwaddr = 1;
		}
		ret = ifconfig(vlan_ifname, 0, NULL, NULL);
		if (ret != 0)
			goto fail;
	}

	if (mtu >= 1280) {
		ret = set_interface_mtu(vlan_ifname, mtu);
		if (ret != 0)
			goto fail;
	}
	if (hwaddr) {
		ret = set_interface_hwaddr(vlan_ifname, hwaddr);
		if (ret != 0)
			goto fail;
	}
	if (do_up) {
		ret = ifconfig(vlan_ifname, IFUP, "0.0.0.0", NULL);
		if (ret != 0)
			goto fail;
	}
	/*
	 * The target 4.4 VLAN ioctl does not implement GET_VLAN_EGRESS_PRIORITY.
	 * Its setter changes the map only on success (allocation failure is
	 * returned before publication), so keep it last: a failed ioctl leaves
	 * the previous map intact and no later step can require its restoration.
	 */
	if (prio >= 0 && prio <= 7) {
		ret = vconfig_egress_map(vlan_ifname, 0, prio);
		if (ret != 0)
			goto fail;
	}
	if (created_out)
		*created_out = created;
	return 0;

fail:
	saved_errno = errno ? errno : EIO;
	if (created) {
		int cleanup_down_status, cleanup_delete_status, cleanup_status;

		cleanup_down_status = ifconfig(vlan_ifname, 0, NULL, NULL);
		cleanup_delete_status = vconfig_del_if(vlan_ifname);
		cleanup_status = vlan_interface_cleanup_status(cleanup_down_status,
							       cleanup_delete_status);
		if (vlan_interface_retain_ownership(created, cleanup_status)) {
			if (created_out)
				*created_out = 1;
			logmessage(LOGNAME,
				   "VLAN rollback incomplete for %s (down=%d delete=%d); retaining ownership",
				   vlan_ifname, cleanup_down_status, cleanup_delete_status);
		}
	} else {
		rollback_status = vlan_interface_restore_existing(
			&vlan_restore_ops, vlan_ifname, original_up,
			restore_mtu, original_mtu,
			restore_hwaddr, original_hwaddr_text, &rollback_failures);
		if (rollback_status != 0)
			logmessage(LOGNAME,
				   "VLAN rollback incomplete for reused interface %s (status=%d; failed_operations=%d)",
				   vlan_ifname, rollback_status, rollback_failures);
	}
	errno = saved_errno;
	return ret;
}

int
create_vlan_iface(const char *dev_ifname, int vid, int prio, int mtu,
		  const char *hwaddr, int do_up)
{
	return create_vlan_iface_internal(dev_ifname, vid, prio, mtu, hwaddr,
					  do_up, NULL);
}

int
create_vlan_iface_tracked(const char *dev_ifname, int vid, int prio, int mtu,
			  const char *hwaddr, int do_up, int *created_out)
{
	if (!created_out) {
		errno = EINVAL;
		return -1;
	}
	return create_vlan_iface_internal(dev_ifname, vid, prio, mtu, hwaddr,
					  do_up, created_out);
}

int
remove_vlan_iface(const char *vlan_ifname)
{
	int ret, vlan_exists;

	if (!vlan_ifname || !strchr(vlan_ifname, '.'))
		return 0;

	ret = inspect_vlan_iface(vlan_ifname, &vlan_exists);
	if (ret != 0)
		return ret;
	if (!vlan_exists)
		return 0;

	ret = ifconfig(vlan_ifname, 0, NULL, NULL);
	if (ret != 0)
		return ret;
	return vconfig_del_if(vlan_ifname);
}

static enum process_presence
iptv_proxy_process_presence(void *context, int *scan_error)
{
	const char *process_name = (const char *)context;
	struct process_snapshot snapshot;
	enum process_presence state;

	if (!process_name || !*process_name) {
		if (scan_error)
			*scan_error = EINVAL;
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	memset(&snapshot, 0, sizeof(snapshot));
	state = process_inventory_scan(process_name, &snapshot);
	if (scan_error)
		*scan_error = snapshot.error;
	if (state == PROCESS_PRESENCE_UNKNOWN)
		errno = snapshot.error ? snapshot.error : EIO;
	process_snapshot_release(&snapshot);
	return state;
}

static int
iptv_proxy_process_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static int
iptv_proxy_confirm_started(const char *process_name, int launch_status)
{
	return detached_daemon_start_postcondition_with_ops(
		launch_status, iptv_proxy_process_presence, iptv_proxy_process_wait,
		(void *)process_name, PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS,
		PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS,
		PROCESS_PRESENCE_START_PROBE_ATTEMPTS);
}

static int
iptv_proxy_process_stop(void *context)
{
	char *service_names[2];

	if (!context) {
		errno = EINVAL;
		return EINVAL;
	}
	service_names[0] = (char *)context;
	service_names[1] = NULL;
	return kill_services(service_names, 3, 1);
}

static int
iptv_proxy_rollback_failed_start(const char *process_name,
				 int start_status, int start_errno)
{
	int stop_status = 0;
	int stop_errno = 0;
	int scan_error = 0;
	int saved_errno;
	int result;
	enum process_presence final_state = PROCESS_PRESENCE_UNKNOWN;

	result = detached_daemon_start_rollback_with_grace_ops_and_errno(
		start_status, start_errno, iptv_proxy_process_stop,
		iptv_proxy_process_presence, iptv_proxy_process_wait,
		(void *)process_name, PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS,
		3U, &stop_status, &stop_errno, &final_state, &scan_error);
	saved_errno = errno;
	if (final_state == PROCESS_PRESENCE_ABSENT) {
		logmessage(LOGNAME,
			   "%s startup rollback confirmed process absent (stop_status=%d, stop_errno=%d)",
			   process_name, stop_status, stop_errno);
	} else {
		logmessage(LOGNAME,
			   "%s startup rollback incomplete (primary_status=%d, stop_status=%d, stop_errno=%d, process_state=%d, scan_error=%d)",
			   process_name, start_status, stop_status, stop_errno,
			   final_state, scan_error);
	}
	errno = saved_errno;
	return result;
}

static int
stop_udpxy_locked(void)
{
	char* svcs[] = { "udpxy", "msd_lite", NULL };

	return kill_services(svcs, 3, 1);
}

int
stop_udpxy(void)
{
	int lock_fd, status;
	lock_fd = net_iptv_proxy_lifecycle_lock_acquire("stop udpxy");
	if (lock_fd < 0) return errno > 0 ? errno : EIO;
	status = stop_udpxy_locked();
	return net_iptv_proxy_lifecycle_lock_finish(lock_fd, status, "stop udpxy");
}

static int
iptv_proxy_msd_lite_marker_publish(int is_msd_lite)
{
	int marker_api_result, marker_errno, marker_status;

	errno = 0;
	marker_api_result = nvram_set("msd_lite_enable",
				      iptv_proxy_msd_lite_marker_value(is_msd_lite));
	marker_errno = errno;
	marker_status = rc_wan_nvram_write_status(marker_api_result, marker_errno);
	if (marker_status != 0)
		errno = marker_status;
	return marker_status;
}

static int
start_udpxy_locked(char *wan_ifname)
{
	char validated_wan_ifname[16];
	int port = 0, port_status, port_enabled, interface_status, listener_status;
	int launch_status, scan_error = 0, saved_errno, launch_errno, marker_status;
#if defined (APP_MSD_LITE)
	char msd_lite_conf[] = "/etc/storage/msd_lite.conf";
#else
	char udpxy_port[16], udpxy_clients[16], udpxy_renew_period[16];
	unsigned int udpxy_clients_value, udpxy_renew_period_value;
#endif
	enum process_presence process_state;
	const char *process_name;
	struct iptv_proxy_udpxy_nvram_snapshot launch_snapshot;

	/*
	 * Read the enable port first so disabled services remain a no-op. Enabled
	 * UDPXY launch options are read again, together with the port, after the
	 * interface and process preflights have passed.
	 */
	port_status = net_iptv_proxy_udpxy_nvram_snapshot_read(
		&launch_snapshot, 0);
	if (port_status != 0) {
		errno = port_status;
		logmessage(LOGNAME,
			   "cannot read IPTV proxy port snapshot (status=%d)",
			   port_status);
		return port_status;
	}
	port = launch_snapshot.port;
	port_enabled = launch_snapshot.port_enabled;
	if (!port_enabled)
		return 0;

	/* UDPXY defaults to IPv4_ALL unless an explicit listen address is supplied. */
	listener_status = services_protected_listener_start_status("UDPXY");
	if (listener_status != 0)
		return listener_status;

	/* Validate the caller's interface before inventory, config writes or launch. */
	interface_status = wan_ifname_copy(validated_wan_ifname,
					   sizeof(validated_wan_ifname), wan_ifname);
	if (interface_status != 0) {
		errno = interface_status;
		logmessage(LOGNAME,
			   "refusing IPTV proxy startup: invalid WAN interface name (status=%d)",
			   interface_status);
		return interface_status;
	}

#if defined (APP_MSD_LITE)
	process_name = "msd_lite";
#else
	process_name = "udpxy";
#endif

	/* Do not replace a working relay or publish config on an incomplete scan. */
	process_state = iptv_proxy_process_presence((void *)process_name, &scan_error);
	if (process_state == PROCESS_PRESENCE_UNKNOWN) {
		saved_errno = scan_error > 0 ? scan_error : EIO;
		errno = saved_errno;
		logmessage(LOGNAME, "%s process inventory is UNKNOWN; refusing startup (errno=%d)",
			   process_name, saved_errno);
		return saved_errno;
	}
	if (process_state != PROCESS_PRESENCE_ABSENT) {
		saved_errno = process_state == PROCESS_PRESENCE_RUNNING ? EBUSY : EIO;
		errno = saved_errno;
		logmessage(LOGNAME, "%s is already present or its state is invalid; refusing duplicate startup",
			   process_name);
		return saved_errno;
	}

#if !defined (APP_MSD_LITE)
	/*
	 * Capture the enabled port and both UDPXY options in one transaction.
	 * This second snapshot prevents a UI update between the individual
	 * legacy reads from mixing launch settings from different generations.
	 */
	port_status = net_iptv_proxy_udpxy_nvram_snapshot_read(
		&launch_snapshot, 1);
	if (port_status != 0) {
		errno = port_status;
		logmessage(LOGNAME,
			   "cannot read coherent UDPXY launch settings (status=%d)",
			   port_status);
		return port_status;
	}
	if (!launch_snapshot.port_enabled)
		return 0;
	port = launch_snapshot.port;
	udpxy_clients_value = launch_snapshot.clients;
	udpxy_renew_period_value = launch_snapshot.mcast_refresh;
	/* Pass canonical, already range-checked decimals to udpxy's atoi parser. */
	snprintf(udpxy_clients, sizeof(udpxy_clients), "%u", udpxy_clients_value);
	snprintf(udpxy_renew_period, sizeof(udpxy_renew_period), "%u",
		 udpxy_renew_period_value);
	snprintf(udpxy_port, sizeof(udpxy_port), "%d", port);
#endif

#if defined (APP_MSD_LITE)
	{
		const char *src_conf = "/etc_ro/msd_lite.conf";
		int config_status;

		config_status = msd_lite_config_publish(
			src_conf, msd_lite_conf, validated_wan_ifname, port);
		if (config_status != 0) {
			logmessage(LOGNAME, "MSD Lite configuration publication failed (status=%d)",
				   config_status);
			return config_status;
		}
	}
#else
	/* UDPXY launch options were validated from the transaction snapshot above. */
#endif

	/*
	 * Option parsing/config preparation follows the first authorization
	 * check. Revalidate immediately before publishing the daemon type marker
	 * and executing so a concurrent firewall or mode revocation cannot
	 * launch a stale-authorized relay.
	 */
	listener_status = services_protected_listener_start_status("UDPXY");
	if (listener_status != 0) {
		errno = listener_status;
		logmessage(LOGNAME,
			   "refusing %s launch after runtime listener authorization was revoked (status=%d)",
			   process_name, listener_status);
		return listener_status;
	}

#if defined (APP_MSD_LITE)
	marker_status = iptv_proxy_msd_lite_marker_publish(1);
#else
	marker_status = iptv_proxy_msd_lite_marker_publish(0);
#endif
	if (marker_status != 0) {
		errno = marker_status;
		logmessage(LOGNAME,
			   "cannot publish IPTV proxy daemon type marker; refusing startup (status=%d)",
			   marker_status);
		return marker_status;
	}

	errno = 0;
#if defined (APP_MSD_LITE)
	launch_status = eval("/usr/bin/msd_lite", "-d", "-c", msd_lite_conf);
#else
	launch_status = eval("/usr/sbin/udpxy",
		"-m", validated_wan_ifname,
		"-p", udpxy_port,
		"-B", "65536",
		"-c", udpxy_clients,
		"-M", udpxy_renew_period
		);
#endif

	launch_status = rc_service_eval_failure_errno(launch_status, errno);
	launch_status = iptv_proxy_confirm_started(process_name, launch_status);
	if (launch_status != 0) {
		launch_errno = errno;
		logmessage(LOGNAME, "%s launch/readiness failed (status=%d errno=%d)",
			   process_name, launch_status, launch_errno ? launch_errno : EIO);
		launch_status = iptv_proxy_rollback_failed_start(
			process_name, launch_status, launch_errno);
	}
	return launch_status;
}

int
start_udpxy(char *wan_ifname)
{
	int lock_fd, status, readiness_status;
	lock_fd = net_iptv_proxy_lifecycle_lock_acquire("start udpxy");
	if (lock_fd < 0) return errno > 0 ? errno : EIO;
	readiness_status = iptv_proxy_bridge_preflight_status();
	if (readiness_status != 0) {
		errno = readiness_status;
		logmessage("IPTV",
			   "refusing udpxy startup because LAN bridge configuration/readiness is not confirmed (status=%d)",
			   readiness_status);
		return net_iptv_proxy_lifecycle_lock_finish(
			lock_fd, readiness_status, "start udpxy");
	}
	status = start_udpxy_locked(wan_ifname);
	return net_iptv_proxy_lifecycle_lock_finish(lock_fd, status, "start udpxy");
}



#if defined(APP_XUPNPD)
static int
xupnpd_binary_support_status(int *supported)
{
	int status;

	if (!supported) {
		errno = EINVAL;
		return EINVAL;
	}
	*supported = 0;
	status = check_if_file_exist_status("/usr/bin/xupnpd", supported);
	if (status < 0)
		status = errno > 0 ? errno : EIO;
	if (status != 0) {
		*supported = 0;
		errno = status;
	}
	return status;
}

int
is_xupnpd_support(void)
{
	int supported = 0;

	return xupnpd_binary_support_status(&supported) == 0 ? supported : 0;
}

static enum process_presence
xupnpd_process_presence(void *context, int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence state;

	(void)context;
	memset(&snapshot, 0, sizeof(snapshot));
	state = process_inventory_scan("xupnpd", &snapshot);
	if (scan_error)
		*scan_error = snapshot.error;
	if (state == PROCESS_PRESENCE_UNKNOWN)
		errno = snapshot.error ? snapshot.error : EIO;
	process_snapshot_release(&snapshot);
	return state;
}

static int
xupnpd_process_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static int
xupnpd_confirm_started(int launch_status)
{
	return xupnpd_daemon_start_postcondition_with_ops(
		launch_status, xupnpd_process_presence, xupnpd_process_wait,
		NULL, PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS,
		PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS,
		PROCESS_PRESENCE_START_PROBE_ATTEMPTS);
}

static int
xupnpd_config_directory_stage_create(void *context, const char *destination,
				     char *stage_path, size_t stage_path_size)
{
	int length;

	(void)context;
	if (!destination || !destination[0] || !stage_path ||
	    stage_path_size == 0)
		return EINVAL;
	length = snprintf(stage_path, stage_path_size, "%s.copy.XXXXXX",
			  destination);
	if (length < 0 || (size_t)length >= stage_path_size) {
		stage_path[0] = '\0';
		return ENAMETOOLONG;
	}
	if (!mkdtemp(stage_path)) {
		int status = errno ? errno : EIO;
		stage_path[0] = '\0';
		return status;
	}
	return 0;
}

static int
xupnpd_config_directory_stage_copy(void *context, const char *source,
				   const char *stage_path)
{
	int wait_status, command_errno, status;

	(void)context;
	errno = 0;
	wait_status = doSystem("cp -rf %s/. %s", source, stage_path);
	command_errno = errno;
	status = rc_service_system_command_status(wait_status, command_errno);
	if (status != 0)
		errno = status;
	return status;
}

static int
xupnpd_config_directory_stage_prepare(void *context, const char *source,
				      const char *stage_path)
{
	struct stat source_stat, stage_stat;

	(void)context;
	if (lstat(source, &source_stat) != 0)
		return errno ? errno : EIO;
	if (S_ISLNK(source_stat.st_mode) || !S_ISDIR(source_stat.st_mode))
		return ENOTDIR;
	if (lstat(stage_path, &stage_stat) != 0)
		return errno ? errno : EIO;
	if (S_ISLNK(stage_stat.st_mode) || !S_ISDIR(stage_stat.st_mode))
		return ENOTDIR;
	if (chmod(stage_path, source_stat.st_mode & 07777) != 0)
		return errno ? errno : EIO;
	return 0;
}

static int
xupnpd_config_directory_stage_validate(void *context,
				       const char *stage_path)
{
	(void)context;
	return xupnpd_config_directory_validate(stage_path);
}

static int
xupnpd_config_directory_stage_sync(void *context, const char *stage_path)
{
	(void)context;
	if (xupnpd_config_directory_sync_tree(stage_path) != 0)
		return errno ? errno : EIO;
	return 0;
}

static int
xupnpd_config_directory_stage_publish(void *context, char *stage_path,
				      const char *destination)
{
	struct stat st;

	(void)context;
	if (lstat(destination, &st) == 0)
		return EEXIST;
	if (errno != ENOENT)
		return errno ? errno : EIO;
	if (rename(stage_path, destination) != 0)
		return errno ? errno : EIO;

	/*
	 * rename() has made the complete tree visible. From this point a parent
	 * fsync failure is a durability warning, not a failed staging tree:
	 * preserve the visible directory and never try to discard its old name.
	 */
	stage_path[0] = '\0';
	if (config_file_sync_parent(destination) != 0)
		return errno ? errno : EIO;
	return 0;
}

static int
xupnpd_config_directory_stage_discard(void *context, const char *stage_path)
{
	int wait_status, command_errno, status;

	(void)context;
	errno = 0;
	wait_status = doSystem("rm -rf %s", stage_path);
	command_errno = errno;
	status = rc_service_system_command_status(wait_status, command_errno);
	if (status != 0)
		errno = status;
	return status;
}

static const struct xupnpd_config_directory_copy_ops
xupnpd_config_directory_copy_ops = {
	xupnpd_config_directory_stage_create,
	xupnpd_config_directory_stage_copy,
	xupnpd_config_directory_stage_prepare,
	xupnpd_config_directory_stage_validate,
	xupnpd_config_directory_stage_sync,
	xupnpd_config_directory_stage_publish,
	xupnpd_config_directory_stage_discard
};

static int
xupnpd_config_copy_directory_atomically(const char *source,
					const char *destination)
{
	char stage_path[PATH_MAX] = "";
	int cleanup_status = 0, status;

	status = xupnpd_config_directory_copy_publish_with_ops(
		source, destination, &xupnpd_config_directory_copy_ops, NULL,
		stage_path, sizeof(stage_path), &cleanup_status);
	if (cleanup_status != 0)
		logmessage(LOGNAME,
			   "xupnpd staging cleanup failed (status=%d); recovery path retained at %s",
			   cleanup_status, stage_path);
	return status;
}

static int
stop_xupnpd_locked(void)
{
	char *svcs[] = { "xupnpd", NULL };
	enum process_presence process_state;
	int scan_error = 0, stop_needed = 0;
	int stop_status, status, saved_errno;

	process_state = xupnpd_process_presence(NULL, &scan_error);
	status = xupnpd_daemon_stop_preflight(
		process_state, scan_error, &stop_needed);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "xupnpd stop refused because process inventory is unknown (status=%d)",
			   status);
		return status;
	}
	if (!stop_needed)
		return 0;

	stop_status = kill_services(svcs, 3, 1);
	if (stop_status != 0) {
		saved_errno = errno > 0 ? errno :
			(stop_status > 0 ? stop_status : EIO);
		errno = saved_errno;
		logmessage(LOGNAME,
			   "xupnpd process stop command failed (status=%d errno=%d)",
			   stop_status, saved_errno);
		return stop_status;
	}

	scan_error = 0;
	process_state = xupnpd_process_presence(NULL, &scan_error);
	status = xupnpd_daemon_stop_postcondition(process_state, scan_error);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "xupnpd process remains present or unknown after stop (status=%d)",
			   status);
		return status;
	}
	return 0;
}

int
stop_xupnpd(void)
{
	int lock_fd, status;
	lock_fd = net_iptv_proxy_lifecycle_lock_acquire("stop xupnpd");
	if (lock_fd < 0) return errno > 0 ? errno : EIO;
	status = stop_xupnpd_locked();
	return net_iptv_proxy_lifecycle_lock_finish(lock_fd, status, "stop xupnpd");
}


static int
start_xupnpd_locked(char *wan_ifname)
{
	int i, xport = 0, xport_status, xport_enabled, has_daemon, launch_status;
	int listener_status;
	int config_status, saved_errno, sync_status, config_fd, scan_error, path_length;
	int launch_errno, binary_status, binary_supported = 0;
	unsigned int sync_interruptions = 0;
	enum process_presence process_state;
	int copy_storage, directory_status, copy_status, publish_cleanup_status;
	FILE *fp1 = NULL, *fp2 = NULL, *fp3 = NULL, *fp4 = NULL;
	char tmp1[128], tmp2[128], line[256], lan_addr[16], xport_text[16];
	char common_path[128] = "", runtime_path[128] = "";
	char common_stage[160] = "", runtime_stage[160] = "";
	char common_backup[192] = "", runtime_backup[192] = "";
	char *dir_src = "/etc_ro/xupnpd";
	char *dir_dst = "/etc/storage/xupnpd";
	char *xdir1[] = { "config", "playlists", NULL };
	char *xdir2[] = { "plugins", "profiles", NULL };
	char *xlua[] = { "_http", "_m3u", "_main", "_mime", "_soap", "_ssdp", "_webapp", NULL };

	/* A missing/empty enable port remains the legacy disabled value (0). */
	xport_status = rc_wan_nvram_copy_value(net_nvram_get_checked, NULL,
					       "xupnpd_enable_x", xport_text,
					       sizeof(xport_text));
	if (xport_status == 0)
		xport_status = rc_wan_nvram_parse_int_value(xport_text, &xport);
	if (xport_status != 0) {
		errno = xport_status;
		logmessage(LOGNAME,
			   "cannot read xupnpd enable-port selector (status=%d)",
			   xport_status);
		return xport_status;
	}
	xport_status = iptv_proxy_enable_port_status(xport, &xport_enabled);
	if (xport_status != 0) {
		errno = xport_status;
		logmessage(LOGNAME,
			   "refusing xupnpd startup: configured port is out of range (%d)",
			   xport);
		return xport_status;
	}
	if (!xport_enabled)
		return 0;

	/* Protect the XUPnPD HTTP listener with the shared firewall authorization. */
	listener_status = services_protected_listener_start_status("XUPnPD");
	if (listener_status != 0)
		return listener_status;

	if (!xupnpd_config_valid_interface(wan_ifname))
		return EINVAL;

	config_status = rc_wan_nvram_copy_value(net_nvram_get_checked, NULL,
						"lan_ipaddr_t", lan_addr,
						sizeof(lan_addr));
	if (config_status != 0) {
		errno = config_status;
		logmessage(LOGNAME,
			   "cannot read AP LAN address for xupnpd configuration (status=%d)",
			   config_status);
		return config_status;
	}
	if (!xupnpd_config_valid_ipv4(lan_addr))
		return EINVAL;

	/* A complete procfs inventory is required before touching the live PID
	 * file or publishing configuration. UNKNOWN is never an empty process set. */
	process_state = xupnpd_process_presence(NULL, &scan_error);
	if (process_state == PROCESS_PRESENCE_UNKNOWN) {
		saved_errno = scan_error ? scan_error : EIO;
		errno = saved_errno;
		logmessage(LOGNAME, "xupnpd inventory UNKNOWN; refusing startup (errno=%d)",
			   saved_errno);
		return saved_errno;
	}
	if (process_state != PROCESS_PRESENCE_ABSENT) {
		errno = EBUSY;
		logmessage(LOGNAME, "xupnpd is already present; refusing duplicate startup");
		return EBUSY;
	}

	/* Only a confirmed-absent daemon may use executable presence to decide
	 * whether this optional service is installed. Preserve stat failures. */
	binary_status = xupnpd_binary_support_status(&binary_supported);
	if (binary_status != 0) {
		errno = binary_status;
		logmessage(LOGNAME,
			   "cannot inspect xupnpd executable; refusing startup (status=%d)",
			   binary_status);
		return binary_status;
	}
	if (!binary_supported)
		return 0;

	{
		int status = xupnpd_config_directory_trusted_validate("/etc", geteuid());
		if (status == 0)
			status = xupnpd_config_directory_trusted_validate(
				"/etc/storage", geteuid());
		if (status != 0) {
			logmessage(LOGNAME,
				   "xupnpd storage path is not trusted (status=%d)", status);
			return status;
		}
	}

	directory_status = xupnpd_config_ensure_directory(dir_dst, 0755);
	if (directory_status != 0) {
		logmessage(LOGNAME, "xupnpd storage directory creation/validation failed (status=%d)",
			   directory_status);
		return directory_status;
	}
	directory_status = xupnpd_config_directory_trusted_validate(dir_dst, geteuid());
	if (directory_status != 0) {
		logmessage(LOGNAME, "xupnpd application storage directory is not trusted (status=%d)",
			   directory_status);
		return directory_status;
	}

	for (i=0; xdir1[i]; i++) {
		snprintf(tmp2, sizeof(tmp2), "%s/%s", dir_dst, xdir1[i]);
		directory_status = xupnpd_config_ensure_directory(tmp2, 0755);
		if (directory_status != 0) {
			logmessage(LOGNAME, "xupnpd storage subdirectory %s is unsafe (status=%d)",
				   tmp2, directory_status);
			return directory_status;
		}
	}
	snprintf(tmp2, sizeof(tmp2), "%s/config", dir_dst);
	{
		int status = xupnpd_config_directory_trusted_validate(tmp2, geteuid());
		if (status != 0) {
			logmessage(LOGNAME, "xupnpd config directory is unsafe (status=%d)", status);
			return status;
		}
	}

	if (unlink("/var/run/xupnpd.pid") != 0 && errno != ENOENT) {
		directory_status = errno ? errno : EIO;
		logmessage(LOGNAME, "xupnpd stale pid cleanup failed (status=%d)",
			   directory_status);
		return directory_status;
	}

	copy_storage = get_mtd_size("Storage") > 0x10000;
	for (i=0; xdir2[i]; i++) {
		snprintf(tmp2, sizeof(tmp2), "%s/%s", dir_dst, xdir2[i]);
		snprintf(tmp1, sizeof(tmp1), "%s/%s", dir_src, xdir2[i]);
		directory_status = xupnpd_config_directory_validate(tmp1);
		if (directory_status != 0) {
			logmessage(LOGNAME, "xupnpd read-only source directory %s is unsafe (status=%d)",
				   tmp1, directory_status);
			return directory_status;
		}
		directory_status = xupnpd_config_subdirectory_validate(
			tmp2, tmp1, !copy_storage);
		if (directory_status == ENOENT) {
			if (copy_storage) {
				copy_status = xupnpd_config_copy_directory_atomically(tmp1, tmp2);
				if (copy_status != 0) {
					logmessage(LOGNAME,
						   "xupnpd storage copy %s failed (status=%d)",
						   tmp1, copy_status);
					return copy_status;
				}
			} else if (symlink(tmp1, tmp2) != 0 && errno != EEXIST) {
				directory_status = errno ? errno : EIO;
				logmessage(LOGNAME,
					   "xupnpd storage link %s -> %s failed (status=%d)",
					   tmp2, tmp1, directory_status);
				return directory_status;
			}
			directory_status = xupnpd_config_subdirectory_validate(
				tmp2, tmp1, !copy_storage);
		}
		if (directory_status == 0 && copy_storage)
			directory_status = xupnpd_config_directory_trusted_validate(tmp2, geteuid());
		if (directory_status != 0) {
			logmessage(LOGNAME,
				   "xupnpd storage subdirectory %s validation failed (status=%d)",
				   tmp2, directory_status);
			return directory_status;
		}
	}

	for (i=0; xlua[i]; i++) {
		snprintf(tmp2, sizeof(tmp2), "%s/xupnpd%s.lua", dir_dst, xlua[i]);
		if (unlink(tmp2) != 0 && errno != ENOENT) {
			directory_status = errno ? errno : EIO;
			logmessage(LOGNAME,
				   "xupnpd stale Lua file cleanup %s failed (status=%d)",
				   tmp2, directory_status);
			return directory_status;
		}
	}

	snprintf(tmp1, sizeof(tmp1), "%s/xupnpd%s.lua", dir_src, "");
	snprintf(tmp2, sizeof(tmp2), "%s/xupnpd%s.lua", dir_dst, "");
	{
		struct stat lua_stat;
		if (lstat(tmp2, &lua_stat) == 0) {
			if (S_ISLNK(lua_stat.st_mode)) {
				logmessage(LOGNAME, "xupnpd runtime Lua path is a symlink");
				return ELOOP;
			}
			if (!S_ISREG(lua_stat.st_mode)) {
				logmessage(LOGNAME, "xupnpd runtime Lua path is not a regular file");
				return EINVAL;
			}
		} else {
			if (errno != ENOENT) {
				directory_status = errno ? errno : EIO;
				logmessage(LOGNAME,
					   "xupnpd runtime Lua path inspection failed (status=%d)",
					   directory_status);
				return directory_status;
			}
			{
				int copy_wait_status, copy_errno;

				errno = 0;
				copy_wait_status = doSystem("cp -f %s %s", tmp1, tmp2);
				copy_errno = errno;
				copy_status = rc_service_system_command_status(
					copy_wait_status, copy_errno);
				if (copy_status != 0) {
					int cleanup_status = unlink(tmp2);
					int cleanup_errno = errno;

					if (cleanup_status != 0 && cleanup_errno != ENOENT)
						logmessage(LOGNAME,
							   "xupnpd partial Lua cleanup %s failed (errno=%d)",
							   tmp2, cleanup_errno);
					logmessage(LOGNAME,
							   "xupnpd runtime Lua copy %s failed (status=%d, wait_status=%d, errno=%d)",
							   tmp1, copy_status, copy_wait_status, copy_errno);
					errno = copy_status;
					return copy_status;
				}
			}

		}
	}

	/*
	 * Stage both generated Lua files completely before publishing either.
	 * The pair publisher snapshots both old paths and restores the first if
	 * the second rename fails, avoiding a mixed-generation config set.
	 */
	path_length = snprintf(common_path, sizeof(common_path),
			       "%s/config/common.lua", dir_dst);
	if (path_length < 0 || (size_t)path_length >= sizeof(common_path)) {
		config_status = ENAMETOOLONG;
		goto xupnpd_config_prepare_failed;
	}
	path_length = snprintf(runtime_path, sizeof(runtime_path),
			       "%s/xupnpd.lua", dir_dst);
	if (path_length < 0 || (size_t)path_length >= sizeof(runtime_path)) {
		config_status = ENAMETOOLONG;
		goto xupnpd_config_prepare_failed;
	}

	config_fd = xupnpd_config_tempfile_open(common_path, common_stage,
						sizeof(common_stage));
	if (config_fd < 0) {
		config_status = errno ? errno : EIO;
		goto xupnpd_config_prepare_failed;
	}
	fp1 = fdopen(config_fd, "w");
	if (fp1 == NULL) {
		config_status = errno ? errno : EIO;
		close(config_fd);
		goto xupnpd_config_prepare_failed;
	}
	fp2 = xupnpd_config_source_open(common_path);
	if (fp2 == NULL) {
		config_status = errno ? errno : EIO;
		goto xupnpd_config_prepare_failed;
	}
	config_status = 0;
	while (fgets(line, sizeof(line), fp2)) {
		if (strstr(line, "mcast_interface") && !strstr(line, "--"))
			snprintf(line, sizeof(line), "cfg[\"mcast_interface\"]=\"%s\"\n", wan_ifname);
		else if (strstr(line, "http_port") && !strstr(line, "--"))
			snprintf(line, sizeof(line), "cfg[\"http_port\"]=%d\n", xport);
		if (fputs(line, fp1) == EOF) {
			config_status = errno ? errno : EIO;
			break;
		}
	}
	if (config_status == 0 && ferror(fp2))
		config_status = errno ? errno : EIO;
	if (fclose(fp2) != 0 && config_status == 0)
		config_status = errno ? errno : EIO;
	fp2 = NULL;
	if (config_status == 0 && fflush(fp1) != 0)
		config_status = errno ? errno : EIO;
	if (config_status == 0 && ferror(fp1))
		config_status = errno ? errno : EIO;
	if (config_status == 0) {
		rc_io_retry_progress(&sync_interruptions);
		do {
			errno = 0;
			sync_status = fsync(fileno(fp1));
		} while (sync_status != 0 &&
			 rc_io_retry_on_eintr(errno, &sync_interruptions));
		if (sync_status != 0)
			config_status = errno ? errno : EIO;
	}
	if (config_status != 0)
		goto xupnpd_config_prepare_failed;

	has_daemon = 0;
	config_fd = xupnpd_config_tempfile_open(runtime_path, runtime_stage,
						sizeof(runtime_stage));
	if (config_fd < 0) {
		config_status = errno ? errno : EIO;
		goto xupnpd_config_prepare_failed;
	}
	fp3 = fdopen(config_fd, "w");
	if (fp3 == NULL) {
		config_status = errno ? errno : EIO;
		close(config_fd);
		goto xupnpd_config_prepare_failed;
	}
	fp4 = xupnpd_config_source_open(runtime_path);
	if (fp4 == NULL) {
		config_status = errno ? errno : EIO;
		goto xupnpd_config_prepare_failed;
	}
	config_status = 0;
	while (fgets(line, sizeof(line), fp4)) {
		if (strstr(line, "cfg.mcast_interface=") && !strstr(line, "--"))
			snprintf(line, sizeof(line), "cfg.mcast_interface='%s'\n", wan_ifname);
		else if (strstr(line, "cfg.http_port=") && !strstr(line, "--"))
			snprintf(line, sizeof(line), "cfg.http_port=%d\n", xport);
		else if (strstr(line, "cfg.udpxy_url=")) {
			char *lua_rem = "--";
			char udpxy_port_text[16], udpxy_enable_text[8];
			int udpxy_port = 0, udpxy_status, udpxy_enabled;

			udpxy_status = rc_wan_nvram_copy_value(net_nvram_get_checked, NULL,
							"udpxy_enable_x", udpxy_port_text,
							sizeof(udpxy_port_text));
			if (udpxy_status == 0)
				udpxy_status = rc_wan_nvram_parse_int_value(udpxy_port_text, &udpxy_port);
			if (udpxy_status != 0) {
				config_status = udpxy_status;
				errno = config_status;
				logmessage(LOGNAME, "cannot read IPTV proxy port while preparing xupnpd configuration (status=%d)",
					   config_status);
				break;
			}
			udpxy_status = iptv_proxy_enabled_ports_distinct_status(
				xport, udpxy_port);
			if (udpxy_status != 0) {
				config_status = udpxy_status;
				errno = config_status;
				logmessage(LOGNAME,
					   "XUPnPD and UDPXY HTTP ports conflict or are invalid (status=%d)",
					   config_status);
				break;
			}
			udpxy_status = rc_wan_nvram_copy_value(net_nvram_get_checked, NULL,
							"xupnpd_udpxy", udpxy_enable_text,
							sizeof(udpxy_enable_text));
			if (udpxy_status != 0) {
				config_status = udpxy_status;
				errno = config_status;
				logmessage(LOGNAME, "cannot read xupnpd IPTV proxy integration setting (status=%d)",
					   config_status);
				break;
			}
			udpxy_status = xupnpd_config_boolean_status(
				udpxy_enable_text, &udpxy_enabled);
			if (udpxy_status != 0) {
				config_status = udpxy_status;
				errno = config_status;
				logmessage(LOGNAME,
					   "invalid xupnpd IPTV proxy integration selector (status=%d)",
					   config_status);
				break;
			}
			if (udpxy_port > 1023 && udpxy_enabled)
				lua_rem = "";
			if (udpxy_port == 0)
				udpxy_port = 4022;
			snprintf(line, sizeof(line), "%scfg.udpxy_url='http://%s:%d'\n", lua_rem, lan_addr, udpxy_port);
		}
		else if (strstr(line, "cfg.daemon") && !strstr(line, "--")) {
			snprintf(line, sizeof(line), "cfg.daemon=true\n");
			has_daemon = 1;
		}
		if (fputs(line, fp3) == EOF) {
			config_status = errno ? errno : EIO;
			break;
		}
	}
	if (config_status == 0 && ferror(fp4))
		config_status = errno ? errno : EIO;
	if (fclose(fp4) != 0 && config_status == 0)
		config_status = errno ? errno : EIO;
	fp4 = NULL;
	if (config_status == 0 && fflush(fp3) != 0)
		config_status = errno ? errno : EIO;
	if (config_status == 0 && ferror(fp3))
		config_status = errno ? errno : EIO;
	if (config_status == 0) {
		rc_io_retry_progress(&sync_interruptions);
		do {
			errno = 0;
			sync_status = fsync(fileno(fp3));
		} while (sync_status != 0 &&
			 rc_io_retry_on_eintr(errno, &sync_interruptions));
		if (sync_status != 0)
			config_status = errno ? errno : EIO;
	}
	if (config_status != 0)
		goto xupnpd_config_prepare_failed;

	path_length = snprintf(common_backup, sizeof(common_backup),
			       "%s.rollback.XXXXXX", common_path);
	if (path_length < 0 || (size_t)path_length >= sizeof(common_backup)) {
		config_status = ENAMETOOLONG;
		goto xupnpd_config_prepare_failed;
	}
	path_length = snprintf(runtime_backup, sizeof(runtime_backup),
			       "%s.rollback.XXXXXX", runtime_path);
	if (path_length < 0 || (size_t)path_length >= sizeof(runtime_backup)) {
		config_status = ENAMETOOLONG;
		goto xupnpd_config_prepare_failed;
	}

	sync_status = dnsmasq_file_publish_pair_with_cleanup_status(
		fp1, common_stage, common_path, common_backup,
		fp3, runtime_stage, runtime_path, runtime_backup,
		DNSMASQ_FILE_PRESERVE_MODE, &publish_cleanup_status);
	fp1 = NULL;
	fp3 = NULL;
	if (sync_status != 0) {
		saved_errno = errno ? errno : EIO;
		if (publish_cleanup_status != 0)
			logmessage(LOGNAME,
				   "xupnpd could not close unprocessed staged config stream after pair publication failure (errno=%d)",
				   publish_cleanup_status);
		if (common_backup[0])
			logmessage(LOGNAME,
				   "xupnpd common.lua recovery copy retained at %s",
				   common_backup);
		if (runtime_backup[0])
			logmessage(LOGNAME,
				   "xupnpd.lua recovery copy retained at %s",
				   runtime_backup);
		errno = saved_errno;
		return saved_errno;
	}

	/* Config preparation can take several seconds; recheck immediately before
	 * launch to avoid racing another RC/UI start request. */
	process_state = xupnpd_process_presence(NULL, &scan_error);
	if (process_state == PROCESS_PRESENCE_UNKNOWN) {
		saved_errno = scan_error ? scan_error : EIO;
		errno = saved_errno;
		logmessage(LOGNAME, "xupnpd inventory UNKNOWN before launch; refusing (errno=%d)",
			   saved_errno);
		return saved_errno;
	}
	if (process_state != PROCESS_PRESENCE_ABSENT) {
		errno = EBUSY;
		logmessage(LOGNAME, "xupnpd appeared before launch; refusing duplicate startup");
		return EBUSY;
	}

	/*
	 * Config staging and directory publication can take long enough for
	 * runtime firewall/mode authorization to be revoked. Recheck at the
	 * launch boundary while still holding the IPTV lifecycle lock.
	 */
	listener_status = services_protected_listener_start_status("XUPnPD");
	if (listener_status != 0) {
		errno = listener_status;
		logmessage(LOGNAME,
			   "refusing xupnpd launch after runtime listener authorization was revoked (status=%d)",
			   listener_status);
		return listener_status;
	}

	errno = 0;
	if (has_daemon) {
		launch_status = eval("/usr/bin/xupnpd");
		launch_status = rc_service_eval_failure_errno(launch_status, errno);
	} else {
		launch_status = system("/usr/bin/xupnpd &");
		launch_status = rc_service_system_command_status(launch_status, errno);
	}
	launch_status = xupnpd_confirm_started(launch_status);
	if (launch_status != 0) {
		launch_errno = errno;
		logmessage(LOGNAME,
			   "xupnpd launch/readiness failed (status=%d errno=%d)",
			   launch_status, launch_errno ? launch_errno : EIO);
		launch_status = iptv_proxy_rollback_failed_start(
			"xupnpd", launch_status, launch_errno);
	}
	return launch_status;

xupnpd_config_prepare_failed:
	saved_errno = config_status ? config_status : (errno ? errno : EIO);
	if (fp2)
		fclose(fp2);
	if (fp4)
		fclose(fp4);
	if (fp1)
		fclose(fp1);
	if (fp3)
		fclose(fp3);
	if (common_stage[0] && dnsmasq_file_discard(common_stage) != 0)
		logmessage(LOGNAME, "xupnpd common.lua staging cleanup failed: %s", common_stage);
	if (runtime_stage[0] && dnsmasq_file_discard(runtime_stage) != 0)
		logmessage(LOGNAME, "xupnpd.lua staging cleanup failed: %s", runtime_stage);
	errno = saved_errno;
	logmessage(LOGNAME, "xupnpd config pair preparation failed (status=%d)", saved_errno);
	return saved_errno;
}

int
start_xupnpd(char *wan_ifname)
{
	int lock_fd, status, readiness_status;
	lock_fd = net_iptv_proxy_lifecycle_lock_acquire("start xupnpd");
	if (lock_fd < 0) return errno > 0 ? errno : EIO;
	readiness_status = iptv_proxy_bridge_preflight_status();
	if (readiness_status != 0) {
		errno = readiness_status;
		logmessage("IPTV",
			   "refusing xupnpd startup because LAN bridge configuration/readiness is not confirmed (status=%d)",
			   readiness_status);
		return net_iptv_proxy_lifecycle_lock_finish(
			lock_fd, readiness_status, "start xupnpd");
	}
	status = start_xupnpd_locked(wan_ifname);
	return net_iptv_proxy_lifecycle_lock_finish(lock_fd, status, "start xupnpd");
}


#endif

int
start_iptv_proxies(char *wan_ifname)
{
	int lock_fd, status, readiness_status, udpxy_start_errno;
#if defined(APP_XUPNPD)
	int xupnpd_start_status, xupnpd_start_errno;
#endif

	lock_fd = net_iptv_proxy_lifecycle_lock_acquire("start IPTV proxy set");
	if (lock_fd < 0) return errno > 0 ? errno : EIO;
	readiness_status = iptv_proxy_bridge_preflight_status();
	if (readiness_status != 0) {
		errno = readiness_status;
		logmessage("IPTV",
			   "refusing proxy startup because LAN bridge configuration/readiness is not confirmed (status=%d)",
			   readiness_status);
		return net_iptv_proxy_lifecycle_lock_finish(
			lock_fd, readiness_status, "start IPTV proxy set");
	}

	/* A detached launcher may return -1; snapshot errno before the next start. */
	errno = 0;
	status = start_udpxy_locked(wan_ifname);
	udpxy_start_errno = errno;
	status = rc_service_start_status_with_errno(
		0, status, udpxy_start_errno);
#if defined(APP_XUPNPD)
	errno = 0;
	xupnpd_start_status = start_xupnpd_locked(wan_ifname);
	xupnpd_start_errno = errno;
	status = rc_service_start_status_with_errno(
		status, xupnpd_start_status, xupnpd_start_errno);
#endif
	return net_iptv_proxy_lifecycle_lock_finish(lock_fd, status, "start IPTV proxy set");
}

static int
stop_igmpproxy_with_viptv_locked(char *wan_ifname, const char *viptv_iflast)
{
	char *svcs[] = { "udpxy", "msd_lite", "igmpproxy", NULL };
	int vlan_exists = 0;
	int vlan_status;

	if (wan_ifname && viptv_iflast && *viptv_iflast) {
		vlan_status = inspect_vlan_iface(viptv_iflast, &vlan_exists);
		if (vlan_status != 0) {
			errno = vlan_status;
			logmessage("IPTV",
				   "cannot determine IPTV VLAN presence before proxy stop (status=%d)",
				   vlan_status);
			return vlan_status;
		}
		if (vlan_exists && strcmp(wan_ifname, viptv_iflast))
			return 0;
	}
#if defined(APP_XUPNPD)
	/*
	 * Keep the detached-daemon identity preflight/postcondition on every
	 * stop path. A bulk name-wide kill here would bypass UNKNOWN fail-closed.
	 */
	{
		int xupnpd_status = stop_xupnpd_locked();

		if (xupnpd_status != 0) {
			logmessage("IPTV",
				   "refusing proxy group stop because XUPnPD identity-checked stop failed (status=%d)",
				   xupnpd_status);
			return xupnpd_status;
		}
	}
#endif
	return kill_services(svcs, 3, 1);
}

static int
stop_igmpproxy_locked(char *wan_ifname)
{
	char viptv_iflast[IFNAMSIZ];
	int nvram_status;

	if (!wan_ifname)
		return stop_igmpproxy_with_viptv_locked(NULL, NULL);
	nvram_status = net_nvram_copy_setting_status(
		"viptv_ifname", viptv_iflast, sizeof(viptv_iflast));
	if (nvram_status != 0) {
		errno = nvram_status;
		logmessage("IPTV", "cannot read IPTV VLAN interface; refusing proxy stop (status=%d)",
			   nvram_status);
		return nvram_status;
	}
	return stop_igmpproxy_with_viptv_locked(wan_ifname, viptv_iflast);
}

/*
 * Internal cross-file adapter. The caller must already hold the IPTV proxy
 * lifecycle lock; this deliberately does not reacquire or release it.
 */
int
stop_iptv_proxies_locked_for_wan_teardown(void)
{
	return stop_igmpproxy_locked(NULL);
}

/*
 * Firmware update snapshots must observe the IPTV proxy group atomically
 * with respect to BOUND/DECONFIG callbacks and normal proxy start/stop paths.
 * Those paths all use this same lifecycle lock; without it a scan can combine
 * members from opposite sides of a concurrent group transition.
 */
int
iptv_proxy_daemon_group_snapshot_status(enum process_presence *members_out,
					size_t member_count)
{
	static const char *const process_names[] = {
		"igmpproxy", "udpxy", "msd_lite", "xupnpd"
	};
	struct process_snapshot process;
	int lock_fd, status, scan_error;
	size_t i;

	if (!members_out ||
	    member_count != sizeof(process_names) / sizeof(process_names[0])) {
		errno = EINVAL;
		return EINVAL;
	}
	for (i = 0; i < member_count; i++)
		members_out[i] = PROCESS_PRESENCE_UNKNOWN;

	lock_fd = net_iptv_proxy_lifecycle_lock_acquire(
		"snapshot IPTV proxy group");
	if (lock_fd < 0)
		return errno > 0 ? errno : EIO;

	status = 0;
	for (i = 0; i < member_count; i++) {
		memset(&process, 0, sizeof(process));
		members_out[i] = process_inventory_scan(process_names[i], &process);
		scan_error = process.error;
		process_snapshot_release(&process);
		status = process_inventory_presence_errno(
			members_out[i], scan_error, 0);
		if (status != 0) {
			logmessage(LOGNAME,
				   "cannot snapshot IPTV proxy %s under lifecycle lock (status=%d)",
				   process_names[i], status);
			break;
		}
	}

	if (status != 0)
		errno = status;
	else
		errno = 0;
	status = net_iptv_proxy_lifecycle_lock_finish(
		lock_fd, status, "group snapshot");
	if (status != 0) {
		if (status < 0)
			status = errno > 0 ? errno : EIO;
		errno = status;
		return status;
	}
	errno = 0;
	return 0;
}


struct iptv_proxy_stop_request {
	char *wan_ifname;
	const char *viptv_ifname;
};

static int
iptv_proxy_stop_request_run(void *context)
{
	struct iptv_proxy_stop_request *request =
		(struct iptv_proxy_stop_request *)context;

	if (!request) {
		errno = EINVAL;
		return EINVAL;
	}
	return stop_igmpproxy_with_viptv_locked(
		request->wan_ifname, request->viptv_ifname);
}

int
stop_igmpproxy(char *wan_ifname)
{
	int lock_fd, status;
	lock_fd = net_iptv_proxy_lifecycle_lock_acquire("stop igmpproxy and IPTV proxies");
	if (lock_fd < 0) return errno > 0 ? errno : EIO;
	status = stop_igmpproxy_locked(wan_ifname);
	return net_iptv_proxy_lifecycle_lock_finish(lock_fd, status, "stop igmpproxy and IPTV proxies");
}


static int
start_igmpproxy_with_settings_locked(char *wan_ifname,
			      const struct iptv_proxy_nvram_settings *settings,
			      int bridge_config_status)
{
	struct igmpproxy_config_values config_values;
	const char *altnet_mask = "0.0.0.0/0";
	char *igmpproxy_conf = "/etc/igmpproxy.conf";
	char validated_wan_ifname[IFNAMSIZ];
	struct iptv_proxy_stop_request stop_request;
	int interface_status, bridge_readiness_status, stop_status;
	int config_status, launch_status, scan_error = 0, saved_errno;
	int launch_errno, vlan_exists = 0, vlan_status, config_cleanup_status = 0;
	char *retained_config_path = NULL;
	int start_status = 0;
	enum process_presence process_state;

	if (settings == NULL)
		return EINVAL;
	interface_status = wan_ifname_copy(validated_wan_ifname,
					   sizeof(validated_wan_ifname), wan_ifname);
	if (interface_status != 0) {
		errno = interface_status;
		logmessage("IPTV",
			   "refusing proxy startup: invalid WAN interface name (status=%d)",
			   interface_status);
		return interface_status;
	}
	wan_ifname = validated_wan_ifname;
	if (settings->viptv_ifname[0]) {
		vlan_status = inspect_vlan_iface(settings->viptv_ifname,
						 &vlan_exists);
		if (vlan_status != 0) {
			errno = vlan_status;
			logmessage("IPTV",
				   "cannot determine IPTV VLAN presence before proxy start (status=%d)",
				   vlan_status);
			return vlan_status;
		}
		if (vlan_exists && strcmp(wan_ifname, settings->viptv_ifname))
			return 0;
	}

	/*
	 * A failed bridge preflight must not stop udpxy/igmpproxy/xupnpd that are
	 * still serving the old LAN identity. Check readiness before any stop.
	 */
	bridge_readiness_status = iptv_proxy_bridge_start_status(
		bridge_config_status, lan_interface_readiness_status());
	stop_request.wan_ifname = wan_ifname;
	stop_request.viptv_ifname = settings->viptv_ifname;
	stop_status = iptv_proxy_restart_stop_after_preflight(
		bridge_readiness_status, iptv_proxy_stop_request_run, &stop_request);
	if (bridge_readiness_status != 0) {
		errno = bridge_readiness_status;
		logmessage("IPTV",
			   "proxy restart aborted before stop because LAN bridge readiness is not confirmed (status=%d)",
			   bridge_readiness_status);
		return rc_first_service_start_status(start_status,
						     bridge_readiness_status);
	}
	if (stop_status != 0) {
		logmessage("IPTV", "proxy restart aborted because an existing proxy did not stop (status=%d)",
			   stop_status);
		return stop_status;
	}
	start_status = rc_first_service_start_status(start_status, start_udpxy_locked(wan_ifname));
#if defined(APP_XUPNPD)
	start_status = rc_first_service_start_status(start_status, start_xupnpd_locked(wan_ifname));
#endif
	if (!settings->enabled)
		return start_status;

	process_state = iptv_proxy_process_presence((void *)"igmpproxy", &scan_error);
	if (process_state == PROCESS_PRESENCE_UNKNOWN) {
		saved_errno = scan_error > 0 ? scan_error : EIO;
		errno = saved_errno;
		logmessage("IPTV", "igmpproxy process inventory is UNKNOWN; refusing startup (errno=%d)",
			   saved_errno);
		return rc_first_service_start_status(start_status, saved_errno);
	}
	if (process_state != PROCESS_PRESENCE_ABSENT) {
		saved_errno = process_state == PROCESS_PRESENCE_RUNNING ? EBUSY : EIO;
		errno = saved_errno;
		logmessage("IPTV", "igmpproxy is already present or its state is invalid; refusing duplicate startup");
		return rc_first_service_start_status(start_status, saved_errno);
	}
	altnet_mask = igmpproxy_config_altnet_or_default(settings->altnet);
	config_values.upstream_interface = wan_ifname;
	config_values.altnet = (char *)altnet_mask;
	config_values.downstream_interface = IFNAME_BR;
	config_values.quickleave = settings->quickleave;
	config_status = igmpproxy_config_publish(
		igmpproxy_conf, &config_values, &retained_config_path,
		&config_cleanup_status);
	if (retained_config_path != NULL) {
		logmessage("IPTV",
			   "igmpproxy staged config cleanup failed (status=%d); recovery file retained at %s",
			   config_cleanup_status, retained_config_path);
		free(retained_config_path);
	}
	if (config_status != 0) {
		logmessage("IPTV", "igmpproxy config publication failed (status=%d)",
			   config_status);
		return rc_first_service_start_status(start_status, config_status);
	}
	errno = 0;
	launch_status = eval("/bin/igmpproxy", igmpproxy_conf);
	launch_status = rc_service_eval_failure_errno(launch_status, errno);
	launch_status = iptv_proxy_confirm_started("igmpproxy", launch_status);
	if (launch_status != 0) {
		launch_errno = errno;
		logmessage("IPTV", "igmpproxy launch/readiness failed (status=%d errno=%d)",
			   launch_status, launch_errno ? launch_errno : EIO);
		launch_status = iptv_proxy_rollback_failed_start(
			"igmpproxy", launch_status, launch_errno);
	}
	return rc_first_service_start_status(start_status, launch_status);
}

static int
start_igmpproxy_locked(char *wan_ifname)
{
	struct iptv_proxy_nvram_settings settings;
	int nvram_status;
	int bridge_readiness_status;

	if (!wan_ifname || !wan_ifname[0])
		return EINVAL;
	nvram_status = net_iptv_proxy_nvram_settings_read(&settings);
	if (nvram_status != 0) {
		errno = nvram_status;
		logmessage("IPTV", "cannot read proxy settings; refusing transition (status=%d)",
			   nvram_status);
		return nvram_status;
	}
	bridge_readiness_status = iptv_proxy_bridge_preflight_status();
	return start_igmpproxy_with_settings_locked(
		wan_ifname, &settings, bridge_readiness_status);
}

int
start_igmpproxy(char *wan_ifname)
{
	int lock_fd, status;
	lock_fd = net_iptv_proxy_lifecycle_lock_acquire("start igmpproxy and IPTV proxies");
	if (lock_fd < 0) return errno > 0 ? errno : EIO;
	status = start_igmpproxy_locked(wan_ifname);
	return net_iptv_proxy_lifecycle_lock_finish(lock_fd, status, "start igmpproxy and IPTV proxies");
}


static int
restart_iptv_locked(int is_ap_mode)
{
	int operation_status;
	int bridge_config_status;
	int bridge_readiness_status;
	int fallback_wan_status = 0;
	struct iptv_proxy_stop_request stop_request;
	int stop_status;
	int start_status = 0;
	int vlan_exists = 0;
	char *wan_ifname = NULL;
	char fallback_wan_ifname[IFNAMSIZ];
	char fallback_wan_ifname_value[IFNAMSIZ];
	struct iptv_proxy_nvram_settings proxy_settings;

	/* Snapshot policy and resolve an existing VLAN or fallback WAN before changing the bridge. */
	if (!is_ap_mode) {
		operation_status = net_iptv_proxy_nvram_settings_read(&proxy_settings);
		if (operation_status != 0) {
			errno = operation_status;
			logmessage("IPTV", "cannot read proxy settings; refusing restart before bridge changes (status=%d)",
				   operation_status);
			return operation_status;
		}

		if (proxy_settings.viptv_ifname[0]) {
			operation_status = inspect_vlan_iface(
				proxy_settings.viptv_ifname, &vlan_exists);
			if (operation_status != 0) {
				errno = operation_status;
				logmessage("IPTV",
					   "cannot determine IPTV VLAN presence before bridge changes (status=%d)",
					   operation_status);
				return operation_status;
			}
		}

		operation_status = get_wan_unit_value_copy_status(
			0, "ifname", fallback_wan_ifname_value,
			sizeof(fallback_wan_ifname_value));
		fallback_wan_status = wan_ifname_snapshot_status(
			operation_status, fallback_wan_ifname_value,
			fallback_wan_ifname, sizeof(fallback_wan_ifname));
		if (fallback_wan_status != 0 && !vlan_exists) {
			errno = fallback_wan_status;
			logmessage("IPTV",
				   "cannot read or validate MAN WAN interface before bridge changes (status=%d)",
				   fallback_wan_status);
			return fallback_wan_status;
		}
		wan_ifname = vlan_exists ? proxy_settings.viptv_ifname :
			fallback_wan_ifname;
	}

	bridge_config_status = config_bridge(is_ap_mode);
	operation_status = bridge_config_status;
	start_status = rc_first_service_start_status(start_status, operation_status);

	if (!is_ap_mode) {
		/* Bridge setup may bring up a previously absent IPTV VLAN. */
		vlan_exists = 0;
		if (proxy_settings.viptv_ifname[0]) {
			operation_status = inspect_vlan_iface(
				proxy_settings.viptv_ifname, &vlan_exists);
			if (operation_status != 0) {
				errno = operation_status;
				logmessage("IPTV",
					   "cannot determine IPTV VLAN presence after bridge setup (status=%d)",
					   operation_status);
				return rc_first_service_start_status(start_status,
								     operation_status);
			}
		}
		wan_ifname = vlan_exists ? proxy_settings.viptv_ifname :
			fallback_wan_ifname;
		if (!vlan_exists && fallback_wan_status != 0) {
			errno = fallback_wan_status;
			logmessage("IPTV",
				   "cannot use MAN WAN fallback after bridge setup (status=%d)",
				   fallback_wan_status);
			return rc_first_service_start_status(start_status,
								     fallback_wan_status);
		}
		operation_status = start_igmpproxy_with_settings_locked(
			wan_ifname, &proxy_settings, bridge_config_status);
		return rc_first_service_start_status(start_status, operation_status);
	}

	bridge_readiness_status = iptv_proxy_bridge_start_status(
		bridge_config_status, lan_interface_readiness_status());
	stop_request.wan_ifname = NULL;
	stop_request.viptv_ifname = NULL;
	stop_status = iptv_proxy_restart_stop_after_preflight(
		bridge_readiness_status, iptv_proxy_stop_request_run, &stop_request);
	if (bridge_readiness_status != 0) {
		errno = bridge_readiness_status;
		logmessage("IPTV",
			   "AP-mode proxy restart aborted before stop because LAN bridge readiness is not confirmed (status=%d)",
		   bridge_readiness_status);
		return rc_first_service_start_status(start_status,
						     bridge_readiness_status);
	}
	if (stop_status != 0) {
		logmessage("IPTV", "AP-mode proxy restart aborted because an existing proxy did not stop (status=%d)",
			   stop_status);
		return rc_first_service_start_status(start_status, stop_status);
	}
	start_status = rc_first_service_start_status(start_status, start_udpxy_locked(IFNAME_BR));
#if defined(APP_XUPNPD)
	start_status = rc_first_service_start_status(start_status, start_xupnpd_locked(IFNAME_BR));
#endif
	return start_status;
}

int
restart_iptv(int is_ap_mode)
{
	int lock_fd, status;
	lock_fd = net_iptv_proxy_lifecycle_lock_acquire("restart IPTV proxies");
	if (lock_fd < 0) return errno > 0 ? errno : EIO;
	status = restart_iptv_locked(is_ap_mode);
	return net_iptv_proxy_lifecycle_lock_finish(lock_fd, status, "restart IPTV proxies");
}


int
flush_conntrack_table(char *ip)
{
	return rc_conntrack_flush_apply(ip, fput_string);
}

int
flush_route_caches(void)
{
	int command_status;

	errno = 0;
	command_status = eval("ip", "route", "flush", "cache");
	return rc_service_eval_failure_errno(command_status, errno);
}

int
clear_if_route4(char *ifname)
{
	int command_status;

	if (!ifname || !ifname[0])
		return EINVAL;

	/* Keep the interface name as one argv element; never interpolate it into a shell. */
	errno = 0;
	command_status = eval("ip", "route", "flush", "dev", ifname, "scope", "global");
	return rc_service_eval_failure_errno(command_status, errno);
}

int
is_ftp_conntrack_loaded(int ftp_port0, int ftp_port1)
{
	char ports_use[64] = {0};
	char ports_val[64];

	if (module_param_get("nf_conntrack_ftp", "ports", ports_use, sizeof(ports_use)))
		return 0;

	if (ftp_port0 || ftp_port1)
	{
		if (ftp_port0 && ftp_port1)
			sprintf(ports_val, "%d,%d", ftp_port0, ftp_port1);
		else if (ftp_port0)
			sprintf(ports_val, "%d", ftp_port0);
		else
			sprintf(ports_val, "%d", ftp_port1);
		
		if (strcmp(ports_val, ports_use) == 0)
			return 2;
	}

	return 1;
}

#if defined (USE_HW_NAT)
static int
is_hwnat_loaded_status(void)
{
	return is_module_loaded_status("hw_nat");
}


static int
hwnat_set_wan_vid(int wan_vid)
{
	int status;

	errno = 0;
	status = module_param_set_int("hw_nat", "wan_vid", wan_vid);
	if (status == 0)
		return 0;

	return errno ? errno : EIO;
}

static int
hwnat_report_command_status(const char *operation, int command_status,
			    int saved_errno)
{
	int status = rc_hwnat_command_status_policy(command_status, saved_errno);

	if (status != 0)
		logmessage(LOGNAME, "%s failed (status=%d)", operation, status);
	return status;
}

static int
hwnat_set_radio_registration(const char *ifname, int enabled)
{
	int command_status, saved_errno;

	errno = 0;
	command_status = doSystem("iwpriv %s set hw_nat_register=%d", ifname, enabled);
	saved_errno = errno;
	return hwnat_report_command_status("Hardware NAT radio registration",
					   command_status, saved_errno);
}

static int
hwnat_set_ipv6_nat_debug(int enabled)
{
	int command_status, saved_errno;

	errno = 0;
	command_status = doSystem("echo 7 %d > /sys/kernel/debug/hnat/hnat_setting",
				   enabled);
	saved_errno = errno;
	return hwnat_report_command_status("Hardware NAT IPv6 debug setting",
					   command_status, saved_errno);
}

static int
hwnat_configure(int wan_vid, int hwnat_allow)
{
	const char *hwnat_status = "Disabled";
	int module_loaded;
	int status;

	if (!hwnat_allow) {
		logmessage(LOGNAME, "%s: %s", "Hardware NAT/Routing", hwnat_status);
		return 0;
	}

	module_loaded = is_hwnat_loaded_status();
	if (module_loaded < 0) {
		status = -module_loaded;
		logmessage(LOGNAME, "Hardware NAT/Routing: cannot verify module state (status=%d)",
			   status);
		return status;
	}

	status = rc_hwnat_configure_policy(hwnat_allow, module_loaded == 1, wan_vid,
					   hwnat_set_wan_vid);
	if (status != 0) {
		if (wan_vid < 0)
			logmessage(LOGNAME, "Hardware NAT/Routing: retaining current WAN VID; lookup failed (status=%d)",
				   status);
		else
			logmessage(LOGNAME, "Hardware NAT/Routing: failed to set WAN VID %d (status=%d)",
				   wan_vid, status);
		return status;
	}
	if (!module_loaded) {
		logmessage(LOGNAME, "%s: %s", "Hardware NAT/Routing", hwnat_status);
		return 0;
	}

	hwnat_status = "Enabled, IPoE/PPPoE offload [WAN]<->[LAN/WLAN]";
	logmessage(LOGNAME, "%s: %s", "Hardware NAT/Routing", hwnat_status);
	return 0;
}
#endif /* USE_HW_NAT */

#if defined (USE_SFE)
static int
sfe_set_skip_to_bridge_ingress(int skip)
{
	return fput_int("/sys/fast_classifier/skip_to_bridge_ingress", skip);
}
#endif

void
hw_vlan_tx_map(int idx, int vid)
{
	char vlan_tx_data[16];

	/* use slots 6..10 for custom VID
	   NOTE: slots 11..15 used by hw_nat WiFi/USB offload */
	if (vid < 6 || idx < 6 || idx > 10)
		return;

	/* map VLAN VID to raeth (for support RT3883/MT7620 HW_VLAN_TX with VID > 15) */
	snprintf(vlan_tx_data, sizeof(vlan_tx_data), "%d: %d", idx, vid);

#if defined (CONFIG_RALINK_RT3883)
	fput_string("/proc/rt3883/vlan_tx", vlan_tx_data);
#elif defined (CONFIG_RALINK_MT7620)
	fput_string("/proc/mt7620/vlan_tx", vlan_tx_data);
#endif
}

int
reload_nat_modules(void)
{
	int loaded_ftp, ftp_module_loaded, ftp_reconfigure_allowed;
	int needed_ftp0 = 0;
	int needed_ftp1 = 0;
	int needed_sip = 0;
	int needed_h323 = 0;
	int needed_pptp = 0;
	int wan_nat_x = 0;
	int nat_settings_status;
	struct nvram_transaction nat_nvram_transaction;
	struct rc_nat_helper_settings nat_settings;
	int reload_status = 0;
	int module_status;
	int is_ap_mode, ap_mode_status;
	static const rc_module_load_ops_t module_ops = {
		module_smart_load, is_module_loaded_status
	};
	static const rc_module_unload_ops_t module_unload_ops = {
		module_smart_unload, is_module_loaded_status
	};
	rc_module_load_requirement_t pptp_modules[2] = {
		{ "nf_conntrack_pptp", NULL, 1 },
		{ "nf_nat_pptp", NULL, 0 }
	};
	rc_module_load_requirement_t h323_modules[2] = {
		{ "nf_conntrack_h323", NULL, 1 },
		{ "nf_nat_h323", NULL, 0 }
	};
	rc_module_load_requirement_t sip_modules[2] = {
		{ "nf_conntrack_sip", NULL, 1 },
		{ "nf_nat_sip", NULL, 0 }
	};
	rc_module_load_requirement_t ftp_modules[2] = {
		{ "nf_conntrack_ftp", NULL, 0 },
		{ "nf_nat_ftp", NULL, 0 }
	};
#if defined (USE_HW_NAT) || defined (USE_SFE)
	int hwnat_settings_status;
	struct rc_nat_offload_settings nat_offload_settings;
#endif
#if defined (USE_HW_NAT)
	char hnat_param[80];
	int hwnat_wan_vid = -1;
	int hwnat_allow;
	int hw_nat_mode;
	int hwnat_loaded = 0;
	int ipv6_nat;
#endif
#if defined (USE_SFE)
	int sfe_enable;
	int sfe_loaded;
#endif

	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	if (ap_mode_status != 0) {
		logmessage(LOGNAME,
			   "aborting NAT helper reload because AP/router mode cannot be verified (status=%d)",
			   ap_mode_status);
		return ap_mode_status;
	}

	nat_settings_status = rc_nat_helper_settings_read(
		is_ap_mode, net_nvram_transaction_begin, net_nvram_transaction_get,
		net_nvram_transaction_end, &nat_nvram_transaction, &nat_settings);
	if (nat_settings_status != 0) {
		errno = nat_settings_status;
		logmessage(LOGNAME,
			   "aborting NAT helper reload because module settings cannot be read coherently (status=%d)",
			   nat_settings_status);
		return nat_settings_status;
	}

	wan_nat_x = nat_settings.wan_nat_x;
	if (!is_ap_mode) {
		needed_ftp0 = nat_settings.ftp0_port;
		needed_ftp1 = nat_settings.ftp1_port;
		needed_pptp = nat_settings.pptp_enabled;
		needed_h323 = nat_settings.h323_enabled;
		needed_sip = nat_settings.sip_enabled;
	}

#if defined (USE_HW_NAT) || defined (USE_SFE)
	hwnat_settings_status = rc_nat_offload_settings_read(
#if defined (USE_HW_NAT)
		1,
#else
		0,
#endif
#if defined (USE_SFE)
		1,
#else
		0,
#endif
		net_nvram_transaction_begin, net_nvram_transaction_get,
		net_nvram_transaction_end, &nat_nvram_transaction,
		&nat_offload_settings);
	if (hwnat_settings_status != 0) {
		errno = hwnat_settings_status;
		logmessage(LOGNAME,
			   "aborting NAT/offload reload because hardware/software acceleration settings cannot be read coherently (status=%d)",
			   hwnat_settings_status);
		return hwnat_settings_status;
	}
#if defined (USE_HW_NAT)
	hwnat_allow = nat_offload_settings.hwnat_allowed;
	hw_nat_mode = nat_offload_settings.hw_nat_mode;
	ipv6_nat = nat_offload_settings.ipv6_nat;
#endif
#if defined (USE_SFE)
	sfe_enable = nat_offload_settings.sfe_enabled;
#endif
#endif

	pptp_modules[1].required = (wan_nat_x != 0);
	h323_modules[1].required = (wan_nat_x != 0);
	sip_modules[1].required = (wan_nat_x != 0);

#if defined (USE_HW_NAT)
	if (!hwnat_allow) {
		/* The strict unload helper handles absent, loaded and unknown states. */
		module_status = rc_module_unload_verified("hw_nat", 0,
							 &module_unload_ops);
		if (module_status != 0) {
			logmessage(LOGNAME, "Hardware NAT disable requested but hw_nat state could not be cleared (status=%d)",
				   module_status);
			reload_status = rc_first_service_start_status(reload_status,
								 module_status);
		}
	} else {
		hwnat_loaded = is_hwnat_loaded_status();
		if (hwnat_loaded < 0) {
			module_status = -hwnat_loaded;
			logmessage(LOGNAME, "Hardware NAT requested but module state cannot be verified (status=%d)",
				   module_status);
			reload_status = rc_first_service_start_status(reload_status,
								 module_status);
		}
	}
#endif

	/* Configured ALGs are required; keep trying independent modules after one fails. */
	if (needed_pptp) {
		module_status = rc_module_load_requirements_apply(pptp_modules, 2, &module_ops);
		if (module_status != 0) {
			logmessage(LOGNAME, "PPTP conntrack/NAT helper load failed (status=%d)", module_status);
			reload_status = rc_first_service_start_status(reload_status, module_status);
		}
	}
	if (!needed_pptp || wan_nat_x == 0) {
		module_status = rc_module_unload_verified("nf_nat_pptp", 1,
							 &module_unload_ops);
		if (module_status != 0) {
			logmessage(LOGNAME, "PPTP NAT helper remains loaded while disabled (status=%d)",
				   module_status);
			reload_status = rc_first_service_start_status(reload_status,
								 module_status);
		}
	}

	if (needed_h323) {
		module_status = rc_module_load_requirements_apply(h323_modules, 2, &module_ops);
		if (module_status != 0) {
			logmessage(LOGNAME, "H.323 conntrack/NAT helper load failed (status=%d)", module_status);
			reload_status = rc_first_service_start_status(reload_status, module_status);
		}
	}
	if (!needed_h323 || wan_nat_x == 0) {
		module_status = rc_module_unload_verified("nf_nat_h323", 1,
							 &module_unload_ops);
		if (module_status != 0) {
			logmessage(LOGNAME, "H.323 NAT helper remains loaded while disabled (status=%d)",
				   module_status);
			reload_status = rc_first_service_start_status(reload_status,
								 module_status);
		}
	}

	if (needed_sip) {
		module_status = rc_module_load_requirements_apply(sip_modules, 2, &module_ops);
		if (module_status != 0) {
			logmessage(LOGNAME, "SIP conntrack/NAT helper load failed (status=%d)", module_status);
			reload_status = rc_first_service_start_status(reload_status, module_status);
		}
	}
	if (!needed_sip || wan_nat_x == 0) {
		module_status = rc_module_unload_verified("nf_nat_sip", 1,
							 &module_unload_ops);
		if (module_status != 0) {
			logmessage(LOGNAME, "SIP NAT helper remains loaded while disabled (status=%d)",
				   module_status);
			reload_status = rc_first_service_start_status(reload_status,
								 module_status);
		}
	}

	ftp_module_loaded = is_module_loaded_status("nf_conntrack_ftp");
	ftp_reconfigure_allowed = 1;
	if (ftp_module_loaded < 0) {
		module_status = -ftp_module_loaded;
		logmessage(LOGNAME, "Cannot verify nf_conntrack_ftp module state; preserving current helpers (status=%d)",
			   module_status);
		reload_status = rc_first_service_start_status(reload_status, module_status);
		ftp_reconfigure_allowed = 0;
		loaded_ftp = 0;
	} else {
		loaded_ftp = ftp_module_loaded == 1 ?
			is_ftp_conntrack_loaded(needed_ftp0, needed_ftp1) : 0;
	}
	if (ftp_reconfigure_allowed && ftp_module_loaded == 1 && loaded_ftp == 0) {
		/* A failed parameter read is not the same as an absent module. */
		logmessage(LOGNAME, "Cannot read active nf_conntrack_ftp ports; preserving the current helper");
		reload_status = rc_first_service_start_status(reload_status, EIO);
		ftp_reconfigure_allowed = 0;
	} else if (ftp_reconfigure_allowed && loaded_ftp == 1) {
		/* Remove the NAT consumer before changing conntrack module parameters. */
		module_status = rc_module_unload_verified("nf_nat_ftp", 0,
							 &module_unload_ops);
		if (module_status != 0) {
			logmessage(LOGNAME, "Cannot reconfigure FTP helper while nf_nat_ftp is still referenced (status=%d)",
				   module_status);
			reload_status = rc_first_service_start_status(reload_status,
								 module_status);
			ftp_reconfigure_allowed = 0;
		}
		if (ftp_reconfigure_allowed) {
			module_status = rc_module_unload_verified("nf_conntrack_ftp", 0,
								 &module_unload_ops);
			if (module_status != 0) {
				logmessage(LOGNAME, "Cannot reconfigure FTP helper while nf_conntrack_ftp is still referenced (status=%d)",
					   module_status);
				reload_status = rc_first_service_start_status(reload_status,
									 module_status);
				ftp_reconfigure_allowed = 0;
			}
		}
		if (ftp_reconfigure_allowed)
			loaded_ftp = 0;
	}

	if (ftp_reconfigure_allowed && (needed_ftp0 || needed_ftp1)) {
		char ports_val[32];

		if (needed_ftp0 && needed_ftp1)
			snprintf(ports_val, sizeof(ports_val), "ports=%d,%d", needed_ftp0, needed_ftp1);
		else if (needed_ftp0)
			snprintf(ports_val, sizeof(ports_val), "ports=%d", needed_ftp0);
		else
			snprintf(ports_val, sizeof(ports_val), "ports=%d", needed_ftp1);

		ftp_modules[0].module_param = ports_val;
		ftp_modules[0].required = (loaded_ftp != 2);
		ftp_modules[1].required = (wan_nat_x != 0);
		module_status = rc_module_load_requirements_apply(ftp_modules, 2, &module_ops);
		if (module_status != 0) {
			logmessage(LOGNAME, "FTP conntrack/NAT helper load failed (status=%d)", module_status);
			reload_status = rc_first_service_start_status(reload_status, module_status);
		}
		if (ftp_modules[0].required &&
		    is_ftp_conntrack_loaded(needed_ftp0, needed_ftp1) != 2) {
			logmessage(LOGNAME, "nf_conntrack_ftp did not retain the requested ports");
			reload_status = rc_first_service_start_status(reload_status, EIO);
		}
	} else if (ftp_reconfigure_allowed && loaded_ftp == 2 && wan_nat_x != 0) {
		ftp_modules[1].required = 1;
		module_status = rc_module_load_requirements_apply(ftp_modules, 2, &module_ops);
		if (module_status != 0) {
			logmessage(LOGNAME, "FTP NAT helper load failed (status=%d)", module_status);
			reload_status = rc_first_service_start_status(reload_status, module_status);
		}
	}

#if defined (USE_HW_NAT)
	if (hwnat_allow)
	{
		hwnat_wan_vid = get_vlan_vid_wan();
		if (hwnat_wan_vid < 0) {
			logmessage(LOGNAME, "Hardware NAT/Routing: skipping WAN VID load/update after checked VLAN/PVID lookup failure (%d)",
				   hwnat_wan_vid);
		} else if (hwnat_loaded == 0) {
			snprintf(hnat_param, sizeof(hnat_param), "wan_vid=%d", hwnat_wan_vid);
			module_status = rc_module_load_verified("hw_nat", hnat_param,
								&module_ops);
			if (module_status == 0) {
				hwnat_loaded = 1;
			} else {
				logmessage(LOGNAME, "Hardware NAT requested but hw_nat failed to load (status=%d); continuing without hardware offload",
					   module_status);
				reload_status = rc_first_service_start_status(reload_status,
									 module_status);
				hwnat_loaded = 0;
			}
		}
#if defined (USE_MT7615_AP) || defined (USE_MT7915_AP) || defined (USE_MT76X2_AP)
		if (hwnat_loaded == 1) {
			module_status = rc_hwnat_configure_radio_policy(
					hwnat_allow, 1, hw_nat_mode,
						ipv6_nat, IFNAME_2G_MAIN, IFNAME_5G_MAIN,
						hwnat_set_radio_registration, hwnat_set_ipv6_nat_debug);
			if (module_status != 0) {
				logmessage(LOGNAME, "Hardware NAT radio configuration incomplete (status=%d)",
					   module_status);
				reload_status = rc_first_service_start_status(reload_status,
								 module_status);
			}
		}
#endif
	}

	module_status = hwnat_configure(hwnat_wan_vid, hwnat_allow);
	if (module_status != 0)
		reload_status = rc_first_service_start_status(reload_status,
							 module_status);
#endif
#if defined (USE_SFE)
	if (sfe_enable) {
		module_status = rc_module_load_verified("fast_classifier", NULL, &module_ops);
		if (module_status == 0) {
			sfe_loaded = 1;
		} else {
			sfe_loaded = 0;
			reload_status = rc_first_service_start_status(reload_status,
								 module_status);
			logmessage(LOGNAME, "Software flow offload requested but fast_classifier failed verification (status=%d); continuing without SFE",
				   module_status);
		}
	} else {
		module_status = rc_module_unload_verified("fast_classifier", 1,
						 &module_unload_ops);
		sfe_loaded = 0;
		if (module_status != 0) {
			logmessage(LOGNAME, "Software flow offload disable requested but fast_classifier remains loaded or its state is unknown (status=%d)",
				   module_status);
			reload_status = rc_first_service_start_status(reload_status,
								 module_status);
		}
	}
	if (sfe_loaded) {
		module_status = rc_sfe_configure_policy(sfe_enable,
						       sfe_set_skip_to_bridge_ingress);
		if (module_status != 0) {
			logmessage(LOGNAME, "SFE is loaded but skip_to_bridge_ingress configuration failed (status=%d); continuing without configured SFE acceleration",
				   module_status);
			reload_status = rc_first_service_start_status(reload_status,
								 module_status);
		}
	}
#endif

	if (reload_status != 0)
		errno = reload_status;
	return reload_status;
}

int
restart_firewall_rules(int *router_mode)
{
	int is_ap_mode, status;

	if (!router_mode) {
		errno = EINVAL;
		return EINVAL;
	}
	*router_mode = 0;
	status = get_ap_mode_status(&is_ap_mode);
	if (status != 0) {
		logmessage(LOGNAME,
			   "aborting firewall restart because AP/router mode cannot be verified (status=%d)",
			   status);
		return status;
	}
	if (is_ap_mode)
		return 0;

	*router_mode = 1;
	status = start_firewall_ex();
	return status;
}

int
restart_firewall(void)
{
	/*
	 * UPnP authorization is a boot snapshot owned by PID 1. A short-lived
	 * RC applet must defer the complete firewall/UPnP transaction rather
	 * than interpreting its uninitialized copy of that snapshot as DENY.
	 */
	if (getpid() != 1)
		return notify_rc_status(RCN_RESTART_FIREWALL);
	return restart_firewall_with_upnp_lifecycle_lock();
}

static int
write_ipv4_forward_sysctl(void *context, int enabled)
{
	(void)context;
	return fput_int("/proc/sys/net/ipv4/ip_forward", enabled);
}

int
set_ipv4_forward(int is_on)
{
	return rc_ipv4_forward_apply(is_on, write_ipv4_forward_sysctl, NULL);
}

int
set_nf_conntrack(void)
{
	char *nf_max_conn_text = NULL;
	int i_nf_val, api_result, saved_errno, status, fallback;

#if (BOARD_RAM_SIZE < 32)
	int i_nf_lim = 4096;
#elif (BOARD_RAM_SIZE < 64)
	int i_nf_lim = 16384;
#elif (BOARD_RAM_SIZE < 128)
	int i_nf_lim = 65536;
#elif (BOARD_RAM_SIZE < 256)
	int i_nf_lim = 262144;
#else
	int i_nf_lim = 327680;
#endif

	/*
	 * Preserve the default on small-memory targets without allowing it to
	 * exceed the target's configured conntrack ceiling.
	 */
	fallback = i_nf_lim < 16384 ? i_nf_lim : 16384;
	errno = 0;
	api_result = nvram_get_checked("nf_max_conn", &nf_max_conn_text);
	saved_errno = errno;
	status = rc_wan_nvram_legacy_int_range_status(
		api_result, saved_errno, nf_max_conn_text, 4096, i_nf_lim,
		fallback, &i_nf_val);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "cannot read conntrack limit from NVRAM (status=%d)",
			   status);
		return status;
	}

	return fput_int("/proc/sys/net/nf_conntrack_max", i_nf_val);
}

struct rc_tcp_syncookies_context {
	int enabled;
	int syncookies_status;
};

static int
write_tcp_syncookies_operation(void *opaque, unsigned int operation)
{
	struct rc_tcp_syncookies_context *context =
		(struct rc_tcp_syncookies_context *)opaque;

	switch (operation) {
	case 0:
		context->syncookies_status =
			fput_int("/proc/sys/net/ipv4/tcp_syncookies", context->enabled);
		return context->syncookies_status;
	case 1:
		return fput_int("/proc/sys/net/ipv4/icmp_ignore_bogus_error_responses", 1);
	case 2:
		return fput_int("/proc/sys/net/ipv4/icmp_echo_ignore_broadcasts", 1);
	default:
		return EINVAL;
	}
}

int
set_tcp_syncookies(int enabled, int *syncookies_status)
{
	struct rc_tcp_syncookies_context context;
	int status;

	context.enabled = enabled ? 1 : 0;
	context.syncookies_status = 0;
	status = rc_network_sysctl_apply(3, write_tcp_syncookies_operation, &context);
	if (syncookies_status)
		*syncookies_status = context.syncookies_status;
	return status;
}


static int
write_tcp_tweak(void *context, const char *name, int value)
{
	char path[96];
	int path_len;
	int status;

	(void)context;
	path_len = snprintf(path, sizeof(path), "/proc/sys/net/ipv4/%s", name);
	if (path_len < 0)
		status = errno ? errno : EIO;
	else if ((size_t)path_len >= sizeof(path))
		status = ENAMETOOLONG;
	else
		status = fput_int(path, value);

	if (status != 0) {
		if (status > 0)
			errno = status;
		logmessage(LOGNAME, "failed to apply TCP sysctl %s=%d (status=%d)",
			   name, value, status);
	}
	return status;
}

int
set_tcp_tweaks(void)
{
	return rc_tcp_tweaks_apply(write_tcp_tweak, NULL);
}

#define PPPOE_RELAY_START_WAIT_ATTEMPTS 4

static enum process_presence
pppoe_relay_process_presence(int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence presence;

	presence = process_inventory_scan("pppoe-relay", &snapshot);
	if (scan_error)
		*scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	return presence;
}

static enum process_presence
pppoe_relay_rollback_scan(void *context, int *scan_error)
{
	(void)context;
	return pppoe_relay_process_presence(scan_error);
}

static int
pppoe_relay_rollback_stop(void *context)
{
	char *service_names[] = { "pppoe-relay", NULL };

	(void)context;
	/*
	 * kill_services() captures and validates PID/start-time identities before
	 * signaling, and requires a fresh complete inventory to confirm absence.
	 */
	return kill_services(service_names, 3, 1);
}

static int
pppoe_relay_rollback_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static int
pppoe_relay_rollback_failed_start(int failure_status, int failure_errno)
{
	int rollback_status = 0;
	int stop_errno = 0;
	int scan_error = 0;
	int saved_errno;
	enum process_presence final_presence = PROCESS_PRESENCE_UNKNOWN;

	failure_status = detached_daemon_start_rollback_with_grace_ops_and_errno(
		failure_status, failure_errno, pppoe_relay_rollback_stop,
		pppoe_relay_rollback_scan, pppoe_relay_rollback_wait, NULL,
		PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS, 3U, &rollback_status,
		&stop_errno, &final_presence, &scan_error);
	saved_errno = errno;
	if (final_presence == PROCESS_PRESENCE_ABSENT) {
		logmessage(LOGNAME,
			   "pppoe-relay startup rollback confirmed process absent (stop_status=%d, stop_errno=%d)",
			   rollback_status, stop_errno);
	} else {
		logmessage(LOGNAME,
			   "pppoe-relay startup rollback incomplete (primary_status=%d, rollback_status=%d, stop_errno=%d, process_state=%d, scan_error=%d)",
			   failure_status, rollback_status, stop_errno, final_presence, scan_error);
	}
	errno = saved_errno;
	return failure_status;
}

static int
pppoe_relay_confirm_started(int launch_status, int launch_errno)
{
	int attempt;
	int wait_status;
	int failure_status = 0;
	int failure_errno = 0;
	int scan_error = 0;
	enum process_presence presence = PROCESS_PRESENCE_ABSENT;

	if (launch_status != 0) {
		failure_status = launch_status;
		failure_errno = launch_errno;
		goto rollback;
	}

	/* eval() waits for the launcher; require the detached relay child. */
	for (attempt = 0; attempt < PPPOE_RELAY_START_WAIT_ATTEMPTS; attempt++) {
		presence = pppoe_relay_process_presence(&scan_error);
		if (presence == PROCESS_PRESENCE_RUNNING)
			return pppoe_relay_start_status(launch_status, presence);
		if (presence == PROCESS_PRESENCE_UNKNOWN) {
			failure_status = scan_error > 0 ? scan_error : EIO;
			failure_errno = failure_status;
			break;
		}
		if (presence != PROCESS_PRESENCE_ABSENT) {
			failure_status = EIO;
			failure_errno = EIO;
			break;
		}
		if (attempt + 1 < PPPOE_RELAY_START_WAIT_ATTEMPTS) {
			wait_status = service_wait_seconds(1);
			if (wait_status != 0) {
				failure_status = errno > 0 ? errno : EIO;
				failure_errno = failure_status;
				logmessage(LOGNAME, "PPPoE relay readiness wait failed (status=%d)",
					   failure_status);
				break;
			}
		}
	}

	if (failure_status == 0) {
		failure_status = pppoe_relay_start_status(launch_status, presence);
		failure_errno = failure_status > 0 ? failure_status : EIO;
	}

rollback:
	return pppoe_relay_rollback_failed_start(failure_status, failure_errno);
}

int
set_passthrough_pppoe(int is_on)
{
	char *svcs[] = { "pppoe-relay", NULL };
	char *enabled_value = NULL;
	int enabled_api_result, enabled_status, enabled = 0, saved_errno;

	if (is_on) {
		errno = 0;
		enabled_api_result = nvram_get_checked("fw_pt_pppoe", &enabled_value);
		saved_errno = errno;
		enabled_status = pppoe_relay_enabled_setting_status(
			enabled_api_result, saved_errno, enabled_value, &enabled);
		if (enabled_status != 0) {
			errno = enabled_status;
			logmessage(LOGNAME,
				   "cannot read PPPoE passthrough enable setting (status=%d); preserving relay state",
				   enabled_status);
			return enabled_status;
		}
	}

	if (is_on && enabled) {
		enum process_presence presence;
		int scan_error = 0;
		int start_status, launch_errno, interface_status;
		int interface_read_status;
		int lan_readiness_status, lan_start_status;
		char relay_ifname[16], relay_ifname_nvram[16];

		presence = pppoe_relay_process_presence(&scan_error);
		if (pppoe_relay_should_start(presence)) {
			/* PPPoE relay attaches its client side to br0. Do not launch it
			 * when start_lan() has not confirmed the bridge is configured. */
			lan_readiness_status = lan_interface_readiness_status();
			if (!rc_lan_interface_bound_services_start_allowed(lan_readiness_status)) {
				lan_start_status = lan_readiness_status > 0 ?
					lan_readiness_status : EIO;
				errno = lan_start_status;
				logmessage(LOGNAME,
					   "refusing PPPoE relay startup because br0 readiness is not confirmed (status=%d)",
					   lan_start_status);
				return lan_start_status;
			}
			interface_read_status = get_wan_unit_value_copy_status(
				0, "ifname", relay_ifname_nvram, sizeof(relay_ifname_nvram));
			interface_status = pppoe_relay_interface_snapshot_status(
				interface_read_status, relay_ifname_nvram,
				relay_ifname, sizeof(relay_ifname));
			if (interface_status != 0) {
				errno = interface_status;
				logmessage(LOGNAME,
					   "refusing PPPoE relay startup because manual interface snapshot is unavailable or invalid (status=%d)",
					   interface_status);
				return interface_status;
			}
			errno = 0;
			start_status = eval("/usr/sbin/pppoe-relay", "-C", IFNAME_BR,
					    "-S", relay_ifname);
			launch_errno = errno;
			start_status = rc_service_eval_failure_errno(start_status, launch_errno);
			start_status = pppoe_relay_confirm_started(start_status,
								 launch_errno);
			if (start_status != 0)
				logmessage(LOGNAME, "pppoe-relay launch/readiness failed (status=%d, errno=%d)",
					   start_status, errno);
			return start_status;
		}
		if (presence == PROCESS_PRESENCE_RUNNING)
			return 0;

		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		logmessage(LOGNAME,
			   "pppoe-relay process inventory failed (%s); refusing startup",
			   strerror(scan_error));
		return scan_error;
	}

	return kill_services(svcs, 3, 1);
}

struct rc_igmp_mld_context {
	char ifname[IFNAMSIZ];
	int igmp_value;
	int mld_value;
};

static int
write_igmp_mld_operation(void *opaque, unsigned int operation)
{
	struct rc_igmp_mld_context *context =
		(struct rc_igmp_mld_context *)opaque;

	switch (operation) {
	case 0:
		return set_interface_conf_int("ipv4", "all", "force_igmp_version",
					      context->igmp_value);
	case 1:
		return set_interface_conf_int("ipv4", context->ifname,
					      "force_igmp_version", context->igmp_value);
	case 2:
		return set_interface_conf_int("ipv4", IFNAME_BR, "force_igmp_version",
					      context->igmp_value);
#if defined (USE_IPV6)
	case 3:
		return set_interface_conf_int("ipv6", "all", "force_mld_version",
					      context->mld_value);
	case 4:
		return set_interface_conf_int("ipv6", context->ifname,
					      "force_mld_version", context->mld_value);
	case 5:
		return set_interface_conf_int("ipv6", IFNAME_BR, "force_mld_version",
					      context->mld_value);
#endif
	default:
		return EINVAL;
	}
}

int
set_igmp_mld_version(void)
{
	char ifname_text[IFNAMSIZ] = {0};
	char igmp_text[64] = {0};
#if defined (USE_IPV6)
	char mld_text[64] = {0};
#endif
	struct rc_wan_nvram_snapshot_field fields[2];
	struct nvram_transaction transaction;
	struct rc_igmp_mld_context context;
	int igmp_configured = 0, mld_configured = 0;
	int igmp_status, mld_status = 0, status;
	unsigned int field_count = 1;

	/*
	 * get_man_ifname() uses nvram_safe_get(), which hides backend errors as
	 * an empty name. Read the same wan0_ifname key through the checked API,
	 * then reject empty or unsafe interface names before any sysctl write.
	 */
	status = get_wan_unit_value_copy_status(
		0, "ifname", ifname_text, sizeof(ifname_text));
	if (status != 0)
		goto failed;
	status = wan_ifname_copy(
		context.ifname, sizeof(context.ifname), ifname_text);
	if (status != 0)
		goto failed;

	fields[0].param_name = "force_igmp";
	fields[0].destination = igmp_text;
	fields[0].destination_size = sizeof(igmp_text);
#if defined (USE_IPV6)
	fields[1].param_name = "force_mld";
	fields[1].destination = mld_text;
	fields[1].destination_size = sizeof(mld_text);
	field_count = 2;
#endif
	status = rc_wan_nvram_copy_snapshot(
		fields, field_count, net_nvram_transaction_begin,
		net_nvram_transaction_get, net_nvram_transaction_end,
		&transaction);
	if (status != 0)
		goto failed;

	/*
	 * Keep the historic atoi/range fallback semantics
	 * for readable values, but never translate a backend error into a default.
	 */
	igmp_status = rc_wan_nvram_legacy_int_range_status(
		1, 0, igmp_text, 0, 2, 2, &igmp_configured);
#if defined (USE_IPV6)
	mld_status = rc_wan_nvram_legacy_int_range_status(
		1, 0, mld_text, 0, 1, 0, &mld_configured);
#endif
	status = rc_network_sysctl_multicast_values_resolve(
		igmp_status, igmp_configured, mld_status, mld_configured,
		&context.igmp_value, &context.mld_value);
	if (status != 0)
		goto failed;

#if defined (USE_IPV6)
	return rc_network_sysctl_apply(6, write_igmp_mld_operation, &context);
#else
	return rc_network_sysctl_apply(3, write_igmp_mld_operation, &context);
#endif

failed:
	errno = status > 0 ? status : EIO;
	logmessage(LOGNAME,
		   "cannot verify multicast sysctl configuration (status=%d)",
		   errno);
	return errno;
}


static int
write_libc_gai_precedence(void *context)
{
	(void)context;
	return fput_string("/etc/gai.conf", "precedence ipv4\n");
}

static int
unlink_libc_gai_override(void *context)
{
	(void)context;
	if (unlink("/etc/gai.conf") == 0)
		return 0;
	return errno ? errno : EIO;
}

int
set_libc_gai(int ipv4_first)
{
	int status;

	status = rc_libc_gai_apply(ipv4_first, write_libc_gai_precedence,
				   unlink_libc_gai_override, NULL);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME, "failed to %s /etc/gai.conf (status=%d)",
			   ipv4_first ? "write" : "remove", status);
	}
	return status;
}

