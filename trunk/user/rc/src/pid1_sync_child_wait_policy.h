#ifndef PADAVAN_PID1_SYNC_CHILD_WAIT_POLICY_H
#define PADAVAN_PID1_SYNC_CHILD_WAIT_POLICY_H

#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>

struct pid1_sync_child_wait_ops {
	pid_t (*waitpid_fn)(pid_t pid, int *status, int options, void *context);
	int (*backoff_fn)(void *context);
	int (*shutdown_pending_fn)(void *context);
	int (*queued_work_pending_fn)(void *context);
	void (*record_reaped_fn)(void *context, pid_t pid);
	void (*record_reap_pending_fn)(void *context);
	void (*report_wait_error_fn)(void *context, int error);
	void (*report_backoff_error_fn)(void *context, int error);
};

/*
 * Poll while bounded sleep backoff succeeds. If that sleep is repeatedly
 * interrupted, switch to blocking waitpid for this exact child instead of
 * spinning on WNOHANG. Other backoff errors return to PID 1 with a pending
 * reap pass, just like unexpected waitpid errors, so a failed sleep cannot
 * strand the main event loop in a blocking wait.
 */
static inline int
pid1_sync_child_wait_with(
	pid_t child_pid, const struct pid1_sync_child_wait_ops *ops, void *context)
{
	int blocking_wait = 0;

	if (child_pid <= 0 || !ops || !ops->waitpid_fn || !ops->backoff_fn ||
	    !ops->shutdown_pending_fn || !ops->queued_work_pending_fn ||
	    !ops->record_reaped_fn ||
	    !ops->record_reap_pending_fn || !ops->report_wait_error_fn ||
	    !ops->report_backoff_error_fn) {
		errno = EINVAL;
		return -1;
	}

	for (;;) {
		pid_t waited_pid;
		int wait_error;
		int backoff_status;
		int backoff_error;

		errno = 0;
		waited_pid = ops->waitpid_fn(
			child_pid, NULL, blocking_wait ? 0 : WNOHANG, context);
		wait_error = errno;

		if (waited_pid == child_pid ||
		    (waited_pid < 0 && wait_error == ECHILD)) {
			ops->record_reaped_fn(context, child_pid);
			return 0;
		}

		if (ops->shutdown_pending_fn(context)) {
			ops->record_reap_pending_fn(context);
			errno = EINTR;
			return -1;
		}
		/*
		 * Keep PID 1 responsive when a signal handler queued ordinary work
		 * while this synchronous console-child wait was in progress.
		 */
		if (ops->queued_work_pending_fn(context)) {
			ops->record_reap_pending_fn(context);
			errno = EINTR;
			return -1;
		}

		if (!blocking_wait &&
		    (waited_pid == 0 || (waited_pid < 0 && wait_error == EINTR))) {
			errno = 0;
			backoff_status = ops->backoff_fn(context);
			if (backoff_status != 0) {
				backoff_error = errno > 0 ? errno :
					(backoff_status > 0 ? backoff_status : EIO);
				ops->report_backoff_error_fn(context, backoff_error);
				/*
				 * The failed backoff may have consumed the shutdown
				 * signal. Preserve shutdown instead of blocking here.
				 */
				if (ops->shutdown_pending_fn(context)) {
					ops->record_reap_pending_fn(context);
					errno = EINTR;
					return -1;
				}
				if (ops->queued_work_pending_fn(context)) {
					ops->record_reap_pending_fn(context);
					errno = EINTR;
					return -1;
				}
				if (backoff_error != EINTR) {
					ops->record_reap_pending_fn(context);
					errno = backoff_error;
					return -1;
				}
				blocking_wait = 1;
			}
			continue;
		}

		if (blocking_wait && waited_pid < 0 && wait_error == EINTR)
			continue;

		wait_error = waited_pid < 0 ?
			(wait_error > 0 ? wait_error : EIO) : EIO;
		ops->report_wait_error_fn(context, wait_error);
		/*
		 * Only an empty poll or EINTR is safe to retry. Once waitpid
		 * reports another error, return to PID 1 so the child stays
		 * tracked and the main loop can continue servicing other work.
		 */
		ops->record_reap_pending_fn(context);
		errno = wait_error;
		return -1;
	}
}

#endif /* PADAVAN_PID1_SYNC_CHILD_WAIT_POLICY_H */
