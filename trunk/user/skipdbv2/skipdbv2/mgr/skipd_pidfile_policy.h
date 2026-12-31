/*
 * Safe retirement of skipd's PID file on orderly shutdown.
 *
 * The socket-instance flock remains held by this process while this helper
 * runs. Do not unlink a path merely because it is named .skipd_pid: only a
 * regular, single-link file with our exact PID and the same opened inode may
 * be removed.
 */
#ifndef SKIPD_PIDFILE_POLICY_H
#define SKIPD_PIDFILE_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static inline int
skipd_pidfile_matches_pid(const char *contents, size_t length,
                          pid_t expected_pid)
{
    size_t position = 0;
    unsigned long value = 0;

    if (!contents || expected_pid <= 0 || length < 2U ||
        contents[length - 1U] != '\n') {
        errno = EINVAL;
        return -1;
    }

    while (position + 1U < length &&
           contents[position] >= '0' && contents[position] <= '9') {
        unsigned long digit = (unsigned long)(contents[position] - '0');

        if (value > ((unsigned long)INT_MAX - digit) / 10UL) {
            errno = ERANGE;
            return -1;
        }
        value = value * 10UL + digit;
        position++;
    }

    if (position == 0U || position + 1U != length || value == 0UL) {
        errno = EINVAL;
        return -1;
    }

    errno = 0;
    return value == (unsigned long)expected_pid ? 1 : 0;
}

/*
 * Return 1 when this process's PID file was removed, 0 when it was already
 * absent or is not owned by this process, and -1 on an unsafe/error state.
 * An unknown or replaced file is preserved.
 */
static inline int
skipd_pidfile_remove_if_owned(const char *path, pid_t expected_pid)
{
#ifdef O_NOFOLLOW
    int fd;
    int result = -1;
    int saved_errno;
    struct stat opened_stat;
    struct stat path_stat;
    char contents[32];
    size_t length = 0;

    if (!path || !*path || expected_pid <= 0) {
        errno = EINVAL;
        return -1;
    }

    fd = open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0) {
        if (errno == ENOENT) {
            errno = 0;
            return 0;
        }
        return -1;
    }

    if (fstat(fd, &opened_stat) != 0)
        goto out;
    if (!S_ISREG(opened_stat.st_mode) || opened_stat.st_nlink != 1 ||
        opened_stat.st_uid != geteuid()) {
        errno = EPERM;
        goto out;
    }

    for (;;) {
        ssize_t count;

        if (length == sizeof(contents)) {
            errno = EOVERFLOW;
            goto out;
        }
        count = read(fd, contents + length, sizeof(contents) - length);
        if (count < 0 && errno == EINTR)
            continue;
        if (count < 0)
            goto out;
        if (count == 0)
            break;
        length += (size_t)count;
    }

    result = skipd_pidfile_matches_pid(contents, length, expected_pid);
    if (result <= 0)
        goto out;

    if (lstat(path, &path_stat) != 0) {
        if (errno == ENOENT) {
            result = 0;
            errno = 0;
        } else {
            result = -1;
        }
        goto out;
    }
    if (!S_ISREG(path_stat.st_mode) || path_stat.st_nlink != 1 ||
        path_stat.st_uid != opened_stat.st_uid ||
        path_stat.st_dev != opened_stat.st_dev ||
        path_stat.st_ino != opened_stat.st_ino) {
        errno = EAGAIN;
        result = -1;
        goto out;
    }

    if (unlink(path) != 0) {
        if (errno == ENOENT) {
            result = 0;
            errno = 0;
        } else {
            result = -1;
        }
        goto out;
    }
    result = 1;
    errno = 0;

out:
    saved_errno = errno;
    if (close(fd) != 0 && result >= 0) {
        saved_errno = errno ? errno : EIO;
        result = -1;
    }
    errno = result < 0 ? saved_errno : 0;
    return result;
#else
    (void)path;
    (void)expected_pid;
    errno = ENOTSUP;
    return -1;
#endif
}

#endif /* SKIPD_PIDFILE_POLICY_H */
