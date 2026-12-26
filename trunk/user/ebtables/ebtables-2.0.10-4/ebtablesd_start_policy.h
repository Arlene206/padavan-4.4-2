#ifndef EBTABLESD_START_POLICY_H
#define EBTABLESD_START_POLICY_H

#include <errno.h>
#include <unistd.h>

#include "ebtables_wait_policy.h"

/*
 * Create the daemon's private pipe directory and verify the exact mkdir child.
 * A failed exec must not look like success, and waiting must not reap another
 * child owned by the ebtablesd process.
 */
static inline int
ebtablesd_prepare_pipe_directory(char *const argv[],
                                 ebtables_waitpid_callback waitpid_fn)
{
    pid_t child;
    int child_status;

    if (argv == NULL || argv[0] == NULL || argv[0][0] == '\0' ||
        waitpid_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    child = fork();
    if (child < 0)
        return -1;
    if (child == 0) {
        execvp(argv[0], argv);
        _exit(127);
    }

    return ebtables_wait_for_child(child, &child_status, waitpid_fn);
}

#endif /* EBTABLESD_START_POLICY_H */
