/*
 * Safe PID-file parsing and owner identity checks for the Firefly daemon.
 */
#ifndef FIREFLY_PIDFILE_POLICY_H
#define FIREFLY_PIDFILE_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "../../../shared/src/process_pidfile_record.h"

#define FIREFLY_PIDFILE_READ_MAX_INTERRUPTS 8U

typedef ssize_t (*firefly_pidfile_read_fn)(int fd, void *buffer, size_t count);

/* Read one bounded record, allowing only a finite run of EINTR retries.
 * Positive progress resets the interruption budget. */
static inline int
firefly_pidfile_read_record_with(int fd, char *buffer, size_t capacity,
                                 size_t *length_out,
                                 firefly_pidfile_read_fn read_fn)
{
    size_t used = 0;
    unsigned int consecutive_interrupts = 0;

    if (fd < 0 || !buffer || capacity < 2 || !length_out || !read_fn) {
        errno = EINVAL;
        return -1;
    }

    while (used < capacity - 1) {
        ssize_t count = read_fn(fd, buffer + used, capacity - 1 - used);

        if (count < 0) {
            if (errno == EINTR) {
                if (++consecutive_interrupts <= FIREFLY_PIDFILE_READ_MAX_INTERRUPTS)
                    continue;
                errno = EINTR;
            } else if (errno == 0) {
                errno = EIO;
            }
            return -1;
        }
        if (count == 0)
            break;
        if ((size_t)count > capacity - 1 - used) {
            errno = EIO;
            return -1;
        }

        used += (size_t)count;
        consecutive_interrupts = 0;
    }

    if (used == capacity - 1) {
        errno = EOVERFLOW;
        return -1;
    }

    *length_out = used;
    return 0;
}

static inline int
firefly_pidfile_read_record(int fd, char *buffer, size_t capacity,
                            size_t *length_out)
{
    return firefly_pidfile_read_record_with(fd, buffer, capacity,
                                            length_out, read);
}
#define FIREFLY_PIDFILE_WRITE_MAX_INTERRUPTS 8U

typedef ssize_t (*firefly_pidfile_write_fn)(int fd, const void *buffer, size_t count);

/* Write the complete record, with a finite consecutive EINTR retry budget. */
static inline int
firefly_pidfile_write_record_with(int fd, const char *buffer, size_t length,
                                   firefly_pidfile_write_fn write_fn)
{
    size_t written = 0;
    unsigned int consecutive_interrupts = 0;

    if (fd < 0 || (length > 0 && !buffer) || !write_fn) {
        errno = EINVAL;
        return -1;
    }

    while (written < length) {
        ssize_t count = write_fn(fd, buffer + written, length - written);

        if (count < 0) {
            if (errno == EINTR) {
                if (++consecutive_interrupts <= FIREFLY_PIDFILE_WRITE_MAX_INTERRUPTS)
                    continue;
                errno = EINTR;
            } else if (errno == 0) {
                errno = EIO;
            }
            return -1;
        }
        if (count == 0 || (size_t)count > length - written) {
            errno = EIO;
            return -1;
        }

        written += (size_t)count;
        consecutive_interrupts = 0;
    }

    return 0;
}

static inline int
firefly_pidfile_write_record(int fd, const char *buffer, size_t length)
{
    return firefly_pidfile_write_record_with(fd, buffer, length, write);
}

static inline int
firefly_pidfile_parse_pid(const char *text, size_t length, pid_t *pid_out)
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

/* PID STARTTIME records distinguish a recycled PID from its previous owner.
 * PID-only records stay supported for upgrade compatibility. */
static inline int
firefly_pidfile_parse_record(const char *text, size_t length,
                             pid_t *pid_out,
                             unsigned long long *start_time_out)
{
    size_t i, separator;
    unsigned long long start_time = 0;

    if (!text || !pid_out || !start_time_out || length == 0) {
        errno = EINVAL;
        return -1;
    }
    if (text[length - 1] == '\n')
        --length;
    if (length == 0) {
        errno = EINVAL;
        return -1;
    }

    separator = length;
    for (i = 0; i < length; ++i) {
        if (text[i] == ' ') {
            if (separator != length || i == 0 || i + 1 == length) {
                errno = EINVAL;
                return -1;
            }
            separator = i;
        } else if (text[i] < '0' || text[i] > '9') {
            errno = EINVAL;
            return -1;
        }
    }

    if (separator == length) {
        if (firefly_pidfile_parse_pid(text, length, pid_out) != 0)
            return -1;
        *start_time_out = 0;
        return 0;
    }
    if (firefly_pidfile_parse_pid(text, separator, pid_out) != 0)
        return -1;

    for (i = separator + 1; i < length; ++i) {
        unsigned int digit = (unsigned int)(text[i] - '0');
        if (start_time > 1844674407370955161ULL ||
            (start_time == 1844674407370955161ULL && digit > 5U)) {
            errno = ERANGE;
            return -1;
        }
        start_time = start_time * 10ULL + digit;
    }
    if (start_time == 0) {
        errno = EINVAL;
        return -1;
    }
    *start_time_out = start_time;
    return 0;
}

static inline int
firefly_pidfile_start_time_matches(unsigned long long expected,
                                   unsigned long long actual)
{
    if (expected == 0 || actual == 0) {
        errno = EINVAL;
        return -1;
    }
    if (expected != actual) {
        errno = ESTALE;
        return 0;
    }
    return 1;
}

/* Require a regular, singly-linked file owned by the caller and not writable
 * by group/other. Open with O_NOFOLLOW before applying this descriptor check. */
static inline int
firefly_pidfile_fd_is_safe_with_stat(int fd, uid_t expected_owner,
                                     struct stat *status)
{
    if (fd < 0 || status == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (fstat(fd, status) != 0)
        return -1;
    if (!S_ISREG(status->st_mode)) {
        errno = EINVAL;
        return -1;
    }
    if (status->st_uid != expected_owner || status->st_nlink != 1 ||
        (status->st_mode & (S_IWGRP | S_IWOTH))) {
        errno = EPERM;
        return -1;
    }
    return 0;
}

static inline int
firefly_pidfile_fd_is_safe(int fd, uid_t expected_owner)
{
    struct stat status;

    return firefly_pidfile_fd_is_safe_with_stat(fd, expected_owner, &status);
}

/* Return 1 when path still names the opened inode, 0 when it is absent or
 * has been replaced, and -1 for other inspection errors. */
static inline int
firefly_pidfile_path_is_same(const char *path,
                             const struct stat *opened_status)
{
    struct stat path_status;

    if (path == NULL || path[0] == '\0' || opened_status == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (lstat(path, &path_status) != 0) {
        if (errno == ENOENT)
            return 0;
        return -1;
    }
    if (!S_ISREG(path_status.st_mode) ||
        path_status.st_dev != opened_status->st_dev ||
        path_status.st_ino != opened_status->st_ino ||
        path_status.st_uid != opened_status->st_uid ||
        path_status.st_nlink != opened_status->st_nlink) {
        errno = ESTALE;
        return 0;
    }
    return 1;
}

/* Remove only the exact regular, singly-linked inode opened at startup. */
static inline int
firefly_pidfile_unlink_if_same(const char *path,
                               const struct stat *opened_status)
{
    int matches;

    matches = firefly_pidfile_path_is_same(path, opened_status);
    if (matches == 1)
        return unlink(path);
    if (matches == 0 && errno == ENOENT)
        return 0;
    if (matches == 0 && errno == 0)
        errno = ESTALE;
    return -1;
}

/* Return 1 for the same executable, 0 for a different/missing process,
 * and -1 when procfs cannot provide a trustworthy identity. */
static inline int
firefly_pidfile_process_executable_matches(pid_t pid, const char *proc_root)
{
    char self_exe[512];
    char process_exe[512];
    struct stat self_status;
    struct stat process_status;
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
firefly_pidfile_owner_matches(pid_t pid, pid_t current_pid,
                              const char *proc_root)
{
    if (pid <= 1 || pid == current_pid)
        return 0;
    return firefly_pidfile_process_executable_matches(pid, proc_root);
}

#endif /* FIREFLY_PIDFILE_POLICY_H */
