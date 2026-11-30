#include <assert.h>
#include <stdio.h>

#include "lpd_printer_fd_policy.h"

static void
test_negative_descriptor_is_invalid(void)
{
	assert(!lpd_printer_fd_is_valid(-1));
	assert(!lpd_printer_fd_is_valid(-2));
}

static void
test_descriptor_zero_is_valid(void)
{
	assert(lpd_printer_fd_is_valid(0));
}

static void
test_positive_descriptor_is_valid(void)
{
	assert(lpd_printer_fd_is_valid(1));
	assert(lpd_printer_fd_is_valid(17));
}

int
main(void)
{
	test_negative_descriptor_is_invalid();
	test_descriptor_zero_is_valid();
	test_positive_descriptor_is_valid();
	puts("LPR printer descriptor validity policy: PASS");
	return 0;
}
