#include <assert.h>
#include <stddef.h>
#include <stdio.h>

#include "nvram_set_policy.h"

static void test_null_value_is_rejected_before_storage(void)
{
	assert(!nvram_set_value_valid(NULL));
}

static void test_empty_string_remains_a_valid_value(void)
{
	assert(nvram_set_value_valid(""));
}

static void test_nonempty_value_is_accepted(void)
{
	assert(nvram_set_value_valid("router-name"));
}

int main(void)
{
	test_null_value_is_rejected_before_storage();
	test_empty_string_remains_a_valid_value();
	test_nonempty_value_is_accepted();
	puts("NVRAM NULL set-value rejection policy: PASS");
	return 0;
}
