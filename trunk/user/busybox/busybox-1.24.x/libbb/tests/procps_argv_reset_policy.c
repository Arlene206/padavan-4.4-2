#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "procps_argv_reset_policy.h"

static void
test_reset_releases_previous_argv_and_length(void)
{
	char *argv0 = malloc(sizeof("previous command"));
	uint16_t argv_len = (uint16_t)(sizeof("previous command") - 1U);

	assert(argv0 != NULL);
	memcpy(argv0, "previous command", sizeof("previous command"));
	procps_scan_reset_argv(&argv0, &argv_len);
	assert(argv0 == NULL);
	assert(argv_len == 0);
}

static void
test_reset_is_safe_for_empty_and_repeated_state(void)
{
	char *argv0 = NULL;
	uint16_t argv_len = 17U;

	procps_scan_reset_argv(&argv0, &argv_len);
	assert(argv0 == NULL);
	assert(argv_len == 0);
	procps_scan_reset_argv(&argv0, &argv_len);
	assert(argv0 == NULL);
	assert(argv_len == 0);
	procps_scan_reset_argv(NULL, NULL);
}

int
main(void)
{
	test_reset_releases_previous_argv_and_length();
	test_reset_is_safe_for_empty_and_repeated_state();
	puts("BusyBox procps per-entry argv reset regression: PASS");
	return 0;
}
