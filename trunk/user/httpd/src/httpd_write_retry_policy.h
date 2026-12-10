#ifndef HTTPD_WRITE_RETRY_POLICY_H
#define HTTPD_WRITE_RETRY_POLICY_H

#include <errno.h>
#include <stddef.h>

#define HTTPD_WRITE_MAX_EINTR_RETRIES 8U

/*
 * Retry only zero-progress interrupted writes. Any positive progress resets
 * the consecutive-interruption budget, even when stdio reports an error flag.
 */
static inline int
httpd_write_retry_should_retry(size_t bytes_written, int write_errno,
                               unsigned int *interruptions)
{
	if (!interruptions)
		return 0;
	if (bytes_written > 0) {
		*interruptions = 0;
		return 0;
	}
	if (write_errno != EINTR ||
	    *interruptions >= HTTPD_WRITE_MAX_EINTR_RETRIES)
		return 0;
	++*interruptions;
	return 1;
}

#endif /* HTTPD_WRITE_RETRY_POLICY_H */
