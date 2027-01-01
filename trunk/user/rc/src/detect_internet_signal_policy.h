#ifndef DETECT_INTERNET_SIGNAL_POLICY_H
#define DETECT_INTERNET_SIGNAL_POLICY_H

#include <errno.h>
#include <signal.h>

#define DI_PENDING_TIMER      ((sig_atomic_t)0x01)
#define DI_PENDING_ACTIVITY   ((sig_atomic_t)0x02)
#define DI_PENDING_TERMINATE  ((sig_atomic_t)0x04)

enum {
	DI_CONTROL_NONE = 0,
	DI_CONTROL_RESUME,
	DI_CONTROL_PAUSE
};

/* Keep signal context limited to sig_atomic_t state updates. */
static inline void
detect_internet_record_signal(volatile sig_atomic_t *pending_events,
			      volatile sig_atomic_t *pending_control,
			      volatile sig_atomic_t *pause_received,
			      int signal_number)
{
	if (!pending_events || !pending_control || !pause_received)
		return;

	switch (signal_number) {
	case SIGALRM:
		*pending_events |= DI_PENDING_TIMER;
		break;
	case SIGHUP:
		*pending_events |= DI_PENDING_ACTIVITY;
		break;
	case SIGUSR1:
		*pending_control = DI_CONTROL_RESUME;
		break;
	case SIGUSR2:
		*pause_received = 1;
		*pending_control = DI_CONTROL_PAUSE;
		break;
	case SIGTERM:
		*pause_received = 1;
		*pending_events |= DI_PENDING_TERMINATE;
		break;
	default:
		break;
	}
}


/* setitimer() may fail without leaving a useful errno; readiness must fail closed. */
static inline int
detect_internet_alarm_timer_status(int call_status, int saved_errno)
{
	if (call_status == 0)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}

/*
 * Preserve startup semantics: settings failures always get a one-second
 * retry; an explicit autorun uses its requested delay; a paused monitor
 * retries failed initial status publication instead of sleeping forever.
 */
static inline unsigned long
detect_internet_initial_timer_seconds(int auto_run_time, int settings_status,
				      int reset_status, int paused)
{
	if (settings_status != 0)
		return 1UL;
	if (auto_run_time > 0)
		return (unsigned long)auto_run_time;
	if (paused && reset_status != 0)
		return 1UL;
	return 0UL;
}

/* Keep callback status and errno consistent after diagnostics can alter errno. */
static inline int
detect_internet_operation_result(int operation_error)
{
	if (operation_error != 0)
		errno = operation_error > 0 ? operation_error : EIO;
	return operation_error;
}

#endif /* DETECT_INTERNET_SIGNAL_POLICY_H */
