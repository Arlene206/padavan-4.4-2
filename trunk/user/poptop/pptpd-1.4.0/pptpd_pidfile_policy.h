#ifndef PPTPD_PIDFILE_POLICY_H
#define PPTPD_PIDFILE_POLICY_H

#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define PPTPD_PIDFILE_MAX_EINTR 8U

typedef int (*pptpd_ftruncate_fn)(int, off_t);
typedef ssize_t (*pptpd_write_fn)(int, const void *, size_t);
typedef int (*pptpd_kill_fn)(pid_t, int);

/*
 * PID-file publication is part of daemon startup. If it fails after a
 * companion BCRELAY was started, terminate that child before returning.
 * ESRCH means it exited on its own and is therefore already cleaned up.
 */
static inline int
pptpd_cleanup_child_after_pidfile_failure(pid_t child_pid,
                                          pptpd_kill_fn kill_fn)
{
    if (child_pid <= 0)
        return 0;
    if (kill_fn == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (kill_fn(child_pid, SIGTERM) == 0)
        return 0;
    if (errno == ESRCH) {
        errno = 0;
        return 0;
    }
    if (errno == 0)
        errno = EIO;
    return -1;
}

static inline int
pptpd_pidfile_fd_is_safe_with_stat(int fd, uid_t owner, struct stat *st)
{
    if (fd < 0 || st == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (fstat(fd, st) != 0)
        return -1;
    if (!S_ISREG(st->st_mode)) {
        errno = EINVAL;
        return -1;
    }
    if (st->st_uid != owner || st->st_nlink != 1 ||
        (st->st_mode & (S_IWGRP | S_IWOTH))) {
        errno = EPERM;
        return -1;
    }
    return 0;
}

static inline int
pptpd_pidfile_fd_is_safe(int fd, uid_t owner)
{
    struct stat st;

    return pptpd_pidfile_fd_is_safe_with_stat(fd, owner, &st);
}

/*
 * Only remove the path if it still names the file this process opened.
 * lstat() also ensures a replacement symlink is never followed or removed.
 */
static inline int
pptpd_pidfile_path_matches(const char *path, dev_t device, ino_t inode)
{
    struct stat st;

    if (path == NULL || path[0] == '\0') {
        errno = EINVAL;
        return -1;
    }
    if (lstat(path, &st) != 0)
        return -1;
    if (!S_ISREG(st.st_mode) || st.st_nlink != 1 ||
        st.st_dev != device || st.st_ino != inode) {
        errno = ESTALE;
        return -1;
    }
    return 0;
}

/* Remove only the pathname that still names the descriptor's original inode. */
static inline int
pptpd_pidfile_unlink_if_same(const char *path, dev_t device, ino_t inode)
{
    if (pptpd_pidfile_path_matches(path, device, inode) != 0) {
        if (errno == ENOENT)
            return 0;
        return -1;
    }
    return unlink(path);
}

static inline int
pptpd_pidfile_write_record_with_state(int fd, pid_t pid,
                                      pptpd_ftruncate_fn truncate_fn,
                                      pptpd_write_fn write_fn,
                                      int *did_truncate)
{
    char record[32];
    int length;
    size_t written = 0;
    unsigned int interrupts = 0;

    if (did_truncate != NULL)
        *did_truncate = 0;
    if (fd < 0 || pid <= 1 || !truncate_fn || !write_fn) {
        errno = EINVAL;
        return -1;
    }
    length = snprintf(record, sizeof(record), "%ld\n", (long)pid);
    if (length <= 0 || (size_t)length >= sizeof(record)) {
        errno = EOVERFLOW;
        return -1;
    }
    if (truncate_fn(fd, 0) != 0)
        return -1;
    if (did_truncate != NULL)
        *did_truncate = 1;

    while (written < (size_t)length) {
        ssize_t n = write_fn(fd, record + written, (size_t)length - written);
        if (n < 0) {
            if (errno == EINTR && ++interrupts <= PPTPD_PIDFILE_MAX_EINTR)
                continue;
            if (errno == EINTR)
                errno = EINTR;
            else if (errno == 0)
                errno = EIO;
            return -1;
        }
        if (n == 0 || (size_t)n > (size_t)length - written) {
            errno = EIO;
            return -1;
        }
        written += (size_t)n;
        interrupts = 0;
    }
    return 0;
}

static inline int
pptpd_pidfile_write_record_with(int fd, pid_t pid,
                                pptpd_ftruncate_fn truncate_fn,
                                pptpd_write_fn write_fn)
{
    return pptpd_pidfile_write_record_with_state(fd, pid, truncate_fn,
                                                 write_fn, NULL);
}

static inline int
pptpd_pidfile_system_truncate(int fd, off_t length)
{
    return ftruncate(fd, length);
}

static inline ssize_t
pptpd_pidfile_system_write(int fd, const void *data, size_t length)
{
    return write(fd, data, length);
}

static inline int
pptpd_pidfile_write_record(int fd, pid_t pid)
{
    return pptpd_pidfile_write_record_with(fd, pid,
                                           pptpd_pidfile_system_truncate,
                                           pptpd_pidfile_system_write);
}

#endif
