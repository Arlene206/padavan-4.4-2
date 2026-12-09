#ifndef START_STOP_DAEMON_STOP_POLICY_H
#define START_STOP_DAEMON_STOP_POLICY_H

#include <errno.h>

enum {
	START_STOP_DAEMON_STOP_ERROR = -2,
	START_STOP_DAEMON_STOP_NO_MATCH = -1
};

/* ESRCH is a benign procfs race; other signal errors invalidate the stop. */
static inline int
start_stop_daemon_stop_record_error(int first_error, int signal_error)
{
	if (signal_error == ESRCH)
		return first_error;
	if (first_error != 0)
		return first_error;
	return signal_error ? signal_error : EIO;
}

/* A partial set of successful signals is still a failed stop operation. */
static inline int
start_stop_daemon_stop_result(int signalled, int first_error)
{
	if (first_error != 0) {
		errno = first_error;
		return START_STOP_DAEMON_STOP_ERROR;
	}
	errno = 0;
	return signalled;
}

/* --oknodo ignores only the no-match outcome, never an operational error. */
static inline int
start_stop_daemon_stop_exit_status(int stop_result, int oknodo)
{
	if (stop_result == START_STOP_DAEMON_STOP_ERROR)
		return 1;
	return oknodo ? 0 : stop_result <= 0;
}

#endif /* START_STOP_DAEMON_STOP_POLICY_H */
