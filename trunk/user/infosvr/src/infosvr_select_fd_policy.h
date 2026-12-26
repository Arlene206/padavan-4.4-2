#ifndef INFOSVR_SELECT_FD_POLICY_H
#define INFOSVR_SELECT_FD_POLICY_H

#include <sys/select.h>

/* fd_set macros are undefined for negative or unrepresentable descriptors. */
static inline int
infosvr_select_fd_valid(int fd)
{
	return fd >= 0 && fd < FD_SETSIZE;
}

#endif /* INFOSVR_SELECT_FD_POLICY_H */
