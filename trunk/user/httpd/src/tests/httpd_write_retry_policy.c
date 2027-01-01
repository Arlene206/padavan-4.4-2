#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "httpd_write_retry_policy.h"

static void
test_zero_progress_eintr_is_bounded(void)
{
	unsigned int interruptions = 0;
	unsigned int i;

	for (i = 0; i < HTTPD_WRITE_MAX_EINTR_RETRIES; ++i)
		assert(httpd_write_retry_should_retry(0, EINTR, &interruptions));
	assert(interruptions == HTTPD_WRITE_MAX_EINTR_RETRIES);
	assert(!httpd_write_retry_should_retry(0, EINTR, &interruptions));
	assert(interruptions == HTTPD_WRITE_MAX_EINTR_RETRIES);
}

static void
test_positive_progress_resets_consecutive_interruptions(void)
{
	unsigned int interruptions = 0;
	unsigned int i;

	for (i = 0; i < HTTPD_WRITE_MAX_EINTR_RETRIES; ++i)
		assert(httpd_write_retry_should_retry(0, EINTR, &interruptions));
	assert(!httpd_write_retry_should_retry(3, EINTR, &interruptions));
	assert(interruptions == 0);
	for (i = 0; i < HTTPD_WRITE_MAX_EINTR_RETRIES; ++i)
		assert(httpd_write_retry_should_retry(0, EINTR, &interruptions));
	assert(!httpd_write_retry_should_retry(0, EINTR, &interruptions));
}

static void
test_non_eintr_errors_and_invalid_counters_are_not_retried(void)
{
	unsigned int interruptions = 0;

	assert(!httpd_write_retry_should_retry(0, EIO, &interruptions));
	assert(interruptions == 0);
	assert(!httpd_write_retry_should_retry(0, 0, &interruptions));
	assert(!httpd_write_retry_should_retry(0, EINTR, NULL));
	assert(!httpd_write_retry_should_retry(1, EIO, &interruptions));
	assert(interruptions == 0);
}

int
main(void)
{
	test_zero_progress_eintr_is_bounded();
	test_positive_progress_resets_consecutive_interruptions();
	test_non_eintr_errors_and_invalid_counters_are_not_retried();
	puts("HTTPD bounded fwrite EINTR retry policy: PASS");
	return 0;
}
