#ifndef PADAVAN_PROCESS_READDIR_POLICY_H
#define PADAVAN_PROCESS_READDIR_POLICY_H

#include <dirent.h>
#include <errno.h>

#include "process_io_retry_policy.h"

typedef struct dirent *(*process_readdir_callback)(DIR *directory);

/*
 * Return 1 for an entry, 0 for clean EOF, and -1 for a read error.
 * readdir() uses errno to distinguish EOF from failure; clear stale errno
 * before every attempt and retry transient EINTR within a fixed budget.
 */
static inline int
process_readdir_next(process_readdir_callback callback, DIR *directory,
                     struct dirent **entry)
{
    unsigned int interruptions = 0;

    if (!callback || !directory || !entry) {
        errno = EINVAL;
        return -1;
    }

    for (;;) {
        errno = 0;
        *entry = callback(directory);
        if (*entry)
            return 1;
        if (errno == 0)
            return 0;
        if (errno != EINTR ||
            process_io_retry_interrupted(&interruptions) != 0)
            return -1;
    }
}

#endif /* PADAVAN_PROCESS_READDIR_POLICY_H */
