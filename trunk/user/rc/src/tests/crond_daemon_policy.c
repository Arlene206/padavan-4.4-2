#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "crond_daemon_policy.h"
#include "service_start_status.h"

static void test_timezone_setup_failure_blocks_startup(void)
{
	assert(crond_timezone_setup_status(0) == 0);
	assert(crond_timezone_setup_status(EACCES) == EACCES);
	assert(crond_timezone_setup_status(ENODATA) == ENODATA);
	assert(crond_timezone_setup_status(-1) == EIO);
}

static void test_launcher_failure_is_not_hidden(void)
{
	assert(crond_start_postcondition(-1, PROCESS_PRESENCE_RUNNING) == -1);
	assert(crond_start_postcondition(127, PROCESS_PRESENCE_UNKNOWN) == -1);
}

static void test_detached_child_must_be_present(void)
{
	assert(crond_start_postcondition(0, PROCESS_PRESENCE_ABSENT) == -1);
	assert(crond_start_postcondition(0, PROCESS_PRESENCE_RUNNING) == 0);
	assert(crond_start_postcondition(0, PROCESS_PRESENCE_UNKNOWN) == -1);
	assert(crond_start_postcondition(0, (enum process_presence)99) == -1);
}

static void test_restart_configuration_is_preflighted(void)
{
	assert(crond_restart_action_for_configuration(EIO, 1) ==
	       CROND_RESTART_ABORT);
	assert(crond_restart_action_for_configuration(ENODATA, 0) ==
	       CROND_RESTART_ABORT);
	assert(crond_restart_action_for_configuration(0, 0) ==
	       CROND_RESTART_STOP_ONLY);
	assert(crond_restart_action_for_configuration(0, 1) ==
	       CROND_RESTART_START);
}

static void test_stop_failure_errno_is_normalized(void)
{
	assert(rc_service_stop_failure_errno(0, EACCES) == 0);
	assert(rc_service_stop_failure_errno(-1, EACCES) == EACCES);
	assert(rc_service_stop_failure_errno(-1, 0) == EIO);
	/* A positive system() wait status is not itself an errno. */
	assert(rc_service_stop_failure_errno(256, 0) == EIO);
}

static void test_restart_requires_confirmed_absence(void)
{
	assert(crond_restart_can_start(0, PROCESS_PRESENCE_ABSENT));
	/* A compensated stop error does not veto a complete ABSENT inventory. */
	assert(crond_restart_can_start(-1, PROCESS_PRESENCE_ABSENT));
	assert(crond_restart_can_start(EPERM, PROCESS_PRESENCE_ABSENT));
	assert(!crond_restart_can_start(0, PROCESS_PRESENCE_RUNNING));
	assert(!crond_restart_can_start(-1, PROCESS_PRESENCE_RUNNING));
	assert(!crond_restart_can_start(0, PROCESS_PRESENCE_UNKNOWN));
	assert(!crond_restart_can_start(EPERM, PROCESS_PRESENCE_UNKNOWN));
	assert(!crond_restart_can_start(0, (enum process_presence)99));
}


static void test_start_probe_retries_transient_proc_identity_races(void)
{
	assert(crond_start_probe_decide(0, PROCESS_PRESENCE_RUNNING, 0) == CROND_START_PROBE_READY);
	assert(crond_start_probe_decide(0, PROCESS_PRESENCE_ABSENT, 0) == CROND_START_PROBE_RETRY);
	assert(crond_start_probe_decide(0, PROCESS_PRESENCE_UNKNOWN, EAGAIN) == CROND_START_PROBE_RETRY);
	errno=0; assert(crond_start_probe_decide(0, PROCESS_PRESENCE_UNKNOWN, EACCES) == CROND_START_PROBE_ABORT); assert(errno==EACCES);
	errno=0; assert(crond_start_probe_decide(0, PROCESS_PRESENCE_UNKNOWN, 0) == CROND_START_PROBE_ABORT); assert(errno==EIO);
	errno=EBUSY; assert(crond_start_probe_decide(0, (enum process_presence)99, 0) == CROND_START_PROBE_ABORT); assert(errno==EIO);
	errno=0; assert(crond_start_probe_decide(127, PROCESS_PRESENCE_UNKNOWN, EAGAIN) == CROND_START_PROBE_ABORT); assert(errno==EIO);
}

int main(void)
{
	test_timezone_setup_failure_blocks_startup();
	test_launcher_failure_is_not_hidden();
	test_detached_child_must_be_present();
	test_start_probe_retries_transient_proc_identity_races();
	test_restart_configuration_is_preflighted();
	test_restart_requires_confirmed_absence();
	test_stop_failure_errno_is_normalized();
	puts("crond daemon startup, stop errno and restart policy: PASS");
	return 0;
}
