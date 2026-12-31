#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "procps_smaps_policy.h"

static void
test_complete_and_fragmented_lines(void)
{
	const char complete[] = "7f000000-7f001000 rw-p 00000000 00:00 0\n";
	const char fragment[] = "7f000000-7f001000 rw-p 00000000 00:00 0";

	assert(!procps_smaps_line_needs_drain(
		complete, sizeof(complete) - 1U));
	assert(procps_smaps_line_needs_drain(
		fragment, sizeof(fragment) - 1U));
	assert(!procps_smaps_line_needs_drain(NULL, 0U));
}

static void
test_skips_four_bounded_header_fields(void)
{
	char header[] = "r-xp 00000000 08:01 12345 /lib/example.so";
	char *name = procps_smaps_skip_fields(
		header, strlen(header), 4U);

	assert(name != NULL);
	assert(strcmp(name, "/lib/example.so") == 0);
}

static void
test_rejects_short_or_unterminated_field_regions(void)
{
	char short_header[] = "r-xp 00000000 08:01";
	char no_nul[] = {
		'r', 'w', '-', 'p', ' ', '0', '0', '0', '0',
		' ', '0', '0', ':', '0', '1'
	};

	assert(procps_smaps_skip_fields(
		short_header, strlen(short_header), 4U) == NULL);
	assert(procps_smaps_skip_fields(
		no_nul, sizeof(no_nul), 4U) == NULL);
	assert(procps_smaps_skip_fields(
		no_nul, sizeof(no_nul), 0U) == no_nul);
}

int
main(void)
{
	test_complete_and_fragmented_lines();
	test_skips_four_bounded_header_fields();
	test_rejects_short_or_unterminated_field_regions();
	puts("BusyBox procps smaps line-boundary policy regression: PASS");
	return 0;
}
