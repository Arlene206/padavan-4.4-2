#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "pppoe_relay_policy.h"


struct fake_rollback_state {
	enum process_presence states[2];
	int errors[2];
	unsigned int scans;
	unsigned int stop_calls;
	int stop_status;
	int stop_errno;
};

static enum process_presence
fake_rollback_scan(void *opaque, int *scan_error)
{
	struct fake_rollback_state *state =
		(struct fake_rollback_state *)opaque;
	unsigned int index = state->scans < 2U ? state->scans : 1U;

	state->scans++;
	if (scan_error)
		*scan_error = state->errors[index];
	return state->states[index];
}

static int
fake_rollback_stop(void *opaque)
{
	struct fake_rollback_state *state =
		(struct fake_rollback_state *)opaque;

	state->stop_calls++;
	errno = state->stop_errno;
	return state->stop_status;
}

static void
test_enable_setting_preserves_match_default_and_reports_backend_errors(void)
{
	int enabled = 77;

	/* Missing, disabled and non-exact values match legacy nvram_match(). */
	assert(pppoe_relay_enabled_setting_status(0, 0, NULL, &enabled) == 0);
	assert(enabled == 0);
	assert(pppoe_relay_enabled_setting_status(1, 0, "0", &enabled) == 0);
	assert(enabled == 0);
	assert(pppoe_relay_enabled_setting_status(1, 0, "1", &enabled) == 0);
	assert(enabled == 1);
	assert(pppoe_relay_enabled_setting_status(1, 0, "01", &enabled) == 0);
	assert(enabled == 0);
	assert(pppoe_relay_enabled_setting_status(1, 0, "1 ", &enabled) == 0);
	assert(enabled == 0);

	/* Never turn an ioctl/close failure into the legacy disabled default. */
	assert(pppoe_relay_enabled_setting_status(-1, EACCES, NULL, &enabled) == EACCES);
	assert(enabled == 0);
	assert(pppoe_relay_enabled_setting_status(-1, 0, NULL, &enabled) == EIO);
	assert(pppoe_relay_enabled_setting_status(2, 0, "1", &enabled) == EIO);
	assert(pppoe_relay_enabled_setting_status(1, 0, NULL, &enabled) == EIO);
	assert(pppoe_relay_enabled_setting_status(0, 0, NULL, NULL) == EINVAL);
}


static void
test_interface_snapshot_preserves_backend_errors_and_validates_names(void)
{
	char interface_name[16] = "stale";

	assert(pppoe_relay_interface_snapshot_status(EACCES, "eth0", interface_name, sizeof(interface_name)) == EACCES);
	assert(interface_name[0] == '\0');
	assert(pppoe_relay_interface_snapshot_status(-1, "eth0", interface_name, sizeof(interface_name)) == EIO);
	assert(interface_name[0] == '\0');
	assert(pppoe_relay_interface_snapshot_status(0, "eth0", interface_name, sizeof(interface_name)) == 0);
	assert(strcmp(interface_name, "eth0") == 0);
	assert(pppoe_relay_interface_snapshot_status(0, "", interface_name, sizeof(interface_name)) == EINVAL);
	assert(interface_name[0] == '\0');
	assert(pppoe_relay_interface_snapshot_status(0, "eth0/../x", interface_name, sizeof(interface_name)) == EINVAL);
	assert(interface_name[0] == '\0');
	assert(pppoe_relay_interface_snapshot_status(0, "abcdefghijklmnop", interface_name, sizeof(interface_name)) == ENAMETOOLONG);
	assert(interface_name[0] == '\0');
	assert(pppoe_relay_interface_snapshot_status(0, NULL, interface_name, sizeof(interface_name)) == EINVAL);
	assert(interface_name[0] == '\0');
}


static void
test_failed_launch_with_no_surviving_relay_skips_stop(void)
{
	struct fake_rollback_state state = {
		{ PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT },
		{ 0, 0 }, 0U, 0U, 0, 0
	};
	int rollback_status, scan_error;
	enum process_presence final_presence;

	errno = 0;
	assert(pppoe_relay_failed_start_rollback_with_ops(
		ENOEXEC, ENOEXEC, fake_rollback_scan, fake_rollback_stop, &state,
		&rollback_status, &final_presence, &scan_error) == ENOEXEC);
	assert(state.scans == 1U && state.stop_calls == 0U);
	assert(rollback_status == 0);
	assert(final_presence == PROCESS_PRESENCE_ABSENT);
	assert(scan_error == 0);
	assert(errno == ENOEXEC);
}

static void
test_failed_launch_stops_only_after_running_scan_and_verifies_absence(void)
{
	struct fake_rollback_state state = {
		{ PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_ABSENT },
		{ 0, 0 }, 0U, 0U, EBUSY, EBUSY
	};
	int rollback_status, scan_error;
	enum process_presence final_presence;

	errno = 0;
	assert(pppoe_relay_failed_start_rollback_with_ops(
		ENOENT, ENOENT, fake_rollback_scan, fake_rollback_stop, &state,
		&rollback_status, &final_presence, &scan_error) == ENOENT);
	assert(state.scans == 2U && state.stop_calls == 1U);
	assert(rollback_status == 0);
	assert(final_presence == PROCESS_PRESENCE_ABSENT);
	assert(errno == ENOENT);
}

static void
test_unknown_pre_stop_scan_never_kills(void)
{
	struct fake_rollback_state state = {
		{ PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_ABSENT },
		{ EACCES, 0 }, 0U, 0U, 0, 0
	};
	int rollback_status, scan_error;
	enum process_presence final_presence;

	assert(pppoe_relay_failed_start_rollback_with_ops(
		ETIMEDOUT, ETIMEDOUT, fake_rollback_scan, fake_rollback_stop, &state,
		&rollback_status, &final_presence, &scan_error) == ETIMEDOUT);
	assert(state.scans == 1U && state.stop_calls == 0U);
	assert(rollback_status == EACCES);
	assert(final_presence == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EACCES);
}

static void
test_running_relay_after_stop_is_reported_incomplete(void)
{
	struct fake_rollback_state state = {
		{ PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING },
		{ 0, 0 }, 0U, 0U, EBUSY, EBUSY
	};
	int rollback_status, scan_error;
	enum process_presence final_presence;

	assert(pppoe_relay_failed_start_rollback_with_ops(
		ETIMEDOUT, ETIMEDOUT, fake_rollback_scan, fake_rollback_stop, &state,
		&rollback_status, &final_presence, &scan_error) == ETIMEDOUT);
	assert(state.scans == 2U && state.stop_calls == 1U);
	assert(rollback_status == EBUSY);
	assert(final_presence == PROCESS_PRESENCE_RUNNING);
}

static void
test_unknown_post_stop_scan_is_not_success(void)
{
	struct fake_rollback_state state = {
		{ PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_UNKNOWN },
		{ 0, EIO }, 0U, 0U, 0, 0
	};
	int rollback_status, scan_error;
	enum process_presence final_presence;

	assert(pppoe_relay_failed_start_rollback_with_ops(
		ETIMEDOUT, ETIMEDOUT, fake_rollback_scan, fake_rollback_stop, &state,
		&rollback_status, &final_presence, &scan_error) == ETIMEDOUT);
	assert(state.scans == 2U && state.stop_calls == 1U);
	assert(rollback_status == EIO);
	assert(final_presence == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EIO);
}

static void
test_invalid_rollback_inputs_fail_closed(void)
{
	struct fake_rollback_state state = {
		{ PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT },
		{ 0, 0 }, 0U, 0U, 0, 0
	};
	int rollback_status, scan_error;
	enum process_presence final_presence;

	errno = 0;
	assert(pppoe_relay_failed_start_rollback_with_ops(
		ENOEXEC, ENOEXEC, NULL, fake_rollback_stop, &state,
		&rollback_status, &final_presence, &scan_error) == EINVAL);
	assert(errno == EINVAL);
	assert(state.scans == 0U && state.stop_calls == 0U);
}


int main(void)
{
	assert(pppoe_relay_should_start(PROCESS_PRESENCE_ABSENT));
	assert(!pppoe_relay_should_start(PROCESS_PRESENCE_RUNNING));
	assert(!pppoe_relay_should_start(PROCESS_PRESENCE_UNKNOWN));
	assert(!pppoe_relay_should_start((enum process_presence)9));

	assert(pppoe_relay_start_status(0, PROCESS_PRESENCE_RUNNING) == 0);
	assert(pppoe_relay_start_status(0, PROCESS_PRESENCE_ABSENT) == ESRCH);
	assert(pppoe_relay_start_status(0, PROCESS_PRESENCE_UNKNOWN) == EIO);
	assert(pppoe_relay_start_status(0, (enum process_presence)9) == EIO);
	assert(pppoe_relay_start_status(ENOENT, PROCESS_PRESENCE_RUNNING) == ENOENT);
	assert(pppoe_relay_start_status(ETIMEDOUT, PROCESS_PRESENCE_ABSENT) == ETIMEDOUT);

	test_enable_setting_preserves_match_default_and_reports_backend_errors();
	test_interface_snapshot_preserves_backend_errors_and_validates_names();
	test_failed_launch_with_no_surviving_relay_skips_stop();
	test_failed_launch_stops_only_after_running_scan_and_verifies_absence();
	test_unknown_pre_stop_scan_never_kills();
	test_running_relay_after_stop_is_reported_incomplete();
	test_unknown_post_stop_scan_is_not_success();
	test_invalid_rollback_inputs_fail_closed();

	puts("PPPoE relay tri-state startup/readiness rollback policy: PASS");
	return 0;
}
