#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "service_start_status.h"
#include "xl2tpd_start_policy.h"
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); return 1; } } while (0)

static unsigned int wait_sleep_results[] = { 2U, 1U, 0U };
static unsigned int wait_sleep_arguments[3];
static unsigned int wait_sleep_calls;

static unsigned int
mock_interrupted_sleep(unsigned int seconds)
{
	unsigned int index = wait_sleep_calls++;

	if (index >= 3U)
		return 0U;
	wait_sleep_arguments[index] = seconds;
	return wait_sleep_results[index];
}

static unsigned int wait_unbounded_sleep_calls;

static unsigned int
mock_always_interrupted_sleep(unsigned int seconds)
{
	wait_unbounded_sleep_calls++;
	return seconds;
}

static unsigned int
mock_invalid_sleep(unsigned int seconds)
{
	return seconds + 1U;
}

static int
test_wait_full_delay_resumes_remaining_seconds(void)
{
	wait_sleep_calls = 0;
	wait_sleep_arguments[0] = 0;
	wait_sleep_arguments[1] = 0;
	wait_sleep_arguments[2] = 0;

	CHECK(xl2tpd_start_policy_wait_full_delay(
		3U, mock_interrupted_sleep) == 0);
	CHECK(wait_sleep_calls == 3U);
	CHECK(wait_sleep_arguments[0] == 3U);
	CHECK(wait_sleep_arguments[1] == 2U);
	CHECK(wait_sleep_arguments[2] == 1U);

	CHECK(xl2tpd_start_policy_wait_full_delay(
		0U, mock_interrupted_sleep) == 0);
	CHECK(wait_sleep_calls == 3U);
	return 0;
}

static int
test_wait_full_delay_bounds_repeated_interruptions(void)
{
	wait_unbounded_sleep_calls = 0;
	errno = 0;
	CHECK(xl2tpd_start_policy_wait_full_delay(
		1U, mock_always_interrupted_sleep) == -1);
	CHECK(errno == EINTR);
	CHECK(wait_unbounded_sleep_calls ==
	      XL2TPD_START_MAX_DELAY_INTERRUPTS + 1U);

	errno = 0;
	CHECK(xl2tpd_start_policy_wait_full_delay(1U, NULL) == -1);
	CHECK(errno == EINVAL);

	errno = 0;
	CHECK(xl2tpd_start_policy_wait_full_delay(
		1U, mock_invalid_sleep) == -1);
	CHECK(errno == EIO);
	CHECK(xl2tpd_start_policy_wait_full_delay(0U, NULL) == 0);
	return 0;
}

static int
test_runtime_marker_write_status(void)
{
	CHECK(xl2tpd_start_policy_write_status(0, 0) == 0);
	CHECK(xl2tpd_start_policy_write_status(-1, EACCES) == EACCES);
	CHECK(xl2tpd_start_policy_write_status(-1, 0) == EIO);
	CHECK(xl2tpd_start_policy_write_status(1, 0) == EIO);
	return 0;
}

static int
test_config_flags(void)
{
	struct xl2tpd_config_flags flags;

	CHECK(xl2tpd_start_policy_config_flags(
		0, 3, 3, 0, "1", "1", "1", "1", "1", "",
		&flags) == 0);
	CHECK(flags.use_vpn_server == 1);
	CHECK(flags.use_wan_lac == 1);
	CHECK(flags.use_vpnc == 1);
	CHECK(flags.vpnc_default_route == 2);

	CHECK(xl2tpd_start_policy_config_flags(
		0, 3, 3, 1, "1", "0", "0", "1", "", "1",
		&flags) == 0);
	CHECK(flags.use_vpn_server == 0);
	CHECK(flags.use_wan_lac == 0);
	CHECK(flags.use_vpnc == 0);
	CHECK(flags.vpnc_default_route == 0);

	/* Missing/empty selector keys preserve nvram_match defaults. */
	CHECK(xl2tpd_start_policy_config_flags(
		0, 3, 3, 0, "", "", "", "", "", "",
		&flags) == 0);
	CHECK(flags.use_vpn_server == 0 && flags.use_vpnc == 0);
	CHECK(flags.use_wan_lac == 1); /* non-RPL2TP builds always use WAN LAC */
	CHECK(flags.vpnc_default_route == 0);

	/* The RPL2TP transport selector preserves nvram_invmatch semantics. */
	CHECK(xl2tpd_start_policy_config_flags(
		0, 3, 3, 1, "", "", "", "", "", "0",
		&flags) == 0);
	CHECK(flags.use_wan_lac == 1);
	CHECK(xl2tpd_start_policy_config_flags(
		0, 3, 3, 1, "", "", "", "", "", "1",
		&flags) == 0);
	CHECK(flags.use_wan_lac == 0);

	CHECK(xl2tpd_start_policy_config_flags(
		0, 2, 3, 0, "", "", "", "", "", "",
		&flags) == 0);
	CHECK(flags.use_wan_lac == 0);

	flags.use_vpn_server = 1;
	flags.use_wan_lac = 1;
	flags.use_vpnc = 1;
	flags.vpnc_default_route = 2;
	CHECK(xl2tpd_start_policy_config_flags(
		EIO, 3, 3, 0, "1", "1", "1", "1", "1", "",
		&flags) == EIO);
	CHECK(flags.use_vpn_server == 0 && flags.use_wan_lac == 0 &&
	      flags.use_vpnc == 0 && flags.vpnc_default_route == 0);
	CHECK(xl2tpd_start_policy_config_flags(
		0, 3, 3, 0, "1", "1", "1", "1", "1", "", NULL) == EINVAL);
	return 0;
}

static int
test_vpnc_marker_is_published_only_when_unowned(void)
{
	CHECK(!xl2tpd_start_policy_vpnc_marker_publish_required(0, 0));
	CHECK(xl2tpd_start_policy_vpnc_marker_publish_required(1, 0));
	CHECK(!xl2tpd_start_policy_vpnc_marker_publish_required(1, 1));
	CHECK(!xl2tpd_start_policy_vpnc_marker_publish_required(0, 1));
	return 0;
}

static int
test_vpnc_marker_rolls_back_only_after_failed_start(void)
{
	CHECK(!xl2tpd_start_policy_vpnc_marker_rollback_required(0, -1));
	CHECK(!xl2tpd_start_policy_vpnc_marker_rollback_required(1, 0));
	CHECK(!xl2tpd_start_policy_vpnc_marker_rollback_required(1, 1));
	CHECK(!xl2tpd_start_policy_vpnc_marker_rollback_required(
		1, XL2TPD_START_STATUS_UNKNOWN));
	CHECK(xl2tpd_start_policy_vpnc_marker_rollback_required(1, -1));
	return 0;
}

struct xl2tpd_probe_fixture {
	enum process_presence states[XL2TPD_START_PROBE_ATTEMPTS];
	int scan_errors[XL2TPD_START_PROBE_ATTEMPTS];
	int wait_results[XL2TPD_START_PROBE_ATTEMPTS];
	unsigned int wait_seconds[XL2TPD_START_PROBE_ATTEMPTS];
	unsigned int presence_calls;
	unsigned int wait_calls;
};

static enum process_presence
fixture_xl2tpd_presence(void *opaque, int *scan_error)
{
	struct xl2tpd_probe_fixture *fixture =
		(struct xl2tpd_probe_fixture *)opaque;
	unsigned int index = fixture->presence_calls++;

	if (index >= XL2TPD_START_PROBE_ATTEMPTS)
		return PROCESS_PRESENCE_UNKNOWN;
	if (scan_error)
		*scan_error = fixture->scan_errors[index];
	return fixture->states[index];
}

static int
fixture_xl2tpd_wait(unsigned int seconds, void *opaque)
{
	struct xl2tpd_probe_fixture *fixture =
		(struct xl2tpd_probe_fixture *)opaque;
	unsigned int index = fixture->wait_calls++;

	if (index >= XL2TPD_START_PROBE_ATTEMPTS)
		return EIO;
	fixture->wait_seconds[index] = seconds;
	return fixture->wait_results[index];
}

static int
test_detached_xl2tpd_requires_confirmed_running_child(void)
{
	struct xl2tpd_probe_fixture fixture;
	int failure_status = -1;
	enum process_presence last_presence = PROCESS_PRESENCE_UNKNOWN;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_ABSENT;
	fixture.states[1] = PROCESS_PRESENCE_ABSENT;
	fixture.states[2] = PROCESS_PRESENCE_RUNNING;
	CHECK(xl2tpd_start_policy_wait_for_presence(
		fixture_xl2tpd_presence, fixture_xl2tpd_wait,
		&fixture, &failure_status, &last_presence) == 0);
	CHECK(failure_status == 0);
	CHECK(last_presence == PROCESS_PRESENCE_RUNNING);
	CHECK(fixture.presence_calls == 3U);
	CHECK(fixture.wait_calls == 3U);
	CHECK(fixture.wait_seconds[0] == XL2TPD_START_INITIAL_WAIT_SECONDS);
	CHECK(fixture.wait_seconds[1] == XL2TPD_START_RETRY_WAIT_SECONDS);
	CHECK(fixture.wait_seconds[2] == XL2TPD_START_RETRY_WAIT_SECONDS);
	return 0;
}

static int
test_detached_xl2tpd_absence_times_out(void)
{
	struct xl2tpd_probe_fixture fixture;
	int failure_status = 0;
	enum process_presence last_presence = PROCESS_PRESENCE_UNKNOWN;
	unsigned int i;

	memset(&fixture, 0, sizeof(fixture));
	for (i = 0; i < XL2TPD_START_PROBE_ATTEMPTS; ++i)
		fixture.states[i] = PROCESS_PRESENCE_ABSENT;
	CHECK(xl2tpd_start_policy_wait_for_presence(
		fixture_xl2tpd_presence, fixture_xl2tpd_wait,
		&fixture, &failure_status, &last_presence) == -1);
	CHECK(failure_status == ETIMEDOUT);
	CHECK(last_presence == PROCESS_PRESENCE_ABSENT);
	CHECK(fixture.presence_calls == XL2TPD_START_PROBE_ATTEMPTS);
	CHECK(fixture.wait_calls == XL2TPD_START_PROBE_ATTEMPTS);
	return 0;
}

static int
test_detached_xl2tpd_unknown_and_wait_failures_fail_closed(void)
{
	struct xl2tpd_probe_fixture fixture;
	int failure_status = 0;
	enum process_presence last_presence = PROCESS_PRESENCE_UNKNOWN;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_UNKNOWN;
	fixture.scan_errors[0] = EACCES;
	CHECK(xl2tpd_start_policy_wait_for_presence(
		fixture_xl2tpd_presence, fixture_xl2tpd_wait,
		&fixture, &failure_status, &last_presence) == -1);
	CHECK(failure_status == EACCES);
	CHECK(last_presence == PROCESS_PRESENCE_UNKNOWN);
	CHECK(fixture.presence_calls == 1U);
	CHECK(fixture.wait_calls == 1U);

	memset(&fixture, 0, sizeof(fixture));
	fixture.wait_results[0] = EINTR;
	failure_status = 0;
	CHECK(xl2tpd_start_policy_wait_for_presence(
		fixture_xl2tpd_presence, fixture_xl2tpd_wait,
		&fixture, &failure_status, &last_presence) == -1);
	CHECK(failure_status == EINTR);
	CHECK(last_presence == PROCESS_PRESENCE_UNKNOWN);
	CHECK(fixture.presence_calls == 0U);
	CHECK(fixture.wait_calls == 1U);
	return 0;
}

static int
test_detached_xl2tpd_retry_wait_failure_invalidates_absence(void)
{
	struct xl2tpd_probe_fixture fixture;
	int failure_status = 0;
	enum process_presence last_presence = PROCESS_PRESENCE_UNKNOWN;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_ABSENT;
	fixture.wait_results[1] = EINTR;
	CHECK(xl2tpd_start_policy_wait_for_presence(
		fixture_xl2tpd_presence, fixture_xl2tpd_wait,
		&fixture, &failure_status, &last_presence) == -1);
	CHECK(failure_status == EINTR);
	CHECK(last_presence == PROCESS_PRESENCE_UNKNOWN);
	CHECK(xl2tpd_start_policy_presence_failure_result(last_presence) ==
	      XL2TPD_START_STATUS_UNKNOWN);
	CHECK(fixture.presence_calls == 1U);
	CHECK(fixture.wait_calls == 2U);
	return 0;
}


static int
test_detached_xl2tpd_rejects_invalid_callbacks_and_states(void)
{
	struct xl2tpd_probe_fixture fixture;
	int failure_status = 0;
	enum process_presence last_presence = PROCESS_PRESENCE_UNKNOWN;

	memset(&fixture, 0, sizeof(fixture));
	CHECK(xl2tpd_start_policy_wait_for_presence(
		NULL, fixture_xl2tpd_wait, &fixture, &failure_status, &last_presence) == -1);
	CHECK(failure_status == EINVAL);
	CHECK(xl2tpd_start_policy_wait_for_presence(
		fixture_xl2tpd_presence, NULL, &fixture, &failure_status, &last_presence) == -1);
	CHECK(failure_status == EINVAL);
	CHECK(xl2tpd_start_policy_wait_for_presence(
		fixture_xl2tpd_presence, fixture_xl2tpd_wait,
		&fixture, &failure_status, NULL) == -1);
	CHECK(failure_status == EINVAL);
	fixture.states[0] = (enum process_presence)99;
	CHECK(xl2tpd_start_policy_wait_for_presence(
		fixture_xl2tpd_presence, fixture_xl2tpd_wait,
		&fixture, &failure_status, &last_presence) == -1);
	CHECK(failure_status == EIO);
	CHECK(last_presence == (enum process_presence)99);
	return 0;
}


static int
test_detached_xl2tpd_retries_transient_eagain_until_running(void)
{
	struct xl2tpd_probe_fixture fixture;
	int failure_status = -1;
	enum process_presence last_presence = PROCESS_PRESENCE_UNKNOWN;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_UNKNOWN;
	fixture.scan_errors[0] = EAGAIN;
	fixture.states[1] = PROCESS_PRESENCE_RUNNING;
	CHECK(xl2tpd_start_policy_wait_for_presence(
		fixture_xl2tpd_presence, fixture_xl2tpd_wait,
		&fixture, &failure_status, &last_presence) == 0);
	CHECK(failure_status == 0);
	CHECK(last_presence == PROCESS_PRESENCE_RUNNING);
	CHECK(fixture.presence_calls == 2U);
	CHECK(fixture.wait_calls == 2U);
	CHECK(fixture.wait_seconds[0] == XL2TPD_START_INITIAL_WAIT_SECONDS);
	CHECK(fixture.wait_seconds[1] == XL2TPD_START_RETRY_WAIT_SECONDS);
	return 0;
}

static int
test_detached_xl2tpd_repeated_eagain_times_out_within_budget(void)
{
	struct xl2tpd_probe_fixture fixture;
	int failure_status = 0;
	enum process_presence last_presence = PROCESS_PRESENCE_UNKNOWN;
	unsigned int i;

	memset(&fixture, 0, sizeof(fixture));
	for (i = 0; i < XL2TPD_START_PROBE_ATTEMPTS; ++i) {
		fixture.states[i] = PROCESS_PRESENCE_UNKNOWN;
		fixture.scan_errors[i] = EAGAIN;
	}
	CHECK(xl2tpd_start_policy_wait_for_presence(
		fixture_xl2tpd_presence, fixture_xl2tpd_wait,
		&fixture, &failure_status, &last_presence) == -1);
	CHECK(failure_status == ETIMEDOUT);
	CHECK(last_presence == PROCESS_PRESENCE_UNKNOWN);
	CHECK(errno == ETIMEDOUT);
	CHECK(fixture.presence_calls == XL2TPD_START_PROBE_ATTEMPTS);
	CHECK(fixture.wait_calls == XL2TPD_START_PROBE_ATTEMPTS);
	return 0;
}

static int
test_vpnc_connect_runs_after_fresh_or_shared_daemon_start(void)
{
	CHECK(xl2tpd_start_policy_vpnc_connect_required(0));
	CHECK(xl2tpd_start_policy_vpnc_connect_required(1));
	CHECK(!xl2tpd_start_policy_vpnc_connect_required(-1));
	CHECK(!xl2tpd_start_policy_vpnc_connect_required(
		XL2TPD_START_STATUS_UNKNOWN));
	CHECK(!xl2tpd_start_policy_vpnc_connect_required(2));
	return 0;
}

static int
test_rpl2tp_eval_wait_status_is_not_errno(void)
{
	int failure_errno;

	/* Positive eval() child exits are wait statuses, never errno values. */
	errno = 0;
	failure_errno = rc_service_eval_failure_errno(1, errno);
	CHECK(failure_errno == EIO);
	errno = 0;
	failure_errno = rc_service_eval_failure_errno(17, errno);
	CHECK(failure_errno == EIO);
	errno = 0;
	failure_errno = rc_service_eval_failure_errno(127, errno);
	CHECK(failure_errno == EIO);

	/* A real eval/fork/wait syscall failure retains its captured errno. */
	failure_errno = rc_service_eval_failure_errno(-1, ENOENT);
	CHECK(failure_errno == ENOENT);

	/* Success remains success regardless of an unrelated errno argument. */
	CHECK(rc_service_eval_failure_errno(0, EBUSY) == 0);
	return 0;
}

int
main(void)
{
	CHECK(test_runtime_marker_write_status() == 0);
	CHECK(test_rpl2tp_eval_wait_status_is_not_errno() == 0);
	CHECK(test_wait_full_delay_resumes_remaining_seconds() == 0);
	CHECK(test_wait_full_delay_bounds_repeated_interruptions() == 0);
	CHECK(test_detached_xl2tpd_retries_transient_eagain_until_running() == 0);
	CHECK(test_detached_xl2tpd_repeated_eagain_times_out_within_budget() == 0);
	CHECK(test_detached_xl2tpd_requires_confirmed_running_child() == 0);
	CHECK(test_detached_xl2tpd_absence_times_out() == 0);
	CHECK(test_detached_xl2tpd_unknown_and_wait_failures_fail_closed() == 0);
	CHECK(test_detached_xl2tpd_retry_wait_failure_invalidates_absence() == 0);
	CHECK(test_detached_xl2tpd_rejects_invalid_callbacks_and_states() == 0);
	puts("xl2tpd detached daemon readiness regression: PASS");
	puts("xl2tpd interrupted startup wait resumes remaining seconds: PASS");
	CHECK(test_config_flags() == 0);
	CHECK(test_vpnc_connect_runs_after_fresh_or_shared_daemon_start() == 0);
	CHECK(xl2tpd_start_policy_result(PROCESS_PRESENCE_RUNNING) == 1);
	CHECK(xl2tpd_start_policy_result(PROCESS_PRESENCE_ABSENT) == 0);
	CHECK(xl2tpd_start_policy_result(PROCESS_PRESENCE_UNKNOWN) == -1);
	CHECK(xl2tpd_start_policy_result((enum process_presence)99) == -1);
	CHECK(xl2tpd_start_policy_completion_result(1, 0) == 1);
	CHECK(xl2tpd_start_policy_completion_result(0, 0) == 0);
	CHECK(xl2tpd_start_policy_completion_result(0, 1) == -1);
	CHECK(xl2tpd_start_policy_completion_result(0, 127) == -1);
	CHECK(xl2tpd_start_policy_completion_result(1, 1) == -1);
	CHECK(xl2tpd_start_policy_completion_result(-1, 0) == -1);
	CHECK(xl2tpd_start_policy_completion_result(99, 0) == -1);
	CHECK(xl2tpd_start_policy_wan_launch_result(0) == 0);
	CHECK(xl2tpd_start_policy_wan_launch_result(1) == 0);
	CHECK(xl2tpd_start_policy_wan_launch_result(
		XL2TPD_START_STATUS_UNKNOWN) == XL2TPD_START_STATUS_UNKNOWN);
	CHECK(xl2tpd_start_policy_wan_launch_result(-1) == -1);
	CHECK(xl2tpd_start_policy_wan_launch_result(2) == -1);

	CHECK(!xl2tpd_start_policy_wan_marker_rollback_required(0, -1));
	CHECK(!xl2tpd_start_policy_wan_marker_rollback_required(0, 0));
	CHECK(!xl2tpd_start_policy_wan_marker_rollback_required(1, 0));
	CHECK(xl2tpd_start_policy_wan_marker_rollback_required(1, -1));
	CHECK(xl2tpd_start_policy_wan_marker_rollback_required(1, 1));
	CHECK(!xl2tpd_start_policy_wan_marker_rollback_required(
		1, XL2TPD_START_STATUS_UNKNOWN));
	CHECK(test_vpnc_marker_is_published_only_when_unowned() == 0);
	CHECK(test_vpnc_marker_rolls_back_only_after_failed_start() == 0);
	CHECK(!xl2tpd_start_policy_rpl2tp_failure_requires_cleanup(0));
	CHECK(xl2tpd_start_policy_rpl2tp_failure_requires_cleanup(-1));
	CHECK(xl2tpd_start_policy_rpl2tp_failure_requires_cleanup(1));
	CHECK(xl2tpd_start_policy_rpl2tp_failure_status(0, 0) == 0);
	CHECK(xl2tpd_start_policy_rpl2tp_failure_status(7, 0) == 7);
	CHECK(xl2tpd_start_policy_rpl2tp_failure_status(7, EBUSY) == 7);
	CHECK(xl2tpd_start_policy_rpl2tp_failure_status(0, EBUSY) == EBUSY);
	CHECK(xl2tpd_start_policy_presence_failure_result(
		PROCESS_PRESENCE_ABSENT) == -1);
	CHECK(xl2tpd_start_policy_presence_failure_result(
		PROCESS_PRESENCE_RUNNING) == XL2TPD_START_STATUS_UNKNOWN);
	CHECK(xl2tpd_start_policy_presence_failure_result(
		PROCESS_PRESENCE_UNKNOWN) == XL2TPD_START_STATUS_UNKNOWN);
	CHECK(xl2tpd_start_policy_presence_failure_result(
		(enum process_presence)99) == XL2TPD_START_STATUS_UNKNOWN);
	puts("xl2tpd process-presence and launch-result policy: PASS");
	return 0;
}
