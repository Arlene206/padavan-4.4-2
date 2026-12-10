#include "netutils_errno_cleanup_policy.h"

#include <errno.h>
#include <stdio.h>

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "FAIL %s:%d: %s\\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

int
main(void)
{
	errno = EBADF;
	errno = netutils_errno_after_close(-1, EINVAL);
	CHECK(errno == EINVAL);

	errno = EIO;
	errno = netutils_errno_after_close(-1, ENODEV);
	CHECK(errno == ENODEV);
	errno = EBADF;
	errno = netutils_errno_after_close(-1, ENAMETOOLONG);
	CHECK(errno == ENAMETOOLONG);

	CHECK(netutils_errno_after_close(-1, 0) == EIO);
	CHECK(netutils_errno_after_close(-1, -EINVAL) == EIO);
	CHECK(netutils_errno_after_close(0, EBADF) == 0);
	CHECK(netutils_errno_after_close(1, EACCES) == 0);

	CHECK(netutils_errno_status_after_close(0, EBADF) == 0);
	CHECK(netutils_errno_status_after_close(ENODEV, EBADF) == ENODEV);
	CHECK(netutils_errno_status_after_close(EACCES, 0) == EACCES);
	CHECK(netutils_errno_status_after_close(-1, EINVAL) == EINVAL);
	CHECK(netutils_errno_status_after_close(-1, 0) == EIO);
	CHECK(netutils_errno_status_after_close(EIO, 0) == EIO);

	puts("netutils descriptor-cleanup errno policy: PASS");
	return 0;
}
