#ifndef START_STOP_DAEMON_PID_POLICY_H
#define START_STOP_DAEMON_PID_POLICY_H
#include <errno.h>

static inline int start_stop_daemon_pid_metadata_result(int error)
{
	if (error == 0)
		return 1;
	if (error == ENOENT || error == ESRCH)
		return 0;
	return -1;
}

static inline int start_stop_daemon_pid_generation_result(int status, int error)
{
	if (status > 0) {
		errno = 0;
		return 1;
	}
	if (status == 0 ||
	    (status == -1 &&
	     (error == EAGAIN || error == ENOENT || error == ESRCH))) {
		errno = 0;
		return 0;
	}
	errno = error ? error : EIO;
	return -1;
}
#endif
