#ifndef RC_CHILD_SIGNAL_RESET_POLICY_H
#define RC_CHILD_SIGNAL_RESET_POLICY_H

#include <errno.h>
#include <signal.h>
#include <string.h>

/*
 * PID 1 forks asynchronous workers while its event-loop wait mask is active.
 * A child inherits that blocked mask even though caught dispositions are
 * reset by exec. Restore defaults and unblock signals before entering a shell.
 *
 * EINVAL is expected for libc-reserved signal numbers and is skipped. Any
 * other failure aborts child startup so shutdown signals cannot stay blocked.
 * Return a positive errno-style status and preserve errno on success.
 */
static inline int
rc_child_signal_reset_status(void)
{
	int saved_errno = errno;
	int signal_number;
	int status;
	struct sigaction action;
	sigset_t empty_mask;

	memset(&action, 0, sizeof(action));
	action.sa_handler = SIG_DFL;
	if (sigemptyset(&action.sa_mask) < 0) {
		status = errno > 0 ? errno : EIO;
		errno = status;
		return status;
	}

	for (signal_number = 1; signal_number < _NSIG; ++signal_number) {
		if (signal_number == SIGKILL || signal_number == SIGSTOP)
			continue;

		errno = 0;
		if (sigaction(signal_number, &action, NULL) < 0) {
			if (errno == EINVAL)
				continue;
			status = errno > 0 ? errno : EIO;
			errno = status;
			return status;
		}
	}

	errno = 0;
	if (sigemptyset(&empty_mask) < 0) {
		status = errno > 0 ? errno : EIO;
		errno = status;
		return status;
	}

	errno = 0;
	if (sigprocmask(SIG_SETMASK, &empty_mask, NULL) < 0) {
		status = errno > 0 ? errno : EIO;
		errno = status;
		return status;
	}

	errno = saved_errno;
	return 0;
}

#endif
