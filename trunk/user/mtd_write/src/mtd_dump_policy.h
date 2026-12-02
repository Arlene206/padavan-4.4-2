#ifndef MTD_DUMP_POLICY_H
#define MTD_DUMP_POLICY_H
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include "mtd_seek_policy.h"
#include "mtd_write_all.h"
#include "mtd_io_retry_policy.h"
typedef int (*mtd_dump_bad_block_fn)(void *, size_t);
typedef ssize_t (*mtd_dump_read_fn)(int, void *, size_t);

static int
mtd_dump_read_exact(mtd_dump_read_fn read_file, int fd,
                    void *buffer, size_t length)
{
    size_t received = 0;
    unsigned int interruptions = 0;
    if (!read_file || (!buffer && length != 0)) {
        errno = EINVAL;
        return -1;
    }
    while (received < length) {
        size_t remaining = length - received;
        ssize_t count;
        errno = 0;
        count = read_file(fd, (char *)buffer + received, remaining);
        if (count < 0) {
            if (mtd_io_should_retry(&interruptions, 0))
                continue;
            if (errno == 0)
                errno = EIO;
            return -1;
        }
        if (count == 0 || (size_t)count > remaining) {
            errno = EIO;
            return -1;
        }
        received += (size_t)count;
        mtd_io_retry_progress(&interruptions);
    }
    return 0;
}

/* A zero request dumps all good-block data to the end; explicit lengths fail
 * rather than silently truncating when bad blocks consume the remaining range. */
static int
mtd_dump_copy_range(mtd_dump_bad_block_fn is_bad_block,
                    mtd_lseek_fn seek_file,
                    mtd_dump_read_fn read_file,
                    mtd_write_fn write_file,
                    void *context, int fd, int output_fd,
                    size_t partition_size, size_t erase_size,
                    size_t start_offset, size_t requested_size,
                    int dump_to_end, void *buffer, size_t buffer_size)
{
    size_t physical_offset = start_offset;
    size_t remaining = requested_size;

    if (!is_bad_block || !seek_file || !read_file || !write_file ||
        !buffer || partition_size == 0 || erase_size == 0 ||
        buffer_size == 0 || start_offset > partition_size ||
        (!dump_to_end && requested_size == 0)) {
        errno = EINVAL;
        return -1;
    }
    if (!dump_to_end && requested_size > partition_size - start_offset) {
        errno = ENOSPC;
        return -1;
    }
    if (mtd_seek_absolute(seek_file, fd, start_offset) < 0)
        return -1;

    while (physical_offset < partition_size &&
           (dump_to_end || remaining > 0)) {
        size_t block_offset = physical_offset - physical_offset % erase_size;
        size_t block_remaining = erase_size - physical_offset % erase_size;
        size_t physical_remaining = partition_size - physical_offset;
        size_t chunk;
        int bad_status = is_bad_block(context, block_offset);

        if (bad_status < 0) {
            if (errno == 0)
                errno = EIO;
            return -1;
        }
        if (bad_status > 0) {
            size_t skip = block_remaining;
            off_t seek_length;
            if (skip > physical_remaining)
                skip = physical_remaining;
            seek_length = (off_t)skip;
            if (seek_length < 0 || (uintmax_t)seek_length != (uintmax_t)skip) {
                errno = EOVERFLOW;
                return -1;
            }
            if (mtd_seek_relative(seek_file, fd, seek_length) < 0)
                return -1;
            physical_offset += skip;
            continue;
        }

        chunk = block_remaining;
        if (chunk > physical_remaining)
            chunk = physical_remaining;
        if (chunk > buffer_size)
            chunk = buffer_size;
        if (!dump_to_end && chunk > remaining)
            chunk = remaining;
        if (chunk == 0) {
            errno = EIO;
            return -1;
        }
        if (mtd_dump_read_exact(read_file, fd, buffer, chunk) < 0)
            return -1;
        if (mtd_write_all(write_file, output_fd, buffer, chunk) < 0)
            return -1;
        physical_offset += chunk;
        if (!dump_to_end)
            remaining -= chunk;
    }

    if (!dump_to_end && remaining > 0) {
        errno = ENOSPC;
        return -1;
    }
    return 0;
}
#endif
