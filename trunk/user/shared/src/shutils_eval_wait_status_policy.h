#ifndef PADAVAN_SHUTILS_EVAL_WAIT_STATUS_POLICY_H
#define PADAVAN_SHUTILS_EVAL_WAIT_STATUS_POLICY_H

#include <errno.h>
#include <sys/wait.h>

/*
 * _eval() returns a command exit code only when the child exits normally.
 * A child terminated by a signal has no exit code; never leak its encoded
 * waitpid status as though it were an errno (for example SIGTERM == 15).
 */
static inline int
shutils_eval_wait_status_result(int wait_status)
{
	if (WIFEXITED(wait_status)) {
		/* A normal child exit carries an exit code, never an errno. */
		errno = 0;
		return WEXITSTATUS(wait_status);
	}

	errno = EIO;
	return EIO;
}

#endif /* PADAVAN_SHUTILS_EVAL_WAIT_STATUS_POLICY_H */
