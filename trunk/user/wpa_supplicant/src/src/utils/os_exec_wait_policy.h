#ifndef WPA_OS_EXEC_WAIT_POLICY_H
#define WPA_OS_EXEC_WAIT_POLICY_H

#include <errno.h>
#include <sys/types.h>

typedef pid_t (*wpa_os_exec_waitpid_fn)(pid_t pid, int *status, int options);

/*
 * Honor os_exec(wait_completion=1): do not return until this exact child has
 * been reaped. EINTR is transient; all other failures must reach the caller.
 */
static inline int
wpa_os_exec_wait_for_child(pid_t child_pid, int *child_status,
                           wpa_os_exec_waitpid_fn wait_for_child)
{
	pid_t result;

	if (child_pid <= 0 || child_status == NULL || wait_for_child == NULL) {
		errno = EINVAL;
		return -1;
	}

	for (;;) {
		errno = 0;
		result = wait_for_child(child_pid, child_status, 0);
		if (result == child_pid) {
			errno = 0;
			return 0;
		}
		if (result < 0 && errno == EINTR)
			continue;
		if (result < 0 && errno > 0)
			return -1;
		errno = result == 0 ? ECHILD : EIO;
		return -1;
	}
}

#endif /* WPA_OS_EXEC_WAIT_POLICY_H */
