#ifndef LPD_PID_PROBE_POLICY_H
#define LPD_PID_PROBE_POLICY_H

#include <errno.h>
#include <sys/types.h>

/*
 * kill(pid, 0) reports EPERM when a process exists but is not signalable.
 * Only positive PIDs are process identities; zero and negative values target
 * a process group and must never be accepted as a server PID.
 */
static int
lpd_pid_probe_is_alive(pid_t pid, int probe_status, int probe_errno)
{
    if (pid <= 0)
        return 0;
    if (probe_status == 0)
        return 1;
    return probe_status < 0 && probe_errno == EPERM;
}

#endif
