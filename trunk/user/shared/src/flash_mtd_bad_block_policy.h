#ifndef FLASH_MTD_BAD_BLOCK_POLICY_H
#define FLASH_MTD_BAD_BLOCK_POLICY_H

#include <errno.h>
#include <stddef.h>

/*
 * Map a logical erase-block start to the next good physical block. The shift
 * is carried between adjacent logical blocks so a skipped block is not
 * counted twice. The same resolver must be used for writing and readback.
 */
typedef int (*flash_mtd_bad_block_probe_fn)(size_t physical_block_start,
                                            void *context);

enum flash_mtd_bad_block_map_status {
	FLASH_MTD_BAD_BLOCK_MAP_OK = 0,
	FLASH_MTD_BAD_BLOCK_MAP_INVALID = -1,
	FLASH_MTD_BAD_BLOCK_MAP_RANGE = -2,
	FLASH_MTD_BAD_BLOCK_MAP_IO = -3
};

static inline int
flash_mtd_map_good_erase_block(size_t logical_block_start,
                               size_t erase_size,
                               size_t partition_size,
                               size_t *bad_block_shift,
                               flash_mtd_bad_block_probe_fn probe,
                               void *context,
                               size_t *physical_block_start)
{
	size_t physical;
	int bad;

	if (!erase_size || !bad_block_shift || !probe ||
	    !physical_block_start || logical_block_start % erase_size != 0 ||
	    *bad_block_shift % erase_size != 0) {
		errno = EINVAL;
		return FLASH_MTD_BAD_BLOCK_MAP_INVALID;
	}
	if (logical_block_start > partition_size ||
	    erase_size > partition_size - logical_block_start) {
		errno = ENOSPC;
		return FLASH_MTD_BAD_BLOCK_MAP_RANGE;
	}
	for (;;) {
		if (*bad_block_shift > partition_size - logical_block_start) {
			errno = ENOSPC;
			return FLASH_MTD_BAD_BLOCK_MAP_RANGE;
		}
		physical = logical_block_start + *bad_block_shift;
		if (physical > partition_size ||
		    erase_size > partition_size - physical) {
			errno = ENOSPC;
			return FLASH_MTD_BAD_BLOCK_MAP_RANGE;
		}
		bad = probe(physical, context);
		if (bad < 0) {
			if (errno == 0)
				errno = EIO;
			return FLASH_MTD_BAD_BLOCK_MAP_IO;
		}
		if (bad == 0) {
			*physical_block_start = physical;
			return FLASH_MTD_BAD_BLOCK_MAP_OK;
		}
		if (*bad_block_shift > (size_t)-1 - erase_size) {
			errno = EOVERFLOW;
			return FLASH_MTD_BAD_BLOCK_MAP_RANGE;
		}
		*bad_block_shift += erase_size;
	}
}


/*
 * Reconstruct the skipped-block shift before a random-access logical block.
 * Bad physical blocks before the requested offset shift every later logical
 * block, so a caller cannot start with bad_block_shift == 0 at an arbitrary
 * nonzero offset. Scan the logical prefix once, then carry the resulting
 * shift through the caller's adjacent read/write segments.
 */
static inline int
flash_mtd_map_logical_prefix_shift(size_t logical_block_start,
                                   size_t erase_size,
                                   size_t partition_size,
                                   flash_mtd_bad_block_probe_fn probe,
                                   void *context,
                                   size_t *bad_block_shift)
{
    size_t logical_block, shift = 0, physical_block;
    int status;

    if (!erase_size || !probe || !bad_block_shift ||
        logical_block_start % erase_size != 0) {
        errno = EINVAL;
        return FLASH_MTD_BAD_BLOCK_MAP_INVALID;
    }
    if (logical_block_start > partition_size) {
        errno = ENOSPC;
        return FLASH_MTD_BAD_BLOCK_MAP_RANGE;
    }

    for (logical_block = 0; logical_block < logical_block_start; ) {
        status = flash_mtd_map_good_erase_block(
            logical_block, erase_size, partition_size, &shift,
            probe, context, &physical_block);
        if (status != FLASH_MTD_BAD_BLOCK_MAP_OK)
            return status;
        if (logical_block > (size_t)-1 - erase_size) {
            errno = EOVERFLOW;
            return FLASH_MTD_BAD_BLOCK_MAP_RANGE;
        }
        logical_block += erase_size;
    }

    *bad_block_shift = shift;
    return FLASH_MTD_BAD_BLOCK_MAP_OK;
}


/*
 * Resolve a logical read segment through the same bad-block relocation used
 * by flash_mtd_write(). A segment never crosses its logical erase-block
 * boundary; callers keep bad_block_shift across successive segments.
 */
static inline int
flash_mtd_map_logical_read_chunk(size_t logical_offset,
                                 size_t remaining,
                                 size_t erase_size,
                                 size_t partition_size,
                                 size_t *bad_block_shift,
                                 flash_mtd_bad_block_probe_fn probe,
                                 void *context,
                                 size_t *physical_offset,
                                 size_t *chunk_length)
{
	size_t logical_block_start, in_block, physical_block, chunk;
	int status;

	if (!remaining || !erase_size || !bad_block_shift || !probe ||
	    !physical_offset || !chunk_length) {
		errno = EINVAL;
		return FLASH_MTD_BAD_BLOCK_MAP_INVALID;
	}
	if (logical_offset > partition_size ||
	    remaining > partition_size - logical_offset) {
		errno = ENOSPC;
		return FLASH_MTD_BAD_BLOCK_MAP_RANGE;
	}

	logical_block_start = logical_offset - logical_offset % erase_size;
	in_block = logical_offset - logical_block_start;
	chunk = erase_size - in_block;
	if (chunk > remaining)
		chunk = remaining;

	status = flash_mtd_map_good_erase_block(
		logical_block_start, erase_size, partition_size, bad_block_shift,
		probe, context, &physical_block);
	if (status != FLASH_MTD_BAD_BLOCK_MAP_OK)
		return status;
	if (physical_block > (size_t)-1 - in_block) {
		errno = EOVERFLOW;
		return FLASH_MTD_BAD_BLOCK_MAP_RANGE;
	}

	*physical_offset = physical_block + in_block;
	*chunk_length = chunk;
	return FLASH_MTD_BAD_BLOCK_MAP_OK;
}

#endif /* FLASH_MTD_BAD_BLOCK_POLICY_H */
