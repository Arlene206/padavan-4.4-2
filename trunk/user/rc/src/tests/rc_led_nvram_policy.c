#include <assert.h>
#include <stddef.h>
#include <errno.h>

#include "../rc_led_nvram_policy.h"

static void
test_missing_keys_keep_the_legacy_disabled_default(void)
{
	int enabled = 1;

	assert(rc_led_nvram_enabled_status(0, 0, 0, 0, &enabled) == 0);
	assert(enabled == 0);
}

static void
test_present_values_preserve_boolean_atoi_semantics(void)
{
	int enabled = -1;

	assert(rc_led_nvram_enabled_status(1, 0, 1, 1, &enabled) == 0);
	assert(enabled == 1);
	assert(rc_led_nvram_enabled_status(1, 0, 1, 0, &enabled) == 0);
	assert(enabled == 0);
	assert(rc_led_nvram_enabled_status(1, 0, 1, -7, &enabled) == 0);
	assert(enabled == 1);
}

static void
test_backend_failures_preserve_errno_and_leave_output_unchanged(void)
{
	int enabled = 1;

	assert(rc_led_nvram_enabled_status(-1, EACCES, 0, 0, &enabled) == EACCES);
	assert(enabled == 1);
	assert(rc_led_nvram_enabled_status(-1, 0, 0, 0, &enabled) == EIO);
	assert(enabled == 1);
}

static void
test_integer_conversion_overflow_preserves_enabled_state(void)
{
	int enabled = 1;

	/* rc_led_nvram_read_enabled maps checked parser ERANGE to backend failure. */
	assert(rc_led_nvram_enabled_status(-1, ERANGE, 0, 0, &enabled) == ERANGE);
	assert(enabled == 1);
}

static void
test_malformed_api_results_fail_closed(void)
{
	int enabled = 1;

	assert(rc_led_nvram_enabled_status(1, 0, 0, 0, &enabled) == EIO);
	assert(enabled == 1);
	assert(rc_led_nvram_enabled_status(2, 0, 1, 1, &enabled) == EIO);
	assert(enabled == 1);
}

static void
test_invalid_output_pointer_is_rejected(void)
{
	assert(rc_led_nvram_enabled_status(0, 0, 0, 0, NULL) == EINVAL);
}

int
main(void)
{
	test_missing_keys_keep_the_legacy_disabled_default();
	test_present_values_preserve_boolean_atoi_semantics();
	test_backend_failures_preserve_errno_and_leave_output_unchanged();
	test_integer_conversion_overflow_preserves_enabled_state();
	test_malformed_api_results_fail_closed();
	test_invalid_output_pointer_is_rejected();
	return 0;
}
