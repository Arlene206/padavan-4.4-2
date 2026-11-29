#ifndef NETWORKMAP_SOCKET_TIMEOUT_POLICY_H
#define NETWORKMAP_SOCKET_TIMEOUT_POLICY_H

#include <errno.h>
#include <sys/socket.h>
#include <sys/time.h>

typedef int (*networkmap_socket_option_setter)(
	int socket_fd, int level, int option, const void *option_value,
	socklen_t option_length);

/* Never let discovery sockets silently fall back to indefinitely blocking I/O. */
static inline int
networkmap_socket_set_timeout_option_with(
	networkmap_socket_option_setter setter, int socket_fd, int option,
	const struct timeval *timeout)
{
	int option_status, saved_errno;

	if (!setter || socket_fd < 0 || !timeout ||
	    timeout->tv_sec < 0 || timeout->tv_usec < 0 ||
	    timeout->tv_usec >= 1000000 ||
	    (timeout->tv_sec == 0 && timeout->tv_usec == 0)) {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	option_status = setter(socket_fd, SOL_SOCKET, option, timeout,
			       (socklen_t)sizeof(*timeout));
	saved_errno = errno;
	if (option_status == 0)
		return 0;

	errno = saved_errno > 0 ? saved_errno : EIO;
	return -1;
}

static inline int
networkmap_socket_set_timeouts_with(
	networkmap_socket_option_setter setter, int socket_fd,
	const struct timeval *timeout)
{
	if (networkmap_socket_set_timeout_option_with(
		    setter, socket_fd, SO_SNDTIMEO, timeout) < 0)
		return -1;

	return networkmap_socket_set_timeout_option_with(
		setter, socket_fd, SO_RCVTIMEO, timeout);
}

#endif
