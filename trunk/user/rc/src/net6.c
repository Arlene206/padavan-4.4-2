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
#include "dnsmasq_lifecycle_lock.h"
#include "service_start_status.h"
#include "ipv6_cleanup_policy.h"
#include "ipv6_global_conf_policy.h"
#include "wan6_teardown_policy.h"
#include "wan_nvram_status_policy.h"
#include "ipv6_boot_policy.h"
#include "ipv6_restart_policy.h"

#if defined (USE_IPV6)

static int
ipv6_lltd_restart_enabled_status(int *enabled)
{
	char *value = NULL;
	int api_result, saved_errno, read_status;

	if (!enabled)
		return EINVAL;
	*enabled = 0;
	errno = 0;
	api_result = nvram_get_checked("lltd_enable", &value);
	saved_errno = errno;
	read_status = rc_wan_nvram_read_status(api_result, saved_errno);
	if (read_status != 0)
		return rc_wan_nvram_match_status(read_status, NULL, "1", enabled);
	if (api_result == 0)
		value = "";
	return rc_wan_nvram_match_status(0, value, "1", enabled);
}

int init_ipv6_with_type_and_forwarding(int ipv6_type, int forwarding_enabled)
{
	int ipv6_enabled, ipv6_type_status;
	int conf_status, gai_status, operation_status;

	/*
	 * The caller supplies the checked boot snapshot so firewall/WAN policy
	 * and IPv6 sysctl initialization cannot observe different NVRAM values.
	 */
	if (forwarding_enabled != 0 && forwarding_enabled != 1) {
		errno = EINVAL;
		return EINVAL;
	}
	ipv6_type_status = ipv6_boot_policy_enabled_status(
		0, ipv6_type, IPV6_DISABLED, &ipv6_enabled);
	if (ipv6_type_status != 0) {
		errno = ipv6_type_status;
		logmessage(LOGNAME,
			   "IPv6 initialization refused: invalid service configuration snapshot (status=%d)",
			   ipv6_type_status);
		return ipv6_type_status;
	}
	errno = 0;
	conf_status = control_if_ipv6_all_with_forwarding(
		ipv6_enabled, forwarding_enabled);
	conf_status = rc_ipv6_conf_operation_status(conf_status, errno);
	if (conf_status != 0)
		logmessage(LOGNAME, "IPv6 global sysctl initialization incomplete (status=%d)", conf_status);

	errno = 0;
	gai_status = set_libc_gai(!ipv6_enabled);
	gai_status = rc_ipv6_conf_operation_status(gai_status, errno);
	if (gai_status != 0)
		logmessage(LOGNAME, "IPv6 address-selection policy initialization failed (status=%d)", gai_status);
	conf_status = rc_first_service_start_status(conf_status, gai_status);

	errno = 0;
	operation_status = reset_lan6_vars();
	operation_status = rc_ipv6_conf_operation_status(operation_status, errno);
	if (operation_status != 0)
		logmessage(LOGNAME,
			   "IPv6 initialization could not publish LAN address state (status=%d)",
			   operation_status);
	conf_status = rc_first_service_start_status(conf_status, operation_status);

	/* Later successful initialization steps must not erase the first cause. */
	errno = conf_status;
	return conf_status;
}

/* Preserve the historical router-mode API for existing callers. */
int
init_ipv6_with_type(int ipv6_type)
{
	return init_ipv6_with_type_and_forwarding(ipv6_type, 1);
}

/* Compatibility entry point for callers that do not already own a snapshot. */
int init_ipv6(void)
{
	int ipv6_type, ipv6_type_status;

	ipv6_type_status = get_ipv6_type_status(&ipv6_type);
	if (ipv6_type_status != 0) {
		errno = ipv6_type_status;
		logmessage(LOGNAME,
			   "IPv6 initialization refused: cannot read service configuration (status=%d)",
			   ipv6_type_status);
		return ipv6_type_status;
	}
	return init_ipv6_with_type(ipv6_type);
}

static int
ipv6_interface_presence_read(const char *ifname, int *present)
{
	int ifindex, probe_errno, status;

	if (!ifname || !ifname[0] || !present) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	ifindex = get_interface_index(ifname);
	probe_errno = errno;
	status = wan6_interface_presence_status(ifindex, probe_errno, present);
	if (status != 0) {
		errno = status;
		return status;
	}

	errno = 0;
	return 0;
}

static int
write_ipv6_conf_operation(void *context, const char *ifname,
			  const char *param, int value)
{
	int present, status;

	(void)context;
	if (!ifname || !param) {
		errno = EINVAL;
		return EINVAL;
	}
	if (strcmp(ifname, "all") == 0 || strcmp(ifname, "default") == 0)
		return set_interface_conf_int("ipv6", ifname, param, value);

	status = ipv6_interface_presence_read(ifname, &present);
	if (status != 0)
		return status;
	if (!present)
		return 0;

	return set_interface_conf_int("ipv6", ifname, param, value);
}

static int
ipv6_restart_disable_global_forwarding(void *context)
{
	static const struct rc_ipv6_conf_operation forwarding_disable_ops[] = {
		{ "all", "forwarding", 0 }
	};
	int status, saved_errno;

	(void)context;
	errno = 0;
	status = rc_ipv6_conf_apply(
		forwarding_disable_ops,
		sizeof(forwarding_disable_ops) / sizeof(forwarding_disable_ops[0]),
		write_ipv6_conf_operation, NULL);
	saved_errno = errno;
	status = rc_ipv6_conf_operation_status(status, saved_errno);
	if (status != 0)
		errno = status;
	return status;
}

int control_if_ipv6_all_with_forwarding(int enable, int forwarding_enabled)
{
	static const struct rc_ipv6_conf_operation disable_ops[] = {
		{ "default", "disable_ipv6", 1 }, { "all", "disable_ipv6", 1 },
		{ "default", "accept_ra", 0 }, { "default", "accept_ra_pinfo", 0 },
		{ "lo", "accept_ra", 0 }, { "lo", "accept_ra_pinfo", 0 },
		{ "sit0", "accept_ra", 0 }, { "sit0", "accept_ra_pinfo", 0 },
		{ IFNAME_MAC, "accept_ra", 0 }, { IFNAME_MAC, "accept_ra_pinfo", 0 },
		{ "all", "forwarding", 0 }
	};
	static const struct rc_ipv6_conf_operation enable_ops[] = {
		{ "all", "forwarding", 1 }, { "default", "disable_ipv6", 0 },
		{ "lo", "disable_ipv6", 0 }, { IFNAME_BR, "disable_ipv6", 0 }
	};
	static const struct rc_ipv6_conf_operation enable_host_ops[] = {
		{ "all", "forwarding", 0 }, { "default", "disable_ipv6", 0 },
		{ "lo", "disable_ipv6", 0 }, { IFNAME_BR, "disable_ipv6", 0 }
	};
	char path[64];
	int path_len, status, bridge_present, probe_status;

	if ((enable != 0 && enable != 1) ||
	    (forwarding_enabled != 0 && forwarding_enabled != 1)) {
		errno = EINVAL;
		return EINVAL;
	}
	if (enable) {
		const struct rc_ipv6_conf_operation *enable_operations =
			forwarding_enabled ? enable_ops : enable_host_ops;
		size_t enable_operation_count = forwarding_enabled ?
			sizeof(enable_ops) / sizeof(enable_ops[0]) :
			sizeof(enable_host_ops) / sizeof(enable_host_ops[0]);

		errno = 0;
		status = rc_ipv6_conf_apply(enable_operations,
					    enable_operation_count,
					    write_ipv6_conf_operation, NULL);
		status = rc_ipv6_conf_operation_status(status, errno);

		errno = 0;
		probe_status = ipv6_interface_presence_read(IFNAME_BR,
							     &bridge_present);
		probe_status = rc_ipv6_conf_operation_status(probe_status, errno);
		if (probe_status != 0) {
			status = rc_first_service_start_status(status, probe_status);
		} else if (bridge_present) {
			path_len = snprintf(path, sizeof(path),
					    "/proc/sys/net/ipv6/neigh/%s/gc_stale_time",
					    IFNAME_BR);
			if (path_len < 0) {
				status = rc_first_service_start_status(status, EIO);
			} else if (path_len >= (int)sizeof(path)) {
				status = rc_first_service_start_status(status, ENAMETOOLONG);
			} else {
				int write_status, write_errno;

				errno = 0;
				write_status = fput_int(path, 900);
				write_errno = errno;
				write_status = rc_ipv6_conf_operation_status(
					write_status, write_errno);
				status = rc_first_service_start_status(status, write_status);
			}
		}
	} else {
		errno = 0;
		status = rc_ipv6_conf_apply(disable_ops,
					    sizeof(disable_ops) / sizeof(disable_ops[0]),
					    write_ipv6_conf_operation, NULL);
		status = rc_ipv6_conf_operation_status(status, errno);
	}
	errno = status;
	return status;
}

int
control_if_ipv6_all(int enable)
{
	/* Preserve the legacy API: enabling the global IPv6 stack also forwards. */
	return control_if_ipv6_all_with_forwarding(!!enable, !!enable);
}

int control_if_ipv6(const char *ifname, int enable)
{
	return set_interface_conf_int("ipv6", ifname, "disable_ipv6", (enable) ? 0 : 1);
}

int control_if_ipv6_autoconf(const char *ifname, int enable)
{
	return set_interface_conf_int("ipv6", ifname, "accept_ra_pinfo", (enable) ? 1 : 0);
}

int control_if_ipv6_radv(const char *ifname, int enable)
{
	return set_interface_conf_int("ipv6", ifname, "accept_ra", (enable) ? 2 : 0);
}

static int
write_ipv6_dad_conf_operation(void *context, const char *ifname,
			      const char *param, int value)
{
	(void)context;
	return set_interface_conf_int("ipv6", ifname, param, value);
}

int control_if_ipv6_dad(const char *ifname, int enable)
{
	struct rc_ipv6_conf_operation operations[2];
	size_t operation_count = 1;

	if (!ifname || !ifname[0]) {
		errno = EINVAL;
		return EINVAL;
	}

	operations[0].ifname = ifname;
	operations[0].param = "accept_dad";
	operations[0].value = enable ? 1 : 0;
	if (enable) {
		operations[1].ifname = ifname;
		operations[1].param = "dad_transmits";
		operations[1].value = (strcmp(ifname, IFNAME_BR) == 0) ? 2 : 1;
		operation_count++;
	}

	return rc_ipv6_conf_apply(
		operations, operation_count, write_ipv6_dad_conf_operation, NULL);
}

int control_if_ipv6_privacy(const char *ifname, int enable)
{
	return set_interface_conf_int("ipv6", ifname, "use_tempaddr", (enable) ? 2 : 0);
}

int
clear_if_addr6(char *ifname)
{
	int present, probe_status, command_status;

	if (!ifname || !ifname[0]) {
		errno = EINVAL;
		return -1;
	}
	probe_status = ipv6_interface_presence_read(ifname, &present);
	if (probe_status != 0) {
		errno = probe_status;
		return -1;
	}
	if (!present)
		return 0;

	errno = 0;
	command_status = eval("ip", "-6", "addr", "flush", "dev", ifname, "scope", "global");
	return rc_service_eval_failure_errno(command_status, errno);
}

int
clear_if_route6(char *ifname)
{
	int present, probe_status, command_status;

	if (!ifname || !ifname[0]) {
		errno = EINVAL;
		return -1;
	}
	probe_status = ipv6_interface_presence_read(ifname, &present);
	if (probe_status != 0) {
		errno = probe_status;
		return -1;
	}
	if (!present)
		return 0;

	errno = 0;
	command_status = eval("ip", "-6", "route", "flush", "dev", ifname);
	return rc_service_eval_failure_errno(command_status, errno);
}

int
clear_if_neigh6(char *ifname)
{
	int present, probe_status, command_status;

	if (!ifname || !ifname[0]) {
		errno = EINVAL;
		return -1;
	}
	probe_status = ipv6_interface_presence_read(ifname, &present);
	if (probe_status != 0) {
		errno = probe_status;
		return -1;
	}
	if (!present)
		return 0;

	errno = 0;
	command_status = eval("ip", "-6", "neigh", "flush", "dev", ifname);
	return rc_service_eval_failure_errno(command_status, errno);
}

int clear_all_addr6(void)
{
	int wait_status, command_errno, status;

	errno = 0;
	wait_status = doSystem("ip -6 addr flush scope global");
	command_errno = errno;
	status = rc_service_system_command_status(wait_status, command_errno);
	if (status != 0)
		errno = status;
	return status;
}

int clear_all_route6(void)
{
	int wait_status, command_errno, status;

	errno = 0;
	wait_status = doSystem("ip -6 route flush scope all");
	command_errno = errno;
	status = rc_service_system_command_status(wait_status, command_errno);
	if (status != 0)
		errno = status;
	return status;
}

int
full_restart_ipv6_with_forwarding(int ipv6_type_old, int forwarding_enabled)
{
	int ipv6_type, ipv6_type_status, ipv6_toggled;
	int dnsmasq_status, dnsmasq_start_status, dnsmasq_stop_status, scan_error = 0;
	int dnsmasq_lock, dnsmasq_lock_errno;
	int restart_status = 0, restart_errno = 0, operation_status, operation_errno, lock_release_status;
	int address_clear_status = 0;
	int httpd_stop_status = 0, lltd_stop_status = 0;
	int lltd_config_status, lltd_configured_enabled = 0;
	int lltd_restart_enabled = 0;
#if defined (APP_NFSD)
	int nfs_stop_status;
#endif

	errno = 0;
	operation_status = ipv6_restart_ensure_forwarding_containment(
		forwarding_enabled, ipv6_restart_disable_global_forwarding, NULL);
	operation_errno = errno;
	if (operation_status != 0) {
		restart_errno = rc_service_start_status_errno(operation_status, operation_errno);
		logmessage(LOGNAME,
			   "IPv6 restart refused: cannot establish forwarding containment before teardown (status=%d)",
			   operation_status);
		rc_service_lifecycle_restore_errno(restart_errno);
		return operation_status;
	}

	errno = 0;
	ipv6_type_status = get_ipv6_type_status(&ipv6_type);
	operation_errno = errno;
	if (ipv6_type_status != 0) {
		restart_errno = rc_service_start_status_errno(ipv6_type_status, operation_errno);
		errno = restart_errno;
		logmessage(LOGNAME,
			   "IPv6 restart refused: cannot read service configuration (status=%d)",
			   ipv6_type_status);
		rc_service_lifecycle_restore_errno(restart_errno);
		return ipv6_type_status;
	}
	ipv6_toggled = ((ipv6_type == IPV6_DISABLED ||
			 ipv6_type_old == IPV6_DISABLED) &&
			(ipv6_type != ipv6_type_old)) ? 1 : 0;

	/* Snapshot LLTD's restore intent before stopping any service. */
	if (ipv6_toggled) {
		errno = 0;
		lltd_config_status = ipv6_lltd_restart_enabled_status(
			&lltd_configured_enabled);
		operation_errno = errno;
		lltd_config_status = wan6_lltd_restart_config_status(
			lltd_config_status, lltd_configured_enabled,
			&lltd_restart_enabled);
		operation_errno = errno;
		if (lltd_config_status != 0) {
			restart_errno = rc_service_start_status_errno(lltd_config_status, operation_errno);
			errno = restart_errno;
			logmessage(LOGNAME,
				   "IPv6 restart refused: cannot read LLTD restore configuration (status=%d)",
				   lltd_config_status);
			rc_service_lifecycle_restore_errno(restart_errno);
			return lltd_config_status;
		}
	}

	/*
	 * Serialize the IPv6-only DNSMasq configuration changes with watchdog and
	 * other RC applets. Acquire before stopping any service so lock failure
	 * leaves the existing network state untouched.
	 */
	errno = 0;
	dnsmasq_lock = dnsmasq_lifecycle_lock_acquire();
	operation_errno = errno;
	if (dnsmasq_lock < 0) {
		dnsmasq_lock_errno = rc_service_start_status_errno(dnsmasq_lock, operation_errno);
		logmessage(LOGNAME, "IPv6 restart refused: cannot acquire DNSMasq lifecycle lock (errno=%d)",
			   dnsmasq_lock_errno);
		rc_service_lifecycle_restore_errno(dnsmasq_lock_errno);
		return dnsmasq_lock_errno;
	}

	errno = 0;
	operation_status = stop_dhcp6c();
	operation_errno = errno;
	if (!ipv6_restart_may_continue_after_dhcp6c_stop(operation_status)) {
		rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);
		logmessage(LOGNAME,
			   "IPv6 restart refused: cannot stop DHCPv6 client (status=%d); preserving existing IPv6/WAN services",
			   operation_status);
		errno = 0;
		lock_release_status = dnsmasq_lifecycle_lock_release(dnsmasq_lock);
		operation_errno = errno;
		if (lock_release_status != 0) {
			dnsmasq_lock_errno = rc_service_start_status_errno(lock_release_status, operation_errno);
			logmessage(LOGNAME,
				   "cannot release DNSMasq lifecycle lock after DHCPv6 stop failure (errno=%d)",
				   dnsmasq_lock_errno);
			rc_service_start_record_first_failure(&restart_status, &restart_errno, dnsmasq_lock_errno, operation_errno);
		}
		if (restart_errno != 0)
			rc_service_lifecycle_restore_errno(restart_errno);
		return restart_status;
	}

	if (ipv6_toggled) {
		errno = 0;
		lltd_stop_status = stop_lltd();
		operation_errno = errno;
		if (lltd_stop_status != 0)
			logmessage(LOGNAME, "IPv6 restart could not stop LLTD (status=%d)",
				   lltd_stop_status);
		rc_service_start_record_first_failure(&restart_status, &restart_errno, lltd_stop_status, operation_errno);

		errno = 0;
		httpd_stop_status = stop_httpd();
		operation_errno = errno;
		if (httpd_stop_status != 0)
			logmessage(LOGNAME, "IPv6 restart could not stop HTTPD (status=%d)",
				   httpd_stop_status);
		rc_service_start_record_first_failure(&restart_status, &restart_errno, httpd_stop_status, operation_errno);
	}
#if defined (APP_NFSD)
	errno = 0;
	nfs_stop_status = stop_nfsd();
	operation_errno = errno;
	if (nfs_stop_status != 0)
		logmessage(LOGNAME, "IPv6 restart could not stop NFS (status=%d)",
			   nfs_stop_status);
	rc_service_start_record_first_failure(&restart_status, &restart_errno, nfs_stop_status, operation_errno);
#endif
	errno = 0;
	operation_status = stop_upnp();
	operation_errno = errno;
	if (operation_status != 0)
		logmessage(LOGNAME, "IPv6 restart could not stop UPnP (status=%d)",
			   operation_status);
	rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);

	errno = 0;
	dnsmasq_stop_status = stop_dns_dhcpd_locked();
	operation_errno = errno;
	if (dnsmasq_stop_status != 0)
		logmessage(LOGNAME, "IPv6 restart could not confirm DNSMasq stop (status=%d); start remains fail-closed",
			   dnsmasq_stop_status);
	rc_service_start_record_first_failure(&restart_status, &restart_errno, dnsmasq_stop_status, operation_errno);

	if (ipv6_type == IPV6_DISABLED) {
		errno = 0;
		operation_status = rc_ipv6_disable_cleanup_apply(
			clear_all_route6, clear_all_addr6, clear_if_neigh6, IFNAME_BR);
		operation_errno = errno;
		if (operation_status != 0)
			logmessage(LOGNAME, "IPv6 disable global route/address/neighbor cleanup incomplete (status=%d)",
				   operation_status);
		rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);

		errno = 0;
		operation_status = stop_sit_tunnel();
		operation_errno = errno;
		if (operation_status != 0)
			logmessage(LOGNAME, "IPv6 disable could not remove SIT tunnel (status=%d)",
				   operation_status);
		rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);

		errno = 0;
		operation_status = reset_lan6_vars();
		operation_errno = errno;
		if (operation_status != 0)
			logmessage(LOGNAME,
				   "IPv6 disable could not clear LAN address state (status=%d)",
				   operation_status);
		rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);
		errno = 0;
		operation_status = reset_wan6_vars();
		operation_errno = errno;
		if (operation_status != 0)
			logmessage(LOGNAME,
				   "IPv6 disable could not clear WAN address state (status=%d)",
				   operation_status);
		rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);
		errno = 0;
		operation_status = control_if_ipv6_all(0);
		operation_errno = errno;
		if (operation_status != 0)
			logmessage(LOGNAME, "IPv6 disable could not apply global sysctls (status=%d)", operation_status);
		rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);
		errno = 0;
		operation_status = set_libc_gai(1);
		operation_errno = errno;
		if (operation_status != 0)
			logmessage(LOGNAME, "IPv6 disable could not apply address-selection policy (status=%d)",
				   operation_status);
		rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);
		/* This no-notify refresh cannot recurse into restart_dns(). */
		refresh_resolvconf_nonfatal_no_notify("IPv6 disabled", 0);
		errno = 0;
		operation_status = reload_nat_modules();
		operation_errno = errno;
		if (operation_status != 0)
			logmessage(LOGNAME, "IPv6 disable could not reload NAT modules (status=%d)",
				   operation_status);
		rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);
		errno = 0;
		operation_status = restart_firewall();
		operation_errno = errno;
		if (operation_status != 0)
			logmessage(LOGNAME, "IPv6 disable could not refresh firewall/UPnP mappings (status=%d)",
				   operation_status);
		rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);
		if (ipv6_restart_may_start_dnsmasq_after_stop(dnsmasq_stop_status)) {
			errno = 0;
			dnsmasq_start_status = start_dns_dhcpd_locked(0);
			operation_errno = errno;
			if (dnsmasq_start_status != 0)
				logmessage(LOGNAME, "IPv6 disable completed but DNSMasq did not restart (status=%d)",
					   dnsmasq_start_status);
			rc_service_start_record_first_failure(&restart_status, &restart_errno, dnsmasq_start_status, operation_errno);
		} else {
			logmessage(LOGNAME,
				   "IPv6 disable is not restarting DNSMasq because the previous stop was not confirmed (status=%d)",
				   dnsmasq_stop_status);
		}
		errno = 0;
		lock_release_status = dnsmasq_lifecycle_lock_release(dnsmasq_lock);
		operation_errno = errno;
		if (lock_release_status != 0) {
			dnsmasq_lock_errno = rc_service_start_status_errno(lock_release_status, operation_errno);
			logmessage(LOGNAME, "cannot release DNSMasq lifecycle lock after IPv6 disable (errno=%d)",
				   dnsmasq_lock_errno);
			rc_service_start_record_first_failure(&restart_status, &restart_errno, dnsmasq_lock_errno, operation_errno);
		}
	} else {
		errno = 0;
		operation_status = set_libc_gai(0);
		operation_errno = errno;
		if (operation_status != 0)
			logmessage(LOGNAME, "IPv6 enable could not remove address-selection override (status=%d)",
				   operation_status);
		rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);
		errno = 0;
		operation_status = control_if_ipv6_all_with_forwarding(1, forwarding_enabled);
		operation_errno = errno;
		if (operation_status != 0)
			logmessage(LOGNAME, "IPv6 enable could not apply global sysctls (status=%d)", operation_status);
		rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);
		/*
		 * Publish the configured LAN address before clearing global IPv6
		 * addresses. If the NVRAM snapshot cannot be read, keep the live
		 * bridge address instead of flushing it without a recoverable value.
		 */
		errno = 0;
		operation_status = ipv6_restart_prepare_lan_address_flush(
			reset_lan6_vars, clear_all_addr6, &address_clear_status);
		operation_errno = errno;
		if (operation_status != 0) {
			logmessage(LOGNAME,
				   "IPv6 enable could not publish configured LAN address; preserving live IPv6 addresses (status=%d)",
				   operation_status);
			rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);
		} else {
			if (address_clear_status != 0)
				logmessage(LOGNAME,
					   "IPv6 enable could not clear stale global addresses (status=%d)",
					   address_clear_status);
			rc_service_start_record_first_failure(&restart_status, &restart_errno, address_clear_status, operation_errno);
			/* Reload even after a partial global flush so br0 is restored. */
			errno = 0;
			operation_status = reload_lan_addr6();
			operation_errno = errno;
			if (operation_status != 0)
				logmessage(LOGNAME,
					   "IPv6 enable could not reload LAN address (status=%d)",
					   operation_status);
			rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);
		}

		/*
		 * Release before full_restart_wan(): WAN teardown owns the VPN lock and
		 * resolver refresh can re-enter the DNSMasq lock. Do not enter WAN
		 * teardown when release failed: lock ownership is then uncertain.
		 */
		errno = 0;
		lock_release_status = dnsmasq_lifecycle_lock_release(dnsmasq_lock);
		operation_errno = errno;
		if (lock_release_status != 0) {
			dnsmasq_lock_errno = rc_service_start_status_errno(lock_release_status, operation_errno);
			logmessage(LOGNAME, "cannot release DNSMasq lifecycle lock before WAN restart (errno=%d)",
				   dnsmasq_lock_errno);
			rc_service_start_record_first_failure(&restart_status, &restart_errno, dnsmasq_lock_errno, operation_errno);
		} else {
			errno = 0;
			operation_status = full_restart_wan();
			operation_errno = errno;
			if (operation_status != 0)
				logmessage(LOGNAME, "IPv6 reconfiguration WAN restart failed (status=%d)",
					   operation_status);
			rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);

			/* Re-enter the DNSMasq barrier only after all VPN/WAN work is complete. */
			errno = 0;
			dnsmasq_lock = dnsmasq_lifecycle_lock_acquire();
			operation_errno = errno;
			if (dnsmasq_lock < 0) {
				dnsmasq_lock_errno = rc_service_start_status_errno(dnsmasq_lock, operation_errno);
				logmessage(LOGNAME, "IPv6 WAN restart completed but DNSMasq lifecycle lock reacquisition failed (errno=%d)",
					   dnsmasq_lock_errno);
				rc_service_start_record_first_failure(&restart_status, &restart_errno, dnsmasq_lock_errno, operation_errno);
			} else {
				errno = 0;
				dnsmasq_status = dnsmasq_process_status(&scan_error);
				operation_errno = errno;
				if (dnsmasq_status == 0) {
					errno = 0;
					dnsmasq_start_status = start_dns_dhcpd_locked(0);
					operation_errno = errno;
					if (dnsmasq_start_status != 0)
						logmessage(LOGNAME, "IPv6 restart could not start DNSMasq (status=%d)",
							   dnsmasq_start_status);
					rc_service_start_record_first_failure(&restart_status, &restart_errno, dnsmasq_start_status, operation_errno);
				} else if (dnsmasq_status < 0) {
					dnsmasq_lock_errno = scan_error ? scan_error : EIO;
					logmessage(LOGNAME,
						   "IPv6 restart cannot verify DNSMasq state; refusing duplicate start (scan_error=%d)",
						   dnsmasq_lock_errno);
					rc_service_start_record_first_failure(&restart_status, &restart_errno, dnsmasq_lock_errno, operation_errno);
				} else if (dnsmasq_status != 1) {
					logmessage(LOGNAME,
						   "IPv6 restart received invalid DNSMasq state; refusing duplicate start (status=%d)",
						   dnsmasq_status);
					rc_service_start_record_first_failure(&restart_status, &restart_errno, dnsmasq_status, operation_errno);
				}
				errno = 0;
				lock_release_status = dnsmasq_lifecycle_lock_release(dnsmasq_lock);
				operation_errno = errno;
				if (lock_release_status != 0) {
					dnsmasq_lock_errno = rc_service_start_status_errno(lock_release_status, operation_errno);
					logmessage(LOGNAME, "cannot release DNSMasq lifecycle lock after IPv6 WAN restart (errno=%d)",
						   dnsmasq_lock_errno);
					rc_service_start_record_first_failure(&restart_status, &restart_errno, dnsmasq_lock_errno, operation_errno);
				}
			}
		}
		errno = 0;
		operation_status = reload_nat_modules();
		operation_errno = errno;
		if (operation_status != 0)
			logmessage(LOGNAME, "IPv6 reconfiguration could not reload NAT modules (status=%d)",
				   operation_status);
		rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);
	}
#if defined (APP_NFSD)
	if (nfs_stop_status == 0) {
		errno = 0;
		operation_status = run_nfsd();
		operation_errno = errno;
		if (operation_status != 0)
			logmessage(LOGNAME, "IPv6 restart could not restart NFS (status=%d)",
				   operation_status);
		rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);
	}
#endif
	if (ipv6_toggled) {
		if (httpd_stop_status == 0) {
			errno = 0;
			operation_status = start_httpd(0);
			operation_errno = errno;
			if (operation_status != 0)
				logmessage(LOGNAME, "IPv6 restart could not restart HTTPD (status=%d)",
					   operation_status);
			rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);
		}
		if (wan6_lltd_restart_after_stop(lltd_restart_enabled,
						 lltd_stop_status)) {
			errno = 0;
			operation_status = start_lltd();
			operation_errno = errno;
			if (operation_status != 0)
				logmessage(LOGNAME, "IPv6 restart could not restart LLTD (status=%d)",
					   operation_status);
			rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);
		}
	}
	if (restart_errno != 0)
		rc_service_lifecycle_restore_errno(restart_errno);
	return restart_status;
}

int
full_restart_ipv6(int ipv6_type_old)
{
	/* Preserve the historical router-mode entry point for existing callers. */
	return full_restart_ipv6_with_forwarding(ipv6_type_old, 1);
}

int ipv6_from_string(const char *str, struct in6_addr *addr6)
{
	char addr6s[INET6_ADDRSTRLEN] = "::";
	char *prefix, *end;
	long parsed_prefix;
	int ret = (!str || !*str) ? 0 : 128;

	if (!addr6)
		return -1;

	if (str && *str) {
		if (strlen(str) >= sizeof(addr6s))
			return -1;
		snprintf(addr6s, sizeof(addr6s), "%s", str);
	}

	prefix = strchr(addr6s, '/');
	if (prefix) {
		*prefix++ = '\0';
		if (!*prefix)
			return -1;

		for (end = prefix; *end; end++) {
			if (*end < '0' || *end > '9')
				return -1;
		}

		parsed_prefix = strtol(prefix, &end, 10);
		if (*end || parsed_prefix < 0 || parsed_prefix > 128)
			return -1;
		ret = (int)parsed_prefix;
	}

	if (inet_pton(AF_INET6, addr6s, addr6) != 1)
		return -1;

	return ret;
}

int ipv6_to_net(struct in6_addr *addr6, int prefix)
{
	int i, m;

	if (!addr6 || prefix < 0 || prefix > 128)
		return 0;

	i = prefix >> 5;
	m = prefix & 0x1f;
	if (m)
		addr6->s6_addr32[i++] &= htonl(0xffffffffUL << (32 - m));
	while (i < 4)
		addr6->s6_addr32[i++] = 0;

	return prefix;
}

int ipv6_to_host(struct in6_addr *addr6, int prefix)
{
	int i, m;

	if (!addr6 || prefix < 0 || prefix > 128)
		return 0;

	i = prefix >> 5;
	m = prefix & 0x1f;
	if (m) {
		addr6->s6_addr32[i--] &= htonl(0xffffffffUL >> m);
	} else {
		i--;
	}
	while (i >= 0)
		addr6->s6_addr32[i--] = 0;

	return 128 - prefix;
}

int ipv6_to_ipv4_map(struct in6_addr *addr6, int size6, struct in_addr *addr4, int size4)
{
	int i, m, ret;
	u_int32_t addr = 0;
	u_int32_t mask;

	if (!addr6 || size6 < 0 || size6 > 128 || size4 < 0 || size4 > 32)
		return 0;

	ret = size6 + 32 - size4;
	if (ret > 128)
		return 0;
	if (size4 == 32)
		return size6;

	i = size6 >> 5;
	m = size6 & 0x1f;
	mask = 0xffffffffUL << size4;

	if (addr4)
		addr = ntohl(addr4->s_addr) << size4;

	addr6->s6_addr32[i] &= ~htonl(mask >> m);
	addr6->s6_addr32[i] |= htonl(addr >> m);
	if (m && i < 3) {
		i++;
		addr6->s6_addr32[i] &= ~htonl(mask << (32 - m));
		addr6->s6_addr32[i] |= htonl(addr << (32 - m));
	}

	return ret;
}

int ipv6_compact(const char *str6, char *p_comp6, int allow_prefix)
{
	int prefix_len;
	size_t addr_len;
	struct in6_addr addr6;
	char compact[INET6_ADDRSTRLEN + 5];

	if (!str6 || !p_comp6)
		return -1;

	memset(&addr6, 0, sizeof(addr6));
	prefix_len = ipv6_from_string(str6, &addr6);
	if (prefix_len < 0)
		return -1;

	if (!inet_ntop(AF_INET6, &addr6, compact, sizeof(compact)))
		return -1;

	if (allow_prefix && prefix_len > 0 && prefix_len < 128) {
		addr_len = strlen(compact);
		snprintf(compact + addr_len, sizeof(compact) - addr_len,
			 "/%d", prefix_len);
	}

	/* INET6_ADDRSTRLEN also accommodates the longest address plus /128. */
	memcpy(p_comp6, compact, strlen(compact) + 1);

	return 0;
}


#endif

