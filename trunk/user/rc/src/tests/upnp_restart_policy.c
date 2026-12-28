#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "upnp_restart_policy.h"
#include "miniupnpd_firewall_restart_policy.h"
#include "rc_notify_batch_policy.h"

static int preflight_calls;
static int preflight_status;
static int stop_calls;
static int firewall_calls;
static int start_calls;
static int stop_status;
static int firewall_status;
static int start_status;

static int mock_preflight(void) { preflight_calls++; return preflight_status; }
static int mock_stop(void) { stop_calls++; return stop_status; }
static int mock_firewall_restart(void) { firewall_calls++; return firewall_status; }
static int mock_start_locked(void) { start_calls++; return start_status; }

static void reset_case(int stop_result, int firewall_result)
{
	preflight_calls = 0;
	preflight_status = 0;
	stop_calls = 0;
	firewall_calls = 0;
	start_calls = 0;
	stop_status = stop_result;
	firewall_status = firewall_result;
	start_status = 0;
}

static void test_success_stops_then_restarts_firewall(void)
{
	reset_case(0, 0);
	assert(rc_upnp_restart_run(mock_stop, mock_firewall_restart) == 0);
	assert(stop_calls == 1 && firewall_calls == 1);
	assert(rc_notify_merge_action_result(0, 0) == 0);
}

static void test_preflight_failure_preserves_running_daemon(void)
{
	reset_case(0, 0);
	preflight_status = ENETDOWN;
	assert(rc_upnp_restart_run_with_preflight(
		       mock_preflight, mock_stop, mock_firewall_restart) == ENETDOWN);
	assert(preflight_calls == 1);
	assert(stop_calls == 0 && firewall_calls == 0);
}

static void test_preflight_success_precedes_stop_and_firewall_restart(void)
{
	reset_case(0, 0);
	assert(rc_upnp_restart_run_with_preflight(
		       mock_preflight, mock_stop, mock_firewall_restart) == 0);
	assert(preflight_calls == 1);
	assert(stop_calls == 1 && firewall_calls == 1);
}

static void test_preflight_policy_rejects_missing_callbacks(void)
{
	reset_case(0, 0);
	assert(rc_upnp_restart_run_with_preflight(
		       NULL, mock_stop, mock_firewall_restart) == EINVAL);
	assert(rc_upnp_restart_run_with_preflight(
		       mock_preflight, NULL, mock_firewall_restart) == EINVAL);
	assert(rc_upnp_restart_run_with_preflight(
		       mock_preflight, mock_stop, NULL) == EINVAL);
	assert(preflight_calls == 0 && stop_calls == 0 && firewall_calls == 0);
}

static void test_stop_failure_aborts_firewall_restart_and_propagates(void)
{
	reset_case(EBUSY, 0);
	assert(rc_upnp_restart_run(mock_stop, mock_firewall_restart) == EBUSY);
	assert(stop_calls == 1 && firewall_calls == 0);
	assert(rc_notify_merge_action_result(0, stop_status) == -1);
}

static void test_firewall_refresh_failure_is_propagated(void)
{
	reset_case(0, EIO);
	assert(rc_upnp_restart_run(mock_stop, mock_firewall_restart) == EIO);
	assert(stop_calls == 1 && firewall_calls == 1);
}

static void test_stop_error_wins_when_firewall_is_not_attempted(void)
{
	reset_case(EBUSY, EIO);
	assert(rc_upnp_restart_run(mock_stop, mock_firewall_restart) == EBUSY);
	assert(stop_calls == 1 && firewall_calls == 0);
}

static void test_locked_restart_starts_only_after_firewall_success(void)
{
	reset_case(0, 0);
	assert(rc_upnp_restart_after_firewall_locked(
		       firewall_status, 1, mock_start_locked) == 0);
	assert(start_calls == 1);
	start_status = EIO;
	assert(rc_upnp_restart_after_firewall_locked(
		       firewall_status, 1, mock_start_locked) == EIO);
	assert(start_calls == 2);
}

static void test_locked_restart_skips_start_after_failure_or_in_ap_mode(void)
{
	reset_case(0, EACCES);
	assert(rc_upnp_restart_after_firewall_locked(
		       firewall_status, 1, mock_start_locked) == EACCES);
	assert(start_calls == 0);
	reset_case(0, 0);
	assert(rc_upnp_restart_after_firewall_locked(
		       firewall_status, 0, mock_start_locked) == 0);
	assert(start_calls == 0);
}

static void test_firewall_restart_mode_read_fails_closed(void)
{
    int router_mode = 99;

    assert(rc_upnp_firewall_restart_router_mode_status(0, 0, &router_mode) == 0);
    assert(router_mode == 1);
    assert(rc_upnp_firewall_restart_router_mode_status(0, 1, &router_mode) == 0);
    assert(router_mode == 0);

    router_mode = 99;
    assert(rc_upnp_firewall_restart_router_mode_status(EIO, 0, &router_mode) == EIO);
    assert(router_mode == 0);
    router_mode = 99;
    assert(rc_upnp_firewall_restart_router_mode_status(-1, 1, &router_mode) == -1);
    assert(router_mode == 0);
    assert(rc_upnp_firewall_restart_router_mode_status(0, 0, NULL) == EINVAL);
}

static void test_firewall_refresh_stops_upnp_when_not_router_mode(void)
{
    reset_case(EBUSY, EIO);
    assert(rc_upnp_firewall_restart_stop_if_not_router_mode(0, mock_stop) == EBUSY);
    assert(stop_calls == 1);

    reset_case(0, 0);
    assert(rc_upnp_firewall_restart_stop_if_not_router_mode(1, mock_stop) == 0);
    assert(stop_calls == 0);

    assert(rc_upnp_firewall_restart_stop_if_not_router_mode(2, mock_stop) == EINVAL);
    assert(rc_upnp_firewall_restart_stop_if_not_router_mode(0, NULL) == EINVAL);
    assert(stop_calls == 0);
}

static void test_locked_restart_rejects_invalid_policy(void)
{
	reset_case(0, 0);
	assert(rc_upnp_restart_after_firewall_locked(0, 2, mock_start_locked) == EINVAL);
	assert(rc_upnp_restart_after_firewall_locked(0, 1, NULL) == EINVAL);
	assert(start_calls == 0);
}

static void test_firewall_restart_preflight_rejects_unknown_inventory(void)
{
	assert(miniupnpd_firewall_restart_preflight_status(
		       PROCESS_PRESENCE_ABSENT, 0) == 0);
	assert(miniupnpd_firewall_restart_preflight_status(
		       PROCESS_PRESENCE_RUNNING, 0) == 0);
	assert(miniupnpd_firewall_restart_preflight_status(
		       PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES);
	assert(miniupnpd_firewall_restart_preflight_status(
		       PROCESS_PRESENCE_UNKNOWN, 0) == EIO);
	assert(miniupnpd_firewall_restart_preflight_status(
		       (enum process_presence)9, 0) == EINVAL);
}

static void test_runtime_mode_authorization_fails_closed(void)
{
	assert(miniupnpd_runtime_mode_authorization_status(0, 0) == 0);
	assert(miniupnpd_runtime_mode_authorization_status(EACCES, 0) == EACCES);
	assert(miniupnpd_runtime_mode_authorization_status(-1, 0) == EIO);
	assert(miniupnpd_runtime_mode_authorization_status(0, 1) == EPERM);
	assert(miniupnpd_runtime_mode_authorization_status(0, 2) == EINVAL);
	assert(miniupnpd_runtime_mode_authorization_status(0, -1) == EINVAL);
}

static void test_runtime_firewall_authorization_revokes_and_restores(void)
{
	assert(miniupnpd_runtime_firewall_authorization_status(1, 0, 0, 0) == 0);
	assert(miniupnpd_runtime_firewall_authorization_status(0, 0, 0, 0) == EACCES);
	assert(miniupnpd_runtime_firewall_authorization_status(1, 0, 0, EIO) == EIO);
	assert(miniupnpd_runtime_firewall_authorization_status(1, 0, 0, -1) == EIO);
	assert(miniupnpd_runtime_firewall_authorization_status(1, EACCES, 0, 0) == EACCES);
	assert(miniupnpd_runtime_firewall_authorization_status(1, 0, 1, 0) == EPERM);
	assert(miniupnpd_runtime_firewall_authorization_status(1, 0, 2, 0) == EINVAL);
}

static void test_runtime_start_requires_latest_firewall_grant(void)
{
	assert(miniupnpd_runtime_start_authorization_status(1, 1, 0, 0) == 0);
	assert(miniupnpd_runtime_start_authorization_status(0, 1, 0, 0) == EACCES);
	assert(miniupnpd_runtime_start_authorization_status(1, 0, 0, 0) == EACCES);
	assert(miniupnpd_runtime_start_authorization_status(1, 1, EIO, 0) == EIO);
	assert(miniupnpd_runtime_start_authorization_status(1, 1, 0, 1) == EPERM);
	assert(miniupnpd_runtime_start_authorization_status(1, 1, 0, 2) == EINVAL);
}

static void test_invalid_callbacks_fail_without_side_effects(void)
{
	reset_case(0, 0);
	assert(rc_upnp_restart_run(NULL, mock_firewall_restart) == EINVAL);
	assert(rc_upnp_restart_run(mock_stop, NULL) == EINVAL);
	assert(stop_calls == 0 && firewall_calls == 0);
}

int main(void)
{
	test_preflight_failure_preserves_running_daemon();
	test_preflight_success_precedes_stop_and_firewall_restart();
	test_preflight_policy_rejects_missing_callbacks();
	test_success_stops_then_restarts_firewall();
	test_stop_failure_aborts_firewall_restart_and_propagates();
	test_firewall_refresh_failure_is_propagated();
	test_stop_error_wins_when_firewall_is_not_attempted();
	test_locked_restart_starts_only_after_firewall_success();
	test_locked_restart_skips_start_after_failure_or_in_ap_mode();
	test_firewall_restart_mode_read_fails_closed();
	test_firewall_refresh_stops_upnp_when_not_router_mode();
	test_locked_restart_rejects_invalid_policy();
	test_invalid_callbacks_fail_without_side_effects();
	test_firewall_restart_preflight_rejects_unknown_inventory();
	test_runtime_mode_authorization_fails_closed();
	test_runtime_firewall_authorization_revokes_and_restores();
	test_runtime_start_requires_latest_firewall_grant();
	puts("RC UPnP/firewall restart preflight, serialization and result policy: PASS");
	return 0;
}
