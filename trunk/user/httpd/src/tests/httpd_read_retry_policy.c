#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "httpd_read_retry_policy.h"

static void
test_zero_progress_eintr_is_bounded(void)
{
	unsigned int interruptions = 0;
	unsigned int i;

	for (i = 0; i < HTTPD_READ_MAX_EINTR_RETRIES; ++i)
		assert(httpd_read_retry_should_retry(0, EINTR, &interruptions));
	assert(interruptions == HTTPD_READ_MAX_EINTR_RETRIES);
	assert(!httpd_read_retry_should_retry(0, EINTR, &interruptions));
}

static void
test_positive_progress_resets_consecutive_interruptions(void)
{
	unsigned int interruptions = 0;
	unsigned int i;

	for (i = 0; i < HTTPD_READ_MAX_EINTR_RETRIES; ++i)
		assert(httpd_read_retry_should_retry(0, EINTR, &interruptions));
	assert(!httpd_read_retry_should_retry(1, EINTR, &interruptions));
	assert(interruptions == 0);
	for (i = 0; i < HTTPD_READ_MAX_EINTR_RETRIES; ++i)
		assert(httpd_read_retry_should_retry(0, EINTR, &interruptions));
	assert(!httpd_read_retry_should_retry(0, EINTR, &interruptions));
}

static void
test_non_eintr_errors_and_invalid_counters_are_not_retried(void)
{
	unsigned int interruptions = 0;

	assert(!httpd_read_retry_should_retry(0, EIO, &interruptions));
	assert(!httpd_read_retry_should_retry(0, 0, &interruptions));
	assert(!httpd_read_retry_should_retry(0, EINTR, NULL));
	assert(!httpd_read_retry_should_retry(4, EIO, &interruptions));
	assert(interruptions == 0);
}

int
main(void)
{
	test_zero_progress_eintr_is_bounded();
	test_positive_progress_resets_consecutive_interruptions();
	test_non_eintr_errors_and_invalid_counters_are_not_retried();
	puts("HTTPD bounded fread EINTR retry policy: PASS");
	return 0;
}
