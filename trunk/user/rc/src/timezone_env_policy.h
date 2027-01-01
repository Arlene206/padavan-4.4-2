#ifndef TIMEZONE_ENV_POLICY_H
#define TIMEZONE_ENV_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

/*
 * Format the TZ environment assignment from nvram_get_checked()'s
 * tri-state result. Missing keys retain the legacy empty-TZ behavior;
 * backend errors and overlong values leave the destination untouched.
 */
static inline int
rc_timezone_env_format_status(int read_result, int read_errno,
                              const char *time_zone, char *destination,
                              size_t destination_size)
{
	const char *value;
	size_t value_length;

	if (!destination || destination_size < 4U)
		return EINVAL;
	if (read_result < 0)
		return read_errno > 0 ? read_errno : EIO;
	if (read_result > 1)
		return EIO;

	if (read_result == 0)
		value = "";
	else {
		if (!time_zone)
			return EIO;
		value = time_zone;
	}

	value_length = strlen(value);
	if (value_length > destination_size - 4U)
		return ENAMETOOLONG;

	memcpy(destination, "TZ=", 3U);
	memcpy(destination + 3U, value, value_length + 1U);
	return 0;
}

/*
 * setenv() changes the process environment, but portable callers must
 * explicitly refresh the C library timezone state before localtime_r().
 * Keep the update and refresh together so a failed setenv preserves the
 * previously active timezone.
 */
static inline int
rc_timezone_env_apply(const char *time_zone)
{
	if (!time_zone)
		return EINVAL;
	if (setenv("TZ", time_zone, 1) != 0)
		return errno > 0 ? errno : EIO;
	tzset();
	return 0;
}

/*
 * Do not derive a kernel timezone from stale inherited libc state when the
 * configured TZ could not be read or applied. The previous kernel offset is
 * left untouched until the process environment is known to match NVRAM.
 */
typedef int (*rc_timezone_kernel_update_fn)(void);

static inline int
rc_timezone_kernel_update_after_env(int environment_status,
                                    rc_timezone_kernel_update_fn update_kernel)
{
	if (environment_status != 0)
		return environment_status;
	if (!update_kernel)
		return EINVAL;
	return update_kernel();
}

/*
 * Update the cached kernel timezone only after settimeofday succeeds. A
 * failed syscall must leave the previous cache value intact so a later
 * notification can retry the same requested offset.
 */
static inline int
rc_timezone_kernel_cache_status(int syscall_status, int saved_errno,
                                int requested_minuteswest,
                                int *cached_minuteswest)
{
	if (!cached_minuteswest)
		return EINVAL;
	if (syscall_status != 0)
		return saved_errno > 0 ? saved_errno : EIO;

	*cached_minuteswest = requested_minuteswest;
	return 0;
}

/* Normalize failed libc time conversions without trusting stale errno. */
static inline int
rc_timezone_conversion_status(int conversion_succeeded, int saved_errno)
{
	if (conversion_succeeded)
		return 0;
	return saved_errno > 0 ? saved_errno : EOVERFLOW;
}

/*
 * A numeric offset alone cannot represent whether the kernel cache has ever
 * been initialized: -1 is a valid timezone offset. Track validity separately.
 */
static inline int
rc_timezone_kernel_cache_needs_update(int cache_valid, int cached_minuteswest,
                                      int requested_minuteswest)
{
	return !cache_valid || cached_minuteswest != requested_minuteswest;
}

/*
 * RC command dispatch must expose a failed timezone setup to its caller,
 * without hiding a more specific failure from the command itself.
 */
static inline int
rc_timezone_command_result(int command_status, int timezone_status)
{
	if (command_status != 0)
		return command_status;
	if (timezone_status != 0) {
		errno = timezone_status;
		return timezone_status;
	}
	return 0;
}

#endif /* TIMEZONE_ENV_POLICY_H */
