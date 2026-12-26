#ifndef PADAVAN_PPPD_PIDFILE_IO_RETRY_POLICY_H
#define PADAVAN_PPPD_PIDFILE_IO_RETRY_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/types.h>

#define PPPD_PIDFILE_IO_MAX_EINTR_RETRIES 8U

typedef ssize_t (*pppd_pidfile_read_callback)(int fd, void *buffer,
                                              size_t count, void *context);
typedef ssize_t (*pppd_pidfile_write_callback)(int fd, const void *buffer,
                                               size_t count, void *context);

/* Bound consecutive interruptions of one PID-file read; preserve EOF/errors. */
static inline ssize_t
pppd_pidfile_read_with_retry(int fd, void *buffer, size_t count,
                             pppd_pidfile_read_callback read_fn,
                             void *context)
{
    unsigned int interruptions = 0;
    ssize_t result;

    if (!read_fn || (!buffer && count != 0U)) {
        errno = EINVAL;
        return -1;
    }
    for (;;) {
        result = read_fn(fd, buffer, count, context);
        if (result >= 0)
            return result;
        if (errno != EINTR)
            return -1;
        if (interruptions >= PPPD_PIDFILE_IO_MAX_EINTR_RETRIES) {
            errno = EINTR;
            return -1;
        }
        ++interruptions;
    }
}

/*
 * Bound consecutive interruptions of one PID-file write. A positive short
 * write is progress; the caller advances its offset and gets a fresh budget.
 */
static inline ssize_t
pppd_pidfile_write_with_retry(int fd, const void *buffer, size_t count,
                              pppd_pidfile_write_callback write_fn,
                              void *context)
{
    unsigned int interruptions = 0;
    ssize_t result;

    if (!write_fn || (!buffer && count != 0U)) {
        errno = EINVAL;
        return -1;
    }
    for (;;) {
        result = write_fn(fd, buffer, count, context);
        if (result >= 0)
            return result;
        if (errno != EINTR)
            return -1;
        if (interruptions >= PPPD_PIDFILE_IO_MAX_EINTR_RETRIES) {
            errno = EINTR;
            return -1;
        }
        ++interruptions;
    }
}

#endif /* PADAVAN_PPPD_PIDFILE_IO_RETRY_POLICY_H */
