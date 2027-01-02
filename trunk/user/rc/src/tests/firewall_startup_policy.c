#include <assert.h>
#include <errno.h>
#include <limits.h>
#include "../firewall_startup_policy.h"
#include "../service_start_status.h"
#include "../init_router_result_policy.h"

static void
test_firewall_failure_degrades_router_readiness(void)
{
	int status;

	/* Required firewall/NAT operations report their original failure. */
	status = firewall_startup_policy_wan_failure_status(
		0, 0, 1, EIO, 0, 0, 0, 0, 0, 0, 0);
	assert(status == EIO);
	status = firewall_startup_policy_wan_failure_status(
		0, 0, 1, 0, 1, EIO, 0, 0, 0, 0, 0);
	assert(status == EIO);
	status = firewall_startup_policy_wan_failure_status(
		0, 0, 0, -1, 0, -1, 1, EIO, 0, 0, 0);
	assert(status == EIO);
	status = firewall_startup_policy_wan_failure_status(
		0, 0, 0, -1, 0, -1, 0, -1, EBUSY, 0, 0);
	assert(status == EBUSY);
	status = firewall_startup_policy_wan_failure_status(
		0, 0, 0, -1, 0, -1, 0, -1, 0, 1, EIO);
	assert(status == EIO);

	/* Unreadable selectors take precedence and preserve the first status. */
	status = firewall_startup_policy_wan_failure_status(
		EBUSY, EIO, 0, -1, 0, -1, 0, -1, EIO, 0, 0);
	assert(status == EBUSY);

	/* Irrelevant failed baselines remain compatible with disabled features. */
	assert(firewall_startup_policy_wan_failure_status(
		0, 0, 0, -1, 1, EIO, 0, EIO, 0, 0, 0) == 0);

	/* A required failure maps to DEGRADED and never overwrites an earlier error. */
	status = firewall_startup_policy_wan_failure_status(
		0, 0, 1, EIO, 0, 0, 0, 0, 0, 0, 0);
	assert(status == EIO);
	assert(init_router_result_from_boot_status(
		rc_first_service_start_status(0, status)) == INIT_ROUTER_RESULT_DEGRADED);
	assert(rc_first_service_start_status(EBUSY, status) == EBUSY);
}

static void
test_firewall_restore_errno_is_captured_independently(void)
{
	int nat_status = -1, nat_errno;
	int ipv4_status = -1, ipv4_errno;
	int ipv6_status = -1, ipv6_errno;
	int startup_status;

	/* Simulate independent -1/errno restores before later operations clobber errno. */
	errno = 0; errno = ENOSPC; nat_errno = errno;
	errno = 0; errno = EACCES; ipv4_errno = errno;
	errno = 0; errno = ETIMEDOUT; ipv6_errno = errno;
	errno = EBADF;
	nat_status = rc_service_start_failure_errno(nat_status, nat_errno);
	ipv4_status = rc_service_start_failure_errno(ipv4_status, ipv4_errno);
	ipv6_status = rc_service_start_failure_errno(ipv6_status, ipv6_errno);
	assert(nat_status == ENOSPC);
	assert(ipv4_status == EACCES);
	assert(ipv6_status == ETIMEDOUT);
	assert(rc_service_start_failure_errno(EPERM, 0) == EPERM);
	assert(rc_service_start_failure_errno(-1, 0) == EIO);

	startup_status = firewall_startup_policy_wan_failure_status(
		0, 0, 1, ipv4_status, 1, ipv6_status, 1, nat_status, 0, 0, 0);
	assert(startup_status == ENOSPC);
	startup_status = firewall_startup_policy_wan_failure_status(
		0, 0, 1, ipv4_status, 1, ipv6_status, 0, 0, 0, 0, 0);
	assert(startup_status == EACCES);
	startup_status = firewall_startup_policy_wan_failure_status(
		0, 0, 1, 0, 1, ipv6_status, 0, 0, 0, 0, 0);
	assert(startup_status == ETIMEDOUT);
}

static void
test_switch_wan_readiness_is_always_required(void)
{
	/* Disabled firewall/NAT settings cannot bypass switch WAN readiness. */
	assert(firewall_startup_policy_allows_wan(0, -1, 0, -1, 0, -1, 0, 0, 0));
	assert(!firewall_startup_policy_allows_wan(0, -1, 0, -1, 0, -1, EIO, 0, 0));
	assert(!firewall_startup_policy_allows_wan(0, -1, 0, -1, 0, -1, ETIMEDOUT, 0, 0));
	assert(!firewall_startup_policy_allows_wan(0, -1, 0, -1, 0, -1, -1, 0, 0));

	/* VLAN isolation and failed WAN PHY reconciliation both block WAN. */
	assert(!firewall_startup_policy_allows_wan(1, 0, 0, 0, 1, 0, EIO, 0, 0));
}

static void
test_disabled_ipv6_requires_verified_global_disable(void)
{
	/* Configured-disabled IPv6 must be verified even with firewall/NAT off. */
	assert(firewall_startup_policy_allows_wan(0, -1, 0, -1, 0, -1, 0, 1, 0));
	assert(!firewall_startup_policy_allows_wan(0, -1, 0, -1, 0, -1, 0, 1, EIO));
	assert(!firewall_startup_policy_allows_wan(0, -1, 0, -1, 0, -1, 0, 1, -1));
	/* Enabled IPv6 remains governed by the existing firewall-filter gate. */
	assert(firewall_startup_policy_allows_wan(0, -1, 1, -1, 0, -1, 0, 0, EIO));
}

static void
test_unreadable_firewall_enable_state_blocks_wan(void)
{
	/* A failed checked NVRAM read must never collapse to "firewall disabled". */
	assert(!firewall_startup_policy_allows_wan_checked(
		EIO, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0));
	assert(!firewall_startup_policy_allows_wan_checked(
		0, EIO, 0, 0, 0, 0, 0, 0, 0, 0, 0));
	assert(!firewall_startup_policy_allows_wan_checked(
		EIO, EIO, 0, 0, 0, 0, 0, 0, 0, 0, 0));

	/* Successful reads retain explicit disabled-feature compatibility. */
	assert(firewall_startup_policy_allows_wan_checked(
		0, 0, 0, -1, 0, -1, 0, -1, 0, 0, 0));
}


static void
test_upnp_boot_requires_verified_wan_and_firewall_prerequisites(void)
{
	assert(firewall_startup_policy_upnp_boot_allowed(0, 0, 0));
	assert(!firewall_startup_policy_upnp_boot_allowed(0, EIO, 0));
	assert(!firewall_startup_policy_upnp_boot_allowed(0, 0, EIO));
	assert(!firewall_startup_policy_upnp_boot_allowed(0, 0, -1));
	assert(!firewall_startup_policy_upnp_boot_allowed(1, 0, 0));
	assert(!firewall_startup_policy_upnp_boot_allowed(1, EIO, 0));

	/* The launch boundary must preserve the immutable boot decision. */
	assert(firewall_startup_policy_protected_listener_start_status(
		firewall_startup_policy_upnp_boot_allowed(0, 0, 0)) == 0);
	assert(firewall_startup_policy_protected_listener_start_status(
		firewall_startup_policy_upnp_boot_allowed(0, EIO, 0)) == EACCES);
	assert(firewall_startup_policy_protected_listener_start_status(
		firewall_startup_policy_upnp_boot_allowed(0, 0, EIO)) == EACCES);
}

static void
test_boot_setters_reject_noncanonical_grants(void)
{
	assert(firewall_startup_policy_boolean_grant_is_allowed(1));
	assert(!firewall_startup_policy_boolean_grant_is_allowed(0));
	assert(!firewall_startup_policy_boolean_grant_is_allowed(2));
	assert(!firewall_startup_policy_boolean_grant_is_allowed(-1));
	assert(!firewall_startup_policy_boolean_grant_is_allowed(INT_MIN));
}

static void
test_ap_mode_selector_rejects_noncanonical_values(void)
{
	assert(firewall_startup_policy_ap_mode_selector_status(0, 0) == 0);
	assert(firewall_startup_policy_ap_mode_selector_status(0, 1) == 0);
	assert(firewall_startup_policy_ap_mode_selector_status(0, 2) == EINVAL);
	assert(firewall_startup_policy_ap_mode_selector_status(0, -1) == EINVAL);
	assert(firewall_startup_policy_ap_mode_selector_status(EACCES, 2) == EACCES);
	assert(firewall_startup_policy_ap_mode_selector_status(-EIO, 0) == EIO);
}

static void
test_protected_listeners_require_verified_router_firewall(void)
{
	/* Router management listeners can run while WAN is down if filtering is verified. */
	assert(firewall_startup_policy_protected_listeners_boot_allowed(0, 0));
	assert(!firewall_startup_policy_protected_listeners_boot_allowed(0, EIO));
	assert(!firewall_startup_policy_protected_listeners_boot_allowed(0, -1));

	/* AP-mode management stays available without a router-side firewall. */
	assert(firewall_startup_policy_protected_listeners_boot_allowed(1, 0));
	assert(firewall_startup_policy_protected_listeners_boot_allowed(1, EIO));
	/* Invalid selectors cannot borrow the AP exception, even with firewall OK. */
	assert(!firewall_startup_policy_protected_listeners_boot_allowed(2, 0));
	assert(!firewall_startup_policy_protected_listeners_boot_allowed(-1, 0));

	/* A checked mode read preserves the router/AP distinction. */
	assert(firewall_startup_policy_protected_listeners_boot_allowed_checked(0, 0, 0));
	assert(!firewall_startup_policy_protected_listeners_boot_allowed_checked(0, 0, EIO));
	assert(firewall_startup_policy_protected_listeners_boot_allowed_checked(0, 1, 0));
	assert(firewall_startup_policy_protected_listeners_boot_allowed_checked(0, 1, EIO));
	assert(!firewall_startup_policy_protected_listeners_boot_allowed_checked(0, 2, 0));

	/*
	 * Unknown mode may use AP-safe bridge setup, but must never inherit AP's
	 * listener exception: the router INPUT firewall was not verified.
	 */
	assert(!firewall_startup_policy_protected_listeners_boot_allowed_checked(EIO, 1, 0));
	assert(!firewall_startup_policy_protected_listeners_boot_allowed_checked(EIO, 1, EIO));
	assert(!firewall_startup_policy_protected_listeners_boot_allowed_checked(-EIO, 1, 0));

	/* An explicitly disabled router firewall remains a verified configuration. */
	assert(firewall_startup_policy_protected_listeners_boot_allowed_checked(0, 0, 0));
}

static void
test_runtime_protected_listener_start_requires_verified_firewall(void)
{
	assert(firewall_startup_policy_protected_listener_start_status(1) == 0);
	assert(firewall_startup_policy_protected_listener_start_status(0) == EACCES);
	/* Only the canonical grant value may bypass the fail-closed start gate. */
	assert(firewall_startup_policy_protected_listener_start_status(2) == EACCES);
	assert(firewall_startup_policy_protected_listener_start_status(-1) == EACCES);
}

static void
test_protected_listener_live_mode_gate_requires_containment(void)
{
	assert(firewall_startup_policy_protected_listener_live_start_status(
		0, 0, FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED,
		1, 0, 0) == 0);
	assert(firewall_startup_policy_protected_listener_live_start_status(
		0, 0, FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED,
		1, 0, 0) == EACCES);
	assert(firewall_startup_policy_protected_listener_live_start_status(
		0, 0, FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED,
		1, 0, 1) == EACCES);
	assert(firewall_startup_policy_protected_listener_live_start_status(
		0, 0, FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED,
		1, 0, 1) == 0);
	/* AP-to-router cannot reuse a local AP exception or a stale AP grant. */
	assert(firewall_startup_policy_protected_listener_live_start_status(
		0, 1, FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED,
		1, 0, 0) == EACCES);
	assert(firewall_startup_policy_protected_listener_live_start_status(
		0, 1, FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_DENIED,
		0, 0, 0) == EACCES);
	assert(firewall_startup_policy_protected_listener_live_start_status(
		EIO, 0, FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED,
		1, 0, 0) == EACCES);
	assert(firewall_startup_policy_protected_listener_live_start_status(
		0, 0, FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED,
		1, EIO, 0) == EIO);
	assert(firewall_startup_policy_protected_listener_live_start_status(
		0, 0, FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED,
		1, -1, 0) == EIO);
	assert(firewall_startup_policy_protected_listener_live_start_status(
		0, 0, FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED,
		1, 0, 2) == EINVAL);
	assert(firewall_startup_policy_protected_listener_live_start_status(
		0, 0, FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED,
		0, 0, 0) == EACCES);
}

static void
test_runtime_listener_refresh_does_not_reuse_ap_boot_exception(void)
{
	/* AP boot is allowed locally, but does not authorize a later router mode. */
	assert(firewall_startup_policy_protected_listener_runtime_refresh_allowed(
		0, 1, 0, 0, 1, EIO));
	assert(!firewall_startup_policy_protected_listener_runtime_refresh_allowed(
		0, 1, 0, 0, 0, 0));

	/* A verified router boot retains access only while refreshes keep passing. */
	assert(firewall_startup_policy_protected_listener_runtime_refresh_allowed(
		0, 0, 0, 0, 0, 0));
	assert(!firewall_startup_policy_protected_listener_runtime_refresh_allowed(
		0, 0, 0, 0, 0, EIO));
	assert(!firewall_startup_policy_protected_listener_runtime_refresh_allowed(
		0, 0, 0, EIO, 0, 0));

	/* An unverified/failed router boot cannot be upgraded by a later refresh. */
	assert(!firewall_startup_policy_protected_listener_runtime_refresh_allowed(
		0, 1, 0, 0, 0, 0));
	assert(!firewall_startup_policy_protected_listener_runtime_refresh_allowed(
		EIO, 1, 0, 0, 0, 0));
	assert(!firewall_startup_policy_protected_listener_runtime_refresh_allowed(
		0, 0, EIO, 0, 0, 0));

	/* A currently verified AP remains allowed even after a router boot failure. */
	assert(firewall_startup_policy_protected_listener_runtime_refresh_allowed(
		0, 0, EIO, 0, 1, EIO));

	/* Noncanonical mode values are not verified AP authorization. */
	assert(!firewall_startup_policy_protected_listener_runtime_refresh_allowed(
		0, 0, 0, 0, 2, 0));
	assert(!firewall_startup_policy_protected_listener_runtime_refresh_allowed(
		0, 0, 0, 0, -1, 0));
}

static void
test_wan_only_router_transition_revokes_ap_boot_listener_exception(void)
{
	assert(firewall_startup_policy_router_transition_from_ap_boot_requires_revocation(
		0, 1, 0, 0));
	assert(!firewall_startup_policy_router_transition_from_ap_boot_requires_revocation(
		0, 0, 0, 0));
	assert(!firewall_startup_policy_router_transition_from_ap_boot_requires_revocation(
		0, 1, 0, 1));
	assert(!firewall_startup_policy_router_transition_from_ap_boot_requires_revocation(
		0, 1, EIO, 0));
	assert(!firewall_startup_policy_router_transition_from_ap_boot_requires_revocation(
		EIO, 1, 0, 0));
}

static void
test_vpn_server_boot_requires_verified_wan_and_firewall_prerequisites(void)
{
	assert(firewall_startup_policy_vpn_boot_allowed(0, 0, 0));
	assert(!firewall_startup_policy_vpn_boot_allowed(0, EIO, 0));
	assert(!firewall_startup_policy_vpn_boot_allowed(0, 0, EIO));
	assert(!firewall_startup_policy_vpn_boot_allowed(0, EIO, EIO));
	assert(!firewall_startup_policy_vpn_boot_allowed(1, 0, 0));
}

static void
test_vpn_autostart_requires_published_authorization(void)
{
	assert(firewall_startup_policy_vpn_autostart_allowed(1, 0));
	assert(!firewall_startup_policy_vpn_autostart_allowed(0, 0));
	assert(!firewall_startup_policy_vpn_autostart_allowed(1, EIO));
	assert(!firewall_startup_policy_vpn_autostart_allowed(1, -EIO));
	assert(!firewall_startup_policy_vpn_autostart_allowed(2, 0));
}

static void
test_remote_vpn_runtime_refresh_requires_verified_boot_and_router_firewall(void)
{
	assert(firewall_startup_policy_remote_service_runtime_refresh_allowed(1, 0, 0, 0));
	assert(!firewall_startup_policy_remote_service_runtime_refresh_allowed(0, 0, 0, 0));
	assert(!firewall_startup_policy_remote_service_runtime_refresh_allowed(1, 0, 1, 0));
	assert(!firewall_startup_policy_remote_service_runtime_refresh_allowed(1, EIO, 0, 0));
	assert(!firewall_startup_policy_remote_service_runtime_refresh_allowed(1, 0, 0, EIO));
	assert(!firewall_startup_policy_remote_service_runtime_refresh_allowed(1, 0, 0, -1));
	/* Malformed boot-grant values must never become remote authorization. */
	assert(!firewall_startup_policy_remote_service_runtime_refresh_allowed(2, 0, 0, 0));
	assert(!firewall_startup_policy_remote_service_runtime_refresh_allowed(-1, 0, 0, 0));
}

static void
test_remote_listener_authorization_publication_failure_still_requires_revoke(void)
{
	assert(firewall_startup_policy_remote_listener_effective_allow(1, 0));
	assert(!firewall_startup_policy_remote_listener_effective_allow(1, EIO));
	assert(!firewall_startup_policy_remote_listener_effective_allow(0, 0));
	assert(!firewall_startup_policy_remote_listener_effective_allow(0, EIO));
	assert(!firewall_startup_policy_remote_listener_effective_allow(2, 0));

	/* A failed marker publish must not trigger restart of a previously revoked listener. */
	assert(!firewall_startup_policy_remote_listener_restore_required(
		1, firewall_startup_policy_remote_listener_effective_allow(1, EIO)));
	/* The pending recovery runs only after a later successful marker publish. */
	assert(firewall_startup_policy_remote_listener_restore_required(
		1, firewall_startup_policy_remote_listener_effective_allow(1, 0)));
}

static void
test_remote_listener_runtime_recovery_restarts_only_after_grant(void)
{
	assert(!firewall_startup_policy_remote_listener_restore_required(0, 1));
	assert(!firewall_startup_policy_remote_listener_restore_required(1, 0));
	assert(firewall_startup_policy_remote_listener_restore_required(1, 1));
	assert(firewall_startup_policy_remote_listener_restore_required(2, 1));
}

static void
test_protected_listener_restore_latch_records_boot_and_runtime_denials(void)
{
	assert(firewall_startup_policy_protected_listener_restore_pending_after_revoke(
		0, 0) == 1);
	assert(firewall_startup_policy_protected_listener_restore_pending_after_revoke(
		0, 1) == 0);
	assert(firewall_startup_policy_protected_listener_restore_pending_after_revoke(
		1, 1) == 1);
	assert(firewall_startup_policy_protected_listener_restore_pending_after_revoke(
		1, 0) == 1);
	/* A noncanonical grant is a denial and must not erase the obligation. */
	assert(firewall_startup_policy_protected_listener_restore_pending_after_revoke(
		0, 2) == 1);
}

static void
test_protected_listener_runtime_recovery_requires_grant_and_containment(void)
{
	assert(!firewall_startup_policy_protected_listener_restore_required(0, 1, 1));
	assert(!firewall_startup_policy_protected_listener_restore_required(1, 0, 1));
	assert(!firewall_startup_policy_protected_listener_restore_required(1, 1, 0));
	assert(firewall_startup_policy_protected_listener_restore_required(1, 1, 1));
	assert(firewall_startup_policy_protected_listener_restore_required(2, 1, 1));
	assert(!firewall_startup_policy_protected_listener_restore_required(2, 2, 1));
}

static void
test_protected_listener_restore_retries_until_start_and_dns_converge(void)
{
	assert(!firewall_startup_policy_protected_listener_restore_pending_after_attempt(
		0, EIO, 0));
	assert(!firewall_startup_policy_protected_listener_restore_pending_after_attempt(
		1, 0, 0));
	assert(firewall_startup_policy_protected_listener_restore_pending_after_attempt(
		1, EIO, 0));
	assert(firewall_startup_policy_protected_listener_restore_pending_after_attempt(
		1, 0, EBUSY));
	assert(firewall_startup_policy_protected_listener_restore_pending_after_attempt(
		1, -1, EIO));
}

static void
test_remote_listener_start_requires_live_router_mode(void)
{
	assert(firewall_startup_policy_remote_listener_start_status(1, 0, 0) == 0);
	assert(firewall_startup_policy_remote_listener_start_status(1, 0, 1) == EACCES);
	assert(firewall_startup_policy_remote_listener_start_status(1, EIO, 0) == EIO);
	assert(firewall_startup_policy_remote_listener_start_status(1, -1, 0) == EIO);
	assert(firewall_startup_policy_remote_listener_start_status(0, 0, 0) == EACCES);
	assert(firewall_startup_policy_remote_listener_start_status(2, 0, 0) == EACCES);
}

static int runtime_listener_stop_calls;

static int
runtime_listener_stop_first(void)
{
	runtime_listener_stop_calls++;
	return EIO;
}

static int
runtime_listener_stop_second(void)
{
	runtime_listener_stop_calls++;
	return ENOENT;
}

static int
runtime_listener_stop_third(void)
{
	runtime_listener_stop_calls++;
	return 0;
}

static int
runtime_listener_stop_errno_first(void)
{
	runtime_listener_stop_calls++;
	errno = EACCES;
	return -1;
}

static int
runtime_listener_stop_errno_second(void)
{
	runtime_listener_stop_calls++;
	errno = ENOENT;
	return -1;
}

static int
runtime_listener_stop_errno_success(void)
{
	runtime_listener_stop_calls++;
	errno = EINTR;
	return 0;
}


static int
runtime_listener_stop_positive_status_with_other_errno(void)
{
	runtime_listener_stop_calls++;
	errno = EBUSY;
	return EACCES;
}

static int
runtime_listener_stop_negative_errno_without_errno(void)
{
	runtime_listener_stop_calls++;
	errno = 0;
	return -ENOSPC;
}

static int
runtime_listener_stop_int_min_with_other_errno(void)
{
	runtime_listener_stop_calls++;
	errno = ERANGE;
	return INT_MIN;
}

static void
test_runtime_listener_stop_normalizes_status_before_errno(void)
{
	const firewall_startup_policy_listener_stop_fn positive[] = {
		runtime_listener_stop_positive_status_with_other_errno
	};
	const firewall_startup_policy_listener_stop_fn negative[] = {
		runtime_listener_stop_negative_errno_without_errno
	};
	const firewall_startup_policy_listener_stop_fn minimum[] = {
		runtime_listener_stop_int_min_with_other_errno
	};

	runtime_listener_stop_calls = 0;
	assert(firewall_startup_policy_stop_protected_listeners_if_denied(
		0, positive, 1) == EACCES);
	assert(runtime_listener_stop_calls == 1);
	assert(errno == EACCES);

	runtime_listener_stop_calls = 0;
	assert(firewall_startup_policy_stop_protected_listeners_if_denied(
		0, negative, 1) == -ENOSPC);
	assert(runtime_listener_stop_calls == 1);
	assert(errno == ENOSPC);

	runtime_listener_stop_calls = 0;
	assert(firewall_startup_policy_stop_protected_listeners_if_denied(
		0, minimum, 1) == INT_MIN);
	assert(runtime_listener_stop_calls == 1);
	assert(errno == EIO);
}

static void
test_runtime_listener_revocation_preserves_first_errno(void)
{
	const firewall_startup_policy_listener_stop_fn stop_functions[] = {
		runtime_listener_stop_errno_first,
		runtime_listener_stop_errno_second,
		runtime_listener_stop_errno_success
	};
	size_t stop_count = sizeof(stop_functions) / sizeof(stop_functions[0]);

	runtime_listener_stop_calls = 0;
	errno = EBUSY;
	assert(firewall_startup_policy_stop_protected_listeners_if_denied(
		0, stop_functions, stop_count) == -1);
	assert(runtime_listener_stop_calls == 3);
	assert(errno == EACCES);
}

static void
test_runtime_listener_revocation_restores_errno_on_success(void)
{
	const firewall_startup_policy_listener_stop_fn stop_functions[] = {
		runtime_listener_stop_errno_success
	};

	runtime_listener_stop_calls = 0;
	errno = EBUSY;
	assert(firewall_startup_policy_stop_protected_listeners_if_denied(
		0, stop_functions, 1) == 0);
	assert(runtime_listener_stop_calls == 1);
	assert(errno == EBUSY);
}

static void
test_runtime_listener_revocation_stops_existing_listeners(void)
{
	const firewall_startup_policy_listener_stop_fn stop_functions[] = {
		runtime_listener_stop_first,
		runtime_listener_stop_second,
		runtime_listener_stop_third
	};
	size_t stop_count = sizeof(stop_functions) / sizeof(stop_functions[0]);

	runtime_listener_stop_calls = 0;
	errno = EBUSY; /* The callback returns EIO without setting errno. */
	assert(firewall_startup_policy_stop_protected_listeners_if_denied(
		1, stop_functions, stop_count) == 0);
	assert(runtime_listener_stop_calls == 0);

	assert(firewall_startup_policy_stop_protected_listeners_if_denied(
		0, stop_functions, stop_count) == EIO);
	assert(errno == EIO);
	assert(runtime_listener_stop_calls == 3);

	errno = 0;
	assert(firewall_startup_policy_stop_protected_listeners_if_denied(
		0, NULL, 1) == EINVAL);
	assert(errno == EINVAL);
}


static void
test_runtime_listener_stop_noncanonical_allow_status_fails_closed(void)
{
	const firewall_startup_policy_listener_stop_fn stop_functions[] = {
		runtime_listener_stop_first,
		runtime_listener_stop_second,
		runtime_listener_stop_third
	};
	size_t stop_count = sizeof(stop_functions) / sizeof(stop_functions[0]);

	/* A malformed positive grant must not bypass containment. */
	runtime_listener_stop_calls = 0;
	assert(firewall_startup_policy_stop_protected_listeners_if_denied(
		2, stop_functions, stop_count) == EIO);
	assert(runtime_listener_stop_calls == 3);

	/* Negative error-like values are not an authorization grant either. */
	runtime_listener_stop_calls = 0;
	assert(firewall_startup_policy_stop_protected_listeners_if_denied(
		-1, stop_functions, stop_count) == EIO);
	assert(runtime_listener_stop_calls == 3);
}


static int boot_listener_stop_calls[3];

static int
boot_listener_protected_stop_failure(void)
{
	boot_listener_stop_calls[0]++;
	errno = EACCES;
	return -1;
}

static int
boot_listener_remote_stop_failure(void)
{
	boot_listener_stop_calls[1]++;
	errno = ENOENT;
	return -1;
}

static int
boot_listener_upnp_stop_failure(void)
{
	boot_listener_stop_calls[2]++;
	errno = EBUSY;
	return -1;
}

static void
test_boot_listener_preflight_attempts_all_groups_and_preserves_each_errno(void)
{
	const firewall_startup_policy_listener_stop_fn protected_functions[] = {
		boot_listener_protected_stop_failure
	};
	const firewall_startup_policy_listener_stop_fn remote_functions[] = {
		boot_listener_remote_stop_failure
	};
	const firewall_startup_policy_listener_stop_fn upnp_functions[] = {
		boot_listener_upnp_stop_failure
	};
	struct firewall_startup_policy_listener_stop_result protected_result;
	struct firewall_startup_policy_listener_stop_result remote_result;
	struct firewall_startup_policy_listener_stop_result upnp_result;

	boot_listener_stop_calls[0] = 0;
	boot_listener_stop_calls[1] = 0;
	boot_listener_stop_calls[2] = 0;
	errno = EDOM;
	assert(firewall_startup_policy_stop_boot_listener_groups_if_denied(
		0, protected_functions, 1, &protected_result,
		0, remote_functions, 1, &remote_result,
		0, upnp_functions, 1, &upnp_result) == -1);
	assert(boot_listener_stop_calls[0] == 1);
	assert(boot_listener_stop_calls[1] == 1);
	assert(boot_listener_stop_calls[2] == 1);
	assert(protected_result.status == -1 && protected_result.saved_errno == EACCES);
	assert(remote_result.status == -1 && remote_result.saved_errno == ENOENT);
	assert(upnp_result.status == -1 && upnp_result.saved_errno == EBUSY);
	assert(errno == EACCES);
}

static void
test_boot_listener_preflight_ap_mode_still_stops_remote_and_upnp(void)
{
	const firewall_startup_policy_listener_stop_fn protected_functions[] = {
		boot_listener_protected_stop_failure
	};
	const firewall_startup_policy_listener_stop_fn remote_functions[] = {
		boot_listener_remote_stop_failure
	};
	const firewall_startup_policy_listener_stop_fn upnp_functions[] = {
		boot_listener_upnp_stop_failure
	};
	struct firewall_startup_policy_listener_stop_result protected_result;
	struct firewall_startup_policy_listener_stop_result remote_result;
	struct firewall_startup_policy_listener_stop_result upnp_result;

	boot_listener_stop_calls[0] = 0;
	boot_listener_stop_calls[1] = 0;
	boot_listener_stop_calls[2] = 0;
	assert(firewall_startup_policy_stop_boot_listener_groups_if_denied(
		1, protected_functions, 1, &protected_result,
		0, remote_functions, 1, &remote_result,
		0, upnp_functions, 1, &upnp_result) == -1);
	assert(boot_listener_stop_calls[0] == 0);
	assert(boot_listener_stop_calls[1] == 1);
	assert(boot_listener_stop_calls[2] == 1);
	assert(protected_result.status == 0);
	assert(remote_result.saved_errno == ENOENT);
	assert(upnp_result.saved_errno == EBUSY);
}

static void
test_boot_listener_preflight_skips_all_groups_when_authorized(void)
{
	const firewall_startup_policy_listener_stop_fn protected_functions[] = {
		boot_listener_protected_stop_failure
	};
	const firewall_startup_policy_listener_stop_fn remote_functions[] = {
		boot_listener_remote_stop_failure
	};
	const firewall_startup_policy_listener_stop_fn upnp_functions[] = {
		boot_listener_upnp_stop_failure
	};
	struct firewall_startup_policy_listener_stop_result protected_result;
	struct firewall_startup_policy_listener_stop_result remote_result;
	struct firewall_startup_policy_listener_stop_result upnp_result;

	boot_listener_stop_calls[0] = 0;
	boot_listener_stop_calls[1] = 0;
	boot_listener_stop_calls[2] = 0;
	errno = EDOM;
	assert(firewall_startup_policy_stop_boot_listener_groups_if_denied(
		1, protected_functions, 1, &protected_result,
		1, remote_functions, 1, &remote_result,
		1, upnp_functions, 1, &upnp_result) == 0);
	assert(boot_listener_stop_calls[0] == 0);
	assert(boot_listener_stop_calls[1] == 0);
	assert(boot_listener_stop_calls[2] == 0);
	assert(errno == EDOM);
}
static void
test_ap_boot_listener_runtime_mode_reconciliation(void)
{
	assert(!firewall_startup_policy_ap_boot_listener_runtime_refresh_required(
		0, 1, 0, 1, FIREWALL_STARTUP_AP_BOOT_RUNTIME_AP_AUTHORIZED));
	/* A direct restart can be the first event after AP-to-router transition. */
	assert(firewall_startup_policy_ap_boot_listener_runtime_refresh_required(
		0, 1, 0, 0, FIREWALL_STARTUP_AP_BOOT_RUNTIME_AP_AUTHORIZED));
	assert(!firewall_startup_policy_ap_boot_listener_runtime_refresh_required(
		0, 1, 0, 0, FIREWALL_STARTUP_AP_BOOT_RUNTIME_EXCEPTION_REVOKED));
	/* Return to AP requires a fresh containment pass before access is restored. */
	assert(firewall_startup_policy_ap_boot_listener_runtime_refresh_required(
		0, 1, 0, 1, FIREWALL_STARTUP_AP_BOOT_RUNTIME_EXCEPTION_REVOKED));
	assert(!firewall_startup_policy_ap_boot_listener_runtime_refresh_required(
		0, 1, 0, 1, FIREWALL_STARTUP_AP_BOOT_RUNTIME_AP_AUTHORIZED));
	/* Unreadable mode is refreshed once, then remains fail-closed. */
	assert(firewall_startup_policy_ap_boot_listener_runtime_refresh_required(
		0, 1, EIO, 0, FIREWALL_STARTUP_AP_BOOT_RUNTIME_AP_AUTHORIZED));
	/* A malformed readable selector must not preserve a live AP exception. */
	assert(firewall_startup_policy_ap_boot_listener_runtime_refresh_required(
		0, 1, 0, 2, FIREWALL_STARTUP_AP_BOOT_RUNTIME_AP_AUTHORIZED));
	assert(!firewall_startup_policy_ap_boot_listener_runtime_refresh_required(
		0, 1, 0, 2, FIREWALL_STARTUP_AP_BOOT_RUNTIME_EXCEPTION_REVOKED));
	assert(!firewall_startup_policy_ap_boot_listener_runtime_refresh_required(
		0, 1, EIO, 0, FIREWALL_STARTUP_AP_BOOT_RUNTIME_EXCEPTION_REVOKED));
	assert(!firewall_startup_policy_ap_boot_listener_runtime_refresh_required(
		0, 0, 0, 0, FIREWALL_STARTUP_AP_BOOT_RUNTIME_AP_AUTHORIZED));
	assert(!firewall_startup_policy_ap_boot_listener_runtime_refresh_required(
		EIO, 1, 0, 0, FIREWALL_STARTUP_AP_BOOT_RUNTIME_AP_AUTHORIZED));
}

static void
test_runtime_listener_mode_promotion_requires_every_group_contained(void)
{
	assert(firewall_startup_policy_listener_groups_contained(0, 0, 0));
	assert(!firewall_startup_policy_listener_groups_contained(EBUSY, 0, 0));
	assert(!firewall_startup_policy_listener_groups_contained(0, EBUSY, 0));
	assert(!firewall_startup_policy_listener_groups_contained(0, 0, EBUSY));
	assert(!firewall_startup_policy_listener_groups_contained(-1, 0, 0));
}

static void
test_runtime_listener_mode_state_fails_closed_on_noncanonical_grant(void)
{
	assert(firewall_startup_policy_runtime_listener_mode_state_after_refresh(
		0, 0, 1, 1) == FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED);
	assert(firewall_startup_policy_runtime_listener_mode_state_after_refresh(
		0, 0, 0, 1) == FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_DENIED);
	assert(firewall_startup_policy_runtime_listener_mode_state_after_refresh(
		0, 0, 2, 1) == FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED);
	assert(firewall_startup_policy_runtime_listener_mode_state_after_refresh(
		0, 0, -1, 1) == FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED);
}


static void
test_runtime_listener_mode_state_rejects_noncanonical_containment(void)
{
	assert(firewall_startup_policy_runtime_listener_mode_state_after_refresh(
		0, 0, 1, 1) == FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED);
	assert(firewall_startup_policy_runtime_listener_mode_state_after_refresh(
		0, 0, 1, 0) == FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED);
	assert(firewall_startup_policy_runtime_listener_mode_state_after_refresh(
		0, 0, 1, 2) == FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED);
	assert(firewall_startup_policy_runtime_listener_mode_state_after_refresh(
		0, 0, 1, -1) == FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED);
}


static void
test_runtime_listener_mode_state_matches_only_contained_mode(void)
{
	assert(firewall_startup_policy_runtime_listener_mode_state_matches(
		FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED, 0, 0));
	assert(firewall_startup_policy_runtime_listener_mode_state_matches(
		FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_DENIED, 0, 0));
	assert(!firewall_startup_policy_runtime_listener_mode_state_matches(
		FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED, 0, 0));
	assert(firewall_startup_policy_runtime_listener_mode_state_matches(
		FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED, 0, 1));
	assert(!firewall_startup_policy_runtime_listener_mode_state_matches(
		FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED, 0, 1));
	assert(firewall_startup_policy_runtime_listener_mode_state_matches(
		FIREWALL_STARTUP_RUNTIME_MODE_UNKNOWN_CONTAINED, EIO, 0));
	assert(!firewall_startup_policy_runtime_listener_mode_state_matches(
		FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED, EIO, 0));
	assert(!firewall_startup_policy_runtime_listener_mode_state_matches(
		FIREWALL_STARTUP_RUNTIME_MODE_UNKNOWN_CONTAINED, 0, 0));
	assert(!firewall_startup_policy_runtime_listener_mode_state_matches(
		FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED, 0, 0));
	assert(!firewall_startup_policy_runtime_listener_mode_state_matches(
		FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_DENIED, 0, 2));
	assert(!firewall_startup_policy_runtime_listener_mode_refresh_required(
		FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED, 0, 1));
	assert(firewall_startup_policy_runtime_listener_mode_refresh_required(
		FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED, 0, 2));
	assert(firewall_startup_policy_runtime_listener_mode_refresh_required(
		FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED, 0, -1));
}

static void
test_runtime_listener_mode_recovers_after_unverified_boot_mode(void)
{
	int ap_allowed;
	int router_allowed;
	int state;

	/* Boot mode was unreadable; a later verified AP can restore local management. */
	ap_allowed = firewall_startup_policy_protected_listener_runtime_refresh_allowed(
		EIO, 1, EIO, 0, 1, EIO);
	assert(ap_allowed);
	state = firewall_startup_policy_runtime_listener_mode_state_after_refresh(
		0, 1, ap_allowed, 1);
	assert(state == FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED);
	assert(!firewall_startup_policy_runtime_listener_mode_refresh_required(
		state, 0, 1));
	assert(firewall_startup_policy_protected_listener_live_start_status(
		EIO, 1, state, ap_allowed, 0, 1) == 0);

	/* The same boot uncertainty never authorizes protected listeners in router mode. */
	router_allowed = firewall_startup_policy_protected_listener_runtime_refresh_allowed(
		EIO, 1, EIO, 0, 0, 0);
	assert(!router_allowed);
	state = firewall_startup_policy_runtime_listener_mode_state_after_refresh(
		0, 0, router_allowed, 1);
	assert(state == FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_DENIED);
	assert(!firewall_startup_policy_runtime_listener_mode_refresh_required(
		state, 0, 0));
	assert(firewall_startup_policy_protected_listener_live_start_status(
		EIO, 1, state, router_allowed, 0, 0) == EACCES);

	/* Unknown mode is contained once; a later verified AP requires reconciliation. */
	state = firewall_startup_policy_runtime_listener_mode_state_after_refresh(
		EIO, 0, 0, 1);
	assert(state == FIREWALL_STARTUP_RUNTIME_MODE_UNKNOWN_CONTAINED);
	assert(!firewall_startup_policy_runtime_listener_mode_refresh_required(
		state, EIO, 0));
	assert(firewall_startup_policy_runtime_listener_mode_refresh_required(
		state, 0, 1));

	/* Failed containment and invalid mode must never promote runtime state. */
	assert(firewall_startup_policy_runtime_listener_mode_state_after_refresh(
		0, 1, 1, 0) == FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED);
	assert(firewall_startup_policy_runtime_listener_mode_state_after_refresh(
		0, 2, 1, 1) == FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED);
	assert(firewall_startup_policy_protected_listener_live_start_status(
		EIO, 1, FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED, 1, 0, 1) ==
	       EACCES);
}

static void
test_router_boot_listener_runtime_mode_reconciliation(void)
{
	assert(!firewall_startup_policy_runtime_listener_mode_refresh_required(
		FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED, 0, 0));
	assert(!firewall_startup_policy_runtime_listener_mode_refresh_required(
		FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_DENIED, 0, 0));
	assert(firewall_startup_policy_runtime_listener_mode_refresh_required(
		FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED, 0, 1));
	assert(!firewall_startup_policy_runtime_listener_mode_refresh_required(
		FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED, 0, 1));
	/* AP-to-router requires a denied firewall pass before router services return. */
	assert(firewall_startup_policy_runtime_listener_mode_refresh_required(
		FIREWALL_STARTUP_RUNTIME_MODE_AP_CONTAINED, 0, 0));
	assert(!firewall_startup_policy_runtime_listener_mode_refresh_required(
		FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_DENIED, 0, 0));
	/* Unknown mode is contained once, then reconciled after it becomes known. */
	assert(firewall_startup_policy_runtime_listener_mode_refresh_required(
		FIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED, EIO, 0));
	assert(!firewall_startup_policy_runtime_listener_mode_refresh_required(
		FIREWALL_STARTUP_RUNTIME_MODE_UNKNOWN_CONTAINED, EIO, 0));
	assert(firewall_startup_policy_runtime_listener_mode_refresh_required(
		FIREWALL_STARTUP_RUNTIME_MODE_UNKNOWN_CONTAINED, 0, 1));
	assert(firewall_startup_policy_runtime_listener_mode_refresh_required(
		FIREWALL_STARTUP_RUNTIME_MODE_UNKNOWN_CONTAINED, 0, 0));
	assert(firewall_startup_policy_runtime_listener_mode_refresh_required(
		FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED, 0, 0));
}



struct fake_status_probes {
	int calls[3];
	int statuses[3];
	int operation_errno[3];
};

static int
fake_status_probe(struct fake_status_probes *fake, int index)
{
	++fake->calls[index];
	errno = fake->operation_errno[index];
	return fake->statuses[index];
}

static int fake_status_probe_first(void *context)
{
	return fake_status_probe((struct fake_status_probes *)context, 0);
}

static int fake_status_probe_second(void *context)
{
	return fake_status_probe((struct fake_status_probes *)context, 1);
}

static int fake_status_probe_third(void *context)
{
	return fake_status_probe((struct fake_status_probes *)context, 2);
}

static void
test_independent_status_probes_all_run_and_preserve_first_failure(void)
{
	const firewall_startup_policy_status_probe_fn probes[] = {
		fake_status_probe_first,
		fake_status_probe_second,
		fake_status_probe_third
	};
	struct fake_status_probes fake = {
		{ 0, 0, 0 },
		{ -1, -1, 0 },
		{ EACCES, EBUSY, EINTR }
	};
	struct firewall_startup_policy_status_probe_result result;
	int status;

	errno = EDOM;
	status = firewall_startup_policy_collect_status_probe_failures(
		probes, sizeof(probes) / sizeof(probes[0]), &fake, &result);

	assert(status == -1);
	assert(result.status == -1);
	assert(result.saved_errno == EACCES);
	assert(errno == EACCES);
	assert(fake.calls[0] == 1);
	assert(fake.calls[1] == 1);
	assert(fake.calls[2] == 1);
}

static void
test_independent_status_probes_normalize_errno_statuses(void)
{
	const firewall_startup_policy_status_probe_fn probes[] = {
		fake_status_probe_first,
		fake_status_probe_second
	};
	struct fake_status_probes fake = {
		{ 0, 0, 0 },
		{ -ENODEV, EBUSY, 0 },
		{ EACCES, EBUSY, 0 }
	};
	struct firewall_startup_policy_status_probe_result result;

	errno = 0;
	assert(firewall_startup_policy_collect_status_probe_failures(
		probes, sizeof(probes) / sizeof(probes[0]), &fake, &result) ==
	       -ENODEV);
	assert(result.status == -ENODEV);
	assert(result.saved_errno == ENODEV);
	assert(errno == ENODEV);
	assert(fake.calls[0] == 1);
	assert(fake.calls[1] == 1);
}

static void
test_independent_status_probes_restore_errno_on_success(void)
{
	const firewall_startup_policy_status_probe_fn probes[] = {
		fake_status_probe_first,
		fake_status_probe_second
	};
	struct fake_status_probes fake = {
		{ 0, 0, 0 },
		{ 0, 0, 0 },
		{ EACCES, EBUSY, 0 }
	};
	struct firewall_startup_policy_status_probe_result result;

	errno = EDOM;
	assert(firewall_startup_policy_collect_status_probe_failures(
		probes, sizeof(probes) / sizeof(probes[0]), &fake, &result) == 0);
	assert(result.status == 0);
	assert(result.saved_errno == 0);
	assert(errno == EDOM);
	assert(fake.calls[0] == 1);
	assert(fake.calls[1] == 1);
}

static void
test_independent_status_probes_reject_invalid_input_and_continue(void)
{
	const firewall_startup_policy_status_probe_fn probes[] = {
		NULL,
		fake_status_probe_first
	};
	struct fake_status_probes fake = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
	struct firewall_startup_policy_status_probe_result result;

	errno = 0;
	assert(firewall_startup_policy_collect_status_probe_failures(
		probes, sizeof(probes) / sizeof(probes[0]), &fake, &result) == EINVAL);
	assert(result.status == EINVAL);
	assert(result.saved_errno == EINVAL);
	assert(errno == EINVAL);
	assert(fake.calls[0] == 1);

	assert(firewall_startup_policy_collect_status_probe_failures(
		NULL, 1, &fake, &result) == EINVAL);
	assert(firewall_startup_policy_collect_status_probe_failures(
		probes, 2, NULL, NULL) == EINVAL);
}


static void
test_independent_status_probes_normalize_positive_and_extreme_statuses(void)
{
	const firewall_startup_policy_status_probe_fn probes[] = {
		fake_status_probe_first
	};
	struct fake_status_probes fake = { { 0, 0, 0 }, { EACCES, 0, 0 },
		{ EBUSY, 0, 0 } };
	struct firewall_startup_policy_status_probe_result result;

	assert(firewall_startup_policy_collect_status_probe_failures(
		probes, 1, &fake, &result) == EACCES);
	assert(result.status == EACCES);
	assert(result.saved_errno == EACCES);
	assert(errno == EACCES);
	assert(fake.calls[0] == 1);

	fake.calls[0] = 0;
	fake.statuses[0] = INT_MIN;
	assert(firewall_startup_policy_collect_status_probe_failures(
		probes, 1, &fake, &result) == INT_MIN);
	assert(result.status == INT_MIN);
	assert(result.saved_errno == EIO);
	assert(errno == EIO);
	assert(fake.calls[0] == 1);

	fake.calls[0] = 0;
	fake.statuses[0] = -1;
	fake.operation_errno[0] = 0;
	assert(firewall_startup_policy_collect_status_probe_failures(
		probes, 1, &fake, &result) == -1);
	assert(result.status == -1);
	assert(result.saved_errno == EIO);
	assert(errno == EIO);
	assert(fake.calls[0] == 1);
}

static void
test_independent_status_probe_empty_list_preserves_errno(void)
{
	struct firewall_startup_policy_status_probe_result result;

	errno = EDOM;
	assert(firewall_startup_policy_collect_status_probe_failures(
		NULL, 0, NULL, &result) == 0);
	assert(result.status == 0);
	assert(result.saved_errno == 0);
	assert(errno == EDOM);
}

int
main(void)
{
	/* An explicitly disabled firewall does not require default filter rules. */
	assert(firewall_startup_policy_allows_wan(0, -1, 0, -1, 0, -1, 0, 0, 0));
	assert(firewall_startup_policy_allows_wan(0, -1, 1, -1, 0, -1, 0, 0, 0));

	/* Enabled NAT is always a WAN-start prerequisite, even without filtering. */
	assert(!firewall_startup_policy_allows_wan(0, -1, 0, -1, 1, -1, 0, 0, 0));
	assert(!firewall_startup_policy_allows_wan(0, -1, 0, -1, 1, 1, 0, 0, 0));
	assert(firewall_startup_policy_allows_wan(0, -1, 1, -1, 1, 0, 0, 0, 0));
	assert(!firewall_startup_policy_allows_wan(1, 0, 0, -1, 1, -1, 0, 0, 0));

	/* A disabled NAT feature may tolerate failure to install its empty baseline. */
	assert(firewall_startup_policy_allows_wan(0, -1, 0, -1, 0, -1, 0, 0, 0));
	assert(firewall_startup_policy_allows_wan(1, 0, 0, -1, 0, -1, 0, 0, 0));

	/* Enabled firewall still requires IPv4 and each active IPv6 filter. */
	assert(firewall_startup_policy_allows_wan(1, 0, 0, -1, 0, 0, 0, 0, 0));
	assert(!firewall_startup_policy_allows_wan(1, -1, 0, 0, 0, 0, 0, 0, 0));
	assert(!firewall_startup_policy_allows_wan(1, 0, 1, -1, 0, 0, 0, 0, 0));
	assert(firewall_startup_policy_allows_wan(1, 0, 1, 0, 0, 0, 0, 0, 0));
	assert(!firewall_startup_policy_allows_wan(1, -1, 1, 0, 0, 0, 0, 0, 0));

	test_upnp_boot_requires_verified_wan_and_firewall_prerequisites();
	test_boot_setters_reject_noncanonical_grants();
	test_ap_mode_selector_rejects_noncanonical_values();
	test_protected_listeners_require_verified_router_firewall();
	test_runtime_protected_listener_start_requires_verified_firewall();
	test_protected_listener_live_mode_gate_requires_containment();
	test_runtime_listener_refresh_does_not_reuse_ap_boot_exception();
	test_wan_only_router_transition_revokes_ap_boot_listener_exception();
	test_ap_boot_listener_runtime_mode_reconciliation();
	test_runtime_listener_mode_recovers_after_unverified_boot_mode();
	test_router_boot_listener_runtime_mode_reconciliation();
	test_runtime_listener_revocation_stops_existing_listeners();
	test_runtime_listener_stop_noncanonical_allow_status_fails_closed();
	test_boot_listener_preflight_attempts_all_groups_and_preserves_each_errno();
	test_boot_listener_preflight_ap_mode_still_stops_remote_and_upnp();
	test_boot_listener_preflight_skips_all_groups_when_authorized();
	test_runtime_listener_stop_normalizes_status_before_errno();
	test_runtime_listener_revocation_preserves_first_errno();
	test_runtime_listener_revocation_restores_errno_on_success();
	test_vpn_server_boot_requires_verified_wan_and_firewall_prerequisites();
	test_vpn_autostart_requires_published_authorization();
	test_remote_vpn_runtime_refresh_requires_verified_boot_and_router_firewall();
	test_remote_listener_start_requires_live_router_mode();
	test_remote_listener_authorization_publication_failure_still_requires_revoke();
	test_remote_listener_runtime_recovery_restarts_only_after_grant();
	test_protected_listener_restore_latch_records_boot_and_runtime_denials();
	test_protected_listener_runtime_recovery_requires_grant_and_containment();
	test_protected_listener_restore_retries_until_start_and_dns_converge();
	test_runtime_listener_mode_promotion_requires_every_group_contained();
	test_runtime_listener_mode_state_fails_closed_on_noncanonical_grant();
	test_runtime_listener_mode_state_rejects_noncanonical_containment();
	test_runtime_listener_mode_state_matches_only_contained_mode();
	test_unreadable_firewall_enable_state_blocks_wan();
	test_firewall_failure_degrades_router_readiness();
	test_firewall_restore_errno_is_captured_independently();
	test_switch_wan_readiness_is_always_required();
	test_disabled_ipv6_requires_verified_global_disable();
	test_independent_status_probes_all_run_and_preserve_first_failure();
	test_independent_status_probes_normalize_errno_statuses();
	test_independent_status_probes_restore_errno_on_success();
	test_independent_status_probes_reject_invalid_input_and_continue();
	test_independent_status_probes_normalize_positive_and_extreme_statuses();
	test_independent_status_probe_empty_list_preserves_errno();
	return 0;
}
