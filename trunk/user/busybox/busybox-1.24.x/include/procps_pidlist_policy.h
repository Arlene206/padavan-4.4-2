#ifndef PROCPS_PIDLIST_POLICY_H
#define PROCPS_PIDLIST_POLICY_H

#include <sys/types.h>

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
