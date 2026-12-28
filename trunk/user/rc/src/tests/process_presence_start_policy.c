#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "process_presence_start_policy.h"

static void
test_watchdog_recovery_requires_consecutive_confirmed_absence(void)
{
	int streak;

	streak = process_presence_absence_streak_update(
		0, PROCESS_PRESENCE_ABSENT);
	assert(streak == 1);
	streak = process_presence_absence_streak_update(
		streak, PROCESS_PRESENCE_UNKNOWN);
	assert(streak == 0);
	streak = process_presence_absence_streak_update(
		streak, PROCESS_PRESENCE_ABSENT);
	assert(streak == 1);
	streak = process_presence_absence_streak_update(
		streak, PROCESS_PRESENCE_ABSENT);
	assert(streak == PROCESS_PRESENCE_ABSENCE_CONFIRMATIONS);
	streak = process_presence_absence_streak_update(
		streak, PROCESS_PRESENCE_ABSENT);
	assert(streak == PROCESS_PRESENCE_ABSENCE_CONFIRMATIONS);

	assert(process_presence_absence_streak_update(
		1, PROCESS_PRESENCE_RUNNING) == 0);
	assert(process_presence_absence_streak_update(
		1, (enum process_presence)9) == 0);
	assert(process_presence_absence_streak_update(-1,
		PROCESS_PRESENCE_ABSENT) == 1);
}

static void
test_start_status_preserves_launch_and_inventory_failures(void)
{
	assert(process_presence_start_status_for_action(
		PROCESS_PRESENCE_START_NEW, EIO, 0) == 0);
	assert(process_presence_start_status_for_action(
		PROCESS_PRESENCE_START_NEW, EIO, -1) == -1);
	assert(process_presence_start_status_for_action(
		PROCESS_PRESENCE_START_NEW, 0, EACCES) == EACCES);

	/* Existing processes are a successful no-op; never signal duplicate start. */
	assert(process_presence_start_status_for_action(
		PROCESS_PRESENCE_START_NOTIFY, EIO, EACCES) == 0);

	/* A failed or incomplete procfs scan cannot silently skip a requested monitor. */
	assert(process_presence_start_status_for_action(
		PROCESS_PRESENCE_START_ABORT, ENOMEM, 0) == ENOMEM);
	assert(process_presence_start_status_for_action(
		PROCESS_PRESENCE_START_ABORT, 0, 0) == EIO);
	/* A negative backend result is not a valid errno; normalize it to EIO. */
	assert(process_presence_start_status_for_action(
		PROCESS_PRESENCE_START_ABORT, -1, 0) == EIO);
	assert(process_presence_start_status_for_action(
		(enum process_presence_start_action)7, 0, 0) == EIO);
}

static void
test_detached_daemon_start_requires_confirmed_presence(void)
{
	assert(process_presence_start_postcondition(0, PROCESS_PRESENCE_RUNNING) == 0);
	assert(process_presence_start_postcondition(0, PROCESS_PRESENCE_ABSENT) == -1);
	assert(process_presence_start_postcondition(0, PROCESS_PRESENCE_UNKNOWN) == -1);
	assert(process_presence_start_postcondition(0, (enum process_presence)9) == -1);
	assert(process_presence_start_postcondition(17, PROCESS_PRESENCE_RUNNING) == 17);
	assert(process_presence_start_postcondition(17, PROCESS_PRESENCE_ABSENT) == 17);
}

static void
test_pidfile_readiness_requires_a_verified_executable_identity(void)
{
	assert(process_presence_start_pidfile_ready(PROCESS_PRESENCE_RUNNING, 1));
	assert(!process_presence_start_pidfile_ready(PROCESS_PRESENCE_RUNNING, 0));
	assert(!process_presence_start_pidfile_ready(PROCESS_PRESENCE_RUNNING, -1));
	assert(!process_presence_start_pidfile_ready(PROCESS_PRESENCE_RUNNING, 2));
	assert(!process_presence_start_pidfile_ready(PROCESS_PRESENCE_ABSENT, 1));
	assert(!process_presence_start_pidfile_ready(PROCESS_PRESENCE_UNKNOWN, 1));
	assert(!process_presence_start_pidfile_ready((enum process_presence)9, 1));
}

static void
test_only_pidfile_publication_eagain_is_retryable(void)
{
	assert(process_presence_start_retryable_unknown(
		PROCESS_PRESENCE_UNKNOWN, EAGAIN));
	assert(!process_presence_start_retryable_unknown(
		PROCESS_PRESENCE_UNKNOWN, EIO));
	assert(!process_presence_start_retryable_unknown(
		PROCESS_PRESENCE_UNKNOWN, EACCES));
	assert(!process_presence_start_retryable_unknown(
		PROCESS_PRESENCE_UNKNOWN, 0));
	assert(!process_presence_start_retryable_unknown(
		PROCESS_PRESENCE_ABSENT, EAGAIN));
	assert(!process_presence_start_retryable_unknown(
		PROCESS_PRESENCE_RUNNING, EAGAIN));
	assert(!process_presence_start_retryable_unknown(
		(enum process_presence)9, EAGAIN));
}


static void
test_existing_process_is_reprobed_without_being_rolled_back(void)
{
	/* -1 means inventory UNKNOWN; 0 means confirmed ABSENT; positive means RUNNING. */
	assert(!process_presence_start_probe_required(-1));
	assert(process_presence_start_probe_required(0));
	assert(process_presence_start_probe_required(1));
	assert(process_presence_start_probe_required(2));

	assert(!process_presence_start_rollback_allowed(-1));
	assert(process_presence_start_rollback_allowed(0));
	assert(!process_presence_start_rollback_allowed(1));
	assert(!process_presence_start_rollback_allowed(2));
}

int
main(void)
{
	assert(process_presence_start_action_for_state(PROCESS_PRESENCE_ABSENT) ==
	       PROCESS_PRESENCE_START_NEW);
	assert(process_presence_start_action_for_state(PROCESS_PRESENCE_RUNNING) ==
	       PROCESS_PRESENCE_START_NOTIFY);
	assert(process_presence_start_action_for_state(PROCESS_PRESENCE_UNKNOWN) ==
	       PROCESS_PRESENCE_START_ABORT);
	assert(process_presence_start_action_for_state((enum process_presence)7) ==
	       PROCESS_PRESENCE_START_ABORT);
	assert(PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS == 1);
	assert(PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS == 1);
	assert(PROCESS_PRESENCE_START_PROBE_ATTEMPTS == 4);
	test_watchdog_recovery_requires_consecutive_confirmed_absence();
	test_detached_daemon_start_requires_confirmed_presence();
	test_pidfile_readiness_requires_a_verified_executable_identity();
	test_only_pidfile_publication_eagain_is_retryable();
	test_existing_process_is_reprobed_without_being_rolled_back();

	test_start_status_preserves_launch_and_inventory_failures();

	puts("Process presence start/notify and detached-daemon postcondition policy: PASS");
	return 0;
}
