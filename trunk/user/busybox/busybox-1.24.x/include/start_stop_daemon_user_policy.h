#ifndef START_STOP_DAEMON_USER_POLICY_H
#define START_STOP_DAEMON_USER_POLICY_H

#include <errno.h>
#include <sys/types.h>

/* UID credentials can change without changing a process PID generation. */
static inline int
start_stop_daemon_user_snapshot_result(uid_t first_uid, uid_t verified_uid,
                                       uid_t expected_uid)
{
	if (first_uid != verified_uid) {
		errno = EAGAIN;
		return -1;
	}
	errno = 0;
	return verified_uid == expected_uid ? 1 : 0;
}

#endif /* START_STOP_DAEMON_USER_POLICY_H */
