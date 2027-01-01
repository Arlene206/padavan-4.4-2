#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <sys/time.h>

#include "wsd_signal_wait_policy.h"

static void
test_timeout_is_initialized_and_reinitialized(void)
{
	struct timeval timeout;

	timeout.tv_sec = 99;
	timeout.tv_usec = 999999;
	assert(wsd_signal_wait_timeout_reset(&timeout) == 0);
	assert(timeout.tv_sec == WSD_SIGNAL_WAIT_TIMEOUT_SECONDS);
	assert(timeout.tv_usec == 0);

	/* select() mutates timeval; the next loop iteration must reset it. */
	timeout.tv_sec = 0;
	timeout.tv_usec = 500000;
	assert(wsd_signal_wait_timeout_reset(&timeout) == 0);
	assert(timeout.tv_sec == WSD_SIGNAL_WAIT_TIMEOUT_SECONDS);
	assert(timeout.tv_usec == 0);
}

static void
test_rejects_missing_timeout(void)
{
	errno = 0;
	assert(wsd_signal_wait_timeout_reset(NULL) == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_timeout_is_initialized_and_reinitialized();
	test_rejects_missing_timeout();
	return 0;
}
