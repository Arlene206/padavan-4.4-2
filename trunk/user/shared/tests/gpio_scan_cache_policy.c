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

struct fake_gpio_scan { int calls; int status; int mask; };

static int
fake_gpio_scan(void *opaque, int *discovered_mask)
{
	struct fake_gpio_scan *fake = (struct fake_gpio_scan *)opaque;
	++fake->calls;
	if (fake->status == 0)
		*discovered_mask = fake->mask;
	return fake->status;
}

static void
test_checked_scan_returns_failure_and_retries(void)
{
	struct fake_gpio_scan fake = { 0, EACCES, 0x25 };
	int cached = -1, result = 0x55;

	assert(gpio_scan_cache_read_status(&cached, fake_gpio_scan, &fake, &result) == EACCES);
	assert(cached == -1 && result == 0x55 && fake.calls == 1);
	fake.status = 0;
	assert(gpio_scan_cache_read_status(&cached, fake_gpio_scan, &fake, &result) == 0);
	assert(cached == 0x25 && result == 0x25 && fake.calls == 2);
	fake.status = EIO;
	assert(gpio_scan_cache_read_status(&cached, fake_gpio_scan, &fake, &result) == 0);
	assert(result == 0x25 && fake.calls == 2);
}

static void
test_checked_scan_caches_empty_success(void)
{
	struct fake_gpio_scan fake = { 0, 0, 0 };
	int cached = -1, result = 0x55;

	assert(gpio_scan_cache_read_status(&cached, fake_gpio_scan, &fake, &result) == 0);
	assert(cached == 0 && result == 0 && fake.calls == 1);
	fake.status = EACCES;
	assert(gpio_scan_cache_read_status(&cached, fake_gpio_scan, &fake, &result) == 0);
	assert(result == 0 && fake.calls == 1);
}

static void
test_checked_scan_normalizes_negative_failure(void)
{
	struct fake_gpio_scan fake = { 0, -1, 0 };
	int cached = -1, result = 0x55;

	assert(gpio_scan_cache_read_status(&cached, fake_gpio_scan, &fake, &result) == EIO);
	assert(cached == -1 && result == 0x55 && fake.calls == 1);
}

static void
test_checked_scan_rejects_null_arguments(void)
{
	struct fake_gpio_scan fake = { 0, 0, 1 };
	int cached = -1, result = 0;

	assert(gpio_scan_cache_read_status(NULL, fake_gpio_scan, &fake, &result) == EINVAL);
	assert(gpio_scan_cache_read_status(&cached, NULL, &fake, &result) == EINVAL);
	assert(gpio_scan_cache_read_status(&cached, fake_gpio_scan, &fake, NULL) == EINVAL);
	assert(fake.calls == 0);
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
	test_checked_scan_returns_failure_and_retries();
	test_checked_scan_caches_empty_success();
	test_checked_scan_normalizes_negative_failure();
	test_checked_scan_rejects_null_arguments();
	return 0;
}
