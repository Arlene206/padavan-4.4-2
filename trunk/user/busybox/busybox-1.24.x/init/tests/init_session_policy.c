#include <assert.h>
#include <errno.h>
#include <sys/types.h>

#include "init_session_policy.h"

static void test_already_correct_pid1_session_tolerates_eperm(void)
{
	assert(init_router_session_identity_matches((pid_t)1, (pid_t)1, (pid_t)1));
	assert(init_setsid_failure_is_tolerable(EPERM, (pid_t)1,
						 (pid_t)1, (pid_t)1));
}

static void test_non_pid1_process_is_not_tolerated(void)
{
	assert(!init_router_session_identity_matches((pid_t)2, (pid_t)1, (pid_t)1));
	assert(!init_setsid_failure_is_tolerable(EPERM, (pid_t)2,
						  (pid_t)1, (pid_t)1));
}

static void test_wrong_process_group_is_not_tolerated(void)
{
	assert(!init_router_session_identity_matches((pid_t)1, (pid_t)2, (pid_t)1));
	assert(!init_setsid_failure_is_tolerable(EPERM, (pid_t)1,
						  (pid_t)2, (pid_t)1));
}

static void test_wrong_session_is_not_tolerated(void)
{
	assert(!init_router_session_identity_matches((pid_t)1, (pid_t)1, (pid_t)2));
	assert(!init_setsid_failure_is_tolerable(EPERM, (pid_t)1,
						  (pid_t)1, (pid_t)2));
}

static void test_both_session_identities_must_match_pid1(void)
{
	assert(!init_setsid_failure_is_tolerable(EPERM, (pid_t)1,
						  (pid_t)2, (pid_t)2));
}

static void test_other_errors_are_never_tolerated(void)
{
	assert(!init_setsid_failure_is_tolerable(EINVAL, (pid_t)1,
						  (pid_t)1, (pid_t)1));
	assert(!init_setsid_failure_is_tolerable(EIO, (pid_t)1,
						 (pid_t)1, (pid_t)1));
}

int main(void)
{
	test_already_correct_pid1_session_tolerates_eperm();
	test_non_pid1_process_is_not_tolerated();
	test_wrong_process_group_is_not_tolerated();
	test_wrong_session_is_not_tolerated();
	test_both_session_identities_must_match_pid1();
	test_other_errors_are_never_tolerated();
	return 0;
}
