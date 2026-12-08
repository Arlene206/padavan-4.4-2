#ifndef SHUTILS_WAITFOR_FD_POLICY_H
#define SHUTILS_WAITFOR_FD_POLICY_H

#include <errno.h>
#include <sys/select.h>

/*
 * FD_SET() is only defined for descriptors in [0, FD_SETSIZE). Reject
 * invalid descriptors before touching fd_set or computing select's nfds.
 * Preserve errno for valid descriptors.
 */
static inline int
shutils_waitfor_fd_is_valid(int fd)
{
	if (fd < 0 || fd >= FD_SETSIZE) {
		errno = EINVAL;
		return 0;
	}
	return 1;
}

#endif /* SHUTILS_WAITFOR_FD_POLICY_H */
