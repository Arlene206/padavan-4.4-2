#ifndef NETWORKMAP_HTTP_STATUS_POLICY_H
#define NETWORKMAP_HTTP_STATUS_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* Only the HTTP/1.x status prefix is needed to classify a peer. */
#define NETWORKMAP_HTTP_STATUS_PREFIX_LENGTH 13U

/*
 * Read only the bounded HTTP/1.x status-line prefix. 200-399 and 401 mean
 * that an HTTP service is present; other status codes do not.
 */
static inline int
networkmap_http_status_is_supported(const char *response, size_t length)
{
	unsigned int status;

	if (!response || length < 13U)
		return 0;
	if (memcmp(response, "HTTP/1.", 7U) != 0 ||
	    (response[7] != '0' && response[7] != '1') ||
	    response[8] != ' ' ||
	    response[9] < '0' || response[9] > '9' ||
	    response[10] < '0' || response[10] > '9' ||
	    response[11] < '0' || response[11] > '9' ||
	    response[12] != ' ')
		return 0;

	status = (unsigned int)(response[9] - '0') * 100U +
		 (unsigned int)(response[10] - '0') * 10U +
		 (unsigned int)(response[11] - '0');
	return (status >= 200U && status < 400U) || status == 401U;
}

/*
 * Format the complete HTTP discovery request before writing any bytes.
 * snprintf() truncation is an error: a partial request must never be sent.
 */
static inline int
networkmap_http_request_format(char *buffer, size_t capacity,
			       const char *host, size_t *request_length)
{
	int formatted_length;

	if (request_length)
		*request_length = 0U;
	if (!buffer || capacity == 0U || !host || !host[0] || !request_length) {
		errno = EINVAL;
		return -1;
	}

	buffer[0] = '\0';
	formatted_length = snprintf(buffer, capacity,
				    "GET / HTTP/1.1\r\nHost: %s\r\n\r\n",
				    host);
	if (formatted_length < 0) {
		buffer[0] = '\0';
		errno = EIO;
		return -1;
	}
	if ((size_t)formatted_length >= capacity) {
		buffer[0] = '\0';
		errno = ENOSPC;
		return -1;
	}

	*request_length = (size_t)formatted_length;
	return 0;
}


#endif /* NETWORKMAP_HTTP_STATUS_POLICY_H */
