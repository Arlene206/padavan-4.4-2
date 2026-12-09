#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "start_stop_daemon_exec_policy.h"

static void test_stable_expected_executable_matches(void)
{
	assert(start_stop_daemon_exec_path_snapshot_result(
		"/usr/sbin/pppd", "/usr/sbin/pppd", "/usr/sbin/pppd") == 1);
	assert(errno == 0);
}

static void test_stable_other_executable_does_not_match(void)
{
	assert(start_stop_daemon_exec_path_snapshot_result(
		"/usr/sbin/dropbear", "/usr/sbin/dropbear", "/usr/sbin/pppd") == 0);
	assert(errno == 0);
}

static void test_execve_between_reads_is_unknown(void)
{
	errno = 0;
	assert(start_stop_daemon_exec_path_snapshot_result(
		"/usr/sbin/pppd", "/usr/sbin/dropbear", "/usr/sbin/pppd") == -1);
	assert(errno == EAGAIN);
}

static void test_execve_from_nonmatching_to_expected_is_unknown(void)
{
	errno = 0;
	assert(start_stop_daemon_exec_path_snapshot_result(
		"/usr/sbin/worker", "/usr/sbin/pppd", "/usr/sbin/pppd") == -1);
	assert(errno == EAGAIN);
}

static void test_invalid_snapshot_arguments_are_rejected(void)
{
	errno = 0;
	assert(start_stop_daemon_exec_path_snapshot_result(
		NULL, "/usr/sbin/pppd", "/usr/sbin/pppd") == -1);
	assert(errno == EINVAL);
	assert(start_stop_daemon_exec_path_snapshot_result(
		"/usr/sbin/pppd", NULL, "/usr/sbin/pppd") == -1);
	assert(errno == EINVAL);
	assert(start_stop_daemon_exec_path_snapshot_result(
		"/usr/sbin/pppd", "/usr/sbin/pppd", NULL) == -1);
	assert(errno == EINVAL);
}

int main(void)
{
	test_stable_expected_executable_matches();
	test_stable_other_executable_does_not_match();
	test_execve_between_reads_is_unknown();
	test_execve_from_nonmatching_to_expected_is_unknown();
	test_invalid_snapshot_arguments_are_rejected();
	puts("BusyBox start-stop-daemon stable executable snapshot regression: PASS");
	return 0;
}
