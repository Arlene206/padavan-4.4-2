#include <assert.h>
#include <sys/types.h>

#include "init_spawn_policy.h"

static void test_successful_child_pid_is_preserved(void)
{
	assert(init_spawn_action_pid((pid_t)1234) == (pid_t)1234);
}

static void test_child_result_is_not_recorded_as_parent_pid(void)
{
	assert(init_spawn_action_pid((pid_t)0) == (pid_t)0);
}

static void test_fork_failure_is_normalized_to_no_child(void)
{
	assert(init_spawn_action_pid((pid_t)-1) == (pid_t)0);
	assert(init_spawn_action_pid((pid_t)-2) == (pid_t)0);
}

int main(void)
{
	test_successful_child_pid_is_preserved();
	test_child_result_is_not_recorded_as_parent_pid();
	test_fork_failure_is_normalized_to_no_child();
	return 0;
}
