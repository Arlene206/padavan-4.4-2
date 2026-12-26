#ifndef NVRAM_COMPACTION_POLICY_H
#define NVRAM_COMPACTION_POLICY_H

#ifndef __KERNEL__
#include <stddef.h>
#include <string.h>
#endif

/*
 * Return the length of one NUL-terminated value wholly inside the used part
 * of the backing pool. The length excludes the terminator.
 */
static inline int
nvram_compaction_value_length(const char *pool, size_t pool_used,
                              size_t value_offset, size_t *value_length)
{
	size_t remaining, length;

	if (!pool || !value_length || value_offset >= pool_used)
		return -1;

	remaining = pool_used - value_offset;
	length = strnlen(pool + value_offset, remaining);
	if (length >= remaining)
		return -1;

	*value_length = length;
	return 0;
}

/* Only process-context ioctl SET may use the sleepable vmalloc allocator. */
static inline int
nvram_compaction_snapshot_uses_vmalloc(int allow_sleep)
{
	return allow_sleep != 0;
}

/*
 * Scratch allocation runs outside nvram_lock. If a concurrent writer grows the arena
 * while scratch space is allocated, discard the undersized snapshot and
 * retry rather than reading beyond its allocation.
 */
static inline int
nvram_compaction_snapshot_has_capacity(size_t snapshot_capacity,
                                       size_t current_used)
{
	return current_used <= snapshot_capacity;
}

/* An arena copy consumes the value bytes plus their terminating NUL. */
static inline int
nvram_compaction_fits(size_t capacity, size_t used, size_t value_length)
{
	if (used > capacity || value_length == (size_t)-1)
		return 0;

	return value_length + 1 <= capacity - used;
}

/*
 * A flash entry is "name=value\0". Check addition overflow as well as the
 * remaining image space; callers reserve the final double-NUL separately.
 */
static inline int
nvram_generate_entry_size(size_t available, size_t name_length,
                          size_t value_length, size_t *entry_length)
{
	size_t maximum = (size_t)-1;
	size_t required;

	if (!entry_length || value_length > maximum - 2 ||
	    name_length > maximum - value_length - 2)
		return 0;

	required = name_length + value_length + 2;
	if (required > available)
		return 0;

	*entry_length = required;
	return 1;
}


/*
 * Return the offset of the final two NUL bytes inside the CRC-covered NVRAM
 * image. Parsing must stop at header->len; bytes in flash padding beyond that
 * length are outside the validated image and must never become settings.
 */
static inline int
nvram_flash_data_end_offset(size_t image_length, size_t header_size,
                            size_t image_capacity, size_t *end_offset)
{
	if (!end_offset || image_length > image_capacity ||
	    header_size > image_length || image_length - header_size < 2)
		return 0;

	*end_offset = image_length - 2;
	return 1;
}

#endif
