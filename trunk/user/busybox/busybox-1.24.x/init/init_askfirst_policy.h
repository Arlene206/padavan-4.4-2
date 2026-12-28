#ifndef PADAVAN_BUSYBOX_INIT_ASKFIRST_POLICY_H
#define PADAVAN_BUSYBOX_INIT_ASKFIRST_POLICY_H

#include <errno.h>
#include <poll.h>

/*
 * Wait for console readability without changing O_NONBLOCK. After fork(),
 * F_SETFL would modify the parent's shared open-file description as well.
 */
static inline int
init_askfirst_wait_for_input(int fd)
{
	struct pollfd pfd;
	int result;

	pfd.fd = fd;
	pfd.events = POLLIN;
	pfd.revents = 0;
	do {
		result = poll(&pfd, 1, -1);
	} while (result < 0 && errno == EINTR);
	if (result < 0)
		return -1;
	if (pfd.revents & POLLNVAL) {
		errno = EBADF;
		return -1;
	}
	if (pfd.revents & POLLERR) {
		errno = EIO;
		return -1;
	}
	if (!(pfd.revents & (POLLIN | POLLHUP))) {
		errno = EIO;
		return -1;
	}
	return 0;
}

#endif /* PADAVAN_BUSYBOX_INIT_ASKFIRST_POLICY_H */
