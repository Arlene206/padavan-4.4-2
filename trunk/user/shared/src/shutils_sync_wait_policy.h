#ifndef SHUTILS_SYNC_WAIT_POLICY_H
#define SHUTILS_SYNC_WAIT_POLICY_H

#include <errno.h>
#include <signal.h>
#include <sys/types.h>

#include "process_io_retry_policy.h"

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

typedef pid_t (*shutils_sync_waitpid_fn)(pid_t, int *, int, void *);

/*
 * A synchronous _eval() owns one exact child while SIGCHLD is blocked.
 * Bound interruptions from unrelated signals so this waiter cannot spin
 * forever; on exhaustion the caller restores the mask and reports EINTR.
 */
static inline pid_t
shutils_sync_waitpid_with_retry(pid_t child_pid, int *status,
				shutils_sync_waitpid_fn wait_child,
				void *context)
{
	unsigned int interruptions = 0;
	pid_t waited;

	if (child_pid <= 0 || !status || !wait_child) {
		errno = EINVAL;
		return (pid_t)-1;
	}

	for (;;) {
		errno = 0;
		waited = wait_child(child_pid, status, 0, context);
		if (waited >= 0)
			return waited;
		if (errno != EINTR)
			return (pid_t)-1;
		if (process_io_retry_interrupted(&interruptions) != 0)
			return (pid_t)-1;
	}
}


typedef pid_t (*shutils_sync_getpgid_fn)(pid_t, void *);
typedef int (*shutils_sync_kill_fn)(pid_t, int, void *);

/*
 * A synchronous _eval() child runs in a private session when it is the
 * process-group leader. If unrelated signals exhaust the bounded wait budget,
 * terminate that group; if it is not a leader, signal only the exact child.
 * Collect the exact child before restoring SIGCHLD when possible. If repeated
 * interruptions exhaust the bounded cleanup wait, return EINTR so the caller
 * can restore SIGCHLD and let PID 1's normal reaper collect the child.
 */
static inline int
shutils_sync_wait_cancel_child_with_ops(
	pid_t child_pid, int *status,
	shutils_sync_getpgid_fn get_process_group,
	shutils_sync_kill_fn signal_process,
	shutils_sync_waitpid_fn wait_child, void *context)
{
	int saved_errno, group_error, signal_error, wait_error;
	pid_t process_group, signal_target, waited;

	if (child_pid <= 0 || !status || !get_process_group ||
	    !signal_process || !wait_child) {
		errno = EINVAL;
		return EINVAL;
	}

	saved_errno = errno;
	errno = 0;
	process_group = get_process_group(child_pid, context);
	group_error = errno;
	if (process_group == child_pid)
		signal_target = -child_pid;
	else if (process_group < 0 && group_error == ESRCH)
		signal_target = 0;
	else
		signal_target = child_pid;

	if (signal_target != 0) {
		errno = 0;
		if (signal_process(signal_target, SIGKILL, context) < 0) {
			signal_error = errno > 0 ? errno : EIO;
			if (signal_error != ESRCH) {
				errno = signal_error;
				return signal_error;
			}
		}
	}

	/*
	 * SIGKILL has already been sent. Keep exact-child collection bounded as
	 * well: if unrelated signals keep interrupting waitpid(), return EINTR
	 * so the caller can restore SIGCHLD and let PID 1's normal reaper finish.
	 */
	{
		unsigned int interruptions = 0;

		for (;;) {
			errno = 0;
			waited = wait_child(child_pid, status, 0, context);
			if (waited == child_pid || (waited < 0 && errno == ECHILD)) {
				errno = saved_errno;
				return 0;
			}
			if (waited < 0 && errno == EINTR &&
			    process_io_retry_interrupted(&interruptions) == 0)
				continue;
			wait_error = errno > 0 ? errno : EIO;
			errno = wait_error;
			return wait_error;
		}
	}
}

#endif
