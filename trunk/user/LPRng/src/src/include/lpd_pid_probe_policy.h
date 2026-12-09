#ifndef LPD_PID_PROBE_POLICY_H
#define LPD_PID_PROBE_POLICY_H

#include <errno.h>
#include <sys/types.h>

/*
 * kill(pid, 0) reports EPERM when a process exists but is not signalable.
 * Only ESRCH proves that a positive PID is gone; every other failed probe is
 * UNKNOWN and must remain active so queue recovery cannot duplicate a worker.
 * Zero and negative values are process-group selectors, not server PIDs.
 */
static int
lpd_pid_probe_is_alive(pid_t pid, int probe_status, int probe_errno)
{
    if (pid <= 0)
        return 0;
    if (probe_status < 0 && probe_errno == ESRCH)
        return 0;
    return 1;
}

#endif
