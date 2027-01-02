#ifndef PADAVAN_FIREWALL_STARTUP_POLICY_H
#define PADAVAN_FIREWALL_STARTUP_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>

/*
 * Return the first status that must block WAN startup, or zero when the
 * configured firewall/NAT/IPv6 prerequisites are all satisfied.
 *
 * Keep this result separate from the boolean decision so PID 1 can expose a
 * blocked WAN transition as DEGRADED instead of silently reporting READY.
 */
static int
firewall_startup_policy_wan_failure_status(int firewall_enable_read_status,
                                           int nat_enable_read_status,
                                           int firewall_enabled,
                                           int ipv4_filter_status,
                                           int ipv6_filter_required,
                                           int ipv6_filter_status,
                                           int nat_required,
                                           int nat_restore_status,
                                           int switch_wan_status,
                                           int ipv6_disable_required,
                                           int ipv6_disable_status)
{
	if (firewall_enable_read_status != 0)
		return firewall_enable_read_status;
	if (nat_enable_read_status != 0)
		return nat_enable_read_status;
	if (switch_wan_status != 0)
		return switch_wan_status;
	if (nat_required && nat_restore_status != 0)
		return nat_restore_status;
	if (ipv6_disable_required && ipv6_disable_status != 0)
		return ipv6_disable_status;
	if (!firewall_enabled)
		return 0;
	if (ipv4_filter_status != 0)
		return ipv4_filter_status;
	if (ipv6_filter_required && ipv6_filter_status != 0)
		return ipv6_filter_status;
	return 0;
}

/* Boolean compatibility wrapper; use the status API in startup callers. */
static int
firewall_startup_policy_allows_wan(int firewall_enabled,
                                   int ipv4_filter_status,
                                   int ipv6_filter_required,
                                   int ipv6_filter_status,
                                   int nat_required,
                                   int nat_restore_status,
                                   int switch_wan_status,
                                   int ipv6_disable_required,
                                   int ipv6_disable_status)
{
	return firewall_startup_policy_wan_failure_status(
		0, 0, firewall_enabled, ipv4_filter_status,
		ipv6_filter_required, ipv6_filter_status, nat_required,
		nat_restore_status, switch_wan_status,
		ipv6_disable_required, ipv6_disable_status) == 0;
}

/* An unreadable enable switch is not equivalent to a configured-disabled
 * feature: otherwise PID 1 could skip firewall prerequisites and bring WAN up. */
static int
firewall_startup_policy_allows_wan_checked(int firewall_enable_read_status,
                                           int nat_enable_read_status,
                                           int firewall_enabled,
                                           int ipv4_filter_status,
                                           int ipv6_filter_required,
                                           int ipv6_filter_status,
                                           int nat_required,
                                           int nat_restore_status,
                                           int switch_wan_status,
                                           int ipv6_disable_required,
                                           int ipv6_disable_status)
{
	return firewall_startup_policy_wan_failure_status(
		firewall_enable_read_status, nat_enable_read_status,
		firewall_enabled, ipv4_filter_status, ipv6_filter_required,
		ipv6_filter_status, nat_required, nat_restore_status,
		switch_wan_status, ipv6_disable_required,
		ipv6_disable_status) == 0;
}

/*
 * Remote-facing daemons must not start until the router's firewall and WAN
 * prerequisites have been verified. AP mode has no router-side WAN service.
 */
/*
 * Authorization grants are boolean capabilities, not arbitrary nonzero
 * statuses. Malformed integer inputs must never become boot-time grants.
 */
static inline int
firewall_startup_policy_boolean_grant_is_allowed(int grant)
{
	return grant == 1;
}

static int
firewall_startup_policy_remote_service_boot_allowed(int is_ap_mode,
                                                     int firewall_startup_status,
                                                     int wan_start_status)
{
	return !is_ap_mode && firewall_startup_status == 0 &&
		wan_start_status == 0;
}

/*
 * get_ap_mode_status() exposes a Boolean selector. A malformed internal
 * value is an unreadable mode, not evidence for either router or AP policy.
 */
static inline int
firewall_startup_policy_ap_mode_selector_status(int mode_read_status,
						 int is_ap_mode)
{
	if (mode_read_status != 0)
		return mode_read_status > 0 ? mode_read_status : EIO;
	if (is_ap_mode != 0 && is_ap_mode != 1)
		return EINVAL;
	return 0;
}

/*
 * Administrative and optional service listeners can bind wildcard addresses
 * and be reached from WAN when the router INPUT policy is missing or incomplete. They may
 * still serve LAN clients when WAN is down, so only verified firewall state
 * is required in router mode. AP mode has no router-side WAN firewall.
 */
static int
firewall_startup_policy_protected_listeners_boot_allowed(
	int is_ap_mode, int firewall_startup_status)
{
	if (is_ap_mode != 0 && is_ap_mode != 1)
		return 0;
	return is_ap_mode == 1 || firewall_startup_status == 0;
}

/*
 * get_ap_mode_status() failure is not evidence that this is AP mode. The
 * caller may select an AP-safe bridge fallback, but wildcard listeners must
 * remain stopped until the actual operating mode has been verified.
 */
static int
firewall_startup_policy_protected_listeners_boot_allowed_checked(
	int ap_mode_read_status, int is_ap_mode, int firewall_startup_status)
{
	if (ap_mode_read_status != 0)
		return 0;
	return firewall_startup_policy_protected_listeners_boot_allowed(
		is_ap_mode, firewall_startup_status);
}

/*
 * Runtime RC notifications must enforce the same authorization as boot.
 * Return a conventional positive errno when a protected listener is denied.
 */
static inline int
firewall_startup_policy_protected_listener_start_status(int start_allowed)
{
	return start_allowed == 1 ? 0 : EACCES;
}

/* Reconcile router-boot mode changes before any queued service operation. */
#define FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED 0
#define FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED 1
#define FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED 2
#define FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_DENIED 3
#define FIREWALL_STARTUP_RUNTIME_MODE_UNKNOWN_CONTAINED 4

/*
 * A cached router grant is not enough after a mode transition. Local
 * listeners may start in AP only after the AP containment pass completed;
 * router mode requires the original router boot grant and a verified router
 * runtime state. Unknown or transitional state remains fail-closed.
 */
static inline int
firewall_startup_policy_protected_listener_live_start_status(
	int boot_mode_read_status, int boot_is_ap_mode,
	int runtime_mode_state, int start_allowed,
	int current_mode_read_status, int current_is_ap_mode)
{
	if (current_mode_read_status != 0)
		return current_mode_read_status > 0 ? current_mode_read_status : EIO;
	if (current_is_ap_mode == 1)
		return runtime_mode_state ==
			FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED &&
		       start_allowed == 1 ? 0 : EACCES;
	if (current_is_ap_mode != 0)
		return EINVAL;
	if (boot_mode_read_status != 0 || boot_is_ap_mode ||
	    runtime_mode_state != FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED ||
	    start_allowed != 1)
		return EACCES;
	return 0;
}

typedef int (*firewall_startup_policy_listener_stop_fn)(void);
struct firewall_startup_policy_listener_stop_result {
	int status;
	int saved_errno;
};


/*
 * Runtime mode state may be promoted only after protected, remote and UPnP
 * listener groups are all confirmed contained. In particular, an asynchronous
 * Optware revoke request is not equivalent to its worker-group completion.
 */
static inline int
firewall_startup_policy_listener_groups_contained(int protected_status,
                                                  int remote_status,
                                                  int upnp_status)
{
	return protected_status == 0 && remote_status == 0 && upnp_status == 0;
}

/*
 * Normalize callback result conventions consistently with the rest of rc:
 * positive statuses are authoritative, negative errno values are accepted,
 * and -1 uses the errno captured immediately after the callback.
 */
static inline int
firewall_startup_policy_listener_stop_error_errno(int status,
                                                  int operation_errno)
{
	if (status > 0)
		return status;
	if (status == INT_MIN)
		return EIO;
	if (status < -1)
		return -status;
	return operation_errno > 0 ? operation_errno : EIO;
}

/*
 * Runtime authorization can be revoked after boot. Blocking future starts is
 * not enough when wildcard listeners are already running: attempt every stop
 * and return the first failure so the caller can report incomplete containment.
 */
static inline int
firewall_startup_policy_stop_protected_listeners_if_denied(
	int start_allowed,
	const firewall_startup_policy_listener_stop_fn *stop_functions,
	size_t stop_count)
{
	size_t i;
	int first_status = 0;
	int first_errno = 0;
	int incoming_errno = errno;

	if (start_allowed == 1)
		return 0;
	if (stop_count != 0 && stop_functions == NULL) {
		errno = EINVAL;
		return EINVAL;
	}

	for (i = 0; i < stop_count; i++) {
		int status;
		int operation_errno;

		if (stop_functions[i]) {
			errno = 0;
			status = stop_functions[i]();
			operation_errno = errno;
		} else {
			status = EINVAL;
			operation_errno = EINVAL;
		}

		if (status != 0 && first_status == 0) {
			first_status = status;
			first_errno = firewall_startup_policy_listener_stop_error_errno(
				status, operation_errno);
		}
	}

	if (first_status != 0)
		errno = first_errno;
	else
		errno = incoming_errno;
	return first_status;
}

/* Capture each denied group independently; never short-circuit cleanup. */
static inline void
firewall_startup_policy_run_listener_stop_group(
	int start_allowed,
	const firewall_startup_policy_listener_stop_fn *stop_functions,
	size_t stop_count,
	struct firewall_startup_policy_listener_stop_result *result)
{
	result->status = 0;
	result->saved_errno = 0;
	errno = 0;
	result->status = firewall_startup_policy_stop_protected_listeners_if_denied(
		start_allowed, stop_functions, stop_count);
	result->saved_errno = errno;
	if (result->status != 0 && result->saved_errno <= 0)
		result->saved_errno = result->status > 0 ? result->status : EIO;
}

/* Run protected, remote-VPN and UPnP stop groups independently. */
static inline int
firewall_startup_policy_stop_boot_listener_groups_if_denied(
	int protected_allowed,
	const firewall_startup_policy_listener_stop_fn *protected_functions,
	size_t protected_count,
	struct firewall_startup_policy_listener_stop_result *protected_result,
	int remote_allowed,
	const firewall_startup_policy_listener_stop_fn *remote_functions,
	size_t remote_count,
	struct firewall_startup_policy_listener_stop_result *remote_result,
	int upnp_allowed,
	const firewall_startup_policy_listener_stop_fn *upnp_functions,
	size_t upnp_count,
	struct firewall_startup_policy_listener_stop_result *upnp_result)
{
	int incoming_errno = errno;
	int first_status = 0, first_errno = 0;

	if (!protected_result || !remote_result || !upnp_result) {
		errno = EINVAL;
		return EINVAL;
	}
	firewall_startup_policy_run_listener_stop_group(
		protected_allowed, protected_functions, protected_count, protected_result);
	firewall_startup_policy_run_listener_stop_group(
		remote_allowed, remote_functions, remote_count, remote_result);
	firewall_startup_policy_run_listener_stop_group(
		upnp_allowed, upnp_functions, upnp_count, upnp_result);

	if (protected_result->status != 0) {
		first_status = protected_result->status;
		first_errno = protected_result->saved_errno;
	} else if (remote_result->status != 0) {
		first_status = remote_result->status;
		first_errno = remote_result->saved_errno;
	} else if (upnp_result->status != 0) {
		first_status = upnp_result->status;
		first_errno = upnp_result->saved_errno;
	}
	errno = first_status != 0 ? first_errno : incoming_errno;
	return first_status;
}


/*
 * A WAN restart can be the only notification delivered for a mode change.
 * When boot authorized local listeners only because the router was in AP
 * mode, a later router-mode WAN restart must revoke that exception before
 * WAN startup: this path does not rebuild the router firewall.
 */
static inline int
firewall_startup_policy_router_transition_from_ap_boot_requires_revocation(
	int boot_mode_read_status, int boot_is_ap_mode,
	int current_mode_read_status, int current_is_ap_mode)
{
	return boot_mode_read_status == 0 && boot_is_ap_mode != 0 &&
		current_mode_read_status == 0 && current_is_ap_mode == 0;
}

#define FIREWALL_STARTUP_AP_BOOT_RUNTIME_UNVERIFIED 0
#define FIREWALL_STARTUP_AP_BOOT_RUNTIME_AP_AUTHORIZED 1
#define FIREWALL_STARTUP_AP_BOOT_RUNTIME_EXCEPTION_REVOKED 2


static inline int
firewall_startup_policy_runtime_listener_mode_refresh_required(
	int runtime_mode_state, int current_mode_read_status,
	int current_is_ap_mode)
{
	if (current_mode_read_status != 0)
		return runtime_mode_state !=
			FIREWALL_STARTUP_RUNTIME_MODE_UNKNOWN_CONTAINED;
	if (current_is_ap_mode == 1)
		return runtime_mode_state != FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED;
	if (current_is_ap_mode != 0)
		return 1;
	return runtime_mode_state != FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED &&
	       runtime_mode_state != FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_DENIED;
}

/* A state can be treated as settled only for the mode it actually contains. */
static inline int
firewall_startup_policy_runtime_listener_mode_state_matches(
	int runtime_mode_state, int current_mode_read_status,
	int current_is_ap_mode)
{
	if (current_mode_read_status != 0)
		return runtime_mode_state ==
			FIREWALL_STARTUP_RUNTIME_MODE_UNKNOWN_CONTAINED;
	if (current_is_ap_mode == 1)
		return runtime_mode_state == FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED;
	if (current_is_ap_mode != 0)
		return 0;
	return runtime_mode_state == FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED ||
	       runtime_mode_state == FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_DENIED;
}

/*
 * Runtime state may be promoted only after every denied listener group has
 * been contained. A verified AP is locally safe even if boot mode was unreadable;
 * router listeners stay denied unless the runtime authorization was granted.
 */
static inline int
firewall_startup_policy_runtime_listener_mode_state_after_refresh(
	int current_mode_read_status, int current_is_ap_mode,
	int listeners_allowed, int listener_groups_contained)
{
	if (listener_groups_contained != 1)
		return FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED;
	if (current_mode_read_status != 0)
		return FIREWALL_STARTUP_RUNTIME_MODE_UNKNOWN_CONTAINED;
	if (current_is_ap_mode == 1)
		return FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED;
	if (current_is_ap_mode != 0)
		return FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED;
	if (listeners_allowed == 1)
		return FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED;
	if (listeners_allowed == 0)
		return FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_DENIED;
	return FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED;
}

/*
 * AP-mode boot authorization is a temporary local-listener exception, not
 * a permanent grant. Reconcile it whenever the live mode leaves the last
 * fully contained state; a revoked exception remains fail-closed until AP
 * mode is positively re-verified.
 */
static inline int
firewall_startup_policy_ap_boot_listener_runtime_refresh_required(
	int boot_mode_read_status, int boot_is_ap_mode,
	int current_mode_read_status, int current_is_ap_mode,
	int runtime_state)
{
	if (boot_mode_read_status != 0 || !boot_is_ap_mode)
		return 0;
	if (current_mode_read_status != 0)
		return runtime_state != FIREWALL_STARTUP_AP_BOOT_RUNTIME_EXCEPTION_REVOKED;
	if (current_is_ap_mode == 1)
		return runtime_state != FIREWALL_STARTUP_AP_BOOT_RUNTIME_AP_AUTHORIZED;
	if (current_is_ap_mode != 0)
		return runtime_state != FIREWALL_STARTUP_AP_BOOT_RUNTIME_EXCEPTION_REVOKED;
	return runtime_state != FIREWALL_STARTUP_AP_BOOT_RUNTIME_EXCEPTION_REVOKED;
}

/*
 * Do not inherit an AP boot exception after switching into router mode.
 * Router listeners remain eligible only if router-mode firewall prerequisites
 * were verified at boot and every subsequent mode/firewall refresh succeeds.
 * A currently verified AP remains eligible without a router INPUT firewall.
 */
static inline int
firewall_startup_policy_protected_listener_runtime_refresh_allowed(
	int boot_mode_read_status, int boot_is_ap_mode,
	int boot_firewall_startup_status, int current_mode_read_status,
	int current_is_ap_mode, int current_firewall_status)
{
	if (current_mode_read_status != 0)
		return 0;
	/* Only the canonical AP value grants the no-router-firewall exception. */
	if (current_is_ap_mode == 1)
		return 1;
	if (current_is_ap_mode != 0)
		return 0;
	if (boot_mode_read_status != 0 || boot_is_ap_mode ||
	    boot_firewall_startup_status != 0)
		return 0;
	return current_firewall_status == 0;
}

/*
 * Runtime-revoked remote listeners need recovery only after the authorization
 * marker has been successfully republished for a verified router firewall.
 */
static inline int
firewall_startup_policy_remote_listener_restore_required(
	int restart_pending, int runtime_start_allowed)
{
	return restart_pending != 0 && runtime_start_allowed == 1;
}

/*
 * Remember every denied boot/runtime containment pass. In particular, a
 * later verified AP-mode read may recover a boot-time unknown mode decision.
 */
static inline int
firewall_startup_policy_protected_listener_restore_pending_after_revoke(
	int restart_pending, int listeners_allowed)
{
	return restart_pending != 0 || listeners_allowed != 1;
}

/*
 * Protected local listeners may be restored only after every containment
 * group has succeeded and the runtime authorization is a canonical grant.
 */
static inline int
firewall_startup_policy_protected_listener_restore_required(
	int restart_pending, int runtime_start_allowed,
	int listener_groups_contained)
{
	return restart_pending != 0 && runtime_start_allowed == 1 &&
		listener_groups_contained == 1;
}

/* Retry until both daemon recovery and its DNS advertisement have converged. */
static inline int
firewall_startup_policy_protected_listener_restore_pending_after_attempt(
	int restart_pending, int start_status, int dns_refresh_status)
{
	return restart_pending != 0 &&
		(start_status != 0 || dns_refresh_status != 0);
}

/*
 * Remote VPN listeners require immutable boot WAN/firewall authorization
 * and a currently verified router mode and core firewall.
 */
static inline int
firewall_startup_policy_remote_service_runtime_refresh_allowed(
	int boot_remote_services_allowed, int current_mode_read_status,
	int current_is_ap_mode, int current_firewall_status)
{
	/* Only the canonical boot grant may authorize remote service recovery. */
	return boot_remote_services_allowed == 1 &&
	       current_mode_read_status == 0 &&
	       current_is_ap_mode == 0 &&
	       current_firewall_status == 0;
}

/*
 * A firewall-policy grant is not effective until its runtime authorization
 * marker has also been published successfully. On publication failure, keep
 * the remote listener stop path active even when the ruleset itself is ready.
 */
static inline int
firewall_startup_policy_remote_listener_effective_allow(
	int policy_allowed, int authorization_publish_status)
{
	return policy_allowed == 1 && authorization_publish_status == 0;
}

/*
 * Recheck live mode at each remote-listener launch. A queued firewall refresh
 * may not yet have revoked cached boot authorization after router-to-AP
 * transition; unknown mode is also a denial. The caller latches a denial
 * until a successful runtime firewall refresh explicitly grants access again.
 */
static inline int
firewall_startup_policy_remote_listener_start_status(
	int runtime_start_allowed, int current_mode_read_status,
	int current_is_ap_mode)
{
	if (current_mode_read_status != 0)
		return current_mode_read_status > 0 ? current_mode_read_status : EIO;
	if (current_is_ap_mode)
		return EACCES;
	return runtime_start_allowed == 1 ? 0 : EACCES;
}

/* UPnP installs externally reachable mappings. */
static int
firewall_startup_policy_upnp_boot_allowed(int is_ap_mode,
                                           int firewall_startup_status,
                                           int wan_start_status)
{
	return firewall_startup_policy_remote_service_boot_allowed(
		is_ap_mode, firewall_startup_status, wan_start_status);
}

/* VPN listeners also expose remote entry points and share the same boot gate. */
static int
firewall_startup_policy_vpn_boot_allowed(int is_ap_mode,
                                         int firewall_startup_status,
                                         int wan_start_status)
{
	return firewall_startup_policy_remote_service_boot_allowed(
		is_ap_mode, firewall_startup_status, wan_start_status);
}

/*
 * User autostart hooks receive a boot-authorization argument and may launch
 * listeners outside the normal rc service gate. Do not pass "allowed" until
 * PID 1 has successfully published the runtime authorization marker.
 */
static int
firewall_startup_policy_vpn_autostart_allowed(int boot_allowed,
                                              int authorization_status)
{
	return boot_allowed == 1 && authorization_status == 0;
}

/*
 * Read-only containment probes are independent state machines. Always run
 * every probe so one incomplete backend cannot hide another backend's state,
 * while preserving the first failure and the errno captured at that probe.
 */
typedef int (*firewall_startup_policy_status_probe_fn)(void *context);

struct firewall_startup_policy_status_probe_result {
	int status;
	int saved_errno;
};

static inline int
firewall_startup_policy_collect_status_probe_failures(
	const firewall_startup_policy_status_probe_fn *probes,
	size_t probe_count, void *context,
	struct firewall_startup_policy_status_probe_result *result)
{
	size_t i;
	int incoming_errno = errno;
	int first_status = 0;
	int first_errno = 0;

	if (!result || (probe_count != 0 && !probes)) {
		if (result) {
			result->status = EINVAL;
			result->saved_errno = EINVAL;
		}
		errno = EINVAL;
		return EINVAL;
	}

	for (i = 0; i < probe_count; i++) {
		int status;
		int operation_errno;

		if (probes[i]) {
			errno = 0;
			status = probes[i](context);
			operation_errno = errno;
		} else {
			status = EINVAL;
			operation_errno = EINVAL;
		}

		if (status != 0 && first_status == 0) {
			first_status = status;
			if (status > 0)
				first_errno = status;
			else if (status == INT_MIN)
				first_errno = EIO;
			else if (status < -1)
				first_errno = -status;
			else
				first_errno = operation_errno > 0 ?
					operation_errno : EIO;
		}
	}

	result->status = first_status;
	result->saved_errno = first_status != 0 ? first_errno : 0;
	errno = first_status != 0 ? first_errno : incoming_errno;
	return first_status;
}

#endif
