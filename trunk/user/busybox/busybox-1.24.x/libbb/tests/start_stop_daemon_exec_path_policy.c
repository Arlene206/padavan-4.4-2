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


static void test_exact_cmdline_argv0_matches(void)
{
	const char cmdline[] = "/usr/sbin/pppd\\0--foreground\\0";
	const size_t expected_size = sizeof("/usr/sbin/pppd");

	assert(start_stop_daemon_exec_cmdline_snapshot_result(
		cmdline, expected_size, expected_size, "/usr/sbin/pppd") == 1);
	assert(errno == 0);
}

static void test_longer_argv0_with_matching_prefix_does_not_match(void)
{
	const char cmdline[] = "/usr/sbin/pppd-extra";
	const size_t expected_size = sizeof("/usr/sbin/pppd");

	assert(start_stop_daemon_exec_cmdline_snapshot_result(
		cmdline, expected_size, expected_size, "/usr/sbin/pppd") == 0);
	assert(errno == 0);
}

static void test_shorter_argv0_does_not_match(void)
{
	const char cmdline[] = "/usr/sbin/pp\\0/usr/sbin/pppd\\0";
	const size_t expected_size = sizeof("/usr/sbin/pppd");

	assert(start_stop_daemon_exec_cmdline_snapshot_result(
		cmdline, expected_size, expected_size, "/usr/sbin/pppd") == 0);
	assert(errno == 0);
}

static void test_unterminated_short_cmdline_is_unknown(void)
{
	const char cmdline[] = "/usr/sbin/pppd-extra";
	const size_t expected_size = sizeof("/usr/sbin/pppd");

	errno = 0;
	assert(start_stop_daemon_exec_cmdline_snapshot_result(
		cmdline, expected_size - 1U, expected_size, "/usr/sbin/pppd") == -1);
	assert(errno == EAGAIN);
}

static void test_empty_cmdline_is_a_nonmatch(void)
{
	assert(start_stop_daemon_exec_cmdline_snapshot_result(
		"", 0, sizeof("/usr/sbin/pppd"), "/usr/sbin/pppd") == 0);
	assert(errno == 0);
}

static void test_invalid_cmdline_arguments_are_rejected(void)
{
	errno = 0;
	assert(start_stop_daemon_exec_cmdline_snapshot_result(
		NULL, 1, sizeof("/usr/sbin/pppd"), "/usr/sbin/pppd") == -1);
	assert(errno == EINVAL);
	assert(start_stop_daemon_exec_cmdline_snapshot_result(
		"/usr/sbin/pppd", 1, 0, "/usr/sbin/pppd") == -1);
	assert(errno == EINVAL);
	assert(start_stop_daemon_exec_cmdline_snapshot_result(
		"/usr/sbin/pppd", sizeof("/usr/sbin/pppd") + 1U,
		sizeof("/usr/sbin/pppd"), "/usr/sbin/pppd") == -1);
	assert(errno == EOVERFLOW);
	assert(start_stop_daemon_exec_cmdline_snapshot_result(
		"/usr/sbin/pppd", 1, sizeof("/usr/sbin/pppd"),
		"/usr/sbin/dropbear") == -1);
	assert(errno == EINVAL);
}

int main(void)
{
	test_stable_expected_executable_matches();
	test_stable_other_executable_does_not_match();
	test_execve_between_reads_is_unknown();
	test_execve_from_nonmatching_to_expected_is_unknown();
	test_invalid_snapshot_arguments_are_rejected();
	test_exact_cmdline_argv0_matches();
	test_longer_argv0_with_matching_prefix_does_not_match();
	test_shorter_argv0_does_not_match();
	test_unterminated_short_cmdline_is_unknown();
	test_empty_cmdline_is_a_nonmatch();
	test_invalid_cmdline_arguments_are_rejected();
	puts("BusyBox start-stop-daemon stable executable/cmdline snapshot regression: PASS");
	return 0;
}
