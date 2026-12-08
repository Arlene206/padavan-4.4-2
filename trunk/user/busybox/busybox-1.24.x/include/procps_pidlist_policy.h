#ifndef PROCPS_PIDLIST_POLICY_H
#define PROCPS_PIDLIST_POLICY_H

#include <errno.h>
#include <sys/types.h>

enum procps_pid_generation_decision {
	PROCPS_PID_GENERATION_ERROR = -1,
	PROCPS_PID_GENERATION_SKIP = 0,
	PROCPS_PID_GENERATION_SIGNAL = 1
};

static inline enum procps_pid_generation_decision
procps_pid_generation_decide(int status, int error)
{
	if (status > 0) {
		errno = 0;
		return PROCPS_PID_GENERATION_SIGNAL;
	}
	if (status == 0 ||
	    (status == -1 &&
	     (error == EAGAIN || error == ENOENT || error == ESRCH))) {
		errno = 0;
		return PROCPS_PID_GENERATION_SKIP;
	}
	errno = error ? error : EIO;
	return PROCPS_PID_GENERATION_ERROR;
}

enum procps_pidlist_result {
	PROCPS_PIDLIST_SCAN_ERROR = -1,
	PROCPS_PIDLIST_EMPTY = 0,
	PROCPS_PIDLIST_FOUND = 1
};

/* A NULL list means the procfs scan was incomplete, not that no process matched. */
static inline enum procps_pidlist_result
procps_pidlist_result(const pid_t *pid_list)
{
	if (!pid_list)
		return PROCPS_PIDLIST_SCAN_ERROR;
	return pid_list[0] == 0 ? PROCPS_PIDLIST_EMPTY : PROCPS_PIDLIST_FOUND;
}

#endif /* PROCPS_PIDLIST_POLICY_H */
