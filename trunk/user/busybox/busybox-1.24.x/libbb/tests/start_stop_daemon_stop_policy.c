#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "start_stop_daemon_stop_policy.h"

static void test_complete_signal_set_succeeds(void)
{
	errno = EIO;
	assert(start_stop_daemon_stop_result(3, 0) == 3);
	assert(errno == 0);
	assert(start_stop_daemon_stop_exit_status(3, 0) == 0);
}

static void test_vanished_process_is_not_a_signal_error(void)
{
	int first_error = start_stop_daemon_stop_record_error(0, ESRCH);

	assert(first_error == 0);
	assert(start_stop_daemon_stop_result(1, first_error) == 1);
}

static void test_partial_signal_failure_is_not_success(void)
{
	int first_error = start_stop_daemon_stop_record_error(0, EPERM);
	int result = start_stop_daemon_stop_result(1, first_error);

	assert(result == START_STOP_DAEMON_STOP_ERROR);
	assert(errno == EPERM);
	assert(start_stop_daemon_stop_exit_status(result, 0) == 1);
	assert(start_stop_daemon_stop_exit_status(result, 1) == 1);
}

static void test_first_hard_signal_error_is_preserved(void)
{
	int first_error = start_stop_daemon_stop_record_error(0, EACCES);

	first_error = start_stop_daemon_stop_record_error(first_error, EPERM);
	assert(first_error == EACCES);
	assert(start_stop_daemon_stop_result(2, first_error) ==
	       START_STOP_DAEMON_STOP_ERROR);
	assert(errno == EACCES);
}

static void test_missing_error_code_fails_closed(void)
{
	assert(start_stop_daemon_stop_record_error(0, 0) == EIO);
}

static void test_oknodo_only_suppresses_no_match(void)
{
	assert(start_stop_daemon_stop_exit_status(
		START_STOP_DAEMON_STOP_NO_MATCH, 0) == 1);
	assert(start_stop_daemon_stop_exit_status(
		START_STOP_DAEMON_STOP_NO_MATCH, 1) == 0);
	assert(start_stop_daemon_stop_exit_status(0, 1) == 0);
	assert(start_stop_daemon_stop_exit_status(0, 0) == 1);
}

int main(void)
{
	test_complete_signal_set_succeeds();
	test_vanished_process_is_not_a_signal_error();
	test_partial_signal_failure_is_not_success();
	test_first_hard_signal_error_is_preserved();
	test_missing_error_code_fails_closed();
	test_oknodo_only_suppresses_no_match();
	puts("BusyBox start-stop-daemon complete signal delivery result regression: PASS");
	return 0;
}
