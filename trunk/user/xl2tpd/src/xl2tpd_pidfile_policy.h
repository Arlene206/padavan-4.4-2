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
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/file.h>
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



/* Keep one persistent lock inode for the entire daemon lifetime. */
static inline int
xl2tpd_pidfile_open_lock(const char *pidfile, uid_t owner)
{
    char lock_path[1024];
    struct stat status;
    int path_length;
    int fd;
    int saved_errno;

    if (!pidfile || !pidfile[0]) {
        errno = EINVAL;
        return -1;
    }
    path_length = snprintf(lock_path, sizeof(lock_path), "%s.lock", pidfile);
    if (path_length < 0 || (size_t)path_length >= sizeof(lock_path)) {
        errno = ENAMETOOLONG;
        return -1;
    }

    fd = open(lock_path, O_RDWR | O_CREAT | O_NOFOLLOW |
              O_NONBLOCK | O_CLOEXEC, 0600);
    if (fd < 0)
        return -1;
    if (fstat(fd, &status) != 0)
        goto fail;
    if (!S_ISREG(status.st_mode) || status.st_uid != owner ||
        status.st_nlink != 1) {
        errno = EPERM;
        goto fail;
    }
    if (flock(fd, LOCK_EX | LOCK_NB) != 0)
        goto fail;
    return fd;

fail:
    saved_errno = errno ? errno : EIO;
    (void)close(fd);
    errno = saved_errno;
    return -1;
}

static inline int
xl2tpd_pidfile_fd_is_owned_regular_file(int fd, uid_t owner)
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
    if (status.st_uid != owner || status.st_nlink != 1) {
        errno = EPERM;
        return -1;
    }
    return 0;
}

typedef ssize_t (*xl2tpd_pidfile_write_fn)(int, const void *, size_t);

static inline int
xl2tpd_pidfile_write_all_with(int fd, const char *buffer, size_t length,
                              xl2tpd_pidfile_write_fn writer)
{
    size_t offset;
    ssize_t count;

    if ((!buffer && length != 0) || !writer) {
        errno = EINVAL;
        return -1;
    }

    offset = 0;
    while (offset < length) {
        count = writer(fd, buffer + offset, length - offset);
        if (count < 0) {
            if (errno == EINTR)
                continue;
            if (errno == 0)
                errno = EIO;
            return -1;
        }
        if (count == 0 || (size_t)count > length - offset) {
            errno = EIO;
            return -1;
        }
        offset += (size_t)count;
    }
    return 0;
}

static inline int
xl2tpd_pidfile_write_all(int fd, const char *buffer, size_t length)
{
    return xl2tpd_pidfile_write_all_with(fd, buffer, length, write);
}

/* 1 = removed exact inode, 0 = absent/replaced, -1 = I/O failure. */
static inline int
xl2tpd_pidfile_unlink_if_same(const char *path, dev_t device, ino_t inode)
{
    struct stat status;

    if (!path || !path[0]) {
        errno = EINVAL;
        return -1;
    }
    if (lstat(path, &status) != 0) {
        if (errno == ENOENT)
            return 0;
        return -1;
    }
    if (!S_ISREG(status.st_mode) || status.st_dev != device ||
        status.st_ino != inode)
        return 0;
    if (unlink(path) != 0) {
        if (errno == ENOENT)
            return 0;
        return -1;
    }
    return 1;
}

/* Publish only through an owned regular inode and remove partial output. */
static inline int
xl2tpd_pidfile_publish(const char *path, pid_t pid, uid_t owner,
                       dev_t *device_out, ino_t *inode_out)
{
    char buffer[64];
    struct stat status;
    struct stat path_status;
    int fd;
    int length;
    int saved_errno;
    int have_identity;

    if (!path || !path[0] || pid <= 1 || !device_out || !inode_out) {
        errno = EINVAL;
        return -1;
    }

    fd = open(path, O_WRONLY | O_CREAT | O_NOFOLLOW |
              O_NONBLOCK | O_CLOEXEC, 0640);
    if (fd < 0)
        return -1;

    have_identity = 0;
    if (xl2tpd_pidfile_fd_is_owned_regular_file(fd, owner) != 0)
        goto fail;
    if (fstat(fd, &status) != 0)
        goto fail;
    have_identity = 1;
    if (ftruncate(fd, 0) != 0)
        goto fail;

    length = snprintf(buffer, sizeof(buffer), "%ld\n", (long)pid);
    if (length < 0 || (size_t)length >= sizeof(buffer)) {
        errno = EOVERFLOW;
        goto fail;
    }
    if (xl2tpd_pidfile_write_all(fd, buffer, (size_t)length) != 0)
        goto fail;
    if (fsync(fd) != 0)
        goto fail;
    if (fstat(fd, &status) != 0)
        goto fail;

    if (close(fd) != 0) {
        fd = -1;
        saved_errno = errno ? errno : EIO;
        (void)xl2tpd_pidfile_unlink_if_same(path, status.st_dev,
                                            status.st_ino);
        errno = saved_errno;
        return -1;
    }
    fd = -1;

    if (lstat(path, &path_status) != 0)
        return -1;
    if (!S_ISREG(path_status.st_mode) ||
        path_status.st_dev != status.st_dev ||
        path_status.st_ino != status.st_ino) {
        errno = ESTALE;
        return -1;
    }

    *device_out = status.st_dev;
    *inode_out = status.st_ino;
    return 0;

fail:
    saved_errno = errno ? errno : EIO;
    if (fd >= 0) {
        if (!have_identity &&
            fstat(fd, &status) == 0 &&
            S_ISREG(status.st_mode) &&
            status.st_uid == owner && status.st_nlink == 1)
            have_identity = 1;
        (void)close(fd);
        if (have_identity)
            (void)xl2tpd_pidfile_unlink_if_same(path, status.st_dev,
                                                status.st_ino);
    }
    errno = saved_errno;
    return -1;
}

#endif /* XL2TPD_PIDFILE_POLICY_H */
