#ifndef MTD_IO_RETRY_POLICY_H
#define MTD_IO_RETRY_POLICY_H
#include <errno.h>
#include <stdio.h>
#define MTD_IO_MAX_INTERRUPTS 8U

/* EAGAIN retries are opt-in; persistent no-progress interruptions are bounded. */
static int mtd_io_should_retry(unsigned int *interruptions, int retry_eagain)
{
    int error = errno;
    if (!interruptions) { errno = EINVAL; return 0; }
    if (error != EINTR && !(retry_eagain && error == EAGAIN)) return 0;
    if (*interruptions >= MTD_IO_MAX_INTERRUPTS) return 0;
    ++*interruptions;
    return 1;
}


typedef FILE *(*mtd_io_fopen_fn)(const char *path, const char *mode);

/* Retry interrupted opens of small, read-only control files such as /proc/mtd. */
static inline FILE *
mtd_io_fopen_with_retry(mtd_io_fopen_fn open_file, const char *path,
                        const char *mode)
{
    unsigned int interruptions = 0;

    if (!open_file || !path || !*path || !mode || !*mode) {
        errno = EINVAL;
        return NULL;
    }
    for (;;) {
        FILE *stream;

        errno = 0;
        stream = open_file(path, mode);
        if (stream)
            return stream;
        if (!mtd_io_should_retry(&interruptions, 0)) {
            if (errno == 0)
                errno = EIO;
            return NULL;
        }
    }
}

typedef char *(*mtd_io_fgets_fn)(char *buffer, int capacity, FILE *stream);
typedef int (*mtd_io_ferror_fn)(FILE *stream);
typedef void (*mtd_io_clearerr_fn)(FILE *stream);

/* Return 1 for a line, 0 for clean EOF, and -1 for a hard read error. */
static inline int
mtd_io_fgets_with_retry(mtd_io_fgets_fn get_line,
                        mtd_io_ferror_fn has_error,
                        mtd_io_clearerr_fn clear_error,
                        char *buffer, int capacity, FILE *stream)
{
    unsigned int interruptions = 0;

    if (!get_line || !has_error || !clear_error || !buffer ||
        capacity <= 0 || !stream) {
        errno = EINVAL;
        return -1;
    }

    for (;;) {
        char *line;
        int read_errno;

        errno = 0;
        line = get_line(buffer, capacity, stream);
        if (line)
            return 1;

        read_errno = errno;
        if (!has_error(stream)) {
            errno = 0;
            return 0;
        }
        if (read_errno == 0)
            read_errno = EIO;
        errno = read_errno;
        if (!mtd_io_should_retry(&interruptions, 0))
            return -1;
        clear_error(stream);
    }
}

typedef int (*mtd_io_open_fn)(const char *path, int flags, ...);

/* Retry interrupted device opens; never turn a signal into a missing MTD. */
static inline int
mtd_io_open_with_retry(mtd_io_open_fn open_file, const char *path, int flags)
{
    unsigned int interruptions = 0;

    if (!open_file || !path || !*path) {
        errno = EINVAL;
        return -1;
    }
    for (;;) {
        int fd;

        errno = 0;
        fd = open_file(path, flags);
        if (fd >= 0)
            return fd;
        if (!mtd_io_should_retry(&interruptions, 0)) {
            if (errno == 0)
                errno = EIO;
            return -1;
        }
    }
}

typedef int (*mtd_io_ioctl_fn)(int fd, unsigned long request, ...);

/*
 * Retry only EINTR for read-only queries and idempotent control operations.
 * Callers must not use this for destructive ioctls whose completion may be
 * ambiguous after interruption (for example MEMERASE).
 */
static inline int
mtd_io_ioctl_with_retry(mtd_io_ioctl_fn ioctl_file, int fd,
                        unsigned long request, void *argument)
{
    unsigned int interruptions = 0;

    if (!ioctl_file || fd < 0 || !argument) {
        errno = EINVAL;
        return -1;
    }
    for (;;) {
        int result;

        errno = 0;
        result = ioctl_file(fd, request, argument);
        if (result >= 0)
            return result;
        if (!mtd_io_should_retry(&interruptions, 0)) {
            if (errno == 0)
                errno = EIO;
            return -1;
        }
    }
}

/*
 * Issue destructive ioctls exactly once. Their completion can be ambiguous
 * after EINTR, so retrying (unlike read-only queries) may repeat the action.
 * Clear errno before the call and supply EIO if a failing callback leaves it
 * unset; callers can still preserve the real errno reported by the kernel.
 */
static inline int
mtd_io_ioctl_no_retry(mtd_io_ioctl_fn ioctl_file, int fd,
                      unsigned long request, void *argument)
{
    int result;

    if (!ioctl_file || fd < 0 || !argument) {
        errno = EINVAL;
        return -1;
    }

    errno = 0;
    result = ioctl_file(fd, request, argument);
    if (result < 0 && errno == 0)
        errno = EIO;
    return result;
}

/* Reset only after observable positive I/O progress. */
static inline void mtd_io_retry_progress(unsigned int *interruptions)
{
    if (interruptions) *interruptions = 0;
}
#endif
