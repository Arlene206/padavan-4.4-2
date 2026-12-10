#include <assert.h>
#include <sys/types.h>

#include "init_delayed_kill_policy.h"

static void test_same_positive_pid_generation_is_authorized(void)
{
	assert(init_delayed_kill_is_authorized((pid_t)1234, 5678ULL, 1));
}

static void test_invalid_pid_is_never_authorized(void)
{
	assert(!init_delayed_kill_is_authorized((pid_t)0, 5678ULL, 1));
	assert(!init_delayed_kill_is_authorized((pid_t)-1, 5678ULL, 1));
}

static void test_missing_generation_snapshot_is_never_authorized(void)
{
	assert(!init_delayed_kill_is_authorized((pid_t)1234, 0ULL, 1));
}

static void test_vanished_reused_or_unreadable_generation_is_skipped(void)
{
	assert(!init_delayed_kill_is_authorized((pid_t)1234, 5678ULL, 0));
	assert(!init_delayed_kill_is_authorized((pid_t)1234, 5678ULL, -1));
	assert(!init_delayed_kill_is_authorized((pid_t)1234, 5678ULL, 2));
}

int main(void)
{
	test_same_positive_pid_generation_is_authorized();
	test_invalid_pid_is_never_authorized();
	test_missing_generation_snapshot_is_never_authorized();
	test_vanished_reused_or_unreadable_generation_is_skipped();
	return 0;
}
