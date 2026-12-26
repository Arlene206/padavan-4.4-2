#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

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


static void
test_getall_failure_wipes_the_complete_output_capacity(void)
{
	char buffer[64];
	int i;

	memset(buffer, 'S', sizeof(buffer));
	assert(nvram_getall_output_status(-1, buffer, sizeof(buffer)) == -1);
	for (i = 0; i < (int)sizeof(buffer); ++i)
		assert(buffer[i] == 0);
}

static void
test_getall_success_preserves_the_snapshot(void)
{
	char buffer[32] = "router_config";

	assert(nvram_getall_output_status(0, buffer, sizeof(buffer)) == 0);
	assert(strcmp(buffer, "router_config") == 0);
}

static void
test_getall_positive_status_and_error_errno_are_preserved(void)
{
	char buffer[32] = "positive-result";

	errno = ENOSPC;
	assert(nvram_getall_output_status(1, buffer, sizeof(buffer)) == 1);
	assert(strcmp(buffer, "positive-result") == 0);
	assert(errno == ENOSPC);

	memset(buffer, 'E', sizeof(buffer));
	errno = EACCES;
	assert(nvram_getall_output_status(-1, buffer, sizeof(buffer)) == -1);
	assert(errno == EACCES);
}

static void
test_getall_invalid_output_ranges_are_safe(void)
{
	char buffer[8] = "secret";

	assert(nvram_getall_output_status(-1, 0, sizeof(buffer)) == -1);
	assert(nvram_getall_output_status(-1, buffer, 0) == -1);
	assert(nvram_getall_output_status(-1, buffer, -1) == -1);
	assert(strcmp(buffer, "secret") == 0);
}

int
main(void)
{
	test_success_preserves_present_value();
	test_missing_key_remains_null();
	test_failure_discards_stale_value_pointer();
	test_getall_failure_wipes_the_complete_output_capacity();
	test_getall_success_preserves_the_snapshot();
	test_getall_positive_status_and_error_errno_are_preserved();
	test_getall_invalid_output_ranges_are_safe();
	puts("NVRAM checked-get and GETALL failure output cleanup: PASS");
	return 0;
}
