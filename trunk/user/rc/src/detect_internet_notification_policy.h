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

/*
 * A missing monitor is a normal no-op during teardown. Other identity or
 * signalling failures must be visible to lifecycle callers that are about
 * to dismantle an interface while the monitor may still be active.
 */
static inline int
detect_internet_pause_error(int operation_status, int operation_errno)
{
	if (operation_status == 0 ||
	    operation_errno == ENOENT || operation_errno == ESRCH)
		return 0;
	return detect_internet_operation_error(operation_status, operation_errno);
}

/* Keep the queue-specific name for existing event submission callsites. */
static inline int
detect_internet_notification_error(int queue_status, int queue_errno)
{
	return detect_internet_operation_error(queue_status, queue_errno);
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
