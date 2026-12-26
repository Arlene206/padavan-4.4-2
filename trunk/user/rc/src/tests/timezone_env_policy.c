#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "timezone_env_policy.h"

static void
test_timezone_apply_refreshes_localtime_r(void)
{
	time_t epoch = (time_t)0;
	struct tm local;

	assert(rc_timezone_env_apply(NULL) == EINVAL);
	assert(rc_timezone_env_apply("UTC-9") == 0);
	assert(localtime_r(&epoch, &local) == &local);
	assert(local.tm_hour == 9);

	/* A second update must replace, not reuse, the first libc TZ cache. */
	assert(rc_timezone_env_apply("UTC+5") == 0);
	assert(localtime_r(&epoch, &local) == &local);
	assert(local.tm_hour == 19);
}

static void
test_present_value_is_formatted_exactly(void)
{
	char destination[64] = "unchanged";

	assert(rc_timezone_env_format_status(
		1, 0, "America/Los_Angeles", destination,
		sizeof(destination)) == 0);
	assert(strcmp(destination, "TZ=America/Los_Angeles") == 0);
}

static void
test_missing_key_preserves_legacy_empty_timezone(void)
{
	char destination[16] = "unchanged";

	assert(rc_timezone_env_format_status(
		0, EACCES, NULL, destination, sizeof(destination)) == 0);
	assert(strcmp(destination, "TZ=") == 0);
}

static void
test_backend_error_leaves_destination_untouched(void)
{
	char destination[32] = "keep-existing-value";

	assert(rc_timezone_env_format_status(
		-1, EACCES, NULL, destination, sizeof(destination)) == EACCES);
	assert(strcmp(destination, "keep-existing-value") == 0);
	assert(rc_timezone_env_format_status(
		-1, 0, NULL, destination, sizeof(destination)) == EIO);
	assert(strcmp(destination, "keep-existing-value") == 0);
}

static void
test_invalid_read_results_and_present_null_are_rejected(void)
{
	char destination[32] = "keep-existing-value";

	assert(rc_timezone_env_format_status(
		2, 0, "UTC", destination, sizeof(destination)) == EIO);
	assert(strcmp(destination, "keep-existing-value") == 0);
	assert(rc_timezone_env_format_status(
		1, 0, NULL, destination, sizeof(destination)) == EIO);
	assert(strcmp(destination, "keep-existing-value") == 0);
	assert(rc_timezone_env_format_status(
		0, 0, NULL, NULL, sizeof(destination)) == EINVAL);
}

static void
test_timezone_length_boundary_is_checked_without_truncation(void)
{
	char destination[8] = "retain";
	char exact_fit[8] = "before";

	assert(rc_timezone_env_format_status(
		1, 0, "1234", exact_fit, sizeof(exact_fit)) == 0);
	assert(strcmp(exact_fit, "TZ=1234") == 0);

	assert(rc_timezone_env_format_status(
		1, 0, "12345", destination, sizeof(destination)) == ENAMETOOLONG);
	assert(strcmp(destination, "retain") == 0);
	assert(rc_timezone_env_format_status(
		1, 0, "UTC", destination, 3U) == EINVAL);
	assert(strcmp(destination, "retain") == 0);
}

static void
test_time_conversion_failures_have_deterministic_status(void)
{
	assert(rc_timezone_conversion_status(1, ERANGE) == 0);
	assert(rc_timezone_conversion_status(0, ERANGE) == ERANGE);
	assert(rc_timezone_conversion_status(0, 0) == EOVERFLOW);
}

static void
test_command_result_reports_timezone_error_without_masking_command_failure(void)
{
	assert(rc_timezone_command_result(0, 0) == 0);
	errno = 0;
	assert(rc_timezone_command_result(0, EACCES) == EACCES);
	assert(errno == EACCES);

	/* The operation's own failure remains the useful primary result. */
	errno = EBUSY;
	assert(rc_timezone_command_result(EPERM, EACCES) == EPERM);
	assert(errno == EBUSY);
	assert(rc_timezone_command_result(-1, EACCES) == -1);
}

static void
test_cache_validity_does_not_collide_with_negative_one_offset(void)
{
	assert(rc_timezone_kernel_cache_needs_update(0, 0, -1));
	assert(!rc_timezone_kernel_cache_needs_update(1, -1, -1));
	assert(rc_timezone_kernel_cache_needs_update(1, -1, 0));
}

static unsigned int mock_kernel_update_calls;
static int mock_kernel_update_status;

static int
mock_timezone_kernel_update(void)
{
	++mock_kernel_update_calls;
	return mock_kernel_update_status;
}

static void
test_environment_failure_skips_kernel_timezone_update(void)
{
	mock_kernel_update_calls = 0;
	mock_kernel_update_status = 0;

	assert(rc_timezone_kernel_update_after_env(EACCES,
						   mock_timezone_kernel_update) == EACCES);
	assert(mock_kernel_update_calls == 0);

	assert(rc_timezone_kernel_update_after_env(0,
						   mock_timezone_kernel_update) == 0);
	assert(mock_kernel_update_calls == 1);

	mock_kernel_update_status = EPERM;
	assert(rc_timezone_kernel_update_after_env(0,
						   mock_timezone_kernel_update) == EPERM);
	assert(mock_kernel_update_calls == 2);

	assert(rc_timezone_kernel_update_after_env(0, NULL) == EINVAL);
	assert(mock_kernel_update_calls == 2);
}

static void
test_kernel_timezone_cache_changes_only_after_success(void)
{
	int cached_minuteswest = 60;

	assert(rc_timezone_kernel_cache_status(
		-1, EPERM, -300, &cached_minuteswest) == EPERM);
	assert(cached_minuteswest == 60);
	assert(rc_timezone_kernel_cache_status(
		-1, 0, -300, &cached_minuteswest) == EIO);
	assert(cached_minuteswest == 60);
	assert(rc_timezone_kernel_cache_status(
		0, EACCES, -300, &cached_minuteswest) == 0);
	assert(cached_minuteswest == -300);
	assert(rc_timezone_kernel_cache_status(
		0, 0, 120, NULL) == EINVAL);
}

int
main(void)
{
	test_timezone_apply_refreshes_localtime_r();
	test_present_value_is_formatted_exactly();
	test_missing_key_preserves_legacy_empty_timezone();
	test_backend_error_leaves_destination_untouched();
	test_invalid_read_results_and_present_null_are_rejected();
	test_timezone_length_boundary_is_checked_without_truncation();
	test_time_conversion_failures_have_deterministic_status();
	test_cache_validity_does_not_collide_with_negative_one_offset();
	test_command_result_reports_timezone_error_without_masking_command_failure();
	test_environment_failure_skips_kernel_timezone_update();
	test_kernel_timezone_cache_changes_only_after_success();
	puts("RC timezone environment checked-read policy: PASS");
	return 0;
}
