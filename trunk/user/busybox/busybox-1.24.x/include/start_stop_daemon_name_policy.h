#ifndef START_STOP_DAEMON_NAME_POLICY_H
#define START_STOP_DAEMON_NAME_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

/*
 * Linux task comm stores at most max_comm_length bytes. A full-width
 * observation cannot distinguish an exact max-length name from a longer
 * name truncated by the kernel. If the requested name is also full width, classify it as UNKNOWN instead of ABSENT. Other readable comm strings, including definite length mismatches, remain valid snapshots and must be compared only after the second read to detect an execve() transition.
 */
static inline int
start_stop_daemon_name_comm_length_result(size_t observed_length,
                                          size_t expected_length,
                                          size_t max_comm_length)
{
	if (max_comm_length == 0 || observed_length > max_comm_length) {
		errno = EPROTO;
		return -1;
	}
	if (observed_length == max_comm_length &&
	    expected_length == max_comm_length) {
		errno = EOVERFLOW;
		return -1;
	}
	errno = 0;
	return 1;
}

/* PID start_time survives execve(); do not trust a name read that changes. */
static inline int
start_stop_daemon_name_snapshot_result(const char *first_name,
                                       const char *verified_name,
                                       const char *expected_name)
{
	if (!first_name || !verified_name || !expected_name) {
		errno = EINVAL;
		return -1;
	}
	if (strcmp(first_name, verified_name) != 0) {
		errno = EAGAIN;
		return -1;
	}
	errno = 0;
	return strcmp(verified_name, expected_name) == 0 ? 1 : 0;
}

#endif /* START_STOP_DAEMON_NAME_POLICY_H */
