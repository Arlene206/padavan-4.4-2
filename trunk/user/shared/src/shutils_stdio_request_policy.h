#ifndef SHUTILS_STDIO_REQUEST_POLICY_H
#define SHUTILS_STDIO_REQUEST_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>

/*
 * safe_fread/safe_fwrite return int. Validate the item count and total byte
 * span before pointer arithmetic or stream I/O, and preserve zero-length
 * stdio semantics without clearing stream error indicators.
 */
static inline int
shutils_stdio_request_status(const void *buffer, size_t size, size_t nmemb,
                             const void *stream)
{
	if (!stream)
		return EINVAL;
	if (size == 0U || nmemb == 0U)
		return 0;
	if (!buffer)
		return EINVAL;
	if (nmemb > (size_t)INT_MAX)
		return EOVERFLOW;
	if (size > (size_t)-1 / nmemb)
		return EOVERFLOW;
	return 0;
}

#endif /* SHUTILS_STDIO_REQUEST_POLICY_H */
