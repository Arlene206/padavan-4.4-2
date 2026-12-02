#ifndef MTD_WRITE_ALL_H
#define MTD_WRITE_ALL_H
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
typedef ssize_t (*mtd_write_fn)(int, const void *, size_t);
/* Complete a buffer write, retrying interruptions but rejecting zero progress. */
static int
mtd_write_all(mtd_write_fn write_file, int fd, const void *buffer, size_t length)
{
    const char *bytes = buffer;
    size_t written_total = 0;
    if (!write_file || (length > 0 && !buffer)) {
        errno = EINVAL;
        return -1;
    }
    while (written_total < length) {
        size_t remaining = length - written_total;
        ssize_t written = write_file(fd, bytes + written_total, remaining);
        if (written < 0) {
            if (errno == EINTR)
                continue;
            if (errno == 0)
                errno = EIO;
            return -1;
        }
        if (written == 0 || (size_t)written > remaining) {
            errno = EIO;
            return -1;
        }
        written_total += (size_t)written;
    }
    return 0;
}
#endif
