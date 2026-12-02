#ifndef MTD_IO_RETRY_POLICY_H
#define MTD_IO_RETRY_POLICY_H
#include <errno.h>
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
/* Reset only after observable positive I/O progress. */
static void mtd_io_retry_progress(unsigned int *interruptions)
{
    if (interruptions) *interruptions = 0;
}
#endif
