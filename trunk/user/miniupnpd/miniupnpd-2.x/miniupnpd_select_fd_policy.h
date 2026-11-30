#ifndef MINIUPNPD_SELECT_FD_POLICY_H
#define MINIUPNPD_SELECT_FD_POLICY_H

#include <errno.h>
#include <sys/select.h>

static inline int
miniupnpd_select_fd_is_valid(int fd)
{
	return fd >= 0 && fd < FD_SETSIZE;
}

static inline int
miniupnpd_select_fd_add(fd_set *set, int fd, int *max_fd)
{
	if (set == 0 || max_fd == 0 || fd < 0) {
		errno = EINVAL;
		return -1;
	}
	if (fd >= FD_SETSIZE) {
		errno = ERANGE;
		return -1;
	}
	FD_SET(fd, set);
	if (fd > *max_fd)
		*max_fd = fd;
	return 0;
}

static inline int
miniupnpd_select_fd_is_set(const fd_set *set, int fd)
{
	return set != 0 && miniupnpd_select_fd_is_valid(fd) &&
	       FD_ISSET(fd, set);
}

#endif
