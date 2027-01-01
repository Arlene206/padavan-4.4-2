#ifndef PADAVAN_DETACHED_DAEMON_START_POLICY_H
#define PADAVAN_DETACHED_DAEMON_START_POLICY_H

#include <errno.h>
#include "process_presence_start_policy.h"

typedef enum process_presence (*detached_daemon_presence_scan_fn)(
	void *context, int *scan_error);
typedef int (*detached_daemon_presence_wait_fn)(void *context,
						 unsigned int seconds);
typedef int (*detached_daemon_presence_stop_fn)(void *context);

/*
 * A successful shell/background launch only proves that its launcher exited.
 * Require an independently observed RUNNING child before reporting success.
 * Both scan and wait are injected so timeout and error paths are deterministic.
 */
static inline int
detached_daemon_start_postcondition_with_ops(
	int launcher_status, detached_daemon_presence_scan_fn scan,
	detached_daemon_presence_wait_fn wait, void *context,
	unsigned int initial_wait_seconds,
	unsigned int retry_wait_seconds, unsigned int attempts)
{
	unsigned int attempt;

	if (launcher_status != 0)
		return launcher_status;
	if (!scan || !wait || attempts == 0) {
		errno = EINVAL;
		return EINVAL;
	}
	if (initial_wait_seconds != 0) {
		errno = 0;
		if (wait(context, initial_wait_seconds) != 0) {
			int saved_errno = errno ? errno : EINTR;
			errno = saved_errno;
			return saved_errno;
		}
	}

	for (attempt = 0; attempt < attempts; attempt++) {
		int scan_error = 0;
		enum process_presence state = scan(context, &scan_error);

		if (process_presence_start_postcondition(0, state) == 0)
			return 0;
		if (state == PROCESS_PRESENCE_UNKNOWN) {
			int saved_errno = scan_error > 0 ? scan_error : EIO;

			/*
			 * procfs identity collection brackets argv/stat reads. EAGAIN
			 * means that identity changed during the snapshot (for example,
			 * an execve or PID-generation race), not that the inventory is
			 * permanently unavailable. This postcondition only observes and
			 * waits; retrying it cannot signal or launch another process.
			 */
			if (saved_errno != EAGAIN) {
				errno = saved_errno;
				return saved_errno;
			}
		} else if (state != PROCESS_PRESENCE_ABSENT) {
			errno = EIO;
			return EIO;
		}
		if (attempt + 1 < attempts && retry_wait_seconds != 0) {
			errno = 0;
			if (wait(context, retry_wait_seconds) != 0) {
				int saved_errno = errno ? errno : EINTR;
				errno = saved_errno;
				return saved_errno;
			}
		}
	}

	errno = ETIMEDOUT;
	return ETIMEDOUT;
}

/*
 * A detached launcher may fail its readiness window and still leave a late
 * child behind. Attempt a targeted stop, then take a fresh process snapshot.
 * Preserve the primary startup status/errno; report cleanup and inventory
 * outcomes separately so callers can log an incomplete rollback.
 */
static inline int
detached_daemon_start_rollback_with_ops_and_errno(
	int start_status, int start_errno,
	detached_daemon_presence_stop_fn stop,
	detached_daemon_presence_scan_fn scan, void *context,
	int *stop_status_out, int *stop_errno_out,
	enum process_presence *final_state_out, int *scan_error_out)
{
	int stop_status = 0;
	int stop_errno = 0;
	int scan_error = 0;
	enum process_presence final_state = PROCESS_PRESENCE_UNKNOWN;

	if (stop_status_out)
		*stop_status_out = 0;
	if (stop_errno_out)
		*stop_errno_out = 0;
	if (final_state_out)
		*final_state_out = PROCESS_PRESENCE_UNKNOWN;
	if (scan_error_out)
		*scan_error_out = 0;
	if (start_status == 0)
		return 0;
	if (!stop || !scan) {
		if (stop_status_out)
			*stop_status_out = EINVAL;
		if (stop_errno_out)
			*stop_errno_out = EINVAL;
		if (scan_error_out)
			*scan_error_out = EINVAL;
		errno = EINVAL;
		return start_status;
	}

	errno = 0;
	stop_status = stop(context);
	if (stop_status != 0)
		stop_errno = stop_status > 0 ? stop_status :
			(errno > 0 ? errno : EIO);
	errno = 0;
	final_state = scan(context, &scan_error);
	if (final_state == PROCESS_PRESENCE_UNKNOWN && scan_error <= 0)
		scan_error = errno > 0 ? errno : EIO;
	if (stop_status_out)
		*stop_status_out = stop_status;
	if (stop_errno_out)
		*stop_errno_out = stop_errno;
	if (final_state_out)
		*final_state_out = final_state;
	if (scan_error_out)
		*scan_error_out = scan_error;

	errno = start_errno > 0 ? start_errno :
		(start_status > 0 ? start_status : EIO);
	return start_status;
}

/* Preserve the original status-only helper API. */
static inline int
detached_daemon_start_rollback_with_ops(
	int start_status, int start_errno,
	detached_daemon_presence_stop_fn stop,
	detached_daemon_presence_scan_fn scan, void *context,
	int *stop_status_out, enum process_presence *final_state_out,
	int *scan_error_out)
{
	return detached_daemon_start_rollback_with_ops_and_errno(
		start_status, start_errno, stop, scan, context, stop_status_out,
		NULL, final_state_out, scan_error_out);
}

/*
 * A child can become visible just after the initial rollback stop observes an
 * empty process inventory. Keep a bounded grace window after that first stop:
 * late children are stopped by their newly observed identity, and each stop is
 * followed by a fresh inventory. ABSENT must remain confirmed through the
 * entire window before rollback reports the daemon as absent.
 */
static inline int
detached_daemon_start_rollback_with_grace_ops_and_errno(
	int start_status, int start_errno,
	detached_daemon_presence_stop_fn stop,
	detached_daemon_presence_scan_fn scan,
	detached_daemon_presence_wait_fn wait, void *context,
	unsigned int wait_seconds, unsigned int attempts,
	int *stop_status_out, int *stop_errno_out,
	enum process_presence *final_state_out, int *scan_error_out)
{
	int stop_status = 0;
	int stop_errno = 0;
	int scan_error = 0;
	int saved_start_errno;
	int grace_scan_error = 0;
	int status, status_errno;
	unsigned int attempt;
	enum process_presence final_state = PROCESS_PRESENCE_UNKNOWN;

	if (stop_status_out)
		*stop_status_out = 0;
	if (stop_errno_out)
		*stop_errno_out = 0;
	if (final_state_out)
		*final_state_out = PROCESS_PRESENCE_UNKNOWN;
	if (scan_error_out)
		*scan_error_out = 0;
	if (start_status == 0)
		return 0;
	if (!stop || !scan) {
		if (stop_status_out)
			*stop_status_out = EINVAL;
		if (stop_errno_out)
			*stop_errno_out = EINVAL;
		if (scan_error_out)
			*scan_error_out = EINVAL;
		errno = EINVAL;
		return start_status;
	}

	detached_daemon_start_rollback_with_ops_and_errno(
		start_status, start_errno, stop, scan, context, &stop_status,
		&stop_errno, &final_state, &scan_error);
	if (final_state == PROCESS_PRESENCE_UNKNOWN) {
		if (scan_error <= 0)
			scan_error = EIO;
		grace_scan_error = scan_error;
	} else if (final_state != PROCESS_PRESENCE_ABSENT &&
		   final_state != PROCESS_PRESENCE_RUNNING) {
		final_state = PROCESS_PRESENCE_UNKNOWN;
		scan_error = EIO;
		grace_scan_error = EIO;
	}
	saved_start_errno = start_errno > 0 ? start_errno :
		(start_status > 0 ? start_status : EIO);

	if (attempts != 0 && (!wait || wait_seconds == 0)) {
		final_state = PROCESS_PRESENCE_UNKNOWN;
		scan_error = EINVAL;
		if (stop_status == 0) {
			stop_status = EINVAL;
			stop_errno = EINVAL;
		}
	} else {
		for (attempt = 0; attempt < attempts; attempt++) {
			errno = 0;
			if (wait(context, wait_seconds) != 0) {
				scan_error = errno > 0 ? errno : EIO;
				final_state = PROCESS_PRESENCE_UNKNOWN;
				break;
			}

			errno = 0;
			scan_error = 0;
			final_state = scan(context, &scan_error);
			if (final_state == PROCESS_PRESENCE_UNKNOWN) {
				if (scan_error <= 0)
					scan_error = errno > 0 ? errno : EIO;
				if (grace_scan_error == 0)
					grace_scan_error = scan_error;
				continue;
			}
			if (final_state != PROCESS_PRESENCE_ABSENT &&
			    final_state != PROCESS_PRESENCE_RUNNING) {
				final_state = PROCESS_PRESENCE_UNKNOWN;
				scan_error = EIO;
				break;
			}
			if (final_state == PROCESS_PRESENCE_ABSENT)
				continue;

			/* A late child is now visible; stop that service again. */
			errno = 0;
			status = stop(context);
			status_errno = status != 0 ?
				(status > 0 ? status : (errno > 0 ? errno : EIO)) : 0;
			if (status != 0 && stop_status == 0) {
				stop_status = status;
				stop_errno = status_errno;
			}
			errno = 0;
			scan_error = 0;
			final_state = scan(context, &scan_error);
			if (final_state == PROCESS_PRESENCE_UNKNOWN) {
				if (scan_error <= 0)
					scan_error = errno > 0 ? errno : EIO;
				if (grace_scan_error == 0)
					grace_scan_error = scan_error;
				continue;
			}
			if (final_state != PROCESS_PRESENCE_ABSENT &&
			    final_state != PROCESS_PRESENCE_RUNNING) {
				final_state = PROCESS_PRESENCE_UNKNOWN;
				scan_error = EIO;
				break;
			}
		}
	}

	/* A later ABSENT sample cannot erase an UNKNOWN grace-window sample. */
	if (final_state == PROCESS_PRESENCE_ABSENT && grace_scan_error != 0) {
		final_state = PROCESS_PRESENCE_UNKNOWN;
		scan_error = grace_scan_error;
	}

	if (stop_status_out)
		*stop_status_out = stop_status;
	if (stop_errno_out)
		*stop_errno_out = stop_errno;
	if (final_state_out)
		*final_state_out = final_state;
	if (scan_error_out)
		*scan_error_out = scan_error;
	errno = saved_start_errno;
	return start_status;
}

/* Preserve the original grace rollback API for status-only callers. */
static inline int
detached_daemon_start_rollback_with_grace_ops(
	int start_status, int start_errno,
	detached_daemon_presence_stop_fn stop,
	detached_daemon_presence_scan_fn scan,
	detached_daemon_presence_wait_fn wait, void *context,
	unsigned int wait_seconds, unsigned int attempts,
	int *stop_status_out, enum process_presence *final_state_out,
	int *scan_error_out)
{
	return detached_daemon_start_rollback_with_grace_ops_and_errno(
		start_status, start_errno, stop, scan, wait, context, wait_seconds,
		attempts, stop_status_out, NULL, final_state_out, scan_error_out);
}

#endif /* PADAVAN_DETACHED_DAEMON_START_POLICY_H */
