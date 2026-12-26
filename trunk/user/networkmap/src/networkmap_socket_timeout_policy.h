#ifndef NETWORKMAP_SOCKET_TIMEOUT_POLICY_H
#define NETWORKMAP_SOCKET_TIMEOUT_POLICY_H

#include <errno.h>
#include <sys/select.h>
#include <fcntl.h>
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

/*
 * UDP discovery requests are atomic datagrams. Retry only interrupted sends;
 * a short positive result is not a complete request and must not be followed
 * by a receive that waits for a response to a truncated command.
 */
#define NETWORKMAP_SOCKET_SENDTO_MAX_EINTR_RETRIES 8U

typedef ssize_t (*networkmap_socket_sendto_function)(
	int socket_fd, const void *buffer, size_t length, int flags,
	const struct sockaddr *address, socklen_t address_length);

static inline int
networkmap_socket_sendto_exact_with(
	networkmap_socket_sendto_function sender, int socket_fd,
	const void *buffer, size_t length,
	const struct sockaddr *address, socklen_t address_length)
{
	unsigned int interruptions = 0;

	if (!sender || socket_fd < 0 || !buffer || length == 0U ||
	    ((address == NULL) != (address_length == 0U))) {
		errno = EINVAL;
		return -1;
	}

	for (;;) {
		ssize_t sent = sender(socket_fd, buffer, length, 0,
				     address, address_length);

		if (sent >= 0) {
			if ((size_t)sent == length)
				return 0;
			errno = EIO;
			return -1;
		}
		if (errno == EINTR &&
		    interruptions < NETWORKMAP_SOCKET_SENDTO_MAX_EINTR_RETRIES) {
			++interruptions;
			continue;
		}
		if (errno <= 0)
			errno = EIO;
		return -1;
	}
}

static inline int
networkmap_socket_sendto_exact(int socket_fd, const void *buffer,
			       size_t length,
			       const struct sockaddr *address,
			       socklen_t address_length)
{
	return networkmap_socket_sendto_exact_with(
		sendto, socket_fd, buffer, length, address, address_length);
}

#define NETWORKMAP_CONNECT_MAX_TIMEOUT_SECONDS 5U

typedef int (*networkmap_socket_fcntl_function)(int, int, ...);
typedef int (*networkmap_socket_connect_function)(
	int, const struct sockaddr *, socklen_t);
typedef int (*networkmap_socket_select_function)(
	int, fd_set *, fd_set *, fd_set *, struct timeval *);
typedef int (*networkmap_socket_getsockopt_function)(
	int, int, int, void *, socklen_t *);

static inline int
networkmap_socket_connect_with_timeout(
	int socket_fd, const struct sockaddr *address, socklen_t address_length,
	const struct timeval *timeout,
	networkmap_socket_fcntl_function fcntl_call,
	networkmap_socket_connect_function connect_call,
	networkmap_socket_select_function select_call,
	networkmap_socket_getsockopt_function getsockopt_call)
{
	int original_flags, status, saved_errno = 0, socket_error = 0;
	socklen_t error_length;
	fd_set write_fds;
	struct timeval wait_timeout;

	if (socket_fd < 0 || socket_fd >= FD_SETSIZE ||
	    !address || address_length == 0 || !timeout ||
	    timeout->tv_sec < 0 ||
	    timeout->tv_sec > (time_t)NETWORKMAP_CONNECT_MAX_TIMEOUT_SECONDS ||
	    timeout->tv_usec < 0 || timeout->tv_usec >= 1000000 ||
	    (timeout->tv_sec == 0 && timeout->tv_usec == 0) ||
	    !fcntl_call || !connect_call || !select_call || !getsockopt_call) {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	original_flags = fcntl_call(socket_fd, F_GETFL, 0);
	if (original_flags < 0) {
		errno = errno > 0 ? errno : EIO;
		return -1;
	}

	if (fcntl_call(socket_fd, F_SETFL, original_flags | O_NONBLOCK) < 0) {
		errno = errno > 0 ? errno : EIO;
		return -1;
	}

	status = connect_call(socket_fd, address, address_length);
	if (status == 0)
		goto restore_flags;

	saved_errno = errno > 0 ? errno : EIO;
	if (saved_errno != EINPROGRESS && saved_errno != EALREADY &&
	    saved_errno != EAGAIN && saved_errno != EWOULDBLOCK)
		goto restore_flags_with_error;

	FD_ZERO(&write_fds);
	FD_SET(socket_fd, &write_fds);
	wait_timeout = *timeout;
	status = select_call(socket_fd + 1, NULL, &write_fds, NULL,
			     &wait_timeout);
	if (status < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		goto restore_flags_with_error;
	}
	if (status == 0) {
		saved_errno = ETIMEDOUT;
		goto restore_flags_with_error;
	}
	if (!FD_ISSET(socket_fd, &write_fds)) {
		saved_errno = EIO;
		goto restore_flags_with_error;
	}

	error_length = (socklen_t)sizeof(socket_error);
	errno = 0;
	if (getsockopt_call(socket_fd, SOL_SOCKET, SO_ERROR,
			    &socket_error, &error_length) < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		goto restore_flags_with_error;
	}
	if (error_length != (socklen_t)sizeof(socket_error)) {
		saved_errno = EIO;
		goto restore_flags_with_error;
	}
	if (socket_error != 0) {
		saved_errno = socket_error;
		goto restore_flags_with_error;
	}

restore_flags:
	if (fcntl_call(socket_fd, F_SETFL, original_flags) < 0) {
		errno = errno > 0 ? errno : EIO;
		return -1;
	}
	return 0;

restore_flags_with_error:
	(void)fcntl_call(socket_fd, F_SETFL, original_flags);
	errno = saved_errno > 0 ? saved_errno : EIO;
	return -1;
}

#endif
