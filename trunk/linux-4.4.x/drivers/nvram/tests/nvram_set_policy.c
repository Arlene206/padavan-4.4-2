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

static void test_null_and_empty_names_are_rejected(void)
{
	assert(!nvram_name_valid(NULL));
	assert(!nvram_name_valid(""));
}

static void test_nonempty_names_are_accepted(void)
{
	assert(nvram_name_valid("lan_ipaddr"));
}

int main(void)
{
	test_null_value_is_rejected_before_storage();
	test_empty_string_remains_a_valid_value();
	test_nonempty_value_is_accepted();
	test_null_and_empty_names_are_rejected();
	test_nonempty_names_are_accepted();
	puts("NVRAM NULL/empty input rejection policy: PASS");
	return 0;
}
