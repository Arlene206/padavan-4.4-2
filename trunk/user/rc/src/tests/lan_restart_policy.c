#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "../lan_restart_policy.h"
static void test_successful_stops_allow_restart(void)
{
	assert(lan_restart_ancillary_stop_error(0, 0, 0, 0, 0, 0, 0, 0, 0) == 0);
	assert(lan_restart_stop_errno(0, EIO) == 0);
}
static void test_remote_logger_is_checked_only_when_stopped(void)
{
	assert(lan_restart_ancillary_stop_error(0, -1, EACCES, 0, 0, 0, 0, 0, 0) == 0);
	assert(lan_restart_ancillary_stop_error(1, -1, EACCES, 0, 0, 0, 0, 0, 0) == EACCES);
}
static void test_first_failed_stop_preserves_chronological_error(void)
{
	assert(lan_restart_ancillary_stop_error(1, -1, EACCES, -1, EBUSY, -1, ENOENT, -1, EIO) == EACCES);
	assert(lan_restart_ancillary_stop_error(0, -1, EACCES, -1, EBUSY, -1, ENOENT, -1, EIO) == EBUSY);
	assert(lan_restart_ancillary_stop_error(1, 0, 0, 0, 0, -1, ENOENT, -1, EIO) == ENOENT);
	assert(lan_restart_ancillary_stop_error(1, 0, 0, 0, 0, 0, 0, -1, EIO) == EIO);
}
static void test_missing_errno_falls_back_safely(void)
{
	assert(lan_restart_stop_errno(-1, 0) == EIO);
	assert(lan_restart_ancillary_stop_error(0, 0, 0, -1, 0, -1, ENOENT, 0, 0) == EIO);
	assert(lan_restart_ancillary_stop_error(1, 1, 0, -1, EBUSY, 0, 0, 0, 0) == EIO);
}
int main(void)
{
	test_successful_stops_allow_restart();
	test_remote_logger_is_checked_only_when_stopped();
	test_first_failed_stop_preserves_chronological_error();
	test_missing_errno_falls_back_safely();
	puts("LAN restart ancillary stop policy: PASS");
	return 0;
}
