#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "time_zone_mapping_policy.h"

static void
expect_mapping(const char *input, const char *expected)
{
	char mapped[64] = "unchanged";

	assert(shutils_time_zone_x_map(1, 0, input, mapped,
				       sizeof(mapped)) == 0);
	assert(strcmp(mapped, expected) == 0);
}

static void
test_legacy_special_mappings_are_preserved(void)
{
	expect_mapping("JST", "UCT-9");
	expect_mapping("CST-9.30CDT", "UCT-9:30");
	expect_mapping("MET-1METDST", "CET-1CEST,M3.5.0,M10.5.0/3");
	expect_mapping("EST5EDT_suffix", "EST5EDT,M3.2.0,M11.1.0");
	expect_mapping("NZST-12NZDT", "NZST-12NZDT");
}

static void
test_missing_key_keeps_legacy_empty_value(void)
{
	char mapped[16] = "unchanged";

	assert(shutils_time_zone_x_map(0, EACCES, NULL, mapped,
				       sizeof(mapped)) == 0);
	assert(strcmp(mapped, "") == 0);
}

static void
test_read_and_argument_failures_preserve_destination(void)
{
	char mapped[32] = "keep-existing-value";

	assert(shutils_time_zone_x_map(-1, EACCES, NULL, mapped,
				       sizeof(mapped)) == EACCES);
	assert(strcmp(mapped, "keep-existing-value") == 0);
	assert(shutils_time_zone_x_map(-1, 0, NULL, mapped,
				       sizeof(mapped)) == EIO);
	assert(strcmp(mapped, "keep-existing-value") == 0);
	assert(shutils_time_zone_x_map(2, 0, "UTC", mapped,
				       sizeof(mapped)) == EIO);
	assert(shutils_time_zone_x_map(1, 0, NULL, mapped,
				       sizeof(mapped)) == EIO);
	assert(strcmp(mapped, "keep-existing-value") == 0);
	assert(shutils_time_zone_x_map(0, 0, NULL, NULL, 1U) == EINVAL);
	assert(shutils_time_zone_x_map(0, 0, NULL, mapped, 0U) == EINVAL);
}

static void
test_overlong_and_small_destination_are_not_truncated(void)
{
	char overlong[33];
	char mapped[32] = "keep-existing-value";
	char small[4] = "old";

	memset(overlong, 'X', sizeof(overlong) - 1U);
	overlong[sizeof(overlong) - 1U] = '\0';
	assert(shutils_time_zone_x_map(1, 0, overlong, mapped,
				       sizeof(mapped)) == ENAMETOOLONG);
	assert(strcmp(mapped, "keep-existing-value") == 0);
	assert(shutils_time_zone_x_map(1, 0, "America/Los_Angeles",
				       small, sizeof(small)) == ENAMETOOLONG);
	assert(strcmp(small, "old") == 0);
}

int
main(void)
{
	test_legacy_special_mappings_are_preserved();
	test_missing_key_keeps_legacy_empty_value();
	test_read_and_argument_failures_preserve_destination();
	test_overlong_and_small_destination_are_not_truncated();
	puts("Shared timezone mapping checked-read policy: PASS");
	return 0;
}
