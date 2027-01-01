#ifndef PPPD_LOCKFILE_POLICY_H
#define PPPD_LOCKFILE_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

/*
 * Serialize stale UUCP lock removal and replacement across pppd instances.
 * The guard is a separate, persistent inode: unlinking/recreating the device
 * lock file must not allow a second process to bypass the advisory lock.
 */
static int
pppd_lockfile_guard_acquire(const char *path)
{
    int fd;
    int saved_errno;
    int lock_result;
    struct stat opened_status;
    struct stat named_status;

    if (path == NULL || path[0] == '\0') {
        errno = EINVAL;
        return -1;
    }

    fd = open(path, O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (fd < 0)
        return -1;

    if (fstat(fd, &opened_status) != 0)
        goto failed;
    if (!S_ISREG(opened_status.st_mode) || opened_status.st_nlink != 1 ||
        opened_status.st_uid != geteuid() ||
        (opened_status.st_mode & (S_IWGRP | S_IWOTH)) != 0) {
        errno = EPERM;
        goto failed;
    }

    do {
        lock_result = flock(fd, LOCK_EX);
    } while (lock_result < 0 && errno == EINTR);
    if (lock_result != 0)
        goto failed;

    /* Reject a pathname swapped while waiting for the advisory lock. */
    if (lstat(path, &named_status) != 0)
        goto failed;
    if (named_status.st_dev != opened_status.st_dev ||
        named_status.st_ino != opened_status.st_ino) {
        errno = ESTALE;
        goto failed;
    }

    return fd;

failed:
    saved_errno = errno;
    (void)close(fd);
    errno = saved_errno;
    return -1;
}

static int
pppd_lockfile_guard_release(int fd)
{
    if (fd < 0) {
        errno = EINVAL;
        return -1;
    }
    return close(fd);
}

#endif /* PPPD_LOCKFILE_POLICY_H */
