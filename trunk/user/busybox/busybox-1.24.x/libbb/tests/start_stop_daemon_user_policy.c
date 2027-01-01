#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <sys/types.h>

#include "start_stop_daemon_user_policy.h"

static void test_stable_expected_user_matches(void)
{
	errno = EIO;
	assert(start_stop_daemon_user_snapshot_result(
		(uid_t)1000, (uid_t)1000, (uid_t)1000) == 1);
	assert(errno == 0);
}

static void test_stable_other_user_does_not_match(void)
{
	errno = EIO;
	assert(start_stop_daemon_user_snapshot_result(
		(uid_t)1001, (uid_t)1001, (uid_t)1000) == 0);
	assert(errno == 0);
}

static void test_credential_change_between_reads_is_unknown(void)
{
	errno = 0;
	assert(start_stop_daemon_user_snapshot_result(
		(uid_t)1000, (uid_t)1001, (uid_t)1000) == -1);
	assert(errno == EAGAIN);
}

int main(void)
{
	test_stable_expected_user_matches();
	test_stable_other_user_does_not_match();
	test_credential_change_between_reads_is_unknown();
	puts("BusyBox start-stop-daemon stable user-credential snapshot regression: PASS");
	return 0;
}
