#ifndef HTTPD_SELECT_FD_POLICY_H
#define HTTPD_SELECT_FD_POLICY_H

#include <sys/select.h>

/* fd_set operations are undefined for descriptors outside this interval. */
static inline int
httpd_select_fd_valid(int fd)
{
	return fd >= 0 && fd < FD_SETSIZE;
}

#endif /* HTTPD_SELECT_FD_POLICY_H */
