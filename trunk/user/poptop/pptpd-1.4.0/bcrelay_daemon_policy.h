#ifndef BCRELAY_DAEMON_POLICY_H
#define BCRELAY_DAEMON_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>

/*
 * Re-exec bcrelay with its original arguments plus a private child marker.
 * The marker makes main() bypass my_daemon(); this also handles grouped
 * short options and the long --daemon spelling.
 */
static inline int
bcrelay_build_daemon_child_argv(int argc, char *const argv[],
                                const char *binary, char ***argv_out)
{
        char **child_argv;
        size_t argument_count;
        size_t slot_count;
        size_t i;

        if (argv_out == NULL) {
                errno = EINVAL;
                return -1;
        }
        *argv_out = NULL;
        if (argc < 1 || argv == NULL || argv[0] == NULL ||
            binary == NULL || binary[0] == '\0') {
                errno = EINVAL;
                return -1;
        }

        argument_count = (size_t)argc;
        if (argument_count > (size_t)-1 / sizeof(*child_argv) - 2U) {
                errno = EOVERFLOW;
                return -1;
        }
        slot_count = argument_count + 2U;
        child_argv = (char **)malloc(slot_count * sizeof(*child_argv));
        if (child_argv == NULL)
                return -1;

        child_argv[0] = (char *)binary;
        for (i = 1; i < argument_count; ++i) {
                if (argv[i] == NULL) {
                        free(child_argv);
                        errno = EINVAL;
                        return -1;
                }
                child_argv[i] = argv[i];
        }
        child_argv[argument_count] = (char *)"--bcrelay-daemon-child";
        child_argv[argument_count + 1U] = NULL;
        *argv_out = child_argv;
        return 0;
}

#endif
