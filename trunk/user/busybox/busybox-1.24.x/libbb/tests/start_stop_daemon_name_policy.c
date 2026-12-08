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
	test_invalid_snapshot_arguments_are_rejected();
	puts("BusyBox start-stop-daemon stable process-name snapshot regression: PASS");
	return 0;
}
