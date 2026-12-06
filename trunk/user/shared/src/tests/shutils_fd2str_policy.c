#include <assert.h>
#include <stdio.h>

#include "shutils_fd2str_policy.h"

static void
test_short_positive_read_is_not_eof(void)
{
	assert(shutils_fd2str_read_finished(1) == 0);
	assert(shutils_fd2str_read_finished(7) == 0);
	assert(shutils_fd2str_read_finished(-1) == 0);
}

static void
test_zero_read_is_eof(void)
{
	assert(shutils_fd2str_read_finished(0) == 1);
}

int
main(void)
{
	test_short_positive_read_is_not_eof();
	test_zero_read_is_eof();
	puts("fd2str short-read continuation policy: PASS");
	return 0;
}
