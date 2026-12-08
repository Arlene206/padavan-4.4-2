#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stddef.h>

#include "shutils_stdio_request_policy.h"

static void
test_valid_and_zero_length_requests(void)
{
	int buffer = 0;
	int stream = 0;

	assert(shutils_stdio_request_status(&buffer, sizeof(buffer), 1U,
					    &stream) == 0);
	assert(shutils_stdio_request_status(NULL, 0U, (size_t)-1,
					    &stream) == 0);
	assert(shutils_stdio_request_status(NULL, sizeof(buffer), 0U,
					    &stream) == 0);
}

static void
test_invalid_arguments_are_rejected(void)
{
	int buffer = 0;
	int stream = 0;

	assert(shutils_stdio_request_status(&buffer, 1U, 1U, NULL) == EINVAL);
	assert(shutils_stdio_request_status(NULL, 1U, 1U, &stream) == EINVAL);
}

static void
test_item_count_and_size_product_overflow_are_rejected(void)
{
	int buffer = 0;
	int stream = 0;

	assert(shutils_stdio_request_status(&buffer, 1U,
					    (size_t)INT_MAX + 1U,
					    &stream) == EOVERFLOW);
	assert(shutils_stdio_request_status(&buffer,
					    (size_t)-1 / 2U + 1U,
					    2U, &stream) == EOVERFLOW);
}

int
main(void)
{
	test_valid_and_zero_length_requests();
	test_invalid_arguments_are_rejected();
	test_item_count_and_size_product_overflow_are_rejected();
	puts("Shared stdio request-size boundary policy: PASS");
	return 0;
}
