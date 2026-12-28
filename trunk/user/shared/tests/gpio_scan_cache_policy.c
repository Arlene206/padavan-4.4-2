#include <assert.h>
#include <errno.h>
#include <stddef.h>

#include "gpio_scan_cache_policy.h"

static void
test_failed_scan_remains_retryable(void)
{
	int cached = -1;

	assert(gpio_scan_cache_needs_refresh(cached));
	assert(gpio_scan_cache_publish(EACCES, 0, &cached) == EACCES);
	assert(cached == -1);
	assert(gpio_scan_cache_needs_refresh(cached));

	/* A later successful scan publishes the device mask. */
	assert(gpio_scan_cache_publish(0, 0x25, &cached) == 0);
	assert(cached == 0x25);
	assert(!gpio_scan_cache_needs_refresh(cached));
}

static void
test_empty_success_is_cached_but_scan_errors_are_not(void)
{
	int cached = -1;

	/* A complete scan with no matching devices is a valid empty result. */
	assert(gpio_scan_cache_publish(0, 0, &cached) == 0);
	assert(cached == 0);
	assert(!gpio_scan_cache_needs_refresh(cached));

	/* Readdir/closedir failures must not turn a transient error into empty. */
	cached = -1;
	assert(gpio_scan_cache_publish(EIO, 0, &cached) == EIO);
	assert(cached == -1);
	assert(gpio_scan_cache_publish(-1, 0, &cached) == EIO);
	assert(cached == -1);
}

static void
test_invalid_cache_pointer_is_rejected(void)
{
	assert(gpio_scan_cache_publish(0, 1, NULL) == EINVAL);
	assert(gpio_scan_cache_publish(EACCES, 1, NULL) == EINVAL);
}

int
main(void)
{
	test_failed_scan_remains_retryable();
	test_empty_success_is_cached_but_scan_errors_are_not();
	test_invalid_cache_pointer_is_rejected();
	return 0;
}
