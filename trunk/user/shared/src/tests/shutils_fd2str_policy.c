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

static void
test_allocation_errno_is_preserved(void)
{
	assert(shutils_fd2str_allocation_errno(ENOMEM) == ENOMEM);
	assert(shutils_fd2str_allocation_errno(EAGAIN) == EAGAIN);
	assert(shutils_fd2str_allocation_errno(0) == ENOMEM);
}

int
main(void)
{
	test_short_positive_read_is_not_eof();
	test_zero_read_is_eof();
	test_allocation_errno_is_preserved();
	puts("fd2str short-read and allocation-error policy: PASS");
	return 0;
}
