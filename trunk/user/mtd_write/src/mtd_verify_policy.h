#ifndef MTD_VERIFY_POLICY_H
#define MTD_VERIFY_POLICY_H
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include "mtd_seek_policy.h"
#include "mtd_io_retry_policy.h"
typedef int (*mtd_verify_bad_block_fn)(void *, size_t);
typedef ssize_t (*mtd_verify_read_fn)(int, void *, size_t);

static int
mtd_verify_read_some(mtd_verify_read_fn read_file, int fd, void *buffer,
                     size_t limit, size_t *read_length, int *eof)
{
    size_t total = 0;
    unsigned int interruptions = 0;
    if (!read_file || (!buffer && limit) || !read_length || !eof) {
        errno = EINVAL; return -1;
    }
    *read_length = 0; *eof = 0;
    while (total < limit) {
        size_t remaining = limit - total;
        ssize_t count;
        errno = 0;
        count = read_file(fd, (char *)buffer + total, remaining);
        if (count < 0) {
            if (mtd_io_should_retry(&interruptions, 0)) continue;
            if (!errno) errno = EIO;
            return -1;
        }
        if (!count) { *eof = 1; break; }
        if ((size_t)count > remaining) { errno = EIO; return -1; }
        total += (size_t)count;
        mtd_io_retry_progress(&interruptions);
    }
    *read_length = total;
    return 0;
}

static int
mtd_verify_read_exact(mtd_verify_read_fn read_file, int fd,
                      void *buffer, size_t length)
{
    size_t total = 0;
    unsigned int interruptions = 0;
    if (!read_file || (!buffer && length)) { errno = EINVAL; return -1; }
    while (total < length) {
        size_t remaining = length - total;
        ssize_t count;
        errno = 0;
        count = read_file(fd, (char *)buffer + total, remaining);
        if (count < 0) {
            if (mtd_io_should_retry(&interruptions, 0)) continue;
            if (!errno) errno = EIO;
            return -1;
        }
        if (!count || (size_t)count > remaining) { errno = EIO; return -1; }
        total += (size_t)count;
        mtd_io_retry_progress(&interruptions);
    }
    return 0;
}

/* Compare a byte stream against logical MTD data, skipping NAND bad blocks. */
static int
mtd_verify_compare(mtd_verify_bad_block_fn is_bad_block,
                   mtd_lseek_fn seek_file, mtd_verify_read_fn read_file,
                   void *context, int image_fd, int mtd_fd,
                   size_t partition_size, size_t erase_size,
                   size_t start_offset, void *image_buffer,
                   void *mtd_buffer, size_t buffer_size)
{
    size_t physical_offset = start_offset;
    if (!is_bad_block || !seek_file || !read_file || !image_buffer ||
        !mtd_buffer || !partition_size || !erase_size || !buffer_size ||
        start_offset > partition_size) {
        errno = EINVAL; return -1;
    }
    if (mtd_seek_absolute(seek_file, mtd_fd, start_offset) < 0)
        return -1;
    for (;;) {
        size_t block_offset, block_remaining, physical_remaining;
        size_t chunk, image_length;
        int eof, bad_status;
        if (physical_offset >= partition_size) {
            if (mtd_verify_read_some(read_file, image_fd, image_buffer, 1,
                                     &image_length, &eof) < 0)
                return -1;
            if (image_length) { errno = ENOSPC; return -1; }
            return 0;
        }
        block_offset = physical_offset - physical_offset % erase_size;
        block_remaining = erase_size - physical_offset % erase_size;
        physical_remaining = partition_size - physical_offset;
        bad_status = is_bad_block(context, block_offset);
        if (bad_status < 0) {
            if (!errno) errno = EIO;
            return -1;
        }
        if (bad_status > 0) {
            size_t skip = block_remaining < physical_remaining ?
                          block_remaining : physical_remaining;
            off_t seek_length = (off_t)skip;
            if (seek_length < 0 ||
                (uintmax_t)seek_length != (uintmax_t)skip) {
                errno = EOVERFLOW; return -1;
            }
            if (mtd_seek_relative(seek_file, mtd_fd, seek_length) < 0)
                return -1;
            physical_offset += skip;
            continue;
        }
        chunk = block_remaining;
        if (chunk > physical_remaining) chunk = physical_remaining;
        if (chunk > buffer_size) chunk = buffer_size;
        if (!chunk) { errno = ENOSPC; return -1; }
        if (mtd_verify_read_some(read_file, image_fd, image_buffer, chunk,
                                 &image_length, &eof) < 0)
            return -1;
        if (!image_length) return 0;
        if (mtd_verify_read_exact(read_file, mtd_fd, mtd_buffer,
                                  image_length) < 0)
            return -1;
        if (memcmp(image_buffer, mtd_buffer, image_length)) {
            errno = EBADMSG; return -1;
        }
        physical_offset += image_length;
        if (eof) return 0;
    }
}
#endif
