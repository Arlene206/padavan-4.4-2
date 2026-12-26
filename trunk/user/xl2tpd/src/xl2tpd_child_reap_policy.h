#ifndef XL2TPD_CHILD_REAP_POLICY_H
#define XL2TPD_CHILD_REAP_POLICY_H

#include <sys/types.h>

/*
 * waitpid() makes a child's numeric PID reusable before returning to its
 * caller. Retire only the matching call's pppd identity immediately after
 * the successful reap so a later call_close() cannot signal a reused PID.
 */
static inline int
xl2tpd_retire_reaped_child(pid_t reaped_pid, pid_t *tracked_pid)
{
    if (reaped_pid <= 0 || tracked_pid == NULL ||
        *tracked_pid != reaped_pid)
        return 0;

    *tracked_pid = 0;
    return 1;
}

#endif /* XL2TPD_CHILD_REAP_POLICY_H */
