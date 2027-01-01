#include <stdio.h>
#include <errno.h>
#include "wireless_guest_schedule_policy.h"
#define CHECK(c) do { if (!(c)) { \
	fprintf(stderr, "CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #c); \
	return 1; } } while (0)

static int test_schedule_value_copy_is_bounded(void)
{
	char date[8];
	char time[9];

	CHECK(wireless_guest_schedule_value_copy_status(
		"0111110", date, sizeof(date)) == 0);
	CHECK(strcmp(date, "0111110") == 0);
	CHECK(wireless_guest_schedule_value_copy_status(
		"09001700", time, sizeof(time)) == 0);
	CHECK(strcmp(time, "09001700") == 0);

	CHECK(wireless_guest_schedule_value_copy_status(
		"01111101", date, sizeof(date)) == EOVERFLOW);
	CHECK(date[0] == '\0');
	CHECK(wireless_guest_schedule_value_copy_status(
		"090017001", time, sizeof(time)) == EOVERFLOW);
	CHECK(time[0] == '\0');

	CHECK(wireless_guest_schedule_value_copy_status(
		NULL, date, sizeof(date)) == EINVAL);
	CHECK(wireless_guest_schedule_value_copy_status(
		"0111110", NULL, sizeof(date)) == EINVAL);
	CHECK(wireless_guest_schedule_value_copy_status(
		"0111110", date, 0U) == EINVAL);
	return 0;
}

static int test_legacy_defaults(void)
{
	CHECK(wireless_guest_schedule_time_allowed("", "", "", 2, 12, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed("1111111", "00002359", "00002359", 0, 23, 59) == 1);
	CHECK(wireless_guest_schedule_time_allowed(NULL, "09001700", "10001100", 1, 12, 0) == 1);
	return 0;
}
static int test_weekday_and_weekend_windows(void)
{
	const char *weekdays = "0111110";
	const char *weekends = "1000001";
	CHECK(wireless_guest_schedule_time_allowed(weekdays, "09001700", "10001100", 1, 9, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed(weekdays, "09001700", "10001100", 1, 17, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed(weekdays, "09001700", "10001100", 1, 8, 59) == 0);
	CHECK(wireless_guest_schedule_time_allowed(weekdays, "09001700", "10001100", 6, 10, 30) == 0);
	CHECK(wireless_guest_schedule_time_allowed(weekends, "09001700", "10001100", 6, 10, 30) == 1);
	CHECK(wireless_guest_schedule_time_allowed(weekends, "09001700", "10001100", 0, 9, 59) == 0);
	CHECK(wireless_guest_schedule_time_allowed(weekends, "09001700", "10001100", 0, 10, 0) == 1);
	return 0;
}
static int test_weekday_overnight_window(void)
{
	const char *weekdays = "0111110";
	CHECK(wireless_guest_schedule_time_allowed(weekdays, "22000200", "10001100", 2, 23, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed(weekdays, "22000200", "10001100", 3, 0, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed(weekdays, "22000200", "10001100", 3, 2, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed(weekdays, "22000200", "10001100", 3, 2, 1) == 0);
	return 0;
}
static int test_weekend_and_week_boundary_overnight(void)
{
	CHECK(wireless_guest_schedule_time_allowed("1000001", "09001700", "22000200", 6, 23, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed("1000001", "09001700", "22000200", 0, 1, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed("1100000", "09001700", "22000200", 0, 23, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed("1100000", "09001700", "22000200", 1, 1, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed("0000011", "22000200", "10001100", 6, 1, 0) == 1);
	return 0;
}
static int test_cross_day_uses_previous_days_window(void)
{
	/* Friday's weekday overnight window remains active early Saturday. */
	CHECK(wireless_guest_schedule_time_allowed(
		"0000010", "22000200", "10001100", 6, 1, 0) == 1);
	/* Saturday's weekend overnight window remains active early Sunday. */
	CHECK(wireless_guest_schedule_time_allowed(
		"0000001", "09001700", "22000200", 0, 1, 0) == 1);
	/* Sunday's weekend overnight window remains active early Monday. */
	CHECK(wireless_guest_schedule_time_allowed(
		"1000000", "09001700", "22000200", 1, 1, 0) == 1);
	/* Sunday daytime must not inherit Monday's weekday overnight end. */
	CHECK(wireless_guest_schedule_time_allowed(
		"1100000", "22000200", "10001100", 1, 1, 0) == 0);
	/* Friday daytime must not inherit Saturday's weekend overnight end. */
	CHECK(wireless_guest_schedule_time_allowed(
		"0000011", "09001700", "22000200", 6, 1, 0) == 0);
	/* A Saturday window must not enable the guest before its start. */
	CHECK(wireless_guest_schedule_time_allowed(
		"0000001", "09001700", "22000200", 6, 1, 0) == 0);
	return 0;
}

static int test_malformed_values_keep_legacy_unrestricted_default(void)
{
	CHECK(wireless_guest_schedule_time_allowed("01x1110", "09001700", "10001100", 1, 12, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed("0111110", "09a01700", "10001100", 1, 12, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed("0111110", "24001700", "10001100", 1, 12, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed("0111110", "09601700", "10001100", 1, 12, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed("0111110", "09001700", "24001100", 1, 12, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed("0111110", "09001700", "10001160", 1, 12, 0) == 1);
	CHECK(wireless_guest_schedule_time_allowed("0111110", "09001700", "1000x100", 1, 12, 0) == 1);
	return 0;
}
static int
test_enabled_schedule_requires_complete_configuration(void)
{
	CHECK(wireless_guest_schedule_config_status(
		"0111110", "09001700", "10001100") == 0);
	CHECK(wireless_guest_schedule_config_status(
		"0000000", "09001700", "10001100") == 0);

	/* A missing or empty NVRAM field is not an unrestricted schedule. */
	CHECK(wireless_guest_schedule_config_status(
		NULL, "09001700", "10001100") == EINVAL);
	CHECK(wireless_guest_schedule_config_status(
		"0111110", "", "10001100") == EINVAL);
	CHECK(wireless_guest_schedule_config_status(
		"0111110", "09001700", NULL) == EINVAL);

	/* Malformed selectors and out-of-range clock fields fail closed. */
	CHECK(wireless_guest_schedule_config_status(
		"01x1110", "09001700", "10001100") == EINVAL);
	CHECK(wireless_guest_schedule_config_status(
		"0111110", "24001700", "10001100") == EINVAL);
	CHECK(wireless_guest_schedule_config_status(
		"0111110", "09001700", "10001160") == EINVAL);

	/* The compatibility helper retains its historical permissive fallback. */
	CHECK(wireless_guest_schedule_time_allowed(
		NULL, "09001700", "10001100", 1, 12, 0) == 1);
	return 0;
}

static int test_band_schedule_key_mapping(void)
{
	const char *enabled_key = NULL, *date_key = NULL;
	const char *weekday_key = NULL, *weekend_key = NULL;
	CHECK(wireless_guest_schedule_band_keys(0, &enabled_key, &date_key, &weekday_key, &weekend_key) == 0);
	CHECK(strcmp(enabled_key, "rt_guest_enable") == 0);
	CHECK(strcmp(date_key, "rt_guest_date_x") == 0);
	CHECK(strcmp(weekday_key, "rt_guest_time_x") == 0);
	CHECK(strcmp(weekend_key, "rt_guest_time2_x") == 0);
	CHECK(wireless_guest_schedule_band_keys(1, &enabled_key, &date_key, &weekday_key, &weekend_key) == 0);
	CHECK(strcmp(enabled_key, "wl_guest_enable") == 0);
	CHECK(strcmp(date_key, "wl_guest_date_x") == 0);
	CHECK(strcmp(weekday_key, "wl_guest_time_x") == 0);
	CHECK(strcmp(weekend_key, "wl_guest_time2_x") == 0);
	CHECK(wireless_guest_schedule_band_keys(2, &enabled_key, &date_key, &weekday_key, &weekend_key) == EINVAL);
	CHECK(wireless_guest_schedule_band_keys(0, NULL, &date_key, &weekday_key, &weekend_key) == EINVAL);
	CHECK(wireless_guest_schedule_band_keys(0, &enabled_key, NULL, &weekday_key, &weekend_key) == EINVAL);
	CHECK(wireless_guest_schedule_band_keys(0, &enabled_key, &date_key, NULL, &weekend_key) == EINVAL);
	CHECK(wireless_guest_schedule_band_keys(0, &enabled_key, &date_key, &weekday_key, NULL) == EINVAL);
	return 0;
}

static int test_checked_status_is_fail_closed(void)
{
	int allowed = 1;
	CHECK(wireless_guest_schedule_resolve(EIO, 0, 0, 1, &allowed) == EIO);
	CHECK(allowed == 0);
	CHECK(wireless_guest_schedule_resolve(0, 0, EACCES, 1, &allowed) == 0);
	CHECK(allowed == 0);
	CHECK(wireless_guest_schedule_resolve(0, 1, EACCES, 1, &allowed) == EACCES);
	CHECK(allowed == 0);
	CHECK(wireless_guest_schedule_resolve(0, 1, 0, 1, &allowed) == 0);
	CHECK(allowed == 1);
	CHECK(wireless_guest_schedule_resolve(0, 1, 0, 0, &allowed) == 0);
	CHECK(allowed == 0);
	CHECK(wireless_guest_schedule_resolve(0, 1, 0, 1, NULL) == EINVAL);
	return 0;
}
static int
test_legacy_snapshot_errors_fail_closed(void)
{
	/* A failed checked read must not be interpreted as a missing schedule. */
	CHECK(wireless_guest_schedule_compat_resolve(EIO, 1) == 0);
	CHECK(wireless_guest_schedule_compat_resolve(EACCES, 1) == 0);
	CHECK(wireless_guest_schedule_compat_resolve(ENODATA, 1) == 0);
	CHECK(wireless_guest_schedule_compat_resolve(0, 1) == 1);
	CHECK(wireless_guest_schedule_compat_resolve(0, 0) == 0);
	return 0;
}

int main(void)
{
	CHECK(test_band_schedule_key_mapping() == 0);
	CHECK(test_schedule_value_copy_is_bounded() == 0);
	CHECK(test_legacy_defaults() == 0);
	CHECK(test_weekday_and_weekend_windows() == 0);
	CHECK(test_weekday_overnight_window() == 0);
	CHECK(test_weekend_and_week_boundary_overnight() == 0);
	CHECK(test_cross_day_uses_previous_days_window() == 0);
	CHECK(test_malformed_values_keep_legacy_unrestricted_default() == 0);
	CHECK(test_enabled_schedule_requires_complete_configuration() == 0);
	CHECK(test_checked_status_is_fail_closed() == 0);
	CHECK(test_legacy_snapshot_errors_fail_closed() == 0);
	puts("checked wireless guest schedule policy: PASS");
	return 0;
}
