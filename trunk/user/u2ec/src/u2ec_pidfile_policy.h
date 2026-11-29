#ifndef U2EC_PIDFILE_POLICY_H
#define U2EC_PIDFILE_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

/*
 * PID files are privileged filesystem writes. Reject links, aliases, special
 * files, foreign owners and writable-by-others files before truncating any
 * existing inode. The descriptor remains bound to the checked inode.
 */
static inline int
u2ec_pidfile_metadata_valid(mode_t mode, uid_t expected_owner,
                            uid_t actual_owner, nlink_t link_count)
{
    return S_ISREG(mode) && actual_owner == expected_owner &&
           link_count == 1 &&
           (mode & (S_IWGRP | S_IWOTH)) == 0;
}

static inline int
u2ec_publish_pidfile(const char *path, pid_t pid)
{
    char pid_text[32];
    struct stat status;
    int fd, length, saved_errno;
    size_t written = 0;

    if (!path || path[0] == '\0' || pid <= 0) {
        errno = EINVAL;
        return -1;
    }

    length = snprintf(pid_text, sizeof(pid_text), "%ld", (long)pid);
    if (length <= 0 || (size_t)length >= sizeof(pid_text)) {
        errno = EOVERFLOW;
        return -1;
    }

    fd = open(path, O_WRONLY | O_CREAT | O_NOFOLLOW, 0644);
    if (fd < 0)
        return -1;

    if (fstat(fd, &status) < 0)
        goto fail;
    if (!u2ec_pidfile_metadata_valid(status.st_mode, geteuid(),
                                     status.st_uid, status.st_nlink)) {
        errno = EINVAL;
        goto fail;
    }
    if (fchmod(fd, 0644) < 0)
        goto fail;
    if (ftruncate(fd, 0) < 0)
        goto fail;

    while (written < (size_t)length) {
        ssize_t result = write(fd, pid_text + written,
                               (size_t)length - written);

        if (result > 0) {
            written += (size_t)result;
        } else if (result < 0 && errno == EINTR) {
            continue;
        } else {
            if (result == 0)
                errno = EIO;
            goto fail;
        }
    }

    if (close(fd) < 0)
        return -1;
    return 0;

fail:
    saved_errno = errno ? errno : EIO;
    (void)close(fd);
    errno = saved_errno;
    return -1;
}

#endif /* U2EC_PIDFILE_POLICY_H */
