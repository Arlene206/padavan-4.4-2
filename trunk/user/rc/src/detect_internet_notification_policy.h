#ifndef DETECT_INTERNET_NOTIFICATION_POLICY_H
#define DETECT_INTERNET_NOTIFICATION_POLICY_H

#include <errno.h>

/*
 * Normalize status/errno pairs from the launcher, PID-file signal and event
 * queue APIs. A zero status always wins; otherwise prefer errno, then a
 * positive status, and finally EIO for an opaque negative failure.
 */
static inline int
detect_internet_operation_error(int operation_status, int operation_errno)
{
	if (operation_status == 0)
		return 0;
	if (operation_errno > 0)
		return operation_errno;
	if (operation_status > 0)
		return operation_status;
	return EIO;
}

/* A procfs-visible daemon may not have published its validated PID file yet. */
static inline int
detect_internet_pidfile_signal_retry_required(int operation_status,
					      int operation_errno)
{
	return operation_status != 0 && operation_errno == ENOENT;
}

typedef int (*detect_internet_pidfile_signal_fn)(void *context,
						 int signal_number);
typedef int (*detect_internet_pidfile_ready_wait_fn)(void *context);

/*
 * Keep the PID-file publication retry atomic at the policy boundary so host
 * tests exercise the same signal/wait/re-signal sequence used by the daemon.
 * Only ENOENT is retryable; all other failures retain their original errno.
 */
static inline int
detect_internet_signal_with_readiness_retry(
	int signal_number, detect_internet_pidfile_signal_fn signal,
	detect_internet_pidfile_ready_wait_fn wait, void *context)
{
	int status, saved_errno;

	if (!signal || !wait) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	status = signal(context, signal_number);
	saved_errno = errno;
	if (detect_internet_pidfile_signal_retry_required(status, saved_errno)) {
		errno = 0;
		status = wait(context);
		if (status == 0) {
			errno = 0;
			status = signal(context, signal_number);
			saved_errno = errno;
		} else {
			saved_errno = errno > 0 ? errno :
				(status > 0 ? status : EIO);
		}
	}
	errno = saved_errno;
	return status;
}

/*
 * The caller may skip signalling only after process inventory confirms ABSENT.
 * Once RUNNING was observed, even ENOENT/ESRCH must remain visible: a failed
 * readiness wait cannot be mistaken for proof that teardown is safe.
 */
static inline int
detect_internet_pause_error(int operation_status, int operation_errno)
{
	return detect_internet_operation_error(operation_status, operation_errno);
}

/* Keep the queue-specific name for existing event submission callsites. */
static inline int
detect_internet_notification_error(int queue_status, int queue_errno)
{
	return detect_internet_operation_error(queue_status, queue_errno);
}

/* A failed resume-state reset must be retried before the long probe delay. */
static inline unsigned long
detect_internet_resume_delay_seconds(int reset_status, int delay_seconds)
{
	if (reset_status != 0 || delay_seconds < 1)
		return 1UL;
	return (unsigned long)delay_seconds;
}

/* Retry one-shot action delivery independently of the normal probe cadence. */
static inline unsigned long
detect_internet_notification_next_period(unsigned long normal_period,
					 int publish_status,
					 int action_retry_pending)
{
	if (publish_status != 0 || action_retry_pending)
		return 1UL;
	return normal_period;
}

#endif /* DETECT_INTERNET_NOTIFICATION_POLICY_H */
