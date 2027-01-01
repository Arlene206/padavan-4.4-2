#ifndef MTD_ERASE_BLOCKS_H
#define MTD_ERASE_BLOCKS_H

#include <errno.h>
#include <stddef.h>

typedef int (*mtd_erase_bad_block_fn)(void *, size_t);
typedef int (*mtd_erase_one_block_fn)(void *, size_t);

/*
 * Erase every good block in a complete partition. Return -1 on geometry,
 * bad-block-query, or erase failure. Continue after an individual erase
 * failure so remaining good blocks still receive a best-effort erase.
 * first_failed_offset receives the first query/erase failure offset.
 */
static int
mtd_erase_blocks(size_t partition_size, size_t erase_size,
                 mtd_erase_bad_block_fn is_bad_block,
                 mtd_erase_one_block_fn erase_block, void *context,
                 size_t *first_failed_offset)
{
    size_t offset;
    size_t failed_offset = 0;
    int failed = 0;
    int first_error = 0;
    int bad_status;

    if (first_failed_offset)
        *first_failed_offset = 0;

    if (partition_size == 0 || erase_size == 0 ||
        partition_size % erase_size != 0 ||
        !is_bad_block || !erase_block) {
        errno = EINVAL;
        return -1;
    }

    for (offset = 0; offset < partition_size; offset += erase_size) {
        bad_status = is_bad_block(context, offset);
        if (bad_status < 0) {
            if (first_failed_offset)
                *first_failed_offset = offset;
            if (errno == 0)
                errno = EIO;
            return -1;
        }
        if (bad_status > 0)
            continue;

        if (erase_block(context, offset) < 0) {
            if (!failed) {
                failed_offset = offset;
                first_error = errno ? errno : EIO;
            }
            failed = 1;
        }
    }

    if (failed) {
        if (first_failed_offset)
            *first_failed_offset = failed_offset;
        errno = first_error;
        return -1;
    }

    return 0;
}

#endif
