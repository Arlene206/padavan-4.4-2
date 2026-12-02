#ifndef MTD_WRITE_CLEANUP_POLICY_H
#define MTD_WRITE_CLEANUP_POLICY_H
#include <errno.h>
typedef int (*mtd_write_cleanup_close_fn)(int);
typedef void (*mtd_write_cleanup_free_fn)(void *);
/* Cleanup must not replace the I/O error which caused the abort. */
static int
mtd_write_cleanup_failure(mtd_write_cleanup_close_fn close_file,
                          mtd_write_cleanup_free_fn free_memory,
                          int fd, void *owned_memory, int failure_errno)
{
    if (!close_file || !free_memory) {
        errno = EINVAL;
        return -1;
    }
    if (fd >= 0)
        (void)close_file(fd);
    if (owned_memory)
        free_memory(owned_memory);
    errno = failure_errno ? failure_errno : EIO;
    return -1;
}
#endif
