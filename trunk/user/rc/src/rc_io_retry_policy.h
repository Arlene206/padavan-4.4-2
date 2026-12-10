#ifndef RC_IO_RETRY_POLICY_H
#define RC_IO_RETRY_POLICY_H
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/types.h>
#define RC_IO_MAX_EINTR_RETRIES 8U
/* Retry only a bounded run of consecutive EINTR failures. */
static inline int
rc_io_retry_on_eintr(int error_code, unsigned int *retry_count)
{
    if (!retry_count)
        return 0;
    if (error_code != EINTR) {
        *retry_count = 0;
        return 0;
    }
    if (*retry_count >= RC_IO_MAX_EINTR_RETRIES)
        return 0;
    (*retry_count)++;
    return 1;
}
typedef int (*rc_io_open_callback)(const char *path, int flags,
                                         void *context);

static inline int
rc_io_system_open(const char *path, int flags, void *context)
{
    (void)context;
    return open(path, flags);
}

/* Retry interrupted proc/sysfs opens without allowing an unbounded signal loop. */
static inline int
rc_io_open_with_retry(const char *path, int flags,
                      rc_io_open_callback callback, void *context)
{
    unsigned int retries = 0;

    if (!path || !path[0] || !callback) {
        errno = EINVAL;
        return -1;
    }
    for (;;) {
        int fd = callback(path, flags, context);

        if (fd >= 0)
            return fd;
        if (!rc_io_retry_on_eintr(errno, &retries))
            return -1;
    }
}

typedef int (*rc_io_open_mode_callback)(const char *path, int flags,
                                              mode_t mode, void *context);

static inline int
rc_io_system_open_with_mode(const char *path, int flags, mode_t mode,
                            void *context)
{
    (void)context;
    return open(path, flags, mode);
}

/* O_CREAT opens need the same bounded EINTR handling without losing mode. */
static inline int
rc_io_open_with_mode_retry(const char *path, int flags, mode_t mode,
                           rc_io_open_mode_callback callback, void *context)
{
    unsigned int retries = 0;

    if (!path || !path[0] || !callback) {
        errno = EINVAL;
        return -1;
    }
    for (;;) {
        int fd = callback(path, flags, mode, context);

        if (fd >= 0)
            return fd;
        if (!rc_io_retry_on_eintr(errno, &retries))
            return -1;
    }
}

static inline void
rc_io_retry_progress(unsigned int *retry_count)
{
    if (retry_count)
        *retry_count = 0;
}
#endif /* RC_IO_RETRY_POLICY_H */
