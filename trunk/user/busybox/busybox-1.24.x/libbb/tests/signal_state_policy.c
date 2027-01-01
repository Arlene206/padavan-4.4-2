#include <assert.h>
#include <signal.h>
#include "../signal_state_policy.h"

static void test_record_signo_stores_atomic_signal_values(void)
{
	volatile sig_atomic_t pending = 0;

	bb_signal_state_record(&pending, SIGTERM);
	assert(pending == SIGTERM);
	bb_signal_state_record(&pending, SIGALRM);
	assert(pending == SIGALRM);
}

static void test_null_signal_state_is_ignored(void)
{
	bb_signal_state_record(NULL, SIGINT);
}

int main(void)
{
	test_record_signo_stores_atomic_signal_values();
	test_null_signal_state_is_ignored();
	return 0;
}
