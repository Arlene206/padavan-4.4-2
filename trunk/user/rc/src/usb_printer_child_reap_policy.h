#ifndef USB_PRINTER_CHILD_REAP_POLICY_H
#define USB_PRINTER_CHILD_REAP_POLICY_H

#include <errno.h>
#include <signal.h>
#include <sys/types.h>

#include "rc_io_retry_policy.h"

typedef pid_t (*usb_printer_waitpid_fn)(pid_t child, int *status, int options);

/*
 * Reap a child whose exec failure was reported over the close-on-exec pipe.
 * Retry interruptions so an unrelated signal cannot strand the failed
 * launcher as a zombie. Callers use this after the exec-error _exit path or
 * after sending SIGKILL to an uncertain direct child and waiting for exit.
 */
static inline int
usb_printer_reap_failed_exec_child(pid_t child, int *status,
                                   usb_printer_waitpid_fn wait_child)
{
    unsigned int interruptions = 0;
    int saved_errno = errno;
    pid_t result;

    if (child <= 0 || !status || !wait_child) {
        errno = EINVAL;
        return EINVAL;
    }

    for (;;) {
        errno = 0;
        result = wait_child(child, status, 0);
        if (result == child) {
            errno = saved_errno;
            return 0;
        }
        if (result < 0 && errno == EINTR &&
            rc_io_retry_on_eintr(errno, &interruptions))
            continue;
        break;
    }

    if (result == 0 || errno <= 0)
        errno = ECHILD;
    return errno;
}

/*
 * A failed exec-pipe read leaves the direct child in an unknown state. It
 * may not have exec'd yet, so process-name cleanup cannot reliably find it.
 * Send SIGKILL to the exact child and reap it before scanning daemon names.
 */
typedef int (*usb_printer_kill_fn)(pid_t child, int signal_number);

static inline int
usb_printer_terminate_and_reap_child(pid_t child, int *status,
                                     usb_printer_kill_fn signal_child,
                                     usb_printer_waitpid_fn wait_child)
{
    unsigned int interruptions = 0;
    int signal_result, signal_error, reap_status;

    if (child <= 0 || !status || !signal_child || !wait_child) {
        errno = EINVAL;
        return EINVAL;
    }

    for (;;) {
        errno = 0;
        signal_result = signal_child(child, SIGKILL);
        if (signal_result == 0)
            break;

        signal_error = errno > 0 ? errno : EIO;
        if (rc_io_retry_on_eintr(signal_error, &interruptions))
            continue;
        if (signal_error == ESRCH)
            break;

        errno = signal_error;
        return signal_error;
    }

    /* Reaping is safe now: SIGKILL succeeded, or ESRCH proves no live child. */
    errno = 0;
    reap_status = usb_printer_reap_failed_exec_child(
        child, status, wait_child);
    if (reap_status == ECHILD) {
        /* A concurrent SIGCHLD reaper may already have collected the child. */
        errno = 0;
        return 0;
    }
    return reap_status;
}

#endif
