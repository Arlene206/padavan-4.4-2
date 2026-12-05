#include <assert.h>
#include <stdio.h>

#include "../nvram_checked_get_output_policy.h"

static void
test_success_preserves_present_value(void)
{
	char present[] = "configured";
	char *value = present;

	assert(nvram_checked_get_output_status(1, &value) == 1);
	assert(value == present);
}

static void
test_missing_key_remains_null(void)
{
	char *value = 0;

	assert(nvram_checked_get_output_status(0, &value) == 0);
	assert(value == 0);
}

static void
test_failure_discards_stale_value_pointer(void)
{
	char stale[] = "must-not-escape";
	char *value = stale;

	assert(nvram_checked_get_output_status(-1, &value) == -1);
	assert(value == 0);
	assert(nvram_checked_get_output_status(-1, 0) == -1);
}

int
main(void)
{
	test_success_preserves_present_value();
	test_missing_key_remains_null();
	test_failure_discards_stale_value_pointer();
	puts("NVRAM checked-get failure output-pointer cleanup: PASS");
	return 0;
}
