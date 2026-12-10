#ifndef MTD_SEEK_POLICY_H
#define MTD_SEEK_POLICY_H
#include <errno.h>
#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>
#include "mtd_io_retry_policy.h"
typedef off_t (*mtd_lseek_fn)(int, off_t, int);
static int
mtd_seek_absolute(mtd_lseek_fn seek_file, int fd, size_t offset)
{
    off_t target = (off_t)offset;
    off_t actual;
    unsigned int interruptions = 0;

    if (!seek_file) { errno = EINVAL; return -1; }
    if (target < 0 || (uintmax_t)target != (uintmax_t)offset) {
        errno = EOVERFLOW; return -1;
    }

    /* SEEK_SET is idempotent, unlike the relative skips below. */
    for (;;) {
        errno = 0;
        actual = seek_file(fd, target, SEEK_SET);
        if (actual >= 0)
            break;
        if (!mtd_io_should_retry(&interruptions, 0)) {
            if (errno == 0)
                errno = EIO;
            return -1;
        }
    }

    if (actual != target) { errno = EIO; return -1; }
    return 0;
}
static int
mtd_seek_relative(mtd_lseek_fn seek_file, int fd, off_t offset)
{
    if (!seek_file || offset < 0) { errno = EINVAL; return -1; }

    /* Relative skips remain single-shot, but never leak a stale errno. */
    errno = 0;
    if (seek_file(fd, offset, SEEK_CUR) < 0) {
        if (errno == 0)
            errno = EIO;
        return -1;
    }
    return 0;
}
#endif
