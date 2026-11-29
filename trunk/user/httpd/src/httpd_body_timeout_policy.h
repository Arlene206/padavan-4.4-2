#ifndef HTTPD_BODY_TIMEOUT_POLICY_H
#define HTTPD_BODY_TIMEOUT_POLICY_H

#include <errno.h>
#include <sys/socket.h>
#include <sys/time.h>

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

#endif /* HTTPD_BODY_TIMEOUT_POLICY_H */
