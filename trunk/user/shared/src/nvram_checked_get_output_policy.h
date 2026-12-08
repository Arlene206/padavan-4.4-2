#ifndef PADAVAN_NVRAM_CHECKED_GET_OUTPUT_POLICY_H
#define PADAVAN_NVRAM_CHECKED_GET_OUTPUT_POLICY_H

#include <stddef.h>

/*
 * A successful ioctl can still become an API failure when releasing the
 * shared-userland lock fails. Never expose the cache pointer on an error
 * return: callers must not accidentally consume a value from a failed read.
 */
static inline int
nvram_checked_get_output_status(int status, char **value)
{
	if (status < 0 && value)
		*value = 0;
	return status;
}


/*
 * GETALL buffers may contain a previous snapshot or a partial ioctl result.
 * Wipe the caller-provided capacity on any error, including lock failures.
 */
static inline int
nvram_getall_output_status(int status, char *buffer, int capacity)
{
	volatile unsigned char *cursor;
	size_t remaining;

	if (status < 0 && buffer && capacity > 0) {
		cursor = (volatile unsigned char *)buffer;
		remaining = (size_t)capacity;
		while (remaining > 0) {
			*cursor++ = 0;
			--remaining;
		}
	}
	return status;
}

#endif /* PADAVAN_NVRAM_CHECKED_GET_OUTPUT_POLICY_H */
