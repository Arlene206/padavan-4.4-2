#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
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

static void test_group_reset_only_when_identity_changes(void)
{
	assert(start_stop_daemon_chuid_requires_group_reset(
		(uid_t)1000, (gid_t)1000, (uid_t)1000, (gid_t)1000) == 0);
	assert(start_stop_daemon_chuid_requires_group_reset(
		(uid_t)1001, (gid_t)1000, (uid_t)1000, (gid_t)1000) == 1);
	assert(start_stop_daemon_chuid_requires_group_reset(
		(uid_t)-1, (gid_t)1001, (uid_t)1000, (gid_t)1000) == 1);
	assert(start_stop_daemon_chuid_requires_group_reset(
		(uid_t)-1, (gid_t)-1, (uid_t)1000, (gid_t)1000) == 0);
}

static int initgroups_calls;
static int setgroups_calls;
static int initgroups_status;
static int setgroups_status;
static char observed_user[32];
static gid_t observed_primary_gid;
static size_t observed_group_count;
static int observed_groups_null;

static int fake_initgroups(const char *user_name, gid_t primary_gid)
{
	initgroups_calls++;
	if (snprintf(observed_user, sizeof(observed_user), "%s", user_name) < 0)
		return -1;
	observed_primary_gid = primary_gid;
	return initgroups_status;
}

static int fake_setgroups(size_t group_count, const gid_t *groups)
{
	setgroups_calls++;
	observed_group_count = group_count;
	observed_groups_null = groups == NULL;
	return setgroups_status;
}

static void reset_group_state(void)
{
	initgroups_calls = 0;
	setgroups_calls = 0;
	initgroups_status = 0;
	setgroups_status = 0;
	observed_user[0] = 0;
	observed_primary_gid = (gid_t)-1;
	observed_group_count = (size_t)-1;
	observed_groups_null = 0;
}

static void test_named_user_rebuilds_supplementary_groups(void)
{
	reset_group_state();
	assert(start_stop_daemon_prepare_supplementary_groups(
		"nobody", (gid_t)65534, fake_initgroups, fake_setgroups) == 0);
	assert(initgroups_calls == 1 && setgroups_calls == 0);
	assert(strcmp(observed_user, "nobody") == 0);
	assert(observed_primary_gid == (gid_t)65534);
}

static void test_numeric_uid_clears_inherited_supplementary_groups(void)
{
	reset_group_state();
	assert(start_stop_daemon_prepare_supplementary_groups(
		NULL, (gid_t)1234, fake_initgroups, fake_setgroups) == 0);
	assert(initgroups_calls == 0 && setgroups_calls == 1);
	assert(observed_group_count == 0 && observed_groups_null);
}

static void test_initgroups_failure_is_fatal(void)
{
	reset_group_state();
	initgroups_status = -1;
	errno = EPERM;
	assert(start_stop_daemon_prepare_supplementary_groups(
		"nobody", (gid_t)65534, fake_initgroups, fake_setgroups) == -1);
	assert(initgroups_calls == 1 && setgroups_calls == 0);
	assert(errno == EPERM);
}

static void test_setgroups_failure_is_fatal(void)
{
	reset_group_state();
	setgroups_status = -1;
	errno = EPERM;
	assert(start_stop_daemon_prepare_supplementary_groups(
		NULL, (gid_t)1234, fake_initgroups, fake_setgroups) == -1);
	assert(initgroups_calls == 0 && setgroups_calls == 1);
	assert(errno == EPERM);
}

static void test_missing_group_callback_is_rejected(void)
{
	reset_group_state();
	errno = 0;
	assert(start_stop_daemon_prepare_supplementary_groups(
		"nobody", (gid_t)65534, NULL, fake_setgroups) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(start_stop_daemon_prepare_supplementary_groups(
		NULL, (gid_t)1234, fake_initgroups, NULL) == -1);
	assert(errno == EINVAL);
}

int main(void)
{
	test_group_reset_only_when_identity_changes();
	test_stable_expected_user_matches();
	test_stable_other_user_does_not_match();
	test_credential_change_between_reads_is_unknown();
	test_named_user_rebuilds_supplementary_groups();
	test_numeric_uid_clears_inherited_supplementary_groups();
	test_initgroups_failure_is_fatal();
	test_setgroups_failure_is_fatal();
	test_missing_group_callback_is_rejected();
	puts("BusyBox start-stop-daemon user-credential and supplementary-group regression: PASS");
	return 0;
}
