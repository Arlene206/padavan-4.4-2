#ifndef NETWORKMAP_SOCKET_TIMEOUT_POLICY_H
#define NETWORKMAP_SOCKET_TIMEOUT_POLICY_H

#include <errno.h>
#include <sys/socket.h>
#include <sys/types.h>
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

typedef ssize_t (*networkmap_socket_send_function)(
	int socket_fd, const void *buffer, size_t length, int flags);

/*
 * TCP send() may accept only part of a request. Never read a response until
 * every request byte has been accepted by the socket; propagate EINTR and
 * other errors so the caller can abort this discovery probe.
 */
static inline int
networkmap_socket_send_all_with(
	networkmap_socket_send_function sender, int socket_fd,
	const void *buffer, size_t length, int flags)
{
	const unsigned char *cursor = (const unsigned char *)buffer;
	size_t remaining = length;

	if (!sender || socket_fd < 0 || (!buffer && length != 0U)) {
		errno = EINVAL;
		return -1;
	}

	while (remaining > 0U) {
		ssize_t sent = sender(socket_fd, cursor, remaining, flags);

		if (sent < 0)
			return -1;
		if (sent == 0) {
			errno = EPIPE;
			return -1;
		}
		if ((size_t)sent > remaining) {
			errno = EIO;
			return -1;
		}

		cursor += (size_t)sent;
		remaining -= (size_t)sent;
	}

	return 0;
}

#endif
