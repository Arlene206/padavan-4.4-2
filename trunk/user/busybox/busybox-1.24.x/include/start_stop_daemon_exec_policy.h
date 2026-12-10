#ifndef START_STOP_DAEMON_EXEC_POLICY_H
#define START_STOP_DAEMON_EXEC_POLICY_H

#include <errno.h>
#include <string.h>

/* PID start_time survives execve(); require two stable executable-link reads. */
static inline int
start_stop_daemon_exec_path_snapshot_result(const char *first_path,
                                            const char *verified_path,
                                            const char *expected_path)
{
	if (!first_path || !verified_path || !expected_path) {
		errno = EINVAL;
		return -1;
	}
	if (strcmp(first_path, verified_path) != 0) {
		errno = EAGAIN;
		return -1;
	}
	errno = 0;
	return strcmp(verified_path, expected_path) == 0 ? 1 : 0;
}

/*
 * /proc/PID/cmdline is read into a buffer sized to the expected argv[0],
 * including its terminating NUL. Reaching that byte count is not sufficient:
 * argv[0] may be longer, and a forced terminator would turn a matching prefix
 * into a false positive. Only a NUL exactly at the expected boundary proves
 * an exact argv[0] match.
 */
static inline int
start_stop_daemon_exec_cmdline_snapshot_result(const char *cmdline,
                                               size_t bytes,
                                               size_t expected_size,
                                               const char *expected_path)
{
	const char *terminator;

	if (!cmdline || !expected_path || expected_size == 0 ||
	    expected_size != strlen(expected_path) + 1U) {
		errno = EINVAL;
		return -1;
	}
	if (bytes > expected_size) {
		errno = EOVERFLOW;
		return -1;
	}
	if (bytes == 0) {
		errno = 0;
		return 0;
	}
	terminator = (const char *)memchr(cmdline, '\0', bytes);
	if (!terminator) {
		if (bytes < expected_size) {
			/* A short unterminated read cannot prove a non-match. */
			errno = EAGAIN;
			return -1;
		}
		/* The first argument extends beyond the expected path. */
		errno = 0;
		return 0;
	}
	if ((size_t)(terminator - cmdline) != expected_size - 1U) {
		errno = 0;
		return 0;
	}
	errno = 0;
	return memcmp(cmdline, expected_path, expected_size) == 0 ? 1 : 0;
}

#endif /* START_STOP_DAEMON_EXEC_POLICY_H */
