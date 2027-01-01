#ifndef GPIO_BTN_DAEMON_POLICY_H
#define GPIO_BTN_DAEMON_POLICY_H

#include <errno.h>

#include "process_inventory.h"
#include "process_presence_start_policy.h"

#define GPIO_BTN_START_WAIT_ATTEMPTS 4

typedef int (*gpio_btn_start_wait_operation)(void *context,
					     unsigned int seconds);

/* An interrupted startup delay is not evidence that the detached child is absent. */
static inline int
gpio_btn_start_wait_status_with(
	gpio_btn_start_wait_operation operation, void *context,
	unsigned int seconds)
{
	if (!operation || seconds == 0U) {
		errno = EINVAL;
		return EINVAL;
	}
	errno = 0;
	if (operation(context, seconds) == 0)
		return 0;
	return errno > 0 ? errno : EIO;
}

/*
 * eval() waits for the launcher process, while daemon() detaches the child.
 * Only a complete process inventory may prove that the daemon is running or
 * absent. UNKNOWN must never be converted into a successful start.
 */
static inline int
gpio_btn_start_policy_status(int launch_status,
			     enum process_presence daemon_presence)
{
	if (launch_status != 0)
		return launch_status;

	if (daemon_presence == PROCESS_PRESENCE_RUNNING)
		return 0;
	if (daemon_presence == PROCESS_PRESENCE_ABSENT)
		return ESRCH;
	return EIO;
}

/* Process presence is not readiness until the daemon owns its ready lock. */
static inline int
gpio_btn_start_readiness_status(int launch_status,
				enum process_presence daemon_presence,
				int ready)
{
	if (launch_status != 0)
		return launch_status;
	if (daemon_presence == PROCESS_PRESENCE_UNKNOWN ||
	    (daemon_presence != PROCESS_PRESENCE_RUNNING &&
	     daemon_presence != PROCESS_PRESENCE_ABSENT))
		return EIO;
	if (ready != 0 && ready != 1)
		return EINVAL;
	if (ready)
		return 0;
	return daemon_presence == PROCESS_PRESENCE_ABSENT ? ESRCH : EAGAIN;
}

/*
 * Procfs identity can change while a detached launcher is publishing its
 * PID-file/executable identity. Only UNKNOWN/EAGAIN is retryable during the
 * bounded readiness probe; permission, I/O and other inventory failures
 * remain terminal and fail closed.
 */
static inline int
gpio_btn_start_scan_retryable_unknown(enum process_presence presence,
                                      int scan_error)
{
	return process_presence_start_retryable_unknown(presence, scan_error);
}

/*
 * Resolve a preflight inventory observation before launching a detached
 * daemon. UNKNOWN/EAGAIN gets a bounded wait-and-rescan; all other UNKNOWN
 * states fail closed. Exhausting the retry budget reports ETIMEDOUT.
 */
static inline int
gpio_btn_start_preflight_scan_status(enum process_presence presence,
                                     int scan_error,
                                     unsigned int attempt,
                                     unsigned int attempts,
                                     int *retry_out)
{
	if (retry_out)
		*retry_out = 0;
	if (!retry_out || attempts == 0U || attempt >= attempts) {
		errno = EINVAL;
		return EINVAL;
	}
	if (presence == PROCESS_PRESENCE_RUNNING ||
	    presence == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (presence != PROCESS_PRESENCE_UNKNOWN) {
		errno = EIO;
		return EIO;
	}
	if (!gpio_btn_start_scan_retryable_unknown(presence, scan_error)) {
		int status = scan_error > 0 ? scan_error : EIO;
		errno = status;
		return status;
	}
	if (attempt + 1U < attempts) {
		*retry_out = 1;
		return EAGAIN;
	}
	errno = ETIMEDOUT;
	return ETIMEDOUT;
}

/*
 * Detached-start rollback returns its original status. Convert a legacy
 * negative launcher result to the saved errno before diagnostics can replace
 * errno and before PID 1 aggregates the boot result.
 */
static inline int
gpio_btn_start_failure_status(int operation_status, int operation_errno)
{
	if (operation_status == 0 || operation_status > 0)
		return operation_status;
	return operation_errno > 0 ? operation_errno : EIO;
}

#endif /* GPIO_BTN_DAEMON_POLICY_H */
