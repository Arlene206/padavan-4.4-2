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

#endif /* START_STOP_DAEMON_EXEC_POLICY_H */
