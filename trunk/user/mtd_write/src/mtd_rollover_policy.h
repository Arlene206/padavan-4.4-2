#ifndef MTD_ROLLOVER_POLICY_H
#define MTD_ROLLOVER_POLICY_H
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
#include "mtd_io_retry_policy.h"
typedef ssize_t (*mtd_rollover_write_fn)(int, const void *, size_t);
typedef int (*mtd_rollover_close_fn)(int);

/* Rollover is only valid after all good blocks in this partition are consumed. */
static int
mtd_rollover_is_partition_exhausted(size_t partition_size,
                                    size_t erase_offset, int has_next)
{
    return has_next && partition_size > 0 && erase_offset >= partition_size;
}

/* Ensure good-block writes plus skipped bad blocks consume the partition. */
static int
mtd_rollover_partition_progress_valid(size_t partition_size,
                                      size_t erase_size,
                                      size_t skipped_bad_bytes,
                                      size_t written_bytes)
{
    if (partition_size == 0 || erase_size == 0 ||
        partition_size % erase_size != 0 ||
        skipped_bad_bytes % erase_size != 0 ||
        written_bytes % erase_size != 0 ||
        skipped_bad_bytes > partition_size ||
        written_bytes > partition_size - skipped_bad_bytes) {
        errno = EINVAL;
        return -1;
    }
    if (written_bytes != partition_size - skipped_bad_bytes) {
        errno = EIO;
        return -1;
    }
    return 0;
}

/* Complete the tail despite short writes/EINTR, then close exactly once. */
static int
mtd_rollover_finish_partition(mtd_rollover_write_fn write_file,
                              mtd_rollover_close_fn close_file,
                              int fd, const void *buffer, size_t length)
{
    size_t written_total = 0;
    unsigned int interruptions = 0;
    int status = 0;
    int saved_errno = 0;

    if (!write_file || !close_file || (length > 0 && !buffer)) {
        if (close_file) {
            errno = 0;
            (void)close_file(fd);
        }
        errno = EINVAL;
        return -1;
    }

    while (written_total < length) {
        size_t remaining = length - written_total;
        ssize_t written;

        errno = 0;
        written = write_file(fd, (const char *)buffer + written_total,
                             remaining);
        if (written < 0) {
            if (mtd_io_should_retry(&interruptions, 0))
                continue;
            status = -1;
            saved_errno = errno ? errno : EIO;
            break;
        }
        if (written == 0 || (size_t)written > remaining) {
            status = -1;
            saved_errno = EIO;
            break;
        }
        written_total += (size_t)written;
        mtd_io_retry_progress(&interruptions);
    }

    errno = 0;
    if (close_file(fd) < 0 && status == 0) {
        status = -1;
        saved_errno = errno ? errno : EIO;
    }
    if (status < 0)
        errno = saved_errno ? saved_errno : EIO;
    return status;
}
#endif
