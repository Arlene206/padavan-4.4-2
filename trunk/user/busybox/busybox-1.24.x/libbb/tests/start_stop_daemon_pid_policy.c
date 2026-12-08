#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "start_stop_daemon_pid_policy.h"

static void test_metadata_error_classification(void)
{
	assert(start_stop_daemon_pid_metadata_result(0) == 1);
	assert(start_stop_daemon_pid_metadata_result(ENOENT) == 0);
	assert(start_stop_daemon_pid_metadata_result(ESRCH) == 0);
	assert(start_stop_daemon_pid_metadata_result(EACCES) == -1);
	assert(start_stop_daemon_pid_metadata_result(EPERM) == -1);
	assert(start_stop_daemon_pid_metadata_result(EIO) == -1);
	assert(start_stop_daemon_pid_metadata_result(EINTR) == -1);
	assert(start_stop_daemon_pid_metadata_result(EPROTO) == -1);
	assert(start_stop_daemon_pid_metadata_result(EOVERFLOW) == -1);
}

static void test_generation_error_classification(void)
{
	assert(start_stop_daemon_pid_generation_result(1, 0) == 1);
	assert(start_stop_daemon_pid_generation_result(0, 0) == 0);
	assert(start_stop_daemon_pid_generation_result(-1, EAGAIN) == 0);
	assert(start_stop_daemon_pid_generation_result(-1, ENOENT) == 0);
	assert(start_stop_daemon_pid_generation_result(-1, ESRCH) == 0);
	assert(start_stop_daemon_pid_generation_result(-1, EACCES) == -1);
	assert(start_stop_daemon_pid_generation_result(-1, EIO) == -1);
	assert(start_stop_daemon_pid_generation_result(-1, EINTR) == -1);
	assert(start_stop_daemon_pid_generation_result(-2, EAGAIN) == -1);
}

static void test_generation_result_clears_expected_races(void)
{
	errno = EAGAIN;
	assert(start_stop_daemon_pid_generation_result(-1, EAGAIN) == 0);
	assert(errno == 0);

	errno = EIO;
	assert(start_stop_daemon_pid_generation_result(0, 0) == 0);
	assert(errno == 0);

	errno = EIO;
	assert(start_stop_daemon_pid_generation_result(1, 0) == 1);
	assert(errno == 0);

	errno = 0;
	assert(start_stop_daemon_pid_generation_result(-1, 0) == -1);
	assert(errno == EIO);
}

int main(void)
{
	test_metadata_error_classification();
	test_generation_error_classification();
	test_generation_result_clears_expected_races();
	puts("BusyBox start-stop-daemon PID identity policy regression: PASS");
	return 0;
}
