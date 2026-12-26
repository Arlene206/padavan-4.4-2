#ifndef TIMEOUT_WAIT_POLICY_H
#define TIMEOUT_WAIT_POLICY_H

#include <errno.h>
#include <sys/types.h>

typedef pid_t (*timeout_waitpid_fn)(pid_t child, int *status, int options);
typedef unsigned int (*timeout_sleep_fn)(unsigned int seconds);

/*
 * sleep() returns the unslept remainder when a caught signal interrupts it.
 * Do not let repeated signals consume a timeout interval early.
 */
static inline int
timeout_sleep_full_interval(unsigned int seconds, timeout_sleep_fn sleep_fn)
{
    if (sleep_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    while (seconds != 0)
        seconds = sleep_fn(seconds);

    return 0;
}

/*
 * timeout's vforked monitor must exit successfully before the wrapper execs
 * the requested program.  A caught signal must not make us inspect an
 * untouched status word or launch the command while the monitor is alive.
 */
static inline int
timeout_wait_for_child(pid_t child, int *status,
                       timeout_waitpid_fn waitpid_fn)
{
    pid_t waited;

    if (child <= 0 || status == NULL || waitpid_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    do {
        waited = waitpid_fn(child, status, 0);
    } while (waited < 0 && errno == EINTR);

    if (waited != child) {
        if (waited >= 0)
            errno = ECHILD;
        return -1;
    }

    return 0;
}

#endif /* TIMEOUT_WAIT_POLICY_H */
