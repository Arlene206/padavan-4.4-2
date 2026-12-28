#ifndef USB_PRINTER_CHILD_REAP_POLICY_H
#define USB_PRINTER_CHILD_REAP_POLICY_H

#include <errno.h>
#include <signal.h>
#include <sys/types.h>

#include "rc_io_retry_policy.h"

typedef int (*usb_printer_sigmask_fn)(int, const sigset_t *, sigset_t *);
typedef int (*usb_printer_sigemptyset_fn)(sigset_t *);
typedef int (*usb_printer_sigaddset_fn)(sigset_t *, int);

/*
 * PID 1 reaps all children from its SIGCHLD handler. Save the caller's exact
 * mask and block SIGCHLD around fork/exec handshake so the direct child stays
 * waitable by its launcher, not by the asynchronous waitpid(-1) reaper.
 */
static inline int
usb_printer_sigchld_block_with_ops(sigset_t *saved_mask,
                                   usb_printer_sigemptyset_fn empty_set,
                                   usb_printer_sigaddset_fn add_set,
                                   usb_printer_sigmask_fn update_mask)
{
    sigset_t child_mask;

    if (!saved_mask || !empty_set || !add_set || !update_mask) {
        errno = EINVAL;
        return EINVAL;
    }
    errno = 0;
    if (empty_set(&child_mask) < 0)
        return errno > 0 ? errno : EIO;
    errno = 0;
    if (add_set(&child_mask, SIGCHLD) < 0)
        return errno > 0 ? errno : EIO;
    errno = 0;
    if (update_mask(SIG_BLOCK, &child_mask, saved_mask) < 0)
        return errno > 0 ? errno : EIO;
    return 0;
}

static inline int
usb_printer_sigchld_restore_mask_with_ops(
    const sigset_t *saved_mask, usb_printer_sigmask_fn update_mask)
{
    if (!saved_mask || !update_mask) {
        errno = EINVAL;
        return EINVAL;
    }
    errno = 0;
    if (update_mask(SIG_SETMASK, saved_mask, NULL) < 0)
        return errno > 0 ? errno : EIO;
    return 0;
}

/*
 * Do not treat a daemon-name scan as proof of rollback while the direct
 * pre-exec child may still be alive, or while PID1's SIGCHLD mask is unknown.
 * Prefer the first cleanup error so callers retain deterministic errno.
 */
static inline int
usb_printer_exec_cleanup_status(int reap_status, int mask_restore_status)
{
    if (reap_status != 0)
        return reap_status > 0 ? reap_status : EIO;
    if (mask_restore_status != 0)
        return mask_restore_status > 0 ? mask_restore_status : EIO;
    return 0;
}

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
