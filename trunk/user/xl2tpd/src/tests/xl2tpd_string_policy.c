#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "xl2tpd_string_policy.h"

static void
test_short_copy_zero_pads_destination(void)
{
	char destination[8];
	size_t i;

	memset(destination, 'x', sizeof(destination));
	assert(xl2tpd_string_copy(destination, sizeof(destination), "abc") == 0);
	assert(strcmp(destination, "abc") == 0);
	for (i = 4; i < sizeof(destination); ++i)
		assert(destination[i] == '\0');
}

static void
test_largest_terminated_value_is_accepted(void)
{
	char destination[8];
	const char source[] = "1234567";

	assert(xl2tpd_string_copy(destination, sizeof(destination), source) == 0);
	assert(memcmp(destination, source, sizeof(source)) == 0);
	assert(destination[sizeof(destination) - 1U] == '\0');
}

static void
test_exact_capacity_is_rejected_without_mutation(void)
{
	char destination[8] = "keepme";
	const char before[8] = "keepme";

	errno = 0;
	assert(xl2tpd_string_copy(destination, sizeof(destination), "12345678") == -1);
	assert(errno == ENAMETOOLONG);
	assert(memcmp(destination, before, sizeof(destination)) == 0);
}

static void
test_invalid_arguments_are_rejected(void)
{
	char destination[4] = "old";

	errno = 0;
	assert(xl2tpd_string_copy(destination, sizeof(destination), NULL) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(xl2tpd_string_copy(NULL, sizeof(destination), "x") == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(xl2tpd_string_copy(destination, 0, "x") == -1);
	assert(errno == EINVAL);
	assert(strcmp(destination, "old") == 0);
}

int
main(void)
{
	test_short_copy_zero_pads_destination();
	test_largest_terminated_value_is_accepted();
	test_exact_capacity_is_rejected_without_mutation();
	test_invalid_arguments_are_rejected();
	puts("xl2tpd bounded string-copy regression: PASS");
	return 0;
}
