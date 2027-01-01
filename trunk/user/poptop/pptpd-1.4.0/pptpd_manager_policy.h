#ifndef PPTPD_MANAGER_POLICY_H
#define PPTPD_MANAGER_POLICY_H
#include <errno.h>
#include <sys/types.h>

/*
 * A PID becomes reusable as soon as waitpid() reaps it. Clear only the exact
 * tracked companion child so later shutdown cannot signal a reused PID.
 */
static inline int
pptpd_clear_reaped_child_pid(pid_t reaped_pid, pid_t *tracked_child_pid)
{
    if (reaped_pid <= 0 || tracked_child_pid == NULL ||
        *tracked_child_pid != reaped_pid)
        return 0;

    *tracked_child_pid = 0;
    return 1;
}

/* Return failures to pptpd.c, which owns companion daemons such as BCrelay. */
static inline int
pptpd_manager_error_status(int saved_errno)
{
    errno = saved_errno > 0 ? saved_errno : EIO;
    return -1;
}
#endif
