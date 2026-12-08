/*
 * PID-file validation helpers for xl2tpd.
 *
 * A numeric PID alone is not an identity: after a daemon exits the PID may be
 * reused by an unrelated process. Use the procfs executable inode to decide
 * whether a previous PID file belongs to another xl2tpd instance.
 */
#ifndef XL2TPD_PIDFILE_POLICY_H
#define XL2TPD_PIDFILE_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static inline int
xl2tpd_pidfile_parse_pid(const char *text, size_t length, pid_t *pid_out)
{
    unsigned long value = 0;
    size_t i;

    if (!text || !pid_out || length == 0) {
        errno = EINVAL;
        return -1;
    }
    if (text[length - 1] == '\n')
        --length;
    if (length == 0) {
        errno = EINVAL;
        return -1;
    }

    for (i = 0; i < length; ++i) {
        unsigned int digit;

        if (text[i] < '0' || text[i] > '9') {
            errno = EINVAL;
            return -1;
        }
        digit = (unsigned int)(text[i] - '0');
        if (value > ((unsigned long)INT_MAX - digit) / 10UL) {
            errno = ERANGE;
            return -1;
        }
        value = value * 10UL + digit;
    }

    if (value <= 1UL) {
        errno = EINVAL;
        return -1;
    }
    *pid_out = (pid_t)value;
    return 0;
}

/*
 * Return 1 for the same executable, 0 for a different/disappeared process,
 * and -1 when procfs cannot provide a trustworthy identity.
 */
static inline int
xl2tpd_pidfile_process_executable_matches(pid_t pid, const char *proc_root)
{
    char self_exe[512];
    char process_exe[512];
    struct stat self_status, process_status;
    int path_length;

    if (pid <= 1 || !proc_root || !proc_root[0]) {
        errno = EINVAL;
        return -1;
    }

    path_length = snprintf(self_exe, sizeof(self_exe), "%s/self/exe", proc_root);
    if (path_length < 0 || (size_t)path_length >= sizeof(self_exe)) {
        errno = ENAMETOOLONG;
        return -1;
    }
    if (stat(self_exe, &self_status) != 0)
        return -1;
    if (!S_ISREG(self_status.st_mode)) {
        errno = EPROTO;
        return -1;
    }

    path_length = snprintf(process_exe, sizeof(process_exe),
                           "%s/%ld/exe", proc_root, (long)pid);
    if (path_length < 0 || (size_t)path_length >= sizeof(process_exe)) {
        errno = ENAMETOOLONG;
        return -1;
    }
    if (stat(process_exe, &process_status) != 0) {
        if (errno == ENOENT || errno == ESRCH)
            return 0;
        return -1;
    }
    if (!S_ISREG(process_status.st_mode))
        return 0;

    return self_status.st_dev == process_status.st_dev &&
           self_status.st_ino == process_status.st_ino ? 1 : 0;
}

static inline int
xl2tpd_pidfile_open_error_is_missing(int error_number)
{
    return error_number == ENOENT;
}

static inline int
xl2tpd_pidfile_fd_is_regular_file(int fd)
{
    struct stat status;

    if (fd < 0) {
        errno = EINVAL;
        return -1;
    }
    if (fstat(fd, &status) != 0)
        return -1;
    if (!S_ISREG(status.st_mode)) {
        errno = EINVAL;
        return -1;
    }
    return 0;
}

static inline int
xl2tpd_pidfile_owner_matches(pid_t pid, pid_t current_pid,
                             const char *proc_root)
{
    if (pid <= 1 || pid == current_pid)
        return 0;
    return xl2tpd_pidfile_process_executable_matches(pid, proc_root);
}

#endif /* XL2TPD_PIDFILE_POLICY_H */
