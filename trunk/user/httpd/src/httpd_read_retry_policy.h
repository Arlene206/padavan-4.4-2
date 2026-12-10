#ifndef HTTPD_READ_RETRY_POLICY_H
#define HTTPD_READ_RETRY_POLICY_H

#include <errno.h>
#include <stddef.h>

#define HTTPD_READ_MAX_EINTR_RETRIES 8U

/* Retry only zero-progress interrupted reads; successful bytes reset the budget. */
static inline int
httpd_read_retry_should_retry(size_t bytes_read, int read_errno,
                              unsigned int *interruptions)
{
	if (!interruptions)
		return 0;
	if (bytes_read > 0) {
		*interruptions = 0;
		return 0;
	}
	if (read_errno != EINTR ||
	    *interruptions >= HTTPD_READ_MAX_EINTR_RETRIES)
		return 0;
	++*interruptions;
	return 1;
}

#endif /* HTTPD_READ_RETRY_POLICY_H */
