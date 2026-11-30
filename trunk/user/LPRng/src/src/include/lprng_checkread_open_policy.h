#ifndef LPRNG_CHECKREAD_OPEN_POLICY_H
#define LPRNG_CHECKREAD_OPEN_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

/*
 * Checkread accepts regular files only. Open nonblocking initially so a
 * substituted FIFO cannot stall the privileged LPD process before fstat().
 */
static int
lprng_checkread_open_nonblocking(const char *path)
{
	if (!path) {
		errno = EINVAL;
		return -1;
	}

	return open(path, O_RDONLY | O_NOCTTY | O_NONBLOCK, 0);
}

/* Restore the historical blocking-read behavior after Checkread() validates
 * that the opened descriptor refers to a regular file.
 */
static int
lprng_checkread_restore_blocking(int fd)
{
	int flags = fcntl(fd, F_GETFL, 0);

	if (flags < 0)
		return -1;
	if (!(flags & O_NONBLOCK))
		return 0;

	return fcntl(fd, F_SETFL, flags & ~O_NONBLOCK);
}

#endif /* LPRNG_CHECKREAD_OPEN_POLICY_H */
