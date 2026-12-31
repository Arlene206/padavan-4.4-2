/* SPDX-License-Identifier: GPL-2.0 */
#ifndef UDHCP_LEASE_FILE_READ_POLICY_H
#define UDHCP_LEASE_FILE_READ_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

enum udhcp_lease_file_read_status {
    UDHCP_LEASE_FILE_READ_ERROR = -1,
    UDHCP_LEASE_FILE_READ_EOF = 0,
    UDHCP_LEASE_FILE_READ_COMPLETE = 1
};

/*
 * full_read() returns zero only at EOF, a negative value on read failure,
 * and a positive byte count otherwise. A short positive record is corrupt,
 * not EOF; callers may retain earlier complete records and report the tail.
 */
static inline int
udhcp_lease_file_read_status(ssize_t bytes_read, size_t expected_size)
{
    if (bytes_read < 0)
        return UDHCP_LEASE_FILE_READ_ERROR;
    if (bytes_read == 0)
        return UDHCP_LEASE_FILE_READ_EOF;
    if ((size_t)bytes_read != expected_size)
        return UDHCP_LEASE_FILE_READ_ERROR;
    return UDHCP_LEASE_FILE_READ_COMPLETE;
}

/*
 * Lease state is privileged input. Do not follow a symlink or block on a
 * FIFO/device at the configured path; pin a regular file descriptor before
 * parsing so a later pathname replacement cannot redirect the read.
 */
static inline int
udhcp_lease_file_open_readonly(const char *path)
{
    struct stat st;
    int fd, saved_errno;

    if (!path || path[0] == '\0') {
        errno = EINVAL;
        return -1;
    }

    fd = open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0)
        return -1;

    if (fstat(fd, &st) != 0) {
        saved_errno = errno;
        close(fd);
        errno = saved_errno;
        return -1;
    }

    if (!S_ISREG(st.st_mode)) {
        close(fd);
        errno = EINVAL;
        return -1;
    }

    return fd;
}

/*
 * The writer can serialize at most max_records records. Reject oversized
 * input before iterating it so an untrusted/stale lease file cannot make
 * DHCP startup spend unbounded time skipping records the writer could never
 * have produced.
 */
static inline int
udhcp_lease_file_size_within_limit(off_t file_size, size_t max_records,
                                   size_t header_size, size_t record_size)
{
    size_t maximum_size;

    if (file_size < 0 || record_size == 0 ||
        max_records > ((size_t)-1 - header_size) / record_size)
        return 0;

    maximum_size = header_size + max_records * record_size;
    return (uintmax_t)file_size <= (uintmax_t)maximum_size;
}

#endif /* UDHCP_LEASE_FILE_READ_POLICY_H */
