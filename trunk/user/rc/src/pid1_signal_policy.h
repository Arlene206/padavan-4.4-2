#ifndef PID1_SIGNAL_POLICY_H
#define PID1_SIGNAL_POLICY_H

#include <errno.h>
#include <signal.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>

#define PID1_SIGNAL_REAP_MAX_EINTR_RETRIES 8U
#define PID1_SIGNAL_REAP_MAX_CHILDREN 32U

typedef int (*pid1_signal_set_empty_fn)(sigset_t *);
typedef int (*pid1_signal_set_add_fn)(sigset_t *, int);

static inline int
pid1_signal_empty_set(pid1_signal_set_empty_fn empty_set, sigset_t *set)
{
	if (!empty_set || !set)
		return EINVAL;

	errno = 0;
	if (empty_set(set) < 0)
		return errno > 0 ? errno : EIO;
	return 0;
}

static inline int
pid1_signal_add_set(pid1_signal_set_add_fn add_set, sigset_t *set, int sig)
{
	if (!add_set || !set)
		return EINVAL;

	errno = 0;
	if (add_set(set, sig) < 0)
		return errno > 0 ? errno : EIO;
	return 0;
}

typedef int (*pid1_signal_mask_fn)(int, const sigset_t *, sigset_t *);

static inline int
pid1_signal_update_mask(pid1_signal_mask_fn update, int how,
			const sigset_t *set, sigset_t *old_set)
{
	if (!update || !set)
		return EINVAL;

	errno = 0;
	if (update(how, set, old_set) < 0)
		return errno > 0 ? errno : EIO;
	return 0;
}

/*
 * Restore the pre-fork signal mask first. If that fails, explicitly unblock
 * SIGCHLD as a safe fallback. Return the original restore error only when
 * both operations fail, and expose both statuses for precise diagnostics.
 */
static inline int
pid1_signal_restore_child_mask_with_ops(
	pid1_signal_mask_fn update, const sigset_t *saved_mask,
	const sigset_t *child_mask, int *restore_status_out,
	int *unblock_status_out)
{
	int restore_status;
	int unblock_status = 0;

	if (restore_status_out)
		*restore_status_out = 0;
	if (unblock_status_out)
		*unblock_status_out = 0;
	if (!saved_mask || !child_mask)
		return EINVAL;

	restore_status = pid1_signal_update_mask(
		update, SIG_SETMASK, saved_mask, NULL);
	if (restore_status != 0)
		unblock_status = pid1_signal_update_mask(
			update, SIG_UNBLOCK, child_mask, NULL);

	if (restore_status_out)
		*restore_status_out = restore_status;
	if (unblock_status_out)
		*unblock_status_out = unblock_status;
	if (restore_status == 0 || unblock_status == 0)
		return 0;
	return restore_status;
}

typedef int (*pid1_signal_action_fn)(int, const struct sigaction *,
					 struct sigaction *);

static inline int
pid1_signal_install_action(pid1_signal_action_fn install, int signal_number,
			   const struct sigaction *action)
{
	if (!install || !action)
		return EINVAL;

	errno = 0;
	if (install(signal_number, action, NULL) < 0)
		return errno > 0 ? errno : EIO;
	return 0;
}


/*
 * SIGPIPE reports a failed write, not a request to stop PID 1. Keep it out
 * of the shutdown queue; ordinary child processes restore the default action.
 */
static inline int
pid1_signal_set_broken_pipe_action_with_ops(
	pid1_signal_action_fn install, pid1_signal_set_empty_fn empty_set,
	void (*handler)(int))
{
	struct sigaction action;
	int status;

	if (handler != SIG_IGN && handler != SIG_DFL)
		return EINVAL;
	memset(&action, 0, sizeof(action));
	action.sa_handler = handler;
	status = pid1_signal_empty_set(empty_set, &action.sa_mask);
	if (status != 0)
		return status;
	return pid1_signal_install_action(install, SIGPIPE, &action);
}

static inline int
pid1_signal_ignore_broken_pipe_with_ops(
	pid1_signal_action_fn install, pid1_signal_set_empty_fn empty_set)
{
	return pid1_signal_set_broken_pipe_action_with_ops(
		install, empty_set, SIG_IGN);
}

static inline int
pid1_signal_reset_broken_pipe_with_ops(
	pid1_signal_action_fn install, pid1_signal_set_empty_fn empty_set)
{
	return pid1_signal_set_broken_pipe_action_with_ops(
		install, empty_set, SIG_DFL);
}

static inline int
pid1_signal_ignore_broken_pipe(void)
{
	return pid1_signal_ignore_broken_pipe_with_ops(sigaction, sigemptyset);
}

static inline int
pid1_signal_reset_broken_pipe(void)
{
	return pid1_signal_reset_broken_pipe_with_ops(sigaction, sigemptyset);
}

static inline int
pid1_signal_status_merge(int first_status, int next_status)
{
	return first_status != 0 ? first_status : next_status;
}


typedef int (*pid1_signal_getitimer_fn)(int, struct itimerval *);
typedef int (*pid1_signal_setitimer_fn)(int, const struct itimerval *,
					struct itimerval *);

/* A zero ITIMER_REAL value means there is no active deadline. */
static inline int
pid1_signal_itimer_deadline_is_earlier(const struct itimerval *current,
				       unsigned int delay)
{
	if (current->it_value.tv_sec == 0 && current->it_value.tv_usec == 0)
		return 0;
	return current->it_value.tv_sec < (time_t)delay ||
	       (current->it_value.tv_sec == (time_t)delay &&
		current->it_value.tv_usec == 0);
}

/*
 * alarm() reports whole, rounded-up seconds; restoring that value can
 * postpone an earlier sub-second deadline. Compare the exact process-wide
 * ITIMER_REAL value and only replace it when the requested deadline is sooner.
 */
static inline int
pid1_signal_alarm_schedule_earliest_with_ops(
	unsigned int delay, pid1_signal_getitimer_fn get_timer,
	pid1_signal_setitimer_fn set_timer)
{
	struct itimerval current_timer, requested_timer;
	int caller_errno, call_status, saved_errno, error_status;

	if (delay == 0)
		return 0;
	if (!get_timer || !set_timer) {
		errno = EINVAL;
		return EINVAL;
	}

	caller_errno = errno;
	errno = 0;
	call_status = get_timer(ITIMER_REAL, &current_timer);
	saved_errno = errno;
	if (call_status < 0) {
		error_status = saved_errno > 0 ? saved_errno : EIO;
		errno = error_status;
		return error_status;
	}

	if (pid1_signal_itimer_deadline_is_earlier(&current_timer, delay)) {
		errno = caller_errno;
		return 0;
	}

	requested_timer.it_value.tv_sec = (time_t)delay;
	requested_timer.it_value.tv_usec = 0;
	requested_timer.it_interval.tv_sec = 0;
	requested_timer.it_interval.tv_usec = 0;
	errno = 0;
	call_status = set_timer(ITIMER_REAL, &requested_timer, NULL);
	saved_errno = errno;
	if (call_status < 0) {
		error_status = saved_errno > 0 ? saved_errno : EIO;
		errno = error_status;
		return error_status;
	}

	errno = caller_errno;
	return 0;
}

/*
 * If ITIMER_REAL cannot be inspected or armed, preserve the retry deadline in
 * PID 1's normal-context loop. nanosleep() returns the exact remaining interval
 * after EINTR, so unrelated signals cannot repeatedly restart the full delay.
 */
typedef struct {
	struct timespec remaining;
} pid1_signal_alarm_fallback_state_t;

static inline int
pid1_signal_alarm_fallback_record_failure(
	pid1_signal_alarm_fallback_state_t *state, unsigned int delay)
{
	time_t requested_seconds;

	if (!state) {
		errno = EINVAL;
		return EINVAL;
	}
	if (delay == 0)
		return 0;
	requested_seconds = (time_t)delay;
	if (requested_seconds < (time_t)0 ||
	    (unsigned int)requested_seconds != delay) {
		errno = EOVERFLOW;
		return EOVERFLOW;
	}
	if ((state->remaining.tv_sec == (time_t)0 &&
	     state->remaining.tv_nsec == 0L) ||
	    requested_seconds < state->remaining.tv_sec ||
	    (requested_seconds == state->remaining.tv_sec &&
	     state->remaining.tv_nsec > 0L)) {
		state->remaining.tv_sec = requested_seconds;
		state->remaining.tv_nsec = 0L;
	}
	return 0;
}

static inline int
pid1_signal_alarm_fallback_update_remaining(
	pid1_signal_alarm_fallback_state_t *state,
	const struct timespec *remaining)
{
	if (!state || !remaining ||
	    remaining->tv_sec < (time_t)0 ||
	    remaining->tv_nsec < 0L ||
	    remaining->tv_nsec >= 1000000000L) {
		errno = EINVAL;
		return EINVAL;
	}
	state->remaining = *remaining;
	return 0;
}

static inline int
pid1_signal_alarm_fallback_remaining_expired(const struct timespec *remaining)
{
	return remaining && remaining->tv_sec == (time_t)0 &&
	       remaining->tv_nsec == 0L;
}

static inline void
pid1_signal_alarm_fallback_clear(pid1_signal_alarm_fallback_state_t *state)
{
	if (state) {
		state->remaining.tv_sec = 0;
		state->remaining.tv_nsec = 0L;
	}
}

/*
 * A fallback poll is deliberately short so a signal arriving just before
 * nanosleep cannot defer PID 1 work for the entire retry interval.
 */
#define PID1_SIGNAL_ALARM_FALLBACK_POLL_SECONDS 1U

static inline int
pid1_signal_alarm_fallback_wait_restore_mask(
	int original_mask_ready, const sigset_t *original_mask,
	const sigset_t *wait_mask, pid1_signal_mask_fn update,
	int *fallback_status_out)
{
	int restore_status;
	int fallback_status = 0;

	if (fallback_status_out)
		*fallback_status_out = 0;
	if (!original_mask_ready)
		return 0;
	if (!original_mask || !wait_mask) {
		errno = EINVAL;
		return EINVAL;
	}

	restore_status = pid1_signal_update_mask(
		update, SIG_SETMASK, original_mask, NULL);
	if (restore_status != 0)
		fallback_status = pid1_signal_update_mask(
			update, SIG_UNBLOCK, wait_mask, NULL);
	if (fallback_status_out)
		*fallback_status_out = fallback_status;
	/* Keep the original restore error primary even when fallback succeeds. */
	if (restore_status != 0) {
		errno = restore_status;
		return restore_status;
	}
	return 0;
}

static inline int
pid1_signal_alarm_fallback_wait_block_mask(
	int original_mask_ready, const sigset_t *wait_mask,
	pid1_signal_mask_fn update)
{
	if (!original_mask_ready)
		return 0;
	return pid1_signal_update_mask(update, SIG_BLOCK, wait_mask, NULL);
}

static inline int
pid1_signal_alarm_fallback_wait_slice(
	const pid1_signal_alarm_fallback_state_t *state,
	struct timespec *request)
{
	if (!state || !request ||
	    state->remaining.tv_sec < (time_t)0 ||
	    state->remaining.tv_nsec < 0L ||
	    state->remaining.tv_nsec >= 1000000000L ||
	    pid1_signal_alarm_fallback_remaining_expired(&state->remaining)) {
		errno = EINVAL;
		return EINVAL;
	}
	if (state->remaining.tv_sec > 0) {
		request->tv_sec = (time_t)PID1_SIGNAL_ALARM_FALLBACK_POLL_SECONDS;
		request->tv_nsec = 0L;
	} else {
		*request = state->remaining;
	}
	return 0;
}

static inline int
pid1_signal_timespec_subtract(const struct timespec *left,
			      const struct timespec *right,
			      struct timespec *result)
{
	struct timespec difference;

	if (!left || !right || !result ||
	    left->tv_sec < (time_t)0 || right->tv_sec < (time_t)0 ||
	    left->tv_nsec < 0L || left->tv_nsec >= 1000000000L ||
	    right->tv_nsec < 0L || right->tv_nsec >= 1000000000L ||
	    left->tv_sec < right->tv_sec ||
	    (left->tv_sec == right->tv_sec &&
	     left->tv_nsec < right->tv_nsec)) {
		errno = EINVAL;
		return EINVAL;
	}

	difference.tv_sec = left->tv_sec - right->tv_sec;
	difference.tv_nsec = left->tv_nsec - right->tv_nsec;
	if (difference.tv_nsec < 0L) {
		--difference.tv_sec;
		difference.tv_nsec += 1000000000L;
	}
	*result = difference;
	return 0;
}

/*
 * Advance the overall fallback deadline by only the time actually spent in
 * one bounded nanosleep slice. This preserves fractional progress on EINTR.
 */
static inline int
pid1_signal_alarm_fallback_advance(
	pid1_signal_alarm_fallback_state_t *state,
	const struct timespec *requested,
	const struct timespec *sleep_remaining)
{
	struct timespec elapsed, next_remaining;
	int status;

	if (!state) {
		errno = EINVAL;
		return EINVAL;
	}
	status = pid1_signal_timespec_subtract(requested, sleep_remaining,
					       &elapsed);
	if (status != 0)
		return status;
	status = pid1_signal_timespec_subtract(&state->remaining, &elapsed,
					       &next_remaining);
	if (status != 0)
		return status;
	state->remaining = next_remaining;
	return 0;
}

static inline int
pid1_signal_alarm_schedule_earliest_with_fallback_ops(
	pid1_signal_alarm_fallback_state_t *fallback_state, unsigned int delay,
	pid1_signal_getitimer_fn get_timer, pid1_signal_setitimer_fn set_timer,
	int *fallback_status)
{
	int schedule_status;
	int record_status = 0;

	if (fallback_status)
		*fallback_status = 0;
	schedule_status = pid1_signal_alarm_schedule_earliest_with_ops(
		delay, get_timer, set_timer);
	if (schedule_status != 0) {
		record_status = pid1_signal_alarm_fallback_record_failure(
			fallback_state, delay);
		if (fallback_status)
			*fallback_status = record_status;
	}
	return schedule_status;
}

static inline int
pid1_signal_alarm_schedule_earliest_with_fallback(
	pid1_signal_alarm_fallback_state_t *fallback_state, unsigned int delay,
	int *fallback_status)
{
	return pid1_signal_alarm_schedule_earliest_with_fallback_ops(
		fallback_state, delay, getitimer, setitimer, fallback_status);
}

static inline int
pid1_signal_alarm_schedule_earliest(unsigned int delay)
{
	return pid1_signal_alarm_schedule_earliest_with_ops(
		delay, getitimer, setitimer);
}

/* SIGHUP and SIGUSR2 are currently no-op events in the PID 1 main loop. */
static inline int
pid1_signal_event_failure_is_optional(int signal_number)
{
	return signal_number == SIGHUP || signal_number == SIGUSR2;
}


/*
 * SIGHUP carries no PID 1 work. SIG_IGN prevents it from waking sigsuspend()
 * or interrupting the synchronous recovery-child wait without side effects.
 */
static inline void (*pid1_signal_event_disposition(
	int signal_number, void (*event_handler)(int)))(int)
{
	return signal_number == SIGHUP ? SIG_IGN : event_handler;
}


/*
 * SIGUSR2 has a terminating default disposition. Its failed no-op handler
 * installation is recoverable only when PID 1 successfully blocks it.
 */
static inline int
pid1_signal_reserved_event_safety_status(int handler_status, int block_status)
{
	if (handler_status == 0 || block_status == 0)
		return 0;
	return handler_status;
}

/* A default SIGUSR1 disposition terminates PID 1; release only after safe setup. */
static inline int
pid1_signal_usr1_unblock_allowed(int handler_status, int block_status)
{
	return handler_status == 0 && block_status == 0;
}

/* Preserve the earliest failure in the SIGUSR1 release sequence. */
static inline int
pid1_signal_usr1_unblock_status(int handler_status, int block_status,
				int unblock_status)
{
	if (handler_status != 0)
		return handler_status;
	if (block_status != 0)
		return block_status;
	return unblock_status;
}

/*
 * Emergency shutdown is terminal for PID 1. Block catchable signals before
 * terminating children so SIGCHLD cannot interrupt and shorten the reboot
 * grace interval. All three operations are attempted; retain the first error.
 */
typedef int (*pid1_signal_shutdown_step_fn)(void *context);

static inline int
pid1_signal_emergency_shutdown_grace_wait(
	pid1_signal_shutdown_step_fn block_signals,
	pid1_signal_shutdown_step_fn terminate_children,
	pid1_signal_shutdown_step_fn wait_grace, void *context)
{
	int first_status, next_status;

	if (!block_signals || !terminate_children || !wait_grace)
		return EINVAL;

	first_status = block_signals(context);
	next_status = terminate_children(context);
	first_status = pid1_signal_status_merge(first_status, next_status);
	next_status = wait_grace(context);
	return pid1_signal_status_merge(first_status, next_status);
}

typedef struct {
	volatile sig_atomic_t shutdown_pending;
	volatile sig_atomic_t shutdown_signal;
	volatile sig_atomic_t usr1_pending;
	volatile sig_atomic_t alarm_pending;
	volatile sig_atomic_t console_shell_pid;
	volatile sig_atomic_t console_shell_reaped;
	volatile sig_atomic_t reap_pending;
} pid1_signal_state_t;

/* First shutdown request wins; discard lower-priority queued events. */
static inline void
pid1_signal_record_shutdown(pid1_signal_state_t *state, int sig)
{
	if (!state->shutdown_pending) {
		state->shutdown_signal = (sig_atomic_t)sig;
		state->shutdown_pending = 1;
	}
	state->usr1_pending = 0;
	state->alarm_pending = 0;
}

/*
 * The console is tracked by its direct-child PID. SIGCHLD stays blocked from
 * fork until publication; the reaper clears only the exact collected PID.
 */
static inline void
pid1_signal_record_console_shell(pid1_signal_state_t *state, sig_atomic_t pid)
{
	state->console_shell_pid = pid > 0 ? pid : 0;
	state->console_shell_reaped = 0;
}

static inline int
pid1_signal_record_child_reaped(pid1_signal_state_t *state, sig_atomic_t pid)
{
	if (pid <= 0 || state->console_shell_pid != pid)
		return 0;

	state->console_shell_pid = 0;
	state->console_shell_reaped = 1;
	return 1;
}

/* Consume the exact console-child completion in main context, not in handler. */
static inline int
pid1_signal_take_console_shell_reaped(pid1_signal_state_t *state)
{
	if (!state || !state->console_shell_reaped)
		return 0;
	state->console_shell_reaped = 0;
	return 1;
}

/*
 * A failed queued-work SIG_UNBLOCK must not fall through to normal wait-mask
 * setup: PID 1 could re-block the same signals before recovery succeeds.
 * Keep the main loop in bounded retry/reap mode, except when shutdown is
 * already pending and the terminal shutdown path must run.
 */
static inline int
pid1_signal_mask_recovery_retry_required(int recovery_pending,
					 int unblock_status,
					 int shutdown_pending)
{
	return recovery_pending != 0 && unblock_status != 0 &&
		shutdown_pending == 0;
}

/*
 * If SIGCHLD installation fails, signal delivery cannot wake PID 1. Keep a
 * permanent, bounded main-loop poll rather than leaving terminated children
 * as zombies.
 */
static inline int
pid1_signal_reap_polling_required(int sigchld_handler_status)
{
	return sigchld_handler_status != 0;
}

/* Polling can stop only after an installed handler is usable and unblocked. */
static inline int
pid1_signal_reap_polling_can_resume(int sigchld_handler_status,
				    int mask_recovery_status)
{
	return sigchld_handler_status == 0 && mask_recovery_status == 0;
}

/* Polling yields only while a child needs reaping or no console can be used. */
static inline int
pid1_signal_reap_polling_should_yield(int reap_polling, int noconsole,
				      int console_shell_pid)
{
	return reap_polling != 0 &&
		(noconsole != 0 || console_shell_pid > 0);
}

/* A failed recovery-shell fork must yield to the normal-context child poller. */
static inline int
pid1_signal_reap_polling_after_shell_start_failure_should_yield(
	int reap_polling, int console_shell_pid)
{
	return reap_polling != 0 && console_shell_pid <= 0;
}

/*
 * If the queued-work mask cannot be built, keep the interactive recovery
 * console alive while the normal-context child reaper remains active instead
 * of sleeping forever before the first shell or a later respawn.
 */
static inline int
pid1_signal_console_shell_recovery_start_allowed(int wait_mask_build_status,
						 int noconsole,
						 int shutdown_pending,
						 int console_shell_pid)
{
	return wait_mask_build_status != 0 && !noconsole &&
		!shutdown_pending && console_shell_pid <= 0;
}

/* A detached console child is safe with either an installed handler or polling. */
static inline int
pid1_signal_console_shell_async_allowed(int sigchld_handler_status,
					int reap_polling)
{
	return sigchld_handler_status == 0 || reap_polling != 0;
}

/* SIGCHLD masking prevents only an installed handler from racing PID publication. */
static inline int
pid1_signal_console_shell_sigchld_mask_required(int sigchld_handler_status)
{
	return sigchld_handler_status == 0;
}

/*
 * perror() reports the fork error but may itself change errno. If restoring
 * SIGCHLD delivery also failed, that failure takes precedence for the caller
 * because PID 1 must keep polling children until the mask is repaired.
 */
static inline int
pid1_signal_console_shell_fork_failure_errno(int fork_error, int mask_status)
{
	if (mask_status > 0)
		return mask_status;
	if (fork_error > 0)
		return fork_error;
	return EIO;
}

typedef pid_t (*pid1_signal_waitpid_fn)(pid_t, int *, int);

/*
 * Keep SIGCHLD handling bounded by both child count and EINTR retries. If
 * either budget is exhausted, publish a pending drain for PID 1's main loop
 * instead of losing the only wakeup for an already-exited child.
 */
static inline void
pid1_signal_reap_available_children(pid1_signal_state_t *state,
				    pid1_signal_waitpid_fn wait_child)
{
	int saved_errno = errno;
	pid_t child_pid;

	if (state && wait_child) {
		unsigned int interruptions = 0;
		unsigned int reaped_children = 0;

		state->reap_pending = 0;
		for (;;) {
			errno = 0;
			child_pid = wait_child(-1, NULL, WNOHANG);
			if (child_pid > 0) {
				pid1_signal_record_child_reaped(
					state, (sig_atomic_t)child_pid);
				interruptions = 0;
				++reaped_children;
				if (reaped_children >= PID1_SIGNAL_REAP_MAX_CHILDREN) {
					state->reap_pending = 1;
					break;
				}
				continue;
			}
			if (child_pid < 0 && errno == EINTR) {
				if (interruptions >=
				    PID1_SIGNAL_REAP_MAX_EINTR_RETRIES) {
					state->reap_pending = 1;
					break;
				}
				++interruptions;
				continue;
			}
			/* ECHILD means the drain is complete; unexpected errors need retry. */
			if (child_pid < 0 && errno != ECHILD)
				state->reap_pending = 1;
			break;
		}
	}

	errno = saved_errno;
}

/* This routine is signal-context safe: it only reads/writes sig_atomic_t. */
static inline void
pid1_signal_record_event(pid1_signal_state_t *state, int sig)
{
	if (state->shutdown_pending)
		return;

	if (sig == SIGUSR1)
		state->usr1_pending = 1;
	else if (sig == SIGALRM)
		state->alarm_pending = 1;
}

/* A completed shutdown is terminal for PID 1 even when the halt hook returns. */
static inline int
pid1_signal_shutdown_quiesce_required(int shutdown_pending,
                                      int shutdown_handled)
{
	return shutdown_pending && shutdown_handled;
}

#endif
