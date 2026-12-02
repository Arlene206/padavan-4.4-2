#ifndef MTD_ROLLOVER_POLICY_H
#define MTD_ROLLOVER_POLICY_H
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
typedef ssize_t (*mtd_rollover_write_fn)(int, const void *, size_t);
typedef int (*mtd_rollover_close_fn)(int);

/* Only a failed erase at/past the physical partition end may roll over. */
static int
mtd_rollover_is_partition_exhausted(size_t partition_size,
                                    size_t erase_offset, int has_next)
{
    return has_next && partition_size > 0 && erase_offset >= partition_size;
}

/* The old partition's final bytes and descriptor must both complete before rollover. */
static int
mtd_rollover_finish_partition(mtd_rollover_write_fn write_file,
                              mtd_rollover_close_fn close_file,
                              int fd, const void *buffer, size_t length)
{
    ssize_t written;
    int status = 0;
    int saved_errno = 0;
    if (!write_file || !close_file || (length > 0 && !buffer)) {
        errno = EINVAL;
        return -1;
    }
    if (length > 0) {
        written = write_file(fd, buffer, length);
        if (written < 0) {
            status = -1;
            saved_errno = errno ? errno : EIO;
        } else if ((size_t)written != length) {
            status = -1;
            saved_errno = EIO;
        }
    }
    if (close_file(fd) < 0 && status == 0) {
        status = -1;
        saved_errno = errno ? errno : EIO;
    }
    if (status < 0)
        errno = saved_errno;
    return status;
}
#endif
