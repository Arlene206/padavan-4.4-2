#ifndef WATCHDOG_SIGNAL_POLICY_H
#define WATCHDOG_SIGNAL_POLICY_H

#include <errno.h>
#include <signal.h>

#define WD_PENDING_TIMER         ((sig_atomic_t)0x01)
#define WD_PENDING_TIME_REFRESH  ((sig_atomic_t)0x02)
#define WD_PENDING_WIFI2_STATE  ((sig_atomic_t)0x04)
#define WD_PENDING_WIFI5_STATE  ((sig_atomic_t)0x08)
#define WD_PENDING_TERMINATE     ((sig_atomic_t)0x10)

/* Signal context records intent only; callers dispatch work in normal context. */
static inline void
watchdog_record_signal(volatile sig_atomic_t *pending_events,
                       int signal_number)
{
	if (!pending_events)
		return;

	switch (signal_number) {
	case SIGALRM:
		*pending_events |= WD_PENDING_TIMER;
		break;
	case SIGHUP:
		*pending_events |= WD_PENDING_TIME_REFRESH;
		break;
	case SIGUSR1:
		*pending_events |= WD_PENDING_WIFI2_STATE;
		break;
	case SIGUSR2:
		*pending_events |= WD_PENDING_WIFI5_STATE;
		break;
	case SIGTERM:
		*pending_events |= WD_PENDING_TERMINATE;
		break;
	default:
		break;
	}
}

/* The caller blocks all managed signals before taking and clearing the snapshot. */
static inline sig_atomic_t
watchdog_take_pending_events(volatile sig_atomic_t *pending_events)
{
	sig_atomic_t events;

	if (!pending_events)
		return 0;

	events = *pending_events;
	*pending_events = 0;
	return events;
}

/*
 * A termination signal may arrive after a batch snapshot was taken while
 * signals are unblocked for dispatch. Do not start later work from that batch
 * once shutdown has been queued.
 */
static inline int
watchdog_should_dispatch_pending_event(
	const volatile sig_atomic_t *pending_events,
	sig_atomic_t batch_events, sig_atomic_t event)
{
	if (!pending_events || !event)
		return 0;
	return ((*pending_events & WD_PENDING_TERMINATE) == 0 &&
		(batch_events & event) != 0);
}

/*
 * Watchdog schedule state represents a notification accepted by PID 1, not
 * merely a target observed by the scheduler. Preserve the prior state on
 * queue errors so the caller retries the target on its next timer tick.
 */
static inline int
watchdog_notification_state_commit(int previous_state, int requested_state,
                                    int queue_status)
{
	return queue_status == 0 ? requested_state : previous_state;
}

/*
 * Use separate standard signals so simultaneous 2.4 GHz and 5 GHz updates
 * cannot overwrite a shared selector or coalesce into one pending event.
 */
static inline int
watchdog_wifi_signal_number(int is_5ghz)
{
	if (is_5ghz != 0 && is_5ghz != 1)
		return 0;
	return is_5ghz ? SIGUSR2 : SIGUSR1;
}

/*
 * Missing/stale readiness authority means the watchdog may have exited.
 * Start it through the normal tri-state/readiness gate and require the
 * original band notification to succeed against its newly published identity.
 */
static inline int
watchdog_wifi_notification_error(int signal_status, int signal_errno,
				 int start_status, int start_errno,
				 int retry_status, int retry_errno)
{
	if (signal_status == 0)
		return 0;
	if (signal_errno != ENOENT && signal_errno != ESRCH) {
		if (signal_errno > 0)
			return signal_errno;
		return signal_status > 0 ? signal_status : EIO;
	}
	if (start_status != 0) {
		if (start_errno > 0)
			return start_errno;
		return start_status > 0 ? start_status : EIO;
	}
	if (retry_status == 0)
		return 0;
	if (retry_errno > 0)
		return retry_errno;
	return retry_status > 0 ? retry_status : EIO;
}

/*
 * Manual radio activation must not proceed without a confirmed watchdog
 * notification. Power-off remains available even when monitoring is down.
 */
static inline int
watchdog_wifi_toggle_notification_error(int requested_on, int notification_status)
{
	if (requested_on != 0 && requested_on != 1)
		return EINVAL;
	if (!requested_on || notification_status == 0)
		return 0;
	return notification_status > 0 ? notification_status : EIO;
}

#endif /* WATCHDOG_SIGNAL_POLICY_H */
