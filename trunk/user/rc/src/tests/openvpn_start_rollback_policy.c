#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "openvpn_start_rollback_policy.h"
#include "service_start_status.h"
#include <string.h>

struct fake_inventory {
	enum process_presence states[2];
	int errors[2];
	int scans;
	int waits;
	int wait_status;
	int wait_errno;
};

static enum process_presence
fake_scan(void *context, int *scan_error)
{
	struct fake_inventory *fake = (struct fake_inventory *)context;
	int index = fake->scans++;

	if (index > 1) {
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (scan_error)
		*scan_error = fake->errors[index];
	return fake->states[index];
}

static int
fake_wait(void *context, unsigned int seconds)
{
	struct fake_inventory *fake = (struct fake_inventory *)context;

	fake->waits++;
	if (seconds != OPENVPN_START_ROLLBACK_CONFIRM_WAIT_SECONDS) {
		errno = EINVAL;
		return -1;
	}
	if (fake->wait_status != 0) {
		errno = fake->wait_errno;
		return fake->wait_status;
	}
	return 0;
}

#define OPENVPN_GRACE_TEST_STATES 5U
#define OPENVPN_GRACE_TEST_ATTEMPTS 3U

struct openvpn_grace_fixture {
	enum process_presence states[OPENVPN_GRACE_TEST_STATES];
	int scan_errors[OPENVPN_GRACE_TEST_STATES];
	unsigned int scan_calls;
	unsigned int stop_calls;
	unsigned int wait_calls;
	unsigned int wait_seconds[OPENVPN_GRACE_TEST_ATTEMPTS];
	int wait_status;
	int wait_errno;
};

static int
openvpn_grace_fake_stop(void *opaque)
{
	struct openvpn_grace_fixture *fixture =
		(struct openvpn_grace_fixture *)opaque;

	fixture->stop_calls++;
	return 0;
}

static enum process_presence
openvpn_grace_fake_scan(void *opaque, int *scan_error)
{
	struct openvpn_grace_fixture *fixture =
		(struct openvpn_grace_fixture *)opaque;
	unsigned int index = fixture->scan_calls++;
	enum process_presence state;

	if (index >= OPENVPN_GRACE_TEST_STATES) {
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
openvpn_grace_fake_wait(void *opaque, unsigned int seconds)
{
	struct openvpn_grace_fixture *fixture =
		(struct openvpn_grace_fixture *)opaque;
	unsigned int index = fixture->wait_calls++;

	if (index < OPENVPN_GRACE_TEST_ATTEMPTS)
		fixture->wait_seconds[index] = seconds;
	if (seconds != OPENVPN_START_ROLLBACK_GRACE_WAIT_SECONDS) {
		errno = EINVAL;
		return -1;
	}
	if (fixture->wait_status != 0) {
		errno = fixture->wait_errno;
		return fixture->wait_status;
	}
	return 0;
}

static void
test_started_daemon_rollback_stops_late_child(void)
{
	struct openvpn_grace_fixture fixture;
	enum process_presence state;
	int stop_status = -1, scan_error = -1;
	unsigned int i;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_ABSENT;
	fixture.states[1] = PROCESS_PRESENCE_RUNNING;
	fixture.states[2] = PROCESS_PRESENCE_ABSENT;
	fixture.states[3] = PROCESS_PRESENCE_ABSENT;
	fixture.states[4] = PROCESS_PRESENCE_ABSENT;
	errno = 0;
	state = openvpn_start_rollback_reconcile_with_ops(
		1, -1, ETIMEDOUT, openvpn_grace_fake_stop,
		openvpn_grace_fake_scan, openvpn_grace_fake_wait,
		&fixture, &stop_status, &scan_error);
	assert(state == PROCESS_PRESENCE_ABSENT);
	assert(fixture.stop_calls == 2U);
	assert(fixture.scan_calls == OPENVPN_GRACE_TEST_STATES);
	assert(fixture.wait_calls == OPENVPN_START_ROLLBACK_GRACE_ATTEMPTS);
	for (i = 0; i < OPENVPN_START_ROLLBACK_GRACE_ATTEMPTS; i++)
		assert(fixture.wait_seconds[i] == 1U);
	assert(stop_status == 0);
	assert(scan_error == 0);
	assert(errno == ETIMEDOUT);
}

static void
test_unstarted_daemon_rollback_never_stops_process(void)
{
	struct openvpn_grace_fixture fixture;
	enum process_presence state;
	int stop_status = -1, scan_error = -1;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_ABSENT;
	fixture.states[1] = PROCESS_PRESENCE_ABSENT;
	errno = 0;
	state = openvpn_start_rollback_reconcile_with_ops(
		0, -1, ETIMEDOUT, openvpn_grace_fake_stop,
		openvpn_grace_fake_scan, openvpn_grace_fake_wait,
		&fixture, &stop_status, &scan_error);
	assert(state == PROCESS_PRESENCE_ABSENT);
	assert(fixture.stop_calls == 0U);
	assert(fixture.scan_calls == 2U);
	assert(fixture.wait_calls == 1U);
	assert(stop_status == 0);
	assert(scan_error == 0);
}

static void
test_openvpn_rollback_unknown_and_wait_errors_fail_closed(void)
{
	struct openvpn_grace_fixture fixture;
	enum process_presence state;
	int stop_status = -1, scan_error = -1;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_ABSENT;
	fixture.states[1] = PROCESS_PRESENCE_UNKNOWN;
	fixture.scan_errors[1] = EACCES;
	fixture.states[2] = PROCESS_PRESENCE_ABSENT;
	fixture.states[3] = PROCESS_PRESENCE_ABSENT;
	fixture.states[4] = PROCESS_PRESENCE_ABSENT;
	errno = 0;
	state = openvpn_start_rollback_reconcile_with_ops(
		1, -1, ETIMEDOUT, openvpn_grace_fake_stop,
		openvpn_grace_fake_scan, openvpn_grace_fake_wait,
		&fixture, &stop_status, &scan_error);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EACCES);
	assert(fixture.stop_calls == 1U);
	assert(fixture.wait_calls == OPENVPN_START_ROLLBACK_GRACE_ATTEMPTS);
	assert(errno == ETIMEDOUT);

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_ABSENT;
	fixture.wait_status = -1;
	fixture.wait_errno = EINTR;
	stop_status = -1;
	scan_error = -1;
	errno = 0;
	state = openvpn_start_rollback_reconcile_with_ops(
		1, -1, ETIMEDOUT, openvpn_grace_fake_stop,
		openvpn_grace_fake_scan, openvpn_grace_fake_wait,
		&fixture, &stop_status, &scan_error);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EINTR);
	assert(fixture.stop_calls == 1U);
	assert(fixture.wait_calls == 1U);
	assert(fixture.scan_calls == 1U);
	assert(errno == ETIMEDOUT);
}

static void
test_two_absent_scans_are_required(void)
{
	struct fake_inventory fake = {
		{PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT},
		{0, 0}, 0, 0, 0, 0
	};
	int scan_error = -1;

	assert(openvpn_start_rollback_confirm_absent_with_ops(
		fake_scan, fake_wait, &fake, &scan_error) ==
		PROCESS_PRESENCE_ABSENT);
	assert(fake.scans == 2);
	assert(fake.waits == 1);
	assert(scan_error == 0);
}

static void
test_running_process_preserves_resources(void)
{
	struct fake_inventory fake = {
		{PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_ABSENT},
		{0, 0}, 0, 0, 0, 0
	};

	assert(openvpn_start_rollback_confirm_absent_with_ops(
		fake_scan, fake_wait, &fake, NULL) ==
		PROCESS_PRESENCE_RUNNING);
	assert(fake.scans == 1);
	assert(fake.waits == 0);
}

static void
test_second_running_scan_revokes_absence_confirmation(void)
{
	struct fake_inventory fake = {
		{PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_RUNNING},
		{0, 0}, 0, 0, 0, 0
	};

	assert(openvpn_start_rollback_confirm_absent_with_ops(
		fake_scan, fake_wait, &fake, NULL) ==
		PROCESS_PRESENCE_RUNNING);
	assert(fake.scans == 2);
	assert(fake.waits == 1);
}

static void
test_unknown_inventory_propagates_error(void)
{
	struct fake_inventory fake = {
		{PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_ABSENT},
		{EACCES, 0}, 0, 0, 0, 0
	};
	int scan_error = 0;

	assert(openvpn_start_rollback_confirm_absent_with_ops(
		fake_scan, fake_wait, &fake, &scan_error) ==
		PROCESS_PRESENCE_UNKNOWN);
	assert(fake.scans == 1);
	assert(fake.waits == 0);
	assert(scan_error == EACCES);
	assert(errno == EACCES);
}

static void
test_invalid_inventory_state_fails_closed(void)
{
	struct fake_inventory fake = {
		{(enum process_presence)99, PROCESS_PRESENCE_ABSENT},
		{0, 0}, 0, 0, 0, 0
	};
	int scan_error = 0;

	assert(openvpn_start_rollback_confirm_absent_with_ops(
		fake_scan, fake_wait, &fake, &scan_error) ==
		PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EIO);
	assert(errno == EIO);
}

static void
test_interrupted_wait_fails_closed(void)
{
	struct fake_inventory fake = {
		{PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT},
		{0, 0}, 0, 0, -1, EINTR
	};
	int scan_error = 0;

	assert(openvpn_start_rollback_confirm_absent_with_ops(
		fake_scan, fake_wait, &fake, &scan_error) ==
		PROCESS_PRESENCE_UNKNOWN);
	assert(fake.scans == 1);
	assert(fake.waits == 1);
	assert(scan_error == EINTR);
	assert(errno == EINTR);
}

static void
test_missing_operations_fail_closed(void)
{
	struct fake_inventory fake = {
		{PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT},
		{0, 0}, 0, 0, 0, 0
	};
	int scan_error = 0;

	assert(openvpn_start_rollback_confirm_absent_with_ops(
		NULL, fake_wait, &fake, &scan_error) ==
		PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EINVAL);
	assert(errno == EINVAL);
}

static void
test_existing_role_preflight_never_restarts_or_stops_it(void)
{
	assert(openvpn_start_role_preflight_status(PROCESS_PRESENCE_ABSENT, 0) == 0);
	assert(openvpn_start_role_preflight_status(PROCESS_PRESENCE_RUNNING, 0) == 1);
	errno = 0;
	assert(openvpn_start_role_preflight_status(PROCESS_PRESENCE_UNKNOWN, EACCES) == -1);
	assert(errno == EACCES);
	errno = 0;
	assert(openvpn_start_role_preflight_status((enum process_presence)99, 0) == -1);
	assert(errno == EIO);
}

static void
test_cleanup_requires_absence_and_ownership(void)
{
	assert(openvpn_start_rollback_cleanup_owned(
		PROCESS_PRESENCE_ABSENT, 1));
	assert(!openvpn_start_rollback_cleanup_owned(
		PROCESS_PRESENCE_ABSENT, 0));
	assert(!openvpn_start_rollback_cleanup_owned(
		PROCESS_PRESENCE_RUNNING, 1));
	assert(!openvpn_start_rollback_cleanup_owned(
		PROCESS_PRESENCE_UNKNOWN, 1));
	assert(!openvpn_start_rollback_cleanup_owned(
		(enum process_presence)99, 1));
}

static void
test_existing_tap_state_restore_requires_absence_and_detached_bridge(void)
{
	/* A pre-existing device can be restored when no new membership exists. */
	assert(openvpn_start_rollback_restore_existing_tap_state(
		PROCESS_PRESENCE_ABSENT, 0, 1, 0, 0));
	/* A bridge membership created by this attempt must be removed first. */
	assert(openvpn_start_rollback_restore_existing_tap_state(
		PROCESS_PRESENCE_ABSENT, 0, 1, 1, 0));
	assert(!openvpn_start_rollback_restore_existing_tap_state(
		PROCESS_PRESENCE_ABSENT, 0, 1, 1, EBUSY));
	assert(!openvpn_start_rollback_restore_existing_tap_state(
		PROCESS_PRESENCE_ABSENT, 0, 1, 1, -1));
	/* Never restore state while the daemon may still be running. */
	assert(!openvpn_start_rollback_restore_existing_tap_state(
		PROCESS_PRESENCE_RUNNING, 0, 1, 0, 0));
	assert(!openvpn_start_rollback_restore_existing_tap_state(
		PROCESS_PRESENCE_UNKNOWN, 0, 1, 0, 0));
	assert(!openvpn_start_rollback_restore_existing_tap_state(
		PROCESS_PRESENCE_ABSENT, 1, 1, 0, 0));
	assert(!openvpn_start_rollback_restore_existing_tap_state(
		PROCESS_PRESENCE_ABSENT, 0, 0, 0, 0));
}

static void
test_bridge_membership_cleanup_requires_ownership_and_absence(void)
{
	assert(openvpn_start_rollback_cleanup_bridge_membership(
		PROCESS_PRESENCE_ABSENT, 1, 0));
	assert(!openvpn_start_rollback_cleanup_bridge_membership(
		PROCESS_PRESENCE_ABSENT, 0, 0));
	assert(!openvpn_start_rollback_cleanup_bridge_membership(
		PROCESS_PRESENCE_ABSENT, 1, 1));
	assert(!openvpn_start_rollback_cleanup_bridge_membership(
		PROCESS_PRESENCE_RUNNING, 1, 0));
	assert(!openvpn_start_rollback_cleanup_bridge_membership(
		PROCESS_PRESENCE_UNKNOWN, 1, 0));
	assert(!openvpn_start_rollback_cleanup_bridge_membership(
		(enum process_presence)99, 1, 0));
}

static void
test_eval_launcher_wait_status_is_not_errno(void)
{
	assert(rc_service_eval_failure_errno(0, EBUSY) == 0);
	assert(rc_service_eval_failure_errno(1, 0) == EIO);
	assert(rc_service_eval_failure_errno(17, 0) == EIO);
	assert(rc_service_eval_failure_errno(127, 0) == EIO);
	assert(rc_service_eval_failure_errno(255, 0) == EIO);
	assert(rc_service_eval_failure_errno(-1, ENOENT) == ENOENT);
}

static void
test_openvpn_command_wait_status_uses_errno_domain(void)
{
	errno = EBUSY;
	assert(openvpn_command_wait_status(0, 0) == 0);

	errno = EBUSY;
	assert(openvpn_command_wait_status(256, 0) == EIO);
	assert(errno == EIO);

	errno = EBUSY;
	assert(openvpn_command_wait_status(-1, ENOENT) == ENOENT);
	assert(errno == ENOENT);

	errno = EBUSY;
	assert(openvpn_command_wait_status(-1, 0) == EIO);
	assert(errno == EIO);
}

int
main(void)
{
	test_started_daemon_rollback_stops_late_child();
	test_unstarted_daemon_rollback_never_stops_process();
	test_openvpn_rollback_unknown_and_wait_errors_fail_closed();
	test_two_absent_scans_are_required();
	test_running_process_preserves_resources();
	test_second_running_scan_revokes_absence_confirmation();
	test_unknown_inventory_propagates_error();
	test_invalid_inventory_state_fails_closed();
	test_interrupted_wait_fails_closed();
	test_missing_operations_fail_closed();
	test_existing_role_preflight_never_restarts_or_stops_it();
	test_cleanup_requires_absence_and_ownership();
	test_existing_tap_state_restore_requires_absence_and_detached_bridge();
	test_bridge_membership_cleanup_requires_ownership_and_absence();
	test_eval_launcher_wait_status_is_not_errno();
	test_openvpn_command_wait_status_uses_errno_domain();
	puts("OpenVPN startup rollback inventory and ownership regression: PASS");
	return 0;
}
