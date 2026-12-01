#include <errno.h>
#include <limits.h>
#include <stdio.h>

#include "shutils_waitfor_fd_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "check failed at %s:%d: %s (errno=%d)\\n", \
			__FILE__, __LINE__, #condition, errno); \
		return 1; \
	} \
} while (0)

static int
test_valid_descriptor_boundaries(void)
{
	errno = EINTR;
	CHECK(shutils_waitfor_fd_is_valid(0));
	CHECK(errno == EINTR);
	CHECK(shutils_waitfor_fd_is_valid(FD_SETSIZE - 1));
	CHECK(errno == EINTR);
	return 0;
}

static int
test_rejects_out_of_range_descriptors(void)
{
	errno = 0;
	CHECK(!shutils_waitfor_fd_is_valid(-1));
	CHECK(errno == EINVAL);
	errno = 0;
	CHECK(!shutils_waitfor_fd_is_valid(FD_SETSIZE));
	CHECK(errno == EINVAL);
	errno = 0;
	CHECK(!shutils_waitfor_fd_is_valid(INT_MAX));
	CHECK(errno == EINVAL);
	return 0;
}

int
main(void)
{
	CHECK(test_valid_descriptor_boundaries() == 0);
	CHECK(test_rejects_out_of_range_descriptors() == 0);
	return 0;
}
