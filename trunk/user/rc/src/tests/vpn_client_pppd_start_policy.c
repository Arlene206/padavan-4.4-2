#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "vpn_client_pppd_start_policy.h"
#include "detached_daemon_start_policy.h"


struct pppd_rollback_gate_fixture {
	unsigned int fence_calls;
	unsigned int stop_calls;
	int fence_result;
	int fence_errno;
	int stop_result;
	int stop_errno;
};

static int
fixture_rollback_fence(void *opaque)
{
	struct pppd_rollback_gate_fixture *fixture =
		(struct pppd_rollback_gate_fixture *)opaque;

	fixture->fence_calls++;
	if (fixture->fence_result < 0)
		errno = fixture->fence_errno;
	return fixture->fence_result;
}

static int
fixture_rollback_stop(void *opaque)
{
	struct pppd_rollback_gate_fixture *fixture =
		(struct pppd_rollback_gate_fixture *)opaque;

	fixture->stop_calls++;
	if (fixture->stop_result < 0)
		errno = fixture->stop_errno;
	return fixture->stop_result;
}

static void
test_rollback_fence_failure_never_stops_pppd(void)
{
	struct pppd_rollback_gate_fixture fixture;
	int fence_status = 0, stop_status = -1;

	memset(&fixture, 0, sizeof(fixture));
	fixture.fence_result = -1;
	fixture.fence_errno = EBUSY;
	errno = 0;
	assert(vpn_client_pppd_start_policy_rollback_after_fence(
		fixture_rollback_fence, fixture_rollback_stop, &fixture,
		&fence_status, &stop_status) == EBUSY);
	assert(fence_status == EBUSY);
	assert(stop_status == 0);
	assert(fixture.fence_calls == 1U);
	assert(fixture.stop_calls == 0U);
	assert(errno == EBUSY);

	memset(&fixture, 0, sizeof(fixture));
	fixture.fence_result = EACCES;
	fence_status = 0;
	stop_status = -1;
	assert(vpn_client_pppd_start_policy_rollback_after_fence(
		fixture_rollback_fence, fixture_rollback_stop, &fixture,
		&fence_status, &stop_status) == EACCES);
	assert(fence_status == EACCES);
	assert(stop_status == 0);
	assert(fixture.stop_calls == 0U);
}

static void
test_rollback_stops_only_after_successful_fence(void)
{
	struct pppd_rollback_gate_fixture fixture;
	int fence_status = -1, stop_status = -1;

	memset(&fixture, 0, sizeof(fixture));
	fixture.fence_result = 0;
	fixture.stop_result = 0;
	assert(vpn_client_pppd_start_policy_rollback_after_fence(
		fixture_rollback_fence, fixture_rollback_stop, &fixture,
		&fence_status, &stop_status) == 0);
	assert(fence_status == 0 && stop_status == 0);
	assert(fixture.fence_calls == 1U && fixture.stop_calls == 1U);

	memset(&fixture, 0, sizeof(fixture));
	fixture.fence_result = 0;
	fixture.stop_result = -1;
	fixture.stop_errno = ESRCH;
	fence_status = -1;
	stop_status = -1;
	errno = 0;
	assert(vpn_client_pppd_start_policy_rollback_after_fence(
		fixture_rollback_fence, fixture_rollback_stop, &fixture,
		&fence_status, &stop_status) == ESRCH);
	assert(fence_status == 0 && stop_status == ESRCH);
	assert(fixture.stop_calls == 1U);
	assert(errno == ESRCH);
}

struct pppd_probe_fixture {
	enum process_presence states[PROCESS_PRESENCE_START_PROBE_ATTEMPTS];
	int scan_errors[PROCESS_PRESENCE_START_PROBE_ATTEMPTS];
	int wait_results[PROCESS_PRESENCE_START_PROBE_ATTEMPTS];
	unsigned int wait_seconds[PROCESS_PRESENCE_START_PROBE_ATTEMPTS];
	unsigned int presence_calls;
	unsigned int wait_calls;
	unsigned int rollback_calls;
	int rollback_result;
	int rollback_errno;
};

static enum process_presence
fixture_pppd_presence(void *opaque, int *scan_error)
{
	struct pppd_probe_fixture *fixture =
		(struct pppd_probe_fixture *)opaque;
	unsigned int index = fixture->presence_calls++;

	if (index >= PROCESS_PRESENCE_START_PROBE_ATTEMPTS)
		return PROCESS_PRESENCE_UNKNOWN;
	if (scan_error)
		*scan_error = fixture->scan_errors[index];
	return fixture->states[index];
}

static int
fixture_pppd_wait(unsigned int seconds, void *opaque)
{
	struct pppd_probe_fixture *fixture =
		(struct pppd_probe_fixture *)opaque;
	unsigned int index = fixture->wait_calls++;

	if (index >= PROCESS_PRESENCE_START_PROBE_ATTEMPTS)
		return EIO;
	fixture->wait_seconds[index] = seconds;
	return fixture->wait_results[index];
}

static int
fixture_pppd_rollback(void *opaque)
{
	struct pppd_probe_fixture *fixture =
		(struct pppd_probe_fixture *)opaque;

	fixture->rollback_calls++;
	if (fixture->rollback_result < 0)
		errno = fixture->rollback_errno;
	return fixture->rollback_result;
}


static void
test_transient_eagain_inventory_race_retries_until_running(void)
{
	struct pppd_probe_fixture fixture;
	int failure_status = -1;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_UNKNOWN;
	fixture.scan_errors[0] = EAGAIN;
	fixture.states[1] = PROCESS_PRESENCE_RUNNING;
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, fixture_pppd_wait, &fixture,
		&failure_status) == 0);
	assert(failure_status == 0);
	assert(fixture.presence_calls == 2U);
	assert(fixture.wait_calls == 2U);
	assert(fixture.wait_seconds[0] == PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS);
	assert(fixture.wait_seconds[1] == PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS);
}

static void
test_transient_eagain_inventory_race_exhausts_bounded_budget(void)
{
	struct pppd_probe_fixture fixture;
	int failure_status = 0;
	unsigned int i;

	memset(&fixture, 0, sizeof(fixture));
	for (i = 0; i < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; ++i) {
		fixture.states[i] = PROCESS_PRESENCE_UNKNOWN;
		fixture.scan_errors[i] = EAGAIN;
	}
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, fixture_pppd_wait, &fixture,
		&failure_status) == -1);
	assert(failure_status == ETIMEDOUT);
	assert(errno == ETIMEDOUT);
	assert(fixture.presence_calls == PROCESS_PRESENCE_START_PROBE_ATTEMPTS);
	assert(fixture.wait_calls == PROCESS_PRESENCE_START_PROBE_ATTEMPTS);
}

static void
test_delayed_identity_appearance_is_accepted(void)
{
	struct pppd_probe_fixture fixture;
	int failure_status = -1;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_ABSENT;
	fixture.states[1] = PROCESS_PRESENCE_ABSENT;
	fixture.states[2] = PROCESS_PRESENCE_RUNNING;
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, fixture_pppd_wait, &fixture,
		&failure_status) == 0);
	assert(failure_status == 0);
	assert(fixture.presence_calls == 3U);
	assert(fixture.wait_calls == 3U);
	assert(fixture.wait_seconds[0] ==
	       PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS);
	assert(fixture.wait_seconds[1] ==
	       PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS);
	assert(fixture.wait_seconds[2] ==
	       PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS);
}

static void
test_missing_identity_times_out(void)
{
	struct pppd_probe_fixture fixture;
	int failure_status = 0;
	unsigned int i;

	memset(&fixture, 0, sizeof(fixture));
	for (i = 0; i < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; ++i)
		fixture.states[i] = PROCESS_PRESENCE_ABSENT;
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, fixture_pppd_wait, &fixture,
		&failure_status) == -1);
	assert(failure_status == ETIMEDOUT);
	assert(fixture.presence_calls ==
	       PROCESS_PRESENCE_START_PROBE_ATTEMPTS);
	assert(fixture.wait_calls == PROCESS_PRESENCE_START_PROBE_ATTEMPTS);
}

static void
test_unknown_identity_fails_closed_with_errno(void)
{
	struct pppd_probe_fixture fixture;
	int failure_status = 0;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_UNKNOWN;
	fixture.scan_errors[0] = EACCES;
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, fixture_pppd_wait, &fixture,
		&failure_status) == -1);
	assert(failure_status == EACCES);
	assert(fixture.presence_calls == 1U);
	assert(fixture.wait_calls == 1U);
	assert(errno == EACCES);
}

static void
test_wait_error_and_invalid_arguments_fail_closed(void)
{
	struct pppd_probe_fixture fixture;
	int failure_status = 0;

	memset(&fixture, 0, sizeof(fixture));
	fixture.wait_results[0] = EINTR;
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, fixture_pppd_wait, &fixture,
		&failure_status) == -1);
	assert(failure_status == EINTR);
	assert(fixture.presence_calls == 0U);
	assert(fixture.wait_calls == 1U);

	assert(vpn_client_pppd_start_policy_wait_for_identity(
		NULL, fixture_pppd_wait, &fixture, &failure_status) == -1);
	assert(failure_status == EINVAL);
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, NULL, &fixture, &failure_status) == -1);
	assert(failure_status == EINVAL);
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, fixture_pppd_wait, &fixture, NULL) == -1);
	assert(errno == EINVAL);
}

static void
test_invalid_process_state_is_not_treated_as_running(void)
{
	struct pppd_probe_fixture fixture;
	int failure_status = 0;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = (enum process_presence)99;
	assert(vpn_client_pppd_start_policy_wait_for_identity(
		fixture_pppd_presence, fixture_pppd_wait, &fixture,
		&failure_status) == -1);
	assert(failure_status == EIO);
}


static void
test_start_failure_rolls_back_once_and_preserves_original_status(void)
{
	struct pppd_probe_fixture fixture;
	int failure_status = 0, rollback_status = 0;
	unsigned int i;

	/* An absent detached process times out; failed cleanup must not mask it. */
	memset(&fixture, 0, sizeof(fixture));
	for (i = 0; i < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; ++i)
		fixture.states[i] = PROCESS_PRESENCE_ABSENT;
	fixture.rollback_result = EBUSY;
	errno = 0;
	assert(vpn_client_pppd_start_policy_wait_for_identity_with_rollback(
		fixture_pppd_presence, fixture_pppd_wait, fixture_pppd_rollback,
		&fixture, &failure_status, &rollback_status) == -1);
	assert(failure_status == ETIMEDOUT);
	assert(rollback_status == EBUSY);
	assert(fixture.rollback_calls == 1U);
	assert(errno == ETIMEDOUT);

	/* UNKNOWN identity also triggers one rollback and keeps scan errno. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_UNKNOWN;
	fixture.scan_errors[0] = EACCES;
	fixture.rollback_result = -1;
	fixture.rollback_errno = EBUSY;
	failure_status = 0;
	rollback_status = 0;
	errno = 0;
	assert(vpn_client_pppd_start_policy_wait_for_identity_with_rollback(
		fixture_pppd_presence, fixture_pppd_wait, fixture_pppd_rollback,
		&fixture, &failure_status, &rollback_status) == -1);
	assert(failure_status == EACCES);
	assert(rollback_status == EBUSY);
	assert(fixture.rollback_calls == 1U);
	assert(errno == EACCES);

	/* A failed initial wait is also post-launch failure and must roll back. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.wait_results[0] = EINTR;
	fixture.rollback_result = 0;
	failure_status = 0;
	rollback_status = -1;
	errno = 0;
	assert(vpn_client_pppd_start_policy_wait_for_identity_with_rollback(
		fixture_pppd_presence, fixture_pppd_wait, fixture_pppd_rollback,
		&fixture, &failure_status, &rollback_status) == -1);
	assert(failure_status == EINTR);
	assert(rollback_status == 0);
	assert(fixture.rollback_calls == 1U);
	assert(errno == EINTR);
}

static void
test_running_identity_does_not_trigger_rollback(void)
{
	struct pppd_probe_fixture fixture;
	int failure_status = -1, rollback_status = -1;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_RUNNING;
	assert(vpn_client_pppd_start_policy_wait_for_identity_with_rollback(
		fixture_pppd_presence, fixture_pppd_wait, fixture_pppd_rollback,
		&fixture, &failure_status, &rollback_status) == 0);
	assert(failure_status == 0);
	assert(rollback_status == 0);
	assert(fixture.rollback_calls == 0U);
}

static void
test_invalid_rollback_arguments_fail_without_invoking_cleanup(void)
{
	struct pppd_probe_fixture fixture;
	int failure_status = 0, rollback_status = 0;

	memset(&fixture, 0, sizeof(fixture));
	assert(vpn_client_pppd_start_policy_wait_for_identity_with_rollback(
		fixture_pppd_presence, fixture_pppd_wait, NULL, &fixture,
		&failure_status, &rollback_status) == -1);
	assert(failure_status == EINVAL);
	assert(rollback_status == 0);
	assert(fixture.rollback_calls == 0U);
	assert(errno == EINVAL);

	assert(vpn_client_pppd_start_policy_wait_for_identity_with_rollback(
		fixture_pppd_presence, fixture_pppd_wait, fixture_pppd_rollback,
		&fixture, NULL, &rollback_status) == -1);
	assert(rollback_status == 0);
	assert(fixture.rollback_calls == 0U);
	assert(errno == EINVAL);
}

struct route_lease_start_fixture {
	unsigned int replay_calls;
	int replay_status;
};

static int
fixture_route_lease_replay(void *opaque)
{
	struct route_lease_start_fixture *fixture =
		(struct route_lease_start_fixture *)opaque;

	fixture->replay_calls++;
	if (fixture->replay_status != 0)
		errno = fixture->replay_status;
	return fixture->replay_status;
}

static void
test_route_lease_preflight_combines_all_ppp_owners(void)
{
	assert(vpn_client_pppd_start_policy_combine_presence(
		PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT) ==
		PROCESS_PRESENCE_ABSENT);
	assert(vpn_client_pppd_start_policy_combine_presence(
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_ABSENT) ==
		PROCESS_PRESENCE_RUNNING);
	assert(vpn_client_pppd_start_policy_combine_presence(
		PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_RUNNING) ==
		PROCESS_PRESENCE_RUNNING);
	/* A live owner prevents a second protocol even if the other probe is unknown. */
	assert(vpn_client_pppd_start_policy_combine_presence(
		PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_RUNNING) ==
		PROCESS_PRESENCE_RUNNING);
	assert(vpn_client_pppd_start_policy_combine_presence(
		PROCESS_PRESENCE_RUNNING, (enum process_presence)99) ==
		PROCESS_PRESENCE_RUNNING);
	assert(vpn_client_pppd_start_policy_combine_presence(
		PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_ABSENT) ==
		PROCESS_PRESENCE_UNKNOWN);
	assert(vpn_client_pppd_start_policy_combine_presence(
		PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_UNKNOWN) ==
		PROCESS_PRESENCE_UNKNOWN);
	assert(vpn_client_pppd_start_policy_combine_presence(
		PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_UNKNOWN) ==
		PROCESS_PRESENCE_UNKNOWN);
	assert(vpn_client_pppd_start_policy_combine_presence(
		(enum process_presence)99, PROCESS_PRESENCE_ABSENT) ==
		PROCESS_PRESENCE_UNKNOWN);
}

static void
test_cross_protocol_preflight_preserves_running_openvpn_owner(void)
{
	struct route_lease_start_fixture fixture;
	enum process_presence combined;
	int already_running = 0;

	memset(&fixture, 0, sizeof(fixture));

	/*
	 * The selected profile may now be PPTP, but a live OpenVPN client still
	 * owns the VPN-client slot. Do not replay PPP lease state or start again.
	 */
	combined = vpn_client_pppd_start_policy_combine_presence_with_openvpn(
		PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_RUNNING);
	assert(combined == PROCESS_PRESENCE_RUNNING);
	assert(vpn_client_pppd_start_policy_prepare_route_lease(
		combined, fixture_route_lease_replay, &fixture,
		&already_running) == 0);
	assert(already_running == 1);
	assert(fixture.replay_calls == 0U);

	/* An unreadable OpenVPN PID identity blocks route cleanup and startup. */
	combined = vpn_client_pppd_start_policy_combine_presence_with_openvpn(
		PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_UNKNOWN);
	already_running = 0;
	errno = 0;
	assert(vpn_client_pppd_start_policy_prepare_route_lease(
		combined, fixture_route_lease_replay, &fixture,
		&already_running) == EIO);
	assert(already_running == 0);
	assert(fixture.replay_calls == 0U);
	assert(errno == EIO);

	/* A new protocol is allowed only when all existing owners are absent. */
	combined = vpn_client_pppd_start_policy_combine_presence_with_openvpn(
		PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_ABSENT);
	assert(vpn_client_pppd_start_policy_prepare_route_lease(
		combined, fixture_route_lease_replay, &fixture,
		&already_running) == 0);
	assert(already_running == 0);
	assert(fixture.replay_calls == 1U);
}

static void
test_route_lease_preflight_only_replays_for_absent_session(void)
{
	struct route_lease_start_fixture fixture;
	int already_running = -1;

	memset(&fixture, 0, sizeof(fixture));
	assert(vpn_client_pppd_start_policy_prepare_route_lease(
		PROCESS_PRESENCE_ABSENT, fixture_route_lease_replay,
		&fixture, &already_running) == 0);
	assert(already_running == 0);
	assert(fixture.replay_calls == 1U);

	/* A current PPP/L2TP connection owns the lease and must remain untouched. */
	fixture.replay_calls = 0;
	already_running = 0;
	assert(vpn_client_pppd_start_policy_prepare_route_lease(
		PROCESS_PRESENCE_RUNNING, fixture_route_lease_replay,
		&fixture, &already_running) == 0);
	assert(already_running == 1);
	assert(fixture.replay_calls == 0U);

	/* Unknown identity cannot authorize destructive route replay. */
	already_running = 0;
	errno = 0;
	assert(vpn_client_pppd_start_policy_prepare_route_lease(
		PROCESS_PRESENCE_UNKNOWN, fixture_route_lease_replay,
		&fixture, &already_running) == EIO);
	assert(already_running == 0);
	assert(fixture.replay_calls == 0U);
	assert(errno == EIO);

	/* A failed exact-route deletion blocks a new session. */
	fixture.replay_status = EBUSY;
	already_running = -1;
	errno = 0;
	assert(vpn_client_pppd_start_policy_prepare_route_lease(
		PROCESS_PRESENCE_ABSENT, fixture_route_lease_replay,
		&fixture, &already_running) == EBUSY);
	assert(already_running == 0);
	assert(fixture.replay_calls == 1U);
	assert(errno == EBUSY);

	/* Invalid process states also fail closed without invoking cleanup. */
	fixture.replay_calls = 0;
	assert(vpn_client_pppd_start_policy_prepare_route_lease(
		(enum process_presence)99, fixture_route_lease_replay,
		&fixture, &already_running) == EIO);
	assert(fixture.replay_calls == 0U);
}

static void
test_openvpn_running_identity_never_requests_a_second_launch(void)
{
	enum process_presence_start_action action;

	action = process_presence_start_action_for_state(
		PROCESS_PRESENCE_RUNNING);
	assert(action == PROCESS_PRESENCE_START_NOTIFY);
	assert(process_presence_start_status_for_action(
		action, EIO, EACCES) == 0);
}

#define PPPD_ROLLBACK_GRACE_TEST_STATES 5U
#define PPPD_ROLLBACK_GRACE_TEST_ATTEMPTS 3U

struct pppd_rollback_grace_fixture {
	enum process_presence states[PPPD_ROLLBACK_GRACE_TEST_STATES];
	int scan_errors[PPPD_ROLLBACK_GRACE_TEST_STATES];
	unsigned int scan_calls;
	unsigned int stop_calls;
	unsigned int wait_calls;
	unsigned int wait_seconds[PPPD_ROLLBACK_GRACE_TEST_ATTEMPTS];
	int wait_result;
	int wait_errno;
};

static int
fixture_pppd_rollback_grace_stop(void *opaque)
{
	struct pppd_rollback_grace_fixture *fixture =
		(struct pppd_rollback_grace_fixture *)opaque;

	fixture->stop_calls++;
	return 0;
}

static enum process_presence
fixture_pppd_rollback_grace_scan(void *opaque, int *scan_error)
{
	struct pppd_rollback_grace_fixture *fixture =
		(struct pppd_rollback_grace_fixture *)opaque;
	unsigned int index = fixture->scan_calls++;
	enum process_presence state;

	if (index >= PPPD_ROLLBACK_GRACE_TEST_STATES) {
		if (scan_error)
			*scan_error = EOVERFLOW;
		errno = EOVERFLOW;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	state = fixture->states[index];
	if (scan_error)
		*scan_error = fixture->scan_errors[index];
	if (state == PROCESS_PRESENCE_UNKNOWN &&
	    fixture->scan_errors[index] > 0)
		errno = fixture->scan_errors[index];
	return state;
}

static int
fixture_pppd_rollback_grace_wait(void *opaque, unsigned int seconds)
{
	struct pppd_rollback_grace_fixture *fixture =
		(struct pppd_rollback_grace_fixture *)opaque;
	unsigned int index = fixture->wait_calls++;

	if (index < PPPD_ROLLBACK_GRACE_TEST_ATTEMPTS)
		fixture->wait_seconds[index] = seconds;
	if (fixture->wait_result != 0) {
		if (fixture->wait_errno > 0)
			errno = fixture->wait_errno;
		return fixture->wait_result;
	}
	return 0;
}

static void
test_pppd_rollback_grace_stops_a_child_that_appears_after_initial_absence(void)
{
	struct pppd_rollback_grace_fixture fixture;
	int stop_status = -1, scan_error = -1;
	unsigned int i;
	enum process_presence final_state = PROCESS_PRESENCE_UNKNOWN;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_ABSENT;
	fixture.states[1] = PROCESS_PRESENCE_RUNNING;
	fixture.states[2] = PROCESS_PRESENCE_ABSENT;
	fixture.states[3] = PROCESS_PRESENCE_ABSENT;
	fixture.states[4] = PROCESS_PRESENCE_ABSENT;
	errno = 0;
	assert(detached_daemon_start_rollback_with_grace_ops(
		-1, ETIMEDOUT, fixture_pppd_rollback_grace_stop,
		fixture_pppd_rollback_grace_scan,
		fixture_pppd_rollback_grace_wait, &fixture, 1U,
		PPPD_ROLLBACK_GRACE_TEST_ATTEMPTS, &stop_status, &final_state,
		&scan_error) == -1);
	assert(fixture.stop_calls == 2U);
	assert(fixture.scan_calls == PPPD_ROLLBACK_GRACE_TEST_STATES);
	assert(fixture.wait_calls == PPPD_ROLLBACK_GRACE_TEST_ATTEMPTS);
	for (i = 0; i < PPPD_ROLLBACK_GRACE_TEST_ATTEMPTS; i++)
		assert(fixture.wait_seconds[i] == 1U);
	assert(stop_status == 0);
	assert(final_state == PROCESS_PRESENCE_ABSENT);
	assert(scan_error == 0);
	assert(errno == ETIMEDOUT);
}

static void
test_pppd_rollback_grace_unknown_and_wait_errors_fail_closed(void)
{
	struct pppd_rollback_grace_fixture fixture;
	int stop_status = -1, scan_error = -1;
	enum process_presence final_state = PROCESS_PRESENCE_ABSENT;

	/* A later ABSENT sample cannot erase an UNKNOWN grace-window sample. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_ABSENT;
	fixture.states[1] = PROCESS_PRESENCE_UNKNOWN;
	fixture.scan_errors[1] = EACCES;
	fixture.states[2] = PROCESS_PRESENCE_ABSENT;
	fixture.states[3] = PROCESS_PRESENCE_ABSENT;
	fixture.states[4] = PROCESS_PRESENCE_ABSENT;
	errno = 0;
	assert(detached_daemon_start_rollback_with_grace_ops(
		-1, ETIMEDOUT, fixture_pppd_rollback_grace_stop,
		fixture_pppd_rollback_grace_scan,
		fixture_pppd_rollback_grace_wait, &fixture, 1U,
		PPPD_ROLLBACK_GRACE_TEST_ATTEMPTS, &stop_status, &final_state,
		&scan_error) == -1);
	assert(final_state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EACCES);
	assert(fixture.stop_calls == 1U);
	assert(fixture.wait_calls == PPPD_ROLLBACK_GRACE_TEST_ATTEMPTS);
	assert(errno == ETIMEDOUT);

	/* An interrupted grace wait also prevents a false ABSENT result. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_ABSENT;
	fixture.wait_result = -1;
	fixture.wait_errno = EINTR;
	stop_status = -1;
	scan_error = -1;
	final_state = PROCESS_PRESENCE_ABSENT;
	errno = 0;
	assert(detached_daemon_start_rollback_with_grace_ops(
		-1, ETIMEDOUT, fixture_pppd_rollback_grace_stop,
		fixture_pppd_rollback_grace_scan,
		fixture_pppd_rollback_grace_wait, &fixture, 1U,
		PPPD_ROLLBACK_GRACE_TEST_ATTEMPTS, &stop_status, &final_state,
		&scan_error) == -1);
	assert(final_state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EINTR);
	assert(fixture.stop_calls == 1U);
	assert(fixture.wait_calls == 1U);
	assert(fixture.scan_calls == 1U);
	assert(errno == ETIMEDOUT);
}


int
main(void)
{
	test_transient_eagain_inventory_race_retries_until_running();
	test_transient_eagain_inventory_race_exhausts_bounded_budget();
	test_delayed_identity_appearance_is_accepted();
	test_missing_identity_times_out();
	test_unknown_identity_fails_closed_with_errno();
	test_wait_error_and_invalid_arguments_fail_closed();
	test_invalid_process_state_is_not_treated_as_running();
	test_start_failure_rolls_back_once_and_preserves_original_status();
	test_pppd_rollback_grace_stops_a_child_that_appears_after_initial_absence();
	test_pppd_rollback_grace_unknown_and_wait_errors_fail_closed();
	test_rollback_fence_failure_never_stops_pppd();
	test_rollback_stops_only_after_successful_fence();
	test_running_identity_does_not_trigger_rollback();
	test_openvpn_running_identity_never_requests_a_second_launch();
	test_route_lease_preflight_only_replays_for_absent_session();
	test_route_lease_preflight_combines_all_ppp_owners();
	test_cross_protocol_preflight_preserves_running_openvpn_owner();
	test_invalid_rollback_arguments_fail_without_invoking_cleanup();
	puts("VPN client detached pppd identity/readiness rollback regression: PASS");
	return 0;
}
