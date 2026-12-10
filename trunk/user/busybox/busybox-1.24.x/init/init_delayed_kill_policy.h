#ifndef PADAVAN_BUSYBOX_INIT_DELAYED_KILL_POLICY_H
#define PADAVAN_BUSYBOX_INIT_DELAYED_KILL_POLICY_H

#include <errno.h>
#include <sys/types.h>
#include <unistd.h>

typedef pid_t (*init_delayed_kill_waitpid_fn)(pid_t, int *, int);
typedef void (*init_delayed_kill_service_fn)(void);

/*
 * Wait for this exact timer child. A caught signal must not trap PID 1 in an
 * EINTR retry loop without servicing urgent shutdown/restart events. ECHILD
 * is accepted because a signal-safe reaper may already have queued this PID.
 */
static inline int init_delayed_kill_reap_child(
    pid_t pid, init_delayed_kill_waitpid_fn wait_child,
    init_delayed_kill_service_fn service_signals)
{
    pid_t waited;

    if (pid <= 0 || !wait_child)
        return EINVAL;

    for (;;) {
        errno = 0;
        waited = wait_child(pid, NULL, 0);
        if (waited == pid)
            return 0;
        if (waited < 0 && errno == EINTR) {
            if (service_signals)
                service_signals();
            continue;
        }
        if (waited < 0 && errno == ECHILD)
            return 0;
        if (waited < 0)
            return errno > 0 ? errno : EIO;
        return EIO;
    }
}

/*
 * A delayed SIGKILL is authorized only for a positive PID with a captured
 * generation that procfs has just confirmed is still current. Vanished,
 * reused, and unreadable process IDs must be skipped.
 */
/* sleep() returns the unslept remainder when a handled signal interrupts it. */
static inline void init_delayed_kill_wait(unsigned int seconds)
{
	while (seconds != 0)
		seconds = sleep(seconds);
}

static inline pid_t init_delayed_kill_track_child_pid(pid_t child_pid)
{
	return child_pid > 0 ? child_pid : (pid_t)0;
}

static inline pid_t
init_delayed_kill_after_reap(pid_t timer_child_pid, pid_t reaped_pid)
{
	return timer_child_pid > 0 && timer_child_pid == reaped_pid
		? (pid_t)0 : timer_child_pid;
}

static inline int
init_delayed_kill_is_authorized(pid_t pid,
                                unsigned long long expected_start_time,
                                int generation_status)
{
	return pid > 0 && expected_start_time != 0 && generation_status == 1;
}

#endif /* PADAVAN_BUSYBOX_INIT_DELAYED_KILL_POLICY_H */
