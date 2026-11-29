#ifndef NETWORKMAP_HTTP_STATUS_POLICY_H
#define NETWORKMAP_HTTP_STATUS_POLICY_H

#include <stddef.h>
#include <string.h>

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

#endif /* NETWORKMAP_HTTP_STATUS_POLICY_H */
