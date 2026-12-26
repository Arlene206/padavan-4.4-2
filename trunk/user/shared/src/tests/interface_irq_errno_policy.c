#include "interface_irq_errno_policy.h"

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
	int saved_errno;

	/* Model close() overwriting the original ioctl/copy error. */
	saved_errno = EINVAL;
	errno = EBADF;
	errno = interface_irq_errno_after_close(-1, saved_errno);
	CHECK(errno == EINVAL);

	saved_errno = ENODEV;
	errno = EIO;
	errno = interface_irq_errno_after_close(-1, saved_errno);
	CHECK(errno == ENODEV);

	CHECK(interface_irq_errno_after_close(-1, 0) == EIO);
	CHECK(interface_irq_errno_after_close(-1, -EINVAL) == EIO);

	/* A probe must not reuse an unrelated positive errno from its caller. */
	CHECK(interface_probe_ioctl_errno_status(0, EACCES) == 0);
	CHECK(interface_probe_ioctl_errno_status(-1, EACCES) == EACCES);
	CHECK(interface_probe_ioctl_errno_status(-1, 0) == EIO);
	CHECK(interface_probe_ioctl_errno_status(-1, -EINVAL) == EIO);
	errno = ENODEV;
	errno = 0; /* the production call sites clear errno before issuing ioctl */
	CHECK(interface_probe_ioctl_errno_status(-1, errno) == EIO);

	/* IRQ zero is valid, and successful reads do not publish stale errno. */
	CHECK(interface_irq_errno_after_close(0, EBADF) == 0);
	CHECK(interface_irq_errno_after_close(17, EACCES) == 0);

	puts("interface IRQ primary-errno preservation policy: PASS");
	return 0;
}
