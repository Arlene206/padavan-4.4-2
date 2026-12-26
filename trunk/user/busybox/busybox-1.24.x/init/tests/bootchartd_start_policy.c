#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>

#include "bootchartd_start_policy.h"

static int stopped_status(int signal_number)
{
	return (signal_number << 8) | 0x7f;
}

static void test_waitpid_retries_only_on_eintr(void)
{
	assert(bootchartd_waitpid_should_retry(-1, EINTR));
	assert(!bootchartd_waitpid_should_retry(-1, EIO));
	assert(!bootchartd_waitpid_should_retry(-1, ECHILD));
	assert(!bootchartd_waitpid_should_retry(123, EINTR));
	assert(!bootchartd_waitpid_should_retry(0, EINTR));
}

static void test_logger_must_stop_before_continue(void)
{
	assert(bootchartd_logger_ready_result(
		123, 123, stopped_status(SIGSTOP), 0) == 0);
	assert(errno == 0);
	assert(bootchartd_logger_ready_result(
		123, 123, stopped_status(SIGTSTP), 0) == -1);
	assert(errno == EPROTO);
	assert(bootchartd_logger_ready_result(123, 123, 0, 0) == -1);
	assert(errno == EPROTO);
}

static void test_wrong_child_or_missing_wait_result_is_rejected(void)
{
	assert(bootchartd_logger_ready_result(
		124, 123, stopped_status(SIGSTOP), 0) == -1);
	assert(errno == EPROTO);
	assert(bootchartd_logger_ready_result(
		0, 123, stopped_status(SIGSTOP), 0) == -1);
	assert(errno == EPROTO);
}

static void test_waitpid_failure_preserves_error(void)
{
	assert(bootchartd_logger_ready_result(-1, 123, 0, ECHILD) == -1);
	assert(errno == ECHILD);
	assert(bootchartd_logger_ready_result(-1, 123, 0, 0) == -1);
	assert(errno == EIO);
}

static void test_invalid_logger_pid_is_rejected(void)
{
	assert(bootchartd_logger_ready_result(
		123, 0, stopped_status(SIGSTOP), 0) == -1);
	assert(errno == EINVAL);
	assert(bootchartd_logger_ready_result(
		123, -1, stopped_status(SIGSTOP), 0) == -1);
	assert(errno == EINVAL);
}

static void test_archive_status_controls_cleanup(void)
{
	assert(bootchartd_archive_status_ok(0));
	assert(!bootchartd_archive_status_ok(-1));
	assert(!bootchartd_archive_status_ok(1));
	assert(!bootchartd_archive_status_ok(256));
	assert(!bootchartd_archive_status_ok(32512));
}

static void test_command_child_wait_result(void)
{
	assert(bootchartd_child_wait_result(123, 123, 0) == 0);
	assert(errno == 0);
	assert(bootchartd_child_wait_result(-1, 123, ECHILD) == -1);
	assert(errno == ECHILD);
	assert(bootchartd_child_wait_result(-1, 123, 0) == -1);
	assert(errno == EIO);
	assert(bootchartd_child_wait_result(0, 123, 0) == -1);
	assert(errno == EPROTO);
	assert(bootchartd_child_wait_result(124, 123, 0) == -1);
	assert(errno == EPROTO);
	assert(bootchartd_child_wait_result(123, 0, 0) == -1);
	assert(errno == EINVAL);
}

static void test_proc_directory_open_classification(void)
{
	assert(bootchartd_proc_directory_open_result(1, 0) == 1);
	assert(errno == 0);
	assert(bootchartd_proc_directory_open_result(0, ENOENT) == 0);
	assert(errno == ENOENT);
	assert(bootchartd_proc_directory_open_result(0, ENOTDIR) == 0);
	assert(errno == ENOTDIR);
	assert(bootchartd_proc_directory_open_result(0, EACCES) == -1);
	assert(errno == EACCES);
	assert(bootchartd_proc_directory_open_result(0, 0) == -1);
	assert(errno == EIO);
}

int main(void)
{
	test_waitpid_retries_only_on_eintr();
	test_logger_must_stop_before_continue();
	test_wrong_child_or_missing_wait_result_is_rejected();
	test_waitpid_failure_preserves_error();
	test_invalid_logger_pid_is_rejected();
	test_proc_directory_open_classification();
	test_command_child_wait_result();
	test_archive_status_controls_cleanup();
	puts("BusyBox bootchartd logger readiness barrier: PASS");
	return 0;
}
