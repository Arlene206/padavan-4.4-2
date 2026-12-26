#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "infosvr_daemon_policy.h"

static void test_failed_stop_does_not_override_confirmed_absence(void)
{
	/* The full inventory, not a compensated stop-command error, gates start. */
	assert(infosvr_restart_can_start(-1, PROCESS_PRESENCE_ABSENT));
	assert(infosvr_restart_can_start(1, PROCESS_PRESENCE_ABSENT));
	assert(!infosvr_restart_can_start(-1, PROCESS_PRESENCE_RUNNING));
	assert(!infosvr_restart_can_start(-1, PROCESS_PRESENCE_UNKNOWN));
}

static void test_remaining_process_blocks_replacement(void)
{
	assert(!infosvr_restart_can_start(0, PROCESS_PRESENCE_RUNNING));
}

static void test_unknown_inventory_blocks_replacement(void)
{
	assert(!infosvr_restart_can_start(0, PROCESS_PRESENCE_UNKNOWN));
	assert(!infosvr_restart_can_start(0, (enum process_presence)9));
}

static void test_confirmed_absence_allows_start(void)
{
	assert(infosvr_restart_can_start(0, PROCESS_PRESENCE_ABSENT));
}

static void test_start_requires_running_postcondition(void)
{
	assert(infosvr_start_postcondition(0, PROCESS_PRESENCE_RUNNING) == 0);
	assert(infosvr_start_postcondition(0, PROCESS_PRESENCE_ABSENT) == -1);
	assert(infosvr_start_postcondition(0, PROCESS_PRESENCE_UNKNOWN) == -1);
	assert(infosvr_start_postcondition(0, (enum process_presence)9) == -1);
}

static void test_start_normalizes_launcher_failure_for_pid1(void)
{
	/* eval() may return an encoded positive wait status; PID 1 checks < 0. */
	assert(infosvr_start_postcondition(7, PROCESS_PRESENCE_RUNNING) == -1);
	assert(infosvr_start_postcondition(7, PROCESS_PRESENCE_ABSENT) == -1);
	assert(infosvr_start_postcondition(256, PROCESS_PRESENCE_UNKNOWN) == -1);
	assert(infosvr_start_postcondition(-1, PROCESS_PRESENCE_ABSENT) == -1);
}


static void test_start_probe_retries_transient_proc_identity_races(void)
{
	assert(infosvr_start_probe_decide(0, PROCESS_PRESENCE_RUNNING, 0) == INFOSVR_START_PROBE_READY);
	assert(infosvr_start_probe_decide(0, PROCESS_PRESENCE_ABSENT, 0) == INFOSVR_START_PROBE_RETRY);
	assert(infosvr_start_probe_decide(0, PROCESS_PRESENCE_UNKNOWN, EAGAIN) == INFOSVR_START_PROBE_RETRY);
	errno=0; assert(infosvr_start_probe_decide(0, PROCESS_PRESENCE_UNKNOWN, EACCES) == INFOSVR_START_PROBE_ABORT); assert(errno==EACCES);
	errno=0; assert(infosvr_start_probe_decide(0, PROCESS_PRESENCE_UNKNOWN, 0) == INFOSVR_START_PROBE_ABORT); assert(errno==EIO);
	errno=0; assert(infosvr_start_probe_decide(0, (enum process_presence)99, 0) == INFOSVR_START_PROBE_ABORT); assert(errno==EIO);
	errno=0; assert(infosvr_start_probe_decide(7, PROCESS_PRESENCE_UNKNOWN, EAGAIN) == INFOSVR_START_PROBE_ABORT); assert(errno==EIO);
}

int main(void)
{
	test_failed_stop_does_not_override_confirmed_absence();
	test_remaining_process_blocks_replacement();
	test_unknown_inventory_blocks_replacement();
	test_confirmed_absence_allows_start();
	test_start_requires_running_postcondition();
	test_start_normalizes_launcher_failure_for_pid1();
	test_start_probe_retries_transient_proc_identity_races();
	puts("infosvr tri-state stop-before-start and daemon-start postcondition policy: PASS");
	return 0;
}
