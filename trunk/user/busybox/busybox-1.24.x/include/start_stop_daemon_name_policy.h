#ifndef START_STOP_DAEMON_NAME_POLICY_H
#define START_STOP_DAEMON_NAME_POLICY_H

#include <errno.h>
#include <string.h>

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
