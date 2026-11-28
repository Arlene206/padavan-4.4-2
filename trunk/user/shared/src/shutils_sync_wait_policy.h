#ifndef SHUTILS_SYNC_WAIT_POLICY_H
#define SHUTILS_SYNC_WAIT_POLICY_H

#include <errno.h>
#include <signal.h>

typedef int (*shutils_sync_wait_sigprocmask_fn)(int, const sigset_t *,
						sigset_t *);

/*
 * Synchronous _eval() owns the child PID it waits for. Block SIGCHLD before
 * fork so PID 1's catch-all reaper cannot collect that child first.
 */
static inline int
shutils_sync_wait_block_sigchld(sigset_t *previous_mask,
				shutils_sync_wait_sigprocmask_fn change_mask)
{
	sigset_t blocked;
	int saved_errno;
	int operation_error;

	if (!previous_mask || !change_mask) {
		errno = EINVAL;
		return EINVAL;
	}

	saved_errno = errno;
	errno = 0;
	if (sigemptyset(&blocked) < 0) {
		operation_error = errno > 0 ? errno : EIO;
		errno = operation_error;
		return operation_error;
	}
	errno = 0;
	if (sigaddset(&blocked, SIGCHLD) < 0) {
		operation_error = errno > 0 ? errno : EIO;
		errno = operation_error;
		return operation_error;
	}
	errno = 0;
	if (change_mask(SIG_BLOCK, &blocked, previous_mask) < 0) {
		operation_error = errno > 0 ? errno : EIO;
		errno = operation_error;
		return operation_error;
	}

	errno = saved_errno;
	return 0;
}

/* Restore the caller's complete prior mask after the exact child is reaped. */
static inline int
shutils_sync_wait_restore_mask(const sigset_t *previous_mask,
			       shutils_sync_wait_sigprocmask_fn change_mask)
{
	int saved_errno;
	int operation_error;

	if (!previous_mask || !change_mask) {
		errno = EINVAL;
		return EINVAL;
	}

	saved_errno = errno;
	errno = 0;
	if (change_mask(SIG_SETMASK, previous_mask, NULL) < 0) {
		operation_error = errno > 0 ? errno : EIO;
		errno = operation_error;
		return operation_error;
	}

	errno = saved_errno;
	return 0;
}

#endif
