#ifndef HTTPD_BODY_TIMEOUT_POLICY_H
#define HTTPD_BODY_TIMEOUT_POLICY_H

#include <errno.h>
#include <sys/socket.h>
#include <sys/time.h>

#define HTTPD_BODY_TIMEOUT_GRACE_SECONDS 30U
#define HTTPD_BODY_TIMEOUT_MIN_RATE_BYTES_PER_SECOND 32768U
#define HTTPD_BODY_TIMEOUT_MAX_CONTENT_LENGTH 50000000U
#define HTTPD_BODY_TIMEOUT_MAX_SECONDS 600U

/*
 * Give legitimate uploads a 30-second setup/latency allowance plus time at a
 * minimum sustained rate of 32 KiB/s. This is an absolute request deadline;
 * SO_RCVTIMEO separately handles an idle peer.
 */
static inline unsigned int
httpd_request_body_timeout_seconds(unsigned int content_length)
{
	unsigned int transfer_seconds;

	if (content_length > HTTPD_BODY_TIMEOUT_MAX_CONTENT_LENGTH) {
		errno = EFBIG;
		return 0U;
	}
	transfer_seconds = content_length /
		HTTPD_BODY_TIMEOUT_MIN_RATE_BYTES_PER_SECOND;
	if (content_length % HTTPD_BODY_TIMEOUT_MIN_RATE_BYTES_PER_SECOND)
		++transfer_seconds;
	if (transfer_seconds >
	    HTTPD_BODY_TIMEOUT_MAX_SECONDS - HTTPD_BODY_TIMEOUT_GRACE_SECONDS)
		return HTTPD_BODY_TIMEOUT_MAX_SECONDS;
	return HTTPD_BODY_TIMEOUT_GRACE_SECONDS + transfer_seconds;
}

typedef int (*httpd_body_timeout_setsockopt_fn)(
	int fd, int level, int option, const void *value, socklen_t value_length);

/*
 * A request body may block in fread()/fgetc(). Only enter POST consumers after
 * the accepted socket has a positive SO_RCVTIMEO. A successful call is the
 * postcondition; a failed or errno-less setter must never be treated as safe.
 */
static inline int
httpd_request_body_timeout_apply(int fd, const struct timeval *timeout,
				 httpd_body_timeout_setsockopt_fn set_option)
{
	if (fd < 0 || !timeout || !set_option ||
	    timeout->tv_sec < 0 || timeout->tv_usec < 0 ||
	    timeout->tv_usec >= 1000000L ||
	    (timeout->tv_sec == 0 && timeout->tv_usec == 0)) {
		errno = EINVAL;
		return -1;
	}

	if (set_option(fd, SOL_SOCKET, SO_RCVTIMEO, timeout,
		       (socklen_t)sizeof(*timeout)) != 0) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}

	return 0;
}

/*
 * The single-threaded server blocks in both request-body reads and response
 * writes. Do not queue a client unless both idle timeouts were installed.
 * The caller closes the socket on any failure, so partial option application
 * cannot leave a live connection with only half of the I/O contract.
 */
static inline int
httpd_socket_io_timeouts_apply(
	int fd, const struct timeval *receive_timeout,
	const struct timeval *send_timeout,
	httpd_body_timeout_setsockopt_fn set_option)
{
	if (fd < 0 || !receive_timeout || !send_timeout || !set_option ||
	    receive_timeout->tv_sec < 0 || receive_timeout->tv_usec < 0 ||
	    receive_timeout->tv_usec >= 1000000L ||
	    (receive_timeout->tv_sec == 0 && receive_timeout->tv_usec == 0) ||
	    send_timeout->tv_sec < 0 || send_timeout->tv_usec < 0 ||
	    send_timeout->tv_usec >= 1000000L ||
	    (send_timeout->tv_sec == 0 && send_timeout->tv_usec == 0)) {
		errno = EINVAL;
		return -1;
	}

	if (set_option(fd, SOL_SOCKET, SO_RCVTIMEO, receive_timeout,
		       (socklen_t)sizeof(*receive_timeout)) != 0) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}
	if (set_option(fd, SOL_SOCKET, SO_SNDTIMEO, send_timeout,
		       (socklen_t)sizeof(*send_timeout)) != 0) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}

	return 0;
}

#endif /* HTTPD_BODY_TIMEOUT_POLICY_H */
