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
#include <sys/types.h>
#include <net/if.h>
#include <time.h>

#include "rc.h"

#include "bridge_init_policy.h"
#include "process_inventory.h"
#include "wireless_restart_policy.h"
#include "wireless_radio_policy.h"
#include "watchdog_wireless_state_policy.h"
#include "wireless_auth_mode_policy.h"
#include "wireless_auth_start_snapshot_policy.h"
#include "wan_nvram_status_policy.h"
#include "ap_mode_read_policy.h"
#include "wan_ifname_policy.h"
#include "service_wait_policy.h"
#include "service_start_status.h"
#include "watchdog_signal_policy.h"
#include "wireless_guest_isolation_policy.h"
#include "wireless_guest_schedule_policy.h"
#include "switch.h"
#include "gpio_pins.h"

int wireless_nvram_get_int_status(const char *name, int *value);
static int wireless_nvram_get_text_status(const char *name, const char **value);
static int wireless_inic_start_config_snapshot_read(
	struct wireless_inic_start_config_snapshot *snapshot);
#include <gpioutils.h>

#if defined (USE_MT7615_AP) || defined (USE_MT7915_AP) || defined (USE_MT76X2_AP)
static int
wireless_radio_force_interface_down(void *context, const char *ifname)
{
	(void)context;
	return ifconfig(ifname, 0, NULL, NULL);
}
#endif

static int
wif_control(const char *wifname, int is_up)
{
	int ret;
	logmessage(LOGNAME, "%s: ifname: %s, isup: %d", __func__, wifname, is_up);
	ret = ifconfig(wifname, is_up ? IFUP : 0, NULL, NULL);
#if defined (USE_MT7615_AP) || defined (USE_MT7915_AP) || defined (USE_MT76X2_AP)
	/* Unknown sysfs state is not proof that hardware NAT is absent. */
	if (ret == 0 && is_up) {
		int module_loaded = 0;
		int module_status, hw_nat_status;
		int hw_nat_wait_status = 0, hw_nat_errno = 0;
		int rollback_status = 0;

		module_status = wireless_radio_module_presence_resolve(
			is_module_loaded_status("hw_nat"), &module_loaded);
		hw_nat_status = module_status;
		if (module_status == 0 && module_loaded) {
			errno = 0;
			hw_nat_wait_status = doSystem("iwpriv %s set hw_nat_register=%d",
						      wifname, 1);
			hw_nat_errno = errno;
			hw_nat_status = wireless_radio_command_error_status(
				hw_nat_wait_status, hw_nat_errno);
		}
		if (hw_nat_status != 0) {
			ret = wireless_radio_registration_failure_rollback(
				wifname, hw_nat_status,
				wireless_radio_force_interface_down, NULL,
				&rollback_status);
			if (module_status != 0)
				logmessage(LOGNAME,
					   "%s: cannot verify hardware NAT module state for %s (status=%d)",
					   __func__, wifname, hw_nat_status);
			else
				logmessage(LOGNAME,
					   "%s: hardware NAT registration failed for %s (status=%d, wait_status=%d, errno=%d)",
					   __func__, wifname, hw_nat_status,
					   hw_nat_wait_status, hw_nat_errno);
			if (rollback_status != 0)
				logmessage(LOGNAME,
					   "%s: failed to bring %s down after hardware NAT startup failure (status=%d)",
					   __func__, wifname, rollback_status);
			rc_service_lifecycle_restore_errno(-hw_nat_status);
		}
	}
#endif
	return ret;
}

/*
 * Do not publish a scheduler transition when the interface command failed.
 * The caller must preserve its current bridge/isolation state for retry.
 */
static int
wif_control_success(const char *wifname, int is_up)
{
	int ret = wif_control(wifname, is_up);

	if (!wireless_radio_status_success(ret)) {
		logmessage(LOGNAME, "%s: failed to set interface %s %s (status=%d)",
			   __func__, wifname, is_up ? "up" : "down", ret);
		return 0;
	}

	return 1;
}

/*
 * Guest AP transitions must retain the driver's concrete status/errno.
 * Stopping an optional VIF is idempotent when its device has disappeared;
 * bringing it up must succeed explicitly before publishing the transition.
 */
static int
wireless_guest_interface_control_status(const char *ifname, int is_up)
{
	int operation_status, operation_errno, status;

	errno = 0;
	operation_status = wif_control(ifname, is_up);
	operation_errno = errno;
	if (is_up)
		status = wireless_radio_shutdown_operation_status(
			operation_status, operation_errno);
	else
		status = wireless_radio_interface_rollback_down_status(
			0, operation_status, operation_errno);
	if (status != 0)
		errno = -status;
	return status;
}


typedef struct {
	const char *ifname_ap;
	const char *bridge_ifname;
	const char *alternate_bridge_ifname;
} wireless_guest_rollback_context_t;

static int
wireless_guest_interface_state_checked(const char *ifname, int *is_up)
{
	int interface_flags;
	int interface_error;

	if (!ifname || !is_up)
		return -EINVAL;

	errno = 0;
	interface_flags = get_interface_flags(ifname);
	interface_error = errno;
	return wireless_guest_isolation_link_state(interface_flags, interface_error,
						   ENODEV, IFF_UP, is_up);
}

/*
 * The watchdog must not cache a guest ON transition until its parent AP
 * interface has been independently confirmed UP.
 */
int
wireless_guest_main_ap_state_status(int is_5g, int *is_up)
{
	const char *ifname;

	if (!is_up || (is_5g != 0 && is_5g != 1))
		return -EINVAL;
	if (is_5g) {
#if BOARD_HAS_5G_RADIO
		ifname = IFNAME_5G_MAIN;
#else
		return -ENODEV;
#endif
	} else {
		ifname = IFNAME_2G_MAIN;
	}
	return wireless_guest_interface_state_checked(ifname, is_up);
}

static int
wireless_guest_rollback_bring_down(void *context)
{
	wireless_guest_rollback_context_t *rollback =
		(wireless_guest_rollback_context_t *)context;
	int is_up;
	int status;
	int operation_status, operation_errno, rollback_status;

	status = wireless_guest_interface_state_checked(rollback->ifname_ap,
							 &is_up);
	if (!wireless_guest_rollback_should_request_down(status, is_up))
		return 0;

	/*
	 * A failed flags probe is UNKNOWN, not DOWN. Still request the interface
	 * down; capture the backend error before later logging or cleanup changes
	 * errno. The independent postcondition probe verifies the result.
	 */
	errno = 0;
	operation_status = wif_control(rollback->ifname_ap, 0);
	operation_errno = errno;
	rollback_status = wireless_radio_interface_rollback_down_status(
		status, operation_status, operation_errno);
	if (rollback_status != 0)
		errno = -rollback_status;
	return rollback_status;
}

static int
wireless_guest_rollback_detach_bridge_port(const char *bridge_ifname)
{
	int operation_status, operation_errno, status;

	if (!bridge_ifname || !bridge_ifname[0])
		return -EINVAL;

	/*
	 * br_add_del_if() returns -1 with errno for socket/ioctl failures.
	 * Normalize the pair before applying the optional-port ENODEV policy.
	 */
	errno = 0;
	operation_status = br_add_del_if(IFNAME_BR, bridge_ifname, 0);
	operation_errno = errno;
	status = wireless_radio_bridge_membership_operation_status(
		0, operation_status, operation_errno);
	status = wireless_guest_bridge_detach_status(status);
	if (status != 0)
		errno = -status;
	else
		errno = 0;
	return status;
}

static int
wireless_guest_rollback_detach_bridge(void *context)
{
	wireless_guest_rollback_context_t *rollback =
		(wireless_guest_rollback_context_t *)context;
	int status, alternate_status;

	if (!rollback || !rollback->bridge_ifname)
		return -EINVAL;
	status = wireless_guest_rollback_detach_bridge_port(
		rollback->bridge_ifname);
	if (!rollback->alternate_bridge_ifname ||
	    strcmp(rollback->bridge_ifname, rollback->alternate_bridge_ifname) == 0)
		return status;

	/* Attempt both possible memberships even if the first inventory fails. */
	alternate_status = wireless_guest_rollback_detach_bridge_port(
		rollback->alternate_bridge_ifname);
	if (status != 0) {
		/* The second attempt must not overwrite the primary cleanup errno. */
		errno = -status;
		return status;
	}
	return alternate_status;
}

static int
wireless_guest_rollback_verify_down(void *context)
{
	wireless_guest_rollback_context_t *rollback =
		(wireless_guest_rollback_context_t *)context;
	int is_up;
	int status;

	status = wireless_guest_interface_state_checked(rollback->ifname_ap,
							 &is_up);
	if (status != 0)
		return status;
	return is_up ? -EBUSY : 0;
}

static void
wireless_guest_ap_rollback(const char *ifname_ap, const char *bridge_ifname,
			   const char *alternate_bridge_ifname,
			   wireless_guest_isolation_status_t *status)
{
	static const wireless_guest_isolation_rollback_ops_t ops = {
		wireless_guest_rollback_bring_down,
		wireless_guest_rollback_detach_bridge,
		wireless_guest_rollback_verify_down
	};
	wireless_guest_rollback_context_t context;
	unsigned int failures_before;

	if (!status)
		return;
	context.ifname_ap = ifname_ap;
	context.bridge_ifname = bridge_ifname;
	context.alternate_bridge_ifname = alternate_bridge_ifname;
	failures_before = status->failure_count;
	wireless_guest_isolation_status_rollback(status, &ops, &context);
	if (status->failure_count > failures_before)
		logmessage(LOGNAME,
			   "guest AP fail-closed rollback for %s had %u cleanup failure(s)",
			   ifname_ap, status->failure_count - failures_before);
}

static const char *
wireless_guest_rt_bridge_ifname(int is_ap_mode)
{
#if defined(USE_RT3352_MII)
	if (!is_ap_mode)
		return IFNAME_INIC_GUEST_VLAN;
#else
	(void)is_ap_mode;
#endif
	return IFNAME_2G_GUEST;
}

static const char *
wireless_guest_rt_interface_ifname(void)
{
#if defined(USE_RT3352_MII)
	return IFNAME_INIC_GUEST;
#else
	return IFNAME_2G_GUEST;
#endif
}

static void
wireless_guest_rt_ap_rollback(wireless_guest_isolation_status_t *status)
{
#if defined(USE_RT3352_MII)
	int is_ap_mode = 0;
	int mode_status, plan_status;
	unsigned int cleanup_mask = 0;
	const char *bridge_ifname = NULL;
	const char *alternate_bridge_ifname = NULL;

	mode_status = get_ap_mode_status(&is_ap_mode);
	plan_status = wireless_guest_rt_bridge_cleanup_mask(
		mode_status, is_ap_mode, &cleanup_mask);
	if (plan_status != 0) {
		wireless_guest_isolation_status_record(status,
			"select RT guest bridge rollback targets", plan_status);
		return;
	}
	if (mode_status != 0) {
		wireless_guest_isolation_status_record(status,
			"read AP/router mode for RT guest bridge rollback",
			mode_status);
		logmessage(LOGNAME,
			   "RT guest bridge mode is unknown; detaching both possible guest bridge ports (status=%d)",
			   mode_status);
	}
	if (cleanup_mask & WIRELESS_GUEST_RT_BRIDGE_CLEANUP_AP)
		bridge_ifname = IFNAME_2G_GUEST;
	if (cleanup_mask & WIRELESS_GUEST_RT_BRIDGE_CLEANUP_ROUTER) {
		if (bridge_ifname)
			alternate_bridge_ifname = IFNAME_INIC_GUEST_VLAN;
		else
			bridge_ifname = IFNAME_INIC_GUEST_VLAN;
	}
	wireless_guest_ap_rollback(wireless_guest_rt_interface_ifname(),
				   bridge_ifname, alternate_bridge_ifname, status);
#else
	wireless_guest_ap_rollback(wireless_guest_rt_interface_ifname(),
				   wireless_guest_rt_interface_ifname(), NULL, status);
#endif
}

/*
 * If the shared isolation policy cannot be read, no guest AP can be assumed
 * safe. Use rollback-only cleanup here: the normal restart fail-closed
 * wrapper re-enters restart_guest_lan_isolation() and would recurse.
 */
static void
wireless_guest_isolation_fail_closed_rollback(wireless_guest_isolation_status_t *status)
{
#if BOARD_HAS_5G_RADIO
	wireless_guest_ap_rollback(IFNAME_5G_GUEST, IFNAME_5G_GUEST, NULL, status);
#endif
	wireless_guest_rt_ap_rollback(status);
}

int
wireless_guest_rt_guest_is_up(int *is_up)
{
	return wireless_guest_interface_state_checked(
		wireless_guest_rt_interface_ifname(), is_up);
}

int
wireless_guest_wl_guest_is_up(int *is_up)
{
#if BOARD_HAS_5G_RADIO
	return wireless_guest_interface_state_checked(IFNAME_5G_GUEST, is_up);
#else
	if (!is_up)
		return -EINVAL;
	*is_up = 0;
	return 0;
#endif
}

/*
 * init_bridge() starts AP radios directly rather than through restart_wifi_*().
 * For ordinary bridge failures, remove only guest VIFs started here. If guest
 * LAN isolation itself fails, also remove pre-existing guest APs: their
 * isolation cannot be verified, so leaving them up would fail open.
 */
int
wireless_guest_init_bridge_fail_closed(int rt_guest_was_up,
				       int wl_guest_was_up,
				       int rt_guest_start_attempted,
				       int wl_guest_start_attempted,
				       int startup_failed,
				       int guest_isolation_failed)
{
	wireless_guest_isolation_status_t status;
	int cleanup_status;
	int result;
	int rollback_rt;
	int rollback_wl;

	rollback_rt = wireless_guest_bridge_startup_rollback_candidate(
		rt_guest_was_up, rt_guest_start_attempted, guest_isolation_failed);
	rollback_wl = wireless_guest_bridge_startup_rollback_candidate(
		wl_guest_was_up, wl_guest_start_attempted, guest_isolation_failed);
	if (!startup_failed || (!rollback_rt && !rollback_wl))
		return 0;

	wireless_guest_isolation_status_reset(&status);
#if BOARD_HAS_5G_RADIO
	if (rollback_wl)
		wireless_guest_ap_rollback(IFNAME_5G_GUEST, IFNAME_5G_GUEST, NULL, &status);
#else
	(void)rollback_wl;
#endif
	if (rollback_rt)
		wireless_guest_rt_ap_rollback(&status);

	cleanup_status = restart_guest_lan_isolation();
	wireless_guest_isolation_status_record(&status,
		"reconcile guest isolation after LAN bridge startup rollback",
		cleanup_status);
	result = wireless_guest_isolation_status_result(&status);
	if (status.first_status != 0) {
		logmessage(LOGNAME,
			   "LAN bridge guest AP rollback incomplete: %s failed first (status=%d; failed_operations=%u)",
			   status.first_operation ? status.first_operation : "unknown",
			   status.first_status, status.failure_count);
		rc_service_lifecycle_restore_errno(
			status.first_errno > 0 ? status.first_errno : EIO);
	}
	return result;
}

static int
wireless_guest_restart_fail_closed_with_context(const char *operation,
                                                const char *log_prefix,
                                                int failure_status)
{
	wireless_guest_isolation_status_t status;
	unsigned int rollback_mask;
	int cleanup_status;
	int result;

	if (!operation || !operation[0])
		operation = "guest isolation after wireless restart";
	if (!log_prefix || !log_prefix[0])
		log_prefix = "wireless restart guest isolation";

	wireless_guest_isolation_status_reset(&status);
	wireless_guest_isolation_status_record(&status, operation, failure_status);
#if BOARD_HAS_5G_RADIO
	rollback_mask = wireless_guest_restart_isolation_rollback_mask(
		1, 1, failure_status);
	if (rollback_mask & WIRELESS_GUEST_RESTART_ROLLBACK_5G)
		wireless_guest_ap_rollback(IFNAME_5G_GUEST, IFNAME_5G_GUEST, NULL, &status);
#else
	rollback_mask = wireless_guest_restart_isolation_rollback_mask(
		1, 0, failure_status);
#endif
	/* RT3352 MII exposes the guest AP as the iNIC interface. */
	if (rollback_mask & WIRELESS_GUEST_RESTART_ROLLBACK_2G)
		wireless_guest_rt_ap_rollback(&status);
	cleanup_status = restart_guest_lan_isolation();
	wireless_guest_isolation_status_record(&status,
		"reconcile guest isolation after wireless rollback", cleanup_status);
	result = wireless_guest_isolation_status_result(&status);
	if (status.first_status != 0) {
		logmessage(LOGNAME,
			   "%s rollback incomplete: %s failed first (status=%d; failed_operations=%u)",
			   log_prefix,
			   status.first_operation ? status.first_operation : "unknown",
			   status.first_status, status.failure_count);
		rc_service_lifecycle_restore_errno(
			status.first_errno > 0 ? status.first_errno : EIO);
	}
	return result;
}

static int
wireless_guest_restart_fail_closed(int isolation_status)
{
	return wireless_guest_restart_fail_closed_with_context(
		"guest isolation after wireless restart",
		"wireless restart guest isolation", isolation_status);
}

/*
 * Keep an interface in its current bridge while it is still up. Once the
 * driver accepted the down request, detach its LAN bridge port as part of
 * the same shutdown result so restart cannot inherit stale WDS/AP memberships.
 */
static int
wireless_stop_interface_status(const char *ifname, const char *bridge_ifname)
{
	int ret, operation_status, operation_errno, status;

	errno = 0;
	ret = wif_control(ifname, 0);
	operation_errno = errno;
	if (!wireless_radio_interface_stop_succeeded(ret)) {
		status = wireless_radio_shutdown_operation_status(ret, operation_errno);
		if (status == 0)
			status = -EIO;
		errno = -status;
		logmessage(LOGNAME, "%s: failed to bring %s down before bridge detach (status=%d, backend_status=%d)",
			   __func__, ifname, status, ret);
		rc_service_lifecycle_restore_errno(-status);
		return status;
	}

	/*
	 * stop_wifi_all_* visits optional AP-client, WDS and guest VIF names.
	 * An absent netdevice is already down and cannot still be a bridge port;
	 * do not turn ENODEV from either the down probe or bridge detach into a
	 * radio-shutdown failure.
	 */
	if (ret == ENODEV) {
		errno = 0;
		return 0;
	}

	/* br_add_del_if() reports ioctl/socket failures as -1 plus errno. */
	errno = 0;
	operation_status = br_add_del_if(IFNAME_BR, bridge_ifname, 0);
	operation_errno = errno;
	status = wireless_radio_bridge_membership_operation_status(
		0, operation_status, operation_errno);
	if (status != 0) {
		errno = -status;
		logmessage(LOGNAME, "%s: failed to detach %s from %s after shutdown (status=%d)",
			   __func__, bridge_ifname, IFNAME_BR, status);
		rc_service_lifecycle_restore_errno(-status);
		return status;
	}

	errno = 0;
	return 0;
}

/* Keep legacy callers on their boolean success contract. */
static int
wireless_stop_interface(const char *ifname, const char *bridge_ifname)
{
	return wireless_stop_interface_status(ifname, bridge_ifname) == 0;
}

static void
wireless_radio_shutdown_record_status(int *all_stopped, int *first_error,
				      int operation_status, int operation_errno)
{
	int status;

	if (!all_stopped || !first_error)
		return;

	status = wireless_radio_shutdown_operation_status(
		operation_status, operation_errno);
	*all_stopped = wireless_radio_shutdown_status(*all_stopped, status == 0);
	*first_error = wireless_radio_shutdown_error_status(
		*first_error, operation_status, operation_errno);
}

static void
wireless_radio_shutdown_interface_record(int *all_stopped, int *first_error,
					 const char *ifname,
					 const char *bridge_ifname)
{
	int status = wireless_stop_interface_status(ifname, bridge_ifname);

	wireless_radio_shutdown_record_status(
		all_stopped, first_error, status, 0);
}

#if BOARD_HAS_5G_RADIO
static const char *const wireless_wl_ap_ifnames[] = {
	IFNAME_5G_GUEST, IFNAME_5G_MAIN
};
static const char *const wireless_wl_wds_ifnames[] = {
	IFNAME_5G_WDS3, IFNAME_5G_WDS2, IFNAME_5G_WDS1, IFNAME_5G_WDS0
};
static const char *const wireless_wl_apcli_ifnames[] = {
	IFNAME_5G_APCLI
};
#endif
#if !defined(USE_RT3352_MII)
static const char *const wireless_rt_ap_ifnames[] = {
	IFNAME_2G_GUEST, IFNAME_2G_MAIN
};
#endif
static const char *const wireless_rt_wds_ifnames[] = {
	IFNAME_2G_WDS3, IFNAME_2G_WDS2, IFNAME_2G_WDS1, IFNAME_2G_WDS0
};
static const char *const wireless_rt_apcli_ifnames[] = {
	IFNAME_2G_APCLI
};

typedef struct wireless_startup_disable_context {
	int bridge_managed;
	int cleanup_status;
} wireless_startup_disable_context_t;

static int
wireless_startup_disable_interface(void *opaque, const char *ifname)
{
	wireless_startup_disable_context_t *context =
		(wireless_startup_disable_context_t *)opaque;
	int status, operation_errno;

	if (!ifname || !ifname[0])
		return 0;

	/*
	 * Keep an interface attached while it may still be up. Record the exact
	 * stop/detach cause separately from the boolean used by the group walker.
	 */
	if (context && context->bridge_managed) {
		status = wireless_stop_interface_status(ifname, ifname);
		if (context)
			context->cleanup_status = wireless_radio_status_merge(
				context->cleanup_status, status);
		return wireless_radio_status_success(status);
	}

	errno = 0;
	status = wif_control(ifname, 0);
	operation_errno = errno;
	status = wireless_radio_interface_rollback_down_status(
		0, status, operation_errno);
	if (status != 0) {
		logmessage(LOGNAME,
			   "%s: failed to bring inactive wireless interface %s down (status=%d)",
			   __func__, ifname, status);
		if (context)
			context->cleanup_status = wireless_radio_status_merge(
				context->cleanup_status, status);
		return 0;
	}
	return 1;
}

static int
wireless_startup_disable_interfaces(int *all_started,
				    const char *const *ifnames,
				    size_t count, int bridge_managed)
{
	wireless_startup_disable_context_t context;
	int cleanup_succeeded;

	if (!all_started)
		return -EINVAL;
	context.bridge_managed = !!bridge_managed;
	context.cleanup_status = 0;
	cleanup_succeeded = wireless_radio_disable_interfaces(
		ifnames, count, wireless_startup_disable_interface,
		&context, 1);
	*all_started = wireless_radio_shutdown_status(
		*all_started, cleanup_succeeded);
	return wireless_radio_shutdown_result_with_status(
		cleanup_succeeded, context.cleanup_status);
}

typedef struct wireless_apcli_cleanup_context {
	const char *ifname;
	int bridge_managed;
} wireless_apcli_cleanup_context_t;

static int
wireless_apcli_cleanup_interface_down(void *opaque)
{
	wireless_apcli_cleanup_context_t *context =
		(wireless_apcli_cleanup_context_t *)opaque;
	int operation_status, operation_errno;

	errno = 0;
	operation_status = wif_control(context->ifname, 0);
	operation_errno = errno;
	return wireless_apcli_cleanup_interface_operation_status(
		operation_status, operation_errno);
}

static int
wireless_apcli_cleanup_bridge_detach(void *opaque)
{
	wireless_apcli_cleanup_context_t *context =
		(wireless_apcli_cleanup_context_t *)opaque;
	int operation_status, operation_errno, status;

	if (!context->bridge_managed)
		return wireless_apcli_cleanup_bridge_status(0, 0);

	/*
	 * br_add_del_if() uses the -1/errno syscall convention. Normalize it
	 * before applying the idempotent optional-port detach policy so ENODEV
	 * means the AP-client bridge port has already disappeared.
	 */
	errno = 0;
	operation_status = br_add_del_if(IFNAME_BR, context->ifname, 0);
	operation_errno = errno;
	status = wireless_radio_bridge_membership_operation_status(
		0, operation_status, operation_errno);
	return wireless_apcli_cleanup_bridge_status(1, status);
}

static int
wireless_apcli_start_fail(const char *ifname, int bridge_managed,
			  int primary_status, int *cleanup_failure_status_out)
{
	static const wireless_apcli_cleanup_ops_t cleanup_ops = {
		wireless_apcli_cleanup_interface_down,
		wireless_apcli_cleanup_bridge_detach
	};
	wireless_apcli_cleanup_context_t context;
	int interface_status = 0, bridge_status = 0;
	int cleanup_status, saved_errno;

	saved_errno = wireless_apcli_start_failure_errno(
		primary_status, 0, errno);

	if (cleanup_failure_status_out)
		*cleanup_failure_status_out = 0;
	context.ifname = ifname;
	context.bridge_managed = bridge_managed;
	cleanup_status = wireless_apcli_start_cleanup_run(
		primary_status, &cleanup_ops, &context,
		&interface_status, &bridge_status);
	if (cleanup_failure_status_out)
		*cleanup_failure_status_out =
			wireless_apcli_start_cleanup_failure_status(
				interface_status, bridge_status);
	if (interface_status != 0) {
		logmessage(LOGNAME,
			   "AP-client startup rollback could not bring %s down (status=%d)",
			   ifname, interface_status);
		if (bridge_managed)
			logmessage(LOGNAME,
				   "keeping %s attached to %s because interface-down was not confirmed",
				   ifname, IFNAME_BR);
	}
	if (bridge_status != 0)
		logmessage(LOGNAME,
			   "AP-client startup rollback could not detach %s from %s (status=%d)",
			   ifname, IFNAME_BR, bridge_status);
	if (cleanup_status != 0)
		errno = wireless_apcli_start_failure_errno(
			primary_status, cleanup_status, saved_errno);
	return cleanup_status;
}

/*
 * Normalize AP-client auto-connect shell commands before rollback captures
 * errno. A child exit status is not an errno; only system() failure (-1)
 * may preserve its errno, while a nonzero child wait status maps to EIO.
 */
static int
wireless_apcli_configure_auto_connect(const char *ifname, int auto_connect)
{
	int wait_status, command_errno, status;

	errno = 0;
	wait_status = doSystem("iwpriv %s set %s=%d",
			       ifname, "ApCliAutoConnect", auto_connect);
	command_errno = errno;
	status = wireless_radio_command_error_status(wait_status, command_errno);
	if (status != 0) {
		errno = -status;
		logmessage(LOGNAME,
			   "failed to configure APCLI auto-connect on %s (status=%d, wait_status=%d, errno=%d)",
			   ifname, status, wait_status, command_errno);
	}
	return status;
}

#if BOARD_HAS_5G_RADIO || !defined(USE_RT3352_MII)
static int
wireless_bridge_attach_rollback_down(void *context, const char *ifname)
{
	(void)context;
	return wireless_stop_interface(ifname, ifname) ? 0 : EIO;
}

static int
wireless_interface_start_failure_rollback(const char *ifname, int startup_status,
					  int *cleanup_failure_status_out)
{
	int rollback_status = 0;
	int saved_errno = errno;

	(void)wireless_radio_registration_failure_rollback(
		ifname, startup_status, wireless_bridge_attach_rollback_down,
		NULL, &rollback_status);
	if (rollback_status != 0) {
		if (cleanup_failure_status_out)
			*cleanup_failure_status_out =
				wireless_radio_rollback_error_status(rollback_status);
		logmessage(LOGNAME,
			   "failed to quiesce %s after wireless AP startup failure (startup_status=%d, rollback_status=%d)",
			   ifname, startup_status, rollback_status);
	}
	if (saved_errno > 0)
		errno = saved_errno;
	return startup_status;
}
#endif /* BOARD_HAS_5G_RADIO || !defined(USE_RT3352_MII) */

static int
wireless_bridge_membership_record(int *all_started, const char *ifname, int is_add)
{
	int operation_status, operation_errno, status;

	errno = 0;
	operation_status = br_add_del_if(IFNAME_BR, ifname, is_add);
	operation_errno = errno;
	status = wireless_radio_bridge_membership_operation_status(
		is_add, operation_status, operation_errno);
	if (status != 0) {
		logmessage(LOGNAME, "%s: failed to %s wireless interface %s %s (status=%d)",
			   __func__, is_add ? "attach" : "detach", ifname, IFNAME_BR, status);
		errno = -status;
	} else {
		errno = 0;
	}

	*all_started = wireless_radio_startup_status(
		*all_started, wireless_radio_status_success(status));
	return status;
}

int
mlme_state_wl(int is_on)
{
	return nvram_set_int("mlme_radio_wl", !!is_on);
}

int
mlme_state_rt(int is_on)
{
	return nvram_set_int("mlme_radio_rt", !!is_on);
}

typedef struct wireless_mlme_radio_context {
	const char *ifname;
	const char *band_name;
	const char *state_name;
	int (*publish_state)(int is_on);
} wireless_mlme_radio_context_t;

static int
wireless_mlme_radio_get_power(void *opaque, int *is_on)
{
	wireless_mlme_radio_context_t *context =
		(wireless_mlme_radio_context_t *)opaque;
	char *state_value = NULL;
	int api_result, saved_errno, status, enabled = 0;

	if (!is_on || !context->state_name)
		return EINVAL;

	/* The state cache is the same source used by is_radio_on_*(). */
	errno = 0;
	api_result = nvram_get_checked(context->state_name, &state_value);
	saved_errno = errno;
	status = wireless_radio_nvram_binary_flag_status(
		api_result, saved_errno, state_value, &enabled);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot snapshot %s MLME radio state (status=%d)",
			   context->band_name, status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}

	*is_on = enabled;
	return 0;
}

static int
wireless_mlme_radio_set_power(void *opaque, int is_on)
{
	wireless_mlme_radio_context_t *context =
		(wireless_mlme_radio_context_t *)opaque;
	int status, command_errno, error_status;

	/* Keep boards without a 5GHz radio on the legacy state-only path. */
	if (!context->ifname)
		return 0;
	errno = 0;
	status = doSystem("iwpriv %s set %s=%d",
			  context->ifname, "RadioOn", !!is_on);
	command_errno = errno;
	error_status = wireless_radio_command_error_status(status, command_errno);
	if (error_status != 0) {
		/* system() returns an encoded wait status for child failures. */
		errno = -error_status;
		logmessage(LOGNAME,
			   "%s RadioOn=%d failed (status=%d errno=%d)",
			   context->band_name, !!is_on, status, command_errno);
		rc_service_lifecycle_restore_errno(-error_status);
	}
	return error_status;
}

static int
wireless_mlme_radio_publish_state(void *opaque, int is_on)
{
	wireless_mlme_radio_context_t *context =
		(wireless_mlme_radio_context_t *)opaque;
	int status = context->publish_state(!!is_on);

	if (status != 0) {
		logmessage(LOGNAME,
			   "failed to publish %s MLME radio state %d (status=%d)",
			   context->band_name, !!is_on, status);
		rc_service_lifecycle_restore_errno(status);
	}
	return status;
}

static const wireless_radio_state_ops_t wireless_mlme_radio_ops = {
	wireless_mlme_radio_get_power,
	wireless_mlme_radio_set_power,
	wireless_mlme_radio_publish_state
};

static int
wireless_mlme_radio_apply(wireless_mlme_radio_context_t *context,
			  int led, int is_on)
{
	int status, rollback_status = 0;

	status = wireless_radio_state_transition(
		is_on, &wireless_mlme_radio_ops, context, &rollback_status);
	if (status != 0) {
		logmessage(LOGNAME,
			   "%s radio state transition failed (requested=%d, status=%d)",
			   context->band_name, !!is_on, status);
		if (rollback_status != 0)
			logmessage(LOGNAME,
				   "%s radio state rollback failed (status=%d)",
				   context->band_name, rollback_status);
		rc_service_lifecycle_restore_errno(-wireless_radio_normalize_error(status));
		return wireless_radio_normalize_error(status);
	}

	LED_CONTROL(led, is_on ? LED_ON : LED_OFF);
	return 0;
}

static int
mlme_radio_wl_apply(int is_on)
{
	wireless_mlme_radio_context_t context;

#if BOARD_HAS_5G_RADIO
	context.ifname = find_wlan_if_for_radio_control(1);
	if (!context.ifname)
		return -ENODEV;
#else
	context.ifname = NULL;
#endif
	context.band_name = "5GHz";
	context.state_name = "mlme_radio_wl";
	context.publish_state = mlme_state_wl;
	return wireless_mlme_radio_apply(&context, LED_SW5G, is_on);
}

#if defined(USE_RT3352_MII)
typedef struct wireless_inic_radio_context {
	const char *ifname;
} wireless_inic_radio_context_t;

static int
wireless_inic_radio_set_power(void *opaque, int is_on)
{
	wireless_inic_radio_context_t *context = (wireless_inic_radio_context_t *)opaque;
	int status;
	errno = 0;
	status = doSystem("iwpriv %s set %s=%d", context->ifname, "RadioOn", !!is_on);

	if (!wireless_radio_status_success(status)) {
		int error_status = wireless_radio_command_error_status(status, errno);

		errno = -error_status;
		logmessage(LOGNAME, "2.4GHz iNIC RadioOn=%d failed (status=%d)", !!is_on, status);
		rc_service_lifecycle_restore_errno(-error_status);
		return error_status;
	}
	return 0;
}

static int
wireless_inic_radio_set_isolation(void *opaque, int isolated)
{
	int status = phy_isolate_inic((unsigned int)!!isolated);

	(void)opaque;
	if (status != 0) {
		logmessage(LOGNAME, "2.4GHz iNIC isolation=%d failed (status=%d)", !!isolated, status);
		rc_service_lifecycle_restore_errno(-wireless_radio_normalize_error(status));
	}
	return status;
}

static int
wireless_inic_radio_prepare_on(void *opaque)
{
	wireless_inic_radio_context_t *context = (wireless_inic_radio_context_t *)opaque;
	char *txpower_value = NULL;
	int api_result, read_errno, read_status, configured_txpower;
	int i_val, status;

	/*
	 * The shared TxPower default is 100. Preserve an explicit zero as a valid
	 * minimum-power setting, but never expose the iNIC after a failed read.
	 */
	errno = 0;
	api_result = nvram_get_checked("rt_TxPower", &txpower_value);
	read_errno = errno;
	read_status = wireless_txpower_nvram_resolve(
		api_result, read_errno, txpower_value, &configured_txpower);
	if (read_status != 0) {
		logmessage(LOGNAME,
			   "cannot read 2.4GHz iNIC TxPower from NVRAM (status=%d)",
			   read_status);
		rc_service_lifecycle_restore_errno(read_status);
		return read_status;
	}

	i_val = configured_txpower;
	errno = 0;
	status = doSystem("iwpriv %s set %s=%d", context->ifname, "TxPower", i_val);
	if (!wireless_radio_status_success(status)) {
		int error_status = wireless_radio_command_error_status(status, errno);

		errno = -error_status;
		logmessage(LOGNAME, "2.4GHz iNIC TxPower=%d update failed (status=%d)", i_val, status);
		rc_service_lifecycle_restore_errno(-error_status);
		return error_status;
	}
	return 0;
}

static int
wireless_inic_radio_publish(void *opaque, int is_on)
{
	int status;

	(void)opaque;
	status = mlme_state_rt(!!is_on);
	if (status != 0) {
		logmessage(LOGNAME,
			   "failed to publish 2.4GHz iNIC radio state %d (status=%d)",
			   !!is_on, status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}
	LED_CONTROL(LED_SW2G, is_on ? LED_ON : LED_OFF);
	return 0;
}

static const wireless_inic_radio_ops_t wireless_inic_radio_ops = {
	wireless_inic_radio_set_power,
	wireless_inic_radio_set_isolation,
	wireless_inic_radio_prepare_on,
	wireless_inic_radio_publish
};
#endif

static int
mlme_radio_rt_apply(int is_on)
{
	const char *wifname;
#if defined(USE_RT3352_MII)
	wireless_inic_radio_context_t context;
#else
	wireless_mlme_radio_context_t context;
#endif

	wifname = find_wlan_if_for_radio_control(0);

	if (!wifname)
		return -ENODEV;

#if defined(USE_RT3352_MII)
	/*
	 * The iNIC switch port is a security boundary. Keep it isolated while
	 * changing radio power and publish MLME/LED state only after the switch
	 * confirms the requested isolation state.
	 */
	context.ifname = wifname;
	{
		int cleanup_status = 0;
		int status = wireless_inic_radio_transition_report_cleanup(
			is_on, &wireless_inic_radio_ops, &context, &cleanup_status);

		if (status != 0) {
			logmessage(LOGNAME,
				   "2.4GHz iNIC radio transition incomplete (requested=%d, status=%d, fail-closed cleanup=%d)",
				   !!is_on, status, cleanup_status);
			return wireless_radio_normalize_error(status);
		}
	}
	return 0;
#else
	context.ifname = wifname;
	context.band_name = "2.4GHz";
	context.state_name = "mlme_radio_rt";
	context.publish_state = mlme_state_rt;
	return wireless_mlme_radio_apply(&context, LED_SW2G, is_on);
#endif
}

void
mlme_radio_wl(int is_on)
{
	(void)mlme_radio_wl_apply(is_on);
}

void
mlme_radio_rt(int is_on)
{
	(void)mlme_radio_rt_apply(is_on);
}

int
get_mlme_radio_wl(void)
{
	return nvram_get_int("mlme_radio_wl");
}

int
get_mlme_radio_rt(void)
{
	return nvram_get_int("mlme_radio_rt");
}

int
get_enabled_radio_wl(void)
{
	return nvram_wlan_get_int(1, "radio_x");
}

int
get_enabled_radio_rt(void)
{
	return nvram_wlan_get_int(0, "radio_x");
}

int
get_enabled_guest_wl(void)
{
	return nvram_wlan_get_int(1, "guest_enable");
}

int
get_enabled_guest_rt(void)
{
	return nvram_wlan_get_int(0, "guest_enable");
}

int
get_mode_radio_wl(void)
{
	return nvram_wlan_get_int(1, "mode_x");
}

int
get_mode_radio_rt(void)
{
	return nvram_wlan_get_int(0, "mode_x");
}

int
is_apcli_wisp_wl(void)
{
	return nvram_wlan_get_int(1, "sta_wisp");
}

int
is_apcli_wisp_rt(void)
{
	return nvram_wlan_get_int(0, "sta_wisp");
}

int
get_apcli_sta_auto(int is_aband)
{
	int i_sta_auto = 0;

#if defined(USE_RT3352_MII)
	// iNIC not support ApCliAutoConnect
	if (is_aband)
#endif
		i_sta_auto = nvram_wlan_get_int(is_aband, "sta_auto");

	return i_sta_auto;
}

/*
 * AP-client identity is consumed by WAN recovery decisions. Read the mode,
 * radio, WISP selector and SSID through one NVRAM transaction so a concurrent
 * web apply cannot combine fields from different configuration generations.
 */
static int
wireless_apcli_snapshot_get(void *context, const char *param_name, char **value)
{
	if (!context || !param_name || !value) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_get((struct nvram_transaction *)context,
				     param_name, value);
}

static int
wireless_apcli_snapshot_int(struct nvram_transaction *transaction,
			    const char *param_name, int *value)
{
	char text[32] = {0};
	int status;

	status = rc_wan_nvram_copy_value(wireless_apcli_snapshot_get,
					 transaction, param_name, text,
					 sizeof(text));
	if (status != 0)
		return status;
	status = wireless_radio_nvram_int_status(1, 0, text, 0, value);
	if (status != 0)
		return status;
	if (strcmp(param_name, "wl_mode_x") == 0 ||
	    strcmp(param_name, "rt_mode_x") == 0)
		return wireless_radio_mode_x_resolve(0, *value, value);
	return 0;
}


static int
wireless_apcli_snapshot_binary_flag(struct nvram_transaction *transaction,
				    const char *param_name, int *enabled)
{
	char text[32] = {0};
	int status;

	if (!transaction || !param_name || !param_name[0] || !enabled)
		return EINVAL;
	*enabled = 0;
	status = rc_wan_nvram_copy_value(wireless_apcli_snapshot_get,
					 transaction, param_name, text,
					 sizeof(text));
	if (status != 0)
		return status;
	return wireless_radio_nvram_binary_flag_status(1, 0, text, enabled);
}

static int
wireless_guest_activation_snapshot_begin(void *context)
{
	if (!context)
		return EINVAL;
	errno = 0;
	if (nvram_transaction_begin((struct nvram_transaction *)context) != 0)
		return errno > 0 ? errno : EIO;
	return 0;
}

static int
wireless_guest_activation_snapshot_read_int(void *context,
					    const char *name, int *value)
{
	if (!context || !name || !value)
		return EINVAL;
	return wireless_apcli_snapshot_int(
		(struct nvram_transaction *)context, name, value);
}

static int
wireless_guest_activation_snapshot_end(void *context)
{
	if (!context)
		return EINVAL;
	errno = 0;
	if (nvram_transaction_end((struct nvram_transaction *)context) != 0)
		return errno > 0 ? errno : EIO;
	return 0;
}

typedef struct wireless_restart_start_snapshot_context {
	struct nvram_transaction transaction;
	int time_status;
	int weekday, hour, minute;
} wireless_restart_start_snapshot_context_t;

static int
wireless_restart_start_snapshot_begin(void *opaque)
{
	wireless_restart_start_snapshot_context_t *context =
		(wireless_restart_start_snapshot_context_t *)opaque;

	if (!context)
		return EINVAL;
	return wireless_guest_activation_snapshot_begin(&context->transaction);
}

static int
wireless_restart_start_snapshot_end(void *opaque)
{
	wireless_restart_start_snapshot_context_t *context =
		(wireless_restart_start_snapshot_context_t *)opaque;

	if (!context)
		return EINVAL;
	return wireless_guest_activation_snapshot_end(&context->transaction);
}

static int
wireless_restart_start_snapshot_read_mode(void *opaque, const char *name,
					  int *mode_x)
{
	wireless_restart_start_snapshot_context_t *context =
		(wireless_restart_start_snapshot_context_t *)opaque;

	if (!context || !name || !mode_x)
		return EINVAL;
	return wireless_apcli_snapshot_int(
		&context->transaction, name, mode_x);
}

static int
wireless_restart_start_snapshot_read_ap_mode(void *opaque, int *is_ap_mode)
{
	wireless_restart_start_snapshot_context_t *context =
		(wireless_restart_start_snapshot_context_t *)opaque;
	char *wan_route_value = NULL;
	int api_result, saved_errno;

	if (!context || !is_ap_mode)
		return EINVAL;
	errno = 0;
	api_result = nvram_transaction_get(
		&context->transaction, "wan_route_x", &wan_route_value);
	saved_errno = errno;
	return rc_ap_mode_read_status(
		api_result, saved_errno, wan_route_value, is_ap_mode);
}

static int
wireless_radio_schedule_read_value(struct nvram_transaction *transaction,
				   const char *name, char *buffer,
				   size_t buffer_size);

static int
wireless_restart_start_snapshot_read_radio_target(void *opaque, int is_5g,
						  int *radio_on)
{
	wireless_restart_start_snapshot_context_t *context =
		(wireless_restart_start_snapshot_context_t *)opaque;
	const char *radio_key, *date_key, *weekday_key, *weekend_key;
	char date[8] = {0}, weekday_time[9] = {0}, weekend_time[9] = {0};
	int enabled = 0, schedule_allowed, status;
	if (!context || !radio_on || (is_5g != 0 && is_5g != 1))
		return EINVAL;
	*radio_on = 0;
#if !BOARD_HAS_5G_RADIO
	if (is_5g)
		return 0;
#endif
	radio_key = is_5g ? "wl_radio_x" : "rt_radio_x";
	date_key = is_5g ? "wl_radio_date_x" : "rt_radio_date_x";
	weekday_key = is_5g ? "wl_radio_time_x" : "rt_radio_time_x";
	weekend_key = is_5g ? "wl_radio_time2_x" : "rt_radio_time2_x";

	status = wireless_apcli_snapshot_binary_flag(&context->transaction, radio_key, &enabled);
	if (status != 0 || !enabled)
		return status;

	status = wireless_radio_schedule_read_value(
		&context->transaction, date_key, date, sizeof(date));
	if (status == 0)
		status = wireless_radio_schedule_read_value(
			&context->transaction, weekday_key, weekday_time,
			sizeof(weekday_time));
	if (status == 0)
		status = wireless_radio_schedule_read_value(
			&context->transaction, weekend_key, weekend_time,
			sizeof(weekend_time));
	if (status == 0)
		status = wireless_guest_schedule_config_status(
			date, weekday_time, weekend_time);
	if (status != 0)
		return status;

	if (context->time_status != 0)
		return context->time_status;
	schedule_allowed = wireless_guest_schedule_time_allowed(
		date, weekday_time, weekend_time, context->weekday,
		context->hour, context->minute);
	*radio_on = !!schedule_allowed;
	return 0;
}

static int
wireless_restart_start_snapshot_read_apcli(
	void *context, int is_5g, int radio_on, int check_ap_mode,
	int mode_snapshot, int is_ap_mode,
	wireless_restart_apcli_start_snapshot_t *snapshot);

static int
wireless_restart_start_snapshot_status(
	int resolve_wl_radio_target, int resolve_rt_radio_target,
	int *wl_radio_on, int *rt_radio_on,
	int *wl_mode_x, int *rt_mode_x, int *is_ap_mode,
	wireless_restart_apcli_start_snapshot_t *wl_apcli_snapshot,
	wireless_restart_apcli_start_snapshot_t *rt_apcli_snapshot)
{
	static const wireless_restart_start_snapshot_ops_t operations = {
		wireless_restart_start_snapshot_begin,
		wireless_restart_start_snapshot_read_mode,
		wireless_restart_start_snapshot_read_ap_mode,
		wireless_restart_start_snapshot_read_radio_target,
		wireless_restart_start_snapshot_read_apcli,
		wireless_restart_start_snapshot_end
	};
	wireless_restart_start_snapshot_context_t context;
	time_t now;
	struct tm *local_time;

	memset(&context, 0, sizeof(context));
	if (resolve_wl_radio_target || resolve_rt_radio_target) {
		errno = 0;
		if (time(&now) == (time_t)-1) {
			context.time_status = errno > 0 ? errno : EIO;
		} else {
			errno = 0;
			local_time = localtime(&now);
			if (!local_time) {
				context.time_status = errno > 0 ? errno : EIO;
			} else {
				context.weekday = local_time->tm_wday;
				context.hour = local_time->tm_hour;
				context.minute = local_time->tm_min;
			}
		}
	}

	return wireless_restart_start_snapshot_read(
		&operations, &context,
#if BOARD_HAS_5G_RADIO
		1,
#else
		0,
#endif
		resolve_wl_radio_target, resolve_rt_radio_target,
		wl_radio_on, rt_radio_on,
#if defined(USE_RT3352_MII)
		0,
#else
		1,
#endif
		wl_mode_x, rt_mode_x, is_ap_mode,
		wl_apcli_snapshot, rt_apcli_snapshot);
}

static int
wireless_guest_activation_snapshot_read_ap_mode(void *context, int *is_ap_mode)
{
	struct nvram_transaction *transaction =
		(struct nvram_transaction *)context;
	char *route_mode = NULL;
	int api_result, saved_errno;

	if (!transaction || !is_ap_mode)
		return EINVAL;
	*is_ap_mode = 0;
	errno = 0;
	api_result = nvram_transaction_get(transaction, "wan_route_x", &route_mode);
	saved_errno = errno;
	return rc_ap_mode_read_status(api_result, saved_errno, route_mode,
				      is_ap_mode);
}

static int
wireless_guest_activation_snapshot_status_internal(
	int is_5g, int include_ap_mode, int *radio_on, int *mode_x,
	int *is_ap_mode)
{
	static const wireless_guest_activation_snapshot_ops_t ops = {
		wireless_guest_activation_snapshot_begin,
		wireless_guest_activation_snapshot_read_int,
		wireless_guest_activation_snapshot_read_ap_mode,
		wireless_guest_activation_snapshot_end
	};
	struct nvram_transaction transaction;

	return wireless_guest_activation_snapshot_read_extended_with(
		&ops, &transaction, is_5g, include_ap_mode,
		radio_on, mode_x, is_ap_mode);
}

static int
wireless_guest_activation_snapshot_status(int is_5g, int *radio_on,
					  int *mode_x)
{
	return wireless_guest_activation_snapshot_status_internal(
		is_5g, 0, radio_on, mode_x, NULL);
}

#if defined(USE_RT3352_MII)
static int
wireless_guest_activation_snapshot_status_with_ap_mode(
	int is_5g, int *radio_on, int *mode_x, int *is_ap_mode)
{
	return wireless_guest_activation_snapshot_status_internal(
		is_5g, 1, radio_on, mode_x, is_ap_mode);
}
#endif

static int
wireless_apcli_snapshot_text(struct nvram_transaction *transaction,
			     const char *param_name, char *value,
			     size_t value_size)
{
	return rc_wan_nvram_copy_value(wireless_apcli_snapshot_get,
				       transaction, param_name, value,
				       value_size);
}

static int
wireless_apcli_reconnect_snapshot_status(int is_5g, int check_sta_auto,
					 int *mode_x, int *sta_auto)
{
	struct nvram_transaction transaction;
	const char *mode_key, *sta_auto_key;
	int mode_value = 0, sta_auto_value = 0;
	int mode_status, sta_auto_status = 0;
	int end_status = 0, status;

	if (!mode_x || !sta_auto || (is_5g != 0 && is_5g != 1) ||
	    (check_sta_auto != 0 && check_sta_auto != 1))
		return EINVAL;
	*mode_x = 0;
	*sta_auto = 0;

	mode_key = is_5g ? "wl_mode_x" : "rt_mode_x";
	sta_auto_key = is_5g ? "wl_sta_auto" : "rt_sta_auto";

	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}

	mode_status = wireless_apcli_snapshot_int(
		&transaction, mode_key, &mode_value);
	if (mode_status == 0 && (mode_value == 3 || mode_value == 4) &&
	    check_sta_auto)
		sta_auto_status = wireless_apcli_snapshot_binary_flag(
			&transaction, sta_auto_key, &sta_auto_value);

	/* Preserve the first read error; close failure invalidates success. */
	errno = 0;
	if (nvram_transaction_end(&transaction) != 0)
		end_status = errno > 0 ? errno : EIO;

	status = wireless_apcli_reconnect_snapshot_resolve(
		mode_status, mode_value, sta_auto_status, sta_auto_value,
		check_sta_auto, mode_x, sta_auto);
	if (status == 0 && end_status != 0)
		status = end_status;
	if (status != 0)
		goto failed;

	return 0;

failed:
	*mode_x = 0;
	*sta_auto = 0;
	errno = status;
	return status;
}

/*
 * Read AP-client selectors while the enclosing restart transaction is still
 * open. The band mode and global AP/router selector are arguments from that
 * same generation; this callback must not begin another NVRAM transaction.
 */
static int
wireless_restart_start_snapshot_read_apcli(
	void *opaque, int is_5g, int radio_on, int check_ap_mode,
	int mode_snapshot, int is_ap_mode,
	wireless_restart_apcli_start_snapshot_t *snapshot)
{
	wireless_restart_start_snapshot_context_t *context =
		(wireless_restart_start_snapshot_context_t *)opaque;
	struct nvram_transaction *transaction =
		context ? &context->transaction : NULL;
	const char *ssid_key, *wisp_key, *sta_auto_key;
	const char *route_mode = is_ap_mode ? "IP_Bridged" : "IP_Routed";
	char ssid[128] = {0};
	int mode_value = 0, wisp_enabled = 0, sta_auto_value = 0;
	int ssid_status = 0, wisp_status = 0, sta_auto_status = 0;
	int ssid_present = 0, status;
	int resolved_mode = 0, ssid_configured = 0, is_wisp = 0;
	int resolved_ap_mode = 0, resolved_sta_auto = 0;

	if (!transaction || !snapshot ||
	    (is_5g != 0 && is_5g != 1) ||
	    (radio_on != 0 && radio_on != 1) ||
	    (check_ap_mode != 0 && check_ap_mode != 1) ||
	    (is_ap_mode != 0 && is_ap_mode != 1))
		return EINVAL;
	wireless_restart_apcli_start_snapshot_reset(snapshot);

	status = wireless_radio_mode_x_resolve(0, mode_snapshot, &mode_value);
	if (status != 0)
		return status;

	ssid_key = is_5g ? "wl_sta_ssid" : "rt_sta_ssid";
	wisp_key = is_5g ? "wl_sta_wisp" : "rt_sta_wisp";
	sta_auto_key = is_5g ? "wl_sta_auto" : "rt_sta_auto";

	if (radio_on && (mode_value == 3 || mode_value == 4)) {
		ssid_status = wireless_apcli_snapshot_text(
			transaction, ssid_key, ssid, sizeof(ssid));
		if (ssid_status == 0) {
			ssid_present = (ssid[0] != '\0');
			if (ssid_present) {
				wisp_status = wireless_apcli_snapshot_binary_flag(
					transaction, wisp_key, &wisp_enabled);
				if (wisp_status == 0 && check_ap_mode)
					sta_auto_status = wireless_apcli_snapshot_binary_flag(
						transaction, sta_auto_key, &sta_auto_value);
			}
		}
	}

	status = wireless_apcli_start_snapshot_resolve(
		0, mode_value, radio_on, ssid_status, ssid_present,
		wisp_status, wisp_enabled, sta_auto_status, sta_auto_value,
		0, route_mode, check_ap_mode, &resolved_mode,
		&ssid_configured, &is_wisp, &resolved_ap_mode,
		&resolved_sta_auto);
	if (status != 0)
		return status;

	snapshot->valid = 1;
	snapshot->mode_x = resolved_mode;
	snapshot->ssid_configured = ssid_configured;
	snapshot->is_wisp = is_wisp;
	snapshot->is_ap_mode = resolved_ap_mode;
	snapshot->sta_auto = resolved_sta_auto;
	return 0;
}

/*
 * Read the AP-client mode, SSID and WISP selector from one NVRAM generation.
 * The bridge decision must not combine a mode from one WebUI apply with an
 * SSID/WISP pair from another generation.
 */
static int
wireless_apcli_start_snapshot_status(int is_5g, int radio_on,
				     int check_ap_mode,
				     int mode_snapshot_valid, int mode_snapshot,
				     int *mode_x, int *ssid_configured,
				     int *is_wisp, int *is_ap_mode,
				     int *sta_auto)
{
	struct nvram_transaction transaction;
	const char *mode_key, *ssid_key, *wisp_key, *sta_auto_key;
	const char *route_mode_key = "wan_route_x";
	char ssid[128] = {0};
	char route_mode[32] = {0};
	int mode_value = 0, wisp_enabled = 0, sta_auto_value = 0;
	int mode_status, ssid_status = 0, wisp_status = 0;
	int sta_auto_status = 0, ap_mode_status = 0;
	int ssid_present = 0, end_status = 0, status;

	if (!mode_x || !ssid_configured || !is_wisp || !is_ap_mode ||
	    !sta_auto || (is_5g != 0 && is_5g != 1) ||
	    (check_ap_mode != 0 && check_ap_mode != 1) ||
	    (mode_snapshot_valid != 0 && mode_snapshot_valid != 1))
		return EINVAL;
	*mode_x = 0;
	*ssid_configured = 0;
	*is_wisp = 0;
	*is_ap_mode = 0;
	*sta_auto = 0;
	if (radio_on != 0 && radio_on != 1) {
		status = EINVAL;
		goto failed;
	}

	mode_key = is_5g ? "wl_mode_x" : "rt_mode_x";
	ssid_key = is_5g ? "wl_sta_ssid" : "rt_sta_ssid";
	wisp_key = is_5g ? "wl_sta_wisp" : "rt_sta_wisp";
	sta_auto_key = is_5g ? "wl_sta_auto" : "rt_sta_auto";

	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}

	if (mode_snapshot_valid)
		mode_status = wireless_radio_mode_x_resolve(
			0, mode_snapshot, &mode_value);
	else
		mode_status = wireless_apcli_snapshot_int(
			&transaction, mode_key, &mode_value);
	if (mode_status == 0 && radio_on &&
	    (mode_value == 3 || mode_value == 4)) {
		ssid_status = wireless_apcli_snapshot_text(
			&transaction, ssid_key, ssid, sizeof(ssid));
		if (ssid_status == 0) {
			ssid_present = (ssid[0] != '\0');
			if (ssid_present) {
				wisp_status = wireless_apcli_snapshot_binary_flag(
					&transaction, wisp_key, &wisp_enabled);
				if (wisp_status == 0 && check_ap_mode) {
					sta_auto_status = wireless_apcli_snapshot_binary_flag(
						&transaction, sta_auto_key, &sta_auto_value);
					if (sta_auto_status == 0 && wisp_enabled)
						ap_mode_status = wireless_apcli_snapshot_text(
							&transaction, route_mode_key,
							route_mode, sizeof(route_mode));
				}
			}
		}
	}

	/* Preserve the first read error; close failure invalidates success. */
	errno = 0;
	if (nvram_transaction_end(&transaction) != 0)
		end_status = errno > 0 ? errno : EIO;

	status = wireless_apcli_start_snapshot_resolve(
		mode_status, mode_value, radio_on, ssid_status, ssid_present,
		wisp_status, wisp_enabled, sta_auto_status, sta_auto_value,
		ap_mode_status, route_mode, check_ap_mode, mode_x,
		ssid_configured, is_wisp, is_ap_mode, sta_auto);
	if (status == 0 && end_status != 0)
		status = end_status;
	if (status != 0)
		goto failed;

	return 0;

failed:
	*mode_x = 0;
	*ssid_configured = 0;
	*is_wisp = 0;
	*is_ap_mode = 0;
	*sta_auto = 0;
	errno = status;
	return status;
}

/*
 * WDS mode, apply and count form one startup decision. Read them through the
 * same NVRAM transaction so a concurrent WebUI commit cannot mix the old
 * radio mode with a new WDS count (or vice versa).
 */
static int
wireless_wds_start_snapshot_status(int is_5g, int radio_on,
				   int mode_snapshot_valid, int mode_snapshot,
                                   int *mode_x, int *wds_count)
{
	struct nvram_transaction transaction;
	const char *mode_key, *apply_key, *count_key;
	int mode_value = 0, apply_value = 0, count_value = 4;
	int mode_status = 0, apply_status = 0, count_status = 0;
	int end_status = 0, status;

	if (!mode_x || !wds_count)
		return EINVAL;
	*mode_x = 0;
	*wds_count = 0;
	if ((is_5g != 0 && is_5g != 1) ||
	    (radio_on != 0 && radio_on != 1) ||
	    (mode_snapshot_valid != 0 && mode_snapshot_valid != 1)) {
		errno = EINVAL;
		return EINVAL;
	}

	mode_key = is_5g ? "wl_mode_x" : "rt_mode_x";
	apply_key = is_5g ? "wl_wdsapply_x" : "rt_wdsapply_x";
	count_key = is_5g ? "wl_wdsnum_x" : "rt_wdsnum_x";
	if (mode_snapshot_valid) {
		status = wireless_radio_mode_x_resolve(
			0, mode_snapshot, &mode_value);
		if (status != 0) {
			errno = status;
			return status;
		}
	}

	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}

	if (!mode_snapshot_valid)
		mode_status = wireless_apcli_snapshot_int(
			&transaction, mode_key, &mode_value);
	if (mode_status == 0 && radio_on &&
	    (mode_value == 1 || mode_value == 2)) {
		apply_status = wireless_apcli_snapshot_int(
			&transaction, apply_key, &apply_value);
		if (apply_status == 0 && apply_value == 1)
			count_status = wireless_apcli_snapshot_int(
				&transaction, count_key, &count_value);
	}

	/* A close failure invalidates an otherwise successful snapshot. */
	errno = 0;
	if (nvram_transaction_end(&transaction) != 0)
		end_status = errno > 0 ? errno : EIO;

	status = wireless_radio_wds_start_snapshot_resolve(
		mode_status, mode_value, radio_on, apply_status, apply_value,
		count_status, count_value, mode_x, wds_count);
	if (status == 0 && end_status != 0)
		status = end_status;
	if (status != 0)
		goto failed;

	return 0;

failed:
	*mode_x = 0;
	*wds_count = 0;
	errno = status;
	return status;
}



/*
 * Resolve the configured AP-client WISP identity, not its current radio
 * power. Manual radio changes persist wl_radio_x/rt_radio_x before the
 * restart callback runs; using that target here would erase the selected
 * WISP identity and route a disable through full_restart_wan()/start_wan().
 */
static int
wireless_apcli_wisp_band_status(struct nvram_transaction *transaction,
				int is_5g, int *is_wisp)
{
	const char *mode_key, *wisp_key, *ssid_key;
	char ssid[128] = {0};
	int mode_status, mode_x = 0;
	int wisp_status = 0, wisp_enabled = 0;
	int ssid_status = 0, ssid_present = 0;

	if (!transaction || !is_wisp || (is_5g != 0 && is_5g != 1))
		return EINVAL;
	*is_wisp = 0;
	mode_key = is_5g ? "wl_mode_x" : "rt_mode_x";
	wisp_key = is_5g ? "wl_sta_wisp" : "rt_sta_wisp";
	ssid_key = is_5g ? "wl_sta_ssid" : "rt_sta_ssid";

	mode_status = wireless_apcli_snapshot_int(
		transaction, mode_key, &mode_x);
	if (mode_status == 0 && (mode_x == 3 || mode_x == 4)) {
		wisp_status = wireless_apcli_snapshot_binary_flag(
			transaction, wisp_key, &wisp_enabled);
		if (wisp_status == 0 && wisp_enabled) {
			ssid_status = wireless_apcli_snapshot_text(
				transaction, ssid_key, ssid, sizeof(ssid));
			if (ssid_status == 0)
				ssid_present = (ssid[0] != '\0');
		}
	}

	return wireless_apcli_wisp_config_resolve(
		mode_status, mode_x, wisp_status, wisp_enabled,
		ssid_status, ssid_present, is_wisp);
}

/*
 * Resolve an ACTIVE AP-client WISP for reassociation and modem-selection
 * callers. Configured identity is resolved separately so a radio-off target
 * cannot erase the WISP WAN identity during radio restart reconciliation.
 */
static int
wireless_apcli_wisp_active_band_status(struct nvram_transaction *transaction,
                                       int is_5g, int *is_wisp)
{
	const char *mode_key, *radio_key, *wisp_key, *ssid_key;
	char ssid[128] = {0};
	int mode_status, mode_x = 0;
	int radio_status = 0, radio_enabled = 0;
	int wisp_status = 0, wisp_enabled = 0;
	int ssid_status = 0, ssid_present = 0;

	if (!transaction || !is_wisp || (is_5g != 0 && is_5g != 1))
		return EINVAL;
	*is_wisp = 0;
	mode_key = is_5g ? "wl_mode_x" : "rt_mode_x";
	radio_key = is_5g ? "wl_radio_x" : "rt_radio_x";
	wisp_key = is_5g ? "wl_sta_wisp" : "rt_sta_wisp";
	ssid_key = is_5g ? "wl_sta_ssid" : "rt_sta_ssid";

	mode_status = wireless_apcli_snapshot_int(
		transaction, mode_key, &mode_x);
	if (mode_status == 0 && (mode_x == 3 || mode_x == 4)) {
		radio_status = wireless_apcli_snapshot_binary_flag(transaction, radio_key, &radio_enabled);
		if (radio_status == 0 && radio_enabled) {
			wisp_status = wireless_apcli_snapshot_binary_flag(
				transaction, wisp_key, &wisp_enabled);
			if (wisp_status == 0 && wisp_enabled) {
				ssid_status = wireless_apcli_snapshot_text(
					transaction, ssid_key, ssid, sizeof(ssid));
				if (ssid_status == 0)
					ssid_present = (ssid[0] != '\0');
			}
		}
	}

	return wireless_apcli_wisp_active_resolve(
		mode_status, mode_x, radio_status, radio_enabled,
		wisp_status, wisp_enabled, ssid_status, ssid_present,
		is_wisp);
}

/*
 * Resolve the WISP uplink selector from an already-open NVRAM generation.
 * The WAN interface name and this identity must be read from the same
 * generation before comparing them during a radio restart.
 */
static int
wireless_apcli_wisp_snapshot_status(struct nvram_transaction *transaction,
                                    const char **p_wisp_ifname)
{
	int status = 0;
#if !defined(USE_RT3352_MII) || BOARD_HAS_5G_RADIO
	int is_wisp = 0;
#endif

	if (!transaction || !p_wisp_ifname)
		return EINVAL;
	*p_wisp_ifname = NULL;
#if !defined(USE_RT3352_MII)
	status = wireless_apcli_wisp_band_status(transaction, 0, &is_wisp);
	if (status == 0 && is_wisp)
		*p_wisp_ifname = IFNAME_2G_APCLI;
#endif
#if BOARD_HAS_5G_RADIO
	if (status == 0 && !*p_wisp_ifname) {
		is_wisp = 0;
		status = wireless_apcli_wisp_band_status(transaction, 1, &is_wisp);
		if (status == 0 && is_wisp)
			*p_wisp_ifname = IFNAME_5G_APCLI;
	}
#endif
	if (status != 0)
		*p_wisp_ifname = NULL;
	return status;
}

/*
 * Resolve active (radio-enabled) WISP bands inside the caller's NVRAM
 * generation. This is distinct from the configured-identity snapshot used to
 * decide how WAN must be torn down after a radio disable.
 */
static int
wireless_apcli_wisp_active_snapshot_status(struct nvram_transaction *transaction,
                                           const char **p_wisp_ifname)
{
	int status = 0;
#if !defined(USE_RT3352_MII) || BOARD_HAS_5G_RADIO
	int is_wisp = 0;
#endif

	if (!transaction || !p_wisp_ifname)
		return EINVAL;
	*p_wisp_ifname = NULL;
#if !defined(USE_RT3352_MII)
	status = wireless_apcli_wisp_active_band_status(
		transaction, 0, &is_wisp);
	if (status == 0 && is_wisp)
		*p_wisp_ifname = IFNAME_2G_APCLI;
#endif
#if BOARD_HAS_5G_RADIO
	if (status == 0 && !*p_wisp_ifname) {
		is_wisp = 0;
		status = wireless_apcli_wisp_active_band_status(
			transaction, 1, &is_wisp);
		if (status == 0 && is_wisp)
			*p_wisp_ifname = IFNAME_5G_APCLI;
	}
#endif
	if (status != 0)
		*p_wisp_ifname = NULL;
	return status;
}

static int
wireless_apcli_wan_snapshot_begin(void *context)
{
    if (!context) { errno = EINVAL; return -1; }
    return nvram_transaction_begin((struct nvram_transaction *)context);
}

static int
wireless_apcli_wan_snapshot_read_mode(void *context, int *is_ap_mode)
{
    struct nvram_transaction *transaction = (struct nvram_transaction *)context;
    char *mode_value = NULL;
    int api_result, saved_errno;

    if (!transaction || !is_ap_mode) return EINVAL;
    errno = 0;
    api_result = nvram_transaction_get(transaction, "wan_route_x", &mode_value);
    saved_errno = errno;
    return rc_ap_mode_read_status(api_result, saved_errno, mode_value, is_ap_mode);
}

static int
wireless_apcli_wan_snapshot_read_wisp(void *context, const char **p_wisp_ifname)
{
    if (!context || !p_wisp_ifname) return EINVAL;
    return wireless_apcli_wisp_snapshot_status((struct nvram_transaction *)context, p_wisp_ifname);
}

static int
wireless_apcli_wan_snapshot_read_man(void *context, char *man_ifname, size_t man_ifname_size)
{
    if (!context) return EINVAL;
    return wireless_apcli_snapshot_text((struct nvram_transaction *)context,
                                        "wan0_ifname", man_ifname, man_ifname_size);
}

static int
wireless_apcli_wan_snapshot_end(void *context)
{
    if (!context) { errno = EINVAL; return -1; }
    return nvram_transaction_end((struct nvram_transaction *)context);
}

static const wireless_restart_apcli_snapshot_ops_t wireless_apcli_wan_snapshot_ops = {
    wireless_apcli_wan_snapshot_begin,
    wireless_apcli_wan_snapshot_read_mode,
    wireless_apcli_wan_snapshot_read_wisp,
    wireless_apcli_wan_snapshot_read_man,
    wireless_apcli_wan_snapshot_end
};

static int
get_apcli_wan_snapshot_status_internal(int include_man_without_wisp,
                                       char *man_ifname, size_t man_ifname_size,
                                       const char **p_wisp_ifname, int *is_ap_mode)
{
    struct nvram_transaction transaction;

    return wireless_restart_apcli_wan_snapshot_read(
        &wireless_apcli_wan_snapshot_ops, &transaction, include_man_without_wisp,
        is_ap_mode, man_ifname, man_ifname_size, p_wisp_ifname);
}

int
get_apcli_wan_snapshot_status(int include_man_without_wisp,
                              char *man_ifname, size_t man_ifname_size,
                              const char **p_wisp_ifname)
{
    return get_apcli_wan_snapshot_status_internal(
        include_man_without_wisp, man_ifname, man_ifname_size, p_wisp_ifname, NULL);
}

int
get_apcli_wan_snapshot_with_mode_status(int include_man_without_wisp,
                                        char *man_ifname, size_t man_ifname_size,
                                        const char **p_wisp_ifname, int *is_ap_mode)
{
    if (!is_ap_mode) return EINVAL;
    return get_apcli_wan_snapshot_status_internal(
        include_man_without_wisp, man_ifname, man_ifname_size, p_wisp_ifname, is_ap_mode);
}
int
get_apcli_wisp_ifname_status(const char **p_wisp_ifname)
{
#if !defined(USE_RT3352_MII) || BOARD_HAS_5G_RADIO
	struct nvram_transaction transaction;
	int status = 0, end_status;
#endif

	if (!p_wisp_ifname)
		return EINVAL;
	*p_wisp_ifname = NULL;

#if !defined(USE_RT3352_MII) || BOARD_HAS_5G_RADIO
	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0) {
		status = errno > 0 ? errno : EIO;
		goto read_failed;
	}
	status = wireless_apcli_wisp_active_snapshot_status(&transaction, p_wisp_ifname);

	/* A failed close invalidates the complete result, including a match. */
	errno = 0;
	if (nvram_transaction_end(&transaction) != 0) {
		end_status = errno > 0 ? errno : EIO;
		if (status == 0)
			status = end_status;
	}
	if (status != 0)
		goto read_failed;
	return 0;

read_failed:
	*p_wisp_ifname = NULL;
	errno = status;
	return status;
#else
	return 0;
#endif
}

char *
get_apcli_wisp_ifname(void)
{
	const char *wisp_ifname = NULL;
	int status = get_apcli_wisp_ifname_status(&wisp_ifname);

	if (status != 0) {
		errno = status;
		return NULL;
	}
	return (char *)wisp_ifname;
}

static int
check_apcli_wan_reconcile(int is_5g, int radio_on, int peer_restarted,
                          int peer_radio_on, int primary_startup_succeeded,
                          int peer_startup_succeeded)
{
	int man_id, wisp_id, wan_action;
	int status = 0, is_ap_mode = 0, ifname_status;
	int operation_errno;
	char man_ifname[16], man_ifname_nvram[16];
	const char *wisp_ifname;

	/*
	 * Mode, configured WISP band and MAN interface must belong to one
	 * NVRAM generation. A separate mode read could cross a WebUI apply.
	 */
	errno = 0;
	ifname_status = get_apcli_wan_snapshot_with_mode_status(
		1, man_ifname_nvram, sizeof(man_ifname_nvram), &wisp_ifname, &is_ap_mode);
	operation_errno = errno;
	if (ifname_status != 0) {
		operation_errno = wireless_restart_failure_errno(
			ifname_status, operation_errno);
		logmessage(LOGNAME,
			   "cannot decide AP-client WAN recovery without one consistent mode/MAN/WISP snapshot (status=%d)",
			   ifname_status);
		rc_service_lifecycle_restore_errno(operation_errno);
		return ifname_status;
	}
	if (is_ap_mode)
		return 0;
	if (man_ifname_nvram[0]) {
		errno = 0;
		ifname_status = wan_ifname_copy(
			man_ifname, sizeof(man_ifname), man_ifname_nvram);
		operation_errno = errno;
		if (ifname_status != 0) {
			operation_errno = wireless_restart_failure_errno(
				ifname_status, operation_errno);
			logmessage(LOGNAME,
				   "cannot decide AP-client WAN recovery from an invalid interface name (status=%d)",
				   ifname_status);
			rc_service_lifecycle_restore_errno(operation_errno);
			return ifname_status;
		}
	} else {
		man_ifname[0] = '\0';
	}

	man_id = -1;
	if (strcmp(man_ifname, IFNAME_2G_APCLI) == 0)
		man_id = 0;
#if BOARD_HAS_5G_RADIO
	else if (strcmp(man_ifname, IFNAME_5G_APCLI) == 0)
		man_id = 1;
#endif

	wisp_id = -1;
	if (wisp_ifname) {
		if (strcmp(wisp_ifname, IFNAME_2G_APCLI) == 0)
			wisp_id = 0;
#if BOARD_HAS_5G_RADIO
		else if (strcmp(wisp_ifname, IFNAME_5G_APCLI) == 0)
			wisp_id = 1;
#endif
	}

	wan_action = wireless_restart_apcli_wan_transition_action(
		is_5g, radio_on, wisp_id, peer_restarted, peer_radio_on,
		primary_startup_succeeded, peer_startup_succeeded);
	errno = 0;
	if (man_id == wisp_id &&
	    wan_action == WIRELESS_RESTART_APCLI_WAN_STOP) {
		/*
		 * Do not leave PPP/DHCP running against an AP-client interface that
		 * was intentionally disabled or failed to come back during restart.
		 */
		status = stop_wan();
	} else if (man_id != wisp_id) {
		/* MAN interface changed, need full restart WAN. */
		status = full_restart_wan();
	} else if (wan_action == WIRELESS_RESTART_APCLI_WAN_RECONNECT) {
		/*
		 * A DBDC configuration reload can cycle both APCLI interfaces.
		 * Reconnect only after the selected radio completed startup.
		 */
		status = try_wan_reconnect(1, 0);
	}
	operation_errno = errno;

	if (status != 0) {
		operation_errno = wireless_restart_failure_errno(status, operation_errno);
		logmessage(LOGNAME,
			   "WAN recovery after %s AP-client radio restart failed (status=%d)",
			   is_5g ? "5GHz" : "2.4GHz", status);
		rc_service_lifecycle_restore_errno(operation_errno);
	}
	return status;
}

static int
check_apcli_wan(int is_5g, int radio_on, int peer_restarted, int peer_radio_on)
{
	return check_apcli_wan_reconcile(
		is_5g, radio_on, peer_restarted, peer_radio_on, 1, 1);
}

static inline int
wif_control_m2u(int is_aband, const char *wifname)
{
#if !defined(USE_IGMP_SNOOP)
	const char *nvram_key = is_aband ? "wl_IgmpSnEnable" : "rt_IgmpSnEnable";
	int i_m2u = 0;
	int read_status;

	read_status = wireless_nvram_get_int_status(nvram_key, &i_m2u);
	if (read_status != 0) {
		errno = read_status;
		logmessage(LOGNAME,
			   "cannot read %s multicast-to-unicast setting (status=%d)",
			   is_aband ? "5GHz" : "2.4GHz", read_status);
		return -read_status;
	}

	return brport_set_m2u(wifname, !!i_m2u);
#else
	return 0;
#endif
}

/* Read a schedule string from the caller's checked NVRAM snapshot. */
static int
wireless_guest_schedule_read_value(struct nvram_transaction *transaction,
                                   const char *name, char *buffer,
                                   size_t buffer_size)
{
	if (!transaction || !name || !name[0] || !buffer || buffer_size == 0)
		return EINVAL;
	return wireless_apcli_snapshot_text(transaction, name, buffer, buffer_size);
}

/*
 * Resolve a guest AP schedule from one NVRAM generation. The enable flag and
 * its date/time windows must never be combined across concurrent WebUI applies.
 * Missing enable keys retain the legacy disabled default; read/close failures
 * are returned before any scheduler decision can be published.
 */
static int
wireless_guest_allowed_checked(int is_5g, int *allowed)
{
	struct nvram_transaction transaction;
	char enabled_value[32] = {0};
	const char *enabled_key, *date_key, *weekday_key, *weekend_key;
	char date[8] = {0}, weekday_time[9] = {0}, weekend_time[9] = {0};
	int enabled = 0, enable_status, schedule_status = 0, schedule_allowed = 0;
	int end_status = 0, read_status, snapshot_status, key_status;
	time_t now;
	struct tm *local_time;

	if (!allowed)
		return EINVAL;
	*allowed = 0;
	key_status = wireless_guest_schedule_band_keys(
		is_5g, &enabled_key, &date_key, &weekday_key, &weekend_key);
	if (key_status != 0)
		return key_status;

	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0) {
		snapshot_status = errno > 0 ? errno : EIO;
		return wireless_guest_schedule_resolve(
			snapshot_status, 0, 0, 0, allowed);
	}

	/* The checked getter copies into caller storage while the transaction is held. */
	enable_status = rc_wan_nvram_copy_value(
		wireless_apcli_snapshot_get, &transaction, enabled_key,
		enabled_value, sizeof(enabled_value));
	if (enable_status == 0)
		enable_status = wireless_radio_nvram_flag_status(
			1, 0, enabled_value, &enabled);
	if (enable_status == 0 && enabled) {
		schedule_status = wireless_guest_schedule_read_value(
			&transaction, date_key, date, sizeof(date));
		if (schedule_status == 0)
			schedule_status = wireless_guest_schedule_read_value(
				&transaction, weekday_key, weekday_time,
				sizeof(weekday_time));
		if (schedule_status == 0)
			schedule_status = wireless_guest_schedule_read_value(
				&transaction, weekend_key, weekend_time,
				sizeof(weekend_time));
		if (schedule_status == 0)
			schedule_status = wireless_guest_schedule_config_status(
				date, weekday_time, weekend_time);
	}

	read_status = enable_status != 0 ? enable_status :
		(enabled ? schedule_status : 0);
	errno = 0;
	if (nvram_transaction_end(&transaction) != 0)
		end_status = errno > 0 ? errno : EIO;
	snapshot_status = wireless_radio_snapshot_finish_status(
		read_status, end_status);
	if (snapshot_status != 0)
		return wireless_guest_schedule_resolve(
			snapshot_status, 0, 0, 0, allowed);
	if (!enabled)
		return wireless_guest_schedule_resolve(0, 0, 0, 0, allowed);

	/* Do not hold the NVRAM transaction while consulting the system clock. */
	errno = 0;
	if (time(&now) == (time_t)-1) {
		schedule_status = errno > 0 ? errno : EIO;
	} else {
		local_time = localtime(&now);
		if (!local_time)
			schedule_status = errno > 0 ? errno : EIO;
		else
			schedule_allowed = wireless_guest_schedule_time_allowed(
				date, weekday_time, weekend_time, local_time->tm_wday,
				local_time->tm_hour, local_time->tm_min);
	}
	return wireless_guest_schedule_resolve(
		0, enabled, schedule_status, schedule_allowed, allowed);
}

/* Status-bearing guest policy for watchdog and rc notification paths. */
int
wireless_guest_allowed_status(int is_5g, int *allowed)
{
	return wireless_guest_allowed_checked(is_5g, allowed);
}





#if defined(USE_RT3352_MII)
static void
update_inic_mii(void)
{
#if 0
	int i;
	const char *ifname_inic = IFNAME_INIC_MAIN;

	// below params always set in new iNIC_mii.obj
	doSystem("iwpriv %s set %s=%d", ifname_inic, "asiccheck", 1);

	// config RT3352 embedded switch for VLAN3 passthrough
	doSystem("iwpriv %s switch setVlanId=%d,%d", ifname_inic, 2, INIC_GUEST_VLAN_VID);

	// power down unused PHY of RT3352 embedded switch
	for(i = 0; i < 5; i++)
		doSystem("iwpriv %s switch setPortPowerDown=%d,%d", ifname_inic, i, 1);

	// add static IGMP entries (workaround for IGMP snooping bug in iNIC firmware)
	doSystem("iwpriv %s set IgmpAdd=%s", ifname_inic, "01:00:5e:7f:ff:fa"); // SSDP IPv4
	doSystem("iwpriv %s set IgmpAdd=%s", ifname_inic, "01:00:5e:00:00:fb"); // mDNS IPv4
	doSystem("iwpriv %s set IgmpAdd=%s", ifname_inic, "01:00:5e:00:00:09"); // RIP  IPv4
//	doSystem("iwpriv %s set IgmpAdd=%s", ifname_inic, "33:33:00:00:00:0c"); // SSDP IPv6
//	doSystem("iwpriv %s set IgmpAdd=%s", ifname_inic, "33:33:00:00:00:fb"); // mDNS IPv6
#endif
}

static int
start_inic_mii(int inic_enabled, int radio_on, int requires_8021x, int *cleanup_failure_status_out)
{
	const char *ifname_inic = IFNAME_INIC_MAIN;
	static const char *const inic_cleanup_ifnames[] = {
		IFNAME_INIC_MAIN
	};
	wireless_inic_radio_context_t radio_context;
	int operation_status, operation_errno, failure_status, all_started = 1;
	int cleanup_all_stopped = 1;
	int interface_cleanup_status, isolation_cleanup_status;
	int rgmii_cleanup_status, cleanup_status;
	int radio_transition_cleanup_status = 0;

	if (inic_enabled) {
		/* release iNIC reset pin */
		cpu_gpio_set_pin(1, 1);

		/* Wait until the reset line has settled before enabling RGMII. */
		operation_status = service_wait_microseconds(50000U);
		if (operation_status != 0) {
			operation_status = errno > 0 ? errno : EIO;
			errno = operation_status;
			logmessage(LOGNAME, "iNIC reset settling wait failed (status=%d)",
				   operation_status);
			goto fail_start;
		}

		/*
		 * The switch port must remain isolated while the iNIC firmware is
		 * restarted and its requested radio state is re-established.
		 */
		radio_context.ifname = ifname_inic;
		operation_status = phy_isolate_inic(1);
		if (operation_status != 0) {
			logmessage(LOGNAME, "failed to isolate iNIC before RGMII startup (status=%d)",
				   operation_status);
			goto fail_start;
		}

		/* Enable the RGMII port while keeping the iNIC switch port isolated. */
		operation_status = phy_disable_inic(0);
		if (operation_status != 0) {
			logmessage(LOGNAME, "failed to enable iNIC RGMII port (status=%d)",
				   operation_status);
			goto fail_start;
		}

		/*
		 * Power the radio off before rai0 is brought up. The transition also
		 * publishes MLME state only after isolation and RadioOn=0 both succeed.
		 */
		if (!radio_on) {
			operation_status = wireless_inic_radio_transition_report_cleanup(
				0, &wireless_inic_radio_ops, &radio_context,
				&radio_transition_cleanup_status);
			if (operation_status != 0) {
				logmessage(LOGNAME,
					   "failed to isolate and disable iNIC MLME radio (status=%d, cleanup=%d)",
					   operation_status, radio_transition_cleanup_status);
				goto fail_start;
			}
		}

		/* start iNIC boot only after the radio-off isolation boundary is secured. */
		errno = 0;
		operation_status = wif_control(ifname_inic, 1);
		operation_errno = errno;
		operation_status = wireless_radio_shutdown_operation_status(
			operation_status, operation_errno);
		if (operation_status != 0) {
			errno = -operation_status;
			logmessage(LOGNAME, "iNIC startup aborted: failed to bring %s up (status=%d)",
				   ifname_inic, operation_status);
			goto fail_start;
		}

		/* update some iNIC params */
		update_inic_mii();

		if (radio_on) {
			/*
			 * Do not expose a freshly reset iNIC using only its config-file
			 * RadioOn default. Reapply RadioOn and checked TxPower while isolated;
			 * the shared transition removes isolation and publishes state last.
			 */
			operation_status = wireless_inic_radio_transition_report_cleanup(
				1, &wireless_inic_radio_ops, &radio_context,
				&radio_transition_cleanup_status);
			if (operation_status != 0) {
				logmessage(LOGNAME,
					   "failed to enable and expose iNIC MLME radio (status=%d, cleanup=%d)",
					   operation_status, radio_transition_cleanup_status);
				goto fail_start;
			}
		}

		/* Add rai0 to bridge when 802.1X requires it. */
		operation_status = wireless_bridge_membership_record(
			&all_started, ifname_inic, requires_8021x);
		if (operation_status != 0)
			goto fail_start;
		return 0;

fail_start:
		/*
		 * Preserve the primary startup error before cleanup can overwrite
		 * errno. Keep rai0 attached unless interface-down succeeds, and
		 * report any incomplete teardown separately so init_bridge() keeps
		 * br0 down while the iNIC/RGMII state is uncertain.
		 */
		failure_status = wireless_inic_start_failure_result(
			operation_status, errno);
		interface_cleanup_status = wireless_startup_disable_interfaces(
			&cleanup_all_stopped, inic_cleanup_ifnames,
			sizeof(inic_cleanup_ifnames) / sizeof(inic_cleanup_ifnames[0]),
			1);
		isolation_cleanup_status = phy_isolate_inic(1);
		if (isolation_cleanup_status != 0)
			logmessage(LOGNAME,
				   "failed to isolate iNIC after startup failure (status=%d)",
				   isolation_cleanup_status);
		rgmii_cleanup_status = phy_disable_inic(1);
		if (rgmii_cleanup_status != 0)
			logmessage(LOGNAME,
				   "failed to disable iNIC RGMII after startup failure (status=%d)",
				   rgmii_cleanup_status);
		cleanup_status = wireless_inic_start_cleanup_failure_status(
			interface_cleanup_status, isolation_cleanup_status,
			rgmii_cleanup_status);
		cleanup_status = wireless_radio_status_merge(
			cleanup_status, wireless_radio_rollback_error_status(
				radio_transition_cleanup_status));
		if (cleanup_status != 0) {
			if (cleanup_failure_status_out)
				*cleanup_failure_status_out = wireless_radio_status_merge(
					*cleanup_failure_status_out, cleanup_status);
			logmessage(LOGNAME,
				   "iNIC startup rollback incomplete (interface=%d isolation=%d rgmii=%d radio-transition=%d)",
				   interface_cleanup_status, isolation_cleanup_status,
				   rgmii_cleanup_status, radio_transition_cleanup_status);
		}
		/* Reset is safe to assert even when one of the cleanup steps failed. */
		cpu_gpio_set_pin(1, 0);
		errno = -failure_status;
		return failure_status;
	}

	/* Force-disable path: confirm interface-down before bridge detach. */
	interface_cleanup_status = wireless_startup_disable_interfaces(
		&all_started, inic_cleanup_ifnames,
		sizeof(inic_cleanup_ifnames) / sizeof(inic_cleanup_ifnames[0]), 1);

	isolation_cleanup_status = phy_isolate_inic(1);
	if (isolation_cleanup_status != 0)
		logmessage(LOGNAME, "failed to isolate disabled iNIC port (status=%d)",
			   isolation_cleanup_status);
	all_started = wireless_radio_startup_status(
		all_started, wireless_radio_status_success(isolation_cleanup_status));

	rgmii_cleanup_status = phy_disable_inic(1);
	if (rgmii_cleanup_status != 0)
		logmessage(LOGNAME, "failed to disable iNIC RGMII port (status=%d)",
			   rgmii_cleanup_status);
	all_started = wireless_radio_startup_status(
		all_started, wireless_radio_status_success(rgmii_cleanup_status));

	/*
	 * An incomplete iNIC disable is a LAN-bridge safety failure, not merely
	 * an optional AP startup error. Feed the complete teardown result to the
	 * same bridge gate used by startup rollback.
	 */
	cleanup_status = wireless_inic_start_cleanup_failure_status(
		interface_cleanup_status, isolation_cleanup_status,
		rgmii_cleanup_status);
	if (cleanup_status != 0) {
		if (cleanup_failure_status_out)
			*cleanup_failure_status_out = wireless_radio_status_merge(
				*cleanup_failure_status_out, cleanup_status);
		logmessage(LOGNAME,
			   "iNIC force-disable rollback incomplete (interface=%d isolation=%d rgmii=%d)",
			   interface_cleanup_status, isolation_cleanup_status,
			   rgmii_cleanup_status);
	}

	/* Raise iNIC reset pin regardless of preceding cleanup failures. */
	cpu_gpio_set_pin(1, 0);
	logmessage(LOGNAME, "iNIC module disabled! (NVRAM %s=1)", "inic_disable");

	return wireless_radio_startup_result(all_started);
}


int
check_inic_mii_rebooted(void)
{
	wireless_inic_radio_context_t radio_context;
	char *radio_value = NULL;
	char *mode_value = NULL;
	int api_result;
	int saved_errno;
	int radio_read_status;
	int mode_read_status;
	int radio_enabled = 0;
	int rt_mode_x;
	int guest_is_up;
	int guest_allowed;
	int status;
	int radio_cleanup_status = 0;

	/*
	 * The legacy getters collapse NVRAM backend errors to zero. Never turn an
	 * unknown MLME state into a force-radio-off command or an unknown mode
	 * into a guest-AP recovery operation.
	 */
	errno = 0;
	api_result = nvram_get_checked("mlme_radio_rt", &radio_value);
	saved_errno = errno;
	radio_read_status = wireless_radio_nvram_binary_flag_status(
		api_result, saved_errno, radio_value, &radio_enabled);
	if (radio_read_status != 0) {
		logmessage(LOGNAME,
			   "iNIC health check deferred: cannot read MLME radio state (status=%d)",
			   radio_read_status);
		return radio_read_status;
	}

	if (!radio_enabled) {
		/*
		 * The RT3352 MII port is a security boundary. Even if NVRAM already
		 * says radio-off, isolate the switch port before forcing hardware
		 * radio-off and publishing the disabled state.
		 */
		radio_context.ifname = IFNAME_INIC_MAIN;
		status = wireless_inic_radio_transition_report_cleanup(
			0, &wireless_inic_radio_ops, &radio_context,
			&radio_cleanup_status);
		if (status != 0) {
			logmessage(LOGNAME,
				   "iNIC radio fail-closed disable incomplete (status=%d, fail-closed cleanup=%d)",
				   status, radio_cleanup_status);
			return wireless_radio_restart_status(0, status);
		}
		return 0;
	}

	/* nvram_wlan_get_int(0, "mode_x") reads the rt_mode_x key. */
	errno = 0;
	api_result = nvram_get_checked("rt_mode_x", &mode_value);
	saved_errno = errno;
	mode_read_status = wireless_radio_nvram_int_status(
		api_result, saved_errno, mode_value, 0, &rt_mode_x);
	mode_read_status = wireless_radio_mode_x_resolve(
		mode_read_status, rt_mode_x, &rt_mode_x);
	if (mode_read_status != 0) {
		logmessage(LOGNAME,
			   "iNIC health check deferred: cannot read 2.4GHz operating mode (status=%d)",
			   mode_read_status);
		return mode_read_status;
	}

	if (rt_mode_x != 1 && rt_mode_x != 3) {
		/* Do not confuse an ioctl/socket failure with a down guest interface. */
		status = wireless_guest_interface_state_checked(IFNAME_INIC_GUEST,
							 &guest_is_up);
		if (status != 0) {
			logmessage(LOGNAME,
				   "iNIC guest AP state is unknown; recovery deferred until the next health check (status=%d)",
				   status);
			return status;
		}

		if (!guest_is_up) {
			status = wireless_guest_allowed_checked(0, &guest_allowed);
			if (status != 0) {
				logmessage(LOGNAME,
					   "iNIC guest AP schedule is unknown; recovery deferred until the next health check (status=%d)",
					   status);
				return status;
			}
			if (guest_allowed) {
				/* Reuse the checked bridge/isolation-before-UP activation path. */
				status = control_guest_rt(1, 1);
				if (status < 0) {
					logmessage(LOGNAME,
						   "iNIC guest AP recovery deferred until the next health check (status=%d)",
						   status);
					return wireless_radio_restart_status(0, status);
				}
			}
		}
	}

	return 0;
}
#endif

/* Read a radio schedule value from the caller's checked NVRAM snapshot. */
static int
wireless_radio_schedule_read_value(struct nvram_transaction *transaction,
                                   const char *name, char *buffer,
                                   size_t buffer_size)
{
	return wireless_guest_schedule_read_value(
		transaction, name, buffer, buffer_size);
}


/*
 * The watchdog must distinguish an overlong stored schedule from a failed
 * NVRAM transaction. rc_wan_nvram_copy_value() intentionally collapses both
 * into errno-style statuses, so read the checked value first and tag only the
 * bounded-copy overflow that is proven to originate in the stored string.
 */
static int
wireless_watchdog_schedule_read_value(struct nvram_transaction *transaction,
                                      const char *name, char *buffer,
                                      size_t buffer_size)
{
	char *stored_value = NULL;
	int api_result, saved_errno, status;

	if (!transaction || !name || !name[0] || !buffer || buffer_size == 0)
		return EINVAL;

	errno = 0;
	api_result = wireless_apcli_snapshot_get(transaction, name, &stored_value);
	saved_errno = errno;
	status = rc_wan_nvram_read_status(api_result, saved_errno);
	if (status != 0)
		return status;
	if (api_result == 0)
		stored_value = "";
	else if (!stored_value)
		return EIO;

	status = wireless_guest_schedule_value_copy_status(
		stored_value, buffer, buffer_size);
	if (status == EOVERFLOW)
		return watchdog_wireless_schedule_config_error_tag(ENAMETOOLONG);
	return status;
}
/*
 * Read the radio enable flag and all schedule fields from one NVRAM generation.
 * The separate enabled output preserves watchdog semantics when a schedule
 * read fails, but a failed transaction close invalidates the whole snapshot.
 */
static int
wireless_radio_schedule_state_status_internal(int is_5g, int *enabled_state,
                                              int *radio_on)
{
	struct nvram_transaction transaction;
	const char *radio_key, *date_key, *weekday_key, *weekend_key;
	char date[8] = {0}, weekday_time[9] = {0}, weekend_time[9] = {0};
	int enabled = 0, enable_status, schedule_status = 0, schedule_allowed = 0;
	int end_status = 0, read_status, snapshot_status;
	time_t now;
	struct tm *local_time;

	if (!enabled_state || !radio_on || (is_5g != 0 && is_5g != 1))
		return EINVAL;
	*enabled_state = 0;
	*radio_on = 0;
#if !BOARD_HAS_5G_RADIO
	if (is_5g)
		return 0;
#endif
	radio_key = is_5g ? "wl_radio_x" : "rt_radio_x";
	date_key = is_5g ? "wl_radio_date_x" : "rt_radio_date_x";
	weekday_key = is_5g ? "wl_radio_time_x" : "rt_radio_time_x";
	weekend_key = is_5g ? "wl_radio_time2_x" : "rt_radio_time2_x";

	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0) {
		snapshot_status = errno > 0 ? errno : EIO;
		return wireless_radio_restart_target_resolve(
			snapshot_status, 0, 0, 0, radio_on);
	}

	enable_status = wireless_apcli_snapshot_binary_flag(&transaction, radio_key, &enabled);
	if (enable_status == 0) {
		*enabled_state = !!enabled;
		if (enabled) {
			schedule_status = wireless_radio_schedule_read_value(
				&transaction, date_key, date, sizeof(date));
			if (schedule_status == 0)
				schedule_status = wireless_radio_schedule_read_value(
					&transaction, weekday_key, weekday_time,
					sizeof(weekday_time));
			if (schedule_status == 0)
				schedule_status = wireless_radio_schedule_read_value(
					&transaction, weekend_key, weekend_time,
					sizeof(weekend_time));
			if (schedule_status == 0)
				schedule_status = wireless_guest_schedule_config_status(
					date, weekday_time, weekend_time);
		}
	}

	read_status = enable_status != 0 ? enable_status :
		(enabled ? schedule_status : 0);
	errno = 0;
	if (nvram_transaction_end(&transaction) != 0)
		end_status = errno > 0 ? errno : EIO;
	snapshot_status = wireless_radio_snapshot_finish_status(
		read_status, end_status);
	if (snapshot_status != 0) {
		/* Do not publish a configured-on state from an invalid snapshot. */
		*enabled_state = 0;
		return wireless_radio_restart_target_resolve(
			snapshot_status, 0, 0, 0, radio_on);
	}
	if (!enabled)
		return wireless_radio_restart_target_resolve(0, 0, 0, 0, radio_on);

	/* Time conversion is deliberately outside the NVRAM transaction. */
	errno = 0;
	if (time(&now) == (time_t)-1) {
		schedule_status = errno > 0 ? errno : EIO;
	} else {
		local_time = localtime(&now);
		if (!local_time)
			schedule_status = errno > 0 ? errno : EIO;
		else
			schedule_allowed = wireless_guest_schedule_time_allowed(
				date, weekday_time, weekend_time, local_time->tm_wday,
				local_time->tm_hour, local_time->tm_min);
	}
	return wireless_radio_restart_target_resolve(
		0, enabled, schedule_status, schedule_allowed, radio_on);
}

int
wireless_radio_schedule_state_status(int is_5g, int *enabled_state, int *radio_on)
{
	return wireless_radio_schedule_state_status_internal(is_5g, enabled_state, radio_on);
}
/*
 * The watchdog consumes radio and guest schedules as one policy snapshot.
 * Reading the two schedules in separate transactions can combine values from
 * different WebUI commits, briefly starting a guest VIF against a newer radio
 * schedule. Sample time once and read both key sets under one NVRAM lock.
 *
 * A guest snapshot is needed only when the radio is configured ON by its
 * schedule. The radio and guest status outputs remain independent so a guest
 * read failure does not suppress an otherwise valid radio transition.
 */
int
wireless_watchdog_schedule_snapshot_status(int is_5g, int *enabled_state,
					   int *radio_on, int *guest_on,
					   int *radio_status_out,
					   int *guest_status_out)
{
	struct nvram_transaction transaction;
	const char *radio_key, *radio_date_key, *radio_weekday_key;
	const char *radio_weekend_key;
	const char *guest_enabled_key, *guest_date_key;
	const char *guest_weekday_key, *guest_weekend_key;
	char radio_date[8] = {0}, radio_weekday_time[9] = {0};
	char radio_weekend_time[9] = {0};
	char guest_enabled_value[32] = {0}, guest_date[8] = {0};
	char guest_weekday_time[9] = {0}, guest_weekend_time[9] = {0};
	int radio_enabled = 0, guest_enabled = 0;
	int radio_read_status = 0, radio_schedule_status = 0;
	int radio_schedule_allowed = 0;
	int guest_read_attempted = 0, guest_read_status = 0;
	int guest_parse_status = 0;
	int guest_schedule_status = 0, guest_schedule_allowed = 0;
	int transaction_end_status = 0, time_status = 0;
	int weekday = 0, hour = 0, minute = 0;
	int begin_status;
	time_t now;
	struct tm *local_time;
	wireless_watchdog_schedule_snapshot_t snapshot;

	if (!enabled_state || !radio_on || !guest_on ||
	    !radio_status_out || !guest_status_out ||
	    (is_5g != 0 && is_5g != 1))
		return EINVAL;

	*enabled_state = 0;
	*radio_on = 0;
	*guest_on = 0;
	*radio_status_out = 0;
	*guest_status_out = 0;
#if !BOARD_HAS_5G_RADIO
	if (is_5g)
		return 0;
#endif

	radio_key = is_5g ? "wl_radio_x" : "rt_radio_x";
	radio_date_key = is_5g ? "wl_radio_date_x" : "rt_radio_date_x";
	radio_weekday_key = is_5g ? "wl_radio_time_x" : "rt_radio_time_x";
	radio_weekend_key = is_5g ? "wl_radio_time2_x" : "rt_radio_time2_x";
	begin_status = wireless_guest_schedule_band_keys(
		is_5g, &guest_enabled_key, &guest_date_key,
		&guest_weekday_key, &guest_weekend_key);
	if (begin_status != 0)
		return begin_status;

	/* Evaluate both schedule windows at exactly the same local minute. */
	errno = 0;
	if (time(&now) == (time_t)-1) {
		time_status = errno > 0 ? errno : EIO;
	} else {
		errno = 0;
		local_time = localtime(&now);
		if (!local_time)
			time_status = errno > 0 ? errno : EIO;
		else {
			weekday = local_time->tm_wday;
			hour = local_time->tm_hour;
			minute = local_time->tm_min;
		}
	}

	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0) {
		begin_status = errno > 0 ? errno : EIO;
		wireless_watchdog_schedule_snapshot_resolve(
			begin_status, 0, 0, 0, 0, 0, 0, 0, 0, 0, &snapshot);
		*radio_status_out = snapshot.radio_status;
		*guest_status_out = snapshot.guest_status;
		return 0;
	}

	radio_read_status = wireless_apcli_snapshot_binary_flag(&transaction, radio_key, &radio_enabled);
	if (radio_read_status == 0 && radio_enabled) {
		radio_schedule_status = wireless_watchdog_schedule_read_value(
			&transaction, radio_date_key, radio_date, sizeof(radio_date));
		if (radio_schedule_status == 0)
			radio_schedule_status = wireless_watchdog_schedule_read_value(
				&transaction, radio_weekday_key, radio_weekday_time,
				sizeof(radio_weekday_time));
		if (radio_schedule_status == 0)
			radio_schedule_status = wireless_watchdog_schedule_read_value(
				&transaction, radio_weekend_key, radio_weekend_time,
				sizeof(radio_weekend_time));
		if (radio_schedule_status == 0) {
			radio_schedule_status = wireless_guest_schedule_config_status(
				radio_date, radio_weekday_time, radio_weekend_time);
			radio_schedule_status = watchdog_wireless_schedule_config_error_tag(
				radio_schedule_status);
		}
		if (radio_schedule_status == 0 && time_status != 0)
			radio_schedule_status = time_status;
		if (radio_schedule_status == 0)
			radio_schedule_allowed = wireless_guest_schedule_time_allowed(
				radio_date, radio_weekday_time, radio_weekend_time,
				weekday, hour, minute);
	}

	if (radio_read_status == 0 && radio_enabled &&
	    radio_schedule_status == 0 && radio_schedule_allowed) {
		guest_read_attempted = 1;
		guest_read_status = wireless_watchdog_schedule_read_value(
			&transaction, guest_enabled_key, guest_enabled_value,
			sizeof(guest_enabled_value));
		if (guest_read_status == 0)
			guest_parse_status = wireless_radio_nvram_flag_status(
				1, 0, guest_enabled_value, &guest_enabled);
		guest_read_status = watchdog_wireless_guest_enable_status(
			guest_read_status, guest_parse_status);
		if (guest_read_status == 0 && guest_enabled) {
			guest_schedule_status = wireless_watchdog_schedule_read_value(
				&transaction, guest_date_key, guest_date, sizeof(guest_date));
			if (guest_schedule_status == 0)
				guest_schedule_status = wireless_watchdog_schedule_read_value(
					&transaction, guest_weekday_key, guest_weekday_time,
					sizeof(guest_weekday_time));
			if (guest_schedule_status == 0)
				guest_schedule_status = wireless_watchdog_schedule_read_value(
					&transaction, guest_weekend_key, guest_weekend_time,
					sizeof(guest_weekend_time));
			if (guest_schedule_status == 0) {
				guest_schedule_status = wireless_guest_schedule_config_status(
					guest_date, guest_weekday_time, guest_weekend_time);
				guest_schedule_status = watchdog_wireless_schedule_config_error_tag(
					guest_schedule_status);
			}
			if (guest_schedule_status == 0 && time_status != 0)
				guest_schedule_status = time_status;
			if (guest_schedule_status == 0)
				guest_schedule_allowed = wireless_guest_schedule_time_allowed(
					guest_date, guest_weekday_time, guest_weekend_time,
					weekday, hour, minute);
		}
	}

	errno = 0;
	if (nvram_transaction_end(&transaction) != 0)
		transaction_end_status = errno > 0 ? errno : EIO;

	wireless_watchdog_schedule_snapshot_resolve(
		radio_read_status, radio_enabled,
		radio_schedule_status, radio_schedule_allowed,
		guest_read_attempted, guest_read_status,
		guest_enabled, guest_schedule_status, guest_schedule_allowed,
		transaction_end_status, &snapshot);
	*enabled_state = snapshot.radio_enabled;
	*radio_on = snapshot.radio_on;
	*guest_on = snapshot.guest_on;
	*radio_status_out = snapshot.radio_status;
	*guest_status_out = snapshot.guest_status;
	return 0;
}

int
wireless_radio_restart_target_status(int is_5g, int *radio_on)
{
	int enabled_state;
	return wireless_radio_schedule_state_status_internal(is_5g, &enabled_state, radio_on);
}

void
update_vga_clamp_wl(int first_call)
{
#if BOARD_HAS_5G_RADIO
#if defined (USE_WID_5G) && (USE_WID_5G==7612)
	int i_val, read_status, command_status;
	const char *wifname;

	wifname = find_wlan_if_up(1);
	if (!wifname)
		return;

	read_status = wireless_nvram_get_int_status("wl_VgaClamp", &i_val);
	if (read_status != 0) {
		errno = read_status;
		logmessage(LOGNAME,
			   "5GHz VgaClamp update deferred: cannot read NVRAM value (status=%d)",
			   read_status);
		return;
	}
	if (i_val == 0 && first_call)
		return;

	command_status = doSystem("iwpriv %s set %s=%d",
				  wifname, "VgaClamp", i_val);
	if (!wireless_radio_status_success(command_status))
		logmessage(LOGNAME,
			   "5GHz VgaClamp driver update failed (status=%d)",
			   command_status);
#endif
#endif
}

void
update_vga_clamp_rt(int first_call)
{
#if defined (USE_WID_2G) && (USE_WID_2G==7602 || USE_WID_2G==7612)
	int i_val, read_status, command_status;
	const char *wifname;

	wifname = find_wlan_if_up(0);
	if (!wifname)
		return;

	read_status = wireless_nvram_get_int_status("rt_VgaClamp", &i_val);
	if (read_status != 0) {
		errno = read_status;
		logmessage(LOGNAME,
			   "2.4GHz VgaClamp update deferred: cannot read NVRAM value (status=%d)",
			   read_status);
		return;
	}
	if (i_val == 0 && first_call)
		return;

	command_status = doSystem("iwpriv %s set %s=%d",
				  wifname, "VgaClamp", i_val);
	if (!wireless_radio_status_success(command_status))
		logmessage(LOGNAME,
			   "2.4GHz VgaClamp driver update failed (status=%d)",
			   command_status);
#endif
}

int
stop_wifi_all_wl(void)
{
	int all_stopped = 1;
	int first_error = 0;
#if BOARD_HAS_5G_RADIO

	/* Attempt every interface even after one failure; the LED is a state report. */
	wireless_radio_shutdown_interface_record(&all_stopped, &first_error, IFNAME_5G_APCLI, IFNAME_5G_APCLI);

	/* stop WDS (4 interfaces) */
	wireless_radio_shutdown_interface_record(&all_stopped, &first_error, IFNAME_5G_WDS3, IFNAME_5G_WDS3);
	wireless_radio_shutdown_interface_record(&all_stopped, &first_error, IFNAME_5G_WDS2, IFNAME_5G_WDS2);
	wireless_radio_shutdown_interface_record(&all_stopped, &first_error, IFNAME_5G_WDS1, IFNAME_5G_WDS1);
	wireless_radio_shutdown_interface_record(&all_stopped, &first_error, IFNAME_5G_WDS0, IFNAME_5G_WDS0);

	/* stop AP (guest + main) */
	wireless_radio_shutdown_interface_record(&all_stopped, &first_error, IFNAME_5G_GUEST, IFNAME_5G_GUEST);
	wireless_radio_shutdown_interface_record(&all_stopped, &first_error, IFNAME_5G_MAIN, IFNAME_5G_MAIN);

	if (all_stopped)
		LED_CONTROL(LED_SW5G, LED_OFF);
	else
		logmessage(LOGNAME, "5GHz shutdown incomplete; retaining radio LED state");
#endif
	{
		int status = wireless_radio_shutdown_result_with_status(
			all_stopped, first_error);
		if (status != 0)
			errno = -status;
		return status;
	}
}

int
stop_wifi_all_rt(void)
{
	int all_stopped = 1;
	int first_error = 0;
#if defined(USE_RT3352_MII)
	int inicd_status, operation_errno;
	int operation_status;
	wireless_guest_isolation_status_t guest_cleanup;
#endif

#if defined(USE_RT3352_MII)
	/*
	 * Secure the switch boundary before waiting for the iNIC lifecycle lock.
	 * A concurrent start/stop may hold that lock while this radio is exposed.
	 */
	errno = 0;
	operation_status = phy_isolate_inic(1);
	operation_errno = errno;
	if (operation_status != 0)
		logmessage(LOGNAME, "failed to isolate iNIC during 2.4GHz shutdown (status=%d)",
			   operation_status);
	wireless_radio_shutdown_record_status(
		&all_stopped, &first_error, operation_status, operation_errno);

	/*
	 * A failed monitor stop is not a reason to skip independent interface
	 * teardown and RGMII disable operations.
	 */
	errno = 0;
	inicd_status = stop_inicd();
	operation_errno = errno;
	if (inicd_status != 0)
		logmessage(LOGNAME,
			   "2.4GHz shutdown: iNIC health monitor did not stop (status=%d)",
			   inicd_status);
	wireless_radio_shutdown_record_status(
		&all_stopped, &first_error, inicd_status, operation_errno);

	/*
	 * Resolve the AP/router-specific bridge port before tearing down the
	 * iNIC guest. If mode is unreadable, the shared rollback attempts both
	 * possible bridge memberships and reports the uncertainty as failure.
	 */
	wireless_guest_isolation_status_reset(&guest_cleanup);
	wireless_guest_rt_ap_rollback(&guest_cleanup);
	operation_status = wireless_guest_isolation_status_result(&guest_cleanup);
	wireless_radio_shutdown_record_status(
		&all_stopped, &first_error, operation_status, 0);
	wireless_radio_shutdown_interface_record(
		&all_stopped, &first_error, IFNAME_INIC_MAIN, IFNAME_INIC_MAIN);

	errno = 0;
	operation_status = phy_disable_inic(1);
	operation_errno = errno;
	if (operation_status != 0)
		logmessage(LOGNAME, "failed to disable iNIC RGMII during 2.4GHz shutdown (status=%d)",
			   operation_status);
	wireless_radio_shutdown_record_status(
		&all_stopped, &first_error, operation_status, operation_errno);
#else
	// stop ApCli
	wireless_radio_shutdown_interface_record(&all_stopped, &first_error, IFNAME_2G_APCLI, IFNAME_2G_APCLI);

	// stop WDS (4 interfaces)
	wireless_radio_shutdown_interface_record(&all_stopped, &first_error, IFNAME_2G_WDS3, IFNAME_2G_WDS3);
	wireless_radio_shutdown_interface_record(&all_stopped, &first_error, IFNAME_2G_WDS2, IFNAME_2G_WDS2);
	wireless_radio_shutdown_interface_record(&all_stopped, &first_error, IFNAME_2G_WDS1, IFNAME_2G_WDS1);
	wireless_radio_shutdown_interface_record(&all_stopped, &first_error, IFNAME_2G_WDS0, IFNAME_2G_WDS0);

	// stop AP (guest + main)
	wireless_radio_shutdown_interface_record(&all_stopped, &first_error, IFNAME_2G_GUEST, IFNAME_2G_GUEST);
	wireless_radio_shutdown_interface_record(&all_stopped, &first_error, IFNAME_2G_MAIN, IFNAME_2G_MAIN);
#endif

	if (all_stopped)
		LED_CONTROL(LED_SW2G, LED_OFF);
	else
		logmessage(LOGNAME, "2.4GHz shutdown incomplete; retaining radio LED state");

	{
		int status = wireless_radio_shutdown_result_with_status(
			all_stopped, first_error);
		if (status != 0)
			errno = -status;
		return status;
	}
}

static int
start_wifi_ap_wl_internal(int radio_on, int mode_x,
			  int *cleanup_failure_status_out)
{
#if BOARD_HAS_5G_RADIO
	int all_started = 1;
	int i_mode_x = mode_x;
	int guest_allowed = 0, guest_status, mlme_status;
	int isolation_status, bridge_status, cleanup_status = 0, m2u_status;
	int guest_control_status, guest_control_errno;
	int operation_status, operation_errno;

	/* Verify the guest schedule before changing MLME or bridge state. */
	if (radio_on && i_mode_x != 1 && i_mode_x != 3) {
		guest_status = wireless_guest_allowed_checked(1, &guest_allowed);
		if (guest_status != 0) {
			errno = guest_status;
			logmessage(LOGNAME,
				   "5GHz AP startup aborted: cannot verify guest schedule (status=%d)",
				   guest_status);
			rc_service_lifecycle_restore_errno(guest_status);
			return -guest_status;
		}
	}

	// check WDS only, ApCli only or Radio disabled
	if (i_mode_x == 1 || i_mode_x == 3 || !radio_on)
	{
		cleanup_status = wireless_startup_disable_interfaces(
			&all_started, wireless_wl_ap_ifnames,
			sizeof(wireless_wl_ap_ifnames) / sizeof(wireless_wl_ap_ifnames[0]),
			1);
		if (cleanup_status != 0 && cleanup_failure_status_out)
			*cleanup_failure_status_out = cleanup_status;
	}

	mlme_status = mlme_state_wl(radio_on);
	if (mlme_status != 0)
		logmessage(LOGNAME,
			   "5GHz AP startup could not publish MLME radio state (status=%d)",
			   mlme_status);
	all_started = wireless_radio_startup_status(all_started,
		wireless_radio_status_success(mlme_status));
	if (mlme_status != 0) {
		if (cleanup_status != 0)
			rc_service_lifecycle_restore_errno(
				wireless_radio_startup_failure_errno(0, cleanup_status));
		return wireless_radio_startup_result_with_status(
			all_started, cleanup_status);
	}

	// check Radio enabled and not WDS only, not ApCli only
	if (radio_on && i_mode_x != 1 && i_mode_x != 3)
	{
		errno = 0;
		operation_status = wif_control(IFNAME_5G_MAIN, 1);
		operation_errno = errno;
		operation_status = wireless_radio_shutdown_operation_status(
			operation_status, operation_errno);
		if (operation_status != 0) {
			errno = -operation_status;
			(void)wireless_interface_start_failure_rollback(
				IFNAME_5G_MAIN, operation_status, cleanup_failure_status_out);
			errno = -operation_status;
			return operation_status;
		}
		bridge_status = wireless_bridge_membership_record(
			&all_started, IFNAME_5G_MAIN, 1);
		if (bridge_status != 0) {
			(void)wireless_interface_start_failure_rollback(
				IFNAME_5G_MAIN, bridge_status, cleanup_failure_status_out);
			errno = wireless_radio_startup_failure_errno(0, bridge_status);
			return wireless_radio_startup_result_with_status(
				all_started, bridge_status);
		}
		errno = 0;
		m2u_status = wif_control_m2u(1, IFNAME_5G_MAIN);
		operation_errno = errno;
		m2u_status = wireless_radio_shutdown_operation_status(
			m2u_status, operation_errno);
		all_started = wireless_radio_startup_status(
			all_started, wireless_radio_status_success(m2u_status));
		if (m2u_status != 0) {
			(void)wireless_interface_start_failure_rollback(
				IFNAME_5G_MAIN, m2u_status, cleanup_failure_status_out);
			rc_service_lifecycle_restore_errno(
				wireless_radio_startup_failure_errno(0, m2u_status));
			return wireless_radio_startup_result_with_status(
				all_started, m2u_status);
		}

		if (guest_allowed)
		{
			guest_control_status = wireless_guest_interface_control_status(
				IFNAME_5G_GUEST, 0);
			if (guest_control_status != 0) {
				guest_control_errno = errno;
				(void)restart_guest_lan_isolation();
				errno = guest_control_errno;
				return guest_control_status;
			}
			bridge_status = wireless_bridge_membership_record(
				&all_started, IFNAME_5G_GUEST, 1);
			if (bridge_status != 0) {
				errno = wireless_radio_startup_failure_errno(0, bridge_status);
				return wireless_radio_startup_result_with_status(
					all_started, bridge_status);
			}
isolation_status = restart_guest_lan_isolation();
			all_started = wireless_radio_startup_status(
				all_started, wireless_radio_status_success(isolation_status));
			if (isolation_status != 0) {
				rc_service_lifecycle_restore_errno(
					wireless_radio_startup_failure_errno(0, isolation_status));
				return wireless_radio_startup_result_with_status(
					all_started, isolation_status);
			}
			if (!all_started)
				return wireless_radio_startup_result(all_started);
			guest_control_status = wireless_guest_interface_control_status(
				IFNAME_5G_GUEST, 1);
			if (guest_control_status != 0)
				return guest_control_status;
			errno = 0;
			m2u_status = wif_control_m2u(1, IFNAME_5G_GUEST);
			operation_errno = errno;
			m2u_status = wireless_radio_shutdown_operation_status(
				m2u_status, operation_errno);
			all_started = wireless_radio_startup_status(
				all_started, wireless_radio_status_success(m2u_status));
			if (m2u_status != 0) {
				(void)wireless_interface_start_failure_rollback(
					IFNAME_5G_GUEST, m2u_status, cleanup_failure_status_out);
				rc_service_lifecycle_restore_errno(
					wireless_radio_startup_failure_errno(0, m2u_status));
				return wireless_radio_startup_result_with_status(
					all_started, m2u_status);
			}
		}
	}
#endif
#if BOARD_HAS_5G_RADIO
	if (cleanup_status != 0)
		rc_service_lifecycle_restore_errno(
			wireless_radio_startup_failure_errno(0, cleanup_status));
	return wireless_radio_startup_result_with_status(
		all_started, cleanup_status);
#else
	(void)radio_on;
	(void)mode_x;
	(void)cleanup_failure_status_out;
	return 0;
#endif
}

static int
wireless_ap_startup_mode_read_status(const char *band,
				     const char *key, int *mode_x)
{
	int status;

	if (!band || !key || !mode_x)
		return EINVAL;
	status = wireless_nvram_get_int_status(key, mode_x);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "%s startup aborted: cannot read mode_x (status=%d)",
			   band, status);
		rc_service_lifecycle_restore_errno(status);
	}
	return status;
}

static int
wireless_ap_startup_mode_snapshot_status(const char *band, int mode_x)
{
	int status = wireless_radio_mode_x_status(mode_x);

	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "%s startup aborted: invalid mode_x snapshot (status=%d)",
			   band, status);
		rc_service_lifecycle_restore_errno(status);
	}
	return status;
}

int
start_wifi_ap_wl(int radio_on)
{
#if BOARD_HAS_5G_RADIO
	int mode_x = 0;
	int status = wireless_ap_startup_mode_read_status(
		"5GHz AP", "wl_mode_x", &mode_x);

	if (status != 0)
		return -status;
	return start_wifi_ap_wl_internal(radio_on, mode_x, NULL);
#else
	(void)radio_on;
	return 0;
#endif
}

int
start_wifi_ap_wl_with_cleanup_status(int radio_on,
					    int *cleanup_failure_status_out)
{
	if (!cleanup_failure_status_out)
		return -EINVAL;
	*cleanup_failure_status_out = 0;
#if BOARD_HAS_5G_RADIO
	{
		int mode_x = 0;
		int status = wireless_ap_startup_mode_read_status(
			"5GHz AP", "wl_mode_x", &mode_x);

		if (status != 0)
			return -status;
		return start_wifi_ap_wl_internal(
			radio_on, mode_x, cleanup_failure_status_out);
	}
#else
	(void)radio_on;
	return 0;
#endif
}

int
start_wifi_ap_wl_with_mode_snapshot_and_cleanup_status(
	int radio_on, int mode_x, int *cleanup_failure_status_out)
{
	if (!cleanup_failure_status_out)
		return -EINVAL;
	*cleanup_failure_status_out = 0;
#if BOARD_HAS_5G_RADIO
	{
		int status = wireless_ap_startup_mode_snapshot_status(
			"5GHz AP", mode_x);

		if (status != 0)
			return -status;
		return start_wifi_ap_wl_internal(
			radio_on, mode_x, cleanup_failure_status_out);
	}
#else
	(void)radio_on;
	(void)mode_x;
	return 0;
#endif
}

static int
start_wifi_ap_rt_internal(int radio_on, int mode_x, int ap_mode_snapshot,
			  int *cleanup_failure_status_out)
{
	int all_started = 1;
	int i_mode_x = mode_x;
	int guest_allowed = 0;
	int isolation_status;
	int cleanup_status = 0;
	int guest_control_status, guest_control_errno;
	int operation_status;
#if !defined(USE_RT3352_MII)
	int operation_errno;
	int guest_status, mlme_status, bridge_status, m2u_status;
#endif
#if defined(USE_RT3352_MII)
	struct wireless_inic_start_config_snapshot inic_snapshot;
	int requires_8021x = 0;
	int inic_enabled = 0;
	int is_ap_mode = 0, ap_mode_status;
#endif
#if !defined(USE_RT3352_MII)
	(void)ap_mode_snapshot;
#endif
#if defined(USE_RT3352_MII)
	ap_mode_status = wireless_ap_startup_ap_mode_resolve(
		0, ap_mode_snapshot, &is_ap_mode);
	if (ap_mode_status != 0) {
		errno = ap_mode_status;
		logmessage(LOGNAME,
			   "2.4GHz iNIC startup aborted: invalid AP/router mode snapshot (status=%d)",
			   ap_mode_status);
		rc_service_lifecycle_restore_errno(ap_mode_status);
		return -ap_mode_status;
	}


	/*
	 * The iNIC enable gate and 802.1X bridge selector form one configuration
	 * generation. Do not combine values from separate NVRAM cache samples.
	 */
	operation_status = wireless_inic_start_config_snapshot_read(&inic_snapshot);
	if (operation_status != 0) {
		errno = operation_status;
		logmessage(LOGNAME,
			   "iNIC startup aborted: cannot read coherent startup configuration (status=%d)",
			   operation_status);
		rc_service_lifecycle_restore_errno(operation_status);
		return -operation_status;
	}
	inic_enabled = inic_snapshot.inic_enabled;
	requires_8021x = inic_snapshot.requires_8021x;

	/*
	 * Snapshot the guest schedule before publishing radio state or starting
	 * the iNIC. The legacy boolean getter hides NVRAM errors as "disabled",
	 * which could otherwise report a successful but incomplete radio start.
	 */
	if (radio_on && i_mode_x != 1 && i_mode_x != 3 && inic_enabled) {
		operation_status = wireless_guest_allowed_checked(0, &guest_allowed);
		if (operation_status != 0) {
			errno = operation_status;
			logmessage(LOGNAME,
				   "iNIC startup aborted: cannot verify guest AP schedule (status=%d)",
				   operation_status);
			rc_service_lifecycle_restore_errno(operation_status);
			return -operation_status;
		}
	}

	/* Both iNIC selectors were validated in the same snapshot above. */
#endif

#if !defined(USE_RT3352_MII)
	/* Reject an unknown guest schedule before publishing radio state. */
	if (radio_on && i_mode_x != 1 && i_mode_x != 3) {
		guest_status = wireless_guest_allowed_checked(0, &guest_allowed);
		if (guest_status != 0) {
			errno = guest_status;
			logmessage(LOGNAME,
				   "2.4GHz AP startup aborted: cannot verify guest schedule (status=%d)",
				   guest_status);
			rc_service_lifecycle_restore_errno(guest_status);
			return -guest_status;
		}
	}
	mlme_status = mlme_state_rt(radio_on);
	if (mlme_status != 0)
		logmessage(LOGNAME,
			   "2.4GHz AP startup could not publish MLME radio state (status=%d)",
			   mlme_status);
	all_started = wireless_radio_startup_status(all_started,
		wireless_radio_status_success(mlme_status));
if (mlme_status != 0)
		return wireless_radio_startup_result(all_started);
#endif

	// check WDS only, ApCli only or Radio disabled
	if (i_mode_x == 1 || i_mode_x == 3 || !radio_on)
	{
#if defined(USE_RT3352_MII)
		/*
		 * The iNIC guest VIF must be confirmed down before removing its
		 * mode-specific bridge port (router VLAN or AP guest interface).
		 */
		cleanup_status = wireless_stop_interface(
			wireless_guest_rt_interface_ifname(),
			wireless_guest_rt_bridge_ifname(is_ap_mode)) ? 0 : -EIO;
		all_started = wireless_radio_shutdown_status(
			all_started, cleanup_status == 0);
#else
		cleanup_status = wireless_startup_disable_interfaces(
			&all_started, wireless_rt_ap_ifnames,
			sizeof(wireless_rt_ap_ifnames) / sizeof(wireless_rt_ap_ifnames[0]),
			1);
#endif
		if (cleanup_status != 0 && cleanup_failure_status_out)
			*cleanup_failure_status_out = wireless_radio_status_merge(
				*cleanup_failure_status_out, cleanup_status);
	}

#if defined(USE_RT3352_MII)
	// iNIC_mii driver always needed rai0 first before use other interfaces (boot firmware)
	operation_status = start_inic_mii(inic_enabled, radio_on, requires_8021x, cleanup_failure_status_out);
	if (operation_status < 0) {
		logmessage(LOGNAME, "2.4GHz iNIC startup failed (status=%d)",
			   operation_status);
		return operation_status;
	}

	/*
	 * An enabled iNIC publishes MLME state only after its checked hardware
	 * transition. When the iNIC is intentionally disabled, publish the
	 * requested logical radio state after the switch shutdown completed.
	 */
	if (!inic_enabled) {
		operation_status = mlme_state_rt(radio_on);
		if (operation_status != 0) {
			logmessage(LOGNAME,
				   "2.4GHz disabled iNIC startup could not publish MLME radio state (status=%d)",
				   operation_status);
			return operation_status;
		}
	}

	// check Radio enabled and check not WDS only, not ApCli only
	if (radio_on && i_mode_x != 1 && i_mode_x != 3 &&
	    inic_enabled && guest_allowed)
	{
		guest_control_status = wireless_guest_interface_control_status(
			IFNAME_INIC_GUEST, 0);
		if (guest_control_status != 0) {
			guest_control_errno = errno;
			(void)restart_guest_lan_isolation();
			errno = guest_control_errno;
			return guest_control_status;
		}
		if (!is_ap_mode) {
			bridge_status = wireless_bridge_membership_record(
				&all_started, IFNAME_INIC_GUEST_VLAN, 1);
			if (bridge_status != 0) {
				errno = wireless_radio_startup_failure_errno(0, bridge_status);
				return wireless_radio_startup_result_with_status(
					all_started, bridge_status);
			}
		}
isolation_status = restart_guest_lan_isolation();
		all_started = wireless_radio_startup_status(
			all_started, wireless_radio_status_success(isolation_status));
		if (isolation_status != 0) {
			rc_service_lifecycle_restore_errno(
				wireless_radio_startup_failure_errno(0, isolation_status));
			return wireless_radio_startup_result_with_status(
				all_started, isolation_status);
		}
		if (!all_started)
			return wireless_radio_startup_result(all_started);
		guest_control_status = wireless_guest_interface_control_status(
			IFNAME_INIC_GUEST, 1);
		if (guest_control_status != 0)
			return guest_control_status;
	}

	// The radio restart is incomplete if its enabled health monitor cannot start.
	if (inic_enabled) {
		int inicd_start_status = start_inicd();

		if (inicd_start_status != 0)
			logmessage(LOGNAME, "failed to start iNIC health monitor (status=%d)",
				   inicd_start_status);
		all_started = wireless_radio_startup_status(
			all_started, wireless_radio_status_success(inicd_start_status));
	}
#else
	// check Radio enabled and check not WDS only, not ApCli only
	if (radio_on && i_mode_x != 1 && i_mode_x != 3)
	{
		errno = 0;
		operation_status = wif_control(IFNAME_2G_MAIN, 1);
		operation_errno = errno;
		operation_status = wireless_radio_shutdown_operation_status(
			operation_status, operation_errno);
		if (operation_status != 0) {
			errno = -operation_status;
			(void)wireless_interface_start_failure_rollback(
				IFNAME_2G_MAIN, operation_status, cleanup_failure_status_out);
			errno = -operation_status;
			return operation_status;
		}
		bridge_status = wireless_bridge_membership_record(
			&all_started, IFNAME_2G_MAIN, 1);
		if (bridge_status != 0) {
			(void)wireless_interface_start_failure_rollback(
				IFNAME_2G_MAIN, bridge_status, cleanup_failure_status_out);
			errno = wireless_radio_startup_failure_errno(0, bridge_status);
			return wireless_radio_startup_result_with_status(
				all_started, bridge_status);
		}
		errno = 0;
		m2u_status = wif_control_m2u(0, IFNAME_2G_MAIN);
		operation_errno = errno;
		m2u_status = wireless_radio_shutdown_operation_status(
			m2u_status, operation_errno);
		all_started = wireless_radio_startup_status(
			all_started, wireless_radio_status_success(m2u_status));
		if (m2u_status != 0) {
			(void)wireless_interface_start_failure_rollback(
				IFNAME_2G_MAIN, m2u_status, cleanup_failure_status_out);
			rc_service_lifecycle_restore_errno(
				wireless_radio_startup_failure_errno(0, m2u_status));
			return wireless_radio_startup_result_with_status(
				all_started, m2u_status);
		}

		if (guest_allowed)
		{
			guest_control_status = wireless_guest_interface_control_status(
				IFNAME_2G_GUEST, 0);
			if (guest_control_status != 0) {
				guest_control_errno = errno;
				(void)restart_guest_lan_isolation();
				errno = guest_control_errno;
				return guest_control_status;
			}
			bridge_status = wireless_bridge_membership_record(
				&all_started, IFNAME_2G_GUEST, 1);
			if (bridge_status != 0) {
				errno = wireless_radio_startup_failure_errno(0, bridge_status);
				return wireless_radio_startup_result_with_status(
					all_started, bridge_status);
			}
isolation_status = restart_guest_lan_isolation();
			all_started = wireless_radio_startup_status(
				all_started, wireless_radio_status_success(isolation_status));
			if (isolation_status != 0) {
				rc_service_lifecycle_restore_errno(
					wireless_radio_startup_failure_errno(0, isolation_status));
				return wireless_radio_startup_result_with_status(
					all_started, isolation_status);
			}
			if (!all_started)
				return wireless_radio_startup_result(all_started);
			guest_control_status = wireless_guest_interface_control_status(
				IFNAME_2G_GUEST, 1);
			if (guest_control_status != 0)
				return guest_control_status;
			errno = 0;
			m2u_status = wif_control_m2u(0, IFNAME_2G_GUEST);
			operation_errno = errno;
			m2u_status = wireless_radio_shutdown_operation_status(
				m2u_status, operation_errno);
			all_started = wireless_radio_startup_status(
				all_started, wireless_radio_status_success(m2u_status));
			if (m2u_status != 0) {
				(void)wireless_interface_start_failure_rollback(
					IFNAME_2G_GUEST, m2u_status, cleanup_failure_status_out);
				rc_service_lifecycle_restore_errno(
					wireless_radio_startup_failure_errno(0, m2u_status));
				return wireless_radio_startup_result_with_status(
					all_started, m2u_status);
			}
		}
	}
#endif

	if (cleanup_status != 0)
		rc_service_lifecycle_restore_errno(
			wireless_radio_startup_failure_errno(0, cleanup_status));
	return wireless_radio_startup_result_with_status(
		all_started, cleanup_status);
}

static int
wireless_ap_startup_ap_mode_read_status(int *is_ap_mode)
{
	int mode_value = 0;
	int read_status = 0;
	int status;

#if defined(USE_RT3352_MII)
	read_status = get_ap_mode_status(&mode_value);
#endif
	status = wireless_ap_startup_ap_mode_resolve(
		read_status, mode_value, is_ap_mode);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "2.4GHz iNIC startup aborted: cannot verify AP/router mode (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
	}
	return status;
}

int
start_wifi_ap_rt(int radio_on)
{
	int mode_x = 0;
	int is_ap_mode = 0;
	int status = wireless_ap_startup_mode_read_status(
		"2.4GHz radio", "rt_mode_x", &mode_x);

	if (status != 0)
		return -status;
	status = wireless_ap_startup_ap_mode_read_status(&is_ap_mode);
	if (status != 0)
		return -status;
	return start_wifi_ap_rt_internal(radio_on, mode_x, is_ap_mode, NULL);
}

int
start_wifi_ap_rt_with_cleanup_status(int radio_on,
					    int *cleanup_failure_status_out)
{
	int mode_x = 0;
	int is_ap_mode = 0;
	int status;

	if (!cleanup_failure_status_out)
		return -EINVAL;
	*cleanup_failure_status_out = 0;
	status = wireless_ap_startup_mode_read_status(
		"2.4GHz radio", "rt_mode_x", &mode_x);
	if (status != 0)
		return -status;
	status = wireless_ap_startup_ap_mode_read_status(&is_ap_mode);
	if (status != 0)
		return -status;
	return start_wifi_ap_rt_internal(
		radio_on, mode_x, is_ap_mode, cleanup_failure_status_out);
}

int
start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status(
	int radio_on, int mode_x, int ap_mode_snapshot,
	int *cleanup_failure_status_out)
{
	int resolved_ap_mode = 0;
	int status;

	if (!cleanup_failure_status_out)
		return -EINVAL;
	*cleanup_failure_status_out = 0;
	status = wireless_ap_startup_mode_snapshot_status("2.4GHz radio", mode_x);
	if (status != 0)
		return -status;
	status = wireless_ap_startup_ap_mode_resolve(
		0, ap_mode_snapshot, &resolved_ap_mode);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "2.4GHz radio startup aborted: invalid AP/router mode snapshot (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return -status;
	}
	return start_wifi_ap_rt_internal(
		radio_on, mode_x, resolved_ap_mode, cleanup_failure_status_out);
}

static int
start_wifi_wds_wl_internal(int radio_on, int mode_snapshot_valid,
			  int mode_snapshot,
			  int *cleanup_failure_status_out)
{
	int all_started = 1;
#if BOARD_HAS_5G_RADIO
	int cleanup_status, operation_status, operation_errno, bridge_status;
	int first_status = 0, result;
	int i_mode_x = 0, snapshot_status, wds_count = 4;

	snapshot_status = wireless_wds_start_snapshot_status(
		1, radio_on, mode_snapshot_valid, mode_snapshot,
		&i_mode_x, &wds_count);
	if (snapshot_status != 0) {
		first_status = -snapshot_status;
		errno = snapshot_status;
		logmessage(LOGNAME,
			   "5GHz WDS startup aborted: cannot verify one coherent mode/apply/count snapshot (status=%d)",
			   snapshot_status);
		goto cleanup_wds;
	}

	if (radio_on && (i_mode_x == 1 || i_mode_x == 2)) {
		if (wireless_radio_wds_interface_selected(wds_count, 3)) {
			errno = 0;
			operation_status = wif_control(IFNAME_5G_WDS3, 1);
			operation_errno = errno;
			operation_status = wireless_radio_shutdown_operation_status(
				operation_status, operation_errno);
			first_status = wireless_radio_shutdown_error_status(
				first_status, operation_status, 0);
			all_started = wireless_radio_startup_status(
				all_started, operation_status == 0);
			if (operation_status == 0) {
				bridge_status = wireless_bridge_membership_record(
					&all_started, IFNAME_5G_WDS3, 1);
				first_status = wireless_radio_shutdown_error_status(
					first_status, bridge_status, 0);
			}
		} else {
			cleanup_status = wireless_startup_disable_interfaces(
				&all_started, &wireless_wl_wds_ifnames[0], 1, 1);
			first_status = wireless_radio_shutdown_error_status(
				first_status, cleanup_status, 0);
		}

		if (wireless_radio_wds_interface_selected(wds_count, 2)) {
			errno = 0;
			operation_status = wif_control(IFNAME_5G_WDS2, 1);
			operation_errno = errno;
			operation_status = wireless_radio_shutdown_operation_status(
				operation_status, operation_errno);
			first_status = wireless_radio_shutdown_error_status(
				first_status, operation_status, 0);
			all_started = wireless_radio_startup_status(
				all_started, operation_status == 0);
			if (operation_status == 0) {
				bridge_status = wireless_bridge_membership_record(
					&all_started, IFNAME_5G_WDS2, 1);
				first_status = wireless_radio_shutdown_error_status(
					first_status, bridge_status, 0);
			}
		} else {
			cleanup_status = wireless_startup_disable_interfaces(
				&all_started, &wireless_wl_wds_ifnames[1], 1, 1);
			first_status = wireless_radio_shutdown_error_status(
				first_status, cleanup_status, 0);
		}

		if (wireless_radio_wds_interface_selected(wds_count, 1)) {
			errno = 0;
			operation_status = wif_control(IFNAME_5G_WDS1, 1);
			operation_errno = errno;
			operation_status = wireless_radio_shutdown_operation_status(
				operation_status, operation_errno);
			first_status = wireless_radio_shutdown_error_status(
				first_status, operation_status, 0);
			all_started = wireless_radio_startup_status(
				all_started, operation_status == 0);
			if (operation_status == 0) {
				bridge_status = wireless_bridge_membership_record(
					&all_started, IFNAME_5G_WDS1, 1);
				first_status = wireless_radio_shutdown_error_status(
					first_status, bridge_status, 0);
			}
		} else {
			cleanup_status = wireless_startup_disable_interfaces(
				&all_started, &wireless_wl_wds_ifnames[2], 1, 1);
			first_status = wireless_radio_shutdown_error_status(
				first_status, cleanup_status, 0);
		}

		if (wireless_radio_wds_interface_selected(wds_count, 0)) {
			errno = 0;
			operation_status = wif_control(IFNAME_5G_WDS0, 1);
			operation_errno = errno;
			operation_status = wireless_radio_shutdown_operation_status(
				operation_status, operation_errno);
			first_status = wireless_radio_shutdown_error_status(
				first_status, operation_status, 0);
			all_started = wireless_radio_startup_status(
				all_started, operation_status == 0);
			if (operation_status == 0) {
				bridge_status = wireless_bridge_membership_record(
					&all_started, IFNAME_5G_WDS0, 1);
				first_status = wireless_radio_shutdown_error_status(
					first_status, bridge_status, 0);
			}
		} else {
			cleanup_status = wireless_startup_disable_interfaces(
				&all_started, &wireless_wl_wds_ifnames[3], 1, 1);
			first_status = wireless_radio_shutdown_error_status(
				first_status, cleanup_status, 0);
		}

		if (!all_started)
			goto cleanup_wds;
		return wireless_radio_startup_result(all_started);
	}

cleanup_wds:
	cleanup_status = wireless_startup_disable_interfaces(
		&all_started, wireless_wl_wds_ifnames,
		sizeof(wireless_wl_wds_ifnames) / sizeof(wireless_wl_wds_ifnames[0]),
		1);
	if (cleanup_status != 0 && cleanup_failure_status_out)
		*cleanup_failure_status_out = wireless_radio_status_merge(
			*cleanup_failure_status_out, cleanup_status);
	first_status = wireless_radio_shutdown_error_status(
		first_status, cleanup_status, 0);
	result = wireless_radio_shutdown_result_with_status(
		all_started, first_status);
	if (result != 0)
		rc_service_lifecycle_restore_errno(
			wireless_radio_startup_failure_errno(snapshot_status, result));
	return result;
#else
	(void)radio_on;
	(void)mode_snapshot_valid;
	(void)mode_snapshot;
	(void)cleanup_failure_status_out;
	return 0;
#endif
}


int
start_wifi_wds_wl(int radio_on)
{
	return start_wifi_wds_wl_internal(radio_on, 0, 0, NULL);
}

int
start_wifi_wds_wl_with_cleanup_status(int radio_on,
					int *cleanup_failure_status_out)
{
	if (!cleanup_failure_status_out)
		return -EINVAL;
	*cleanup_failure_status_out = 0;
	return start_wifi_wds_wl_internal(
		radio_on, 0, 0, cleanup_failure_status_out);
}

int
start_wifi_wds_wl_with_mode_snapshot_and_cleanup_status(
	int radio_on, int mode_x, int *cleanup_failure_status_out)
{
	if (!cleanup_failure_status_out)
		return -EINVAL;
	*cleanup_failure_status_out = 0;
	return start_wifi_wds_wl_internal(
		radio_on, 1, mode_x, cleanup_failure_status_out);
}


static int
start_wifi_wds_rt_internal(int radio_on, int mode_snapshot_valid,
			  int mode_snapshot,
			  int *cleanup_failure_status_out)
{
	int all_started = 1;
	int cleanup_status, operation_status, operation_errno;
#if !defined(USE_RT3352_MII)
	int bridge_status;
#endif
	int first_status = 0, result;
	int i_mode_x = 0, snapshot_status, wds_count = 4;

	snapshot_status = wireless_wds_start_snapshot_status(
		0, radio_on, mode_snapshot_valid, mode_snapshot,
		&i_mode_x, &wds_count);
	if (snapshot_status != 0) {
		first_status = -snapshot_status;
		errno = snapshot_status;
		logmessage(LOGNAME,
			   "2.4GHz WDS startup aborted: cannot verify one coherent mode/apply/count snapshot (status=%d)",
			   snapshot_status);
		goto cleanup_wds;
	}

	if (radio_on && (i_mode_x == 1 || i_mode_x == 2)) {
		if (wireless_radio_wds_interface_selected(wds_count, 3)) {
			errno = 0;
			operation_status = wif_control(IFNAME_2G_WDS3, 1);
			operation_errno = errno;
			operation_status = wireless_radio_shutdown_operation_status(
				operation_status, operation_errno);
			first_status = wireless_radio_shutdown_error_status(
				first_status, operation_status, 0);
			all_started = wireless_radio_startup_status(
				all_started, operation_status == 0);
#if !defined(USE_RT3352_MII)
			if (operation_status == 0) {
				bridge_status = wireless_bridge_membership_record(
					&all_started, IFNAME_2G_WDS3, 1);
				first_status = wireless_radio_shutdown_error_status(
					first_status, bridge_status, 0);
			}
#endif
		} else {
#if !defined(USE_RT3352_MII)
			cleanup_status = wireless_startup_disable_interfaces(
				&all_started, &wireless_rt_wds_ifnames[0], 1, 1);
#else
			cleanup_status = wireless_startup_disable_interfaces(
				&all_started, &wireless_rt_wds_ifnames[0], 1, 0);
#endif
			first_status = wireless_radio_shutdown_error_status(
				first_status, cleanup_status, 0);
		}

		if (wireless_radio_wds_interface_selected(wds_count, 2)) {
			errno = 0;
			operation_status = wif_control(IFNAME_2G_WDS2, 1);
			operation_errno = errno;
			operation_status = wireless_radio_shutdown_operation_status(
				operation_status, operation_errno);
			first_status = wireless_radio_shutdown_error_status(
				first_status, operation_status, 0);
			all_started = wireless_radio_startup_status(
				all_started, operation_status == 0);
#if !defined(USE_RT3352_MII)
			if (operation_status == 0) {
				bridge_status = wireless_bridge_membership_record(
					&all_started, IFNAME_2G_WDS2, 1);
				first_status = wireless_radio_shutdown_error_status(
					first_status, bridge_status, 0);
			}
#endif
		} else {
#if !defined(USE_RT3352_MII)
			cleanup_status = wireless_startup_disable_interfaces(
				&all_started, &wireless_rt_wds_ifnames[1], 1, 1);
#else
			cleanup_status = wireless_startup_disable_interfaces(
				&all_started, &wireless_rt_wds_ifnames[1], 1, 0);
#endif
			first_status = wireless_radio_shutdown_error_status(
				first_status, cleanup_status, 0);
		}

		if (wireless_radio_wds_interface_selected(wds_count, 1)) {
			errno = 0;
			operation_status = wif_control(IFNAME_2G_WDS1, 1);
			operation_errno = errno;
			operation_status = wireless_radio_shutdown_operation_status(
				operation_status, operation_errno);
			first_status = wireless_radio_shutdown_error_status(
				first_status, operation_status, 0);
			all_started = wireless_radio_startup_status(
				all_started, operation_status == 0);
#if !defined(USE_RT3352_MII)
			if (operation_status == 0) {
				bridge_status = wireless_bridge_membership_record(
					&all_started, IFNAME_2G_WDS1, 1);
				first_status = wireless_radio_shutdown_error_status(
					first_status, bridge_status, 0);
			}
#endif
		} else {
#if !defined(USE_RT3352_MII)
			cleanup_status = wireless_startup_disable_interfaces(
				&all_started, &wireless_rt_wds_ifnames[2], 1, 1);
#else
			cleanup_status = wireless_startup_disable_interfaces(
				&all_started, &wireless_rt_wds_ifnames[2], 1, 0);
#endif
			first_status = wireless_radio_shutdown_error_status(
				first_status, cleanup_status, 0);
		}

		if (wireless_radio_wds_interface_selected(wds_count, 0)) {
			errno = 0;
			operation_status = wif_control(IFNAME_2G_WDS0, 1);
			operation_errno = errno;
			operation_status = wireless_radio_shutdown_operation_status(
				operation_status, operation_errno);
			first_status = wireless_radio_shutdown_error_status(
				first_status, operation_status, 0);
			all_started = wireless_radio_startup_status(
				all_started, operation_status == 0);
#if !defined(USE_RT3352_MII)
			if (operation_status == 0) {
				bridge_status = wireless_bridge_membership_record(
					&all_started, IFNAME_2G_WDS0, 1);
				first_status = wireless_radio_shutdown_error_status(
					first_status, bridge_status, 0);
			}
#endif
		} else {
#if !defined(USE_RT3352_MII)
			cleanup_status = wireless_startup_disable_interfaces(
				&all_started, &wireless_rt_wds_ifnames[3], 1, 1);
#else
			cleanup_status = wireless_startup_disable_interfaces(
				&all_started, &wireless_rt_wds_ifnames[3], 1, 0);
#endif
			first_status = wireless_radio_shutdown_error_status(
				first_status, cleanup_status, 0);
		}

		if (!all_started)
			goto cleanup_wds;
		return wireless_radio_startup_result(all_started);
	}

cleanup_wds:
#if !defined(USE_RT3352_MII)
	cleanup_status = wireless_startup_disable_interfaces(
		&all_started, wireless_rt_wds_ifnames,
		sizeof(wireless_rt_wds_ifnames) / sizeof(wireless_rt_wds_ifnames[0]),
		1);
#else
	cleanup_status = wireless_startup_disable_interfaces(
		&all_started, wireless_rt_wds_ifnames,
		sizeof(wireless_rt_wds_ifnames) / sizeof(wireless_rt_wds_ifnames[0]),
		0);
#endif
	if (cleanup_status != 0 && cleanup_failure_status_out)
		*cleanup_failure_status_out = wireless_radio_status_merge(
			*cleanup_failure_status_out, cleanup_status);
	first_status = wireless_radio_shutdown_error_status(
		first_status, cleanup_status, 0);
	result = wireless_radio_shutdown_result_with_status(
		all_started, first_status);
	if (result != 0)
		rc_service_lifecycle_restore_errno(
			wireless_radio_startup_failure_errno(snapshot_status, result));
	return result;
}


int
start_wifi_wds_rt(int radio_on)
{
	return start_wifi_wds_rt_internal(radio_on, 0, 0, NULL);
}

int
start_wifi_wds_rt_with_cleanup_status(int radio_on,
					int *cleanup_failure_status_out)
{
	if (!cleanup_failure_status_out)
		return -EINVAL;
	*cleanup_failure_status_out = 0;
	return start_wifi_wds_rt_internal(
		radio_on, 0, 0, cleanup_failure_status_out);
}

int
start_wifi_wds_rt_with_mode_snapshot_and_cleanup_status(
	int radio_on, int mode_x, int *cleanup_failure_status_out)
{
	if (!cleanup_failure_status_out)
		return -EINVAL;
	*cleanup_failure_status_out = 0;
	return start_wifi_wds_rt_internal(
		radio_on, 1, mode_x, cleanup_failure_status_out);
}

static int
start_wifi_apcli_wl_internal(int radio_on, int mode_snapshot_valid,
				 int mode_snapshot,
				 const wireless_restart_apcli_start_snapshot_t *restart_snapshot,
				 int *cleanup_failure_status_out)
{
	if (cleanup_failure_status_out)
		*cleanup_failure_status_out = 0;
#if BOARD_HAS_5G_RADIO
	int all_started = 1;
	const char *ifname_apcli = IFNAME_5G_APCLI;
	int i_mode_x = 0, mode_status;
	int ssid_configured = 0, is_wisp = 0;
	int sta_auto = 0, is_ap_mode = 0;
	int bridge_attach_to_lan = 0, bridge_attach_status;
	int cleanup_status = 0, autoconnect_status;
	int operation_status, operation_errno;

	if (restart_snapshot) {
		mode_status = mode_snapshot_valid ?
			wireless_restart_apcli_start_snapshot_copy(
				restart_snapshot, mode_snapshot, radio_on, 1,
				&i_mode_x, &ssid_configured, &is_wisp,
				&is_ap_mode, &sta_auto) : EINVAL;
	} else {
		mode_status = wireless_apcli_start_snapshot_status(
			1, radio_on, 1, mode_snapshot_valid, mode_snapshot,
			&i_mode_x, &ssid_configured, &is_wisp, &is_ap_mode,
			&sta_auto);
	}
	if (mode_status != 0) {
		errno = mode_status;
		logmessage(LOGNAME,
			   "5GHz AP-client startup deferred: cannot verify mode/SSID/WISP snapshot (status=%d)",
			   mode_status);
		return wireless_apcli_start_fail(ifname_apcli, 1, -mode_status, cleanup_failure_status_out);
	}

	if (radio_on && (i_mode_x == 3 || i_mode_x == 4) && ssid_configured) {
		/* A WISP AP-client is a WAN uplink; unknown router mode is not
		 * proof that attaching it to the LAN bridge is safe. */
		bridge_attach_status = wireless_apcli_bridge_attach_status(
			is_wisp, 0, is_ap_mode, &bridge_attach_to_lan);
		if (bridge_attach_status != 0) {
			errno = bridge_attach_status;
			logmessage(LOGNAME,
				   "5GHz AP-client startup deferred: cannot verify AP/router mode for WISP bridge membership (status=%d)",
				   bridge_attach_status);
			return wireless_apcli_start_fail(ifname_apcli, 1, -bridge_attach_status, cleanup_failure_status_out);
		}

		errno = 0;
		operation_status = wif_control(ifname_apcli, 1);
		operation_errno = errno;
		operation_status = wireless_radio_shutdown_operation_status(
			operation_status, operation_errno);
		if (operation_status != 0) {
			errno = -operation_status;
			return wireless_apcli_start_fail(
				ifname_apcli, 1, operation_status, cleanup_failure_status_out);
		}
		bridge_attach_status = wireless_bridge_membership_record(
			&all_started, ifname_apcli, bridge_attach_to_lan);
		if (bridge_attach_status != 0)
			return wireless_apcli_start_fail(
				ifname_apcli, 1, bridge_attach_status,
				cleanup_failure_status_out);
		if (sta_auto)
#if defined (USE_WID_5G) && (USE_WID_5G==7615 || USE_WID_5G==7915)
		{
			autoconnect_status = wireless_apcli_configure_auto_connect(ifname_apcli, 3);
			if (autoconnect_status != 0)
				return wireless_apcli_start_fail(ifname_apcli, 1, autoconnect_status, cleanup_failure_status_out);
			logmessage(LOGNAME, "Set ApCliAutoConnect to 3");
		}
#else
		{
			autoconnect_status = wireless_apcli_configure_auto_connect(ifname_apcli, 1);
			if (autoconnect_status != 0)
				return wireless_apcli_start_fail(ifname_apcli, 1, autoconnect_status, cleanup_failure_status_out);
			logmessage(LOGNAME, "Set ApCliAutoConnect to 1");
		}
#endif
	} else {
		cleanup_status = wireless_startup_disable_interfaces(
			&all_started, wireless_wl_apcli_ifnames,
			sizeof(wireless_wl_apcli_ifnames) / sizeof(wireless_wl_apcli_ifnames[0]),
			1);
		if (cleanup_status != 0 && cleanup_failure_status_out)
			*cleanup_failure_status_out = cleanup_status;
	}
#endif
#if BOARD_HAS_5G_RADIO
	if (cleanup_status != 0)
		rc_service_lifecycle_restore_errno(
			wireless_radio_startup_failure_errno(0, cleanup_status));
	return wireless_radio_startup_result_with_status(
		all_started, cleanup_status);
#else
	(void)radio_on;
	(void)mode_snapshot_valid;
	(void)mode_snapshot;
	(void)restart_snapshot;
	return 0;
#endif
}

int
start_wifi_apcli_wl(int radio_on)
{
	return start_wifi_apcli_wl_internal(radio_on, 0, 0, NULL, NULL);
}

int
start_wifi_apcli_wl_with_cleanup_status(int radio_on,
					int *cleanup_failure_status_out)
{
	if (!cleanup_failure_status_out)
		return -EINVAL;
	return start_wifi_apcli_wl_internal(
		radio_on, 0, 0, NULL, cleanup_failure_status_out);
}

int
start_wifi_apcli_wl_with_mode_snapshot_and_cleanup_status(
	int radio_on, int mode_x, int *cleanup_failure_status_out)
{
	if (!cleanup_failure_status_out)
		return -EINVAL;
	*cleanup_failure_status_out = 0;
	return start_wifi_apcli_wl_internal(
		radio_on, 1, mode_x, NULL, cleanup_failure_status_out);
}


static int
start_wifi_apcli_rt_internal(int radio_on, int mode_snapshot_valid,
				 int mode_snapshot,
				 const wireless_restart_apcli_start_snapshot_t *restart_snapshot,
				 int *cleanup_failure_status_out)
{
	int all_started = 1;
	const char *ifname_apcli = IFNAME_2G_APCLI;
	int i_mode_x = 0, mode_status;
	int ssid_configured = 0, is_wisp = 0;
	int is_ap_mode = 0, sta_auto = 0;
#if !defined(USE_RT3352_MII)
	int bridge_attach_to_lan = 0, bridge_attach_status;
#endif
	int bridge_managed;
	int cleanup_status = 0, autoconnect_status;
	int operation_status, operation_errno;

	if (cleanup_failure_status_out)
		*cleanup_failure_status_out = 0;

#if defined(USE_RT3352_MII)
	bridge_managed = 0;
#else
	bridge_managed = 1;
#endif
	if (restart_snapshot) {
		mode_status = mode_snapshot_valid ?
			wireless_restart_apcli_start_snapshot_copy(
				restart_snapshot, mode_snapshot, radio_on,
				bridge_managed, &i_mode_x, &ssid_configured,
				&is_wisp, &is_ap_mode, &sta_auto) : EINVAL;
	} else {
		mode_status = wireless_apcli_start_snapshot_status(
			0, radio_on, bridge_managed, mode_snapshot_valid,
			mode_snapshot, &i_mode_x, &ssid_configured, &is_wisp,
			&is_ap_mode, &sta_auto);
	}
	if (mode_status != 0) {
		errno = mode_status;
		logmessage(LOGNAME,
			   "2.4GHz AP-client startup deferred: cannot verify mode/SSID/WISP snapshot (status=%d)",
			   mode_status);
		return wireless_apcli_start_fail(ifname_apcli, bridge_managed, -mode_status, cleanup_failure_status_out);
	}

	if (radio_on && (i_mode_x == 3 || i_mode_x == 4) && ssid_configured) {
#if !defined(USE_RT3352_MII)
		/* A WISP AP-client is a WAN uplink; only bridge it after a
		 * successful mode read proves the device is in AP/bridge mode. */
		bridge_attach_status = wireless_apcli_bridge_attach_status(
			is_wisp, 0, is_ap_mode, &bridge_attach_to_lan);
		if (bridge_attach_status != 0) {
			errno = bridge_attach_status;
			logmessage(LOGNAME,
				   "2.4GHz AP-client startup deferred: cannot verify AP/router mode for WISP bridge membership (status=%d)",
				   bridge_attach_status);
			return wireless_apcli_start_fail(ifname_apcli, bridge_managed, -bridge_attach_status, cleanup_failure_status_out);
		}

#endif
		errno = 0;
		operation_status = wif_control(ifname_apcli, 1);
		operation_errno = errno;
		operation_status = wireless_radio_shutdown_operation_status(
			operation_status, operation_errno);
		if (operation_status != 0) {
			errno = -operation_status;
			return wireless_apcli_start_fail(
				ifname_apcli, bridge_managed, operation_status, cleanup_failure_status_out);
		}
#if !defined(USE_RT3352_MII)
		bridge_attach_status = wireless_bridge_membership_record(
			&all_started, ifname_apcli, bridge_attach_to_lan);
		if (bridge_attach_status != 0)
			return wireless_apcli_start_fail(
				ifname_apcli, bridge_managed, bridge_attach_status,
				cleanup_failure_status_out);
		if (sta_auto)
#if defined (USE_WID_2G) && (USE_WID_2G==7615 || USE_WID_2G==7915)
		{
			autoconnect_status = wireless_apcli_configure_auto_connect(ifname_apcli, 3);
			if (autoconnect_status != 0)
				return wireless_apcli_start_fail(ifname_apcli, bridge_managed, autoconnect_status, cleanup_failure_status_out);
			logmessage(LOGNAME, "Set ApCliAutoConnect to 3");
		}
#else
		{
			autoconnect_status = wireless_apcli_configure_auto_connect(ifname_apcli, 1);
			if (autoconnect_status != 0)
				return wireless_apcli_start_fail(ifname_apcli, 1, autoconnect_status, cleanup_failure_status_out);
			logmessage(LOGNAME, "Set ApCliAutoConnect to 1");
		}
#endif
#endif
	}
else {
		cleanup_status = wireless_startup_disable_interfaces(
			&all_started, wireless_rt_apcli_ifnames,
			sizeof(wireless_rt_apcli_ifnames) / sizeof(wireless_rt_apcli_ifnames[0]),
			bridge_managed);
		if (cleanup_status != 0 && cleanup_failure_status_out)
			*cleanup_failure_status_out = cleanup_status;
	}

	if (cleanup_status != 0)
		rc_service_lifecycle_restore_errno(
			wireless_radio_startup_failure_errno(0, cleanup_status));
	return wireless_radio_startup_result_with_status(
		all_started, cleanup_status);
}

int
start_wifi_apcli_rt(int radio_on)
{
	return start_wifi_apcli_rt_internal(radio_on, 0, 0, NULL, NULL);
}

int
start_wifi_apcli_rt_with_cleanup_status(int radio_on,
					int *cleanup_failure_status_out)
{
	if (!cleanup_failure_status_out)
		return -EINVAL;
	return start_wifi_apcli_rt_internal(
		radio_on, 0, 0, NULL, cleanup_failure_status_out);
}

int
start_wifi_apcli_rt_with_mode_snapshot_and_cleanup_status(
	int radio_on, int mode_x, int *cleanup_failure_status_out)
{
	if (!cleanup_failure_status_out)
		return -EINVAL;
	*cleanup_failure_status_out = 0;
	return start_wifi_apcli_rt_internal(
		radio_on, 1, mode_x, NULL, cleanup_failure_status_out);
}


static int
wireless_apcli_reconnect_command_status(int previous_status,
					const char *ifname_apcli,
					const char *setting, int value)
{
	int command_status, command_errno;

	/* system() uses -1/errno for a fork failure and a positive wait status
	 * for a command failure. Snapshot errno before logging or any later call.
	 */
	errno = 0;
	command_status = doSystem("iwpriv %s set %s=%d",
				  ifname_apcli, setting, value);
	command_errno = errno;
	return wireless_radio_command_status_merge(
		previous_status, command_status, command_errno);
}

int
reconnect_apcli(const char *ifname_apcli, int force)
{
	int is_aband, i_mode_x = 0, sta_auto = 0;
	int status = 0, wait_status, wait_errno;
	int interface_flags, interface_error, interface_status;
	int interface_is_up = 0;
	int mode_status, check_sta_auto = 1;

	if (!ifname_apcli)
		return 0;

	if (strcmp(ifname_apcli, IFNAME_2G_APCLI) == 0)
		is_aband = 0;
#if BOARD_HAS_5G_RADIO
	else if (strcmp(ifname_apcli, IFNAME_5G_APCLI) == 0)
		is_aband = 1;
#endif
	else
		return 0;

	/*
	 * This is a state-changing reconnect path, not a display query. Only
	 * ENODEV proves that an optional AP-client interface is absent; a socket,
	 * permission or ioctl failure must remain visible to the caller.
	 */
	errno = 0;
	interface_flags = get_interface_flags(ifname_apcli);
	interface_error = errno;
	interface_status = wireless_radio_interface_state(
		interface_flags, interface_error, ENODEV, IFF_UP, &interface_is_up);
	if (interface_status != 0) {
		logmessage(LOGNAME,
			   "cannot determine AP-client interface %s state before reconnect (status=%d)",
			   ifname_apcli, interface_status);
		rc_service_lifecycle_restore_errno(-interface_status);
		return interface_status;
	}
	if (!interface_is_up)
		return 0;

#if defined(USE_RT3352_MII)
	if (!is_aband)
		check_sta_auto = 0;
#endif
	mode_status = wireless_apcli_reconnect_snapshot_status(
		is_aband, check_sta_auto, &i_mode_x, &sta_auto);
	if (mode_status != 0) {
		logmessage(LOGNAME,
			   "cannot verify AP-client mode/AutoConnect snapshot before reconnect (status=%d)",
			   mode_status);
		rc_service_lifecycle_restore_errno(mode_status);
		return -mode_status;
	}
	if (i_mode_x != 3 && i_mode_x != 4)
		return 0;

	if (sta_auto) {
		if (is_aband) {
#if defined (USE_WID_5G) && (USE_WID_5G==7615 || USE_WID_5G==7915)
			status = wireless_apcli_reconnect_command_status(
				status, ifname_apcli, "ApCliAutoConnect", 3);
			logmessage(LOGNAME, "Set ApCliAutoConnect to 3");
#else
			status = wireless_apcli_reconnect_command_status(
				status, ifname_apcli, "ApCliAutoConnect", 1);
			logmessage(LOGNAME, "Set ApCliAutoConnect to 1");
#endif
		} else {
#if defined (USE_WID_2G) && (USE_WID_2G==7615 || USE_WID_2G==7915)
			status = wireless_apcli_reconnect_command_status(
				status, ifname_apcli, "ApCliAutoConnect", 3);
			logmessage(LOGNAME, "Set ApCliAutoConnect to 3");
#else
			status = wireless_apcli_reconnect_command_status(
				status, ifname_apcli, "ApCliAutoConnect", 1);
			logmessage(LOGNAME, "Set ApCliAutoConnect to 1");
#endif
		}
	} else if (force) {
		/* Re-enable even if disable or settling wait fails. */
		status = wireless_apcli_reconnect_command_status(
			status, ifname_apcli, "ApCliEnable", 0);
		wait_status = service_wait_microseconds(300000U);
		if (wait_status != 0) {
			wait_errno = errno > 0 ? errno : EIO;
			status = wireless_radio_wait_status_merge(
				status, wait_status, wait_errno);
			logmessage(LOGNAME,
				   "AP-client reconnect settling wait failed on %s (errno=%d)",
				   ifname_apcli, wait_errno);
		}
		status = wireless_apcli_reconnect_command_status(
			status, ifname_apcli, "ApCliEnable", 1);
	}

	if (status != 0) {
		logmessage(LOGNAME, "AP-client reconnect command failed on %s (status=%d)",
			   ifname_apcli, status);
		if (status < 0)
			rc_service_lifecycle_restore_errno(-status);
	}
	return status;
}


typedef struct wireless_restart_restore_context {
    int is_5g;
    int radio_on;
    int mode_x;
    int is_ap_mode;
    wireless_restart_apcli_start_snapshot_t apcli_snapshot;
} wireless_restart_restore_context_t;

static int
wireless_restart_restore_ap(void *opaque)
{
    wireless_restart_restore_context_t *context =
        (wireless_restart_restore_context_t *)opaque;
    int cleanup_status = 0;

    if (!context)
        return -EINVAL;
    return context->is_5g ?
        start_wifi_ap_wl_with_mode_snapshot_and_cleanup_status(
            context->radio_on, context->mode_x, &cleanup_status) :
        start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status(
            context->radio_on, context->mode_x, context->is_ap_mode,
            &cleanup_status);
}

static int
wireless_restart_restore_wds(void *opaque)
{
    wireless_restart_restore_context_t *context =
        (wireless_restart_restore_context_t *)opaque;
    int cleanup_status = 0;

    if (!context)
        return -EINVAL;
    return context->is_5g ?
        start_wifi_wds_wl_with_mode_snapshot_and_cleanup_status(
            context->radio_on, context->mode_x, &cleanup_status) :
        start_wifi_wds_rt_with_mode_snapshot_and_cleanup_status(
            context->radio_on, context->mode_x, &cleanup_status);
}

static int
wireless_restart_restore_apcli(void *opaque)
{
    wireless_restart_restore_context_t *context =
        (wireless_restart_restore_context_t *)opaque;
    int cleanup_status = 0;

    if (!context)
        return -EINVAL;
    return context->is_5g ?
        start_wifi_apcli_wl_internal(
            context->radio_on, 1, context->mode_x,
            &context->apcli_snapshot, &cleanup_status) :
        start_wifi_apcli_rt_internal(
            context->radio_on, 1, context->mode_x,
            &context->apcli_snapshot, &cleanup_status);
}

static int
wireless_restart_restore_band(int is_5g, int radio_on)
{
    static const wireless_restart_restore_ops_t operations = {
        wireless_restart_restore_ap,
        wireless_restart_restore_wds,
        wireless_restart_restore_apcli
    };
    wireless_restart_restore_context_t context;
    int status;
    int isolation_status;
    int wl_mode_x = 0, rt_mode_x = 0, is_ap_mode = 0;
    int snapshot_wl_radio_on = is_5g ? radio_on : 0;
    int snapshot_rt_radio_on = is_5g ? 0 : radio_on;
    int cleanup_status;
    wireless_restart_apcli_start_snapshot_t wl_apcli_snapshot;
    wireless_restart_apcli_start_snapshot_t rt_apcli_snapshot;

    status = wireless_restart_start_snapshot_status(
        0, 0, &snapshot_wl_radio_on, &snapshot_rt_radio_on,
        &wl_mode_x, &rt_mode_x, &is_ap_mode,
        &wl_apcli_snapshot, &rt_apcli_snapshot);
    if (status != 0) {
        errno = status;
        logmessage(LOGNAME,
                   "%s wireless stop rollback cannot restore interfaces without one valid band/mode snapshot (status=%d)",
                   is_5g ? "5GHz" : "2.4GHz", status);
        cleanup_status = wireless_restart_stop_band_with_retry(is_5g);
        if (cleanup_status != 0)
            (void)wireless_guest_restart_fail_closed(cleanup_status);
        rc_service_lifecycle_restore_errno(status);
        return -status;
    }

    context.is_5g = !!is_5g;
    context.radio_on = !!radio_on;
    context.mode_x = is_5g ? wl_mode_x : rt_mode_x;
    context.is_ap_mode = is_ap_mode;
    context.apcli_snapshot = is_5g ?
        wl_apcli_snapshot : rt_apcli_snapshot;
    status = wireless_restart_restore_interfaces(&operations, &context);

    /*
     * Reattaching guest VIFs can reset bridge-port isolation state. Rebuild
     * the shared guest policy after every stop-failure restoration, even
     * when another interface failed to start; fail closed if it cannot be
     * verified. Keep the interface-restore error as the primary result.
     */
    isolation_status = restart_guest_lan_isolation();
    if (isolation_status != 0) {
        logmessage(LOGNAME,
                   "%s wireless stop rollback could not restore guest LAN isolation (status=%d)",
                   context.is_5g ? "5GHz" : "2.4GHz", isolation_status);
        (void)wireless_guest_restart_fail_closed(isolation_status);
    }

    if (status != 0) {
        logmessage(LOGNAME,
                   "%s wireless stop rollback was incomplete (status=%d)",
                   context.is_5g ? "5GHz" : "2.4GHz", status);
    } else if (context.is_5g) {
        if (context.radio_on)
            update_vga_clamp_wl(0);
        LED_CONTROL(LED_SW5G, context.radio_on ? LED_ON : LED_OFF);
    } else {
        if (context.radio_on)
            update_vga_clamp_rt(0);
        LED_CONTROL(LED_SW2G, context.radio_on ? LED_ON : LED_OFF);
    }

    return wireless_restart_rollback_status(status, isolation_status);
}

typedef struct wireless_restart_stop_failure_context {
    int is_5g;
    int radio_on;
} wireless_restart_stop_failure_context_t;

static int
wireless_restart_stop_failure_restore_band(void *opaque)
{
    wireless_restart_stop_failure_context_t *context =
        (wireless_restart_stop_failure_context_t *)opaque;

    return wireless_restart_restore_band(context->is_5g, context->radio_on);
}

static int
wireless_restart_stop_failure_stop_band(void *opaque)
{
    wireless_restart_stop_failure_context_t *context =
        (wireless_restart_stop_failure_context_t *)opaque;

    return context->is_5g ? stop_wifi_all_wl() : stop_wifi_all_rt();
}

static int
wireless_restart_stop_failure_stop_authenticator(void *opaque)
{
    wireless_restart_stop_failure_context_t *context =
        (wireless_restart_stop_failure_context_t *)opaque;

    if (!context)
        return -EINVAL;
    return context->is_5g ? stop_8021x_wl() : stop_8021x_rt();
}

static void
wireless_restart_stop_failure_fail_closed(void *opaque, int status)
{
    wireless_restart_stop_failure_context_t *context =
        (wireless_restart_stop_failure_context_t *)opaque;
    int retry_status;
    int auth_status = 0;
    int guest_status;

    /*
     * Keep the authenticator alive while radio shutdown is uncertain: stopping
     * it first could expose a still-running AP without authentication. Only
     * stop the daemon after a retry confirms that every band interface is down.
     */
    if (!context) {
        logmessage(LOGNAME,
                   "wireless stop rollback fail-closed recovery has no context (status=%d)",
                   status);
        return;
    }
    retry_status = context->is_5g ? stop_wifi_all_wl() : stop_wifi_all_rt();
    if (retry_status == 0) {
        auth_status = context->is_5g ? stop_8021x_wl() : stop_8021x_rt();
        if (auth_status != 0)
            logmessage(LOGNAME,
                       "%s wireless stop rollback fail-closed authenticator retry failed (status=%d)",
                       context->is_5g ? "5GHz" : "2.4GHz", auth_status);
    } else {
        logmessage(LOGNAME,
                   "%s wireless stop rollback fail-closed radio retry remains incomplete (restore_status=%d, retry_status=%d); authenticator remains active until radio shutdown is confirmed",
                   context->is_5g ? "5GHz" : "2.4GHz", status, retry_status);
    }

    guest_status = wireless_guest_restart_fail_closed_with_context(
        "wireless stop rollback cleanup",
        "wireless stop rollback fail-closed recovery",
        status);
    if (guest_status != 0)
        logmessage(LOGNAME,
                   "%s wireless stop rollback guest-isolation cleanup failed (status=%d)",
                   context->is_5g ? "5GHz" : "2.4GHz", guest_status);
}

static void
wireless_restart_auth_start_failure_fail_closed(int is_5g, int radio_on,
                                                  int status)
{
    wireless_restart_stop_failure_context_t context;

    context.is_5g = !!is_5g;
    context.radio_on = !!radio_on;
    wireless_restart_stop_failure_fail_closed(&context, status);
}


static int
wireless_restart_recover_after_stop_failure(int is_5g, int radio_on)
{
    static const wireless_restart_restore_failure_ops_t operations = {
        wireless_restart_stop_failure_restore_band,
        wireless_restart_stop_failure_stop_band,
        wireless_restart_stop_failure_stop_authenticator,
        wireless_restart_stop_failure_fail_closed
    };
    wireless_restart_stop_failure_context_t context;
    int cleanup_status = 0;
    int status;

    context.is_5g = !!is_5g;
    context.radio_on = !!radio_on;
    status = wireless_restart_restore_after_stop_failure(
        &operations, &context, &cleanup_status);
    if (cleanup_status != 0)
        logmessage(LOGNAME,
                   "%s wireless stop rollback cleanup failed (restore_status=%d, cleanup_status=%d)",
                   context.is_5g ? "5GHz" : "2.4GHz", status, cleanup_status);

    return status;
}

/*
 * A failed start can leave the band's VIF set partially active. Retry the
 * full shutdown once before relying on the guest-only fail-closed fallback.
 */
int
wireless_restart_stop_band_with_retry(int is_5g)
{
    int first_status, first_errno;
    int retry_status, retry_errno;
    int result_status;

    errno = 0;
    first_status = is_5g ? stop_wifi_all_wl() : stop_wifi_all_rt();
    first_errno = errno;
    if (first_status == 0) {
        errno = 0;
        return 0;
    }

    errno = 0;
    retry_status = is_5g ? stop_wifi_all_wl() : stop_wifi_all_rt();
    retry_errno = errno;
    if (retry_status == 0)
        logmessage(LOGNAME,
                   "%s wireless startup rollback shutdown recovered on retry (first_status=%d)",
                   is_5g ? "5GHz" : "2.4GHz", first_status);
    else
        logmessage(LOGNAME,
                   "%s wireless startup rollback shutdown remains incomplete (first_status=%d, retry_status=%d)",
                   is_5g ? "5GHz" : "2.4GHz", first_status, retry_status);

    result_status = wireless_restart_stop_retry_status(first_status,
                                                        retry_status);
    errno = wireless_restart_stop_retry_errno(first_status, first_errno,
                                              retry_status, retry_errno);
    return result_status;
}

static void
wireless_restart_reconcile_apcli_wan(int primary_is_5g, int primary_radio_on,
                                     int peer_restarted, int peer_radio_on,
                                     int primary_restore_status,
                                     int peer_restore_status)
{
    int status;

    /*
     * DBDC rollback results are independent per radio. A failed restore on
     * one band must not suppress a WISP on the other band that was restored.
     */
    status = check_apcli_wan_reconcile(
        primary_is_5g, primary_radio_on, peer_restarted, peer_radio_on,
        primary_restore_status == 0,
        !peer_restarted || peer_restore_status == 0);
    if (primary_restore_status != 0 ||
        (peer_restarted && peer_restore_status != 0))
        logmessage(LOGNAME,
                   "%s wireless stop rollback incomplete (primary=%d peer=%d); AP-client WAN is reconciled per band",
                   primary_is_5g ? "5GHz" : "2.4GHz",
                   primary_restore_status, peer_restore_status);

    if (status != 0)
        logmessage(LOGNAME,
                   "%s wireless stop rollback WAN recovery failed (status=%d)",
                   primary_is_5g ? "5GHz" : "2.4GHz", status);
}

#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
/*
 * A DBDC configuration reload stops both bands before starting either one.
 * If the initiating band then fails during startup, the peer's authenticator
 * was already stopped and its interfaces are independent recovery work.
 * Restore that peer instead of leaving a healthy band down unnecessarily.
 */
typedef struct wireless_restart_peer_restore_context {
	int is_5g;
	int radio_on;
	const char *role;
	int failure_status;
} wireless_restart_peer_restore_context_t;

static int
wireless_restart_peer_restore_interfaces(void *opaque)
{
	wireless_restart_peer_restore_context_t *context =
		(wireless_restart_peer_restore_context_t *)opaque;

	if (!context)
		return -EINVAL;
	return wireless_restart_restore_band(context->is_5g, context->radio_on);
}

static int
wireless_restart_peer_start_authenticator(void *opaque)
{
	wireless_restart_peer_restore_context_t *context =
		(wireless_restart_peer_restore_context_t *)opaque;

	if (!context)
		return -EINVAL;
	return context->is_5g ? start_8021x_wl() : start_8021x_rt();
}

static int
wireless_restart_peer_stop_authenticator(void *opaque)
{
	wireless_restart_peer_restore_context_t *context =
		(wireless_restart_peer_restore_context_t *)opaque;

	if (!context)
		return -EINVAL;
	return context->is_5g ? stop_8021x_wl() : stop_8021x_rt();
}

static int
wireless_restart_peer_stop_interfaces(void *opaque)
{
	wireless_restart_peer_restore_context_t *context =
		(wireless_restart_peer_restore_context_t *)opaque;

	if (!context)
		return -EINVAL;
	return wireless_restart_stop_band_with_retry(context->is_5g);
}

static int
wireless_restart_peer_fail_closed_stop_authenticator(void *opaque)
{
	wireless_restart_peer_restore_context_t *context =
		(wireless_restart_peer_restore_context_t *)opaque;

	if (!context)
		return -EINVAL;
	return context->is_5g ? stop_8021x_wl() : stop_8021x_rt();
}

static int
wireless_restart_peer_fail_closed_stop_interfaces(void *opaque)
{
	wireless_restart_peer_restore_context_t *context =
		(wireless_restart_peer_restore_context_t *)opaque;

	if (!context)
		return -EINVAL;
	return wireless_restart_stop_band_with_retry(context->is_5g);
}

static int
wireless_restart_peer_fail_closed_guest_isolation(void *opaque)
{
	wireless_restart_peer_restore_context_t *context =
		(wireless_restart_peer_restore_context_t *)opaque;

	if (!context)
		return -EINVAL;
	return wireless_guest_restart_fail_closed_with_context(
		"DBDC authenticator cleanup",
		"DBDC wireless restore fail-closed recovery",
		context->failure_status);
}

static void
wireless_restart_peer_fail_closed(void *opaque, int status)
{
	static const wireless_restart_peer_fail_closed_ops_t operations = {
		wireless_restart_peer_fail_closed_stop_authenticator,
		wireless_restart_peer_fail_closed_stop_interfaces,
		wireless_restart_peer_fail_closed_guest_isolation
	};
	wireless_restart_peer_restore_context_t *context =
		(wireless_restart_peer_restore_context_t *)opaque;
	int auth_retry_status = 0;
	int interface_retry_status = 0;
	int guest_isolation_status = 0;
	int cleanup_status;

	if (!context) {
		logmessage(LOGNAME,
			   "DBDC wireless restore fail-closed recovery has no context (status=%d)",
			   status);
		return;
	}

	context->failure_status = status;
	cleanup_status = wireless_restart_peer_fail_closed_run(
		&operations, context, &auth_retry_status,
		&interface_retry_status, &guest_isolation_status);
	logmessage(LOGNAME,
		   "%s DBDC final fail-closed cleanup (trigger=%d interface_retry=%d authenticator_stop=%d guest_isolation=%d result=%d; authenticator_stop=-ECANCELED means skipped because interface stop failed)",
		   context->role ? context->role : "peer", status,
		   interface_retry_status, auth_retry_status,
		   guest_isolation_status, cleanup_status);
}

static int
wireless_restart_restore_band_with_authenticator(int is_5g, int radio_on,
						  const char *role)
{
	static const wireless_restart_peer_restore_ops_t operations = {
		wireless_restart_peer_restore_interfaces,
		wireless_restart_peer_start_authenticator,
		wireless_restart_peer_stop_authenticator,
		wireless_restart_peer_stop_interfaces,
		wireless_restart_peer_fail_closed
	};
	wireless_restart_peer_restore_context_t context;
	int status;
	int auth_start_status = 0;
	int auth_cleanup_status = 0;
	int interface_cleanup_status = 0;

	context.is_5g = !!is_5g;
	context.radio_on = !!radio_on;
	context.role = role ? role : "peer";
	context.failure_status = 0;
	status = wireless_restart_peer_restore_run(
		&operations, &context, &auth_start_status,
		&auth_cleanup_status, &interface_cleanup_status);

	if (auth_start_status != 0)
		logmessage(LOGNAME,
			   "%s 802.1X restore failed (status=%d); cleaning up partial authenticator startup",
			   context.role, auth_start_status);
	if (auth_cleanup_status != 0)
		logmessage(LOGNAME,
			   "%s 802.1X cleanup could not confirm daemon shutdown (status=%d)",
			   context.role, auth_cleanup_status);
	if (status != 0)
		logmessage(LOGNAME,
			   "%s DBDC radio restore was incomplete (status=%d)",
			   context.role, status);
	return status;
}

static int
wireless_restart_restore_peer_band(int is_5g, int radio_on)
{
	return wireless_restart_restore_band_with_authenticator(
		is_5g, radio_on, "peer");
}
#endif

int
restart_wifi_wl(int radio_on, int need_reload_conf)
{
	int auth_start_status;
	int auth_start_errno;
	int auth_failure_status;
	int start_status, start_errno;
	int failure_status, failure_errno;
	int restart_errno = 0;
	int result_status;
	int isolation_status = 0;
	int restart_status = 0;
	int stop_status, rollback_status, stop_failure_errno;
	int auth_band_cleanup_status = 0;
	int auth_daemon_cleanup_status = 0;
	int wl_mode_x = 0, rt_mode_x = 0, is_ap_mode = 0;
	int mode_snapshot_status, startup_cleanup_status = 0;
	int snapshot_rt_radio_on = 0;
	wireless_restart_apcli_start_snapshot_t wl_apcli_snapshot;
	wireless_restart_apcli_start_snapshot_t rt_apcli_snapshot;
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
	int peer_band_cleanup_status = 0;
	int rollback_peer_status = 0;
	int auth_restore_mask;
	int auth_peer_cleanup_status = 0;
	int auth_cleanup_status = 0;
	int rt_radio_on = 0;

#endif
#if BOARD_HAS_5G_RADIO
	int marker_status;
	int preflight_status;

	preflight_status = wireless_restart_preflight(
		need_reload_conf, gen_ralink_config_5g);
	if (preflight_status < 0) {
		logmessage(LOGNAME,
			   "Wireless restart aborted: failed to generate 5GHz configuration (status=%d)",
			   preflight_status);
		return preflight_status;
	}
	mode_snapshot_status = wireless_restart_start_snapshot_status(
		!!need_reload_conf,
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
		!!need_reload_conf,
#else
		0,
#endif
		&radio_on, &snapshot_rt_radio_on,
		&wl_mode_x, &rt_mode_x, &is_ap_mode,
		&wl_apcli_snapshot, &rt_apcli_snapshot);
	if (mode_snapshot_status != 0) {
		errno = mode_snapshot_status;
		logmessage(LOGNAME,
			   "5GHz wireless restart aborted before shutdown: cannot capture one coherent radio target/band/AP-client selector snapshot (status=%d)",
			   mode_snapshot_status);
		rc_service_lifecycle_restore_errno(mode_snapshot_status);
		return -mode_snapshot_status;
	}
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
	rt_radio_on = snapshot_rt_radio_on;
#endif
	stop_status = stop_wifi_all_wl();
	if (stop_status < 0) {
		logmessage(LOGNAME, "5GHz wireless restart aborted: previous interfaces did not all stop; restoring them");
		rollback_status = wireless_restart_recover_after_stop_failure(1, radio_on);
		wireless_restart_reconcile_apcli_wan(1, radio_on, 0, 0, rollback_status, 0);
		(void)rollback_status;
		errno = -stop_status;
		return stop_status;
	}
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
	if (need_reload_conf) {
		stop_status = stop_wifi_all_rt();
		if (stop_status < 0) {
			logmessage(LOGNAME, "dual-band wireless restart aborted: 2.4GHz interfaces did not all stop; restoring both radios");
			rollback_status = wireless_restart_recover_after_stop_failure(1, radio_on);
			rollback_peer_status = wireless_restart_recover_after_stop_failure(0, rt_radio_on);
			wireless_restart_reconcile_apcli_wan(
				1, radio_on, need_reload_conf, rt_radio_on,
				rollback_status, rollback_peer_status);
			(void)rollback_status;
			(void)rollback_peer_status;
			errno = -stop_status;
			return stop_status;
		}
	}
#endif
	stop_status = stop_8021x_wl();
	if (stop_status != 0) {
		stop_failure_errno = wireless_restart_failure_errno(stop_status, errno);
		/*
		 * An unsuccessful lifecycle stop is UNKNOWN/FAILED, not proof that
		 * the authenticator is gone. Keep every interface already stopped.
		 */
		logmessage(LOGNAME, "5GHz wireless restart aborted: authenticator stop was not confirmed; leaving stopped interfaces down");
		rollback_status = stop_status;
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
		if (need_reload_conf)
			rollback_peer_status = -EIO;
		wireless_restart_reconcile_apcli_wan(
			1, radio_on, need_reload_conf, rt_radio_on,
			rollback_status, rollback_peer_status);
#else
		wireless_restart_reconcile_apcli_wan(1, radio_on, 0, 0, rollback_status, 0);
#endif
		rc_service_lifecycle_restore_errno(stop_failure_errno);
		return stop_status;
	}
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
	if (need_reload_conf) {
		stop_status = stop_8021x_rt();
		if (stop_status != 0) {
		stop_failure_errno = wireless_restart_failure_errno(stop_status, errno);
			/*
			 * The 2.4GHz authenticator did not reach STOPPED. Restore only
			 * 5GHz, whose authenticator stop was confirmed above.
			 */
			logmessage(LOGNAME, "dual-band wireless restart aborted: 2.4GHz authenticator stop was not confirmed; restoring only 5GHz");
			auth_restore_mask = wireless_restart_auth_restore_mask(0, 1, stop_status);
			rollback_status = (auth_restore_mask &
				WIRELESS_RESTART_AUTH_RESTORE_PRIMARY) ?
				wireless_restart_restore_band_with_authenticator(
					1, radio_on, "primary") : -EIO;
			rollback_peer_status = stop_status;
			wireless_restart_reconcile_apcli_wan(
				1, radio_on, need_reload_conf, rt_radio_on,
				rollback_status, rollback_peer_status);
			rc_service_lifecycle_restore_errno(stop_failure_errno);
		return stop_status;
		}
	}
#endif

	errno = 0;
	marker_status = wireless_restart_publish_marker(
		need_reload_conf, "reload_svc_wl", nvram_set_int_temp);
	if (marker_status != 0) {
		restart_errno = wireless_restart_failure_errno(marker_status, errno);
		errno = restart_errno;
		logmessage(LOGNAME,
			   "5GHz wireless restart reload marker failed; continuing radio startup to restore service (status=%d)",
			   marker_status);
		if (restart_status == 0)
			restart_status = wireless_restart_failure_status(
				marker_status, restart_errno);
	}
	errno = 0;
	start_status = start_wifi_ap_wl_with_mode_snapshot_and_cleanup_status(
			radio_on, wl_mode_x, &startup_cleanup_status);
	if (start_status == 0) {
		errno = 0;
		start_status = start_wifi_wds_wl_with_mode_snapshot_and_cleanup_status(
			radio_on, wl_mode_x, &startup_cleanup_status);
	}
	if (start_status == 0) {
		errno = 0;
		start_status = start_wifi_apcli_wl_internal(
			radio_on, 1, wl_mode_x, &wl_apcli_snapshot,
			&startup_cleanup_status);
	}
	if (start_status < 0) {
		start_errno = wireless_restart_failure_errno(start_status, errno);
		start_status = wireless_restart_failure_status(start_status, errno);
		failure_status = wireless_restart_rollback_status(
			restart_status, start_status);
		failure_errno = restart_status != 0 ? restart_errno : start_errno;
		logmessage(LOGNAME, "5GHz wireless startup incomplete; rolling back interfaces");
		rollback_status = wireless_restart_stop_band_with_retry(1);
		if (wireless_restart_start_failure_requires_guest_fail_closed(
			-EIO, rollback_status)) {
			logmessage(LOGNAME, "5GHz wireless startup rollback was incomplete");
			(void)wireless_guest_restart_fail_closed_with_context(
				"5GHz startup interface cleanup",
				"5GHz wireless startup fail-closed recovery",
				rollback_status);
		}
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
		rollback_peer_status = need_reload_conf ?
			wireless_restart_restore_peer_band(0, rt_radio_on) : 0;
		wireless_restart_reconcile_apcli_wan(
			1, radio_on, need_reload_conf, rt_radio_on,
			-EIO, rollback_peer_status);
#else
		(void)check_apcli_wan_reconcile(1, radio_on, 0, 0, 0, 1);
#endif
		rc_service_lifecycle_restore_errno(failure_errno);
		return failure_status;
	}

	errno = 0;
	auth_start_status = start_8021x_wl();
	if (auth_start_status != 0) {
		auth_start_errno = wireless_restart_failure_errno(
			auth_start_status, errno);
		auth_failure_status = wireless_restart_failure_status(
			auth_start_status, errno);
		failure_status = wireless_restart_rollback_status(
			restart_status, auth_failure_status);
		failure_errno = restart_status != 0 ?
			restart_errno : auth_start_errno;
		logmessage(LOGNAME, "5GHz wireless restart aborted: 802.1X authenticator launch failed (status=%d)", auth_start_status);
		auth_band_cleanup_status = wireless_restart_stop_band_with_retry(1);
		if (wireless_restart_auth_start_cleanup_authenticator_allowed(
				auth_band_cleanup_status))
			auth_daemon_cleanup_status = stop_8021x_wl();
		if (auth_daemon_cleanup_status != 0)
			logmessage(LOGNAME, "5GHz 802.1X startup rollback could not stop authenticator (status=%d)",
				   auth_daemon_cleanup_status);
		rollback_status = wireless_restart_auth_start_cleanup_status(
			auth_band_cleanup_status, auth_daemon_cleanup_status);
		if (wireless_restart_auth_start_cleanup_requires_fail_closed(
			auth_band_cleanup_status, auth_daemon_cleanup_status)) {
			logmessage(LOGNAME, "5GHz wireless restart rollback was incomplete");
			wireless_restart_auth_start_failure_fail_closed(
				1, radio_on, rollback_status);
		}
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
		rollback_peer_status = need_reload_conf ?
			wireless_restart_restore_peer_band(0, rt_radio_on) : 0;
		wireless_restart_reconcile_apcli_wan(
			1, radio_on, need_reload_conf, rt_radio_on,
			-EIO, rollback_peer_status);
#else
		(void)check_apcli_wan_reconcile(1, radio_on, 0, 0, 0, 1);
#endif
		rc_service_lifecycle_restore_errno(failure_errno);
		return failure_status;
	}
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
	if (need_reload_conf) {
		errno = 0;
		start_status = start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status(
			rt_radio_on, rt_mode_x, is_ap_mode, &startup_cleanup_status);
		if (start_status == 0) {
			errno = 0;
			start_status = start_wifi_wds_rt_with_mode_snapshot_and_cleanup_status(
			rt_radio_on, rt_mode_x, &startup_cleanup_status);
		}
		if (start_status == 0) {
			errno = 0;
			start_status = start_wifi_apcli_rt_internal(
			rt_radio_on, 1, rt_mode_x, &rt_apcli_snapshot,
			&startup_cleanup_status);
		}
		if (start_status < 0) {
			start_errno = wireless_restart_failure_errno(start_status, errno);
			start_status = wireless_restart_failure_status(start_status, errno);
			failure_status = wireless_restart_rollback_status(
				restart_status, start_status);
			failure_errno = restart_status != 0 ? restart_errno : start_errno;
			logmessage(LOGNAME, "DBDC 2.4GHz startup incomplete; rolling back both radios");
			auth_band_cleanup_status = wireless_restart_stop_band_with_retry(0);
			if (auth_band_cleanup_status < 0)
				logmessage(LOGNAME, "DBDC 2.4GHz startup rollback was incomplete");
			peer_band_cleanup_status = wireless_restart_stop_band_with_retry(1);
			if (peer_band_cleanup_status < 0)
				logmessage(LOGNAME, "DBDC 5GHz startup rollback was incomplete");
			if (wireless_restart_auth_start_cleanup_authenticator_allowed(
					peer_band_cleanup_status))
				auth_daemon_cleanup_status = stop_8021x_wl();
			if (auth_daemon_cleanup_status != 0)
				logmessage(LOGNAME, "DBDC rollback could not stop the 5GHz 802.1X daemon (status=%d)",
					   auth_daemon_cleanup_status);
			rollback_status = auth_band_cleanup_status;
			rollback_status = wireless_restart_rollback_status(
				rollback_status, peer_band_cleanup_status);
			rollback_status = wireless_restart_rollback_status(
				rollback_status, auth_daemon_cleanup_status);
			if (rollback_status < 0)
				logmessage(LOGNAME, "DBDC dual-band startup rollback was incomplete");
			if (peer_band_cleanup_status != 0 || auth_daemon_cleanup_status != 0)
				wireless_restart_auth_start_failure_fail_closed(
					1, radio_on,
					wireless_restart_auth_start_cleanup_status(
						peer_band_cleanup_status, auth_daemon_cleanup_status));
			if (wireless_restart_start_failure_requires_guest_fail_closed(
				-EIO, rollback_status))
				(void)wireless_guest_restart_fail_closed_with_context(
					"DBDC startup interface cleanup",
					"DBDC wireless startup fail-closed recovery",
					rollback_status);
			/* The rollback above stopped both radios; neither APCLI is available. */
			(void)check_apcli_wan_reconcile(1, radio_on, 1, rt_radio_on, 0, 0);
			rc_service_lifecycle_restore_errno(failure_errno);
			return failure_status;
		}

		errno = 0;
		auth_start_status = start_8021x_rt();
		if (auth_start_status != 0) {
			auth_start_errno = wireless_restart_failure_errno(
				auth_start_status, errno);
			auth_failure_status = wireless_restart_failure_status(
				auth_start_status, errno);
			failure_status = wireless_restart_rollback_status(
				restart_status, auth_failure_status);
			failure_errno = restart_status != 0 ?
				restart_errno : auth_start_errno;
			logmessage(LOGNAME, "DBDC startup aborted: 2.4GHz 802.1X authenticator launch failed (status=%d)", auth_start_status);
			auth_band_cleanup_status = wireless_restart_stop_band_with_retry(0);
			if (wireless_restart_auth_start_cleanup_authenticator_allowed(
					auth_band_cleanup_status))
				auth_peer_cleanup_status = stop_8021x_rt();
			if (auth_peer_cleanup_status != 0)
				logmessage(LOGNAME, "DBDC rollback could not stop the 2.4GHz 802.1X daemon (status=%d)",
					   auth_peer_cleanup_status);
			peer_band_cleanup_status = wireless_restart_stop_band_with_retry(1);
			if (wireless_restart_auth_start_cleanup_authenticator_allowed(
					peer_band_cleanup_status))
				auth_daemon_cleanup_status = stop_8021x_wl();
			if (auth_daemon_cleanup_status != 0)
				logmessage(LOGNAME, "DBDC rollback could not stop the 5GHz 802.1X daemon (status=%d)",
					   auth_daemon_cleanup_status);
			rollback_status = auth_band_cleanup_status;
			rollback_status = wireless_restart_rollback_status(
				rollback_status, auth_peer_cleanup_status);
			rollback_status = wireless_restart_rollback_status(
				rollback_status, peer_band_cleanup_status);
			rollback_status = wireless_restart_rollback_status(
				rollback_status, auth_daemon_cleanup_status);
			if (rollback_status < 0)
				logmessage(LOGNAME, "DBDC dual-band startup rollback was incomplete");
			if (auth_peer_cleanup_status != 0 || auth_band_cleanup_status != 0)
				wireless_restart_auth_start_failure_fail_closed(
					0, rt_radio_on,
					wireless_restart_auth_start_cleanup_status(
						auth_peer_cleanup_status, auth_band_cleanup_status));
			if (auth_daemon_cleanup_status != 0 || peer_band_cleanup_status != 0)
				wireless_restart_auth_start_failure_fail_closed(
					1, radio_on,
					wireless_restart_auth_start_cleanup_status(
						auth_daemon_cleanup_status, peer_band_cleanup_status));
			/* The rollback above stopped both radios; neither APCLI is available. */
			(void)check_apcli_wan_reconcile(1, radio_on, 1, rt_radio_on, 0, 0);
			rc_service_lifecycle_restore_errno(failure_errno);
			return failure_status;
		}
	}
#endif
	errno = 0;
	isolation_status = restart_guest_lan_isolation();
	if (isolation_status != 0) {
		restart_errno = wireless_restart_first_failure_errno(
			restart_errno, isolation_status, errno);
		logmessage(LOGNAME, "5GHz wireless restart: guest LAN isolation failed (status=%d); rolling back all guest APs",
			   isolation_status);
#if defined(BOARD_MT7615_DBDC) || defined(BOARD_MT7915_DBDC)
		isolation_status = wireless_guest_restart_fail_closed(isolation_status);
#else
		isolation_status = wireless_guest_restart_fail_closed(isolation_status);
#endif
	}

	{
		int wan_status, wan_errno;

		errno = 0;
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
		wan_status = check_apcli_wan(
			1, radio_on, need_reload_conf, rt_radio_on);
#else
		wan_status = check_apcli_wan(1, radio_on, 0, 0);
#endif
		wan_errno = errno;
		if (wan_status != 0)
			restart_errno = wireless_restart_first_failure_errno(
				restart_errno, wan_status, wan_errno);
		isolation_status = wireless_radio_restart_status(isolation_status, wan_status);
	}

	if (radio_on) {
		update_vga_clamp_wl(0);
		LED_CONTROL(LED_SW5G, LED_ON);
	}
	{
		int iappd_restart_status, iappd_restart_errno;

		errno = 0;
		iappd_restart_status = system("/usr/bin/iappd.sh restart");
		iappd_restart_errno = errno;
		if (iappd_restart_status != 0 && restart_errno == 0)
			restart_errno = wireless_restart_system_failure_errno(
				iappd_restart_status, iappd_restart_errno);
		iappd_restart_status = wireless_restart_system_status(
			iappd_restart_status, iappd_restart_errno);

		if (iappd_restart_status != 0)
			logmessage(LOGNAME,
				   "Ralink IAPP restart after 5GHz wireless restart failed (status=%d, errno=%d)",
				   iappd_restart_status, iappd_restart_errno);
		isolation_status = wireless_radio_restart_status(
			isolation_status, iappd_restart_status);
	}
#endif
	result_status = wireless_radio_restart_status(restart_status, isolation_status);
	if (result_status != 0)
		rc_service_lifecycle_restore_errno(restart_errno > 0 ? restart_errno : EIO);
	return result_status;
}

int
restart_wifi_rt(int radio_on, int need_reload_conf)
{
	int auth_start_status;
	int auth_start_errno;
	int auth_failure_status;
	int start_status, start_errno;
	int failure_status, failure_errno;
	int restart_errno = 0;
	int result_status;
	int marker_status;
	int preflight_status;
	int isolation_status;
	int restart_status = 0;
	int stop_status, rollback_status, stop_failure_errno;
	int auth_band_cleanup_status = 0;
	int auth_daemon_cleanup_status = 0;
	int wl_mode_x = 0, rt_mode_x = 0, is_ap_mode = 0;
	int mode_snapshot_status, startup_cleanup_status = 0;
	int snapshot_wl_radio_on = 0;
	wireless_restart_apcli_start_snapshot_t wl_apcli_snapshot;
	wireless_restart_apcli_start_snapshot_t rt_apcli_snapshot;
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
	int peer_band_cleanup_status = 0;
	int rollback_peer_status = 0;
	int auth_restore_mask;
	int auth_peer_cleanup_status = 0;
	int auth_cleanup_status = 0;
	int wl_radio_on = 0;

#endif

	preflight_status = wireless_restart_preflight(
		need_reload_conf, gen_ralink_config_2g);
	if (preflight_status < 0) {
		logmessage(LOGNAME,
			   "Wireless restart aborted: failed to generate 2.4GHz configuration (status=%d)",
			   preflight_status);
		return preflight_status;
	}
	mode_snapshot_status = wireless_restart_start_snapshot_status(
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
		!!need_reload_conf,
#else
		0,
#endif
		!!need_reload_conf,
		&snapshot_wl_radio_on, &radio_on,
		&wl_mode_x, &rt_mode_x, &is_ap_mode,
		&wl_apcli_snapshot, &rt_apcli_snapshot);
	if (mode_snapshot_status != 0) {
		errno = mode_snapshot_status;
		logmessage(LOGNAME,
			   "2.4GHz wireless restart aborted before shutdown: cannot capture one coherent radio target/band/AP-client selector snapshot (status=%d)",
			   mode_snapshot_status);
		rc_service_lifecycle_restore_errno(mode_snapshot_status);
		return -mode_snapshot_status;
	}
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
	wl_radio_on = snapshot_wl_radio_on;
#endif
	stop_status = stop_wifi_all_rt();
	if (stop_status < 0) {
		logmessage(LOGNAME, "2.4GHz wireless restart aborted: previous interfaces did not all stop; restoring them");
		rollback_status = wireless_restart_recover_after_stop_failure(0, radio_on);
		wireless_restart_reconcile_apcli_wan(0, radio_on, 0, 0, rollback_status, 0);
		(void)rollback_status;
		errno = -stop_status;
		return stop_status;
	}
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
	if (need_reload_conf) {
		stop_status = stop_wifi_all_wl();
		if (stop_status < 0) {
			logmessage(LOGNAME, "dual-band wireless restart aborted: 5GHz interfaces did not all stop; restoring both radios");
			rollback_status = wireless_restart_recover_after_stop_failure(0, radio_on);
			rollback_peer_status = wireless_restart_recover_after_stop_failure(1, wl_radio_on);
			wireless_restart_reconcile_apcli_wan(
				0, radio_on, need_reload_conf, wl_radio_on,
				rollback_status, rollback_peer_status);
			(void)rollback_status;
			(void)rollback_peer_status;
			errno = -stop_status;
			return stop_status;
		}
	}
#endif
	stop_status = stop_8021x_rt();
	if (stop_status != 0) {
		stop_failure_errno = wireless_restart_failure_errno(stop_status, errno);
		/*
		 * An unsuccessful lifecycle stop is UNKNOWN/FAILED, not proof that
		 * the authenticator is gone. Keep every interface already stopped.
		 */
		logmessage(LOGNAME, "2.4GHz wireless restart aborted: authenticator stop was not confirmed; leaving stopped interfaces down");
		rollback_status = stop_status;
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
		if (need_reload_conf)
			rollback_peer_status = -EIO;
		wireless_restart_reconcile_apcli_wan(
			0, radio_on, need_reload_conf, wl_radio_on,
			rollback_status, rollback_peer_status);
#else
		wireless_restart_reconcile_apcli_wan(0, radio_on, 0, 0, rollback_status, 0);
#endif
		rc_service_lifecycle_restore_errno(stop_failure_errno);
		return stop_status;
	}
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
	if (need_reload_conf) {
		stop_status = stop_8021x_wl();
		if (stop_status != 0) {
		stop_failure_errno = wireless_restart_failure_errno(stop_status, errno);
			/*
			 * The 5GHz authenticator did not reach STOPPED. Restore only
			 * 2.4GHz, whose authenticator stop was confirmed above.
			 */
			logmessage(LOGNAME, "dual-band wireless restart aborted: 5GHz authenticator stop was not confirmed; restoring only 2.4GHz");
			auth_restore_mask = wireless_restart_auth_restore_mask(0, 1, stop_status);
			rollback_status = (auth_restore_mask &
				WIRELESS_RESTART_AUTH_RESTORE_PRIMARY) ?
				wireless_restart_restore_band_with_authenticator(
					0, radio_on, "primary") : -EIO;
			rollback_peer_status = stop_status;
			wireless_restart_reconcile_apcli_wan(
				0, radio_on, need_reload_conf, wl_radio_on,
				rollback_status, rollback_peer_status);
			rc_service_lifecycle_restore_errno(stop_failure_errno);
		return stop_status;
		}
	}
#endif

	errno = 0;
	marker_status = wireless_restart_publish_marker(
		need_reload_conf, "reload_svc_rt", nvram_set_int_temp);
	if (marker_status != 0) {
		restart_errno = wireless_restart_failure_errno(marker_status, errno);
		errno = restart_errno;
		logmessage(LOGNAME,
			   "2.4GHz wireless restart reload marker failed; continuing radio startup to restore service (status=%d)",
			   marker_status);
		if (restart_status == 0)
			restart_status = wireless_restart_failure_status(
				marker_status, restart_errno);
	}
	errno = 0;
	start_status = start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status(
			radio_on, rt_mode_x, is_ap_mode, &startup_cleanup_status);
	if (start_status == 0) {
		errno = 0;
		start_status = start_wifi_wds_rt_with_mode_snapshot_and_cleanup_status(
			radio_on, rt_mode_x, &startup_cleanup_status);
	}
	if (start_status == 0) {
		errno = 0;
		start_status = start_wifi_apcli_rt_internal(
			radio_on, 1, rt_mode_x, &rt_apcli_snapshot,
			&startup_cleanup_status);
	}
	if (start_status < 0) {
		start_errno = wireless_restart_failure_errno(start_status, errno);
		start_status = wireless_restart_failure_status(start_status, errno);
		failure_status = wireless_restart_rollback_status(
			restart_status, start_status);
		failure_errno = restart_status != 0 ? restart_errno : start_errno;
		logmessage(LOGNAME, "2.4GHz wireless startup incomplete; rolling back interfaces");
		rollback_status = wireless_restart_stop_band_with_retry(0);
		if (wireless_restart_start_failure_requires_guest_fail_closed(
			-EIO, rollback_status)) {
			logmessage(LOGNAME, "2.4GHz wireless startup rollback was incomplete");
			(void)wireless_guest_restart_fail_closed_with_context(
				"2.4GHz startup interface cleanup",
				"2.4GHz wireless startup fail-closed recovery",
				rollback_status);
		}
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
		rollback_peer_status = need_reload_conf ?
			wireless_restart_restore_peer_band(1, wl_radio_on) : 0;
		wireless_restart_reconcile_apcli_wan(
			0, radio_on, need_reload_conf, wl_radio_on,
			-EIO, rollback_peer_status);
#else
		(void)check_apcli_wan_reconcile(0, radio_on, 0, 0, 0, 1);
#endif
		rc_service_lifecycle_restore_errno(failure_errno);
		return failure_status;
	}

	errno = 0;
	auth_start_status = start_8021x_rt();
	if (auth_start_status != 0) {
		auth_start_errno = wireless_restart_failure_errno(
			auth_start_status, errno);
		auth_failure_status = wireless_restart_failure_status(
			auth_start_status, errno);
		failure_status = wireless_restart_rollback_status(
			restart_status, auth_failure_status);
		failure_errno = restart_status != 0 ?
			restart_errno : auth_start_errno;
		logmessage(LOGNAME, "2.4GHz wireless restart aborted: 802.1X authenticator launch failed (status=%d)", auth_start_status);
		auth_band_cleanup_status = wireless_restart_stop_band_with_retry(0);
		if (wireless_restart_auth_start_cleanup_authenticator_allowed(
				auth_band_cleanup_status))
			auth_daemon_cleanup_status = stop_8021x_rt();
		if (auth_daemon_cleanup_status != 0)
			logmessage(LOGNAME, "2.4GHz 802.1X startup rollback could not stop authenticator (status=%d)",
				   auth_daemon_cleanup_status);
		rollback_status = wireless_restart_auth_start_cleanup_status(
			auth_band_cleanup_status, auth_daemon_cleanup_status);
		if (wireless_restart_auth_start_cleanup_requires_fail_closed(
			auth_band_cleanup_status, auth_daemon_cleanup_status)) {
			logmessage(LOGNAME, "2.4GHz wireless restart rollback was incomplete");
			wireless_restart_auth_start_failure_fail_closed(
				0, radio_on, rollback_status);
		}
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
		rollback_peer_status = need_reload_conf ?
			wireless_restart_restore_peer_band(1, wl_radio_on) : 0;
		wireless_restart_reconcile_apcli_wan(
			0, radio_on, need_reload_conf, wl_radio_on,
			-EIO, rollback_peer_status);
#else
		(void)check_apcli_wan_reconcile(0, radio_on, 0, 0, 0, 1);
#endif
		rc_service_lifecycle_restore_errno(failure_errno);
		return failure_status;
	}
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
	if (need_reload_conf) {
		errno = 0;
		start_status = start_wifi_ap_wl_with_mode_snapshot_and_cleanup_status(
			wl_radio_on, wl_mode_x, &startup_cleanup_status);
		if (start_status == 0) {
			errno = 0;
			start_status = start_wifi_wds_wl_with_mode_snapshot_and_cleanup_status(
			wl_radio_on, wl_mode_x, &startup_cleanup_status);
		}
		if (start_status == 0) {
			errno = 0;
			start_status = start_wifi_apcli_wl_internal(
			wl_radio_on, 1, wl_mode_x, &wl_apcli_snapshot,
			&startup_cleanup_status);
		}
		if (start_status < 0) {
			start_errno = wireless_restart_failure_errno(start_status, errno);
			start_status = wireless_restart_failure_status(start_status, errno);
			failure_status = wireless_restart_rollback_status(
				restart_status, start_status);
			failure_errno = restart_status != 0 ? restart_errno : start_errno;
			logmessage(LOGNAME, "DBDC 5GHz startup incomplete; rolling back both radios");
			auth_band_cleanup_status = wireless_restart_stop_band_with_retry(1);
			if (auth_band_cleanup_status < 0)
				logmessage(LOGNAME, "DBDC 5GHz startup rollback was incomplete");
			peer_band_cleanup_status = wireless_restart_stop_band_with_retry(0);
			if (peer_band_cleanup_status < 0)
				logmessage(LOGNAME, "DBDC 2.4GHz startup rollback was incomplete");
			if (wireless_restart_auth_start_cleanup_authenticator_allowed(
					peer_band_cleanup_status))
				auth_daemon_cleanup_status = stop_8021x_rt();
			if (auth_daemon_cleanup_status != 0)
				logmessage(LOGNAME, "DBDC rollback could not stop the 2.4GHz 802.1X daemon (status=%d)",
					   auth_daemon_cleanup_status);
			rollback_status = auth_band_cleanup_status;
			rollback_status = wireless_restart_rollback_status(
				rollback_status, peer_band_cleanup_status);
			rollback_status = wireless_restart_rollback_status(
				rollback_status, auth_daemon_cleanup_status);
			if (rollback_status < 0)
				logmessage(LOGNAME, "DBDC dual-band startup rollback was incomplete");
			if (peer_band_cleanup_status != 0 || auth_daemon_cleanup_status != 0)
				wireless_restart_auth_start_failure_fail_closed(
					0, radio_on,
					wireless_restart_auth_start_cleanup_status(
						peer_band_cleanup_status, auth_daemon_cleanup_status));
			if (wireless_restart_start_failure_requires_guest_fail_closed(
				-EIO, rollback_status))
				(void)wireless_guest_restart_fail_closed_with_context(
					"DBDC startup interface cleanup",
					"DBDC wireless startup fail-closed recovery",
					rollback_status);
			/* The rollback above stopped both radios; neither APCLI is available. */
			(void)check_apcli_wan_reconcile(0, radio_on, 1, wl_radio_on, 0, 0);
			rc_service_lifecycle_restore_errno(failure_errno);
			return failure_status;
		}

		errno = 0;
		auth_start_status = start_8021x_wl();
		if (auth_start_status != 0) {
			auth_start_errno = wireless_restart_failure_errno(
				auth_start_status, errno);
			auth_failure_status = wireless_restart_failure_status(
				auth_start_status, errno);
			failure_status = wireless_restart_rollback_status(
				restart_status, auth_failure_status);
			failure_errno = restart_status != 0 ?
				restart_errno : auth_start_errno;
			logmessage(LOGNAME, "DBDC startup aborted: 5GHz 802.1X authenticator launch failed (status=%d)", auth_start_status);
			auth_band_cleanup_status = wireless_restart_stop_band_with_retry(1);
			if (wireless_restart_auth_start_cleanup_authenticator_allowed(
					auth_band_cleanup_status))
				auth_peer_cleanup_status = stop_8021x_wl();
			if (auth_peer_cleanup_status != 0)
				logmessage(LOGNAME, "DBDC rollback could not stop the 5GHz 802.1X daemon (status=%d)",
					   auth_peer_cleanup_status);
			peer_band_cleanup_status = wireless_restart_stop_band_with_retry(0);
			if (wireless_restart_auth_start_cleanup_authenticator_allowed(
					peer_band_cleanup_status))
				auth_daemon_cleanup_status = stop_8021x_rt();
			if (auth_daemon_cleanup_status != 0)
				logmessage(LOGNAME, "DBDC rollback could not stop the 2.4GHz 802.1X daemon (status=%d)",
					   auth_daemon_cleanup_status);
			rollback_status = auth_band_cleanup_status;
			rollback_status = wireless_restart_rollback_status(
				rollback_status, auth_peer_cleanup_status);
			rollback_status = wireless_restart_rollback_status(
				rollback_status, peer_band_cleanup_status);
			rollback_status = wireless_restart_rollback_status(
				rollback_status, auth_daemon_cleanup_status);
			if (rollback_status < 0)
				logmessage(LOGNAME, "DBDC dual-band startup rollback was incomplete");
			if (auth_peer_cleanup_status != 0 || auth_band_cleanup_status != 0)
				wireless_restart_auth_start_failure_fail_closed(
					1, wl_radio_on,
					wireless_restart_auth_start_cleanup_status(
						auth_peer_cleanup_status, auth_band_cleanup_status));
			if (auth_daemon_cleanup_status != 0 || peer_band_cleanup_status != 0)
				wireless_restart_auth_start_failure_fail_closed(
					0, radio_on,
					wireless_restart_auth_start_cleanup_status(
						auth_daemon_cleanup_status, peer_band_cleanup_status));
			/* The rollback above stopped both radios; neither APCLI is available. */
			(void)check_apcli_wan_reconcile(0, radio_on, 1, wl_radio_on, 0, 0);
			rc_service_lifecycle_restore_errno(failure_errno);
			return failure_status;
		}
	}
#endif
	errno = 0;
	isolation_status = restart_guest_lan_isolation();
	if (isolation_status != 0) {
		restart_errno = wireless_restart_first_failure_errno(
			restart_errno, isolation_status, errno);
		logmessage(LOGNAME, "2.4GHz wireless restart: guest LAN isolation failed (status=%d); rolling back all guest APs",
			   isolation_status);
#if defined(BOARD_MT7615_DBDC) || defined(BOARD_MT7915_DBDC)
		isolation_status = wireless_guest_restart_fail_closed(isolation_status);
#else
		isolation_status = wireless_guest_restart_fail_closed(isolation_status);
#endif
	}

	{
		int wan_status, wan_errno;

		errno = 0;
#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
		wan_status = check_apcli_wan(
			0, radio_on, need_reload_conf, wl_radio_on);
#else
		wan_status = check_apcli_wan(0, radio_on, 0, 0);
#endif
		wan_errno = errno;
		if (wan_status != 0)
			restart_errno = wireless_restart_first_failure_errno(
				restart_errno, wan_status, wan_errno);
		isolation_status = wireless_radio_restart_status(isolation_status, wan_status);
	}

	if (radio_on) {
		update_vga_clamp_rt(0);
		LED_CONTROL(LED_SW2G, LED_ON);
	}
	{
		int iappd_restart_status, iappd_restart_errno;

		errno = 0;
		iappd_restart_status = system("/usr/bin/iappd.sh restart");
		iappd_restart_errno = errno;
		if (iappd_restart_status != 0 && restart_errno == 0)
			restart_errno = wireless_restart_system_failure_errno(
				iappd_restart_status, iappd_restart_errno);
		iappd_restart_status = wireless_restart_system_status(
			iappd_restart_status, iappd_restart_errno);

		if (iappd_restart_status != 0)
			logmessage(LOGNAME,
				   "Ralink IAPP restart after 2.4GHz wireless restart failed (status=%d, errno=%d)",
				   iappd_restart_status, iappd_restart_errno);
		isolation_status = wireless_radio_restart_status(
			isolation_status, iappd_restart_status);
	}
	result_status = wireless_radio_restart_status(restart_status, isolation_status);
	if (result_status != 0)
		rc_service_lifecycle_restore_errno(restart_errno > 0 ? restart_errno : EIO);
	return result_status;
}

int
wireless_nvram_get_int_status(const char *name, int *value)
{
	char *stored_value = NULL;
	int api_result, saved_errno, status;

	if (!name || !name[0] || !value)
		return EINVAL;
	errno = 0;
	api_result = nvram_get_checked(name, &stored_value);
	saved_errno = errno;
	status = wireless_radio_nvram_int_status(
		api_result, saved_errno, stored_value, 0, value);
	if (status != 0)
		return status;
	if (strcmp(name, "wl_mode_x") == 0 || strcmp(name, "rt_mode_x") == 0)
		return wireless_radio_mode_x_resolve(0, *value, value);
	return 0;
}

static int
wireless_nvram_get_text_status(const char *name, const char **value)
{
	char *stored_value = NULL;
	int api_result, saved_errno, status;

	if (!name || !name[0] || !value)
		return EINVAL;
	*value = "";
	errno = 0;
	api_result = nvram_get_checked(name, &stored_value);
	saved_errno = errno;
	status = rc_wan_nvram_read_status(api_result, saved_errno);
	if (status != 0)
		return status;
	if (api_result == 0)
		return 0;
	if (!stored_value)
		return EIO;

	/* Inspect this cache-owned value before issuing another NVRAM read. */
	*value = stored_value;
	return 0;
}


static int
wireless_auth_start_snapshot_begin(void *context)
{
	if (!context) { errno=EINVAL; return -1; }
	errno=0;
	return nvram_transaction_begin((struct nvram_transaction *)context);
}
static int
wireless_auth_start_snapshot_end(void *context)
{
	if (!context) { errno=EINVAL; return -1; }
	errno=0;
	return nvram_transaction_end((struct nvram_transaction *)context);
}
static int
wireless_auth_start_config_snapshot_read(int is_5g,int include_auth_mode,
	struct wireless_auth_start_config_snapshot *snapshot)
{
	struct nvram_transaction transaction;
	if(is_5g!=0&&is_5g!=1)return EINVAL;
	return wireless_auth_start_config_snapshot_read_with(
		is_5g?"wl_KickStaRssiLow":"rt_KickStaRssiLow",
		is_5g?"wl_AssocReqRssiThres":"rt_AssocReqRssiThres",
		is_5g?"wl_auth_mode":"rt_auth_mode",include_auth_mode,
		wireless_auth_start_snapshot_begin,wireless_apcli_snapshot_get,
		wireless_auth_start_snapshot_end,&transaction,snapshot);
}

static int
wireless_inic_start_config_snapshot_read(
	struct wireless_inic_start_config_snapshot *snapshot)
{
	struct nvram_transaction transaction;

	return wireless_inic_start_config_snapshot_read_with(
		"inic_disable", "rt_auth_mode",
		wireless_auth_start_snapshot_begin, wireless_apcli_snapshot_get,
		wireless_auth_start_snapshot_end, &transaction, snapshot);
}

int is_need_8021x(char *auth_mode)
{
	if (!auth_mode)
		return 0;
	if (!strcmp(auth_mode, "wpa") ||
	    !strcmp(auth_mode, "wpa2") ||
	    !strcmp(auth_mode, "radius"))
		return 1;

	return 0;
}

int
start_8021x_wl(void)
{
	int start_status = 0;
	int wl_KickStaRssiLow = 0, wl_AssocReqRssiThres = 0;
	int status, read_status = 0, operation_errno;
	int include_auth_mode = 0, main_ap_ready = 0;
	struct wireless_auth_start_config_snapshot auth_config;
#if BOARD_HAS_5G_RADIO
	int interface_flags, interface_error, interface_status;
	int main_ap_was_ready = 0;
#endif
	const char *wifname;

#if BOARD_HAS_5G_RADIO
	int radio_on = 0;

	read_status = wireless_radio_restart_target_status(1, &radio_on);
	if (read_status != 0) {
		errno = read_status;
		logmessage(LOGNAME,
			   "5GHz 802.1X startup deferred: cannot resolve effective radio schedule (status=%d)",
			   read_status);
		errno = read_status;
		return read_status;
	}
	if (!radio_on)
		return 0;

	/*
	 * Probe the exact main AP before the legacy any-VIF lookup. That lookup
	 * deliberately maps interface-probe errors to "down"; it must not let an
	 * inaccessible main AP silently skip the required authenticator check.
	 */
	interface_flags = get_interface_flags(IFNAME_5G_MAIN);
	interface_error = interface_flags < 0 ? (errno > 0 ? errno : EIO) : 0;
	interface_status = wireless_radio_main_ap_vif_ready(
		interface_flags, interface_error, ENODEV, IFF_UP, &main_ap_ready);
	if (interface_status != 0) {
		interface_status = -interface_status;
		errno = -interface_status;
		logmessage(LOGNAME,
			   "5GHz 802.1X startup deferred: cannot inspect main AP interface (status=%d)",
			   interface_status);
		errno = -interface_status;
		return interface_status;
	}
	main_ap_was_ready = main_ap_ready;
#endif

	wifname = find_wlan_if_up(1);
	/* No active VIF remains to receive the per-radio RSSI settings. */
	if (!wifname) {
#if BOARD_HAS_5G_RADIO
		/* A main AP confirmed UP must not be hidden by a failed second probe. */
		if (main_ap_ready) {
			errno = EIO;
			logmessage(LOGNAME,
				   "5GHz 802.1X startup deferred: main AP probe became unavailable");
			rc_service_lifecycle_restore_errno(EIO);
			return -EIO;
		}
#endif
		return 0;
	}


#if BOARD_HAS_5G_RADIO
	/*
	 * find_wlan_if_up() probes the main AP again while scanning all VIFs and
	 * deliberately collapses probe errors. Reconfirm the exact daemon target
	 * after that scan so a race cannot let a guest VIF authorize a stale
	 * main-AP readiness sample.
	 */
	interface_flags = get_interface_flags(IFNAME_5G_MAIN);
	interface_error = interface_flags < 0 ? (errno > 0 ? errno : EIO) : 0;
	interface_status = wireless_radio_main_ap_vif_ready(
		interface_flags, interface_error, ENODEV, IFF_UP, &main_ap_ready);
	if (interface_status != 0) {
		interface_status = -interface_status;
		errno = -interface_status;
		logmessage(LOGNAME,
			   "5GHz 802.1X startup deferred: cannot confirm main AP interface (status=%d)",
			   interface_status);
		errno = -interface_status;
		return interface_status;
	}
	interface_status = wireless_radio_main_ap_recheck_status(
		main_ap_was_ready, main_ap_ready);
	if (interface_status != 0) {
		interface_status = -interface_status;
		errno = -interface_status;
		logmessage(LOGNAME,
			   "5GHz 802.1X startup aborted: main AP went down during VIF discovery (status=%d)",
			   interface_status);
		errno = -interface_status;
		return interface_status;
	}

	include_auth_mode = main_ap_ready;
#else
	include_auth_mode = 0;
#endif
	read_status = wireless_auth_start_config_snapshot_read(
		1, include_auth_mode, &auth_config);
	if (read_status != 0) {
		errno = read_status;
		logmessage(LOGNAME,
			   "5GHz 802.1X startup deferred: cannot read coherent startup configuration (status=%d)",
			   read_status);
		errno = read_status;
		return read_status;
	}
	wl_KickStaRssiLow = auth_config.kick_sta_rssi_low;
	wl_AssocReqRssiThres = auth_config.assoc_req_rssi_thres;
#if BOARD_HAS_5G_RADIO
	if (main_ap_ready && auth_config.requires_8021x) {
		int bridge_readiness_status = lan_interface_readiness_status();
		int bridge_start_error = rc_lan_interface_bound_service_start_error(bridge_readiness_status);
		if (bridge_start_error != 0) {
			errno = bridge_start_error;
			logmessage(LOGNAME, "5GHz 802.1X authenticator startup refused: br0 readiness is not confirmed (status=%d)", bridge_start_error);
			errno = bridge_start_error;
			return bridge_start_error;
		}
		errno = 0;
		start_status = eval("rt2860apd", "-i", IFNAME_5G_MAIN);
		operation_errno = errno;
		start_status = rc_service_eval_failure_errno(start_status, operation_errno);
		if (start_status != 0)
			logmessage(LOGNAME, "802.1X 5GHz authenticator launch failed (status=%d)", start_status);
	}
#endif


	errno = 0;
	status = doSystem("iwpriv %s set %s=%d",
			  wifname, "KickStaRssiLow", wl_KickStaRssiLow);
	operation_errno = errno;
	status = rc_service_system_command_status(status, operation_errno);
	if (status != 0)
		logmessage(LOGNAME,
			   "5GHz RSSI kick threshold update failed (status=%d)", status);
	start_status = wireless_radio_status_merge(start_status, status);

	errno = 0;
	status = doSystem("iwpriv %s set %s=%d",
			  wifname, "AssocReqRssiThres", wl_AssocReqRssiThres);
	operation_errno = errno;
	status = rc_service_system_command_status(status, operation_errno);
	if (status != 0)
		logmessage(LOGNAME,
			   "5GHz association RSSI threshold update failed (status=%d)", status);
	start_status = wireless_radio_status_merge(start_status, status);
	if (start_status != 0)
		rc_service_lifecycle_restore_errno(
			wireless_radio_startup_failure_errno(0, start_status));
	return start_status;
}


int
start_8021x_rt(void)
{
	int start_status = 0;
	int rt_KickStaRssiLow = 0, rt_AssocReqRssiThres = 0;
	int status, read_status = 0, operation_errno;
	int include_auth_mode = 0;
	int interface_flags, interface_error, interface_status, main_ap_ready = 0;
	int main_ap_was_ready = 0;
	struct wireless_auth_start_config_snapshot auth_config;
	const char *wifname;

#if !defined(USE_RT3352_MII)
	int radio_on = 0;

	read_status = wireless_radio_restart_target_status(0, &radio_on);
	if (read_status != 0) {
		errno = read_status;
		logmessage(LOGNAME,
			   "2.4GHz 802.1X startup deferred: cannot resolve effective radio schedule (status=%d)",
			   read_status);
		errno = read_status;
		return read_status;
	}
	if (!radio_on)
		return 0;
#endif

	/*
	 * Probe the exact main AP before the legacy any-VIF lookup. That lookup
	 * maps interface-probe errors to "down", so it cannot gate authenticator
	 * startup safely by itself.
	 */
	interface_flags = get_interface_flags(IFNAME_2G_MAIN);
	interface_error = interface_flags < 0 ? (errno > 0 ? errno : EIO) : 0;
	interface_status = wireless_radio_main_ap_vif_ready(
		interface_flags, interface_error, ENODEV, IFF_UP, &main_ap_ready);
	if (interface_status != 0) {
		interface_status = -interface_status;
		errno = -interface_status;
		logmessage(LOGNAME,
			   "2.4GHz 802.1X startup deferred: cannot inspect main AP interface (status=%d)",
			   interface_status);
		errno = -interface_status;
		return interface_status;
	}
	main_ap_was_ready = main_ap_ready;

	wifname = find_wlan_if_up(0);
	/* No active VIF remains to receive the per-radio RSSI settings. */
	if (!wifname) {
		/* A main AP confirmed UP must not be hidden by a failed second probe. */
		if (main_ap_ready) {
			errno = EIO;
			logmessage(LOGNAME,
				   "2.4GHz 802.1X startup deferred: main AP probe became unavailable");
			rc_service_lifecycle_restore_errno(EIO);
			return -EIO;
		}
		return 0;
	}


	/*
	 * find_wlan_if_up() probes the main AP again while scanning all VIFs and
	 * deliberately collapses probe errors. Reconfirm the exact daemon target
	 * after that scan so a race cannot let a guest VIF authorize a stale
	 * main-AP readiness sample.
	 */
	interface_flags = get_interface_flags(IFNAME_2G_MAIN);
	interface_error = interface_flags < 0 ? (errno > 0 ? errno : EIO) : 0;
	interface_status = wireless_radio_main_ap_vif_ready(
		interface_flags, interface_error, ENODEV, IFF_UP, &main_ap_ready);
	if (interface_status != 0) {
		interface_status = -interface_status;
		errno = -interface_status;
		logmessage(LOGNAME,
			   "2.4GHz 802.1X startup deferred: cannot confirm main AP interface (status=%d)",
			   interface_status);
		errno = -interface_status;
		return interface_status;
	}
	interface_status = wireless_radio_main_ap_recheck_status(
		main_ap_was_ready, main_ap_ready);
	if (interface_status != 0) {
		interface_status = -interface_status;
		errno = -interface_status;
		logmessage(LOGNAME,
			   "2.4GHz 802.1X startup aborted: main AP went down during VIF discovery (status=%d)",
			   interface_status);
		errno = -interface_status;
		return interface_status;
	}

	include_auth_mode = main_ap_ready;
	read_status = wireless_auth_start_config_snapshot_read(
		0, include_auth_mode, &auth_config);
	if (read_status != 0) {
		errno = read_status;
		logmessage(LOGNAME,
			   "2.4GHz 802.1X startup deferred: cannot read coherent startup configuration (status=%d)",
		   read_status);
		errno = read_status;
		return read_status;
	}
	rt_KickStaRssiLow = auth_config.kick_sta_rssi_low;
	rt_AssocReqRssiThres = auth_config.assoc_req_rssi_thres;
	if (main_ap_ready && auth_config.requires_8021x) {
		int bridge_readiness_status = lan_interface_readiness_status();
		int bridge_start_error = rc_lan_interface_bound_service_start_error(bridge_readiness_status);
		if (bridge_start_error != 0) {
			errno = bridge_start_error;
			logmessage(LOGNAME, "2.4GHz 802.1X authenticator startup refused: br0 readiness is not confirmed (status=%d)", bridge_start_error);
			errno = bridge_start_error;
			return bridge_start_error;
		}
		errno = 0;
		start_status = eval("rtinicapd", "-i", IFNAME_2G_MAIN);
		operation_errno = errno;
		start_status = rc_service_eval_failure_errno(start_status, operation_errno);
		if (start_status != 0)
			logmessage(LOGNAME, "802.1X 2.4GHz authenticator launch failed (status=%d)", start_status);
	}



	errno = 0;
	status = doSystem("iwpriv %s set %s=%d",
			  wifname, "KickStaRssiLow", rt_KickStaRssiLow);
	operation_errno = errno;
	status = rc_service_system_command_status(status, operation_errno);
	if (status != 0)
		logmessage(LOGNAME,
			   "2.4GHz RSSI kick threshold update failed (status=%d)", status);
	start_status = wireless_radio_status_merge(start_status, status);

	errno = 0;
	status = doSystem("iwpriv %s set %s=%d",
			  wifname, "AssocReqRssiThres", rt_AssocReqRssiThres);
	operation_errno = errno;
	status = rc_service_system_command_status(status, operation_errno);
	if (status != 0)
		logmessage(LOGNAME,
			   "2.4GHz association RSSI threshold update failed (status=%d)", status);
	start_status = wireless_radio_status_merge(start_status, status);
	if (start_status != 0)
		rc_service_lifecycle_restore_errno(
			wireless_radio_startup_failure_errno(0, start_status));
	return start_status;
}


static int
wireless_stop_8021x_service(const char *process_name)
{
	char *svcs[2];
	struct process_snapshot snapshot;
	enum process_presence presence;
	int command_status, command_errno, scan_error;
	int status, stop_errno;

	if (!process_name || !process_name[0]) {
		errno = EINVAL;
		return -EINVAL;
	}
	svcs[0] = (char *)process_name;
	svcs[1] = NULL;
	errno = 0;
	command_status = kill_services(svcs, 3, 1);
	command_errno = errno > 0 ? errno :
		(command_status > 0 ? command_status : EIO);
	memset(&snapshot, 0, sizeof(snapshot));
	snapshot.state = PROCESS_PRESENCE_UNKNOWN;
	presence = process_inventory_scan(process_name, &snapshot);
	scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	status = wireless_restart_authenticator_stop_status(
		command_status, presence == PROCESS_PRESENCE_ABSENT,
		presence == PROCESS_PRESENCE_RUNNING, scan_error);
	if (status != 0) {
		stop_errno = wireless_restart_authenticator_stop_errno(
			command_status, command_errno,
			presence == PROCESS_PRESENCE_RUNNING, scan_error);
		logmessage(LOGNAME,
			   "802.1X authenticator %s stop incomplete (command_status=%d, process_state=%d, scan_error=%d)",
			   process_name, command_status, presence, scan_error);
		rc_service_lifecycle_restore_errno(stop_errno);
	}
	return status;
}

int
stop_8021x_wl(void)
{
#if BOARD_HAS_5G_RADIO
	return wireless_stop_8021x_service("rt2860apd");
#else
	return 0;
#endif
}

int
stop_8021x_rt(void)
{
	return wireless_stop_8021x_service("rtinicapd");
}

int
stop_8021x_all(void)
{
	int wl_status, wl_errno, rt_status, rt_errno;
	wl_status = stop_8021x_wl();
	wl_errno = errno;
	rt_status = stop_8021x_rt();
	rt_errno = errno;
	if (wl_status != 0) {
		errno = wl_errno > 0 ? wl_errno : EIO;
		return wl_status;
	}
	if (rt_status != 0) {
		errno = rt_errno > 0 ? rt_errno : EIO;
		return rt_status;
	}
	return 0;
}

int 
is_radio_on_wl(void)
{
#if BOARD_HAS_5G_RADIO
#if defined(USE_IWPRIV_RADIO_5G)
	int is_on = 0;
	int status = wireless_radio_power_status(1, &is_on);

	return wireless_radio_display_power_value(status, is_on);
#else
	return is_interface_up(IFNAME_5G_MAIN) ||
	       is_interface_up(IFNAME_5G_GUEST) ||
	       is_interface_up(IFNAME_5G_APCLI) ||
	       is_interface_up(IFNAME_5G_WDS0) ||
	       is_interface_up(IFNAME_5G_WDS1) ||
	       is_interface_up(IFNAME_5G_WDS2) ||
	       is_interface_up(IFNAME_5G_WDS3);
#endif
#else
	return 0;
#endif
}

int 
is_radio_on_rt(void)
{
#if defined(USE_IWPRIV_RADIO_2G) || defined(USE_RT3352_MII)
	int is_on = 0;
	int status = wireless_radio_power_status(0, &is_on);

	return wireless_radio_display_power_value(status, is_on);
#else
	return is_interface_up(IFNAME_2G_MAIN) ||
	       is_interface_up(IFNAME_2G_GUEST) ||
	       is_interface_up(IFNAME_2G_APCLI) ||
	       is_interface_up(IFNAME_2G_WDS0) ||
	       is_interface_up(IFNAME_2G_WDS1) ||
	       is_interface_up(IFNAME_2G_WDS2) ||
	       is_interface_up(IFNAME_2G_WDS3);
#endif
}

static int
wireless_radio_interface_state_checked(const char *ifname, int *is_up)
{
	int interface_flags;
	int interface_error;

	if (!ifname || !is_up)
		return -EINVAL;

	errno = 0;
	interface_flags = get_interface_flags(ifname);
	interface_error = errno;
	return wireless_radio_interface_state(interface_flags, interface_error,
					      ENODEV, IFF_UP, is_up);
}

#if BOARD_HAS_5G_RADIO
static const char *const wireless_radio_wl_interfaces[] = {
	IFNAME_5G_MAIN, IFNAME_5G_GUEST, IFNAME_5G_APCLI,
	IFNAME_5G_WDS0, IFNAME_5G_WDS1, IFNAME_5G_WDS2, IFNAME_5G_WDS3
};
#endif

static const char *const wireless_radio_rt_interfaces[] = {
	IFNAME_2G_MAIN, IFNAME_2G_GUEST, IFNAME_2G_APCLI,
	IFNAME_2G_WDS0, IFNAME_2G_WDS1, IFNAME_2G_WDS2, IFNAME_2G_WDS3
};

/*
 * Take a tri-state snapshot of every optional VIF before resolving the
 * historical OR-based radio state. This also gates MLME-backed chipsets:
 * WDS/AP-client/guest-only modes may have no primary AP interface UP.
 * ENODEV is absence, not an error; other probe failures remain visible when
 * none of the interfaces is known up.
 */
static int
wireless_radio_interfaces_state_checked(const char *const *ifnames,
					 size_t interface_count, int *is_up)
{
	wireless_radio_interface_snapshot_t snapshots[7];
	size_t i;

	if (!ifnames || !is_up ||
	    interface_count > sizeof(snapshots) / sizeof(snapshots[0]))
		return -EINVAL;

	for (i = 0; i < interface_count; ++i) {
		int interface_is_up = 0;

		snapshots[i].status = wireless_radio_interface_state_checked(
			ifnames[i], &interface_is_up);
		snapshots[i].is_up = interface_is_up;
	}
	return wireless_radio_interfaces_any_up_status(
		snapshots, interface_count, is_up);
}

/*
 * Status-bearing form of is_radio_on_* for control/notification paths. The
 * legacy boolean accessors remain for display callers, but must not be used
 * to decide whether a requested transition is a no-op when MLME NVRAM is
 * unreadable.
 */
int
wireless_radio_power_status(int is_5g, int *is_on)
{
	int interface_is_up = 0;
	int status;

	if (!is_on || (is_5g != 0 && is_5g != 1))
		return -EINVAL;
	*is_on = 0;

	if (is_5g) {
#if BOARD_HAS_5G_RADIO
		status = wireless_radio_interfaces_state_checked(
			wireless_radio_wl_interfaces,
			sizeof(wireless_radio_wl_interfaces) /
			sizeof(wireless_radio_wl_interfaces[0]), &interface_is_up);
		if (status != 0)
			return status;
		if (!interface_is_up)
			return 0;
#if defined(USE_IWPRIV_RADIO_5G)
		{
			wireless_mlme_radio_context_t context;
			int mlme_on = 0;

			context.ifname = NULL;
			context.band_name = "5GHz";
			context.state_name = "mlme_radio_wl";
			context.publish_state = mlme_state_wl;
			status = wireless_mlme_radio_get_power(&context, &mlme_on);
			if (status != 0)
				return -status;
			*is_on = mlme_on;
		}
#else
		*is_on = interface_is_up;
#endif
#endif
		return 0;
	}

	status = wireless_radio_interfaces_state_checked(
		wireless_radio_rt_interfaces,
		sizeof(wireless_radio_rt_interfaces) /
		sizeof(wireless_radio_rt_interfaces[0]), &interface_is_up);
	if (status != 0)
		return status;
	if (!interface_is_up)
		return 0;

#if defined(USE_IWPRIV_RADIO_2G) || defined(USE_RT3352_MII)
	{
		wireless_mlme_radio_context_t context;
		int mlme_on = 0;

		context.ifname = NULL;
		context.band_name = "2.4GHz";
		context.state_name = "mlme_radio_rt";
		context.publish_state = mlme_state_rt;
		status = wireless_mlme_radio_get_power(&context, &mlme_on);
		if (status != 0)
			return -status;
		*is_on = mlme_on;
	}
#else
	*is_on = interface_is_up;
#endif
	return 0;
}

int 
is_radio_allowed_wl(void)
{
	return timecheck_wifi(1, "radio_date_x", "radio_time_x", "radio_time2_x");
}

int 
is_radio_allowed_rt(void)
{
	return timecheck_wifi(0, "radio_date_x", "radio_time_x", "radio_time2_x");
}

int 
is_guest_allowed_wl(void)
{
	if (get_enabled_guest_wl())
		return timecheck_wifi(1, "guest_date_x", "guest_time_x", "guest_time2_x");
	return 0;
}

int 
is_guest_allowed_rt(void)
{
	if (get_enabled_guest_rt())
		return timecheck_wifi(0, "guest_date_x", "guest_time_x", "guest_time2_x");
	return 0;
}

int
control_radio_wl(int radio_on, int manual)
{
	int is_radio_changed = 0;
	int was_on = 0;
	int status;

	radio_on = !!radio_on;
	status = wireless_radio_power_status(1, &was_on);
	if (status != 0)
		return status;

#if BOARD_HAS_5G_RADIO
	if (was_on != radio_on) {
#if defined(USE_IWPRIV_RADIO_5G)
		status = mlme_radio_wl_apply(radio_on);
		if (status != 0)
			return status;
		status = check_apcli_wan(1, radio_on, 0, 0);
		if (status != 0)
			return wireless_radio_restart_status(0, status);
#else
		status = restart_wifi_wl(radio_on, 0);
		if (status != 0)
			return wireless_radio_restart_status(0, status);
#endif
		is_radio_changed = 1;
	}

	if (is_radio_changed && !manual)
		logmessage("WiFi scheduler", "5GHz radio: %s", radio_on ? "ON" : "OFF");
#endif

	return is_radio_changed;
}

int
control_radio_rt(int radio_on, int manual)
{
	int is_radio_changed = 0;
	int was_on = 0;
	int status;

	radio_on = !!radio_on;
	status = wireless_radio_power_status(0, &was_on);
	if (status != 0)
		return status;

	if (was_on != radio_on) {
#if defined(USE_IWPRIV_RADIO_2G) || defined(USE_RT3352_MII)
		status = mlme_radio_rt_apply(radio_on);
		if (status != 0)
			return status;
		status = check_apcli_wan(0, radio_on, 0, 0);
		if (status != 0)
			return wireless_radio_restart_status(0, status);
#else
		status = restart_wifi_rt(radio_on, 0);
		if (status != 0)
			return wireless_radio_restart_status(0, status);
#endif
		is_radio_changed = 1;
	}

	if (is_radio_changed && !manual)
		logmessage("WiFi scheduler", "2.4GHz radio: %s", radio_on ? "ON" : "OFF");

	return is_radio_changed;
}

static void
wireless_guest_isolation_record(wireless_guest_isolation_status_t *status,
				const char *operation, int operation_status);

static int
wireless_guest_bridge_membership_record(wireless_guest_isolation_status_t *status,
				       const char *operation,
				       const char *ifname, int is_add)
{
	int operation_status, operation_errno, status_code;

	errno = 0;
	operation_status = br_add_del_if(IFNAME_BR, ifname, is_add);
	operation_errno = errno;
	status_code = wireless_radio_bridge_membership_operation_status(
		is_add, operation_status, operation_errno);
	wireless_guest_isolation_record(status, operation, status_code);
	/* Preserve the normalized failure across logging/status aggregation. */
	errno = status_code != 0 ? -status_code : 0;
	return status_code;
}

int
control_guest_wl(int guest_on, int manual)
{
	int is_ap_changed = 0;
	wireless_guest_isolation_status_t control_status;
#if BOARD_HAS_5G_RADIO
	const char *ifname_ap = IFNAME_5G_GUEST;
	const char *bridge_ifname = IFNAME_5G_GUEST;
	int radio_on = 0;
	int i_mode_x = 0;
	int operation_status, operation_errno;
	int isolation_status;
	int state_status;
	int down_status, down_errno;
	int activation_policy_status = 0;
	int main_is_up = 0;
	int guest_is_up = 0;
	int rollback_candidate = 0;
	int rollback_on_unknown = 0;
	unsigned int rollback_failures_before;
#endif

	wireless_guest_isolation_status_reset(&control_status);
#if BOARD_HAS_5G_RADIO
	if (guest_on) {
		activation_policy_status = wireless_guest_activation_snapshot_status(
			1, &radio_on, &i_mode_x);
		if (activation_policy_status != 0) {
			errno = activation_policy_status;
			logmessage(LOGNAME,
				   "5GHz guest AP activation deferred: cannot read coherent radio/mode snapshot (status=%d)",
				   activation_policy_status);
			wireless_guest_isolation_status_record(&control_status,
				"read coherent 5GHz radio and mode before guest activation",
				activation_policy_status);
		}
		if (wireless_guest_activation_policy_rollback_required(
				activation_policy_status, radio_on, i_mode_x, 0, 0)) {
			rollback_on_unknown = 1;
			goto finish_wl;
		}
		if (!radio_on || i_mode_x == 1 || i_mode_x == 3) {
			state_status = wireless_guest_interface_state_checked(ifname_ap,
								      &guest_is_up);
			wireless_guest_isolation_status_record(&control_status,
				"inspect 5GHz guest AP state while radio activation is disabled",
				state_status);
			if (wireless_guest_activation_policy_rollback_required(
				    0, radio_on, i_mode_x, state_status, guest_is_up)) {
				if (state_status != 0) {
					rollback_on_unknown = 1;
				} else {
					rollback_candidate = 1;
					wireless_guest_isolation_status_record(&control_status,
						"guest AP active while radio or mode disallows AP",
						-ENETDOWN);
				}
				goto finish_wl;
			}
			return 0;
		}
	}

	if (guest_on) {
		state_status = wireless_guest_interface_state_checked(IFNAME_5G_MAIN,
							      &main_is_up);
		wireless_guest_isolation_status_record(&control_status,
			"inspect 5GHz main AP state before guest activation", state_status);
		if (wireless_guest_activation_unknown_requires_rollback(guest_on, state_status)) {
			rollback_on_unknown = 1;
			goto finish_wl;
		}
		
	}

	state_status = wireless_guest_interface_state_checked(ifname_ap, &guest_is_up);
	wireless_guest_isolation_status_record(&control_status,
		"inspect 5GHz guest AP state", state_status);
	if (guest_on && wireless_guest_main_ap_down_requires_rollback(
		main_is_up, state_status, guest_is_up)) {
		if (state_status != 0) {
			rollback_on_unknown = 1;
		} else {
			rollback_candidate = 1;
			wireless_guest_isolation_status_record(&control_status,
				"guest AP active while main AP is down", -ENETDOWN);
		}
		goto finish_wl;
	}
	if (wireless_guest_activation_unknown_requires_rollback(guest_on, state_status)) {
		rollback_on_unknown = 1;
		goto finish_wl;
	}
	/* A confirmed-down guest VIF remains a no-op while the main AP is down. */
	if (guest_on && !main_is_up)
		return 0;

	if (guest_on) {
		if (guest_is_up) {
			isolation_status = restart_guest_lan_isolation();
			wireless_guest_isolation_record(&control_status,
				"verify 5GHz guest isolation before bridge update", isolation_status);
			if (isolation_status != 0)
				goto finish_wl;
		} else {
			rollback_candidate = 1;
		}
		operation_status = wireless_guest_bridge_membership_record(&control_status,
			"attach 5GHz guest AP to LAN bridge", ifname_ap, 1);
		if (operation_status != 0)
			goto finish_wl;
		if (!guest_is_up) {
			isolation_status = restart_guest_lan_isolation();
			wireless_guest_isolation_record(&control_status,
				"stage 5GHz guest isolation before AP activation", isolation_status);
			if (isolation_status != 0)
				goto finish_wl;
			errno = 0;
			operation_status = wif_control(ifname_ap, 1);
			operation_errno = errno;
			operation_status = wireless_radio_shutdown_operation_status(
				operation_status, operation_errno);
			wireless_guest_isolation_record(&control_status,
				"bring up 5GHz guest AP", operation_status);
			if (operation_status != 0)
				goto finish_wl;
			is_ap_changed = 1;
		}
		operation_status = wif_control_m2u(1, ifname_ap);
		wireless_guest_isolation_record(&control_status,
			"configure 5GHz guest AP multicast-to-unicast", operation_status);
	} else {
		/* Unknown state still triggers best-effort down and bridge detach. */
		if (state_status != 0 || guest_is_up) {
			errno = 0;
			down_status = wif_control(ifname_ap, 0);
			down_errno = errno;
			down_status = wireless_radio_interface_rollback_down_status(
				state_status, down_status, down_errno);
			wireless_guest_isolation_record(&control_status,
				"bring down 5GHz guest AP", down_status);
			if (down_status == 0 && guest_is_up)
				is_ap_changed = 1;
		}
		operation_status = wireless_guest_bridge_membership_record(&control_status,
			"detach 5GHz guest AP from LAN bridge", ifname_ap, 0);
	}
finish_wl:
	isolation_status = restart_guest_lan_isolation();
	wireless_guest_isolation_record(&control_status,
		"reapply guest LAN isolation after 5GHz guest update", isolation_status);
	/*
	 * The isolation policy is shared across bands. A failure while enabling
	 * OR disabling this guest can leave the peer band exposed; take every
	 * available guest AP offline rather than rolling back only this VIF.
	 */
	if (wireless_guest_shared_isolation_failure_requires_global_rollback(isolation_status)) {
		(void)wireless_guest_restart_fail_closed(isolation_status);
	} else if (control_status.first_status != 0 &&
		   (!guest_on || rollback_candidate || rollback_on_unknown)) {
		rollback_failures_before = control_status.failure_count;
		wireless_guest_ap_rollback(ifname_ap, bridge_ifname, NULL, &control_status);
		isolation_status = restart_guest_lan_isolation();
		wireless_guest_isolation_record(&control_status,
			"reconcile guest LAN isolation after 5GHz AP rollback", isolation_status);
		if (wireless_guest_rollback_failure_requires_global_rollback(
			    rollback_failures_before, control_status.failure_count))
			(void)wireless_guest_restart_fail_closed(control_status.first_status);
		else if (wireless_guest_shared_isolation_failure_requires_global_rollback(isolation_status))
			(void)wireless_guest_restart_fail_closed(isolation_status);
	}

	if (is_ap_changed && !manual &&
	    wireless_guest_isolation_status_result(&control_status) == 0)
		logmessage("WiFi scheduler", "5GHz guest AP: %s", guest_on ? "ON" : "OFF");
#endif

	if (control_status.first_status != 0)
		logmessage(LOGNAME,
			"5GHz guest AP control incomplete: %s failed first (status=%d; failed_operations=%u)",
			control_status.first_operation ? control_status.first_operation : "unknown",
			control_status.first_status, control_status.failure_count);
	return wireless_guest_isolation_control_result(is_ap_changed, &control_status);
}

int
control_guest_rt(int guest_on, int manual)
{
	int is_ap_changed = 0;
	wireless_guest_isolation_status_t control_status;
	int operation_status, operation_errno;
	int isolation_status;
	int state_status;
	int down_status, down_errno;
	int main_is_up = 0;
	int guest_is_up = 0;
	int rollback_candidate = 0;
	int rollback_on_unknown = 0;
	unsigned int rollback_failures_before;
	const char *ifname_ap = wireless_guest_rt_interface_ifname();
	int radio_on = 0, radio_status;
	int i_mode_x = 0, mode_status;
	int activation_policy_status = 0;
#if defined(USE_RT3352_MII)
	int is_ap_mode = 0, ap_mode_status, ap_mode_known = 0;
	int bridge_cleanup_status;
	unsigned int bridge_cleanup_mask = 0U;
	const char *bridge_ifname = IFNAME_INIC_GUEST_VLAN;
#else
	const char *bridge_ifname = IFNAME_2G_GUEST;
#endif

	wireless_guest_isolation_status_reset(&control_status);
	if (guest_on) {
#if defined(USE_RT3352_MII)
		/* Include wan_route_x so iNIC bridge selection matches this radio generation. */
		activation_policy_status =
			wireless_guest_activation_snapshot_status_with_ap_mode(
				0, &radio_on, &i_mode_x, &is_ap_mode);
		if (activation_policy_status == 0) {
			ap_mode_known = 1;
			bridge_ifname = wireless_guest_rt_bridge_ifname(is_ap_mode);
		}
#else
		activation_policy_status = wireless_guest_activation_snapshot_status(
			0, &radio_on, &i_mode_x);
#endif
		if (activation_policy_status != 0) {
			errno = activation_policy_status;
			logmessage(LOGNAME,
				   "2.4GHz guest AP activation deferred: cannot read coherent radio/mode snapshot (status=%d)",
				   activation_policy_status);
			wireless_guest_isolation_status_record(&control_status,
				"read coherent 2.4GHz radio and mode before guest activation",
				activation_policy_status);
		}
		if (wireless_guest_activation_policy_rollback_required(
				activation_policy_status, radio_on, i_mode_x, 0, 0)) {
			rollback_on_unknown = 1;
			goto finish_rt;
		}
		if (!radio_on || i_mode_x == 1 || i_mode_x == 3) {
			state_status = wireless_guest_interface_state_checked(ifname_ap,
								      &guest_is_up);
			wireless_guest_isolation_status_record(&control_status,
				"inspect 2.4GHz guest AP state while radio activation is disabled",
				state_status);
			if (wireless_guest_activation_policy_rollback_required(
				    0, radio_on, i_mode_x, state_status, guest_is_up)) {
				if (state_status != 0) {
					rollback_on_unknown = 1;
				} else {
					rollback_candidate = 1;
					wireless_guest_isolation_status_record(&control_status,
						"guest AP active while radio or mode disallows AP",
						-ENETDOWN);
				}
				goto finish_rt;
			}
			return 0;
		}
	}
#if defined(USE_RT3352_MII)
	/*
	 * Guest activation already captured AP/router mode with rt_radio_x and
	 * rt_mode_x. A disable request can follow a mode transition, so its old
	 * bridge membership cannot be inferred from the current selector.
	 */
	if (!guest_on) {
		ap_mode_status = get_ap_mode_status(&is_ap_mode);
		if (ap_mode_status == 0) {
			ap_mode_known = 1;
			bridge_ifname = wireless_guest_rt_bridge_ifname(is_ap_mode);
		} else {
			errno = ap_mode_status;
			logmessage(LOGNAME,
				   "2.4GHz guest AP control cannot verify AP/router mode (status=%d)",
				   ap_mode_status);
			wireless_guest_isolation_status_record(&control_status,
				"verify AP/router mode for iNIC guest bridge", ap_mode_status);
		}
		bridge_cleanup_status = wireless_guest_rt_bridge_cleanup_mask(
			ap_mode_status, is_ap_mode, &bridge_cleanup_mask);
		if (bridge_cleanup_status != 0) {
			wireless_guest_isolation_status_record(&control_status,
				"select RT guest bridge cleanup targets", bridge_cleanup_status);
			/* Invalid selector data must not narrow fail-closed cleanup. */
			bridge_cleanup_mask =
				WIRELESS_GUEST_RT_BRIDGE_CLEANUP_AP |
				WIRELESS_GUEST_RT_BRIDGE_CLEANUP_ROUTER;
		}
	}
#endif
	if (guest_on) {
		state_status = wireless_guest_interface_state_checked(IFNAME_2G_MAIN,
							      &main_is_up);
		wireless_guest_isolation_status_record(&control_status,
			"inspect 2.4GHz main AP state before guest activation", state_status);
		if (wireless_guest_activation_unknown_requires_rollback(guest_on, state_status)) {
			rollback_on_unknown = 1;
			goto finish_rt;
		}
		
	}

	state_status = wireless_guest_interface_state_checked(ifname_ap, &guest_is_up);
	wireless_guest_isolation_status_record(&control_status,
		"inspect 2.4GHz guest AP state", state_status);
	if (guest_on && wireless_guest_main_ap_down_requires_rollback(
		main_is_up, state_status, guest_is_up)) {
		if (state_status != 0) {
			rollback_on_unknown = 1;
		} else {
			rollback_candidate = 1;
			wireless_guest_isolation_status_record(&control_status,
				"guest AP active while main AP is down", -ENETDOWN);
		}
		goto finish_rt;
	}
	if (wireless_guest_activation_unknown_requires_rollback(guest_on, state_status)) {
		rollback_on_unknown = 1;
		goto finish_rt;
	}
	/* A confirmed-down guest VIF remains a no-op while the main AP is down. */
	if (guest_on && !main_is_up)
		return 0;

	if (guest_on) {
		if (guest_is_up) {
			isolation_status = restart_guest_lan_isolation();
			wireless_guest_isolation_record(&control_status,
				"verify 2.4GHz guest isolation before bridge update", isolation_status);
			if (isolation_status != 0)
				goto finish_rt;
		} else {
			rollback_candidate = 1;
		}
#if defined(USE_RT3352_MII)
		if (ap_mode_known && !is_ap_mode) {
			operation_status = wireless_guest_bridge_membership_record(&control_status,
				"attach iNIC guest VLAN to LAN bridge",
				IFNAME_INIC_GUEST_VLAN, 1);
			if (operation_status != 0)
				goto finish_rt;
		}
#else
		operation_status = wireless_guest_bridge_membership_record(&control_status,
			"attach 2.4GHz guest AP to LAN bridge", ifname_ap, 1);
		if (operation_status != 0)
			goto finish_rt;
#endif
		if (!guest_is_up) {
			isolation_status = restart_guest_lan_isolation();
			wireless_guest_isolation_record(&control_status,
				"stage 2.4GHz guest isolation before AP activation", isolation_status);
			if (isolation_status != 0)
				goto finish_rt;
			errno = 0;
			operation_status = wif_control(ifname_ap, 1);
			operation_errno = errno;
			operation_status = wireless_radio_shutdown_operation_status(
				operation_status, operation_errno);
			wireless_guest_isolation_record(&control_status,
				"bring up 2.4GHz guest AP", operation_status);
			if (operation_status != 0)
				goto finish_rt;
			is_ap_changed = 1;
		}
#if !defined(USE_RT3352_MII)
		operation_status = wif_control_m2u(0, ifname_ap);
		wireless_guest_isolation_record(&control_status,
			"configure 2.4GHz guest AP multicast-to-unicast", operation_status);
#endif
	} else {
		/* Unknown state still triggers best-effort down and bridge detach. */
		if (state_status != 0 || guest_is_up) {
			errno = 0;
			down_status = wif_control(ifname_ap, 0);
			down_errno = errno;
			down_status = wireless_radio_interface_rollback_down_status(
				state_status, down_status, down_errno);
			wireless_guest_isolation_record(&control_status,
				"bring down 2.4GHz guest AP", down_status);
			if (down_status == 0 && guest_is_up)
				is_ap_changed = 1;
		}
#if defined(USE_RT3352_MII)
		/*
		 * Mode may have changed since this VIF was attached. Detach both
		 * possible ports even when the current selector is readable.
		 */
		if (bridge_cleanup_mask & WIRELESS_GUEST_RT_BRIDGE_CLEANUP_AP)
			(void)wireless_guest_bridge_membership_record(&control_status,
				"detach AP-mode 2.4GHz guest bridge port from LAN bridge",
				IFNAME_2G_GUEST, 0);
		if (bridge_cleanup_mask & WIRELESS_GUEST_RT_BRIDGE_CLEANUP_ROUTER)
			(void)wireless_guest_bridge_membership_record(&control_status,
				"detach router-mode iNIC guest VLAN from LAN bridge",
				IFNAME_INIC_GUEST_VLAN, 0);
#else
		operation_status = wireless_guest_bridge_membership_record(&control_status,
			"detach 2.4GHz guest AP from LAN bridge", ifname_ap, 0);
#endif
	}

finish_rt:
	isolation_status = restart_guest_lan_isolation();
	wireless_guest_isolation_record(&control_status,
		"reapply guest LAN isolation after 2.4GHz guest update", isolation_status);
	/*
	 * The isolation policy is shared across bands. A failure while enabling
	 * OR disabling this guest can leave the peer band exposed; take every
	 * available guest AP offline rather than rolling back only this VIF.
	 */
	if (wireless_guest_shared_isolation_failure_requires_global_rollback(isolation_status)) {
		(void)wireless_guest_restart_fail_closed(isolation_status);
	} else if (control_status.first_status != 0 &&
		   (!guest_on || rollback_candidate || rollback_on_unknown)) {
		rollback_failures_before = control_status.failure_count;
#if defined(USE_RT3352_MII)
		/* Every RT3352 rollback must account for a stale pre-transition port. */
		wireless_guest_ap_rollback(ifname_ap, IFNAME_2G_GUEST,
					   IFNAME_INIC_GUEST_VLAN, &control_status);
#else
		wireless_guest_ap_rollback(ifname_ap, bridge_ifname, NULL, &control_status);
#endif
		isolation_status = restart_guest_lan_isolation();
		wireless_guest_isolation_record(&control_status,
			"reconcile guest LAN isolation after 2.4GHz AP rollback", isolation_status);
		if (wireless_guest_rollback_failure_requires_global_rollback(
			    rollback_failures_before, control_status.failure_count))
			(void)wireless_guest_restart_fail_closed(control_status.first_status);
		else if (wireless_guest_shared_isolation_failure_requires_global_rollback(isolation_status))
			(void)wireless_guest_restart_fail_closed(isolation_status);
	}

	if (is_ap_changed && !manual &&
	    wireless_guest_isolation_status_result(&control_status) == 0)
		logmessage("WiFi scheduler", "2.4GHz guest AP: %s", guest_on ? "ON" : "OFF");

	if (control_status.first_status != 0)
		logmessage(LOGNAME,
			"2.4GHz guest AP control incomplete: %s failed first (status=%d; failed_operations=%u)",
			control_status.first_operation ? control_status.first_operation : "unknown",
			control_status.first_status, control_status.failure_count);
	return wireless_guest_isolation_control_result(is_ap_changed, &control_status);
}
static void
wireless_guest_isolation_record(wireless_guest_isolation_status_t *status,
				const char *operation, int operation_status)
{
	/* Record the failure before logging, which may overwrite errno. */
	wireless_guest_isolation_status_record(status, operation, operation_status);
	if (operation_status != 0)
		logmessage(LOGNAME, "guest LAN isolation operation '%s' failed (status=%d)",
			   operation, operation_status);
	if (status && status->first_status != 0)
		errno = status->first_errno > 0 ? status->first_errno : EIO;
}


static int
wireless_guest_isolation_snapshot_begin(void *context)
{
	if (!context) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_begin((struct nvram_transaction *)context);
}

static int
wireless_guest_isolation_snapshot_get(void *context, const char *name,
				      char **value)
{
	if (!context || !name || !name[0] || !value) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_get((struct nvram_transaction *)context,
				     name, value);
}

static int
wireless_guest_isolation_snapshot_end(void *context)
{
	if (!context) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_end((struct nvram_transaction *)context);
}

static int
wireless_guest_isolation_snapshot_parse_mode(int api_result, int saved_errno,
					      const char *value, int *is_ap_mode)
{
	return rc_ap_mode_read_status(api_result, saved_errno, value,
				      is_ap_mode);
}

static int
wireless_guest_isolation_snapshot_parse_flag(int api_result, int saved_errno,
					      const char *value, int *enabled)
{
	int configured_value = 0;
	int read_status;

	read_status = rc_wan_nvram_read_int_status(
		api_result, saved_errno, value, 0, &configured_value);
	return wireless_guest_isolation_nvram_flag_status(
		read_status, configured_value, enabled);
}

static void
ebtables_filter_guest_ap(const char *wifname, int is_aband, int i_need_dhcp,
			 wireless_guest_isolation_status_t *status)
{
	int operation_status;
#if defined (USE_IPV6)
	static const int guest_ipv6_control_icmp_types[] = {
		WIRELESS_GUEST_IPV6_ICMP_ROUTER_SOLICITATION,
		WIRELESS_GUEST_IPV6_ICMP_NEIGHBOR_SOLICITATION,
		WIRELESS_GUEST_IPV6_ICMP_NEIGHBOR_ADVERTISEMENT
	};
	unsigned int type_index;
	int icmp_type;
#endif
#if !BOARD_HAS_5G_RADIO
	(void)is_aband;
#endif
	if (i_need_dhcp) {
		errno = 0;
		operation_status = doSystem("ebtables -A %s -i %s -p IPv4 --ip-protocol ! %s -j %s",
					     "INPUT", wifname, "udp", "DROP");
		wireless_guest_isolation_record(status, "add guest INPUT non-DHCP IPv4 drop",
					operation_status);
		errno = 0;
		operation_status = doSystem("ebtables -A %s -i %s -p IPv4 --ip-protocol %s --ip-destination-port ! %d -j %s",
					     "INPUT", wifname, "udp", 67, "DROP");
		wireless_guest_isolation_record(status, "add guest INPUT non-DHCP UDP drop",
					operation_status);
	}
#if defined (USE_IPV6)
	/*
	 * The LAN IPv6 INPUT chain accepts traffic arriving through br0. Keep
	 * guest isolation effective for IPv6 too, while allowing only the
	 * ICMPv6 control messages needed for IPv6 address/router discovery.
	 * Router advertisements (134), echo requests and all router services
	 * remain blocked from guest interfaces.
	 */
	for (type_index = 0;
	     type_index < sizeof(guest_ipv6_control_icmp_types) /
			  sizeof(guest_ipv6_control_icmp_types[0]);
	     ++type_index) {
		icmp_type = guest_ipv6_control_icmp_types[type_index];
		if (wireless_guest_isolation_ipv6_control_type_allowed(icmp_type)) {
			errno = 0;
			operation_status = doSystem("ebtables -A %s -i %s -p IPv6 --ip6-proto %d --ip6-icmp-type %d -j %s",
						     "INPUT", wifname, 58, icmp_type, "ACCEPT");
			wireless_guest_isolation_record(
				status, "allow guest IPv6 neighbor/router discovery",
				operation_status);
		}
	}
	errno = 0;
	operation_status = doSystem("ebtables -A %s -i %s -p IPv6 -j %s",
				     "INPUT", wifname, "DROP");
	wireless_guest_isolation_record(
		status, "drop other guest IPv6 INPUT traffic", operation_status);
#endif
	if (!i_need_dhcp) {
		errno = 0;
		operation_status = doSystem("ebtables -A %s -i %s -j %s",
					     "INPUT", wifname, "DROP");
		wireless_guest_isolation_record(status, "add guest INPUT drop",
					operation_status);
	}
#if BOARD_HAS_5G_RADIO
	if (is_aband) {
#if defined(USE_RT3352_MII)
		errno = 0;
		operation_status = doSystem("ebtables -A %s -i %s -o %s -j %s",
					     "FORWARD", wifname, IFNAME_INIC_GUEST_VLAN, "DROP");
		wireless_guest_isolation_record(status, "add 5GHz-to-iNIC guest FORWARD drop",
					operation_status);
#else
		errno = 0;
		operation_status = doSystem("ebtables -A %s -i %s -o %s -j %s",
					     "FORWARD", wifname, IFNAME_2G_MAIN, "DROP");
		wireless_guest_isolation_record(status, "add 5GHz-to-2.4GHz primary FORWARD drop",
					operation_status);
		errno = 0;
		operation_status = doSystem("ebtables -A %s -i %s -o %s -j %s",
					     "FORWARD", wifname, IFNAME_2G_GUEST, "DROP");
		wireless_guest_isolation_record(status, "add 5GHz-to-2.4GHz guest FORWARD drop",
					operation_status);
#endif
	} else {
		errno = 0;
		operation_status = doSystem("ebtables -A %s -i %s -o %s -j %s",
					     "FORWARD", wifname, IFNAME_5G_MAIN, "DROP");
		wireless_guest_isolation_record(status, "add 2.4GHz-to-5GHz primary FORWARD drop",
					operation_status);
		errno = 0;
		operation_status = doSystem("ebtables -A %s -i %s -o %s -j %s",
					     "FORWARD", wifname, IFNAME_5G_GUEST, "DROP");
		wireless_guest_isolation_record(status, "add 2.4GHz-to-5GHz guest FORWARD drop",
				operation_status);
	}
#endif
}


int
restart_guest_lan_isolation(void)
{
	struct nvram_transaction isolation_transaction;
	int bp_isolate, is_need_ebtables = 0;
	int rt_guest_lan_isolate = 0, wl_guest_lan_isolate = 0;
	int is_ap_mode = 0;
	int snapshot_status;
	int cleanup_status = 0;
	int operation_status;
	int operation_errno;
	int state_status;
	int rt_guest_ap_state_status = 0;
	int rt_guest_ap_is_up = 0;
	int ebtables_module_status, ebtables_module_error, ebtables_disable_action;
	unsigned int ebtables_failures_before = 0;
	int interface_is_up = 0;
	int router_wl_isolation_failed = 0;
	int router_rt_isolation_failed = 0;
	const char *rt_ifname_ap = wireless_guest_rt_interface_ifname();
	const char *rt_ifname_guest = IFNAME_2G_GUEST;
	wireless_guest_isolation_status_t status;
#if BOARD_HAS_5G_RADIO
	const char *wl_ifname_guest = IFNAME_5G_GUEST;
#endif

	wireless_guest_isolation_status_reset(&status);
	snapshot_status = wireless_guest_isolation_config_snapshot_status(
		wireless_guest_isolation_snapshot_begin,
		wireless_guest_isolation_snapshot_get,
		wireless_guest_isolation_snapshot_end,
		wireless_guest_isolation_snapshot_parse_mode,
		wireless_guest_isolation_snapshot_parse_flag,
		&isolation_transaction, &is_ap_mode,
		&wl_guest_lan_isolate, &rt_guest_lan_isolate);
	if (snapshot_status != 0) {
		wireless_guest_isolation_status_record(&status,
			"read coherent AP/router mode and guest isolation NVRAM snapshot",
			snapshot_status);
		logmessage(LOGNAME,
			   "guest isolation policy is unknown; taking all guest APs offline (snapshot_status=%d)",
			   snapshot_status);
		wireless_guest_isolation_fail_closed_rollback(&status);
		rc_service_lifecycle_restore_errno(snapshot_status);
		return wireless_guest_isolation_status_result(&status);
	}
#if BOARD_HAS_5G_RADIO
	bp_isolate = 0;
	state_status = wireless_guest_interface_state_checked(wl_ifname_guest,
							      &interface_is_up);
	wireless_guest_isolation_record(&status,
		"inspect 5GHz guest AP state for LAN isolation", state_status);
	if (wireless_guest_router_isolation_failure_requires_rollback(
		is_ap_mode, wl_guest_lan_isolate, state_status))
		router_wl_isolation_failed = 1;
	if (wl_guest_lan_isolate) {
		if (is_ap_mode)
			is_need_ebtables |= 0x10;
		else if (state_status == 0)
			bp_isolate = 1;
	}
	if (state_status == 0) {
		errno = 0;
		operation_status = brport_set_param_int(wl_ifname_guest, "isolate_mode", bp_isolate);
		operation_errno = errno;
		operation_status = wireless_guest_isolation_bridge_port_status(
			operation_status, operation_errno, state_status, interface_is_up);
		wireless_guest_isolation_record(&status, "set 5GHz guest bridge isolate_mode",
					operation_status);
		if (wireless_guest_router_isolation_failure_requires_rollback(
			is_ap_mode, wl_guest_lan_isolate, operation_status))
			router_wl_isolation_failed = 1;
	}
#endif

	bp_isolate = 0;
	state_status = wireless_guest_interface_state_checked(rt_ifname_ap,
							      &interface_is_up);
	rt_guest_ap_state_status = state_status;
	rt_guest_ap_is_up = interface_is_up;
	wireless_guest_isolation_record(&status,
		"inspect 2.4GHz guest AP state for LAN isolation", state_status);
	if (wireless_guest_router_isolation_failure_requires_rollback(
		is_ap_mode, rt_guest_lan_isolate, state_status))
		router_rt_isolation_failed = 1;
	if (rt_guest_lan_isolate) {
		if (is_ap_mode)
			is_need_ebtables |= 0x01;
		else if (state_status == 0)
			bp_isolate = 1;
	}
#if defined(USE_RT3352_MII)
	rt_ifname_guest = IFNAME_INIC_GUEST_VLAN;
	if (is_ap_mode)
		is_need_ebtables &= ~0x01;
#endif
	state_status = wireless_guest_interface_state_checked(rt_ifname_guest,
							      &interface_is_up);
	wireless_guest_isolation_record(&status,
		"inspect 2.4GHz/iNIC guest bridge port state", state_status);
	if (wireless_guest_router_isolation_failure_requires_rollback(
		is_ap_mode, rt_guest_lan_isolate, state_status))
		router_rt_isolation_failed = 1;
	if (state_status == 0 && rt_guest_ap_state_status == 0) {
		errno = 0;
		operation_status = brport_set_param_int(rt_ifname_guest, "isolate_mode", bp_isolate);
		operation_errno = errno;
		operation_status = wireless_guest_isolation_bridge_port_status(
			operation_status, operation_errno,
			rt_guest_ap_state_status, rt_guest_ap_is_up);
		wireless_guest_isolation_record(&status, "set 2.4GHz/iNIC guest bridge isolate_mode",
					operation_status);
		if (wireless_guest_router_isolation_failure_requires_rollback(
			is_ap_mode, rt_guest_lan_isolate, operation_status))
			router_rt_isolation_failed = 1;
	}

	if (is_ap_mode) {
		ebtables_failures_before = status.failure_count;
		if (is_need_ebtables) {
			int configured_dhcp_enabled = 0;
			int i_need_dhcp = 0;
			int dhcp_read_status;

			dhcp_read_status = is_dhcpd_enabled_status(1, &configured_dhcp_enabled);
			dhcp_read_status = wireless_guest_isolation_nvram_flag_status(
				dhcp_read_status, configured_dhcp_enabled, &i_need_dhcp);
			wireless_guest_isolation_status_record(
				&status, "read AP DHCP server state for guest isolation",
				dhcp_read_status);
			if (dhcp_read_status != 0) {
				errno = dhcp_read_status;
				logmessage(LOGNAME,
					   "guest isolation uses drop-all INPUT policy because AP DHCP server state cannot be read (status=%d)",
					   dhcp_read_status);
			}

			/*
			 * module_smart_load() returns zero both when a module is already
			 * present and when loading fails. Verify the postcondition before
			 * flushing or publishing guest-isolation rules.
			 */
			errno = 0;
			(void)module_smart_load("ebtable_filter", NULL);
			errno = 0;
			ebtables_module_status = is_module_loaded_status("ebtable_filter");
			ebtables_module_error =
				wireless_guest_isolation_module_presence_error(ebtables_module_status);
			wireless_guest_isolation_record(&status, "load ebtables filter module",
							ebtables_module_error);
			if (ebtables_module_error != 0) {
				logmessage(LOGNAME,
					   "guest isolation rule setup aborted: ebtables filter module is not confirmed loaded (status=%d)",
					   ebtables_module_error);
			} else {
				errno = 0;
				operation_status = doSystem("ebtables %s", "-F");
				wireless_guest_isolation_record(&status, "flush ebtables rules before guest isolation", operation_status);
				errno = 0;
				operation_status = doSystem("ebtables %s", "-X");
				wireless_guest_isolation_record(&status, "delete ebtables user chains before guest isolation", operation_status);
#if BOARD_HAS_5G_RADIO
				if (is_need_ebtables & 0x10)
					ebtables_filter_guest_ap(wl_ifname_guest, 1, i_need_dhcp, &status);
#endif
				if (is_need_ebtables & 0x01)
					ebtables_filter_guest_ap(rt_ifname_guest, 0, i_need_dhcp, &status);
			}
		} else {
			errno = 0;
			ebtables_module_status = is_module_loaded_status("ebtables");
			ebtables_disable_action =
				wireless_guest_isolation_ebtables_disable_action(ebtables_module_status);
			if (ebtables_disable_action != WIRELESS_GUEST_EBTABLES_DISABLE_NONE) {
				if (ebtables_disable_action == WIRELESS_GUEST_EBTABLES_DISABLE_CLEANUP_ONLY) {
					ebtables_module_error =
						wireless_guest_isolation_module_presence_error(ebtables_module_status);
					wireless_guest_isolation_record(&status,
						"inspect ebtables module state before cleanup", ebtables_module_error);
					logmessage(LOGNAME,
						   "ebtables module state is unknown (status=%d); attempting rule cleanup without unloading modules",
						   ebtables_module_error);
				}
				errno = 0;
				operation_status = doSystem("ebtables %s", "-F");
				wireless_guest_isolation_record(&status, "flush ebtables rules while disabling guest isolation", operation_status);
				cleanup_status = operation_status;
				errno = 0;
				operation_status = doSystem("ebtables %s", "-X");
				wireless_guest_isolation_record(&status, "delete ebtables user chains while disabling guest isolation", operation_status);
				cleanup_status = cleanup_status != 0 ? cleanup_status : operation_status;
				if (cleanup_status == 0) {
					if (ebtables_disable_action == WIRELESS_GUEST_EBTABLES_DISABLE_CLEANUP_AND_UNLOAD) {
						errno = 0;
						operation_status = wireless_guest_isolation_module_unload_status(
							module_smart_unload("ebt_ip6", 0));
						wireless_guest_isolation_record(&status, "unload ebt_ip6 after clearing guest isolation", operation_status);
						errno = 0;
						operation_status = wireless_guest_isolation_module_unload_status(
							module_smart_unload("ebt_ip", 0));
						wireless_guest_isolation_record(&status, "unload ebt_ip after clearing guest isolation", operation_status);
						errno = 0;
						operation_status = wireless_guest_isolation_module_unload_status(
							module_smart_unload("ebtable_filter", 0));
						wireless_guest_isolation_record(&status, "unload ebtables filter after clearing guest isolation", operation_status);
						errno = 0;
						operation_status = wireless_guest_isolation_module_unload_status(
							module_smart_unload("ebtables", 0));
						wireless_guest_isolation_record(&status, "unload ebtables after clearing guest isolation", operation_status);
					} else {
						logmessage(LOGNAME,
							   "retaining ebtables modules because their loaded state is unknown");
					}
				} else {
					logmessage(LOGNAME,
						   "retaining ebtables modules because rule cleanup was incomplete (status=%d)",
						   cleanup_status);
				}
			}
		}
		if (wireless_guest_isolation_ebtables_rollback_required(
			    (unsigned int)is_need_ebtables, ebtables_failures_before,
			    status.failure_count)) {
			logmessage(LOGNAME,
				   "guest ebtables isolation setup failed; taking configured guest APs offline");
#if BOARD_HAS_5G_RADIO
			if (is_need_ebtables & 0x10)
				wireless_guest_ap_rollback(IFNAME_5G_GUEST, IFNAME_5G_GUEST, NULL, &status);
#endif
			if (is_need_ebtables & 0x01)
				wireless_guest_ap_rollback(wireless_guest_rt_interface_ifname(),
							   wireless_guest_rt_bridge_ifname(is_ap_mode),
							   NULL, &status);
		}
	}

	/*
	 * Router bridge-port isolation is independent per guest AP. A failed
	 * state probe or isolate_mode write must not leave that configured AP
	 * online without a verified isolation boundary.
	 */
	if (router_wl_isolation_failed || router_rt_isolation_failed) {
		logmessage(LOGNAME,
			   "router guest bridge isolation failed; taking affected guest APs offline");
#if BOARD_HAS_5G_RADIO
		if (router_wl_isolation_failed)
			wireless_guest_ap_rollback(IFNAME_5G_GUEST, IFNAME_5G_GUEST, NULL, &status);
#endif
		if (router_rt_isolation_failed)
			wireless_guest_rt_ap_rollback(&status);
	}

	if (status.first_status != 0)
		logmessage(LOGNAME,
			"guest LAN isolation incomplete: %s failed first (status=%d; failed_operations=%u)",
			status.first_operation ? status.first_operation : "unknown",
			status.first_status, status.failure_count);
	return wireless_guest_isolation_status_result(&status);
}

static int
wireless_radio_enabled_status(int is_5g, int *enabled)
{
	const char *key;
	char *value = NULL;
	int api_result, saved_errno, status;

	if (!enabled || (is_5g != 0 && is_5g != 1))
		return -EINVAL;
	*enabled = 0;
#if !BOARD_HAS_5G_RADIO
	if (is_5g)
		return 0;
#endif

	key = is_5g ? "wl_radio_x" : "rt_radio_x";
	errno = 0;
	api_result = nvram_get_checked(key, &value);
	saved_errno = errno;
	status = wireless_radio_nvram_binary_flag_status(
		api_result, saved_errno, value, enabled);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "cannot read %s enable flag (status=%d)",
			   is_5g ? "5GHz" : "2.4GHz", status);
		return -status;
	}
	return 0;
}

static int
manual_toggle_radio_operation(int is_5g, int requested_on,
			      int *radio_enabled_out, int *was_on_out,
			      int *effective_request_out)
{
	int enabled = 0, was_on = 0, status;
	int notify_status, notification_error;

	if (radio_enabled_out)
		*radio_enabled_out = 0;
	if (was_on_out)
		*was_on_out = 0;
	if (effective_request_out)
		*effective_request_out = 0;
	if (is_5g != 0 && is_5g != 1)
		return -EINVAL;

	status = wireless_radio_power_status(is_5g, &was_on);
	if (status != 0)
		return status;

	requested_on = requested_on < 0 ? !was_on : !!requested_on;
	status = wireless_radio_enabled_status(is_5g, &enabled);
	status = wireless_radio_manual_toggle_enable_gate(
		status, enabled, requested_on, &enabled);
	if (status != 0) {
		logmessage(LOGNAME,
			   "manual radio toggle rejected: cannot verify %s enable flag for ON request (status=%d)",
			   is_5g ? "5GHz" : "2.4GHz", status);
		return status;
	}

	if (radio_enabled_out)
		*radio_enabled_out = enabled;
	if (was_on_out)
		*was_on_out = was_on;
	if (effective_request_out)
		*effective_request_out = requested_on;

	/*
	 * A disabled band may never be powered on, but an OFF request must still
	 * reconcile hardware that remains active despite radio_x being disabled.
	 */
	if (was_on == requested_on || (!enabled && requested_on))
		return 0;

	notify_status = notify_watchdog_wifi(is_5g);
	notification_error = watchdog_wifi_toggle_notification_error(
		requested_on, notify_status);
	if (notification_error != 0) {
		errno = notification_error;
		logmessage(LOGNAME,
			   "manual %s radio activation aborted because watchdog notification failed (status=%d)",
			   is_5g ? "5GHz" : "2.4GHz", notification_error);
		return -notification_error;
	}
	logmessage(LOGNAME, "Perform manual toggle %s radio: %s",
		   is_5g ? "5GHz" : "2.4GHz", requested_on ? "ON" : "OFF");
	if (is_5g)
		return control_radio_wl(requested_on, 1);
	return control_radio_rt(requested_on, 1);
}

int
manual_toggle_radio_status(int is_5g, int requested_on)
{
	int radio_enabled = 0, was_on = 0, effective_request = 0;
	int status;

	status = manual_toggle_radio_operation(
		is_5g, requested_on, &radio_enabled, &was_on, &effective_request);
	return wireless_radio_manual_toggle_result(
		radio_enabled, status, was_on, effective_request);
}

int
manual_toggle_radio_rt(int radio_on)
{
	return manual_toggle_radio_operation(0, radio_on, NULL, NULL, NULL);
}

int
manual_toggle_radio_wl(int radio_on)
{
#if BOARD_HAS_5G_RADIO
	return manual_toggle_radio_operation(1, radio_on, NULL, NULL, NULL);
#else
	(void)radio_on;
	return 0;
#endif
}


static int
wait_wifi_watchdog_update(const char *radio_name)
{
	int status;

	status = service_wait_microseconds(300000U);
	if (status == 0)
		return 0;

	status = errno > 0 ? errno : EIO;
	errno = status;
	logmessage(LOGNAME,
		   "watchdog Wi-Fi notification settling wait failed for %s (status=%d)",
		   radio_name, status);
	rc_service_lifecycle_restore_errno(status);
	return -status;
}

int
manual_change_radio_status(int is_5g, int radio_on, int *was_enabled)
{
	char nvram_key[64];
	char *nvram_value = NULL;
	const char *prefix, *band_name;
	int key_length, api_result, saved_errno;
	int read_status, write_status, wait_status, notify_status;
	int target_radio_on, should_write, should_apply;
	int persisted_radio_on = 0;
	int write_failure_errno = 0;
	int operation_status;

	if (!was_enabled || (is_5g != 0 && is_5g != 1))
		return -EINVAL;
	*was_enabled = 0;
#if !BOARD_HAS_5G_RADIO
	if (is_5g)
		return 0;
#endif

	prefix = is_5g ? "wl" : "rt";
	band_name = is_5g ? "5GHz" : "2.4GHz";
	key_length = snprintf(nvram_key, sizeof(nvram_key),
			      "%s_radio_x", prefix);
	if (key_length < 0 || (size_t)key_length >= sizeof(nvram_key))
		return -ENAMETOOLONG;

	/*
	 * The legacy safe getter uses safe_get()+atoi(), so a backend failure can
	 * become zero and make a requested radio-off look like a no-op.
	 */
	errno = 0;
	api_result = nvram_get_checked(nvram_key, &nvram_value);
	saved_errno = errno;
	read_status = wireless_radio_nvram_binary_flag_status(
		api_result, saved_errno, nvram_value, was_enabled);
	read_status = wireless_radio_manual_change_plan_status(
		read_status, *was_enabled, radio_on, &target_radio_on,
		&should_write, &should_apply);
	if (read_status != 0) {
		errno = read_status;
		logmessage(LOGNAME,
			   "manual radio change aborted: cannot read %s state (status=%d)",
			   band_name, read_status);
		return -read_status;
	}
	if (!should_apply)
		return 0;
	radio_on = target_radio_on;

	if (radio_on) {
		notify_status = notify_watchdog_wifi(is_5g);
		if (notify_status != 0) {
			errno = notify_status;
			logmessage(LOGNAME,
				   "manual %s radio change aborted because watchdog notification failed (status=%d)",
				   band_name, notify_status);
			return -notify_status;
		}
		wait_status = wait_wifi_watchdog_update(
			is_5g ? "5GHz radio" : "2.4GHz radio");
		if (wait_status != 0)
			return wait_status;
	}

	/*
	 * nvram_set_int() can fail after NVRAM_IOCTL_SET committed (for example,
	 * close or transaction-lock release failure). Read back before deciding
	 * whether runtime state can safely be reconciled.
	 */
	if (should_write) {
		errno = 0;
		write_status = nvram_set_int(nvram_key, radio_on);
		if (write_status != 0) {
			write_failure_errno = errno > 0 ? errno : EIO;
			errno = 0;
			api_result = nvram_get_checked(nvram_key, &nvram_value);
			saved_errno = errno;
			read_status = wireless_radio_nvram_binary_flag_status(
				api_result, saved_errno, nvram_value,
				&persisted_radio_on);
			if (!wireless_radio_nvram_write_allows_runtime_apply(
				    write_status, read_status, persisted_radio_on,
				    radio_on)) {
				errno = write_failure_errno;
				logmessage(LOGNAME,
					   "manual %s radio state save failed; readback did not confirm target (write=%d readback=%d target=%d persisted=%d)",
					   band_name, write_failure_errno, read_status,
					   radio_on, persisted_radio_on);
				return -write_failure_errno;
			}
			logmessage(LOGNAME,
				   "manual %s radio state write reported failure after target readback; reconciling runtime (errno=%d)",
				   band_name, write_failure_errno);
		}
	}

	logmessage(LOGNAME, "Perform manual %s %s %s",
		   radio_on ? "enable" : "disable", band_name, "radio");
	if (is_5g)
		operation_status = control_radio_wl(radio_on, 1);
	else
		operation_status = control_radio_rt(radio_on, 1);

	/* Preserve the original setter error even if runtime recovery succeeds. */
	if (write_failure_errno != 0) {
		if (operation_status != 0)
			logmessage(LOGNAME,
				   "manual %s radio runtime reconciliation also failed (status=%d); preserving NVRAM write errno=%d",
				   band_name, operation_status, write_failure_errno);
		errno = write_failure_errno;
		return -write_failure_errno;
	}
	return operation_status;
}

int
manual_change_radio_rt(int radio_on)
{
	int was_enabled;
	return manual_change_radio_status(0, radio_on, &was_enabled);
}

int
manual_change_radio_wl(int radio_on)
{
#if BOARD_HAS_5G_RADIO
	int was_enabled;
	return manual_change_radio_status(1, radio_on, &was_enabled);
#else
	(void)radio_on;
	return 0;
#endif
}

static int
manual_change_guest_status(int is_5g, int guest_on)
{
	const char *nvram_key, *band_name;
	int current_enabled = 0, should_write = 0, should_apply = 0;
	int read_status, write_status, wait_status, notify_status;
	int target_guest_on, persisted_guest_on = 0;
	int write_failure_errno = 0;
	int operation_status;

	if (is_5g != 0 && is_5g != 1)
		return -EINVAL;
#if !BOARD_HAS_5G_RADIO
	if (is_5g)
		return 0;
#endif

	nvram_key = is_5g ? "wl_guest_enable" : "rt_guest_enable";
	band_name = is_5g ? "5GHz" : "2.4GHz";

	read_status = wireless_nvram_get_int_status(nvram_key, &current_enabled);
	read_status = wireless_radio_manual_change_plan_status(
		read_status, current_enabled, guest_on, &target_guest_on,
		&should_write, &should_apply);
	if (read_status != 0) {
		errno = read_status;
		logmessage(LOGNAME,
			   "manual %s guest AP change aborted: cannot read guest enable state (status=%d)",
			   band_name, read_status);
		return -read_status;
	}
	if (!should_apply)
		return 0;
	guest_on = target_guest_on;

	if (guest_on) {
		notify_status = notify_watchdog_wifi(is_5g);
		if (notify_status != 0) {
			errno = notify_status;
			logmessage(LOGNAME,
				   "manual %s guest AP change aborted because watchdog notification failed (status=%d)",
				   band_name, notify_status);
			return -notify_status;
		}
		wait_status = wait_wifi_watchdog_update(
			is_5g ? "5GHz guest AP" : "2.4GHz guest AP");
		if (wait_status != 0)
			return wait_status;
	}

	/*
	 * A failed setter can follow a committed ioctl. Confirm the requested
	 * guest flag with a fresh checked read before touching the guest VIF.
	 */
	if (should_write) {
		errno = 0;
		write_status = nvram_set_int(nvram_key, guest_on);
		if (write_status != 0) {
			write_failure_errno = errno > 0 ? errno : EIO;
			read_status = wireless_nvram_get_int_status(
				nvram_key, &persisted_guest_on);
			if (!wireless_radio_nvram_write_allows_runtime_apply(
				    write_status, read_status, persisted_guest_on,
				    guest_on)) {
				errno = write_failure_errno;
				logmessage(LOGNAME,
					   "manual %s guest AP state save failed; readback did not confirm target (write=%d readback=%d target=%d persisted=%d)",
					   band_name, write_failure_errno, read_status,
					   guest_on, persisted_guest_on);
				return -write_failure_errno;
			}
			logmessage(LOGNAME,
				   "manual %s guest AP state write reported failure after target readback; reconciling runtime (errno=%d)",
				   band_name, write_failure_errno);
		}
	}

	logmessage(LOGNAME, "Perform manual %s %s %s",
		   guest_on ? "enable" : "disable", band_name, "AP Guest");
	if (is_5g)
		operation_status = control_guest_wl(guest_on, 1);
	else
		operation_status = control_guest_rt(guest_on, 1);

	/* Preserve the original setter error even if runtime recovery succeeds. */
	if (write_failure_errno != 0) {
		if (operation_status != 0)
			logmessage(LOGNAME,
				   "manual %s guest AP runtime reconciliation also failed (status=%d); preserving NVRAM write errno=%d",
				   band_name, operation_status, write_failure_errno);
		errno = write_failure_errno;
		return -write_failure_errno;
	}
	return operation_status;
}

int
manual_change_guest_rt(int radio_on)
{
	return manual_change_guest_status(0, radio_on);
}

int
manual_change_guest_wl(int radio_on)
{
#if BOARD_HAS_5G_RADIO
	return manual_change_guest_status(1, radio_on);
#else
	(void)radio_on;
	return 0;
#endif
}

int
timecheck_wifi(int is_aband, const char *nv_date, const char *nv_time1, const char *nv_time2)
{
	struct nvram_transaction transaction;
	const char *prefix = is_aband ? "wl" : "rt";
	char date_key[64], weekday_key[64], weekend_key[64];
	char date[8] = {0}, weekday_time[9] = {0}, weekend_time[9] = {0};
	int key_status, read_status, end_status = 0, snapshot_status;
	int schedule_allowed;
	time_t now;
	struct tm *local_time;

	if (!nv_date || !nv_date[0] || !nv_time1 || !nv_time1[0] ||
	    !nv_time2 || !nv_time2[0])
		return wireless_guest_schedule_compat_resolve(EINVAL, 1);

	key_status = snprintf(date_key, sizeof(date_key), "%s_%s",
			      prefix, nv_date);
	if (key_status < 0 || (size_t)key_status >= sizeof(date_key))
		return wireless_guest_schedule_compat_resolve(EOVERFLOW, 1);
	key_status = snprintf(weekday_key, sizeof(weekday_key), "%s_%s",
			      prefix, nv_time1);
	if (key_status < 0 || (size_t)key_status >= sizeof(weekday_key))
		return wireless_guest_schedule_compat_resolve(EOVERFLOW, 1);
	key_status = snprintf(weekend_key, sizeof(weekend_key), "%s_%s",
			      prefix, nv_time2);
	if (key_status < 0 || (size_t)key_status >= sizeof(weekend_key))
		return wireless_guest_schedule_compat_resolve(EOVERFLOW, 1);

	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0)
		return wireless_guest_schedule_compat_resolve(
			errno > 0 ? errno : EIO, 1);

	read_status = wireless_guest_schedule_read_value(
		&transaction, date_key, date, sizeof(date));
	if (read_status == 0)
		read_status = wireless_guest_schedule_read_value(
			&transaction, weekday_key, weekday_time,
			sizeof(weekday_time));
	if (read_status == 0)
		read_status = wireless_guest_schedule_read_value(
			&transaction, weekend_key, weekend_time,
			sizeof(weekend_time));

	errno = 0;
	if (nvram_transaction_end(&transaction) != 0)
		end_status = errno > 0 ? errno : EIO;
	snapshot_status = wireless_radio_snapshot_finish_status(
		read_status, end_status);
	if (snapshot_status != 0)
		return wireless_guest_schedule_compat_resolve(snapshot_status, 1);

	/* Preserve the historical permissive fallback if the system clock fails. */
	errno = 0;
	if (time(&now) == (time_t)-1)
		return 1;
	errno = 0;
	local_time = localtime(&now);
	if (!local_time)
		return 1;

	schedule_allowed = wireless_guest_schedule_time_allowed(
		date, weekday_time, weekend_time, local_time->tm_wday,
		local_time->tm_hour, local_time->tm_min);
	return wireless_guest_schedule_compat_resolve(0, schedule_allowed);
}

