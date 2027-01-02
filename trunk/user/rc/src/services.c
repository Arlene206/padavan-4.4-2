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

#include "rc.h"
#include "nvram_linux.h"
#include "process_inventory.h"
#include "ss_tunnel_stop_policy.h"
#include "process_pidfile.h"
#include "rstats.h"
#include "optional_daemon_policy.h"
#include "process_presence_start_policy.h"
#include "detached_daemon_start_policy.h"
#include "logger_start_policy.h"
#include "service_start_status.h"
#include "service_lifecycle_policy.h"
#include "bridge_init_policy.h"
#include "wireless_auth_start_rollback_policy.h"
#include "watchdog_cpu_restart_policy.h"
#include "wan_nvram_status_policy.h"
#include "firewall_nvram_match_policy.h"
#include "firewall_startup_policy.h"
#include "miniupnpd_firewall_restart_policy.h"
#include "service_wait_policy.h"
#include "infosvr_lifecycle_lock.h"
#include "infosvr_lifecycle_errno_policy.h"
#include "networkmap_lifecycle_lock.h"
#include "crond_lifecycle_lock.h"
#include "telnetd_lifecycle_lock.h"
#include "sshd_lifecycle_lock.h"
#include "rstats_lifecycle_lock.h"
#include "rstats_notification_policy.h"
#include "lltd_lifecycle_lock.h"
#include "logger_lifecycle_lock.h"

#if defined(APP_SHADOWSOCKS)
#include "detached_exec_start.h"
#endif

/* Boot-only gates set by init_router() after firewall/WAN readiness is known. */
static int upnp_boot_start_allowed;
/* Runtime firewall/mode revocation is independent from immutable boot policy. */
static int upnp_runtime_start_allowed;
/* Fail closed until PID 1 explicitly verifies the remote-service prerequisites. */
static int vpn_server_boot_start_allowed;
/* Runtime revocation is separate from immutable boot authorization. */
static int vpn_server_runtime_start_allowed;
/* A later verified firewall grant must retry listeners stopped by revocation. */
static int vpn_server_runtime_restart_pending;
/* Wildcard-bound administrative listeners also require a verified router firewall. */
static int protected_listeners_boot_start_allowed;
/* Immutable boot context prevents the AP exception leaking into router mode. */
static int protected_listeners_boot_mode_read_status = EIO;
static int protected_listeners_boot_is_ap_mode;
static int protected_listeners_boot_firewall_startup_status = EIO;
/* Last fully contained live-mode state for the temporary AP boot exception. */
static int protected_listeners_ap_boot_runtime_state =
	FIREWALL_STARTUP_AP_BOOT_RUNTIME_UNVERIFIED;
/* Last fully contained live mode for router-boot listener authorization. */
static int protected_listeners_runtime_mode_state =
	FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED;
#if defined(APP_VLMCSD)
/* A verified later firewall grant must restore KMS after runtime revocation. */
static int vlmcsd_runtime_restart_pending;
#endif

void
services_set_protected_listeners_boot_policy(int mode_read_status,
					     int is_ap_mode,
					     int firewall_startup_status)
{
	mode_read_status = firewall_startup_policy_ap_mode_selector_status(
		mode_read_status, is_ap_mode);
	if (mode_read_status != 0)
		is_ap_mode = 0;
	protected_listeners_boot_mode_read_status = mode_read_status;
	protected_listeners_boot_is_ap_mode = is_ap_mode;
	protected_listeners_boot_firewall_startup_status = firewall_startup_status;
	protected_listeners_ap_boot_runtime_state =
		mode_read_status == 0 && is_ap_mode ?
		FIREWALL_STARTUP_AP_BOOT_RUNTIME_AP_AUTHORIZED :
		FIREWALL_STARTUP_AP_BOOT_RUNTIME_UNVERIFIED;
	if (mode_read_status != 0)
		protected_listeners_runtime_mode_state =
			FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED;
	else if (is_ap_mode)
		protected_listeners_runtime_mode_state =
			FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED;
	else
		protected_listeners_runtime_mode_state = firewall_startup_status == 0 ?
			FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED :
			FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_DENIED;
	protected_listeners_boot_start_allowed =
		firewall_startup_policy_protected_listeners_boot_allowed_checked(
			mode_read_status, is_ap_mode, firewall_startup_status);
}

static int services_stop_protected_listeners_on_revoke(int allow_listeners);
static int services_stop_remote_listeners_on_revoke(int allow_remote_listeners);


#if defined(USE_NAND_FLASH)
static int
services_probe_rwfs_optware_firewall_revoke(void *context)
{
	(void)context;
	return rwfs_optware_firewall_revoke_status();
}
#endif

#if defined(USE_STORAGE)
static int
services_probe_storage_optware_firewall_revoke(void *context)
{
	(void)context;
	return storage_optware_firewall_revoke_status();
}
#endif

static int
services_pending_optware_revoke_status(void)
{
#if defined(USE_NAND_FLASH) || defined(USE_STORAGE)
	const firewall_startup_policy_status_probe_fn probes[] = {
#if defined(USE_NAND_FLASH)
		services_probe_rwfs_optware_firewall_revoke,
#endif
#if defined(USE_STORAGE)
		services_probe_storage_optware_firewall_revoke,
#endif
	};
	struct firewall_startup_policy_status_probe_result result;

	(void)firewall_startup_policy_collect_status_probe_failures(
		probes, sizeof(probes) / sizeof(probes[0]), NULL, &result);
	return result.status;
#else
	return 0;
#endif
}

int
services_refresh_protected_listeners_runtime_policy(int mode_read_status,
						    int is_ap_mode,
						    int firewall_status)
{
	int checked_mode_read_status =
		firewall_startup_policy_ap_mode_selector_status(mode_read_status,
									 is_ap_mode);
	int checked_is_ap_mode = checked_mode_read_status == 0 ? is_ap_mode : 0;
	int allow_listeners =
		firewall_startup_policy_protected_listener_runtime_refresh_allowed(
			protected_listeners_boot_mode_read_status,
			protected_listeners_boot_is_ap_mode,
			protected_listeners_boot_firewall_startup_status,
			checked_mode_read_status, checked_is_ap_mode, firewall_status);
	int allow_remote_listeners =
		firewall_startup_policy_remote_service_runtime_refresh_allowed(
			vpn_server_boot_start_allowed, checked_mode_read_status,
			checked_is_ap_mode, firewall_status);
	int upnp_authorization_status =
		miniupnpd_runtime_firewall_authorization_status(
			upnp_boot_start_allowed, checked_mode_read_status, checked_is_ap_mode,
			firewall_status);
	int allow_upnp = upnp_authorization_status == 0;
	int stop_status, remote_stop_status, upnp_stop_status = 0;
	int stop_errno, remote_stop_errno, upnp_stop_errno = 0;
	int optware_status, optware_errno;
	int listener_groups_contained;
	int remote_restore_status = 0, remote_restore_errno = 0;
#if defined(APP_VLMCSD)
	int vlmcsd_restore_start_status = 0, vlmcsd_restore_start_errno = 0;
	int vlmcsd_dns_refresh_status = 0, vlmcsd_dns_refresh_errno = 0;
#endif
	int remote_authorization_status, remote_authorization_errno;
	int remote_runtime_start_allowed;
	int vpn_restore_start_status, vpn_restore_start_errno;
#if defined(APP_WIREGUARD)
	int wireguard_restore_start_status, wireguard_restore_start_errno;
#endif
	int remote_restore_required;
	int incoming_errno = errno;

	protected_listeners_boot_start_allowed = allow_listeners;
	errno = 0;
	remote_authorization_status =
		services_set_vpn_server_runtime_start_allowed(allow_remote_listeners);
	remote_authorization_errno = errno;
	remote_runtime_start_allowed =
		firewall_startup_policy_remote_listener_effective_allow(
			allow_remote_listeners, remote_authorization_status);
	remote_restore_required =
		firewall_startup_policy_remote_listener_restore_required(
			vpn_server_runtime_restart_pending,
			remote_runtime_start_allowed);
	services_set_upnp_runtime_start_allowed(allow_upnp);
#if defined(APP_VLMCSD)
	vlmcsd_runtime_restart_pending =
		firewall_startup_policy_protected_listener_restore_pending_after_revoke(
			vlmcsd_runtime_restart_pending, allow_listeners);
#endif
	errno = 0;
	stop_status = services_stop_protected_listeners_on_revoke(allow_listeners);
	stop_errno = errno;
	/*
	 * The stop callback registry is skipped when listeners are authorized.
	 * A revoke queued by an earlier denied refresh may still be running, so
	 * query both Optware state machines independently before promoting mode.
	 */
	if (stop_status == 0) {
		errno = 0;
		optware_status = services_pending_optware_revoke_status();
		optware_errno = errno;
		if (optware_status != 0) {
			stop_status = optware_status;
			stop_errno = optware_errno > 0 ? optware_errno :
				(optware_status > 0 ? optware_status : EIO);
			protected_listeners_boot_start_allowed = 0;
			logmessage(LOGNAME,
				   "protected listener containment is still waiting for Optware revoke completion (status=%d)",
				   stop_status);
		}
	}
#if defined(APP_VLMCSD)
	/*
	 * DNSMasq owns the optional _VLMCS SRV record. A runtime firewall
	 * revocation can stop vlmcsd without going through its explicit RC
	 * restart handler, so rebuild DNS state after every denied transition.
	 * The generator checks live process inventory and omits the record when
	 * the daemon is absent or its state cannot be verified.
	 */
	if (!allow_listeners) {
		errno = 0;
		vlmcsd_dns_refresh_status = restart_dhcpd();
		vlmcsd_dns_refresh_errno = errno;
		if (vlmcsd_dns_refresh_status != 0)
			logmessage(LOGNAME,
				   "DNSMasq KMS discovery refresh after listener revocation failed (status=%d)",
				   vlmcsd_dns_refresh_status);
	}
#endif
	errno = 0;
	remote_stop_status =
		services_stop_remote_listeners_on_revoke(remote_runtime_start_allowed);
	remote_stop_errno = errno;
	/*
	 * UPnP has a dedicated lifecycle lock and is not part of the other
	 * listener groups. Revoke it when current mode or firewall authorization
	 * is not verified; do this before any later start/update can acquire it.
	 */
	if (!allow_upnp) {
		errno = 0;
		upnp_stop_status = stop_upnp();
		upnp_stop_errno = errno;
	}
	listener_groups_contained =
		firewall_startup_policy_listener_groups_contained(
			stop_status, remote_stop_status, upnp_stop_status);
	/*
	 * A successful firewall/mode refresh must restore daemons previously
	 * stopped by a runtime revocation. Firewall helpers close and reopen the
	 * authorization marker before returning, so keep an independent pending
	 * latch rather than relying on a simple old/new authorization comparison.
	 */
	if (remote_restore_required) {
		errno = 0;
		vpn_restore_start_status = start_vpn_server();
		vpn_restore_start_errno = errno;
		rc_service_start_record_first_failure(
			&remote_restore_status, &remote_restore_errno,
			vpn_restore_start_status, vpn_restore_start_errno);
#if defined(APP_WIREGUARD)
		errno = 0;
		wireguard_restore_start_status = start_wireguard();
		wireguard_restore_start_errno = errno;
		rc_service_start_record_first_failure(
			&remote_restore_status, &remote_restore_errno,
			wireguard_restore_start_status,
			wireguard_restore_start_errno);
#endif
		if (remote_restore_status == 0)
			vpn_server_runtime_restart_pending = 0;
		else
			logmessage(LOGNAME,
				   "remote VPN listener recovery after firewall authorization grant failed (status=%d errno=%d); retry remains pending",
				   remote_restore_status, remote_restore_errno);
	}
	if (!allow_listeners)
		logmessage(LOGNAME,
			   "keeping wildcard-bound listeners blocked after runtime firewall refresh (boot mode status=%d AP=%d firewall=%d; current mode status=%d AP=%d firewall=%d)",
			   protected_listeners_boot_mode_read_status,
			   protected_listeners_boot_is_ap_mode,
			   protected_listeners_boot_firewall_startup_status,
			   checked_mode_read_status, checked_is_ap_mode, firewall_status);
	if (!remote_runtime_start_allowed)
		logmessage(LOGNAME,
			   "keeping remote VPN listeners blocked after runtime firewall/mode refresh (boot allowed=%d; firewall policy allowed=%d; authorization publish status=%d; current mode status=%d AP=%d firewall=%d)",
			   vpn_server_boot_start_allowed, allow_remote_listeners,
			   remote_authorization_status, checked_mode_read_status,
			   checked_is_ap_mode, firewall_status);
	if (stop_status != 0)
		logmessage(LOGNAME,
			   "protected listener containment after runtime firewall authorization revocation failed (status=%d)",
			   stop_status);
	if (remote_stop_status != 0)
		logmessage(LOGNAME,
			   "remote VPN listener containment after runtime authorization revocation failed (status=%d)",
			   remote_stop_status);
	if (!allow_upnp)
		logmessage(LOGNAME,
			   "UPnP authorization revoked because boot, live mode, or runtime firewall policy is denied (status=%d)",
			   upnp_authorization_status);
	if (upnp_stop_status != 0)
		logmessage(LOGNAME,
			   "UPnP containment after runtime firewall/mode revocation failed (status=%d)",
			   upnp_stop_status);
	/*
	 * Record a mode only after every required containment stop succeeded.
	 * Failures stay retryable; AP authorization returns only after remote and
	 * UPnP listeners have also been confirmed stopped.
	 */
	if (protected_listeners_boot_mode_read_status == 0 &&
	    protected_listeners_boot_is_ap_mode) {
		if (listener_groups_contained) {
			protected_listeners_ap_boot_runtime_state =
				checked_mode_read_status == 0 && checked_is_ap_mode == 1 ?
				FIREWALL_STARTUP_AP_BOOT_RUNTIME_AP_AUTHORIZED :
				FIREWALL_STARTUP_AP_BOOT_RUNTIME_EXCEPTION_REVOKED;
		} else {
			protected_listeners_ap_boot_runtime_state =
				FIREWALL_STARTUP_AP_BOOT_RUNTIME_UNVERIFIED;
		}
	}
	protected_listeners_runtime_mode_state =
		firewall_startup_policy_runtime_listener_mode_state_after_refresh(
			checked_mode_read_status, checked_is_ap_mode, allow_listeners,
			listener_groups_contained);
#if defined(APP_VLMCSD)
	/*
	 * The revocation path stops vlmcsd outside its explicit RC restart
	 * handler. Once all listener groups are contained and the verified mode
	 * has been promoted, restore the configured daemon and rebuild DNSMasq.
	 * Keep the latch set if either operation fails so a later refresh retries.
	 */
	if (firewall_startup_policy_protected_listener_restore_required(
		vlmcsd_runtime_restart_pending,
		protected_listeners_boot_start_allowed,
		listener_groups_contained)) {
		errno = 0;
		vlmcsd_restore_start_status = start_vlmcsd();
		vlmcsd_restore_start_errno = errno;
		if (vlmcsd_restore_start_status != 0)
			logmessage(LOGNAME,
				   "KMS listener recovery after firewall authorization grant failed (status=%d, errno=%d); retry remains pending",
				   vlmcsd_restore_start_status,
				   vlmcsd_restore_start_errno > 0 ?
				   vlmcsd_restore_start_errno :
				   (vlmcsd_restore_start_status > 0 ?
				    vlmcsd_restore_start_status : EIO));
		errno = 0;
		vlmcsd_dns_refresh_status = restart_dhcpd();
		vlmcsd_dns_refresh_errno = errno;
		if (vlmcsd_dns_refresh_status != 0)
			logmessage(LOGNAME,
				   "DNSMasq KMS discovery refresh after listener recovery failed (status=%d, errno=%d); retry remains pending",
				   vlmcsd_dns_refresh_status,
				   vlmcsd_dns_refresh_errno > 0 ?
				   vlmcsd_dns_refresh_errno :
				   (vlmcsd_dns_refresh_status > 0 ?
				    vlmcsd_dns_refresh_status : EIO));
		vlmcsd_runtime_restart_pending =
			firewall_startup_policy_protected_listener_restore_pending_after_attempt(
				vlmcsd_runtime_restart_pending,
				vlmcsd_restore_start_status,
				vlmcsd_dns_refresh_status);
	}
#endif
	if (remote_authorization_status != 0) {
		rc_service_lifecycle_restore_errno(
			remote_authorization_errno > 0 ?
			remote_authorization_errno : remote_authorization_status);
	} else if (stop_status != 0) {
		if (stop_status < 0)
			rc_service_lifecycle_restore_errno(stop_errno);
		else
			errno = stop_errno;
	} else if (remote_stop_status != 0) {
		if (remote_stop_status < 0)
			rc_service_lifecycle_restore_errno(remote_stop_errno);
		else
			errno = remote_stop_errno;
	} else if (upnp_stop_status != 0) {
		if (upnp_stop_status < 0)
			rc_service_lifecycle_restore_errno(upnp_stop_errno);
		else
			errno = upnp_stop_errno;
	} else if (remote_restore_status != 0) {
		rc_service_lifecycle_restore_errno(remote_restore_errno);
#if defined(APP_VLMCSD)
	} else if (vlmcsd_restore_start_status != 0) {
		rc_service_lifecycle_restore_errno(
			vlmcsd_restore_start_errno > 0 ? vlmcsd_restore_start_errno :
			(vlmcsd_restore_start_status > 0 ?
			 vlmcsd_restore_start_status : EIO));
	} else if (vlmcsd_dns_refresh_status != 0) {
		rc_service_lifecycle_restore_errno(
			vlmcsd_dns_refresh_errno > 0 ? vlmcsd_dns_refresh_errno :
			(vlmcsd_dns_refresh_status > 0 ?
			 vlmcsd_dns_refresh_status : EIO));
#endif
	} else {
		errno = incoming_errno;
	}
	return rc_first_service_start_status(
		remote_authorization_status, rc_first_service_start_status(
			stop_status, rc_first_service_start_status(
				remote_stop_status, rc_first_service_start_status(
					upnp_stop_status, rc_first_service_start_status(
						remote_restore_status,
#if defined(APP_VLMCSD)
						rc_first_service_start_status(
							vlmcsd_restore_start_status,
							vlmcsd_dns_refresh_status)
#else
						0
#endif
					)))));
}

/*
 * AP boot allows local management listeners without a router INPUT firewall.
 * A WAN-only AP-to-router transition does not rebuild netfilter, so revoke
 * that boot exception and stop any already-running listeners before continuing.
 */
int
services_revoke_ap_boot_listener_exception_on_router_mode(int mode_read_status,
							   int is_ap_mode)
{
	if (!firewall_startup_policy_router_transition_from_ap_boot_requires_revocation(
		protected_listeners_boot_mode_read_status,
		protected_listeners_boot_is_ap_mode,
		mode_read_status, is_ap_mode))
		return 0;
	if (protected_listeners_ap_boot_runtime_state ==
	    FIREWALL_STARTUP_AP_BOOT_RUNTIME_EXCEPTION_REVOKED)
		return 0;

	logmessage(LOGNAME,
		   "revoking AP-boot listener exception before router-mode service restart");
	return services_refresh_protected_listeners_runtime_policy(
		mode_read_status, is_ap_mode, EIO);
}

/*
 * start_services_once() protects these listeners during boot, but individual
 * RC notifications can start them again later. Enforce the same authorization
 * at each launch boundary, not only at the boot call site.
 */
/*
 * Reconcile the temporary AP-boot listener exception before dispatching a
 * service operation. This may stop multiple listeners, so invoke it before
 * acquiring any service-specific lifecycle lock.
 */
int
services_reconcile_protected_listener_boot_mode(void)
{
	int is_ap_mode = 0;
	int mode_read_status;
	int status;
	int refresh_required;

	errno = 0;
	mode_read_status = get_ap_mode_status(&is_ap_mode);
	if (protected_listeners_boot_mode_read_status == 0 &&
	    protected_listeners_boot_is_ap_mode) {
		refresh_required =
			firewall_startup_policy_ap_boot_listener_runtime_refresh_required(
				protected_listeners_boot_mode_read_status,
				protected_listeners_boot_is_ap_mode,
				mode_read_status, is_ap_mode,
				protected_listeners_ap_boot_runtime_state);
	} else {
		/*
		 * Router-boot authorization also needs pre-dispatch reconciliation:
		 * a service notification can overtake the queued firewall refresh
		 * after the live mode changes to AP.
		 */
		refresh_required =
			firewall_startup_policy_runtime_listener_mode_refresh_required(
				protected_listeners_runtime_mode_state,
				mode_read_status, is_ap_mode);
	}
	if (!refresh_required)
		return 0;

	status = services_refresh_protected_listeners_runtime_policy(
		mode_read_status, is_ap_mode, EIO);
	if (status != 0)
		return status;
	if (mode_read_status != 0) {
		errno = mode_read_status;
		return mode_read_status;
	}
	return 0;
}

int
services_protected_listener_start_status(const char *service_name)
{
	int is_ap_mode = 0;
	int mode_read_status;
	int status;

	/*
	 * This is the final authorization boundary and runs inside several
	 * service lifecycle locks. Keep it side-effect-free apart from latching
	 * stale state: global listener-stop reconciliation runs before dispatch,
	 * never while a per-service lock is held.
	 */
	errno = 0;
	mode_read_status = get_ap_mode_status(&is_ap_mode);
	status = firewall_startup_policy_protected_listener_live_start_status(
		protected_listeners_boot_mode_read_status,
		protected_listeners_boot_is_ap_mode,
		protected_listeners_runtime_mode_state,
		protected_listeners_boot_start_allowed,
		mode_read_status, is_ap_mode);

	if (!firewall_startup_policy_runtime_listener_mode_state_matches(
		    protected_listeners_runtime_mode_state,
		    mode_read_status, is_ap_mode)) {
		/*
		 * Force the next PID 1 pre-dispatch pass to complete containment.
		 * Do not call the stop registry here: callers may own a service lock.
		 */
		protected_listeners_runtime_mode_state =
			FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED;
		protected_listeners_boot_start_allowed = 0;
	}

	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "refusing %s startup because live mode containment or router firewall authorization is unverified (mode_status=%d AP=%d runtime_state=%d authorization=%d status=%d)",
			   service_name ? service_name : "protected listener",
			   mode_read_status, is_ap_mode,
			   protected_listeners_runtime_mode_state,
			   protected_listeners_boot_start_allowed, status);
	}
		errno = status;
	return status;
}

int
services_remote_listener_start_status(const char *service_name)
{
	int is_ap_mode = 0;
	int mode_read_status, runtime_start_allowed;
	int status;

	runtime_start_allowed = vpn_server_runtime_start_allowed;
	errno = 0;
	mode_read_status = get_ap_mode_status(&is_ap_mode);
	status = firewall_startup_policy_remote_listener_start_status(
		runtime_start_allowed, mode_read_status, is_ap_mode);

	/*
	 * Latch AP/unknown mode revocation. Returning to router mode must not
	 * reuse stale boot authorization; a successful firewall/WAN refresh
	 * is the only path that can grant remote listeners again.
	 */
	if (mode_read_status != 0 || is_ap_mode)
		services_set_vpn_server_runtime_start_allowed(0);

	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "refusing %s startup because live router mode or remote firewall/WAN authorization is unverified (mode_status=%d AP=%d authorization=%d status=%d)",
			   service_name ? service_name : "remote VPN listener",
			   mode_read_status, is_ap_mode, runtime_start_allowed, status);
	}
		errno = status;
	return status;
}

void
services_set_upnp_boot_start_allowed(int allow_upnp_start)
{
	upnp_boot_start_allowed =
		firewall_startup_policy_boolean_grant_is_allowed(allow_upnp_start);
	upnp_runtime_start_allowed = upnp_boot_start_allowed;
}

/* Called by the MiniUPnP firewall transaction while its lifecycle lock is held. */
void
services_set_upnp_runtime_start_allowed(int allow_upnp_start)
{
	upnp_runtime_start_allowed =
		allow_upnp_start == 1 && upnp_boot_start_allowed == 1;
}

int
services_upnp_start_authorization_status(void)
{
	int is_ap_mode = 0;
	int mode_status;
	int status;

	errno = 0;
	mode_status = get_ap_mode_status(&is_ap_mode);
	status = miniupnpd_runtime_start_authorization_status(
		upnp_boot_start_allowed, upnp_runtime_start_allowed,
		mode_status, is_ap_mode);

	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "refusing UPnP startup/update because boot and current firewall/mode authorization were not granted (mode status=%d AP=%d boot=%d runtime=%d status=%d)",
			   mode_status, is_ap_mode, upnp_boot_start_allowed,
			   upnp_runtime_start_allowed, status);
	}
		errno = status;
	return status;
}

int
services_set_vpn_server_boot_start_allowed(int allow_vpn_server_start)
{
	vpn_server_boot_start_allowed =
		firewall_startup_policy_boolean_grant_is_allowed(allow_vpn_server_start);
	return services_set_vpn_server_runtime_start_allowed(
		vpn_server_boot_start_allowed);
}

/*
 * Keep remote listeners closed while netfilter is rebuilt. The gate reopens
 * only after a successful router-mode restore, and only when immutable boot
 * policy originally granted remote service startup.
 */
static int
services_publish_vpn_server_runtime_authorization(int allow)
{
	static const char authorization_allowed[] = "1\n";
	static const char authorization_denied[] = "0\n";
	const char *payload = allow ? authorization_allowed : authorization_denied;
	const size_t payload_length = 2;
	char temporary[] = "/tmp/.wireguard.runtime-authorized.XXXXXX";
	struct stat directory_status, file_status;
	size_t written = 0;
	ssize_t write_status;
	int descriptor = -1;
	int saved_errno;

	if (geteuid() != 0) {
		errno = EPERM;
		goto fail;
	}
	if (lstat("/tmp", &directory_status) != 0)
		goto fail;
	if (!S_ISDIR(directory_status.st_mode) || directory_status.st_uid != 0 ||
	    ((directory_status.st_mode & 0022) != 0 &&
	     (directory_status.st_mode & 01000) == 0)) {
		errno = EPERM;
		goto fail;
	}

	descriptor = mkstemp(temporary);
	if (descriptor < 0)
		goto fail;
	if (fchmod(descriptor, 0600) != 0 ||
	    fstat(descriptor, &file_status) != 0)
		goto fail;
	if (!S_ISREG(file_status.st_mode) || file_status.st_uid != 0 ||
	    (file_status.st_mode & 0777) != 0600 || file_status.st_nlink != 1) {
		errno = EPERM;
		goto fail;
	}

	while (written < payload_length) {
		write_status = write(descriptor, payload + written,
				     payload_length - written);
		if (write_status < 0 && errno == EINTR)
			continue;
		if (write_status <= 0) {
			if (write_status == 0)
				errno = EIO;
			goto fail;
		}
		written += (size_t)write_status;
	}
	if (close(descriptor) != 0) {
		descriptor = -1;
		goto fail;
	}
	descriptor = -1;

	if (rename(temporary, "/tmp/.wireguard.runtime-authorized") != 0)
		goto fail;
	if (lstat("/tmp/.wireguard.runtime-authorized", &file_status) != 0)
		goto fail;
	if (!S_ISREG(file_status.st_mode) || file_status.st_uid != 0 ||
	    (file_status.st_mode & 0777) != 0600 || file_status.st_nlink != 1 ||
	    file_status.st_size != (off_t)payload_length) {
		errno = EPERM;
		goto fail;
	}

	return 0;

fail:
	saved_errno = errno ? errno : EIO;
	if (descriptor >= 0)
		close(descriptor);
	unlink(temporary);
	/* A failed update must not leave an older authorization grant in place. */
	unlink("/tmp/.wireguard.runtime-authorized");
	errno = saved_errno;
	return -1;
}

int
services_set_vpn_server_runtime_start_allowed(int allow_vpn_server_start)
{
	int runtime_allowed =
		allow_vpn_server_start == 1 && vpn_server_boot_start_allowed == 1;
	int publish_errno;

	if (vpn_server_boot_start_allowed != 1)
		vpn_server_runtime_restart_pending = 0;
	else if (!runtime_allowed)
		vpn_server_runtime_restart_pending = 1;

	if (services_publish_vpn_server_runtime_authorization(runtime_allowed) != 0) {
		publish_errno = errno ? errno : EIO;
		vpn_server_runtime_start_allowed = 0;
		if (vpn_server_boot_start_allowed == 1)
			vpn_server_runtime_restart_pending = 1;
		logmessage(LOGNAME,
			   "cannot publish WireGuard runtime authorization; refusing remote VPN startup (errno=%d)",
			   publish_errno);
		errno = publish_errno;
		return publish_errno;
	}

	vpn_server_runtime_start_allowed = runtime_allowed;
	return 0;
}

static int optional_daemon_start_status(const char *service_name, const char *process_name);
static int service_enabled_mode_status(const char *service_name, const char *nvram_key, int *enabled);
static int stop_httpd_locked(void);
static int optional_daemon_stop_status(const char *service_name, const char *process_name, int command_status);
#include "sshd_daemon_policy.h"
#include "networkmap_daemon_policy.h"
#include "crond_daemon_policy.h"
#include "infosvr_daemon_policy.h"
#include "httpd_daemon_policy.h"
#include "httpd_lifecycle_lock.h"

/* Common fail-closed gate for daemons that bind or scan the LAN bridge. */
static int
services_lan_bound_service_start_status(const char *service_name)
{
	int readiness_status = lan_interface_readiness_status();
	int status;

	status = rc_lan_interface_bound_service_start_error(readiness_status);
	if (status == 0)
		return 0;
	errno = status;
	logmessage(LOGNAME,
		   "refusing %s startup because br0 readiness is not confirmed (status=%d)",
		   service_name ? service_name : "bridge-bound service", status);
	/* syslog may clobber errno; callers capture it as the readiness cause. */
	errno = status;
	return status;
}


static int
service_start_probe_wait(const char *service_name, unsigned int seconds)
{
	int status;

	if (service_wait_seconds(seconds) == 0)
		return 0;
	status = errno > 0 ? errno : EIO;
	logmessage(LOGNAME, "%s startup probe wait failed (errno=%d)",
		   service_name, status);
	return service_wait_failure_status(status);
}

static int
service_nvram_match_status(const char *param_name, const char *expected,
			   int missing_match, int *matches)
{
	char *text = NULL;
	int api_result, saved_errno;

	if (!param_name || !param_name[0] || !expected || !matches)
		return EINVAL;

	errno = 0;
	api_result = nvram_get_checked(param_name, &text);
	saved_errno = errno;
	return firewall_nvram_match_status(api_result, saved_errno, text,
				   expected, missing_match, matches);
}

static void
record_service_stop_status(int *first_status, int *first_errno,
			   const char *service_name, int status)
{
	int operation_errno = errno;

	if (status != 0) {
		if (*first_status == 0) {
			*first_status = status;
			*first_errno = rc_service_stop_failure_errno(status, operation_errno);
		}
		logmessage(LOGNAME, "%s stop failed (status=%d)", service_name, status);
	}
	if (*first_status != 0)
		errno = *first_errno;
}

/*
 * Invoke each independent stop hook with a clean errno slot. Preserve its
 * return status and the errno produced by that exact operation, not by a
 * previous hook in the same teardown batch.
 */
#define RECORD_SERVICE_STOP(first_status, first_errno, service_name, operation) \
	do { \
		int operation_status; \
		RC_SERVICE_STOP_INVOKE(operation_status, operation); \
		record_service_stop_status(first_status, first_errno, service_name, \
				   operation_status); \
	} while (0)

static enum process_presence
optional_daemon_presence(const char *process_name, int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence presence;
	int saved_error;

	presence = process_inventory_scan(process_name, &snapshot);
	saved_error = snapshot.error > 0 ? snapshot.error : EIO;
	if (scan_error)
		*scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	if (presence == PROCESS_PRESENCE_UNKNOWN)
		errno = saved_error;
	return presence;
}

static void
optional_daemon_start_log_failure(const char *service_name, int failure_errno)
{
	logmessage(LOGNAME, "%s start aborted: process inventory unknown (errno=%d)",
		   service_name, failure_errno);
}

static int
optional_daemon_start_status(const char *service_name, const char *process_name)
{
	enum process_presence presence;
	int scan_error = 0;

	presence = optional_daemon_presence(process_name, &scan_error);
	if (optional_daemon_start_allowed(presence))
		return 0;
	if (presence == PROCESS_PRESENCE_RUNNING)
		return 1;

	return optional_daemon_start_failure_status(
		scan_error, service_name, optional_daemon_start_log_failure);
}

static int
optional_daemon_stop_status(const char *service_name, const char *process_name,
			    int command_status)
{
	enum process_presence presence;
	int command_errno = errno;
	int scan_error = 0;
	int failure_errno;
	int result;

	/*
	 * The postcondition scan may fail independently of the stop command.
	 * Keep the command's errno authoritative when it already failed.
	 */
	presence = optional_daemon_presence(process_name, &scan_error);
	result = optional_daemon_stop_complete(command_status, presence);
	if (result != 0) {
		failure_errno = optional_daemon_stop_failure_errno(
			command_status, command_errno, presence, scan_error);
		errno = failure_errno;
		logmessage(LOGNAME, "%s stop incomplete (command=%d, process_state=%d, scan_error=%d)",
			   service_name, command_status, presence, scan_error);
		/* Logging may touch errno; preserve the stop operation's error contract. */
		errno = failure_errno;
	}
	return result;
}

static int
service_enabled_mode_status(const char *service_name, const char *nvram_key,
			    int *enabled)
{
	char *value = NULL;
	int api_result, saved_errno, configured_mode = 0;
	int read_status, status;

	if (!service_name || !service_name[0] ||
	    !nvram_key || !nvram_key[0] || !enabled)
		return EINVAL;

	errno = 0;
	api_result = nvram_get_checked(nvram_key, &value);
	saved_errno = errno;
	read_status = rc_wan_nvram_read_int_status(
		api_result, saved_errno, value, 0, &configured_mode);
	status = rc_service_enabled_mode_decide(
		read_status, configured_mode, enabled);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "%s enable-setting read failed; preserving existing daemon state (status=%d)",
			   service_name, status);
		rc_service_lifecycle_restore_errno(status);
	}
	return status;
}


static enum process_presence
optional_daemon_rollback_scan(void *context, int *scan_error)
{
	if (!context) {
		if (scan_error)
			*scan_error = EINVAL;
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	return optional_daemon_presence((const char *)context, scan_error);
}

static int
optional_daemon_rollback_stop(void *context)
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
optional_daemon_rollback_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static int
optional_daemon_rollback_failed_start(const char *service_name,
				      int start_status, int start_errno)
{
	int stop_status = 0;
	int stop_errno = 0;
	int scan_error = 0;
	int saved_errno;
	int result;
	enum process_presence final_state = PROCESS_PRESENCE_UNKNOWN;

	result = detached_daemon_start_rollback_with_grace_ops_and_errno(
		start_status, start_errno, optional_daemon_rollback_stop,
		optional_daemon_rollback_scan, optional_daemon_rollback_wait,
		(void *)service_name, PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS,
		3U, &stop_status, &stop_errno, &final_state, &scan_error);
	saved_errno = errno;
	if (final_state == PROCESS_PRESENCE_ABSENT) {
		logmessage(LOGNAME,
			   "%s startup rollback confirmed process absent (stop_status=%d, stop_errno=%d)",
			   service_name, stop_status, stop_errno);
	} else {
		logmessage(LOGNAME,
			   "%s startup rollback incomplete (primary_status=%d, stop_status=%d, stop_errno=%d, process_state=%d, scan_error=%d)",
			   service_name, start_status, stop_status, stop_errno, final_state, scan_error);
	}
	errno = saved_errno;
	return result;
}

static int
stop_syslogd_unlocked(void)
{
	char* svcs[] = { "syslogd", NULL };
	return kill_services(svcs, 3, 1);
}

static int
stop_klogd_unlocked(void)
{
	char* svcs[] = { "klogd", NULL };
	return kill_services(svcs, 3, 1);
}

static int
start_syslogd_unlocked(void)
{
	char log_ipaddr[16] = "", log_rot[8], host_dst[32];
	char *nvram_value = NULL;
	struct nvram_transaction log_transaction;
	int transaction_status, saved_errno, api_result, end_status;
	int remote_config_status = 0, log_port = 514;
	char *syslogd_argv[] = {
		"/sbin/syslogd",
		log_rot,			/* max size before rotation */
		"-b0",				/* purge on rotate */
		"-S",				/* smaller output */
		"-D",				/* drop duplicates */
		"-O", "/tmp/syslog.log",	/* syslog file */
		NULL,				/* -L */
		NULL, NULL,			/* -R host:port */
		NULL
	};
	int start_status, attempt, scan_error, start_errno;
	int timezone_status, syslog_config_status;
	enum process_presence process_state;

	start_status = optional_daemon_start_status("syslogd", "syslogd");
	if (start_status > 0)
		return 0;
	if (start_status < 0)
		return start_status;

	snprintf(log_rot, sizeof(log_rot), "-s%d", LOG_ROTATE_SIZE_MAX);

	/* Preserve local syslog when the optional remote destination cannot be read. */
	memset(&log_transaction, 0, sizeof(log_transaction));
	log_transaction.lock_fd = -1;
	errno = 0;
	transaction_status = nvram_transaction_begin(&log_transaction);
	saved_errno = errno;
	remote_config_status = rc_wan_nvram_write_status(transaction_status, saved_errno);
	if (remote_config_status == 0) {
		nvram_value = NULL;
		errno = 0;
		api_result = nvram_transaction_get(&log_transaction, "log_ipaddr", &nvram_value);
		saved_errno = errno;
		remote_config_status = rc_logger_nvram_address_status(
			api_result, saved_errno, nvram_value, log_ipaddr, sizeof(log_ipaddr));
	}
	if (remote_config_status == 0 && is_valid_ipv4(log_ipaddr)) {
		nvram_value = NULL;
		errno = 0;
		api_result = nvram_transaction_get(&log_transaction, "log_port", &nvram_value);
		saved_errno = errno;
		remote_config_status = rc_logger_nvram_port_status(
			api_result, saved_errno, nvram_value, 514, 1, 65535, &log_port);
	}
	if (log_transaction.lock_fd >= 0) {
		errno = 0;
		transaction_status = nvram_transaction_end(&log_transaction);
		saved_errno = errno;
		end_status = rc_wan_nvram_write_status(transaction_status, saved_errno);
		if (remote_config_status == 0)
			remote_config_status = end_status;
	}
	if (remote_config_status != 0) {
		/* Never pass a stale or partially read destination to syslogd. */
		log_ipaddr[0] = '\0';
		log_port = 514;
	}
	if (remote_config_status == 0 && is_valid_ipv4(log_ipaddr)) {
		snprintf(host_dst, sizeof(host_dst), "%s:%d", log_ipaddr, log_port);
		syslogd_argv[7] = "-L";		/* local & remote */
		syslogd_argv[8] = "-R";
		syslogd_argv[9] = host_dst;
	}

	timezone_status = setenv_tz();
	/* Keep local syslog available, but report failed timezone setup to PID 1. */
	syslog_config_status = rc_logger_syslog_config_status(
		remote_config_status, timezone_status);

	/*
	 * BusyBox syslogd daemonizes unless -n is supplied. _eval() waits for
	 * that short-lived launcher, not for the detached logging child.
	 */
	errno = 0;
	start_status = _eval(syslogd_argv, NULL, 0, NULL);
	if (start_status != 0) {
		start_errno = rc_service_eval_failure_errno(start_status, errno);
		errno = start_errno;
		logmessage(LOGNAME, "syslogd launcher failed (status=%d, errno=%d)",
			   start_status, start_errno);
		return optional_daemon_rollback_failed_start("syslogd", start_errno, start_errno);
	}

	start_status = service_start_probe_wait("syslogd", PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS);
	if (start_status != 0) {
		start_errno = errno;
		return optional_daemon_rollback_failed_start("syslogd", start_status, start_errno);
	}
	for (attempt = 0; attempt < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; attempt++) {
		process_state = optional_daemon_presence("syslogd", &scan_error);
		if (process_presence_start_postcondition(start_status, process_state) == 0) {
			if (remote_config_status != 0) {
				errno = remote_config_status;
				logmessage(LOGNAME,
					   "remote syslog destination unavailable; local logging remains active (status=%d)",
					   remote_config_status);
			}
			if (syslog_config_status != 0)
				errno = syslog_config_status;
			return syslog_config_status;
		}
		if (process_state == PROCESS_PRESENCE_UNKNOWN) {
			start_errno = scan_error > 0 ? scan_error : EIO;
			if (!process_presence_start_retryable_unknown(process_state, start_errno)) {
				errno = start_errno;
				logmessage(LOGNAME, "cannot verify syslogd startup (errno=%d)",
					   start_errno);
				return optional_daemon_rollback_failed_start("syslogd", -1, start_errno);
			}
		}
		if (attempt + 1 < PROCESS_PRESENCE_START_PROBE_ATTEMPTS) {
			start_status = service_start_probe_wait("syslogd", PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS);
			if (start_status != 0) {
				start_errno = errno;
				return optional_daemon_rollback_failed_start("syslogd", start_status, start_errno);
			}
		}
	}

	errno = ETIMEDOUT;
	logmessage(LOGNAME, "syslogd did not remain running after launch");
	return optional_daemon_rollback_failed_start("syslogd", -1, ETIMEDOUT);
}

static int
start_klogd_unlocked(void)
{
	int start_status, attempt, scan_error, start_errno, already_running;
	enum process_presence process_state;

	start_status = optional_daemon_start_status("klogd", "klogd");
	if (start_status < 0)
		return start_status;
	already_running = (start_status > 0);

	/*
	 * BusyBox klogd daemonizes before opening the kernel log. A concurrent
	 * caller must not accept that short pre-initialization process window as
	 * ready; wait for it to survive the same postcondition probe as a launch.
	 */
	if (!already_running) {
		errno = 0;
		start_status = eval("/sbin/klogd");
		if (start_status != 0) {
			start_errno = rc_service_eval_failure_errno(start_status, errno);
			logmessage(LOGNAME, "klogd launcher failed (status=%d, errno=%d)", start_status, start_errno);
			return optional_daemon_rollback_failed_start("klogd", start_errno, start_errno);
		}
	}

	start_status = service_start_probe_wait("klogd", PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS);
	if (start_status != 0) {
		start_errno = errno > 0 ? errno : EIO;
		if (already_running) {
			errno = start_errno;
			return start_errno;
		}
		return optional_daemon_rollback_failed_start(
			"klogd", start_status, start_errno);
	}
	for (attempt = 0; attempt < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; attempt++) {
		process_state = optional_daemon_presence("klogd", &scan_error);
		if (process_presence_start_postcondition(start_status, process_state) == 0)
			return 0;
		if (process_state == PROCESS_PRESENCE_UNKNOWN) {
			start_errno = scan_error > 0 ? scan_error : EIO;
			if (!process_presence_start_retryable_unknown(process_state, start_errno)) {
				errno = start_errno;
				logmessage(LOGNAME, "cannot verify klogd startup (errno=%d)",
					   start_errno);
				rc_service_lifecycle_restore_errno(start_errno);
				if (already_running)
					return start_errno;
				return optional_daemon_rollback_failed_start(
					"klogd", -1, start_errno);
			}
		}
		if (attempt + 1 < PROCESS_PRESENCE_START_PROBE_ATTEMPTS) {
			start_status = service_start_probe_wait("klogd", PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS);
			if (start_status != 0) {
				start_errno = errno > 0 ? errno : EIO;
				if (already_running) {
					errno = start_errno;
					return start_errno;
				}
				return optional_daemon_rollback_failed_start(
					"klogd", start_status, start_errno);
			}
		}
	}

	errno = ETIMEDOUT;
	if (already_running) {
		logmessage(LOGNAME, "existing klogd did not remain running during readiness probe");
		rc_service_lifecycle_restore_errno(ETIMEDOUT);
		return ETIMEDOUT;
	}
	logmessage(LOGNAME, "klogd did not remain running after launch");
	rc_service_lifecycle_restore_errno(ETIMEDOUT);
	return optional_daemon_rollback_failed_start("klogd", -1, ETIMEDOUT);
}


static int
logger_lifecycle_lock_finish(int lock_fd, int status, const char *operation)
{
	int saved_errno = status > 0 ? status : errno;
	int release_errno;

	if (logger_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			status = -1;
			saved_errno = release_errno;
		}
		logmessage(LOGNAME,
			   "logger %s lifecycle lock release failed (errno=%d)",
			   operation, release_errno);
	}
	if (status != 0 && saved_errno > 0)
		errno = saved_errno;
	return status;
}

static int
logger_lifecycle_stop_lock_finish(int lock_fd, int status, int operation_errno,
				  const char *operation)
{
	int saved_errno = rc_service_stop_failure_errno(status, operation_errno);
	int release_errno;

	if (logger_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			status = -1;
			saved_errno = release_errno;
		}
		logmessage(LOGNAME,
			   "logger %s lifecycle lock release failed (errno=%d)",
			   operation, release_errno);
	}
	if (status != 0)
		rc_service_lifecycle_restore_errno(saved_errno);
	else
		errno = 0;
	return status;
}

int
stop_syslogd(void)
{
	int lock_fd, status, stop_errno;

	lock_fd = logger_lifecycle_lock_acquire();
	if (lock_fd < 0)
		return errno > 0 ? errno : EIO;
	errno = 0;
	status = stop_syslogd_unlocked();
	stop_errno = errno;
	return logger_lifecycle_stop_lock_finish(
		lock_fd, status, stop_errno, "stop syslogd");
}

int
stop_klogd(void)
{
	int lock_fd, status, stop_errno;

	lock_fd = logger_lifecycle_lock_acquire();
	if (lock_fd < 0)
		return errno > 0 ? errno : EIO;
	errno = 0;
	status = stop_klogd_unlocked();
	stop_errno = errno;
	return logger_lifecycle_stop_lock_finish(
		lock_fd, status, stop_errno, "stop klogd");
}

int
start_syslogd(void)
{
	int lock_fd, status;

	lock_fd = logger_lifecycle_lock_acquire();
	if (lock_fd < 0)
		return errno > 0 ? errno : EIO;
	status = start_syslogd_unlocked();
	return logger_lifecycle_lock_finish(lock_fd, status, "start syslogd");
}

int
start_klogd(void)
{
	int lock_fd, status;

	lock_fd = logger_lifecycle_lock_acquire();
	if (lock_fd < 0)
		return errno > 0 ? errno : EIO;
	status = start_klogd_unlocked();
	return logger_lifecycle_lock_finish(lock_fd, status, "start klogd");
}

static int
stop_infosvr_unlocked(void)
{
	char* svcs[] = { "infosvr", NULL };
	return kill_services(svcs, 3, 1);
}

static int
start_infosvr_enabled_unlocked(void)
{
	int start_status, attempt, scan_error, start_errno;
	enum process_presence process_state;
	enum infosvr_start_probe_decision probe_decision;

	start_status = services_lan_bound_service_start_status("infosvr");
	if (start_status != 0)
		return start_status;
	start_status = optional_daemon_start_status("infosvr", "infosvr");
	if (start_status > 0)
		return 0;
	if (start_status < 0)
		return start_status;

	/*
	 * infosvr calls daemon() before entering its packet loop. eval() only
	 * observes the daemonizing parent, so confirm the detached child remains
	 * visible before reporting a successful service start to PID 1.
	 */
	errno = 0;
	start_status = eval("/usr/sbin/infosvr", IFNAME_BR);
	if (start_status != 0) {
		start_errno = rc_service_eval_failure_errno(start_status, errno);
		logmessage("infosvr", "infosvr launch failed (status=%d, errno=%d)",
			   start_status, start_errno);
		return optional_daemon_rollback_failed_start("infosvr", -1, start_errno);
	}

	start_status = service_start_probe_wait("infosvr", INFOSVR_START_INITIAL_WAIT_SECONDS);
	if (start_status != 0) {
		start_errno = errno;
		return optional_daemon_rollback_failed_start("infosvr", start_status, start_errno);
	}
	for (attempt = 0; attempt < INFOSVR_START_PROBE_ATTEMPTS; attempt++) {
		process_state = optional_daemon_presence("infosvr", &scan_error);
		probe_decision = infosvr_start_probe_decide(start_status, process_state, scan_error);
		if (probe_decision == INFOSVR_START_PROBE_READY) return 0;
		if (probe_decision == INFOSVR_START_PROBE_ABORT) {
			start_errno = errno > 0 ? errno : EIO;
			logmessage("infosvr", "cannot verify daemon startup (state=%d, scan_error=%d)", process_state, scan_error);
			return optional_daemon_rollback_failed_start("infosvr", -1, start_errno);
		}
		if (probe_decision == INFOSVR_START_PROBE_RETRY &&
		    attempt + 1 < INFOSVR_START_PROBE_ATTEMPTS) {
			start_status = service_start_probe_wait("infosvr", INFOSVR_START_RETRY_WAIT_SECONDS);
			if (start_status != 0) {
				start_errno = errno;
				return optional_daemon_rollback_failed_start("infosvr", start_status, start_errno);
			}
		}
	}

	errno = ETIMEDOUT;
	logmessage("infosvr", "daemon did not remain running after launch");
	return optional_daemon_rollback_failed_start("infosvr", -1, ETIMEDOUT);
}

static int
start_infosvr_unlocked(void)
{
	int enabled = 0;
	int config_status = service_nvram_match_status(
		"adsc_enable", "1", 0, &enabled);

	if (config_status != 0)
		return config_status;
	if (!enabled)
		return 0;
	return start_infosvr_enabled_unlocked();
}

static int
restart_infosvr_unlocked(void)
{
	struct process_snapshot snapshot;
	enum process_presence process_state;
	int enabled = 0;
	int config_status;
	int stop_status;
	int stop_errno;
	int scan_error;
	int readiness_status;

	/* Preserve a working infosvr if its enable configuration is unreadable. */
	config_status = service_nvram_match_status(
		"adsc_enable", "1", 0, &enabled);
	if (config_status != 0)
		return config_status;

	/* Keep the current daemon alive if br0 cannot accept its replacement. */
	if (enabled) {
		readiness_status = services_lan_bound_service_start_status("infosvr");
		if (readiness_status != 0)
			return readiness_status;
	}

	/* Do not attribute a stale configuration/readiness errno to this stop. */
	errno = 0;
	stop_status = stop_infosvr_unlocked();
	stop_errno = infosvr_lifecycle_stop_errno(stop_status, errno);
	process_state = process_inventory_scan("infosvr", &snapshot);
	scan_error = snapshot.error;
	if (!infosvr_restart_can_start(stop_status, process_state)) {
		process_snapshot_release(&snapshot);
		logmessage(LOGNAME, "refusing infosvr restart: previous daemon absence is unconfirmed (status=%d, state=%d, scan_error=%d)",
			   stop_status, process_state, scan_error);
		if (stop_status != 0) {
			if (stop_errno > 0)
				errno = stop_errno;
			return stop_status;
		}

		/* PID 1 treats negative action_result as a failed notification. */
		if (process_state == PROCESS_PRESENCE_UNKNOWN)
			errno = scan_error > 0 ? scan_error : EIO;
		else
			errno = EBUSY;
		return -1;
	}
	process_snapshot_release(&snapshot);

	if (stop_status != 0)
		logmessage(LOGNAME, "infosvr stop command reported status=%d (errno=%d), but complete process inventory confirms absence%s",
			   stop_status, stop_errno, enabled ? "; continuing restart" : "; service remains disabled");
	if (!enabled) {
		if (stop_status != 0 && stop_errno > 0)
			errno = stop_errno;
		return stop_status;
	}
	return start_infosvr_enabled_unlocked();
}

int
start_infosvr(void)
{
	int lock_fd, status, saved_errno, release_errno;

	lock_fd = infosvr_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		status = infosvr_lifecycle_error_status(errno);
		errno = status;
		logmessage(LOGNAME,
			   "infosvr startup refused: cannot acquire lifecycle lock (errno=%d)",
			   status);
		infosvr_lifecycle_restore_errno(status);
		return status;
	}
	status = start_infosvr_unlocked();
	saved_errno = status > 0 ? status : errno;
	if (infosvr_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			errno = release_errno;
			logmessage(LOGNAME,
				   "infosvr startup failed: cannot release lifecycle lock (errno=%d)",
				   release_errno);
			infosvr_lifecycle_restore_errno(release_errno);
			return release_errno;
		}
	}
	errno = saved_errno;
	return status;
}

int
stop_infosvr(void)
{
	int lock_fd, status, saved_errno, release_errno;

	lock_fd = infosvr_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		status = infosvr_lifecycle_error_status(errno);
		logmessage(LOGNAME,
			   "infosvr stop refused: cannot acquire lifecycle lock (errno=%d)",
			   status);
		infosvr_lifecycle_restore_errno(status);
		return -1;
	}
	errno = 0;
	status = stop_infosvr_unlocked();
	saved_errno = infosvr_lifecycle_stop_errno(status, errno);
	if (infosvr_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			errno = release_errno;
			logmessage(LOGNAME,
				   "infosvr stop failed: cannot release lifecycle lock (errno=%d)",
				   release_errno);
			infosvr_lifecycle_restore_errno(release_errno);
			return -1;
		}
	}
	if (status != 0)
		infosvr_lifecycle_restore_errno(saved_errno);
	else
		errno = 0;
	return status;
}

int
restart_infosvr(void)
{
	int lock_fd, status, saved_errno, release_errno;

	lock_fd = infosvr_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		status = infosvr_lifecycle_error_status(errno);
		logmessage(LOGNAME,
			   "infosvr restart refused: cannot acquire lifecycle lock (errno=%d)",
			   status);
		infosvr_lifecycle_restore_errno(status);
		return -1;
	}
	status = restart_infosvr_unlocked();
	saved_errno = status > 0 ? status : errno;
	if (infosvr_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			errno = release_errno;
			logmessage(LOGNAME,
				   "infosvr restart failed: cannot release lifecycle lock (errno=%d)",
				   release_errno);
			infosvr_lifecycle_restore_errno(release_errno);
			return -1;
		}
	}
	errno = saved_errno;
	return status;
}

static int
stop_crond_unlocked(void)
{
	char* svcs[] = { "crond", NULL };
	return kill_services(svcs, 3, 1);
}

static enum process_presence
crond_process_presence(int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence presence;

	presence = process_inventory_scan("crond", &snapshot);
	if (scan_error)
		*scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	return presence;
}

static int
crond_prepare_timezone_unlocked(void)
{
	int status = crond_timezone_setup_status(setenv_tz());

	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "crond startup refused: timezone configuration failed (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
	}
	return status;
}

static int
start_crond_enabled_unlocked(int timezone_prepared)
{
	char *crond_argv[] = {
		"/usr/sbin/crond",
		NULL,			/* -d8 */
		NULL
	};
	int launch_status, attempt, status, scan_error, preflight_status, launch_errno;
	enum process_presence presence;
	enum crond_start_probe_decision probe_decision;

	/* Do not spawn a second scheduler when start is requested again. */
	preflight_status = optional_daemon_start_status("crond", "crond");
	if (preflight_status > 0) {
		logmessage(LOGNAME, "crond start skipped: scheduler is already running");
		return 0;
	}
	if (preflight_status < 0)
		return preflight_status;

	{
		int debug_logging = 0;
		int config_status = service_nvram_match_status(
			"crond_log", "0", 0, &debug_logging);

		if (config_status != 0) {
			logmessage(LOGNAME,
				   "cannot read crond logging mode; continuing with default logging (status=%d)",
				   config_status);
		} else if (debug_logging) {
			crond_argv[1] = "-d8";
		}
	}

	if (!timezone_prepared) {
		status = crond_prepare_timezone_unlocked();
		if (status != 0)
			return status;
	}

	/*
	 * BusyBox crond exits its launcher successfully after forking. The
	 * detached child still has to enter the spool directory, scan jobs
	 * and publish its pidfile, so _eval() alone is not a daemon postcondition.
	 */
	errno = 0;
	launch_status = _eval(crond_argv, NULL, 0, NULL);
	if (launch_status != 0) {
		launch_errno = rc_service_eval_failure_errno(launch_status, errno);
		logmessage(LOGNAME, "crond launcher failed (status=%d, errno=%d)", launch_status, launch_errno);
		return optional_daemon_rollback_failed_start("crond", -1, launch_errno);
	}

	status = service_start_probe_wait("crond", CROND_START_INITIAL_WAIT_SECONDS);
	if (status != 0) {
		launch_errno = errno;
		return optional_daemon_rollback_failed_start("crond", status, launch_errno);
	}
	for (attempt = 0; attempt < CROND_START_PROBE_ATTEMPTS; attempt++) {
		presence = crond_process_presence(&scan_error);
		probe_decision = crond_start_probe_decide(launch_status, presence, scan_error);
		if (probe_decision == CROND_START_PROBE_READY) return 0;
		if (probe_decision == CROND_START_PROBE_ABORT) {
			launch_errno = errno > 0 ? errno : EIO;
			logmessage(LOGNAME, "cannot verify crond startup postcondition (state=%d, scan_error=%d)", presence, scan_error);
			return optional_daemon_rollback_failed_start("crond", -1, launch_errno);
		}
		if (probe_decision == CROND_START_PROBE_RETRY &&
		    attempt + 1 < CROND_START_PROBE_ATTEMPTS) {
			status = service_start_probe_wait("crond", CROND_START_RETRY_WAIT_SECONDS);
			if (status != 0) {
				launch_errno = errno;
				return optional_daemon_rollback_failed_start("crond", status, launch_errno);
			}
		}
	}

	logmessage(LOGNAME, "crond daemon did not remain running after launch");
	errno = ETIMEDOUT;
	return optional_daemon_rollback_failed_start("crond", -1, ETIMEDOUT);
}


static int
start_crond_unlocked(void)
{
	int enabled = 0;
	int config_status = service_nvram_match_status(
		"crond_enable", "1", 0, &enabled);

	if (config_status != 0)
		return config_status;
	if (!enabled)
		return 0;
	return start_crond_enabled_unlocked(0);
}


static int
restart_crond_unlocked(void)
{
	int enabled = 0;
	int config_status, timezone_status, stop_status, stop_errno;
	int scan_error = 0;
	enum process_presence process_state;
	enum crond_restart_action action;

	config_status = service_nvram_match_status(
		"crond_enable", "1", 0, &enabled);
	action = crond_restart_action_for_configuration(config_status, enabled);
	if (action == CROND_RESTART_ABORT)
		return config_status;

	/* Timezone setup is mandatory too; do not stop a working scheduler until
	 * every checked restart prerequisite has succeeded. */
	timezone_status = 0;
	if (action == CROND_RESTART_START) {
		timezone_status = crond_prepare_timezone_unlocked();
		if (timezone_status != 0)
			return timezone_status;
	}

	errno = 0;
	stop_status = stop_crond_unlocked();
	stop_errno = rc_service_stop_failure_errno(stop_status, errno);
	process_state = crond_process_presence(&scan_error);
	if (!crond_restart_can_start(stop_status, process_state)) {
		logmessage(LOGNAME,
			   "refusing crond restart: previous daemon absence is unconfirmed (status=%d, state=%d, scan_error=%d)",
			   stop_status, process_state, scan_error);
		if (stop_status != 0) {
			if (stop_errno > 0)
				errno = stop_errno;
			return stop_status;
		}
		if (process_state == PROCESS_PRESENCE_UNKNOWN)
			errno = scan_error > 0 ? scan_error : EIO;
		else
			errno = EBUSY;
		return -1;
	}

	if (stop_status != 0)
		logmessage(LOGNAME,
			   "crond stop command reported status=%d (errno=%d), but complete process inventory confirms absence%s",
			   stop_status, stop_errno,
			   action == CROND_RESTART_START ? "; continuing restart" : "; scheduler remains disabled");
	if (action == CROND_RESTART_STOP_ONLY) {
		if (stop_status != 0 && stop_errno > 0)
			errno = stop_errno;
		return stop_status;
	}
	return start_crond_enabled_unlocked(1);
}
/* POSIX record locks are process-associated; all three public operations
 * must share one lock, and restart must not release it between stop and start. */
static int
crond_lifecycle_lock_finish(int lock_fd, int status, const char *operation)
{
	int saved_errno = status > 0 ? status : errno;
	int release_errno;

	if (crond_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			logmessage(LOGNAME,
				   "crond %s failed: cannot release lifecycle lock (errno=%d)",
				   operation, release_errno);
			rc_service_lifecycle_restore_errno(release_errno);
			return -1;
		}
	}
	errno = saved_errno;
	return status;
}

static int
crond_stop_lifecycle_lock_finish(int lock_fd, int status, int operation_errno)
{
	int saved_errno = rc_service_stop_failure_errno(status, operation_errno);
	int release_errno;

	if (crond_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			logmessage(LOGNAME,
				   "crond stop failed: cannot release lifecycle lock (errno=%d)",
				   release_errno);
			rc_service_lifecycle_restore_errno(release_errno);
			return -1;
		}
	}
	if (status != 0)
		rc_service_lifecycle_restore_errno(saved_errno);
	else
		errno = 0;
	return status;
}

int
start_crond(void)
{
	int lock_fd, status;

	lock_fd = crond_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		logmessage(LOGNAME,
			   "crond startup refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return -1;
	}
	status = start_crond_unlocked();
	return crond_lifecycle_lock_finish(lock_fd, status, "startup");
}

int
stop_crond(void)
{
	int lock_fd, status, stop_errno;

	lock_fd = crond_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		logmessage(LOGNAME,
			   "crond stop refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return -1;
	}
	errno = 0;
	status = stop_crond_unlocked();
	stop_errno = errno;
	return crond_stop_lifecycle_lock_finish(lock_fd, status, stop_errno);
}

int
restart_crond(void)
{
	int lock_fd, status;

	lock_fd = crond_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		logmessage(LOGNAME,
			   "crond restart refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return -1;
	}
	status = restart_crond_unlocked();
	return crond_lifecycle_lock_finish(lock_fd, status, "restart");
}

static enum process_presence
networkmap_validate_identity(void *context,
			     const struct process_identity *identity)
{
	(void)context;
	return process_identity_validate("networkmap", identity);
}

static int
networkmap_send_signal(void *context, pid_t pid, int sig)
{
	(void)context;
	return kill(pid, sig);
}

static int
start_networkmap_unlocked(int first_call)
{
	struct process_snapshot snapshot;
	enum process_presence state;
	enum networkmap_start_probe_decision probe_decision;
	int scan_error, launch_status, attempt, launch_errno;

	launch_status = services_lan_bound_service_start_status("networkmap");
	if (launch_status != 0)
		return launch_status;

	state = process_inventory_scan("networkmap", &snapshot);
	if (state == PROCESS_PRESENCE_RUNNING) {
		process_snapshot_release(&snapshot);
		return 0;
	}
	if (!networkmap_start_allowed(state)) {
		scan_error = snapshot.error > 0 ? snapshot.error : EIO;
		process_snapshot_release(&snapshot);
		logmessage(LOGNAME, "networkmap start aborted: process inventory unknown (errno=%d)",
			   scan_error);
		rc_service_lifecycle_restore_errno(scan_error);
		return -1;
	}
	process_snapshot_release(&snapshot);

	/*
	 * networkmap calls daemon(0, 0) before opening its pidfile and entering
	 * the scan loop. eval() observes the parent; verify the detached child.
	 */
	errno = 0;
	launch_status = eval("/usr/sbin/networkmap", (first_call) ? "-w" : "");
	if (launch_status != 0) {
		launch_errno = rc_service_eval_failure_errno(launch_status, errno);
		logmessage(LOGNAME, "networkmap launch failed (status=%d, errno=%d)", launch_status, launch_errno);
		return optional_daemon_rollback_failed_start("networkmap", launch_errno, launch_errno);
	}

	launch_status = service_start_probe_wait("networkmap", NETWORKMAP_START_INITIAL_WAIT_SECONDS);
	if (launch_status != 0) {
		launch_errno = rc_service_start_failure_errno(launch_status, errno);
		return optional_daemon_rollback_failed_start("networkmap", launch_status, launch_errno);
	}
	for (attempt = 0; attempt < NETWORKMAP_START_PROBE_ATTEMPTS; attempt++) {
		state = process_inventory_scan("networkmap", &snapshot);
		probe_decision = networkmap_start_probe_decide(state, snapshot.error);
		if (probe_decision == NETWORKMAP_START_PROBE_READY) {
			process_snapshot_release(&snapshot);
			return 0;
		}
		if (probe_decision == NETWORKMAP_START_PROBE_ABORT) {
			scan_error = snapshot.error > 0 ? snapshot.error :
				(errno > 0 ? errno : EIO);
			process_snapshot_release(&snapshot);
			launch_errno = scan_error;
			logmessage(LOGNAME,
				   "networkmap startup inventory unavailable (state=%d, errno=%d)",
				   state, scan_error);
			return optional_daemon_rollback_failed_start("networkmap", -1, launch_errno);
		}
		process_snapshot_release(&snapshot);
		if (probe_decision == NETWORKMAP_START_PROBE_RETRY &&
		    attempt + 1 < NETWORKMAP_START_PROBE_ATTEMPTS) {
			launch_status = service_start_probe_wait(
				"networkmap", NETWORKMAP_START_RETRY_WAIT_SECONDS);
			if (launch_status != 0) {
				launch_errno = rc_service_start_failure_errno(launch_status, errno);
				return optional_daemon_rollback_failed_start("networkmap", launch_status, launch_errno);
			}
		}
	}

	logmessage(LOGNAME, "networkmap daemon did not remain running after launch");
	errno = ETIMEDOUT;
	return optional_daemon_rollback_failed_start("networkmap", -1, ETIMEDOUT);
}

static int
stop_networkmap_unlocked(void)
{
	char* svcs[] = { "networkmap", NULL };
	return kill_services(svcs, 3, 1);
}

static int
restart_networkmap_unlocked(void)
{
	struct process_snapshot snapshot;
	enum process_presence state;
	enum networkmap_daemon_action action;
	int scan_error, result, saved_errno, attempt, readiness_status;

	/* Refresh is bridge-bound too; don't signal a daemon during bridge loss. */
	readiness_status = services_lan_bound_service_start_status("networkmap");
	if (readiness_status != 0)
		return readiness_status;

	/*
	 * A daemon can exit after the first inventory but before its identity-
	 * bound SIGUSR1. If every snapshotted generation vanished, rescan instead
	 * of reporting a successful refresh that never reached a process.
	 */
	for (attempt = 0; attempt < NETWORKMAP_REFRESH_RETRY_ATTEMPTS; attempt++) {
		state = process_inventory_scan("networkmap", &snapshot);
		action = networkmap_action_for_presence(state);
		if (action == NETWORKMAP_DAEMON_ABORT) {
			scan_error = snapshot.error > 0 ? snapshot.error : EIO;
			process_snapshot_release(&snapshot);
			logmessage(LOGNAME,
				   "networkmap restart aborted: process inventory unknown (errno=%d)",
				   scan_error);
			rc_service_lifecycle_restore_errno(scan_error);
			return -1;
		}
		if (action == NETWORKMAP_DAEMON_START) {
			process_snapshot_release(&snapshot);
			return start_networkmap_unlocked(0);
		}

		result = networkmap_signal_snapshot(&snapshot, SIGUSR1,
						    networkmap_validate_identity,
						    networkmap_send_signal, NULL);
		saved_errno = errno;
		process_snapshot_release(&snapshot);
		if (result == 0)
			return 0;
		if (saved_errno != ESRCH) {
			saved_errno = saved_errno > 0 ? saved_errno : EIO;
			logmessage(LOGNAME,
				   "networkmap refresh signal failed (errno=%d)", saved_errno);
			rc_service_lifecycle_restore_errno(saved_errno);
			return -1;
		}
	}

	logmessage(LOGNAME,
		   "networkmap restart could not refresh a stable process generation");
	rc_service_lifecycle_restore_errno(EAGAIN);
	return -1;
}

/*
 * Startup, shutdown and refresh must share one lifecycle critical section.
 * Otherwise concurrent RC requests can both observe ABSENT and launch two
 * detached scanners whose individually atomic PID publications race.
 */
int
start_networkmap(int first_call)
{
	int lock_fd, status, saved_errno, release_errno;

	lock_fd = networkmap_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		logmessage(LOGNAME,
			   "networkmap startup refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return -1;
	}

	status = start_networkmap_unlocked(first_call);
	saved_errno = status > 0 ? status : errno;
	if (networkmap_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			logmessage(LOGNAME,
				   "networkmap startup failed: cannot release lifecycle lock (errno=%d)",
				   release_errno);
			rc_service_lifecycle_restore_errno(release_errno);
			return -1;
		}
	}
	errno = saved_errno;
	return status;
}

int
stop_networkmap(void)
{
	int lock_fd, status, saved_errno, release_errno;

	lock_fd = networkmap_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		logmessage(LOGNAME,
			   "networkmap stop refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return -1;
	}

	errno = 0;
	status = stop_networkmap_unlocked();
	saved_errno = rc_service_stop_failure_errno(status, errno);
	if (networkmap_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			logmessage(LOGNAME,
				   "networkmap stop failed: cannot release lifecycle lock (errno=%d)",
				   release_errno);
			rc_service_lifecycle_restore_errno(release_errno);
			return -1;
		}
	}
	if (status != 0)
		rc_service_lifecycle_restore_errno(saved_errno);
	else
		errno = 0;
	return status;
}

int
restart_networkmap(void)
{
	int lock_fd, status, saved_errno, release_errno;

	lock_fd = networkmap_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		logmessage(LOGNAME,
			   "networkmap restart refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return -1;
	}

	status = restart_networkmap_unlocked();
	saved_errno = errno;
	if (networkmap_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			logmessage(LOGNAME,
				   "networkmap restart failed: cannot release lifecycle lock (errno=%d)",
				   release_errno);
			rc_service_lifecycle_restore_errno(release_errno);
			return -1;
		}
	}
	errno = saved_errno;
	return status;
}

static int
stop_telnetd_unlocked(void)
{
	char* svcs[] = { "telnetd", NULL };
	return optional_daemon_stop_status("telnetd", "telnetd", kill_services(svcs, 3, 1));
}

static enum process_presence
telnetd_start_rollback_scan(void *context, int *scan_error)
{
	if (!context || strcmp((const char *)context, "telnetd") != 0) {
		if (scan_error)
			*scan_error = EINVAL;
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	return optional_daemon_presence("telnetd", scan_error);
}

static int
telnetd_start_rollback_stop(void *context)
{
	if (!context || strcmp((const char *)context, "telnetd") != 0) {
		errno = EINVAL;
		return EINVAL;
	}
	return stop_telnetd_unlocked();
}

static int
telnetd_start_rollback_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static int
telnetd_start_failure_recover(int failure_status, int failure_errno, const char *phase)
{
	int stop_status = 0;
	int scan_error = 0;
	int saved_errno;
	int result;
	enum process_presence final_state = PROCESS_PRESENCE_UNKNOWN;

	result = detached_daemon_start_rollback_with_grace_ops(
		failure_status, failure_errno, telnetd_start_rollback_stop,
		telnetd_start_rollback_scan, telnetd_start_rollback_wait,
		(void *)"telnetd", PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS,
		3U, &stop_status, &final_state, &scan_error);
	saved_errno = errno;
	if (final_state == PROCESS_PRESENCE_ABSENT && stop_status == 0) {
		logmessage(LOGNAME,
			   "telnetd startup rollback after %s confirmed process absent",
			   phase);
	} else {
		logmessage(LOGNAME,
			   "telnetd startup rollback after %s incomplete (primary_status=%d, stop_status=%d, process_state=%d, scan_error=%d)",
			   phase, failure_status, stop_status, final_state, scan_error);
	}
	errno = saved_errno;
	return result;
}

static int
start_telnetd_unlocked(void);

static int
run_telnetd_unlocked(void)
{
	int stop_status, stop_errno;

	/* A diagnostic must not replace the stop operation's primary errno. */
	errno = 0;
	stop_status = stop_telnetd_unlocked();
	if (stop_status != 0) {
		stop_errno = rc_service_start_failure_errno(stop_status, errno);
		logmessage(LOGNAME, "telnetd manual restart aborted because stop failed (status=%d)",
			   stop_status);
		rc_service_lifecycle_restore_errno(stop_errno);
		return stop_status;
	}

	return start_telnetd_unlocked();
}

static int
start_telnetd_unlocked(void)
{
	int start_status, attempt, scan_error, failure_errno;
	int telnet_enabled = 0;
	int config_status = service_nvram_match_status(
		"telnetd", "1", 0, &telnet_enabled);
	enum process_presence process_state;

	if (config_status != 0)
		return config_status;
	if (!telnet_enabled)
		return 0;

	start_status = services_protected_listener_start_status("telnetd");
	if (start_status != 0)
		return start_status;

	start_status = optional_daemon_start_status("telnetd", "telnetd");
	if (start_status > 0)
		return 0;
	if (start_status < 0) {
		failure_errno = rc_service_start_failure_errno(start_status, errno);
		errno = failure_errno;
		logmessage(LOGNAME, "telnetd start aborted: process inventory unavailable (status=%d, errno=%d)",
			   start_status, failure_errno);
		errno = failure_errno;
		return start_status;
	}

	/*
	 * BusyBox telnetd daemonizes before binding/listening. eval() only observes
	 * the parent, so a bind or post-fork setup failure must not be reported as
	 * a successful remote-terminal start.
	 */
	errno = 0;
	start_status = eval("telnetd");
	if (start_status != 0) {
		failure_errno = rc_service_eval_failure_errno(start_status, errno);
		errno = failure_errno;
		logmessage(LOGNAME, "telnetd launcher failed (status=%d, errno=%d)", start_status, failure_errno);
		errno = failure_errno;
		return telnetd_start_failure_recover(failure_errno, failure_errno, "launcher");
	}

	start_status = service_start_probe_wait("telnetd", PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS);
	if (start_status != 0) {
		failure_errno = rc_service_start_failure_errno(start_status, errno);
		return telnetd_start_failure_recover(start_status, failure_errno, "initial startup");
	}
	for (attempt = 0; attempt < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; attempt++) {
		process_state = optional_daemon_presence("telnetd", &scan_error);
		if (process_presence_start_postcondition(start_status, process_state) == 0)
			return 0;
		if (process_state == PROCESS_PRESENCE_UNKNOWN) {
			failure_errno = scan_error > 0 ? scan_error : EIO;
			if (!process_presence_start_retryable_unknown(process_state, failure_errno)) {
				errno = failure_errno;
				logmessage(LOGNAME, "cannot verify telnetd startup (errno=%d)",
					   failure_errno);
				errno = failure_errno;
				return telnetd_start_failure_recover(-1, failure_errno, "process inventory");
			}
		}
		if (attempt + 1 < PROCESS_PRESENCE_START_PROBE_ATTEMPTS) {
			start_status = service_start_probe_wait("telnetd", PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS);
			if (start_status != 0) {
				failure_errno = rc_service_start_failure_errno(start_status, errno);
				return telnetd_start_failure_recover(start_status, failure_errno, "retry");
			}
		}
	}

	failure_errno = ETIMEDOUT;
	errno = failure_errno;
	logmessage(LOGNAME, "telnetd daemon did not remain running after launch");
	errno = failure_errno;
	/* A detached listener can appear just after the final ABSENT snapshot. */
	return telnetd_start_failure_recover(-1, failure_errno, "readiness timeout");
}

/* Keep manual restart and queued stop/start notifications in one critical
 * section; POSIX record locks are process-associated, so internals stay
 * unlocked while this owner holds the descriptor. */
static int
telnetd_lifecycle_lock_finish(int lock_fd, int status, const char *operation)
{
	int saved_errno = status > 0 ? status : errno;
	int release_errno;

	if (telnetd_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			logmessage(LOGNAME,
				   "telnetd %s failed: cannot release lifecycle lock (errno=%d)",
				   operation, release_errno);
			rc_service_lifecycle_restore_errno(release_errno);
			return -1;
		}
	}
	errno = saved_errno;
	return status;
}

int
start_telnetd(void)
{
	int lock_fd, status;

	lock_fd = telnetd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		logmessage(LOGNAME,
			   "telnetd startup refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return -1;
	}
	status = start_telnetd_unlocked();
	return telnetd_lifecycle_lock_finish(lock_fd, status, "startup");
}

static int
telnetd_stop_lifecycle_lock_finish(int lock_fd, int status, int operation_errno)
{
	int saved_errno = rc_service_stop_failure_errno(status, operation_errno);
	int release_errno;

	if (telnetd_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			logmessage(LOGNAME,
				   "telnetd stop failed: cannot release lifecycle lock (errno=%d)",
				   release_errno);
			rc_service_lifecycle_restore_errno(release_errno);
			return -1;
		}
	}
	if (status != 0)
		rc_service_lifecycle_restore_errno(saved_errno);
	else
		errno = 0;
	return status;
}

int
stop_telnetd(void)
{
	int lock_fd, status, stop_errno;

	lock_fd = telnetd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		logmessage(LOGNAME,
			   "telnetd stop refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return -1;
	}
	errno = 0;
	status = stop_telnetd_unlocked();
	stop_errno = errno;
	return telnetd_stop_lifecycle_lock_finish(lock_fd, status, stop_errno);
}

int
run_telnetd(void)
{
	int lock_fd, status;

	lock_fd = telnetd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		logmessage(LOGNAME,
			   "telnetd restart refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return -1;
	}
	status = run_telnetd_unlocked();
	return telnetd_lifecycle_lock_finish(lock_fd, status, "restart");
}

#if defined(APP_SSHD)
static enum process_presence
sshd_process_presence_for_name(const char *process_name, int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence presence;

	presence = process_inventory_scan(process_name, &snapshot);
	if (scan_error)
		*scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	if (presence != PROCESS_PRESENCE_ABSENT &&
	    presence != PROCESS_PRESENCE_RUNNING) {
		if (scan_error && *scan_error <= 0)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	return presence;
}

/*
 * Both SSH servers can be installed in one firmware: Dropbear is included
 * unconditionally, while OpenSSH is an optional feature. Inspect both names
 * so the configured backend does not hide an already-running alternate one.
 */
static enum process_presence
sshd_process_states_read(int *scan_error,
			 enum process_presence *dropbear_state,
			 enum process_presence *openssh_state)
{
	int dropbear_error = 0, openssh_error = 0;
	enum process_presence state;

	if (!dropbear_state || !openssh_state) {
		if (scan_error)
			*scan_error = EINVAL;
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	*dropbear_state = sshd_process_presence_for_name(
		"dropbear", &dropbear_error);
	*openssh_state = sshd_process_presence_for_name(
		"sshd", &openssh_error);
	state = sshd_process_presence_merge(*dropbear_state, *openssh_state);
	if (scan_error)
		*scan_error = 0;
	if (state == PROCESS_PRESENCE_UNKNOWN) {
		int saved_error = sshd_process_inventory_error(
			*dropbear_state, dropbear_error, *openssh_state, openssh_error);
		if (scan_error)
			*scan_error = saved_error;
		errno = saved_error;
	}
	return state;
}

static enum process_presence
sshd_process_presence(int *scan_error)
{
	enum process_presence dropbear_state, openssh_state;

	return sshd_process_states_read(scan_error, &dropbear_state,
					&openssh_state);
}

int is_sshd_run(void)
{
	return sshd_process_presence(NULL) == PROCESS_PRESENCE_RUNNING;
}

static int
stop_sshd_unlocked(void)
{
	/*
	 * The selector can change before its restart notification runs. Stop
	 * either known backend, not merely the one currently selected by NVRAM.
	 */
	char *service_names[3];

	service_names[0] = "dropbear";
	service_names[1] = "sshd";
	service_names[2] = NULL;
	return kill_services(service_names, 3, 1);
}

static int
sshd_lifecycle_lock_finish(int lock_fd, int status, const char *operation)
{
	int saved_errno = status > 0 ? status : errno;
	int release_errno;

	if (sshd_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			logmessage(LOGNAME,
				   "SSH %s failed: cannot release lifecycle lock (errno=%d)",
				   operation, release_errno);
			rc_service_lifecycle_restore_errno(release_errno);
			return -1;
		}
	}
	errno = saved_errno;
	return status;
}

static int
sshd_stop_lifecycle_lock_finish(int lock_fd, int status, int operation_errno)
{
	int saved_errno = rc_service_stop_failure_errno(status, operation_errno);
	int release_errno;

	if (sshd_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			logmessage(LOGNAME,
				   "SSH stop failed: cannot release lifecycle lock (errno=%d)",
				   release_errno);
			rc_service_lifecycle_restore_errno(release_errno);
			return -1;
		}
	}
	if (status != 0)
		rc_service_lifecycle_restore_errno(saved_errno);
	else
		errno = 0;
	return status;
}

int
stop_sshd(void)
{
	int lock_fd, status, stop_errno;

	lock_fd = sshd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		logmessage(LOGNAME,
			   "SSH stop refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return -1;
	}
	errno = 0;
	status = stop_sshd_unlocked();
	stop_errno = errno;
	return sshd_stop_lifecycle_lock_finish(lock_fd, status, stop_errno);
}

static int
sshd_enabled_mode_read(int *sshd_mode)
{
	char *value = NULL;
	int api_result, saved_errno, status;

	if (!sshd_mode)
		return EINVAL;
	errno = 0;
	api_result = nvram_get_checked("sshd_enable", &value);
	saved_errno = errno;
	status = sshd_nvram_mode_status(api_result, saved_errno,
					value, sshd_mode);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read SSH enable configuration; preserving current daemon state (errno=%d)",
			   status);
		errno = status;
		return status;
	}
	return 0;
}

static int
sshd_start_rollback_stop(void *context)
{
	(void)context;
	return stop_sshd_unlocked();
}

static enum process_presence
sshd_start_rollback_scan(void *context, int *scan_error)
{
	(void)context;
	return sshd_process_presence(scan_error);
}

static int
sshd_start_rollback_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static int
sshd_start_failure_recover(int failure_status, const char *phase,
			   enum process_presence *final_state_out,
			   int *final_scan_error_out)
{
	int failure_errno = errno > 0 ? errno : EIO;
	int stop_status = 0;
	int scan_error = 0;
	int rollback_status;
	enum process_presence after_stop = PROCESS_PRESENCE_UNKNOWN;

	if (final_state_out)
		*final_state_out = PROCESS_PRESENCE_UNKNOWN;
	if (final_scan_error_out)
		*final_scan_error_out = 0;

	/*
	 * A selected backend may daemonize after a failed launcher/readiness
	 * path or remain exposed after a firewall failure. Keep the SSH lifecycle
	 * lock held while repeatedly stopping and re-scanning both backends.
	 * Preserve the original failure status and errno.
	 */
	if (failure_status == 0)
		failure_status = -1;
	rollback_status = detached_daemon_start_rollback_with_grace_ops(
		failure_status, failure_errno, sshd_start_rollback_stop,
		sshd_start_rollback_scan, sshd_start_rollback_wait, NULL,
		PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS, 3U, &stop_status,
		&after_stop, &scan_error);
	if (final_state_out)
		*final_state_out = after_stop;
	if (final_scan_error_out)
		*final_scan_error_out = scan_error;
	if (sshd_failed_start_preserve_running_state(after_stop)) {
		logmessage(LOGNAME,
			   "SSH daemon may remain active after %s failure (stop_status=%d, state=%d, scan_error=%d)",
			   phase, stop_status, after_stop, scan_error);
	} else if (stop_status != 0) {
		logmessage(LOGNAME,
			   "SSH daemon confirmed absent after %s failure but stop reported status=%d",
			   phase, stop_status);
	}

	errno = failure_errno;
	return rollback_status;
}

static int
sshd_start_binary_preflight(int sshd_mode)
{
	const char *binary_path;
	struct stat binary_stat;
	int stat_error = 0;
	int is_regular = 0;
	int access_error = 0;
	int status;

	if (sshd_mode == 0)
		return 0;
	if (sshd_mode == 1)
		binary_path = "/usr/sbin/dropbear";
	else if (sshd_mode == 2)
		binary_path = "/usr/sbin/sshd";
	else {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	if (stat(binary_path, &binary_stat) != 0)
		stat_error = errno > 0 ? errno : EIO;
	else
		is_regular = S_ISREG(binary_stat.st_mode) ? 1 : 0;

	if (stat_error == 0 && is_regular) {
		errno = 0;
		if (access(binary_path, X_OK) != 0)
			access_error = errno > 0 ? errno : EACCES;
	}
	status = sshd_binary_preflight_status(sshd_mode, stat_error,
					      is_regular, access_error);
	if (status != 0) {
		logmessage(LOGNAME,
			   "SSH start refused: selected daemon executable is unavailable or not executable at %s (errno=%d)",
			   binary_path, status);
		errno = status;
		return -1;
	}
	return 0;
}

static int
start_sshd_with_mode(int sshd_mode, int binary_preflight_done)
{
	enum process_presence state, dropbear_state, openssh_state;
	enum process_presence target_state, other_state;
	const char *process_name;
	int scan_error = 0;
	int start_status;
	int start_errno;
	int attempt;

	if (sshd_mode != 1 && sshd_mode != 2)
		return 0;
	start_status = services_protected_listener_start_status("SSH");
	if (start_status != 0)
		return start_status;
	process_name = sshd_process_name_for_mode(sshd_mode);
	if (!process_name) {
		errno = EINVAL;
		return -1;
	}

	state = sshd_process_states_read(&scan_error, &dropbear_state,
					 &openssh_state);
	if (state == PROCESS_PRESENCE_UNKNOWN) {
		int inventory_errno = scan_error > 0 ? scan_error : EIO;

		logmessage(LOGNAME,
			   "SSH start aborted: process inventory unknown (errno=%d)",
			   inventory_errno);
		rc_service_lifecycle_restore_errno(inventory_errno);
		return -1;
	}
	if (sshd_start_already_satisfied(sshd_mode, dropbear_state,
					 openssh_state))
		return 0;

	/* A mode switch must never stop the working backend before validating
	 * the executable for the selected replacement backend. */
	if (!binary_preflight_done &&
	    sshd_start_binary_preflight(sshd_mode) != 0)
		return -1;

	/*
	 * A mode switch can leave the previous backend running. Do not report
	 * that process as satisfying the new mode: stop both and verify absence
	 * before launching the selected daemon.
	 */
	if (state == PROCESS_PRESENCE_RUNNING) {
		int stop_status;
		int stop_errno;

		/*
		 * kill_services() can report a compensated stop error after the
		 * daemon has exited. Re-scan both backends before deciding whether
		 * the replacement mode is safe to launch.
		 */
		errno = 0;
		stop_status = stop_sshd_unlocked();
		stop_errno = errno;
		state = sshd_process_presence(&scan_error);
		if (!sshd_start_after_stop_allowed(stop_status, state)) {
			int failure_errno;

			if (stop_status != 0)
				failure_errno = stop_errno > 0 ? stop_errno : EIO;
			else if (state == PROCESS_PRESENCE_UNKNOWN)
				failure_errno = scan_error > 0 ? scan_error : EIO;
			else
				failure_errno = EBUSY;
			logmessage(LOGNAME,
				   "SSH mode switch aborted: previous backend absence is unconfirmed (stop_status=%d, state=%d, scan_error=%d)",
				   stop_status, state, scan_error);
			rc_service_lifecycle_restore_errno(failure_errno);
			return stop_status != 0 ? stop_status : -1;
		}
		if (stop_status != 0)
			logmessage(LOGNAME,
				   "SSH mode switch stop reported status=%d (errno=%d), but both daemon inventories confirm absence; continuing mode switch",
				   stop_status, stop_errno);
	}

	errno = 0;
	if (sshd_mode == 2)
		start_status = eval("/usr/bin/sshd.sh", "start", "-s");
	else
		start_status = eval("/usr/bin/sshd.sh", "start");
	if (start_status != 0) {
		start_errno = rc_service_eval_failure_errno(start_status, errno);
		errno = start_errno;
		logmessage(LOGNAME, "SSH launcher failed (status=%d, errno=%d)",
			   start_status, start_errno);
		errno = start_errno;
		return sshd_start_failure_recover(start_errno, "launcher", NULL, NULL);
	}

	/*
	 * OpenSSH and Dropbear detach from the RC launcher. Require the selected
	 * daemon to remain visible and the alternate backend to remain absent.
	 */
	start_status = service_start_probe_wait("SSH", PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS);
	if (start_status != 0)
		return sshd_start_failure_recover(start_status, "initial startup", NULL, NULL);
	for (attempt = 0; attempt < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; attempt++) {
		state = sshd_process_states_read(&scan_error, &dropbear_state,
						 &openssh_state);
		if (state == PROCESS_PRESENCE_UNKNOWN) {
			start_errno = scan_error > 0 ? scan_error : EIO;
			if (!process_presence_start_retryable_unknown(state, start_errno)) {
				logmessage(LOGNAME, "cannot verify SSH startup (errno=%d)",
					   start_errno);
				rc_service_lifecycle_restore_errno(start_errno);
				return sshd_start_failure_recover(-1, "process inventory", NULL, NULL);
			}
		}
		if (sshd_mode == 1) {
			target_state = dropbear_state;
			other_state = openssh_state;
		} else {
			target_state = openssh_state;
			other_state = dropbear_state;
		}
		if (sshd_start_postcondition(start_status, target_state) == 0 &&
		    other_state == PROCESS_PRESENCE_ABSENT)
			return 0;
		if (attempt + 1 < PROCESS_PRESENCE_START_PROBE_ATTEMPTS) {
			start_status = service_start_probe_wait("SSH", PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS);
			if (start_status != 0)
				return sshd_start_failure_recover(start_status, "retry", NULL, NULL);
		}
	}

	logmessage(LOGNAME, "selected SSH daemon did not remain running after launch");
	rc_service_lifecycle_restore_errno(ETIMEDOUT);
	return sshd_start_failure_recover(-1, "readiness timeout", NULL, NULL);
}

static int
start_sshd_unlocked(void)
{
	int sshd_mode, config_status;

	config_status = sshd_enabled_mode_read(&sshd_mode);
	if (config_status != 0)
		return config_status;
	return start_sshd_with_mode(sshd_mode, 0);
}

int
start_sshd(void)
{
	int lock_fd, status;

	lock_fd = sshd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		logmessage(LOGNAME,
			   "SSH start refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return -1;
	}
	status = start_sshd_unlocked();
	return sshd_lifecycle_lock_finish(lock_fd, status, "start");
}

static int
restart_sshd_unlocked(void)
{
	enum process_presence before_state;
	enum process_presence stopped_state;
	enum process_presence after_state;
	enum process_presence dropbear_state, openssh_state;
	int scan_error;
	int start_errno = 0;
	int stop_status;
	int stop_errno = 0;
	int start_status;
	int firewall_status = 0;
	int firewall_errno = 0;
	int firewall_refresh_needed = 0;
	int sshd_public_access = 0;
	int firewall_enabled = 0;
	int firewall_config_status = 0;
	int sshd_mode, config_status;

	config_status = sshd_enabled_mode_read(&sshd_mode);
	if (config_status != 0) {
		logmessage(LOGNAME,
			   "SSH restart aborted before stop because enable configuration is unreadable (errno=%d)",
			   config_status);
		errno = config_status;
		return -1;
	}

	/*
	 * Restart is destructive: validate the replacement binary before the
	 * current backend is stopped. start_sshd_with_mode() receives this
	 * successful preflight so it need not introduce another post-stop race.
	 */
	if (sshd_mode != 0 && sshd_start_binary_preflight(sshd_mode) != 0)
		return -1;

	before_state = sshd_process_presence(&scan_error);
	if (!sshd_restart_before_state_allows_stop(before_state)) {
		int inventory_errno = scan_error > 0 ? scan_error : EIO;

		logmessage(LOGNAME, "SSH restart aborted: initial process inventory unknown (scan_error=%d)",
			   inventory_errno);
		rc_service_lifecycle_restore_errno(inventory_errno);
		return -1;
	}

	stop_status = 0;
	stop_errno = 0;
	if (sshd_restart_requires_stop(before_state)) {
		errno = 0;
		stop_status = stop_sshd_unlocked();
		stop_errno = errno;
	}

	/* A fresh two-backend inventory is authoritative after bounded stop. */
	stopped_state = sshd_process_presence(&scan_error);
	if (!sshd_start_after_stop_allowed(stop_status, stopped_state)) {
		int failure_errno;

		if (stop_status != 0)
			failure_errno = stop_errno > 0 ? stop_errno : EIO;
		else if (stopped_state == PROCESS_PRESENCE_UNKNOWN)
			failure_errno = scan_error > 0 ? scan_error : EIO;
		else
			failure_errno = EBUSY;
		logmessage(LOGNAME, "SSH restart aborted: previous daemon absence is unconfirmed (stop_status=%d, state=%d, scan_error=%d)",
			   stop_status, stopped_state, scan_error);
		rc_service_lifecycle_restore_errno(failure_errno);
		return stop_status != 0 ? stop_status : -1;
	}
	if (stop_status != 0)
		logmessage(LOGNAME,
			   "SSH stop command reported status=%d (errno=%d), but both daemon inventories confirm absence; continuing restart",
			   stop_status, stop_errno);

	start_status = start_sshd_with_mode(sshd_mode, 1);
	if (start_status != 0)
		start_errno = errno > 0 ? errno : EIO;
	after_state = sshd_process_states_read(&scan_error, &dropbear_state,
					       &openssh_state);
	/*
	 * Recheck the selected backend after startup returns: the daemon can
	 * exit or the alternate implementation can appear between readiness
	 * confirmation and firewall reconciliation. An unknown final inventory
	 * is also a failed postcondition, not permission to leave a listener alone.
	 */
	{
		int final_postcondition_satisfied;

		final_postcondition_satisfied =
			after_state != PROCESS_PRESENCE_UNKNOWN &&
			sshd_restart_mode_postcondition(
				sshd_mode, dropbear_state, openssh_state);
		if (start_status == 0 && !final_postcondition_satisfied) {
			start_status = -1;
			if (after_state == PROCESS_PRESENCE_UNKNOWN) {
				start_errno = scan_error > 0 ? scan_error : EIO;
				logmessage(LOGNAME,
					   "SSH restart postcondition cannot be verified: final process inventory is unknown (scan_error=%d)",
					   start_errno);
			} else {
				start_errno = after_state == PROCESS_PRESENCE_ABSENT ? ESRCH : EBUSY;
				logmessage(LOGNAME,
					   "SSH restart postcondition failed: configured backend is not the only active daemon (mode=%d, dropbear=%d, openssh=%d)",
					   sshd_mode, dropbear_state, openssh_state);
			}
		}

		/*
		 * Do not merely report a failed final snapshot. A wrong, unexpected,
		 * or unobservable listener must receive the bounded identity-aware
		 * rollback and a fresh merged inventory. Keep the SSH lifecycle lock
		 * held and force firewall reconciliation after the cleanup attempt.
		 */
		if (sshd_restart_final_state_requires_stop(
			    start_status, final_postcondition_satisfied, after_state)) {
			errno = start_errno > 0 ? start_errno : EIO;
			start_status = sshd_start_failure_recover(
				start_status, "final postcondition", &after_state,
				&scan_error);
			firewall_refresh_needed = 1;
		}
	}

	firewall_refresh_needed = firewall_refresh_needed ||
		sshd_firewall_refresh_required(before_state, after_state);
	if (firewall_refresh_needed) {
		firewall_config_status = service_nvram_match_status(
			"sshd_wopen", "1", 0, &sshd_public_access);
		if (firewall_config_status == 0 && sshd_public_access)
			firewall_config_status = service_nvram_match_status(
				"fw_enable_x", "1", 0, &firewall_enabled);

		if (firewall_config_status != 0) {
			firewall_status = firewall_config_status;
			firewall_errno = firewall_config_status;
			logmessage(LOGNAME,
				   "cannot read SSH public-firewall configuration; reconciling listener fail-closed (status=%d)",
				   firewall_config_status);
		} else if (sshd_public_access && firewall_enabled) {
			errno = 0;
			firewall_status = restart_firewall();
			if (firewall_status != 0)
				firewall_errno = errno > 0 ? errno :
					(firewall_status > 0 ? firewall_status : EIO);
		}
	}

	/*
	 * A failed public-access refresh cannot leave a newly active listener
	 * exposed under an unverified ruleset. Stop and verify the postcondition.
	 */
	if (sshd_firewall_failure_requires_stop(firewall_status, after_state)) {
		errno = firewall_errno > 0 ? firewall_errno : EIO;
		firewall_status = sshd_start_failure_recover(
			firewall_status, "firewall refresh", &after_state, &scan_error);
	}
	/* Preserve the startup/postcondition error across firewall work. */
	if (start_status != 0) {
		errno = start_errno > 0 ? start_errno : EIO;
		return start_status;
	}
	if (after_state == PROCESS_PRESENCE_UNKNOWN) {
		int inventory_errno = scan_error > 0 ? scan_error : EIO;

		logmessage(LOGNAME, "SSH startup state is unknown (scan_error=%d)", scan_error);
		rc_service_lifecycle_restore_errno(inventory_errno);
		return -1;
	}
	if (firewall_status != 0)
		errno = firewall_errno > 0 ? firewall_errno : EIO;
	return firewall_status;
}

int
restart_sshd(void)
{
	int lock_fd, status;

	lock_fd = sshd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		logmessage(LOGNAME,
			   "SSH restart refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return -1;
	}
	status = restart_sshd_unlocked();
	return sshd_lifecycle_lock_finish(lock_fd, status, "restart");
}
#endif

#if defined(APP_SCUT) || defined(APP_MENTOHUST) || defined(APP_SHADOWSOCKS) || defined(APP_TTYD) || defined(APP_ZEROTIER) || defined(APP_ALDRIVER) || defined(APP_SMARTDNS) || defined(APP_DDNSTO) || defined(APP_VLMCSD) || defined(APP_IPERF3)
static int
services_eval_script_action_status(const char *service_name,
                                    const char *script_path,
                                    const char *action)
{
	int launch_status, launch_errno, failure_errno;

	/* eval() reports a child wait status, not an errno-style service result. */
	errno = 0;
	launch_status = eval(script_path, action);
	launch_errno = errno;
	if (launch_status == 0)
		return 0;

	failure_errno = rc_service_eval_failure_errno(
		launch_status, launch_errno);
	logmessage(LOGNAME,
		   "%s %s launcher failed (status=%d, errno=%d)",
		   service_name, action, launch_status, failure_errno);
	errno = failure_errno;
	return failure_errno;
}
#endif

#if defined(APP_SCUT)
int is_scutclient_run(void)
{
	return optional_daemon_presence("bin_scutclient", NULL);
}

int stop_scutclient(void)
{
	/* The script owns process checks and stop under its lifecycle lock. */
	return services_eval_script_action_status(
		"SCUT client", "/usr/bin/scutclient.sh", "stop");
}

static int
start_scutclient_with_mode(int enabled)
{
	if (!enabled)
		return 0;

	/* Do not preflight outside the script's serialized start transaction. */
	return services_eval_script_action_status(
		"SCUT client", "/usr/bin/scutclient.sh", "start");
}

int start_scutclient(void)
{
	int enabled = 0;
	int config_status;

	config_status = service_enabled_mode_status(
		"SCUT client", "scutclient_enable", &enabled);
	if (config_status != 0)
		return config_status;
	return start_scutclient_with_mode(enabled);
}

int restart_scutclient(void)
{
	int enabled = 0;
	int config_status;

	config_status = service_enabled_mode_status(
		"SCUT client", "scutclient_enable", &enabled);
	if (config_status != 0)
		return config_status;

	/* One script invocation keeps stop + start inside one lifecycle lock. */
	return services_eval_script_action_status(
		"SCUT client", "/usr/bin/scutclient.sh",
		enabled ? "restart" : "stop");
}
#endif


#if defined(APP_MENTOHUST)
int is_mentohust_run(void)
{
	return optional_daemon_presence("bin_mentohust", NULL);
}

int stop_mentohust(void)
{
	/* The script owns process checks and stop under its lifecycle lock. */
	return services_eval_script_action_status(
		"MentoHUST", "/usr/bin/mentohust.sh", "stop");
}

static int
start_mentohust_with_mode(int enabled)
{
	if (!enabled)
		return 0;

	/* Do not preflight outside the script's serialized start transaction. */
	return services_eval_script_action_status(
		"MentoHUST", "/usr/bin/mentohust.sh", "start");
}

int start_mentohust(void)
{
	int enabled = 0;
	int config_status;

	config_status = service_enabled_mode_status(
		"MentoHUST", "mentohust_enable", &enabled);
	if (config_status != 0)
		return config_status;
	return start_mentohust_with_mode(enabled);
}

int restart_mentohust(void)
{
	int enabled = 0;
	int config_status;

	config_status = service_enabled_mode_status(
		"MentoHUST", "mentohust_enable", &enabled);
	if (config_status != 0)
		return config_status;

	/* One script invocation keeps stop + start inside one lifecycle lock. */
	return services_eval_script_action_status(
		"MentoHUST", "/usr/bin/mentohust.sh",
		enabled ? "restart" : "stop");
}
#endif

#if defined(APP_TTYD)
int stop_ttyd(void)
{
	return services_eval_script_action_status(
		"ttyd", "/usr/bin/ttyd.sh", "stop");
}

static int
start_ttyd_with_mode(int ttyd_mode)
{
	int start_status;

	if (ttyd_mode != 1)
		return 0;

	start_status = services_protected_listener_start_status("ttyd");
	if (start_status != 0)
		return start_status;

	/*
	 * ttyd.sh owns the process probe, detached-child readiness wait and
	 * targeted rollback while holding the ttyd lifecycle lock.
	 */
	return services_eval_script_action_status(
		"ttyd", "/usr/bin/ttyd.sh", "start");
}

int start_ttyd(void)
{
	int ttyd_mode = 0;
	int config_status;

	config_status = service_enabled_mode_status(
		"ttyd", "ttyd_enable", &ttyd_mode);
	if (config_status != 0)
		return config_status;
	return start_ttyd_with_mode(ttyd_mode);
}

int restart_ttyd(void)
{
	int ttyd_mode = 0;
	int config_status;

	config_status = service_enabled_mode_status(
		"ttyd", "ttyd_enable", &ttyd_mode);
	if (config_status != 0) {
		logmessage(LOGNAME,
			   "ttyd restart aborted because configuration is unavailable (status=%d)",
			   config_status);
		rc_service_lifecycle_restore_errno(config_status);
		return config_status;
	}
	if (ttyd_mode == 1) {
		config_status = services_protected_listener_start_status("ttyd");
		if (config_status != 0)
			return config_status;
	}

	/* The script's restart action performs stop + start under one lock. */
	if (ttyd_mode != 1)
		return stop_ttyd();
	return services_eval_script_action_status(
		"ttyd", "/usr/bin/ttyd.sh", "restart");
}
#endif

#if defined(APP_SHADOWSOCKS)
static int
start_detached_ss_worker(const char *script_path, char *const argv[])
{
	int launch_status;
	int cleanup_status = 0;
	int result_status;
	int saved_errno;

	errno = 0;
	launch_status = rc_detached_exec_start_report_cleanup(
		argv, NULL, &cleanup_status);
	saved_errno = errno;
	result_status = rc_first_service_start_status(
		launch_status, cleanup_status);

	if (cleanup_status != 0)
		logmessage(LOGNAME,
			   "Shadowsocks worker %s rollback cleanup or SIGCHLD recovery incomplete (status=%d)",
			   script_path, cleanup_status);
	if (launch_status != 0)
		logmessage(LOGNAME,
			   "Shadowsocks worker %s could not be launched (status=%d)",
			   script_path, launch_status);

	if (result_status != 0) {
		if (saved_errno <= 0)
			saved_errno = result_status > 0 ? result_status : EIO;
		errno = saved_errno;
	} else {
		errno = saved_errno;
	}
	return result_status;
}

int stop_ss(void)
{
	return services_eval_script_action_status(
		"Shadowsocks", "/usr/bin/shadowsocks.sh", "stop");
}

int start_ss(void)
{
	int status = services_protected_listener_start_status("Shadowsocks");

	if (status != 0)
		return status;
	/* The shell launcher checks ss_enable and serializes the complete start. */
	return services_eval_script_action_status(
		"Shadowsocks", "/usr/bin/shadowsocks.sh", "start");
}

/* Firmware rollback's local-only success mapping lives in the locked launcher. */
int start_ss_for_firmware_restore(void)
{
	int status = services_protected_listener_start_status("Shadowsocks");

	if (status != 0)
		return status;
	return services_eval_script_action_status(
		"Shadowsocks", "/usr/bin/shadowsocks.sh",
		"start-for-firmware-restore");
}

int restart_ss(void)
{
	int status = services_protected_listener_start_status("Shadowsocks");

	if (status != 0)
		return status;
	/* One launcher owns selector read, stop and conditional start under one lock. */
	return services_eval_script_action_status(
		"Shadowsocks", "/usr/bin/shadowsocks.sh", "restart");
}

/*
 * The legacy tunnel UI and launcher were removed, but the NVRAM key and RC
 * lifecycle hooks remain for compatibility with old configurations.
 * A missing helper is harmless only after procfs confirms that no legacy
 * ss-tunnel daemon remains; lookup and inventory errors stay fail-closed.
 */
static int
ss_tunnel_script_status(int *available)
{
	if (available == NULL)
		return EINVAL;

	*available = 0;
	if (access("/usr/bin/ss-tunnel.sh", X_OK) == 0) {
		*available = 1;
		return 0;
	}
	if (errno == ENOENT) {
		/* A missing legacy helper is an expected inactive state, not an error. */
		errno = 0;
		return 0;
	}

	return errno > 0 ? errno : EIO;
}

int stop_ss_tunnel(void)
{
	int available = 0;
	int status = ss_tunnel_script_status(&available);

	if (status != 0) {
		logmessage(LOGNAME,
			   "Shadowsocks tunnel helper lookup failed (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}
	if (!available) {
		enum process_presence presence;
		int scan_error = 0;

		/*
		 * Older firmware could leave ss-tunnel running after its launcher
		 * was removed from the image. Never treat a missing helper as proof
		 * that the legacy process has already stopped.
		 */
		presence = optional_daemon_presence("ss-tunnel", &scan_error);
		status = ss_tunnel_missing_helper_stop_status(presence, scan_error);
		if (status != 0) {
			errno = status;
			logmessage(LOGNAME,
				   "Shadowsocks tunnel helper is missing and legacy daemon cannot be stopped safely (state=%d, errno=%d)",
				   presence, status);
			rc_service_lifecycle_restore_errno(status);
			return status;
		}
		logmessage(LOGNAME,
			   "Shadowsocks tunnel helper is not installed and no legacy daemon is running");
		return 0;
	}
	return services_eval_script_action_status(
		"Shadowsocks tunnel", "/usr/bin/ss-tunnel.sh", "stop");
}

static int
start_ss_tunnel_with_mode(int ss_tunnel_mode)
{
	int available = 0;
	int status;

	if (ss_tunnel_mode != 1)
		return 0;
	status = ss_tunnel_script_status(&available);
	if (status != 0) {
		logmessage(LOGNAME,
			   "Shadowsocks tunnel helper lookup failed (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}
	if (!available) {
		logmessage(LOGNAME,
			   "Shadowsocks tunnel helper is not installed; legacy tunnel is inactive");
		return 0;
	}
	return services_eval_script_action_status(
		"Shadowsocks tunnel", "/usr/bin/ss-tunnel.sh", "start");
}

int start_ss_tunnel(void)
{
	int ss_tunnel_mode = 0;
	int config_status;

	config_status = service_enabled_mode_status(
		"Shadowsocks tunnel", "ss-tunnel_enable", &ss_tunnel_mode);
	if (config_status != 0)
		return config_status;
	return start_ss_tunnel_with_mode(ss_tunnel_mode);
}

int restart_ss_tunnel(void)
{
	int ss_tunnel_mode = 0;
	int config_status, stop_status, stop_errno = 0, scan_error = 0;
	int failure_errno;
	enum process_presence process_state;

	config_status = service_enabled_mode_status(
		"Shadowsocks tunnel", "ss-tunnel_enable", &ss_tunnel_mode);
	if (config_status != 0) {
		logmessage(LOGNAME,
			   "Shadowsocks tunnel restart aborted because configuration is unavailable (status=%d)",
			   config_status);
		rc_service_lifecycle_restore_errno(config_status);
		return config_status;
	}

	errno = 0;
	stop_status = stop_ss_tunnel();
	if (stop_status != 0) {
		stop_errno = errno;
		process_state = optional_daemon_presence("ss-tunnel", &scan_error);
		if (!optional_daemon_restart_can_start(stop_status, process_state)) {
			failure_errno = optional_daemon_stop_failure_errno(
				stop_status, stop_errno, process_state, scan_error);
			errno = failure_errno;
			logmessage(LOGNAME,
				   "Shadowsocks tunnel restart aborted: previous daemon absence is unconfirmed (stop_status=%d, state=%d, scan_error=%d)",
				   stop_status, process_state, scan_error);
			rc_service_lifecycle_restore_errno(failure_errno);
			return stop_status;
		}
		logmessage(LOGNAME,
			   "Shadowsocks tunnel stop command reported status=%d, but complete process inventory confirms absence; continuing restart",
			   stop_status);
	}

	if (ss_tunnel_mode != 1) {
		if (stop_status != 0)
			errno = optional_daemon_stop_failure_errno(
				stop_status, stop_errno, PROCESS_PRESENCE_ABSENT, 0);
		return stop_status;
	}
	return start_ss_tunnel_with_mode(ss_tunnel_mode);
}

int update_chnroute(void)
{
	char *argv[] = { "/usr/bin/update_chnroute.sh", "force", NULL };

	return start_detached_ss_worker(argv[0], argv);
}

int update_gfwlist(void)
{
	char *argv[] = { "/usr/bin/update_gfwlist.sh", "force", NULL };

	return start_detached_ss_worker(argv[0], argv);
}

int update_dlink(void)
{
	char *argv[] = { "/usr/bin/update_dlink.sh", "start", NULL };

	return start_detached_ss_worker(argv[0], argv);
}

int reset_dlink(void)
{
	char *argv[] = { "/usr/bin/update_dlink.sh", "reset", NULL };

	return start_detached_ss_worker(argv[0], argv);
}
#endif

#if defined(APP_VLMCSD) || defined(APP_IPERF3)
static int
optional_daemon_start_launcher_status(const char *service_name, const char *script_path)
{
	int launch_status, launch_errno, failure_errno;

	/* eval() reports a child wait status, not an errno-style service result. */
	errno = 0;
	launch_status = eval(script_path, "start");
	launch_errno = errno;
	if (launch_status == 0)
		return 0;

	failure_errno = rc_service_eval_failure_errno(
		launch_status, launch_errno);
	logmessage(LOGNAME,
		   "%s launcher failed (status=%d, errno=%d)",
		   service_name, launch_status, failure_errno);
	errno = failure_errno;
	return failure_errno;
}
#endif

#if defined(APP_VLMCSD)
int is_vlmcsd_run(void)
{
	return optional_daemon_presence("vlmcsd", NULL);
}

int stop_vlmcsd(void)
{
	int command_status;

	errno = 0;
	command_status = eval("/usr/bin/vlmcsd.sh", "stop");
	return optional_daemon_stop_status("vlmcsd", "vlmcsd", command_status);
}

static int
start_vlmcsd_with_mode(int enabled)
{
	int start_status;

	if (enabled != 1)
		return 0;
	start_status = services_protected_listener_start_status("vlmcsd");
	if (start_status != 0)
		return start_status;
	start_status = optional_daemon_start_status("vlmcsd", "vlmcsd");
	if (start_status > 0)
		return 0;
	if (start_status < 0)
		return start_status;
	return optional_daemon_start_launcher_status(
		"vlmcsd", "/usr/bin/vlmcsd.sh");
}

int start_vlmcsd(void)
{
	int enabled = 0;
	int config_status;

	config_status = service_enabled_mode_status(
		"vlmcsd", "vlmcsd_enable", &enabled);
	if (config_status != 0)
		return config_status;
	return start_vlmcsd_with_mode(enabled);
}

int restart_vlmcsd(void)
{
	int enabled = 0;
	int config_status;

	config_status = service_enabled_mode_status(
		"vlmcsd", "vlmcsd_enable", &enabled);
	if (config_status != 0) {
		logmessage(LOGNAME,
			   "vlmcsd restart aborted because configuration is unavailable (status=%d)",
			   config_status);
		rc_service_lifecycle_restore_errno(config_status);
		return config_status;
	}

	if (enabled != 1)
		return stop_vlmcsd();

	config_status = services_protected_listener_start_status("vlmcsd");
	if (config_status != 0)
		return config_status;

	/* The launcher keeps stop, absence recovery and replacement start under one lock. */
	return services_eval_script_action_status(
		"vlmcsd", "/usr/bin/vlmcsd.sh", "restart");
}
#endif

#if defined(APP_IPERF3)
int is_iperf3_run(void)
{
	return optional_daemon_presence("iperf3", NULL);
}

int stop_iperf3(void)
{
	int command_status;

	errno = 0;
	command_status = eval("/usr/bin/iperf3.sh", "stop");
	return optional_daemon_stop_status("iperf3", "iperf3", command_status);
}

static int
start_iperf3_with_mode(int enabled)
{
	int start_status;

	if (enabled != 1)
		return 0;
	start_status = services_protected_listener_start_status("iperf3");
	if (start_status != 0)
		return start_status;
	start_status = optional_daemon_start_status("iperf3", "iperf3");
	if (start_status > 0)
		return 0;
	if (start_status < 0)
		return start_status;
	return optional_daemon_start_launcher_status(
		"iperf3", "/usr/bin/iperf3.sh");
}

int start_iperf3(void)
{
	int enabled = 0;
	int config_status;

	config_status = service_enabled_mode_status(
		"iperf3", "iperf3_enable", &enabled);
	if (config_status != 0)
		return config_status;
	return start_iperf3_with_mode(enabled);
}

int restart_iperf3(void)
{
	int enabled = 0;
	int config_status;

	config_status = service_enabled_mode_status(
		"iperf3", "iperf3_enable", &enabled);
	if (config_status != 0) {
		logmessage(LOGNAME,
			   "iperf3 restart aborted because configuration is unavailable (status=%d)",
			   config_status);
		rc_service_lifecycle_restore_errno(config_status);
		return config_status;
	}

	if (enabled != 1)
		return stop_iperf3();

	config_status = services_protected_listener_start_status("iperf3");
	if (config_status != 0)
		return config_status;

	/* Keep identity-safe stop and replacement startup under the script's one lock. */
	return services_eval_script_action_status(
		"iperf3", "/usr/bin/iperf3.sh", "restart");
}
#endif
#if defined(APP_DNSFORWARDER)
static int
dns_forwarder_run_action(const char *action)
{
	int launch_status, launch_errno, failure_errno;

	/* eval() reports a child wait status, not an errno-style service result. */
	errno = 0;
	launch_status = eval("/usr/bin/dns-forwarder.sh", action);
	launch_errno = errno;
	if (launch_status == 0)
		return 0;

	failure_errno = rc_service_eval_failure_errno(
		launch_status, launch_errno);
	logmessage(LOGNAME,
		   "DNS Forwarder %s launcher failed (status=%d, errno=%d)",
		   action, launch_status, failure_errno);
	errno = failure_errno;
	return failure_errno;
}

int stop_dnsforwarder(void){
	return dns_forwarder_run_action("stop");
}

int start_dnsforwarder(void){
	int status = services_protected_listener_start_status("DNS Forwarder");

	if (status != 0)
		return status;
	return dns_forwarder_run_action("start");
}

int restart_dnsforwarder(void){
	int status = services_protected_listener_start_status("DNS Forwarder");

	if (status != 0)
		return status;
	/* Stop + conditional start run as one serialized launcher transaction. */
	return dns_forwarder_run_action("restart");
}
#endif

#if defined(APP_ADGUARDHOME)
static int
adguardhome_run_action(const char *action)
{
	int launch_status, launch_errno, failure_errno;

	/* eval() reports a child wait status, not an errno-style service result. */
	errno = 0;
	launch_status = eval("/usr/bin/adguardhome.sh", action);
	launch_errno = errno;
	if (launch_status == 0)
		return 0;

	failure_errno = rc_service_eval_failure_errno(
		launch_status, launch_errno);
	logmessage(LOGNAME,
		   "AdGuardHome %s launcher failed (status=%d, errno=%d)",
		   action, launch_status, failure_errno);
	errno = failure_errno;
	return failure_errno;
}

int stop_adguardhome(void){
	return adguardhome_run_action("stop");
}

int
start_adguardhome(void)
{
	int adg_mode = 0;
	int config_status = service_enabled_mode_status(
		"AdGuardHome", "adg_enable", &adg_mode);

	if (config_status != 0)
		return config_status;
	if (adg_mode != 1)
		return 0;

	config_status = services_protected_listener_start_status("AdGuardHome");
	if (config_status != 0)
		return config_status;
	return adguardhome_run_action("start");
}

int restart_adguardhome(void){
	int adg_mode = 0;
	int config_status = service_enabled_mode_status(
		"AdGuardHome", "adg_enable", &adg_mode);

	if (config_status != 0)
		return config_status;
	if (adg_mode == 1) {
		config_status = services_protected_listener_start_status("AdGuardHome");
		if (config_status != 0)
			return config_status;
	}
	/* Keep stop + conditional start inside one launcher lifecycle lock. */
	return adguardhome_run_action("restart");
}

#endif

#if defined(APP_ZEROTIER)
int stop_zerotier(void)
{
	/* zerotier.sh owns the operation-wide lock and process transition. */
	return services_eval_script_action_status(
		"ZeroTier", "/usr/bin/zerotier.sh", "stop");
}

int start_zerotier(void)
{
	int zerotier_enabled = 0;
	int config_status = service_nvram_match_status(
		"zerotier_enable", "1", 0, &zerotier_enabled);

	if (config_status != 0)
		return config_status;
	if (!zerotier_enabled)
		return 0;
	return services_eval_script_action_status(
		"ZeroTier", "/usr/bin/zerotier.sh", "start");
}

int restart_zerotier(void)
{
	/* Keep selector preflight, stop and restart under zerotier.sh's one lock. */
	return services_eval_script_action_status(
		"ZeroTier", "/usr/bin/zerotier.sh", "restart");
}
#endif

#if defined(APP_DDNSTO)
int stop_ddnsto(void){
	return services_eval_script_action_status(
		"DDNS.to", "/usr/bin/ddnsto.sh", "stop");
}

int start_ddnsto(void){
	int ddnsto_enable;
	int config_status = service_enabled_mode_status(
		"DDNS.to", "ddnsto_enable", &ddnsto_enable);

	if (config_status != 0)
		return config_status;
	if (ddnsto_enable != 1)
		return 0;
	return services_eval_script_action_status(
		"DDNS.to", "/usr/bin/ddnsto.sh", "start");
}

int restart_ddnsto(void){
	/* Keep stop + conditional start inside one DDNSTO lifecycle lock. */
	return services_eval_script_action_status(
		"DDNS.to", "/usr/bin/ddnsto.sh", "restart");
}
#endif

#if defined(APP_SQM)
static int
sqm_run_action(const char *action)
{
	int launch_status, launch_errno, failure_errno;

	/* eval() returns a child wait status, not an errno-style service status. */
	errno = 0;
	launch_status = eval("/usr/lib/sqm/run.sh", action);
	launch_errno = errno;
	if (launch_status == 0)
		return 0;

	failure_errno = rc_service_eval_failure_errno(
		launch_status, launch_errno);
	logmessage(LOGNAME,
		   "SQM %s launcher failed (status=%d, errno=%d)",
		   action, launch_status, failure_errno);
	errno = failure_errno;
	return failure_errno;
}

int stop_sqm(void){
	return sqm_run_action("stop");
}

int start_sqm(void){
	int sqm_mode;
	int config_status = service_enabled_mode_status(
		"SQM", "sqm_enable", &sqm_mode);

	if (config_status != 0)
		return config_status;
	if (sqm_mode != 1)
		return 0;
	return sqm_run_action("start");
}

int restart_sqm(void){
	int sqm_mode;
	int config_status = service_enabled_mode_status(
		"SQM", "sqm_enable", &sqm_mode);

	/* A failed selector read must not tear down the last known-good shaper. */
	if (config_status != 0)
		return config_status;
	if (sqm_mode != 1)
		return stop_sqm();

	/* One launcher lock covers teardown and reapplication of every interface. */
	return sqm_run_action("restart");
}
#endif

#if defined(APP_ALDRIVER)
int stop_aldriver(void)
{
	return services_eval_script_action_status(
		"AliyunDrive WebDAV", "/usr/bin/aliyundrive-webdav.sh", "stop");
}

int start_aldriver(void)
{
	int aldriver_enable;
	int config_status = service_enabled_mode_status(
		"AliyunDrive WebDAV", "aliyundrive_enable", &aldriver_enable);

	if (config_status != 0)
		return config_status;
	if (aldriver_enable != 1)
		return 0;
	config_status = services_protected_listener_start_status("AliyunDrive WebDAV");
	if (config_status != 0)
		return config_status;

	return services_eval_script_action_status(
		"AliyunDrive WebDAV", "/usr/bin/aliyundrive-webdav.sh", "start");
}

int restart_aldriver(void)
{
	int enabled = 0;
	int config_status = service_enabled_mode_status(
		"AliyunDrive WebDAV", "aliyundrive_enable", &enabled);

	/* Preserve the running daemon when the selector backend is unreadable. */
	if (config_status != 0)
		return config_status;
	if (enabled == 1) {
		config_status = services_protected_listener_start_status("AliyunDrive WebDAV");
		if (config_status != 0)
			return config_status;
	}

	/* The launcher rechecks and reuses the selector under its lifecycle lock. */
	return services_eval_script_action_status(
		"AliyunDrive WebDAV", "/usr/bin/aliyundrive-webdav.sh", "restart");
}
#endif

#if defined(APP_WIREGUARD)
static int
wireguard_run_action(const char *action)
{
	int launch_status, launch_errno, failure_errno;

	/* eval() reports a child wait status, not an errno-style service result. */
	errno = 0;
	launch_status = eval("/usr/bin/wireguard.sh", action);
	launch_errno = errno;
	if (launch_status == 0)
		return 0;

	failure_errno = rc_service_eval_failure_errno(
		launch_status, launch_errno);
	logmessage(LOGNAME,
		   "WireGuard %s launcher failed (status=%d, errno=%d)",
		   action, launch_status, failure_errno);
	errno = failure_errno;
	return failure_errno;
}

int stop_wireguard(void){
	return wireguard_run_action("stop");
}

static int
wireguard_start_authorization_status(void)
{
	int status = services_remote_listener_start_status("WireGuard");

	if (status != 0) {
		int stop_status = stop_wireguard();

		if (stop_status != 0)
			logmessage(LOGNAME,
				   "WireGuard stop after remote authorization rejection failed (status=%d)",
				   stop_status);
		errno = status;
	}
	return status;
}

int start_wireguard(void){
	int wireguard_enable;
	int config_status = service_enabled_mode_status(
		"WireGuard", "wireguard_enable", &wireguard_enable);

	if (config_status != 0)
		return config_status;
	if (wireguard_enable != 1)
		return 0;
	config_status = wireguard_start_authorization_status();
	if (config_status != 0)
		return config_status;
	return wireguard_run_action("start");
}

int restart_wireguard(void){
	int wireguard_enable;
	int config_status = service_enabled_mode_status(
		"WireGuard", "wireguard_enable", &wireguard_enable);

	/* Never tear down a healthy tunnel when the enable selector is UNKNOWN. */
	if (config_status != 0)
		return config_status;
	if (wireguard_enable != 1)
		return stop_wireguard();
	config_status = wireguard_start_authorization_status();
	if (config_status != 0)
		return config_status;

	/* One launcher lock covers both teardown and startup as a single action. */
	return wireguard_run_action("restart");
}
#endif

#if defined(APP_ADBYBY)
static int
adbyby_run_action(const char *action)
{
	int launch_status, launch_errno, failure_errno;

	/* eval() reports a child wait status, not an errno-style service result. */
	errno = 0;
	launch_status = eval("/usr/bin/adbyby.sh", action);
	launch_errno = errno;
	if (launch_status == 0)
		return 0;

	failure_errno = rc_service_eval_failure_errno(
		launch_status, launch_errno);
	logmessage(LOGNAME,
		   "Adbyby %s launcher failed (status=%d, errno=%d)",
		   action, launch_status, failure_errno);
	errno = failure_errno;
	return failure_errno;
}

int stop_adbyby(void)
{
	return adbyby_run_action("stop");
}

/*
 * Adbyby's transparent proxy accepts redirected LAN traffic on TCP/8118.
 * Treat its launcher as a protected listener just like the other wildcard
 * services; when authorization is revoked, stop any existing instance before
 * returning the denial so a failed firewall rebuild cannot leave it exposed.
 */
static int
adbyby_start_authorization_status(void)
{
	int status = services_protected_listener_start_status("Adbyby");
	int status_errno, stop_status;

	if (status == 0)
		return 0;

	status_errno = errno > 0 ? errno : status;
	errno = 0;
	stop_status = stop_adbyby();
	if (stop_status != 0)
		return stop_status;
	errno = status_errno;
	return status;
}

int
start_adbyby(void)
{
	int adbyby_mode;
	int config_status = service_enabled_mode_status(
		"Adbyby", "adbyby_enable", &adbyby_mode);

	if (config_status != 0)
		return config_status;
	if (adbyby_mode != 1)
		return 0;

	config_status = adbyby_start_authorization_status();
	if (config_status != 0)
		return config_status;

	return adbyby_run_action("start");
}

int
restart_adbyby(void)
{
	/* One launcher owns stop/start atomically with cron and manual actions. */
	int status = adbyby_start_authorization_status();

	if (status != 0)
		return status;
	return adbyby_run_action("restart");
}

int
update_adb(void)
{
	/* updateadb stops and relaunches the daemon, so it needs the same gate. */
	int status = adbyby_start_authorization_status();

	if (status != 0)
		return status;
	return adbyby_run_action("updateadb");
}
#endif

#if defined(APP_SMARTDNS)
int stop_smartdns(void){
	return services_eval_script_action_status(
		"SmartDNS", "/usr/bin/smartdns.sh", "stop");
}

int start_smartdns(void){
	int smartdns_mode;
	int listener_status;
	int config_status = service_enabled_mode_status(
		"SmartDNS", "sdns_enable", &smartdns_mode);

	if (config_status != 0)
		return config_status;
	if (smartdns_mode != 1)
		return 0;

	listener_status = services_protected_listener_start_status("SmartDNS");
	if (listener_status != 0)
		return listener_status;

	return services_eval_script_action_status(
		"SmartDNS", "/usr/bin/smartdns.sh", "start");
}

int restart_smartdns(void){
	int smartdns_mode;
	int listener_status;
	int config_status = service_enabled_mode_status(
		"SmartDNS", "sdns_enable", &smartdns_mode);

	if (config_status != 0)
		return config_status;
	if (smartdns_mode == 1) {
		listener_status = services_protected_listener_start_status("SmartDNS");
		if (listener_status != 0)
			return listener_status;
	}

	/* The shell lifecycle lock must cover the complete restart transaction. */
	return services_eval_script_action_status(
		"SmartDNS", "/usr/bin/smartdns.sh", "restart");
}
#endif

#if defined(APP_ALIDDNS)
static int
aliddns_run_action(const char *action)
{
	int launch_status, launch_errno, failure_errno;

	/* eval() reports a child wait status, not an errno-style service result. */
	errno = 0;
	launch_status = eval("/usr/bin/aliddns.sh", action);
	launch_errno = errno;
	if (launch_status == 0)
		return 0;

	failure_errno = rc_service_eval_failure_errno(
		launch_status, launch_errno);
	logmessage(LOGNAME,
		   "AliDDNS %s launcher failed (status=%d, errno=%d)",
		   action, launch_status, failure_errno);
	errno = failure_errno;
	return failure_errno;
}

int stop_aliddns(void){
	return aliddns_run_action("stop");
}

int start_aliddns(void){
	int aliddns_mode;
	int config_status = service_enabled_mode_status(
		"AliDDNS", "aliddns_enable", &aliddns_mode);

	if (config_status != 0)
		return config_status;
	if (aliddns_mode != 1)
		return 0;
	return aliddns_run_action("start");
}

int restart_aliddns(void){
	return aliddns_run_action("restart");
}
#endif

#if defined(APP_FRP)
static int
services_stop_frps(void)
{
	int status, operation_errno, failure_errno;

	errno = 0;
	status = eval("/usr/bin/frp.sh", "stop-server");
	operation_errno = errno;
	if (status != 0) {
		failure_errno = rc_service_stop_failure_errno(status, operation_errno);
		errno = failure_errno;
		logmessage(LOGNAME,
			   "FRPS containment stop failed (status=%d, errno=%d)",
			   status, failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
	}
	return status;
}

static int
services_frps_start_authorization_status(void)
{
	int frps_enabled = 0;
	int status, stop_status, stop_errno;

	status = service_enabled_mode_status("FRP server", "frps_enable",
					     &frps_enabled);
	if (status == 0 && !frps_enabled)
		return 0;
	if (status == 0)
		status = services_protected_listener_start_status("FRPS");
	if (status == 0)
		return 0;

	/* A failed selector read or revoked firewall authorization must not leave
	 * a previously running wildcard-bound FRPS reachable. */
	stop_status = services_stop_frps();
	stop_errno = errno;
	if (stop_status != 0) {
		errno = stop_errno;
		logmessage(LOGNAME,
			   "FRPS authorization failure could not be fully contained (status=%d, errno=%d)",
			   stop_status, stop_errno);
		rc_service_lifecycle_restore_errno(stop_errno);
	}
	errno = status;
	return status;
}

int stop_frp(void){
	int status, operation_errno, failure_errno;

	errno = 0;
	status = eval("/usr/bin/frp.sh","stop");
	operation_errno = errno;
	if (status != 0) {
		failure_errno = rc_service_stop_failure_errno(status, operation_errno);
		errno = failure_errno;
		logmessage(LOGNAME, "FRP stop failed (status=%d, errno=%d)",
			   status, failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
	}
	return status;
}

int start_frp(void){
	int status, failure_errno;
	int launch_attempted = 0;

	errno = 0;
	status = services_frps_start_authorization_status();
	if (status == 0) {
		errno = 0;
		status = eval("/usr/bin/frp.sh","start");
		launch_attempted = 1;
	}
	if (status != 0) {
		failure_errno = launch_attempted ?
			rc_service_eval_failure_errno(status, errno) :
			rc_service_start_failure_errno(status, errno);
		errno = failure_errno;
		logmessage(LOGNAME, "FRP start failed (status=%d, errno=%d)",
			   status, failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return failure_errno;
	}
	return 0;
}

int restart_frp(void){
	int status, failure_errno;
	int launch_attempted = 0;

	errno = 0;
	status = services_frps_start_authorization_status();
	if (status == 0) {
		errno = 0;
		status = eval("/usr/bin/frp.sh","restart");
		launch_attempted = 1;
	}
	if (status != 0) {
		failure_errno = launch_attempted ?
			rc_service_eval_failure_errno(status, errno) :
			rc_service_start_failure_errno(status, errno);
		errno = failure_errno;
		logmessage(LOGNAME, "FRP restart failed (status=%d, errno=%d)",
			   status, failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return failure_errno;
	}
	return 0;
}
#endif

static int
httpd_nvram_set_int_status(const char *param_name, int value, int temporary)
{
	int api_result, saved_errno;

	if (!param_name || !param_name[0] ||
	    (temporary != 0 && temporary != 1))
		return EINVAL;

	errno = 0;
	if (temporary)
		api_result = nvram_set_int_temp(param_name, value);
	else
		api_result = nvram_set_int(param_name, value);
	saved_errno = errno;
	return httpd_nvram_write_status(api_result, saved_errno);
}

static int
httpd_nvram_read_int_status(const char *param_name, int missing_value, int *value)
{
	char *text = NULL;
	int api_result, saved_errno;

	if (!param_name || !param_name[0] || !value)
		return EINVAL;

	errno = 0;
	api_result = nvram_get_checked(param_name, &text);
	saved_errno = errno;
	return rc_wan_nvram_read_int_status(
		api_result, saved_errno, text, missing_value, value);
}

static int
httpd_nvram_read_int_adapter(void *context, const char *param_name,
			    int missing_value, int *value)
{
	(void)context;
	return httpd_nvram_read_int_status(param_name, missing_value, value);
}



static int
httpd_started_state_publish_status(int started)
{
	return httpd_nvram_set_int_status("httpd_started", started, 1);
}


static enum process_presence
httpd_process_presence(int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence presence;

	presence = process_inventory_scan("httpd", &snapshot);
	if (scan_error)
		*scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	return presence;
}

static int
httpd_start_rollback_stop(void *context)
{
	(void)context;
	return stop_httpd_locked();
}

static enum process_presence
httpd_start_rollback_scan(void *context, int *scan_error)
{
	(void)context;
	return httpd_process_presence(scan_error);
}

static int
httpd_start_rollback_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static int
httpd_start_failure_recover(int failure_status, const char *phase)
{
	int failure_errno = errno > 0 ? errno : EIO;
	int rollback_status;
	int rollback_scan_error = 0;
	int state_status;
	int stop_status = 0;
	enum process_presence rollback_presence = PROCESS_PRESENCE_UNKNOWN;

	/*
	 * A detached listener can appear after an initial failed scan, including
	 * after firewall refresh fails. Keep the HTTPD lifecycle lock held through
	 * the bounded stop/scan grace. If cleanup cannot prove absence, retain the
	 * published possibly-running state and preserve the primary failure.
	 */
	if (failure_status == 0)
		failure_status = -1;
	rollback_status = detached_daemon_start_rollback_with_grace_ops(
		failure_status, failure_errno, httpd_start_rollback_stop,
		httpd_start_rollback_scan, httpd_start_rollback_wait, NULL,
		PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS, 3U, &stop_status,
		&rollback_presence, &rollback_scan_error);
	if (httpd_failed_start_preserve_running_state(rollback_presence)) {
		state_status = httpd_started_state_publish_status(1);
		if (state_status != 0)
			logmessage(LOGNAME,
				   "cannot publish HTTPD possibly-running state after %s failure (status=%d)",
				   phase, state_status);
		logmessage(LOGNAME,
			   "HTTPD may remain active after %s failure (stop_status=%d, state=%d, scan_error=%d)",
			   phase, stop_status, rollback_presence,
			   rollback_scan_error);
	} else if (httpd_failed_start_publish_stopped_state(rollback_presence)) {
		state_status = httpd_started_state_publish_status(0);
		if (state_status != 0)
			logmessage(LOGNAME,
				   "cannot publish HTTPD stopped state after %s failure (status=%d)",
				   phase, state_status);
		if (stop_status != 0)
			logmessage(LOGNAME,
				   "HTTPD listener is absent after %s failure but rollback reported status=%d",
				   phase, stop_status);
	}

	errno = failure_errno;
	return rollback_status;
}

static int
start_httpd_locked(int restart_fw)
{
	struct httpd_start_config start_config;
	int http_proto, argv_index, http_port, restart_fw_need, firewall_enabled = 0;
	int launch_status, launch_errno, attempt, status, scan_error, firewall_status = 0;
	int firewall_errno = 0;
	enum process_presence presence;
	char http_port_s[8];
#if defined (SUPPORT_HTTPS)
	char https_port_s[8];
#endif
	char *httpd_argv[] = {
		"/usr/sbin/httpd",
		NULL, NULL,
		NULL, NULL,
		NULL,
	};

	argv_index = 1;
	http_port = 0;
	restart_fw_need = 0;

	status = services_protected_listener_start_status("HTTPD");
	if (status != 0)
		return status;

	/*
	 * Configuration normalization and stale-state publication are writes.
	 * First require an authoritative process scan: RUNNING is a duplicate,
	 * UNKNOWN is an error, and only ABSENT permits the startup transaction.
	 */
	presence = httpd_process_presence(&scan_error);
	if (!httpd_start_can_launch(presence)) {
		status = httpd_start_precondition_status(presence);
		if (presence == PROCESS_PRESENCE_RUNNING) {
			status = httpd_started_state_publish_status(1);
			if (status != 0) {
				logmessage(LOGNAME,
					   "cannot publish HTTPD running state (status=%d)",
					   status);
				return status;
			}
			logmessage(LOGNAME, "HTTPD is already running; refusing duplicate launch");
		} else {
			logmessage(LOGNAME,
				   "cannot verify HTTPD process state; refusing startup (scan_error=%d)",
				   scan_error ? scan_error : EIO);
		}
		return status;
	}

#if defined (SUPPORT_HTTPS)
	status = httpd_start_config_read(httpd_nvram_read_int_adapter, NULL,
					 1, &start_config);
#else
	status = httpd_start_config_read(httpd_nvram_read_int_adapter, NULL,
					 0, &start_config);
#endif
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read HTTPD startup settings; refusing listener launch (status=%d)",
			   status);
		return status;
	}
	http_proto = start_config.http_proto;
	http_port = start_config.http_port;
	restart_fw_need = httpd_start_config_firewall_required(&start_config);
	if (restart_fw && restart_fw_need) {
		status = service_nvram_match_status("fw_enable_x", "1", 0,
						 &firewall_enabled);
		if (status != 0) {
			logmessage(LOGNAME,
				   "cannot read firewall enable state; refusing HTTPD listener launch (status=%d)",
				   status);
			return status;
		}
	}

	if (http_proto == 0 || http_proto == 2) {

		if (http_port < 80 || http_port > 65535) {
			http_port = 80;
			status = httpd_nvram_set_int_status("http_lanport", http_port, 0);
			if (status != 0) {
				logmessage(LOGNAME,
					   "cannot persist normalized HTTP port (status=%d)",
					   status);
				return status;
			}
		}

		sprintf(http_port_s, "%d", http_port);

		httpd_argv[argv_index++] = "-p";
		httpd_argv[argv_index++] = http_port_s;

	}

#if defined (SUPPORT_HTTPS)
	if (http_proto == 1 || http_proto == 2) {
		int https_port;

		status = httpd_https_listener_port_normalize(
			http_proto, http_port, start_config.https_port, &https_port);
		if (status != 0)
			return status;
		if (https_port != start_config.https_port) {
			status = httpd_nvram_set_int_status("https_lport", https_port, 0);
			if (status != 0) {
				logmessage(LOGNAME,
					   "cannot persist normalized HTTPS port (status=%d)",
					   status);
				return status;
			}
		}

		sprintf(https_port_s, "%d", https_port);

		httpd_argv[argv_index++] = "-s";
		httpd_argv[argv_index++] = https_port_s;

	}
#endif

	/* Clear stale state only after the earlier complete scan confirmed ABSENT. */
	status = httpd_started_state_publish_status(0);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot clear stale HTTPD state before launch (status=%d)",
			   status);
		return status;
	}

	errno = 0;
	launch_status = _eval(httpd_argv, NULL, 0, NULL);
	if (launch_status != 0) {
		launch_errno = rc_service_eval_failure_errno(launch_status, errno);
		errno = launch_errno;
		logmessage(LOGNAME,
			   "HTTPD launcher failed (status=%d, errno=%d)",
			   launch_status, launch_errno);
		rc_service_lifecycle_restore_errno(launch_errno);
		return httpd_start_failure_recover(launch_errno, "launcher");
	}

	/*
	 * HTTPD can daemonize after _eval()'s launcher exits. Publish service
	 * state and open firewall ports only after the child remains observable.
	 */
	status = service_start_probe_wait("HTTPD", HTTPD_START_INITIAL_WAIT_SECONDS);
	if (status != 0)
		return httpd_start_failure_recover(status, "initial startup");
	status = -1;
	for (attempt = 0; attempt < HTTPD_START_PROBE_ATTEMPTS; attempt++) {
		presence = httpd_process_presence(&scan_error);
		status = httpd_start_postcondition(launch_status, presence);
		if (presence == PROCESS_PRESENCE_RUNNING)
			break;
		if (httpd_start_postcondition_requires_recovery(presence)) {
			logmessage(LOGNAME,
				   "cannot verify HTTPD startup postcondition; attempting listener rollback (scan_error=%d)",
				   scan_error ? scan_error : EIO);
			errno = scan_error > 0 ? scan_error : EIO;
			return httpd_start_failure_recover(status, "postcondition");
		}

		if (attempt + 1 < HTTPD_START_PROBE_ATTEMPTS) {
			status = service_start_probe_wait("HTTPD", HTTPD_START_RETRY_WAIT_SECONDS);
			if (status != 0)
				return httpd_start_failure_recover(status, "retry");
		}
	}

	if (status != 0) {
		logmessage(LOGNAME, "HTTPD daemon did not remain running after launch");
		errno = status > 0 ? status : EIO;
		return httpd_start_failure_recover(status, "readiness timeout");
	}

	status = httpd_started_state_publish_status(1);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot publish HTTPD running state; attempting listener rollback (publish_status=%d)",
			   status);
		errno = status;
		return httpd_start_failure_recover(status, "running-state publication");
	}

	if (httpd_firewall_refresh_required(restart_fw, restart_fw_need, firewall_enabled)) {
		errno = 0;
		firewall_status = restart_firewall();
		if (firewall_status != 0) {
			firewall_errno = errno > 0 ? errno :
				(firewall_status > 0 ? firewall_status : EIO);
			if (httpd_firewall_failure_requires_stop(firewall_status, presence)) {
				errno = firewall_errno;
				firewall_status = httpd_start_failure_recover(
					firewall_status, "firewall refresh");
			}
			errno = firewall_errno;
			return firewall_status;
		}
	}

	return 0;
}

static int
httpd_lifecycle_lock_acquire_status(const char *operation, int *lock_fd)
{
	*lock_fd = httpd_lifecycle_lock_acquire();
	if (*lock_fd >= 0)
		return 0;
	{
		int lock_error = errno > 0 ? errno : EIO;

		logmessage(LOGNAME, "cannot acquire HTTPD %s lifecycle lock (errno=%d)", operation, lock_error);
		return httpd_lifecycle_lock_failure_restore_errno(lock_error);
	}
}
static int
httpd_lifecycle_lock_finish(int lock_fd, int operation_status, const char *operation)
{
	int operation_errno = httpd_lifecycle_operation_errno(
		operation_status, errno);

	if (httpd_lifecycle_lock_release(lock_fd) != 0) {
		int release_error = errno ? errno : EIO;
		logmessage(LOGNAME, "HTTPD %s lifecycle lock release failed (errno=%d)", operation, release_error);
		if (operation_status == 0) {
			operation_status = release_error;
			operation_errno = release_error;
		}
	}
	if (operation_status != 0)
		errno = operation_errno;
	return operation_status;
}
int
start_httpd(int restart_fw)
{
	int lock_fd, lock_status, status;
	lock_status = httpd_lifecycle_lock_acquire_status("start", &lock_fd);
	if (lock_status != 0)
		return lock_status;
	status = start_httpd_locked(restart_fw);
	return httpd_lifecycle_lock_finish(lock_fd, status, "start");
}
int
stop_httpd(void)
{
	int lock_fd, lock_status, status;
	lock_status = httpd_lifecycle_lock_acquire_status("stop", &lock_fd);
	if (lock_status != 0)
		return lock_status;
	status = stop_httpd_locked();
	return httpd_lifecycle_lock_finish(lock_fd, status, "stop");
}
static int
stop_httpd_locked(void)
{
	char* svcs[] = { "httpd", NULL };
	int stop_status, stop_errno;
	int publish_status;

	errno = 0;
	stop_status = kill_services(svcs, 3, 1);
	stop_errno = httpd_lifecycle_operation_errno(stop_status, errno);
	if (!httpd_stop_policy_publish_stopped(stop_status)) {
		logmessage(LOGNAME, "HTTPD did not stop cleanly; retaining service state (status=%d)",
			   stop_status);
		errno = stop_errno;
		return stop_status;
	}

	publish_status = httpd_started_state_publish_status(0);
	if (publish_status != 0) {
		logmessage(LOGNAME,
			   "HTTPD stopped but failed to publish stopped state (status=%d)",
			   publish_status);
		return publish_status;
	}
	return 0;
}

int
restart_httpd(void)
{
	int lock_fd, lock_status, stop_status, stop_errno;
	int scan_error = 0;
	int start_errno;
	int status;
	enum process_presence stopped_state;

	lock_status = httpd_lifecycle_lock_acquire_status("restart", &lock_fd);
	if (lock_status != 0)
		return lock_status;
	errno = 0;
	stop_status = stop_httpd_locked();
	stop_errno = errno;

	/* A completed stop inventory is authoritative after bounded cleanup. */
	stopped_state = httpd_process_presence(&scan_error);
	if (!httpd_restart_can_start(stop_status, stopped_state)) {
		if (stop_status != 0) {
			start_errno = stop_errno > 0 ? stop_errno : EIO;
			status = stop_status;
		} else {
			start_errno = stopped_state == PROCESS_PRESENCE_UNKNOWN ?
				(scan_error > 0 ? scan_error : EIO) : EBUSY;
			status = httpd_start_precondition_status(stopped_state);
		}
		errno = start_errno;
		logmessage(LOGNAME,
			   "refusing HTTPD restart: previous daemon absence is unconfirmed (stop_status=%d, state=%d, scan_error=%d)",
			   stop_status, stopped_state, scan_error);
	} else {
		if (stop_status != 0)
			logmessage(LOGNAME,
				   "HTTPD stop command reported status=%d (errno=%d), but process inventory confirms absence; continuing restart",
				   stop_status, stop_errno);
		status = start_httpd_locked(1);
	}
	return httpd_lifecycle_lock_finish(lock_fd, status, "restart");
}

static int
stop_rstats_unlocked(void)
{
	const char *pidfiles[] = { RSTATS_PID_FILE, NULL };
	struct process_snapshot snapshot;
	enum process_presence process_state;
	int command_status, command_errno;
	int scan_error, result, failure_errno;

	/*
	 * The PID file authorizes stopping one process generation. A stale
	 * PID file can name an absent generation while a replacement rstats
	 * process is already alive. RStats is a singleton, so report success
	 * only after a complete process-name scan confirms global absence.
	 */
	errno = 0;
	command_status = kill_services_with_pidfiles(
		NULL, pidfiles, "rstats", 0, 3, 1);
	command_errno = errno;
	process_state = process_inventory_scan("rstats", &snapshot);
	scan_error = snapshot.error;
	process_snapshot_release(&snapshot);

	result = optional_daemon_stop_complete(command_status, process_state);
	if (result != 0) {
		failure_errno = optional_daemon_stop_failure_errno(
			command_status, command_errno, process_state, scan_error);
		errno = failure_errno;
		logmessage(LOGNAME,
			   "rstats stop did not confirm process absence (presence=%d errno=%d)",
			   process_state, failure_errno);
		errno = failure_errno;
		return result;
	}

	errno = 0;
	return 0;
}

static int
start_rstats_enabled_unlocked(void)
{
	int start_status, attempt, start_errno, already_running;
	enum process_presence process_state;
	struct process_identity identity;

	start_status = optional_daemon_start_status("rstats", "rstats");
	if (start_status < 0)
		return start_status;
	already_running = (start_status > 0);

	/*
	 * Do not accept a process-name match as readiness. A concurrent caller can
	 * observe the child after daemon() but before allocation and PID publish.
	 * Wait for the start-time-bound PID identity in either case; only launch
	 * or roll back a process that this invocation actually created.
	 */
	if (!already_running) {
		errno = 0;
		start_status = eval("/sbin/rstats");
		if (start_status != 0) {
			start_errno = rc_service_eval_failure_errno(start_status, errno);
			logmessage(LOGNAME, "rstats daemon launch failed (status=%d, errno=%d)", start_status, start_errno);
			return optional_daemon_rollback_failed_start("rstats", start_errno, start_errno);
		}
	}

	start_status = service_start_probe_wait("rstats", PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS);
	if (start_status != 0) {
		start_errno = errno > 0 ? errno : EIO;
		if (already_running) {
			errno = start_errno;
			return start_errno;
		}
		return optional_daemon_rollback_failed_start(
			"rstats", start_status, start_errno);
	}
	for (attempt = 0; attempt < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; attempt++) {
		/* rstats publishes this PID identity only after alloc_rstats() succeeds. */
		process_state = process_pidfile_read_identity(
			RSTATS_PID_FILE, "rstats", &identity);
		if (process_presence_start_postcondition(start_status, process_state) == 0)
			return 0;
		if (process_state == PROCESS_PRESENCE_UNKNOWN) {
			start_errno = errno > 0 ? errno : EIO;
			/* RStats publishes its PID-file identity after allocation.
			 * A live process without that authority is transient only
			 * when the probe reports EAGAIN; keep the bounded poll alive. */
			if (!process_presence_start_retryable_unknown(process_state,
								      start_errno)) {
				errno = start_errno;
				logmessage(LOGNAME, "cannot verify rstats readiness (errno=%d)",
					   start_errno);
				rc_service_lifecycle_restore_errno(start_errno);
				if (already_running)
					return start_errno;
				return optional_daemon_rollback_failed_start(
					"rstats", -1, start_errno);
			}
		}
		if (attempt + 1 < PROCESS_PRESENCE_START_PROBE_ATTEMPTS) {
			start_status = service_start_probe_wait("rstats", PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS);
			if (start_status != 0) {
				start_errno = errno > 0 ? errno : EIO;
				if (already_running) {
					errno = start_errno;
					return start_errno;
				}
				return optional_daemon_rollback_failed_start(
					"rstats", start_status, start_errno);
			}
		}
	}

	errno = ETIMEDOUT;
	if (already_running) {
		logmessage(LOGNAME,
			   "existing rstats daemon did not publish a valid PID identity");
		rc_service_lifecycle_restore_errno(ETIMEDOUT);
		return ETIMEDOUT;
	}
	logmessage(LOGNAME, "rstats daemon did not remain running after launch");
	return optional_daemon_rollback_failed_start("rstats", -1, ETIMEDOUT);
}


static int
start_rstats_unlocked(void)
{
	int enabled = 0;
	int config_status = service_nvram_match_status(
		"rstats_enable", "1", 0, &enabled);

	if (config_status != 0)
		return config_status;
	if (!enabled)
		return 0;
	return start_rstats_enabled_unlocked();
}

static int
rstats_lifecycle_lock_finish(int lock_fd, int status, const char *operation)
{
	int saved_errno = status > 0 ? status : errno;
	int release_errno;

	if (rstats_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			errno = release_errno;
			logmessage(LOGNAME,
				   "rstats %s failed: cannot release lifecycle lock (errno=%d)",
				   operation, release_errno);
			rc_service_lifecycle_restore_errno(release_errno);
			return -1;
		}
	}
	errno = saved_errno;
	return status;
}

int
notify_rstats_time(void)
{
	int lock_fd, config_status, enabled = 0;
	int start_status = 0, start_errno = 0;
	int signal_status = 0, signal_errno = 0;
	int status;

	lock_fd = rstats_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		errno = lock_status;
		logmessage("rstats",
			   "time notification refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return lock_status;
	}

	config_status = service_nvram_match_status(
		"rstats_enable", "1", 0, &enabled);
	if (config_status == 0 && enabled) {
		/*
		 * Serialize with start/stop/restart, and wait for the validated
		 * PID/start-time file before signalling a daemon still publishing.
		 */
		start_status = start_rstats_enabled_unlocked();
		start_errno = errno;
		if (start_status == 0) {
			errno = 0;
			signal_status = process_pidfile_signal(
				RSTATS_PID_FILE, "rstats", SIGHUP);
			signal_errno = errno;
		}
	}

	status = rstats_time_notification_status(
		config_status, enabled, start_status, start_errno,
		signal_status, signal_errno);
	if (status != 0)
		logmessage("rstats",
			   "time notification failed (config=%d enabled=%d start=%d start_errno=%d signal=%d signal_errno=%d status=%d)",
			   config_status, enabled, start_status, start_errno,
			   signal_status, signal_errno, status);
	return rstats_lifecycle_lock_finish(
		lock_fd, status, "time notification");
}

int
stop_rstats(void)
{
	int lock_fd, status;

	lock_fd = rstats_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		errno = lock_status;
		logmessage(LOGNAME,
			   "rstats stop refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return lock_status;
	}
	status = stop_rstats_unlocked();
	return rstats_lifecycle_lock_finish(lock_fd, status, "stop");
}

int
start_rstats(void)
{
	int lock_fd, status;

	lock_fd = rstats_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		errno = lock_status;
		logmessage(LOGNAME,
			   "rstats startup refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return lock_status;
	}
	status = start_rstats_unlocked();
	return rstats_lifecycle_lock_finish(lock_fd, status, "startup");
}

static int
restart_rstats_unlocked(void)
{
	int enabled = 0, config_status, stop_status, stop_errno;
	int scan_error = 0;
	enum process_presence process_state;
	struct process_snapshot snapshot;

	/* Read restart policy before stopping the last known-good daemon. */
	config_status = service_nvram_match_status(
		"rstats_enable", "1", 0, &enabled);
	if (config_status != 0)
		return config_status;

	errno = 0;
	stop_status = stop_rstats_unlocked();
	stop_errno = errno;
	process_state = process_inventory_scan("rstats", &snapshot);
	scan_error = snapshot.error;
	if (!optional_daemon_restart_can_start(stop_status, process_state)) {
		process_snapshot_release(&snapshot);
		logmessage(LOGNAME,
			   "rstats restart refused: previous daemon absence is unconfirmed (stop_status=%d, state=%d, scan_error=%d)",
			   stop_status, process_state, scan_error);
		errno = optional_daemon_stop_failure_errno(
			stop_status, stop_errno, process_state, scan_error);
		return stop_status != 0 ? stop_status : -1;
	}
	process_snapshot_release(&snapshot);

	if (stop_status != 0)
		logmessage(LOGNAME,
			   "rstats stop command reported status=%d (errno=%d), but complete process inventory confirms absence%s",
			   stop_status, stop_errno,
			   enabled ? "; continuing restart" : "; service remains disabled");
	if (!enabled) {
		if (stop_status != 0)
			errno = optional_daemon_stop_failure_errno(
				stop_status, stop_errno, process_state, scan_error);
		return stop_status;
	}
	return start_rstats_enabled_unlocked();
}

int
restart_rstats(void)
{
	int lock_fd, status;

	lock_fd = rstats_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		errno = lock_status;
		logmessage(LOGNAME,
			   "rstats restart refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return lock_status;
	}
	status = restart_rstats_unlocked();
	return rstats_lifecycle_lock_finish(lock_fd, status, "restart");
}

static int
start_lltd_enabled_unlocked(void)
{
	int start_status, attempt, start_errno, already_running;
	int pidfile_status;
	enum process_presence process_state;
	struct process_identity identity;
	char pidfile_path[80];

	start_status = services_lan_bound_service_start_status("LLTD");
	if (start_status != 0)
		return start_status;

	/* Keep this path identical to lldt_pidfile_format_path("lld2d", IFNAME_BR). */
	pidfile_status = snprintf(pidfile_path, sizeof(pidfile_path),
				  "/var/run/lld2d-%s.pid", IFNAME_BR);
	if (pidfile_status < 0) {
		start_errno = errno > 0 ? errno : EIO;
		errno = start_errno;
		return start_errno;
	}
	if ((size_t)pidfile_status >= sizeof(pidfile_path)) {
		errno = ENAMETOOLONG;
		return ENAMETOOLONG;
	}

	start_status = optional_daemon_start_status("lld2d", "lld2d");
	if (start_status < 0)
		return start_status;
	already_running = (start_status > 0);

	/*
	 * lld2d double-forks before publishing its per-interface PID identity
	 * and entering the packet event loop. A process-name match is not ready.
	 * A concurrent caller waits for the same PID identity but must not launch
	 * or roll back the other caller's daemon.
	 */
	if (!already_running) {
		errno = 0;
		start_status = eval("/bin/lld2d", IFNAME_BR);
		if (start_status != 0) {
			start_errno = rc_service_eval_failure_errno(start_status, errno);
			logmessage(LOGNAME, "LLTD daemon launch failed (status=%d, errno=%d)", start_status, start_errno);
			return optional_daemon_rollback_failed_start("lld2d", start_errno, start_errno);
		}
	}

	start_status = service_start_probe_wait("LLTD", PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS);
	if (start_status != 0) {
		start_errno = errno > 0 ? errno : EIO;
		if (already_running) {
			errno = start_errno;
			return start_errno;
		}
		return optional_daemon_rollback_failed_start(
			"lld2d", start_status, start_errno);
	}
	for (attempt = 0; attempt < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; attempt++) {
		process_state = process_pidfile_read_identity(
			pidfile_path, "lld2d", &identity);
		if (process_presence_start_postcondition(start_status, process_state) == 0)
			return 0;
		if (process_state == PROCESS_PRESENCE_UNKNOWN) {
			start_errno = errno > 0 ? errno : EIO;
			/* lld2d double-forks before publishing its per-interface
			 * PID-file identity. Retry only the transient EAGAIN state. */
			if (!process_presence_start_retryable_unknown(process_state,
								      start_errno)) {
				errno = start_errno;
				logmessage(LOGNAME, "cannot verify LLTD readiness (errno=%d)",
					   start_errno);
				rc_service_lifecycle_restore_errno(start_errno);
				if (already_running)
					return start_errno;
				return optional_daemon_rollback_failed_start(
					"lld2d", -1, start_errno);
			}
		}
		if (attempt + 1 < PROCESS_PRESENCE_START_PROBE_ATTEMPTS) {
			start_status = service_start_probe_wait("LLTD", PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS);
			if (start_status != 0) {
				start_errno = errno > 0 ? errno : EIO;
				if (already_running) {
					errno = start_errno;
					return start_errno;
				}
				return optional_daemon_rollback_failed_start(
					"lld2d", start_status, start_errno);
			}
		}
	}

	errno = ETIMEDOUT;
	if (already_running) {
		logmessage(LOGNAME,
			   "existing LLTD daemon did not publish a valid PID identity");
		rc_service_lifecycle_restore_errno(ETIMEDOUT);
		return ETIMEDOUT;
	}
	logmessage(LOGNAME, "LLTD daemon did not remain ready after launch");
	rc_service_lifecycle_restore_errno(ETIMEDOUT);
	return optional_daemon_rollback_failed_start("lld2d", -1, ETIMEDOUT);
}

static int
start_lltd_unlocked(void)
{
	int enabled = 0;
	int config_status = service_nvram_match_status(
		"lltd_enable", "1", 0, &enabled);

	if (config_status != 0)
		return config_status;
	if (!enabled)
		return 0;
	return start_lltd_enabled_unlocked();
}

static int
stop_lltd_unlocked(void)
{
	char pidfile_path[80];
	const char *pidfiles[2];
	struct process_snapshot snapshot;
	enum process_presence process_state;
	int pidfile_status;
	int command_status, command_errno;
	int scan_error, result, failure_errno;

	pidfile_status = snprintf(pidfile_path, sizeof(pidfile_path),
				  "/var/run/lld2d-%s.pid", IFNAME_BR);
	if (pidfile_status < 0) {
		if (errno <= 0)
			errno = EIO;
		return -1;
	}
	if ((size_t)pidfile_status >= sizeof(pidfile_path)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	pidfiles[0] = pidfile_path;
	pidfiles[1] = NULL;

	/*
	 * The PID file authorizes stopping the specific br0 daemon generation.
	 * A stale PID file must not make stop report success while another
	 * lld2d generation remains alive; LLTD is a singleton in this RC path.
	 */
	errno = 0;
	command_status = kill_services_with_pidfiles(
		NULL, pidfiles, "lld2d", 0, 2, 1);
	command_errno = errno;
	process_state = process_inventory_scan("lld2d", &snapshot);
	scan_error = snapshot.error;
	process_snapshot_release(&snapshot);

	result = optional_daemon_stop_complete(command_status, process_state);
	if (result != 0) {
		failure_errno = optional_daemon_stop_failure_errno(
			command_status, command_errno, process_state, scan_error);
		errno = failure_errno;
		logmessage(LOGNAME,
			   "lld2d stop did not confirm process absence (presence=%d errno=%d)",
			   process_state, failure_errno);
		errno = failure_errno;
		return result;
	}

	errno = 0;
	return 0;
}

static int
restart_lltd_unlocked(void)
{
	int enabled = 0, config_status, stop_status, stop_errno;
	int scan_error = 0;
	int readiness_status;
	enum process_presence process_state;
	struct process_snapshot snapshot;

	/* Read restart policy before stopping the last known-good daemon. */
	config_status = service_nvram_match_status(
		"lltd_enable", "1", 0, &enabled);
	if (config_status != 0)
		return config_status;

	/* Keep the existing daemon alive until br0 can accept its replacement. */
	if (enabled) {
		readiness_status = services_lan_bound_service_start_status("LLTD");
		if (readiness_status != 0)
			return readiness_status;
	}

	errno = 0;
	stop_status = stop_lltd_unlocked();
	stop_errno = errno;
	process_state = process_inventory_scan("lld2d", &snapshot);
	scan_error = snapshot.error;
	if (!optional_daemon_restart_can_start(stop_status, process_state)) {
		process_snapshot_release(&snapshot);
		logmessage(LOGNAME,
			   "lld2d restart refused: previous daemon absence is unconfirmed (stop_status=%d, state=%d, scan_error=%d)",
			   stop_status, process_state, scan_error);
		errno = optional_daemon_stop_failure_errno(
			stop_status, stop_errno, process_state, scan_error);
		return stop_status != 0 ? stop_status : -1;
	}
	process_snapshot_release(&snapshot);

	if (stop_status != 0)
		logmessage(LOGNAME,
			   "lld2d stop command reported status=%d (errno=%d), but complete process inventory confirms absence%s",
			   stop_status, stop_errno,
			   enabled ? "; continuing restart" : "; service remains disabled");
	if (!enabled) {
		if (stop_status != 0)
			errno = optional_daemon_stop_failure_errno(
				stop_status, stop_errno, process_state, scan_error);
		return stop_status;
	}
	return start_lltd_enabled_unlocked();
}


/* lld2d's per-interface PID lock protects PID publication only. */
static int
lltd_lifecycle_lock_finish(int lock_fd, int status, const char *operation)
{
	int saved_errno = status > 0 ? status : errno;
	int release_errno;

	if (lltd_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			errno = release_errno;
			logmessage(LOGNAME,
				   "LLTD %s failed: cannot release lifecycle lock (errno=%d)",
				   operation, release_errno);
			rc_service_lifecycle_restore_errno(release_errno);
			return -1;
		}
	}
	errno = saved_errno;
	return status;
}

int
start_lltd(void)
{
	int lock_fd, status;

	lock_fd = lltd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;
		errno = lock_status;
		logmessage(LOGNAME, "LLTD startup refused: cannot acquire lifecycle lock (errno=%d)", lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return lock_status;
	}
	status = start_lltd_unlocked();
	return lltd_lifecycle_lock_finish(lock_fd, status, "startup");
}

int
stop_lltd(void)
{
	int lock_fd, status;

	lock_fd = lltd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;
		errno = lock_status;
		logmessage(LOGNAME, "LLTD stop refused: cannot acquire lifecycle lock (errno=%d)", lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return lock_status;
	}
	status = stop_lltd_unlocked();
	return lltd_lifecycle_lock_finish(lock_fd, status, "stop");
}

int
restart_lltd(void)
{
	int lock_fd, status;

	lock_fd = lltd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;
		errno = lock_status;
		logmessage(LOGNAME, "LLTD restart refused: cannot acquire lifecycle lock (errno=%d)", lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return lock_status;
	}
	status = restart_lltd_unlocked();
	return lltd_lifecycle_lock_finish(lock_fd, status, "restart");
}

int
start_logger(int showinfo)
{
	int syslog_status, syslog_errno;
	int klog_status, klog_errno;
	int settle_status = 0, settle_errno = 0;
	int lock_fd, status, status_errno = 0;


	lock_fd = logger_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		errno = lock_status;
		logmessage(LOGNAME,
			   "logger startup refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return lock_status;
	}

	/* Capture each phase before waits, diagnostics or the next daemon start. */
	errno = 0;
	syslog_status = start_syslogd_unlocked();
	syslog_errno = errno;

	if (showinfo)
	{
		/* Preserve the logger settling interval even when a signal arrives. */
		errno = 0;
		settle_status = service_wait_microseconds(300000U);
		settle_errno = errno;
		if (settle_status != 0) {
			settle_status = settle_errno > 0 ? settle_errno : EIO;
			settle_errno = settle_status;
			logmessage(LOGNAME, "logger settling wait failed (status=%d)", settle_status);
		}
		
#if 0
#if defined (VENDOR_ASUS)
		logmessage(LOGNAME, "bootloader version: %s", nvram_safe_get("blver"));
#endif
#endif
		logmessage(LOGNAME, "firmware version: %s", nvram_safe_get("firmver_sub"));
	}

	errno = 0;
	klog_status = start_klogd_unlocked();
	klog_errno = errno;
	if (syslog_status != 0)
		logmessage(LOGNAME, "syslogd startup/configuration incomplete (status=%d)", syslog_status);
	if (klog_status != 0)
		logmessage(LOGNAME, "klogd startup failed (status=%d)", klog_status);

	status = rc_logger_start_status_with_errno(
		syslog_status, syslog_errno, settle_status, settle_errno,
		klog_status, klog_errno, &status_errno);
	if (status != 0)
		errno = status_errno;
	return logger_lifecycle_lock_finish(lock_fd, status, "start logger");
}

static int
stop_logger_unlocked(void)
{
	char* svcs[] = { "klogd", "syslogd", NULL };
	return kill_services(svcs, 3, 1);
}

int
stop_logger(void)
{
	int lock_fd, status;

	lock_fd = logger_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		errno = lock_status;
		logmessage(LOGNAME,
			   "logger stop refused: cannot acquire lifecycle lock (errno=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return lock_status;
	}
	status = stop_logger_unlocked();
	return logger_lifecycle_lock_finish(lock_fd, status, "stop logger");
}

static int
watchdog_cpu_config_enabled(int *should_load)
{
	char *value = NULL;
	int api_result, saved_errno, configured_value = 0;
	int read_status, status;

	if (!should_load) {
		errno = EINVAL;
		return EINVAL;
	}
	errno = 0;
	api_result = nvram_get_checked("watchdog_cpu", &value);
	saved_errno = errno;
	read_status = rc_wan_nvram_read_int_status(
		api_result, saved_errno, value, 0, &configured_value);
	status = rc_watchdog_cpu_restart_config_status(
		read_status, configured_value, should_load);
	if (status != 0)
		errno = status;
	return status;
}

int
start_watchdog_cpu(void)
{
	int module_status, module_start_status, should_load, config_status;

	config_status = watchdog_cpu_config_enabled(&should_load);
	if (config_status != 0) {
		logmessage(LOGNAME,
			   "cannot read CPU watchdog configuration; preserving current module state (status=%d)",
			   config_status);
		rc_service_lifecycle_restore_errno(config_status);
		return config_status;
	}
	if (!should_load)
		return 0;

	/*
	 * module_smart_load() returns zero for both "already loaded" and
	 * "load failed". Verify the tri-state module probe after the operation.
	 */
	(void)module_smart_load("rt_timer_wdg", NULL);
	module_status = is_module_loaded_status("rt_timer_wdg");
	module_start_status = rc_watchdog_cpu_module_start_status(module_status);
	if (module_start_status != 0) {
		if (module_status < 0)
			logmessage(LOGNAME,
				   "CPU watchdog module state probe failed (errno=%d)",
				   module_start_status);
		else
			logmessage(LOGNAME,
				   "CPU watchdog module startup failed (status=%d)",
				   module_start_status);
		/* Keep errno aligned with the positive status-style return. */
		errno = module_start_status;
		return module_start_status;
	}
	return 0;
}

static int
watchdog_cpu_restart_module_load(const char *module_name, const char *module_param)
{
	return module_smart_load(module_name, module_param);
}

static int
watchdog_cpu_restart_module_unload(const char *module_name, int recurse_unload)
{
	return module_smart_unload(module_name, recurse_unload);
}

static int
watchdog_cpu_restart_module_is_loaded(const char *module_name)
{
	return is_module_loaded_status(module_name);
}

static const rc_watchdog_cpu_restart_ops_t watchdog_cpu_restart_ops = {
	watchdog_cpu_restart_module_load,
	watchdog_cpu_restart_module_unload,
	watchdog_cpu_restart_module_is_loaded
};

int
restart_watchdog_cpu(void)
{
	int should_load, config_status, status;

	config_status = watchdog_cpu_config_enabled(&should_load);
	if (config_status != 0) {
		logmessage(LOGNAME,
			   "cannot read CPU watchdog configuration; refusing module state change (status=%d)",
			   config_status);
		rc_service_lifecycle_restore_errno(config_status);
		return config_status;
	}
	status = rc_watchdog_cpu_restart_verified("rt_timer_wdg", should_load,
					 &watchdog_cpu_restart_ops);
	if (status != 0) {
		errno = status;
		if (should_load)
			logmessage(LOGNAME, "CPU watchdog module enable failed or module is unavailable (status=%d)",
				   status);
		else
			logmessage(LOGNAME, "CPU watchdog module disable failed; module remains loaded (status=%d)",
				   status);
		rc_service_lifecycle_restore_errno(status);
	}
	return status;
}

#if defined(APP_SKIPDBV2)
/*
 * skipd daemonizes before returning from doSystem(). Verify that both a newly
 * launched process and an already-observed process survive the bounded
 * fork/session probe. A pre-existing process is never rolled back.
 */
int
start_skipdbv2(void)
{
	int preflight_status, launch_status, launch_wait_status;
	int attempt, scan_error, launch_errno, started_here;
	enum process_presence process_state;

	preflight_status = optional_daemon_start_status("SkipDBv2", "skipd");
	if (!process_presence_start_probe_required(preflight_status))
		return preflight_status;
	started_here = process_presence_start_rollback_allowed(preflight_status);
	launch_status = 0;

	if (started_here) {
		errno = 0;
		launch_wait_status = doSystem("/usr/sbin/skipd -d /etc/storage/db");
		launch_errno = errno;
		launch_status = rc_service_system_command_status(
			launch_wait_status, launch_errno);
		if (launch_status != 0) {
			if (launch_errno <= 0)
				launch_errno = launch_status;
			logmessage(LOGNAME,
				   "SkipDBv2 launcher failed (status=%d, wait_status=%d, errno=%d)",
				   launch_status, launch_wait_status, launch_errno);
			return optional_daemon_rollback_failed_start(
				"skipd", launch_status, launch_errno);
		}
	}

	launch_status = service_start_probe_wait(
		"SkipDBv2", PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS);
	if (launch_status != 0) {
		launch_errno = errno > 0 ? errno : EIO;
		if (started_here)
			return optional_daemon_rollback_failed_start(
				"skipd", launch_status, launch_errno);
		logmessage(LOGNAME,
			   "SkipDBv2 existing daemon readiness wait failed (status=%d, errno=%d)",
			   launch_status, launch_errno);
		errno = launch_errno;
		return launch_status;
	}

	for (attempt = 0; attempt < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; attempt++) {
		process_state = optional_daemon_presence("skipd", &scan_error);
		if (process_presence_start_postcondition(launch_status, process_state) == 0)
			return 0;
		if (process_state == PROCESS_PRESENCE_UNKNOWN) {
			launch_errno = scan_error > 0 ? scan_error : EIO;
			if (!process_presence_start_retryable_unknown(process_state, launch_errno)) {
				logmessage(LOGNAME,
					   "SkipDBv2 startup inventory unknown (errno=%d)", launch_errno);
				if (started_here)
					return optional_daemon_rollback_failed_start(
						"skipd", -1, launch_errno);
				errno = launch_errno;
				return -1;
			}
		}
		if (attempt + 1 < PROCESS_PRESENCE_START_PROBE_ATTEMPTS) {
			launch_status = service_start_probe_wait(
				"SkipDBv2", PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS);
			if (launch_status != 0) {
				launch_errno = errno > 0 ? errno : EIO;
				if (started_here)
					return optional_daemon_rollback_failed_start(
						"skipd", launch_status, launch_errno);
				errno = launch_errno;
				return launch_status;
			}
		}
	}

	if (started_here) {
		errno = ETIMEDOUT;
		logmessage(LOGNAME, "SkipDBv2 daemon did not remain running after launch");
		return optional_daemon_rollback_failed_start("skipd", -1, ETIMEDOUT);
	}
	logmessage(LOGNAME,
		   "SkipDBv2 existing daemon did not remain running during readiness recheck");
	errno = ETIMEDOUT;
	return -1;
}
#endif

/*
 * fatal_rollback_status is a separate boot-readiness gate: it is set only
 * when an 802.1X launch fails and authenticator/radio cleanup cannot be
 * confirmed. init_router() must treat that state as fatal; ordinary service
 * launch failures remain in the function's aggregate return status.
 */
int
start_services_once(int is_ap_mode, int *fatal_rollback_status,
                    int *fatal_rollback_errno)
{
	int start_status = 0;
	int bridge_stp_status, bridge_stp_errno;
	int bridge_forward_delay_status, bridge_forward_delay_errno;
	int lan_stp_disabled = 0, lan_stp_read_status;
	int lan_readiness_status, lan_readiness_error;
	int lan_bound_services_start_allowed;

	if (!fatal_rollback_status || !fatal_rollback_errno) {
		errno = EINVAL;
		return EINVAL;
	}
	*fatal_rollback_status = 0;
	*fatal_rollback_errno = 0;

	{
		int wl_auth_start_status, wl_auth_start_errno;
		int wl_auth_stop_status = 0, wl_auth_stop_errno = 0;
		int wl_radio_stop_status = 0, wl_radio_stop_errno = 0;
		int wl_rollback_status = 0;

		errno = 0;
		wl_auth_start_status = start_8021x_wl();
		wl_auth_start_errno = errno;
		if (wl_auth_start_status != 0) {
			logmessage(LOGNAME,
				   "5GHz boot startup aborted: 802.1X startup failed (status=%d, errno=%d)",
				   wl_auth_start_status,
				   rc_service_start_failure_errno(wl_auth_start_status, wl_auth_start_errno));
			errno = 0;
			wl_radio_stop_status = wireless_restart_stop_band_with_retry(1);
			wl_radio_stop_errno = errno;
			if (wireless_auth_cleanup_authenticator_allowed(
					wl_radio_stop_status)) {
				errno = 0;
				wl_auth_stop_status = stop_8021x_wl();
				wl_auth_stop_errno = errno;
				if (wl_auth_stop_status != 0)
					logmessage(LOGNAME,
						   "5GHz boot rollback could not stop 802.1X authenticator (status=%d)",
						   wl_auth_stop_status);
			} else {
				wl_auth_stop_status = -ECANCELED;
				logmessage(LOGNAME,
						   "5GHz boot rollback keeps 802.1X active because radio interface shutdown is unconfirmed (status=%d)",
						   wl_radio_stop_status);
			}
			if (wl_radio_stop_status != 0)
				logmessage(LOGNAME,
					   "5GHz boot rollback could not stop wireless interfaces (status=%d)",
				   wl_radio_stop_status);
			wl_rollback_status = wireless_auth_start_rollback_status(
				wl_auth_start_status, wl_auth_stop_status, wl_radio_stop_status);
			if (wl_rollback_status != 0) {
				if (*fatal_rollback_status == 0) {
					*fatal_rollback_status = wl_rollback_status;
					*fatal_rollback_errno = rc_service_start_status_errno(
						wl_rollback_status,
						wireless_auth_start_rollback_operation_errno(
							wl_radio_stop_status, wl_radio_stop_errno,
							wl_auth_stop_errno));
				}
				logmessage(LOGNAME,
					   "5GHz wireless security rollback incomplete; router startup must remain blocked (status=%d)",
					   wl_rollback_status);
			}
		}
		start_status = rc_service_start_status_with_errno(
			start_status, wl_auth_start_status, wl_auth_start_errno);
	}
	if (!wireless_auth_start_next_band_allowed(*fatal_rollback_status)) {
		logmessage(LOGNAME,
			   "2.4GHz 802.1X startup skipped because 5GHz rollback could not verify authenticator/radio shutdown (status=%d)",
			   *fatal_rollback_status);
		return start_status;
	}
	{
		int rt_auth_start_status, rt_auth_start_errno;
		int rt_auth_stop_status = 0, rt_auth_stop_errno = 0;
		int rt_radio_stop_status = 0, rt_radio_stop_errno = 0;
		int rt_rollback_status = 0;

		errno = 0;
		rt_auth_start_status = start_8021x_rt();
		rt_auth_start_errno = errno;
		if (rt_auth_start_status != 0) {
			logmessage(LOGNAME,
				   "2.4GHz boot startup aborted: 802.1X startup failed (status=%d, errno=%d)",
				   rt_auth_start_status,
				   rc_service_start_failure_errno(rt_auth_start_status, rt_auth_start_errno));
			errno = 0;
			rt_radio_stop_status = wireless_restart_stop_band_with_retry(0);
			rt_radio_stop_errno = errno;
			if (wireless_auth_cleanup_authenticator_allowed(
					rt_radio_stop_status)) {
				errno = 0;
				rt_auth_stop_status = stop_8021x_rt();
				rt_auth_stop_errno = errno;
				if (rt_auth_stop_status != 0)
					logmessage(LOGNAME,
						   "2.4GHz boot rollback could not stop 802.1X authenticator (status=%d)",
						   rt_auth_stop_status);
			} else {
				rt_auth_stop_status = -ECANCELED;
				logmessage(LOGNAME,
						   "2.4GHz boot rollback keeps 802.1X active because radio interface shutdown is unconfirmed (status=%d)",
						   rt_radio_stop_status);
			}
			if (rt_radio_stop_status != 0)
				logmessage(LOGNAME,
					   "2.4GHz boot rollback could not stop wireless interfaces (status=%d)",
				   rt_radio_stop_status);
			rt_rollback_status = wireless_auth_start_rollback_status(
				rt_auth_start_status, rt_auth_stop_status, rt_radio_stop_status);
			if (rt_rollback_status != 0) {
				if (*fatal_rollback_status == 0) {
					*fatal_rollback_status = rt_rollback_status;
					*fatal_rollback_errno = rc_service_start_status_errno(
						rt_rollback_status,
						wireless_auth_start_rollback_operation_errno(
							rt_radio_stop_status, rt_radio_stop_errno,
							rt_auth_stop_errno));
				}
				logmessage(LOGNAME,
					   "2.4GHz wireless security rollback incomplete; router startup must remain blocked (status=%d)",
					   rt_rollback_status);
			}
		}
		start_status = rc_service_start_status_with_errno(
			start_status, rt_auth_start_status, rt_auth_start_errno);
	}
	if (*fatal_rollback_status != 0) {
		logmessage(LOGNAME,
			   "Wireless 802.1X rollback incomplete; skipping remaining boot service startup (status=%d)",
			   *fatal_rollback_status);
		return start_status;
	}
	/* infosvr, LLTD and networkmap bind or scan on br0. Do not launch them
	 * after start_lan() has failed to confirm the bridge interface. */
	lan_readiness_status = lan_interface_readiness_status();
	lan_readiness_error = lan_readiness_status > 0 ?
		lan_readiness_status : EIO;
	lan_bound_services_start_allowed =
		rc_lan_interface_bound_services_start_allowed(lan_readiness_status);
	if (!lan_bound_services_start_allowed) {
		logmessage(LOGNAME,
			   "skipping br0-bound infosvr/LLTD/networkmap startup because LAN interface readiness is not confirmed (status=%d)",
			   lan_readiness_error);
		start_status = rc_first_service_start_status(
			start_status, lan_readiness_error);
	}
	if (protected_listeners_boot_start_allowed) {
		{
			int httpd_start_status, httpd_start_errno;

			errno = 0;
			httpd_start_status = start_httpd(0);
			httpd_start_errno = errno;
			start_status = rc_service_start_status_with_errno(
				start_status, httpd_start_status, httpd_start_errno);
		}
		{
			int telnetd_start_status, telnetd_start_errno;

			errno = 0;
			telnetd_start_status = start_telnetd();
			telnetd_start_errno = errno;
			start_status = rc_service_start_status_with_errno(
				start_status, telnetd_start_status, telnetd_start_errno);
		}
#if defined(APP_SSHD)
		{
			int sshd_start_status, sshd_start_errno;

			errno = 0;
			sshd_start_status = start_sshd();
			sshd_start_errno = errno;
			start_status = rc_service_start_status_with_errno(
				start_status, sshd_start_status, sshd_start_errno);
		}
#endif
	} else {
		logmessage(LOGNAME,
			   "firewall-protected listeners remain stopped after the pre-service containment check");
	}
	if (vpn_server_boot_start_allowed) {
		int vpn_start_status, vpn_start_errno;

		errno = 0;
		vpn_start_status = start_vpn_server();
		vpn_start_errno = errno;
		if (vpn_start_status != 0)
			logmessage(LOGNAME, "VPN server boot startup failed (status=%d, errno=%d)",
				   vpn_start_status, vpn_start_errno);
		start_status = rc_service_start_status_with_errno(
			start_status, vpn_start_status, vpn_start_errno);
	} else if (!is_ap_mode) {
		logmessage(LOGNAME,
			   "VPN server boot startup skipped: firewall/WAN prerequisites were not verified; pre-service containment was completed");
	}
	{
		int watchdog_start_status, watchdog_start_errno;

		errno = 0;
		watchdog_start_status = start_watchdog();
		watchdog_start_errno = errno;
		start_status = rc_service_start_status_with_errno(
			start_status, watchdog_start_status, watchdog_start_errno);
	}
	{
		int gpio_btn_start_status, gpio_btn_start_errno;

		errno = 0;
		gpio_btn_start_status = start_gpio_btn();
		gpio_btn_start_errno = errno;
		start_status = rc_service_start_status_with_errno(
			start_status, gpio_btn_start_status, gpio_btn_start_errno);
	}
	if (lan_bound_services_start_allowed) {
		int infosvr_start_status, infosvr_start_errno;

		errno = 0;
		infosvr_start_status = start_infosvr();
		infosvr_start_errno = errno;
		start_status = rc_service_start_status_with_errno(
			start_status, infosvr_start_status, infosvr_start_errno);
	}

	if (!is_ap_mode) {
		if (upnp_boot_start_allowed) {
			int upnp_start_status, upnp_start_errno;

			/*
			 * start_upnp() owns the MiniUPnP lifecycle lock and rechecks
			 * process presence under it. A pre-lock is_upnp_run() check can
			 * race with a concurrent stop operation and leave UPnP stopped after boot.
			 */
			errno = 0;
			upnp_start_status = start_upnp();
			upnp_start_errno = errno;
			start_status = rc_service_start_status_with_errno(
				start_status, upnp_start_status, upnp_start_errno);
		}

		lan_stp_read_status = service_nvram_match_status(
			"lan_stp", "0", 0, &lan_stp_disabled);
		if (lan_stp_read_status != 0) {
			logmessage(LOGNAME,
				   "cannot read LAN STP selector; refusing bridge STP changes (status=%d)",
				   lan_stp_read_status);
			start_status = rc_first_service_start_status(
				start_status, lan_stp_read_status);
		} else if (!lan_stp_disabled) {
			errno = 0;
			bridge_stp_status = br_set_stp(IFNAME_BR, 1);
			bridge_stp_errno = errno;
			if (bridge_stp_status != 0)
				logmessage(LOGNAME, "LAN bridge STP enable failed (status=%d)",
					   bridge_stp_status);
			start_status = rc_service_start_status_with_errno(
				start_status, bridge_stp_status, bridge_stp_errno);

			errno = 0;
			bridge_forward_delay_status = br_set_fd(IFNAME_BR, 15);
			bridge_forward_delay_errno = errno;
			if (bridge_forward_delay_status != 0)
				logmessage(LOGNAME, "LAN bridge forward-delay configuration failed (status=%d)",
					   bridge_forward_delay_status);
			start_status = rc_service_start_status_with_errno(
				start_status, bridge_forward_delay_status, bridge_forward_delay_errno);
		}
	} else if (lan_bound_services_start_allowed) {
		int iptv_start_status, iptv_start_errno;

		errno = 0;
		iptv_start_status = start_iptv_proxies(IFNAME_BR);
		iptv_start_errno = errno;
		start_status = rc_service_start_status_with_errno(
			start_status, iptv_start_status, iptv_start_errno);
	} else {
		logmessage(LOGNAME,
			   "skipping AP IPTV proxy startup because LAN interface readiness is not confirmed (status=%d)",
			   lan_readiness_error);
	}
#if defined(APP_SKIPDBV2)
	{
		int skipdb_start_status, skipdb_start_errno;

		errno = 0;
		skipdb_start_status = start_skipdbv2();
		skipdb_start_errno = errno;
		if (skipdb_start_status != 0)
			logmessage(LOGNAME, "SkipDBv2 boot startup failed (status=%d)",
				   skipdb_start_status);
		start_status = rc_service_start_status_with_errno(
			start_status, skipdb_start_status, skipdb_start_errno);
	}
#endif
#if defined(APP_SCUT)
	{
		int scut_start_status, scut_start_errno;

		errno = 0;
		scut_start_status = start_scutclient();
		scut_start_errno = errno;
		if (scut_start_status != 0)
			logmessage(LOGNAME, "SCUT client boot startup failed (status=%d)",
				   scut_start_status);
		start_status = rc_service_start_status_with_errno(
			start_status, scut_start_status, scut_start_errno);
	}
#endif
#if defined(APP_DNSFORWARDER)
	{
		int dnsforwarder_start_status, dnsforwarder_start_errno;

		/*
		 * DNS Forwarder defaults to a 0.0.0.0 listener. The UI permits
		 * alternate bind addresses, but PID 1 must not assume a loopback-only
		 * configuration before the router INPUT firewall has been verified.
		 */
		if (protected_listeners_boot_start_allowed) {
			errno = 0;
			dnsforwarder_start_status = start_dnsforwarder();
			dnsforwarder_start_errno = errno;
		} else {
			logmessage(LOGNAME,
				   "DNS Forwarder startup skipped: pre-service firewall listener containment completed");
			dnsforwarder_start_status = 0;
			dnsforwarder_start_errno = 0;
		}
		if (dnsforwarder_start_status != 0)
			logmessage(LOGNAME, "DNS Forwarder boot startup/containment failed (status=%d)",
				   dnsforwarder_start_status);
		start_status = rc_service_start_status_with_errno(
			start_status, dnsforwarder_start_status, dnsforwarder_start_errno);
	}
#endif
#if defined(APP_ADGUARDHOME)
	{
		int adguardhome_start_status, adguardhome_start_errno;

		/*
		 * The default UI and DNS sockets bind 0.0.0.0. adguardhome.sh manages
		 * DNS redirection, not the router INPUT filter, so do not launch its
		 * wildcard listeners until PID 1 has verified the protected firewall.
		 */
		if (protected_listeners_boot_start_allowed) {
			errno = 0;
			adguardhome_start_status = start_adguardhome();
			adguardhome_start_errno = errno;
		} else {
			logmessage(LOGNAME,
				   "AdGuardHome startup skipped: pre-service firewall listener containment completed");
			adguardhome_start_status = 0;
			adguardhome_start_errno = 0;
		}
		if (adguardhome_start_status != 0)
			logmessage(LOGNAME,
				   "AdGuardHome boot startup/containment failed (status=%d)",
				   adguardhome_start_status);
		start_status = rc_service_start_status_with_errno(
			start_status, adguardhome_start_status, adguardhome_start_errno);
	}
#endif
#if defined(APP_WIREGUARD)
	{
		int wireguard_start_status, wireguard_start_errno;

		if (vpn_server_boot_start_allowed) {
			errno = 0;
			wireguard_start_status = start_wireguard();
			wireguard_start_errno = errno;
			if (wireguard_start_status != 0)
				logmessage(LOGNAME, "WireGuard boot startup failed (status=%d)",
					   wireguard_start_status);
		} else {
			logmessage(LOGNAME,
				   "WireGuard startup skipped: pre-service firewall/WAN listener containment completed");
			wireguard_start_status = 0;
			wireguard_start_errno = 0;
		}
		start_status = rc_service_start_status_with_errno(
			start_status, wireguard_start_status, wireguard_start_errno);
	}
#endif
#if defined(APP_SQM)
	{
		int sqm_start_status, sqm_start_errno;

		errno = 0;
		sqm_start_status = start_sqm();
		sqm_start_errno = errno;
		if (sqm_start_status != 0)
			logmessage(LOGNAME, "SQM boot startup failed (status=%d)",
				   sqm_start_status);
		start_status = rc_service_start_status_with_errno(
			start_status, sqm_start_status, sqm_start_errno);
	}
#endif
#if defined(APP_ALDRIVER)
	{
		int aldriver_start_status, aldriver_start_errno;

		if (protected_listeners_boot_start_allowed) {
			errno = 0;
			aldriver_start_status = start_aldriver();
			aldriver_start_errno = errno;
		} else {
			/*
			 * The pre-service containment phase has already stopped this
			 * listener and is a fatal gate if that stop cannot be confirmed.
			 */
			logmessage(LOGNAME,
				   "AliyunDrive WebDAV startup skipped: pre-service firewall listener containment completed");
			aldriver_start_status = 0;
			aldriver_start_errno = 0;
		}
		if (aldriver_start_status != 0)
			logmessage(LOGNAME, "AliyunDrive WebDAV boot startup/containment failed (status=%d)",
				   aldriver_start_status);
		start_status = rc_service_start_status_with_errno(
			start_status, aldriver_start_status, aldriver_start_errno);
	}
#endif
#if defined(APP_SHADOWSOCKS)
	{
		int shadowsocks_start_status, shadowsocks_start_errno;

		/*
		 * The local SOCKS inbound binds 0.0.0.0. Its NAT redirect setup does
		 * not replace the router INPUT filter, so gate it on firewall readiness.
		 * Keep the firmware-restore entrypoint for supported local-only setups.
		 */
		if (protected_listeners_boot_start_allowed) {
			errno = 0;
			shadowsocks_start_status = start_ss_for_firmware_restore();
			shadowsocks_start_errno = errno;
		} else {
			logmessage(LOGNAME,
				   "Shadowsocks startup skipped: pre-service firewall listener containment completed");
			shadowsocks_start_status = 0;
			shadowsocks_start_errno = 0;
		}
		if (shadowsocks_start_status != 0)
			logmessage(LOGNAME,
				   "Shadowsocks boot startup/containment failed (status=%d)",
				   shadowsocks_start_status);
		start_status = rc_service_start_status_with_errno(
			start_status, shadowsocks_start_status, shadowsocks_start_errno);
	}
#endif
#if defined(APP_TTYD)
	{
		int ttyd_start_status, ttyd_start_errno;

		if (protected_listeners_boot_start_allowed) {
			errno = 0;
			ttyd_start_status = start_ttyd();
			ttyd_start_errno = errno;
		} else {
			logmessage(LOGNAME,
				   "ttyd startup skipped: pre-service firewall listener containment completed");
			ttyd_start_status = 0;
			ttyd_start_errno = 0;
		}
		if (ttyd_start_status != 0)
			logmessage(LOGNAME, "ttyd boot startup/containment failed (status=%d, errno=%d)", ttyd_start_status, ttyd_start_errno);
		start_status = rc_service_start_status_with_errno(
			start_status, ttyd_start_status, ttyd_start_errno);
	}
#endif
#if defined(APP_VLMCSD)
	{
		int vlmcsd_start_status, vlmcsd_start_errno;

		if (protected_listeners_boot_start_allowed) {
			errno = 0;
			vlmcsd_start_status = start_vlmcsd();
			vlmcsd_start_errno = errno;
		} else {
			logmessage(LOGNAME,
				   "vlmcsd startup skipped: pre-service firewall listener containment completed");
			vlmcsd_start_status = 0;
			vlmcsd_start_errno = 0;
		}
		if (vlmcsd_start_status != 0)
			logmessage(LOGNAME, "vlmcsd boot startup/containment failed (status=%d)",
				   vlmcsd_start_status);
		start_status = rc_service_start_status_with_errno(
			start_status, vlmcsd_start_status, vlmcsd_start_errno);
	}
	{
		int vlmcsd_dns_refresh_status, vlmcsd_dns_refresh_errno;

		errno = 0;
		vlmcsd_dns_refresh_status = restart_dhcpd();
		vlmcsd_dns_refresh_errno = errno;
		if (vlmcsd_dns_refresh_status != 0)
			logmessage(LOGNAME,
				   "DNSMasq KMS discovery refresh failed after vlmcsd startup/containment (status=%d)",
				   vlmcsd_dns_refresh_status);
		start_status = rc_service_start_status_with_errno(
			start_status, vlmcsd_dns_refresh_status,
			vlmcsd_dns_refresh_errno);
	}
#endif
#if defined(APP_IPERF3)
	{
		int iperf3_start_status, iperf3_start_errno;

		if (protected_listeners_boot_start_allowed) {
			errno = 0;
			iperf3_start_status = start_iperf3();
			iperf3_start_errno = errno;
		} else {
			logmessage(LOGNAME,
				   "iperf3 startup skipped: pre-service firewall listener containment completed");
			iperf3_start_status = 0;
			iperf3_start_errno = 0;
		}
		if (iperf3_start_status != 0)
			logmessage(LOGNAME, "iperf3 boot startup/containment failed (status=%d)",
				   iperf3_start_status);
		start_status = rc_service_start_status_with_errno(
			start_status, iperf3_start_status, iperf3_start_errno);
	}
#endif
	if (lan_bound_services_start_allowed) {
		int lltd_start_status, lltd_start_errno;

		errno = 0;
		lltd_start_status = start_lltd();
		lltd_start_errno = errno;
		start_status = rc_service_start_status_with_errno(
			start_status, lltd_start_status, lltd_start_errno);
	}
	{
		int watchdog_cpu_start_status, watchdog_cpu_start_errno;

		errno = 0;
		watchdog_cpu_start_status = start_watchdog_cpu();
		watchdog_cpu_start_errno = errno;
		start_status = rc_service_start_status_with_errno(
			start_status, watchdog_cpu_start_status, watchdog_cpu_start_errno);
	}
	{
		int crond_start_status, crond_start_errno;

		errno = 0;
		crond_start_status = start_crond();
		crond_start_errno = errno;
		start_status = rc_service_start_status_with_errno(
			start_status, crond_start_status, crond_start_errno);
	}
	{
		int networkmap_start_status = 0, networkmap_start_errno = 0;

		if (lan_bound_services_start_allowed) {
			errno = 0;
			networkmap_start_status = start_networkmap(1);
			networkmap_start_errno = errno;
			if (networkmap_start_status != 0)
				logmessage(LOGNAME,
						   "networkmap boot startup failed (status=%d)",
						   networkmap_start_status);
		}
		start_status = rc_service_start_status_with_errno(
			start_status, networkmap_start_status, networkmap_start_errno);
	}
	{
		int rstats_start_status, rstats_start_errno;

		errno = 0;
		rstats_start_status = start_rstats();
		rstats_start_errno = errno;
		start_status = rc_service_start_status_with_errno(
			start_status, rstats_start_status, rstats_start_errno);
	}
#if defined(APP_MENTOHUST)
	{
		int mentohust_start_status, mentohust_start_errno;

		errno = 0;
		mentohust_start_status = start_mentohust();
		mentohust_start_errno = errno;
		if (mentohust_start_status != 0)
			logmessage(LOGNAME, "MentoHUST boot startup failed (status=%d)",
				   mentohust_start_status);
		start_status = rc_service_start_status_with_errno(
			start_status, mentohust_start_status, mentohust_start_errno);
	}
#endif
	{
		int iappd_restart_status, iappd_restart_errno;
		int iappd_restart_wait_status;

		errno = 0;
		iappd_restart_wait_status = system("/usr/bin/iappd.sh restart");
		iappd_restart_errno = errno;
		iappd_restart_status = rc_service_system_command_status(
			iappd_restart_wait_status, iappd_restart_errno);
		if (iappd_restart_status != 0)
			logmessage(LOGNAME, "Ralink IAPP restart command failed (status=%d, wait_status=%d, errno=%d)",
				   iappd_restart_status, iappd_restart_wait_status,
				   iappd_restart_errno);
		start_status = rc_first_service_start_status(
			start_status, iappd_restart_status);
	}
	{
		int tproxy_module_status, tproxy_module_errno;

		errno = 0;
		tproxy_module_status = module_smart_load_verified("xt_TPROXY", NULL);
		tproxy_module_errno = errno;
		if (tproxy_module_status != 0)
			logmessage(LOGNAME,
				   "xt_TPROXY module load or state verification failed (status=%d, errno=%d)",
				   tproxy_module_status, tproxy_module_errno);
		start_status = rc_service_start_status_with_errno(
			start_status, tproxy_module_status, tproxy_module_errno);
	}
	{
		int iappd_test_status, iappd_test_errno;
		int iappd_test_wait_status;

		errno = 0;
		iappd_test_wait_status = system("/usr/bin/iappd.sh test");
		iappd_test_errno = errno;
		iappd_test_status = rc_service_system_command_status(
			iappd_test_wait_status, iappd_test_errno);
		if (iappd_test_status != 0)
			logmessage(LOGNAME, "Ralink IAPP post-start test failed (status=%d, wait_status=%d, errno=%d)",
				   iappd_test_status, iappd_test_wait_status,
				   iappd_test_errno);
		start_status = rc_first_service_start_status(
			start_status, iappd_test_status);
	}
	return start_status;
}

static int
stop_ralink_iappd_script(void)
{
	int wait_status, wait_errno, status;

	errno = 0;
	wait_status = system("/usr/bin/iappd.sh stop");
	wait_errno = errno;
	status = rc_service_system_command_status(wait_status, wait_errno);
	if (status != 0)
		errno = status;
	return status;
}

static int
stop_services_internal(int stopall, int stop_usb_printer)
{
	int stop_status = 0;
	int stop_errno = 0;

	if (stopall) {
		RECORD_SERVICE_STOP(&stop_status, &stop_errno, "telnetd", stop_telnetd());
#if defined (APP_SSHD)
		RECORD_SERVICE_STOP(&stop_status, &stop_errno, "sshd", stop_sshd());
#endif
		RECORD_SERVICE_STOP(&stop_status, &stop_errno, "httpd", stop_httpd());
		RECORD_SERVICE_STOP(&stop_status, &stop_errno, "VPN server", stop_vpn_server());
	}
#if defined (USE_USB_SUPPORT)
	if (stop_usb_printer) {
		RECORD_SERVICE_STOP(&stop_status, &stop_errno, "p910nd", stop_p910nd());
#if defined (SRV_LPRD)
		RECORD_SERVICE_STOP(&stop_status, &stop_errno, "lpd", stop_lpd());
#endif
#if defined (SRV_U2EC)
		RECORD_SERVICE_STOP(&stop_status, &stop_errno, "u2ec", stop_u2ec());
#endif
	}
#else
	(void)stop_usb_printer;
#endif
#if defined(APP_SCUT)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "scutclient", stop_scutclient());
#endif
#if defined(APP_MENTOHUST)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "mentohust", stop_mentohust());
#endif
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "Ralink IAPP",
				    stop_ralink_iappd_script());
#if defined(APP_VLMCSD)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "vlmcsd", stop_vlmcsd());
#endif
#if defined(APP_IPERF3)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "iperf3", stop_iperf3());
#endif
#if defined(APP_DNSFORWARDER)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "DNS Forwarder", stop_dnsforwarder());
#endif
#if defined(APP_ADGUARDHOME)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "AdGuardHome", stop_adguardhome());
#endif
#if defined(APP_SHADOWSOCKS)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "Shadowsocks", stop_ss());
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "Shadowsocks tunnel", stop_ss_tunnel());
#endif
#if defined(APP_ADBYBY)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "Adbyby", stop_adbyby());
#endif
#if defined(APP_DDNSTO)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "DDNSTO", stop_ddnsto());
#endif
#if defined(APP_SQM)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "SQM", stop_sqm());
#endif
#if defined(APP_ALDRIVER)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "AliyunDrive WebDAV", stop_aldriver());
#endif
#if defined(APP_WIREGUARD)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "WireGuard", stop_wireguard());
#endif
#if defined(APP_ZEROTIER)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "ZeroTier", stop_zerotier());
#endif
#if defined(APP_SMARTDNS)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "SmartDNS", stop_smartdns());
#endif
#if defined(APP_ALIDDNS)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "AliDDNS", stop_aliddns());
#endif
#if defined(APP_TTYD)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "ttyd", stop_ttyd());
#endif
#if defined(APP_FRP)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "FRP", stop_frp());
#endif
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "networkmap", stop_networkmap());
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "lld2d", stop_lltd());
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "detect_internet", stop_detect_internet());
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "rstats", stop_rstats());
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "infosvr", stop_infosvr());
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "crond", stop_crond());
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "IPTV proxies", stop_igmpproxy(NULL));
	/* All invoked stop hooks report status; preserve the first failure after all attempts. */
	if (stop_status != 0)
		errno = stop_errno;
	return stop_status;
}

int
stop_services(int stopall)
{
	return stop_services_internal(stopall, 1);
}

/*
 * Firmware preparation has already stopped USB printers with its own
 * lifecycle-locked rollback transaction. Avoid calling individual printer
 * stop hooks a second time while stopping the remaining services.
 */
int
stop_services_without_usb_printer(int stopall)
{
	return stop_services_internal(stopall, 0);
}

int
stop_services_lan_wan(void)
{
	int stop_status = 0;
	int stop_errno = 0;
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "DNS/DHCP", stop_dns_dhcpd());
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "UPnP", stop_upnp());
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "detect_link", stop_detect_link());
#if defined (APP_SMBD) || defined (APP_NMBD)
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "nmbd", stop_nmbd());
#endif
	if (stop_status != 0)
		errno = stop_errno;
	return stop_status;
}

#if defined(APP_SKIPDBV2)
static int
stop_skipdbv2(void)
{
	char *svcs[] = { "skipd", NULL };

	/*
	 * SIGTERM exits skipd's event loop and commits/closes the database.
	 * Never SIGKILL this daemon: an unclean exit can lose persistent state.
	 */
	return kill_services(svcs, 30, 0);
}
#endif

int
stop_misc(void)
{
	char *supervisor_svcs[] = { "gpio_btn", "watchdog", NULL };
	char *dependent_svcs[] = { "ntpd", "detect_wan", NULL };
	char *detect_wan_svcs[] = { "detect_wan", NULL };
	int supervision_stop_status;
	int stop_status = 0;
	int stop_errno = 0;

	/*
	 * watchdog may launch one-shot ntpd clients while servicing a timer.
	 * Stop GPIO events and the watchdog first, then wait for that complete
	 * stop transaction before taking the watchdog-owned NTP client down.
	 * Otherwise an ntpd spawned after the first inventory can make the
	 * combined stop transaction report CHANGED and spuriously abort flashing.
	 */
	errno = 0;
	supervision_stop_status = kill_services(supervisor_svcs, 4, 1);
	record_service_stop_status(&stop_status, &stop_errno,
			   "GPIO/watchdog", supervision_stop_status);

	if (service_lifecycle_dependent_stop_allowed(supervision_stop_status)) {
		RECORD_SERVICE_STOP(&stop_status, &stop_errno, "ntpd/detect_wan",
				    kill_services(dependent_svcs, 4, 1));
	} else {
		logmessage(LOGNAME,
			   "deferring ntpd stop because watchdog exit is not confirmed");
		RECORD_SERVICE_STOP(&stop_status, &stop_errno, "detect_wan",
				    kill_services(detect_wan_svcs, 4, 1));
	}

#if defined(APP_SKIPDBV2)
	/* stop_misc is part of reboot, power-off and firmware-update teardown. */
	RECORD_SERVICE_STOP(&stop_status, &stop_errno, "SkipDBv2", stop_skipdbv2());
#endif
	if (stop_status != 0)
		errno = stop_errno;
	return stop_status;
}

/*
 * Revoke every service that is authorized by protected_listeners_boot_start_allowed.
 * These are the same wildcard-bound listeners contained during boot when the
 * router INPUT firewall cannot be verified.
 */

static const firewall_startup_policy_listener_stop_fn
services_remote_listener_boot_stop_functions[] = {
	stop_vpn_server,
#if defined(APP_WIREGUARD)
	stop_wireguard,
#endif
};

static const firewall_startup_policy_listener_stop_fn
services_protected_listener_boot_stop_functions[] = {
#if defined(USE_STORAGE) && defined(APP_NFSD)
	stop_nfsd,
#endif
#if defined(USE_STORAGE) && defined(APP_ARIA)
	stop_aria,
#endif
#if defined(USE_STORAGE) && defined(APP_TRMD)
	stop_torrent,
#endif
#if defined(USE_STORAGE) && defined(APP_FIREFLY)
	stop_itunes_for_firewall_revoke,
#endif
#if defined(USE_STORAGE) && defined(APP_FTPD)
	stop_ftp_for_firewall_revoke,
#endif
#if defined(USE_USB_SUPPORT)
	stop_usb_printer_spoolers,
#endif
#if defined(USE_NAND_FLASH)
	request_rwfs_optware_firewall_revoke,
#endif
#if defined(USE_STORAGE)
	request_storage_optware_firewall_revoke,
#endif
	stop_httpd,
	stop_telnetd,
	stop_udpxy,
#if defined(APP_SMARTDNS)
	stop_smartdns,
#endif
#if defined(APP_XUPNPD)
	stop_xupnpd,
#endif
#if defined(APP_FRP)
	services_stop_frps,
#endif
#if defined(APP_SSHD)
	stop_sshd,
#endif
#if defined(APP_DNSFORWARDER)
	stop_dnsforwarder,
#endif
#if defined(APP_ADGUARDHOME)
	stop_adguardhome,
#endif
#if defined(APP_ADBYBY)
	stop_adbyby,
#endif
#if defined(APP_SHADOWSOCKS)
	stop_ss,
#endif
#if defined(APP_TTYD)
	stop_ttyd,
#endif
#if defined(APP_ALDRIVER)
	stop_aldriver,
#endif
#if defined(APP_VLMCSD)
	stop_vlmcsd,
#endif
#if defined(APP_IPERF3)
	stop_iperf3,
#endif
};

static const firewall_startup_policy_listener_stop_fn
services_upnp_boot_stop_functions[] = {
	stop_upnp
};

static int
services_stop_remote_listeners_on_revoke(int allow_remote_listeners)
{
	return firewall_startup_policy_stop_protected_listeners_if_denied(
		allow_remote_listeners, services_remote_listener_boot_stop_functions,
		sizeof(services_remote_listener_boot_stop_functions) /
		sizeof(services_remote_listener_boot_stop_functions[0]));
}

static int
services_stop_protected_listeners_on_revoke(int allow_listeners)
{
	return firewall_startup_policy_stop_protected_listeners_if_denied(
		allow_listeners, services_protected_listener_boot_stop_functions,
		sizeof(services_protected_listener_boot_stop_functions) /
		sizeof(services_protected_listener_boot_stop_functions[0]));
}

/* Stop each denied listener class before start_services_once() can launch it. */
int
services_prepare_boot_listener_policy(int allow_protected_listeners,
				      int allow_remote_listeners,
				      int allow_upnp)
{
	struct firewall_startup_policy_listener_stop_result protected_result;
	struct firewall_startup_policy_listener_stop_result remote_result;
	struct firewall_startup_policy_listener_stop_result upnp_result;
	int status, first_errno;

#if defined(APP_VLMCSD)
	/*
	 * Boot can deny wildcard listeners before a later verified AP-mode
	 * refresh recovers authorization. Preserve the same KMS restore obligation
	 * as a runtime revoke so the grant can restore VLMCSD and its SRV record.
	 */
	vlmcsd_runtime_restart_pending =
		firewall_startup_policy_protected_listener_restore_pending_after_revoke(
			vlmcsd_runtime_restart_pending, allow_protected_listeners);
#endif
	errno = 0;
	status = firewall_startup_policy_stop_boot_listener_groups_if_denied(
		allow_protected_listeners,
		services_protected_listener_boot_stop_functions,
		sizeof(services_protected_listener_boot_stop_functions) /
		sizeof(services_protected_listener_boot_stop_functions[0]),
		&protected_result,
		allow_remote_listeners,
		services_remote_listener_boot_stop_functions,
		sizeof(services_remote_listener_boot_stop_functions) /
		sizeof(services_remote_listener_boot_stop_functions[0]),
		&remote_result,
		allow_upnp,
		services_upnp_boot_stop_functions,
		sizeof(services_upnp_boot_stop_functions) /
		sizeof(services_upnp_boot_stop_functions[0]),
		&upnp_result);

	if (protected_result.status != 0)
		logmessage(LOGNAME,
			   "protected wildcard listener pre-service containment failed (status=%d errno=%d)",
			   protected_result.status, protected_result.saved_errno);
	if (remote_result.status != 0)
		logmessage(LOGNAME,
			   "remote VPN listener pre-service containment failed (status=%d errno=%d)",
			   remote_result.status, remote_result.saved_errno);
	if (upnp_result.status != 0)
		logmessage(LOGNAME,
			   "UPnP pre-service containment failed (status=%d errno=%d)",
			   upnp_result.status, upnp_result.saved_errno);

	if (protected_result.status != 0)
		first_errno = protected_result.saved_errno;
	else if (remote_result.status != 0)
		first_errno = remote_result.saved_errno;
	else
		first_errno = upnp_result.saved_errno;
	if (status != 0)
		errno = first_errno;
	return status;
}
