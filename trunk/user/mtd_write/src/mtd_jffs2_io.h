#ifndef MTD_JFFS2_IO_H
#define MTD_JFFS2_IO_H
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>
#include "mtd_write_all.h"
typedef off_t (*mtd_jffs2_seek_fn)(int, off_t, int);
typedef int (*mtd_jffs2_erase_fn)(int, int);
/* Erase one JFFS2 output block and check every write/skip used to fill it. */
static int
mtd_jffs2_flush_eraseblock(mtd_jffs2_erase_fn erase_block,
                           mtd_write_fn write_file,
                           mtd_jffs2_seek_fn seek_file,
                           int fd, int device_offset,
                           const void *buffer, size_t erase_size,
                           size_t write_size, size_t data_size)
{
    size_t offset;
    if (!erase_block || !write_file || !seek_file || !buffer ||
        device_offset < 0 || erase_size == 0 ||
        (write_size != 0 && erase_size % write_size != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (erase_block(fd, device_offset) < 0) {
        if (errno == 0)
            errno = EIO;
        return -1;
    }
    if (write_size == 0)
        return mtd_write_all(write_file, fd, buffer, erase_size);
    for (offset = 0; offset < erase_size; offset += write_size) {
        if (offset < data_size) {
            if (mtd_write_all(write_file, fd,
                              (const char *)buffer + offset,
                              write_size) < 0)
                return -1;
        } else if (seek_file(fd, (off_t)write_size, SEEK_CUR) < 0) {
            return -1;
        }
    }
    return 0;
}
#endif
