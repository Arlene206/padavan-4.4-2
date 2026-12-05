#ifndef PADAVAN_NVRAM_CHECKED_GET_OUTPUT_POLICY_H
#define PADAVAN_NVRAM_CHECKED_GET_OUTPUT_POLICY_H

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

#endif /* PADAVAN_NVRAM_CHECKED_GET_OUTPUT_POLICY_H */
