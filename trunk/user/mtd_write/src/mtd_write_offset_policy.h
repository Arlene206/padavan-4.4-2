#ifndef MTD_WRITE_OFFSET_POLICY_H
#define MTD_WRITE_OFFSET_POLICY_H
#include <errno.h>
#include <stddef.h>

/* Validate a per-partition write window before any erase or write occurs. */
static int
mtd_write_offset_window(size_t partition_size, size_t partition_offset,
                        size_t erase_size, int erase_required,
                        size_t *remaining_size)
{
    if (!remaining_size || partition_size == 0 || erase_size == 0 ||
        partition_offset >= partition_size) {
        errno = EINVAL;
        return -1;
    }
    if (erase_required && partition_offset % erase_size != 0) {
        errno = EINVAL;
        return -1;
    }
    *remaining_size = partition_size - partition_offset;
    return 0;
}

/* Translate a write-relative block offset to the MTD ioctl's absolute offset. */
static int
mtd_write_physical_offset(size_t partition_size, size_t partition_offset,
                           size_t relative_offset, size_t *physical_offset)
{
    if (!physical_offset || partition_offset >= partition_size ||
        relative_offset >= partition_size - partition_offset) {
        errno = EINVAL;
        return -1;
    }
    *physical_offset = partition_offset + relative_offset;
    return 0;
}
#endif
