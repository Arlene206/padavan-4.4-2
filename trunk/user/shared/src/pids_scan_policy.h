#ifndef PADAVAN_PIDS_SCAN_POLICY_H
#define PADAVAN_PIDS_SCAN_POLICY_H

#include <errno.h>
#include <stdlib.h>
#include <sys/types.h>

enum pids_scan_read_result {
    PIDS_SCAN_READ_ERROR = -1,
    PIDS_SCAN_READ_VANISHED = 0,
    PIDS_SCAN_READ_EMPTY = 1,
    PIDS_SCAN_READ_DATA = 2
};

/* Only a process that vanished during the procfs walk is a normal race. */
static inline enum pids_scan_read_result
pids_scan_classify_read(ssize_t count, int error, int empty_is_valid)
{
    if (count < 0)
        return (error == ENOENT || error == ESRCH) ?
            PIDS_SCAN_READ_VANISHED : PIDS_SCAN_READ_ERROR;
    if (count == 0)
        return empty_is_valid ? PIDS_SCAN_READ_EMPTY : PIDS_SCAN_READ_ERROR;
    return PIDS_SCAN_READ_DATA;
}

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
