#ifndef BCRELAY_DAEMON_POLICY_H
#define BCRELAY_DAEMON_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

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

/*
 * A close-on-exec pipe distinguishes a successful execve (EOF) from a child
 * setup/exec failure (one errno value). Short status records are corruption.
 *
 * Return 0 when exec succeeded, 1 when the child reported an error, or -1
 * when the status channel itself failed.
 */
static inline int
bcrelay_daemon_read_child_status(int fd, int *child_errno)
{
        size_t received;
        char *target;

        if (fd < 0 || child_errno == NULL) {
                errno = EINVAL;
                return -1;
        }
        *child_errno = 0;
        received = 0;
        target = (char *)child_errno;
        while (received < sizeof(*child_errno)) {
                ssize_t count = read(fd, target + received,
                                     sizeof(*child_errno) - received);
                if (count < 0) {
                        if (errno == EINTR)
                                continue;
                        return -1;
                }
                if (count == 0) {
                        if (received == 0)
                                return 0;
                        errno = EIO;
                        return -1;
                }
                received += (size_t)count;
        }
        return 1;
}

static inline int
bcrelay_daemon_write_child_status(int fd, int child_errno)
{
        size_t written;
        const char *source;

        if (fd < 0) {
                errno = EINVAL;
                return -1;
        }
        written = 0;
        source = (const char *)&child_errno;
        while (written < sizeof(child_errno)) {
                ssize_t count = write(fd, source + written,
                                      sizeof(child_errno) - written);
                if (count < 0) {
                        if (errno == EINTR)
                                continue;
                        return -1;
                }
                if (count == 0) {
                        errno = EIO;
                        return -1;
                }
                written += (size_t)count;
        }
        return 0;
}

/*
 * Unlike the exec handshake, a forked child must explicitly acknowledge
 * completed setup. EOF alone can also mean that the child died unexpectedly.
 *
 * Return 0 on an explicit success record, 1 on a reported child error, and
 * -1 when the child exits without a complete status record or the channel
 * itself fails.
 */
static inline int
bcrelay_daemon_read_fork_status(int fd, int *child_errno)
{
        int result;

        result = bcrelay_daemon_read_child_status(fd, child_errno);
        if (result == 0) {
                errno = EIO;
                return -1;
        }
        if (result < 0)
                return -1;
        if (*child_errno < 0) {
                errno = EIO;
                return -1;
        }
        if (*child_errno > 0) {
                errno = *child_errno;
                return 1;
        }
        return 0;
}

/*
 * The libc daemon() path must not silently continue in the foreground when
 * detachment fails. Keep the call injectable so the failure contract can
 * be covered without forking or changing the test process session.
 */
typedef int (*bcrelay_daemon_function)(int nochdir, int noclose);

static inline int
bcrelay_daemonize_checked(bcrelay_daemon_function daemonize, int *error_out)
{
        int result;
        int saved_errno;

        if (error_out == NULL) {
                errno = EINVAL;
                return -1;
        }
        *error_out = 0;
        if (daemonize == NULL) {
                *error_out = EINVAL;
                errno = EINVAL;
                return -1;
        }

        errno = 0;
        result = daemonize(0, 1);
        if (result != 0) {
                saved_errno = errno > 0 ? errno : EIO;
                *error_out = saved_errno;
                errno = saved_errno;
                return -1;
        }
        return 0;
}

#endif
