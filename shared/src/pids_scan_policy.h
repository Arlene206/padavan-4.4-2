#ifndef PADAVAN_PIDS_SCAN_POLICY_H
#define PADAVAN_PIDS_SCAN_POLICY_H

#include <stdlib.h>

/*
 * argv0 and argv_len describe only the current procfs entry. procps_scan()
 * reuses its status object for the next PID, including paths that fail before
 * /cmdline is read, so discard the previous command line before any such exit.
 */
static inline void
pids_scan_reset_argv(char **argv0, unsigned int *argv_len)
{
    if (argv0 && *argv0) {
        free(*argv0);
        *argv0 = NULL;
    }

    if (argv_len)
        *argv_len = 0;
}

#endif /* PADAVAN_PIDS_SCAN_POLICY_H */
