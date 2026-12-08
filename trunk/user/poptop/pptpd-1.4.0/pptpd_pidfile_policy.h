#ifndef PPTPD_PIDFILE_POLICY_H
#define PPTPD_PIDFILE_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define PPTPD_PIDFILE_MAX_EINTR 8U

typedef int (*pptpd_ftruncate_fn)(int, off_t);
typedef ssize_t (*pptpd_write_fn)(int, const void *, size_t);

static inline int
pptpd_pidfile_fd_is_safe(int fd, uid_t owner)
{
    struct stat st;

    if (fd < 0) {
        errno = EINVAL;
        return -1;
    }
    if (fstat(fd, &st) != 0)
        return -1;
    if (!S_ISREG(st.st_mode)) {
        errno = EINVAL;
        return -1;
    }
    if (st.st_uid != owner || st.st_nlink != 1 ||
        (st.st_mode & (S_IWGRP | S_IWOTH))) {
        errno = EPERM;
        return -1;
    }
    return 0;
}

static inline int
pptpd_pidfile_write_record_with(int fd, pid_t pid,
                                pptpd_ftruncate_fn truncate_fn,
                                pptpd_write_fn write_fn)
{
    char record[32];
    int length;
    size_t written = 0;
    unsigned int interrupts = 0;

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
