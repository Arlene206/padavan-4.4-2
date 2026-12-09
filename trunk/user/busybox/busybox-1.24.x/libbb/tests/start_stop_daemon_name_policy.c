#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "start_stop_daemon_name_policy.h"

static void test_stable_expected_process_name_matches(void)
{
	assert(start_stop_daemon_name_snapshot_result("dnsmasq", "dnsmasq", "dnsmasq") == 1);
	assert(errno == 0);
}

static void test_stable_other_process_name_does_not_match(void)
{
	assert(start_stop_daemon_name_snapshot_result("dropbear", "dropbear", "dnsmasq") == 0);
	assert(errno == 0);
}

static void test_execve_name_change_is_unknown(void)
{
	errno = 0;
	assert(start_stop_daemon_name_snapshot_result("dnsmasq", "dropbear", "dnsmasq") == -1);
	assert(errno == EAGAIN);
}

static void test_execve_from_nonmatching_to_expected_name_is_unknown(void)
{
	errno = 0;
	assert(start_stop_daemon_name_snapshot_result(
		"old-worker", "dnsmasq", "dnsmasq") == -1);
	assert(errno == EAGAIN);
}

static void test_short_comm_length_is_unambiguous(void)
{
	assert(start_stop_daemon_name_comm_length_result(7, 7, 15) == 1);
	assert(errno == 0);
	assert(start_stop_daemon_name_comm_length_result(14, 15, 15) == 1);
	assert(errno == 0);
}

static void test_full_comm_cannot_match_shorter_or_longer_name(void)
{
	assert(start_stop_daemon_name_comm_length_result(15, 14, 15) == 1);
	assert(errno == 0);
	assert(start_stop_daemon_name_comm_length_result(15, 16, 15) == 1);
	assert(errno == 0);
}

static void test_full_comm_and_full_expected_name_are_unknown(void)
{
	assert(start_stop_daemon_name_comm_length_result(15, 15, 15) == -1);
	assert(errno == EOVERFLOW);
}

static void test_invalid_comm_lengths_fail_closed(void)
{
	assert(start_stop_daemon_name_comm_length_result(0, 0, 0) == -1);
	assert(errno == EPROTO);
	assert(start_stop_daemon_name_comm_length_result(16, 15, 15) == -1);
	assert(errno == EPROTO);
}

static void test_invalid_snapshot_arguments_are_rejected(void)
{
	errno = 0;
	assert(start_stop_daemon_name_snapshot_result(NULL, "dnsmasq", "dnsmasq") == -1);
	assert(errno == EINVAL);
	assert(start_stop_daemon_name_snapshot_result("dnsmasq", NULL, "dnsmasq") == -1);
	assert(errno == EINVAL);
	assert(start_stop_daemon_name_snapshot_result("dnsmasq", "dnsmasq", NULL) == -1);
	assert(errno == EINVAL);
}

int main(void)
{
	test_stable_expected_process_name_matches();
	test_stable_other_process_name_does_not_match();
	test_execve_name_change_is_unknown();
	test_execve_from_nonmatching_to_expected_name_is_unknown();
	test_invalid_snapshot_arguments_are_rejected();
	test_short_comm_length_is_unambiguous();
	test_full_comm_cannot_match_shorter_or_longer_name();
	test_full_comm_and_full_expected_name_are_unknown();
	test_invalid_comm_lengths_fail_closed();
	puts("BusyBox start-stop-daemon stable/truncated process-name regression: PASS");
	return 0;
}
