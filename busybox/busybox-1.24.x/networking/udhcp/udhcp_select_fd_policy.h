#ifndef UDHCP_SELECT_FD_POLICY_H
#define UDHCP_SELECT_FD_POLICY_H

/*
 * fd_set is a fixed-size bit array. FD_SET/FD_ISSET outside this range
 * accesses memory beyond the set and can corrupt a caller's stack.
 */
static inline int udhcp_select_fd_fits_set(int fd, int fd_set_size)
{
	return fd >= 0 && fd_set_size > 0 && fd < fd_set_size;
}

/* udhcp_sp_fd_set always watches the signal pipe and may watch one extra fd. */
static inline int
udhcp_select_fd_pair_fits_set(int signal_fd, int extra_fd, int fd_set_size)
{
	return udhcp_select_fd_fits_set(signal_fd, fd_set_size) &&
	       (extra_fd < 0 || udhcp_select_fd_fits_set(extra_fd, fd_set_size));
}

#endif /* UDHCP_SELECT_FD_POLICY_H */
