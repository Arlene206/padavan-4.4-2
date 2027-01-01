#include <errno.h>
#include <stdio.h>

#include "../flash_mtd_errno_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "FAIL: %s:%d: %s\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

int
main(void)
{
	CHECK(flash_mtd_errno_after_cleanup(EPERM) == EPERM);
	CHECK(flash_mtd_errno_after_cleanup(EACCES) == EACCES);
	CHECK(flash_mtd_errno_after_cleanup(0) == EIO);
	CHECK(flash_mtd_errno_after_cleanup(-EINVAL) == EIO);
	puts("flash MTD ioctl errno cleanup policy: PASS");
	return 0;
}
