#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "vpn_server_restart_policy.h"
#include "vpn_client_restart_policy.h"
#include "vpn_ap_mode_policy.h"
#include "rc_notify_batch_policy.h"

static void
test_vpn_client_ap_mode_gate_requires_cleanup(void)
{
    int should_stop = -1;

    assert(vpn_ap_mode_router_service_stop_required(
        0, 0, &should_stop) == 0);
    assert(should_stop == 0);

    assert(vpn_ap_mode_router_service_stop_required(
        0, 1, &should_stop) == 0);
    assert(should_stop == 1);

    should_stop = 1;
    assert(vpn_ap_mode_router_service_stop_required(
        EACCES, 0, &should_stop) == EACCES);
    assert(should_stop == 0);

    assert(vpn_ap_mode_router_service_stop_required(
        -1, 0, &should_stop) == EIO);
    assert(should_stop == 0);
    assert(vpn_ap_mode_router_service_stop_required(
        0, 2, &should_stop) == EINVAL);
    assert(vpn_ap_mode_router_service_stop_required(
        0, 0, NULL) == EINVAL);
}

static void
test_success_stays_success(void)
{
    assert(vpn_server_restart_first_error(0, 0) == 0);
    assert(rc_notify_merge_action_result(0, vpn_server_restart_first_error(0, 0)) == 0);
}

static void
test_start_failure_is_returned(void)
{
    assert(vpn_server_restart_first_error(0, EIO) == EIO);
    assert(rc_notify_merge_action_result(0, vpn_server_restart_first_error(0, EIO)) == -1);
}

static void
test_restore_failure_is_returned_when_start_succeeded(void)
{
    assert(vpn_server_restart_first_error(0, EBUSY) == EBUSY);
    assert(rc_notify_merge_action_result(0, vpn_server_restart_first_error(0, EBUSY)) == -1);
}

static void
test_first_failure_survives_later_restore_and_unlock_errors(void)
{
    int status = vpn_server_restart_first_error(0, EIO);
    status = vpn_server_restart_first_error(status, EBUSY);
    status = vpn_server_restart_first_error(status, -1);
    assert(status == EIO);
    assert(rc_notify_merge_action_result(0, status) == -1);
}

static void
test_first_errno_preserves_chronological_failure(void)
{
    assert(vpn_server_restart_first_errno(0, 0, EACCES) == EACCES);
    assert(vpn_server_restart_first_errno(EIO, EACCES, EBUSY) == EACCES);
    assert(vpn_server_restart_first_errno(EIO, 0, EBUSY) == EIO);
    assert(vpn_server_restart_first_errno(0, 0, 0) == EIO);
}

static void
test_restart_policy_read_failure_errno_is_preserved(void)
{
    assert(vpn_server_restart_read_failure_errno(EACCES, ENOENT) == EACCES);
    assert(vpn_server_restart_read_failure_errno(-1, EACCES) == EACCES);
    assert(vpn_server_restart_read_failure_errno(-1, 0) == EIO);
    assert(vpn_server_restart_read_failure_errno(0, 0) == EIO);
}

static void
test_shared_restore_failure_errno_is_preserved_after_diagnostic(void)
{
    int saved_errno;
    int diagnostic_errno;

    saved_errno = vpn_server_restart_restore_failure_errno(-1, ENOSPC);
    diagnostic_errno = EBUSY; /* logmessage() may replace errno. */
    assert(diagnostic_errno != saved_errno);
    diagnostic_errno = vpn_server_restart_restore_failure_errno(-1,
                                                                saved_errno);
    assert(diagnostic_errno == ENOSPC);
    assert(vpn_server_restart_restore_failure_errno(-1, 0) == EIO);
    assert(vpn_server_restart_restore_failure_errno(-EIO, EACCES) == EACCES);
    assert(vpn_server_restart_restore_failure_errno(0, EBUSY) == 0);
    assert(vpn_server_restart_restore_failure_errno(1, EBUSY) == 0);
}

static void
test_openvpn_legacy_positive_start_failure_is_normalized(void)
{
    int failure_errno = -1;

    assert(vpn_server_openvpn_start_status_normalize(
        0, EBUSY, &failure_errno) == 0);
    assert(failure_errno == 0);

    /* Positive 1 is a legacy boolean failure, not EPERM. */
    assert(vpn_server_openvpn_start_status_normalize(
        1, EINVAL, &failure_errno) == -1);
    assert(failure_errno == EINVAL);
    assert(vpn_server_openvpn_start_status_normalize(
        1, 0, &failure_errno) == -1);
    assert(failure_errno == EIO);

    /* Existing negative status conventions and their errno remain intact. */
    assert(vpn_server_openvpn_start_status_normalize(
        -1, EACCES, &failure_errno) == -1);
    assert(failure_errno == EACCES);
    assert(vpn_server_openvpn_start_status_normalize(
        -1, 0, &failure_errno) == -1);
    assert(failure_errno == EIO);
}

static void
test_openvpn_client_legacy_start_failure_is_normalized(void)
{
    int failure_errno = -1;

    assert(vpn_client_openvpn_start_status_normalize(
        0, EBUSY, &failure_errno) == 0);
    assert(failure_errno == 0);

    /* Legacy boolean 1 is not EPERM; prefer the errno captured at the call. */
    assert(vpn_client_openvpn_start_status_normalize(
        1, EINVAL, &failure_errno) == -1);
    assert(failure_errno == EINVAL);
    assert(vpn_client_openvpn_start_status_normalize(
        1, 0, &failure_errno) == -1);
    assert(failure_errno == EIO);

    /* Other positive legacy statuses can carry an errno if errno was lost. */
    assert(vpn_client_openvpn_start_status_normalize(
        ENOSPC, 0, &failure_errno) == -1);
    assert(failure_errno == ENOSPC);

    /* Negative RC errors keep their status and captured errno. */
    assert(vpn_client_openvpn_start_status_normalize(
        -1, EACCES, &failure_errno) == -1);
    assert(failure_errno == EACCES);
    assert(vpn_client_openvpn_start_status_normalize(
        -1, 0, &failure_errno) == -1);
    assert(failure_errno == EIO);
}

static void
test_unlock_failure_is_returned_after_successful_operations(void)
{
    assert(vpn_server_restart_first_error(0, -1) == -1);
    assert(rc_notify_merge_action_result(0, vpn_server_restart_first_error(0, -1)) == -1);
}

static void
test_positive_wait_status_is_not_lost(void)
{
    assert(vpn_server_restart_first_error(0, 256) == 256);
}

static void
test_wan_restart_failure_blocks_vpn_server_start(void)
{
    const int failures[] = { -1, -EIO, EIO, EBUSY, ETIMEDOUT, 256 };
    int i;

    assert(vpn_server_restart_wan_allows_start(0));
    for (i = 0; i < (int)(sizeof(failures) / sizeof(failures[0])); ++i)
        assert(!vpn_server_restart_wan_allows_start(failures[i]));
}

static void
test_wan_auxiliary_error_does_not_block_vpn_server_start(void)
{
    const int aggregate_restart_status = EIO;
    const int core_start_status = 0;

    /* detect_link/L2TP auxiliary failures do not override a successful WAN core start. */
    assert(aggregate_restart_status != 0);
    assert(vpn_server_restart_wan_allows_start(core_start_status));
}

static void
test_firewall_failure_blocks_vpn_server_restart(void)
{
    assert(vpn_server_restart_firewall_allows_start(0));
    assert(!vpn_server_restart_firewall_allows_start(EIO));
    assert(!vpn_server_restart_firewall_allows_start(-1));
}


static void
test_shared_daemon_restore_does_not_bypass_server_start_gate(void)
{
    assert(vpn_server_restart_restore_allows_server_listener(0, 0));
    assert(!vpn_server_restart_restore_allows_server_listener(EIO, 0));
    assert(!vpn_server_restart_restore_allows_server_listener(-1, 0));
    assert(!vpn_server_restart_restore_allows_server_listener(0, EBUSY));
    assert(!vpn_server_restart_restore_allows_server_listener(0, -1));
    assert(!vpn_server_restart_restore_allows_server_listener(EIO, EBUSY));
}

static void
test_client_shared_restore_obeys_firewall_gate(void)
{
    assert(vpn_client_restart_restore_allows_server_listener(0));
    assert(!vpn_client_restart_restore_allows_server_listener(EIO));
    assert(!vpn_client_restart_restore_allows_server_listener(EPERM));
    assert(!vpn_client_restart_restore_allows_server_listener(-1));
}

static int openvpn_step_order;
static int openvpn_stop_status;
static int openvpn_clear_status;
static int openvpn_start_status;

static int
mock_openvpn_stop(void)
{
    openvpn_step_order = openvpn_step_order * 10 + 1;
    return openvpn_stop_status;
}

static int
mock_openvpn_clear_lease(void)
{
    openvpn_step_order = openvpn_step_order * 10 + 2;
    return openvpn_clear_status;
}

static int
mock_openvpn_start(void)
{
    openvpn_step_order = openvpn_step_order * 10 + 3;
    return openvpn_start_status;
}

static void
reset_openvpn_restart(int stop_status, int clear_status, int start_status)
{
    openvpn_step_order = 0;
    openvpn_stop_status = stop_status;
    openvpn_clear_status = clear_status;
    openvpn_start_status = start_status;
}

static void
test_openvpn_restart_runs_stop_clear_start_in_order(void)
{
    reset_openvpn_restart(0, 0, 0);
    assert(vpn_openvpn_server_restart_run(mock_openvpn_stop,
        mock_openvpn_clear_lease, mock_openvpn_start) == 0);
    assert(openvpn_step_order == 123);
}

static void
test_openvpn_restart_stop_failure_prevents_lease_clear_and_start(void)
{
    reset_openvpn_restart(EBUSY, 0, 0);
    assert(vpn_openvpn_server_restart_run(mock_openvpn_stop,
        mock_openvpn_clear_lease, mock_openvpn_start) == EBUSY);
    assert(openvpn_step_order == 1);
    assert(rc_notify_merge_action_result(0, EBUSY) == -1);
}

static void
test_openvpn_restart_lease_clear_failure_prevents_start(void)
{
    reset_openvpn_restart(0, EIO, 0);
    assert(vpn_openvpn_server_restart_run(mock_openvpn_stop,
        mock_openvpn_clear_lease, mock_openvpn_start) == EIO);
    assert(openvpn_step_order == 12);
}

static void
test_openvpn_restart_start_failure_is_returned(void)
{
    reset_openvpn_restart(0, 0, ESRCH);
    assert(vpn_openvpn_server_restart_run(mock_openvpn_stop,
        mock_openvpn_clear_lease, mock_openvpn_start) == ESRCH);
    assert(openvpn_step_order == 123);
}

static void
test_openvpn_restart_rejects_invalid_steps(void)
{
    reset_openvpn_restart(0, 0, 0);
    assert(vpn_openvpn_server_restart_run(NULL,
        mock_openvpn_clear_lease, mock_openvpn_start) == EINVAL);
    assert(vpn_openvpn_server_restart_run(mock_openvpn_stop,
        NULL, mock_openvpn_start) == EINVAL);
    assert(vpn_openvpn_server_restart_run(mock_openvpn_stop,
        mock_openvpn_clear_lease, NULL) == EINVAL);
    assert(openvpn_step_order == 0);
}

static void
test_shared_xl2tpd_restoration_decision(void)
{
    assert(vpn_server_restart_should_restore_shared_xl2tpd(1, 1, 0));
    assert(vpn_server_restart_should_restore_shared_xl2tpd(1, 0, 1));
    assert(vpn_server_restart_should_restore_shared_xl2tpd(1, 1, 1));
    assert(!vpn_server_restart_should_restore_shared_xl2tpd(0, 1, 0));
    assert(!vpn_server_restart_should_restore_shared_xl2tpd(0, 0, 1));
    assert(!vpn_server_restart_should_restore_shared_xl2tpd(1, 0, 0));
}

static void
test_client_restart_restores_shared_xl2tpd_after_incomplete_stop(void)
{
    assert(vpn_client_restart_should_restore_shared_xl2tpd(1, 1, 0));
    assert(vpn_client_restart_should_restore_shared_xl2tpd(1, 0, 1));
    assert(vpn_client_restart_should_restore_shared_xl2tpd(1, 1, 1));
    assert(!vpn_client_restart_should_restore_shared_xl2tpd(0, 1, 0));
    assert(!vpn_client_restart_should_restore_shared_xl2tpd(0, 0, 1));
    assert(!vpn_client_restart_should_restore_shared_xl2tpd(1, 0, 0));
}

static void
test_client_shared_xl2tpd_restore_is_attempted_when_dependency_read_fails(void)
{
    assert(vpn_client_restart_should_attempt_restore_shared_xl2tpd(
        1, 0, 1, 0));
    assert(vpn_client_restart_should_attempt_restore_shared_xl2tpd(
        1, 0, 0, 1));
    assert(vpn_client_restart_should_attempt_restore_shared_xl2tpd(
        1, EIO, 0, 0));
    assert(vpn_client_restart_should_attempt_restore_shared_xl2tpd(
        1, -1, 0, 0));
    assert(!vpn_client_restart_should_attempt_restore_shared_xl2tpd(
        0, EIO, 0, 0));
    assert(!vpn_client_restart_should_attempt_restore_shared_xl2tpd(
        1, 0, 0, 0));
}

static void
test_shared_xl2tpd_restore_is_attempted_when_dependency_read_fails(void)
{
	assert(vpn_server_restart_should_attempt_restore_shared_xl2tpd(1, EIO, 0, 0));
	assert(vpn_server_restart_should_attempt_restore_shared_xl2tpd(1, -1, 0, 0));
	assert(!vpn_server_restart_should_attempt_restore_shared_xl2tpd(0, EIO, 0, 0));
}

struct vpn_server_stop_restore_fixture {
    int operation_order;
    int stop_status;
    int restore_status;
};

static int
mock_vpn_server_stop(void *context)
{
    struct vpn_server_stop_restore_fixture *fixture = context;

    fixture->operation_order = fixture->operation_order * 10 + 1;
    return fixture->stop_status;
}

static int
mock_vpn_server_restore_shared(void *context)
{
    struct vpn_server_stop_restore_fixture *fixture = context;

    fixture->operation_order = fixture->operation_order * 10 + 2;
    return fixture->restore_status;
}

static void
test_vpn_server_stop_always_attempts_shared_restore(void)
{
    struct vpn_server_stop_restore_fixture fixture;

    fixture.operation_order = 0;
    fixture.stop_status = 0;
    fixture.restore_status = 0;
    assert(vpn_server_stop_restore_run(mock_vpn_server_stop,
        mock_vpn_server_restore_shared, &fixture) == 0);
    assert(fixture.operation_order == 12);

    fixture.operation_order = 0;
    fixture.stop_status = EBUSY;
    fixture.restore_status = 0;
    assert(vpn_server_stop_restore_run(mock_vpn_server_stop,
        mock_vpn_server_restore_shared, &fixture) == EBUSY);
    assert(fixture.operation_order == 12);

    fixture.operation_order = 0;
    fixture.stop_status = 0;
    fixture.restore_status = EIO;
    assert(vpn_server_stop_restore_run(mock_vpn_server_stop,
        mock_vpn_server_restore_shared, &fixture) == EIO);
    assert(fixture.operation_order == 12);

    fixture.operation_order = 0;
    fixture.stop_status = EBUSY;
    fixture.restore_status = EIO;
    assert(vpn_server_stop_restore_run(mock_vpn_server_stop,
        mock_vpn_server_restore_shared, &fixture) == EBUSY);
    assert(fixture.operation_order == 12);

    assert(vpn_server_stop_restore_run(NULL,
        mock_vpn_server_restore_shared, &fixture) == EINVAL);
    assert(vpn_server_stop_restore_run(mock_vpn_server_stop,
        NULL, &fixture) == EINVAL);
}

int
main(void)
{
    test_vpn_client_ap_mode_gate_requires_cleanup();
    test_success_stays_success();
    test_vpn_server_stop_always_attempts_shared_restore();
    test_shared_xl2tpd_restoration_decision();
    test_shared_xl2tpd_restore_is_attempted_when_dependency_read_fails();
    test_client_restart_restores_shared_xl2tpd_after_incomplete_stop();
    test_client_shared_xl2tpd_restore_is_attempted_when_dependency_read_fails();
    test_client_shared_restore_obeys_firewall_gate();
    test_start_failure_is_returned();
    test_restore_failure_is_returned_when_start_succeeded();
    test_first_failure_survives_later_restore_and_unlock_errors();
    test_first_errno_preserves_chronological_failure();
    test_restart_policy_read_failure_errno_is_preserved();
    test_shared_restore_failure_errno_is_preserved_after_diagnostic();
    test_openvpn_legacy_positive_start_failure_is_normalized();
    test_openvpn_client_legacy_start_failure_is_normalized();
    test_unlock_failure_is_returned_after_successful_operations();
    test_positive_wait_status_is_not_lost();
    test_wan_restart_failure_blocks_vpn_server_start();
    test_wan_auxiliary_error_does_not_block_vpn_server_start();
    test_firewall_failure_blocks_vpn_server_restart();
    test_shared_daemon_restore_does_not_bypass_server_start_gate();
    test_openvpn_restart_runs_stop_clear_start_in_order();
    test_openvpn_restart_stop_failure_prevents_lease_clear_and_start();
    test_openvpn_restart_lease_clear_failure_prevents_start();
    test_openvpn_restart_start_failure_is_returned();
    test_openvpn_restart_rejects_invalid_steps();
    puts("VPN server and OpenVPN restart status propagation policy: PASS");
    return 0;
}
