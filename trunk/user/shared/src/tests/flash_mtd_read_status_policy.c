#include <assert.h>
#include <errno.h>
#include <stddef.h>

#include "flash_mtd_read_status_policy.h"
#include "flash_mtd_bad_block_policy.h"

struct fake_bad_blocks {
	const size_t *offsets;
	size_t count;
	size_t fail_offset;
	int fail_enabled;
	size_t probes;
};

static int
fake_bad_block_probe(size_t offset, void *context)
{
	struct fake_bad_blocks *fake = (struct fake_bad_blocks *)context;
	size_t i;

	++fake->probes;
	if (fake->fail_enabled && offset == fake->fail_offset) {
		errno = EIO;
		return -1;
	}
	for (i = 0; i < fake->count; ++i) {
		if (fake->offsets[i] == offset)
			return 1;
	}
	return 0;
}

static void
test_seek_errors_are_negative(void)
{
	assert(flash_mtd_read_seek_status(0L) == FLASH_MTD_READ_STATUS_OK);
	assert(flash_mtd_read_seek_status(128L) == FLASH_MTD_READ_STATUS_OK);
	assert(flash_mtd_read_seek_status(-1L) == FLASH_MTD_READ_STATUS_SEEK);
	assert(FLASH_MTD_READ_STATUS_SEEK < 0);
}

static void
test_read_requires_exact_requested_length(void)
{
	assert(flash_mtd_read_length_status(33L, 33) == FLASH_MTD_READ_STATUS_OK);
	assert(flash_mtd_read_length_status(32L, 33) == FLASH_MTD_READ_STATUS_SHORT);
	assert(flash_mtd_read_length_status(0L, 1) == FLASH_MTD_READ_STATUS_SHORT);
	assert(flash_mtd_read_length_status(-1L, 33) == FLASH_MTD_READ_STATUS_IO);
	assert(FLASH_MTD_READ_STATUS_SHORT < 0);
	assert(FLASH_MTD_READ_STATUS_IO < 0);
}

static void
test_close_failure_is_reported_without_masking_primary_errors(void)
{
	assert(flash_mtd_close_result_status(0, 0,
		FLASH_MTD_READ_STATUS_CLOSE) == FLASH_MTD_READ_STATUS_OK);
	assert(flash_mtd_close_result_status(0, -1,
		FLASH_MTD_READ_STATUS_CLOSE) == FLASH_MTD_READ_STATUS_CLOSE);
	assert(flash_mtd_close_result_status(FLASH_MTD_READ_STATUS_IO, -1,
		FLASH_MTD_READ_STATUS_CLOSE) == FLASH_MTD_READ_STATUS_IO);
	assert(flash_mtd_close_result_status(FLASH_MTD_READ_STATUS_SHORT, 0,
		FLASH_MTD_READ_STATUS_CLOSE) == FLASH_MTD_READ_STATUS_SHORT);
	assert(flash_mtd_close_result_status(0, -1,
		FLASH_MTD_WRITE_STATUS_CLOSE) == FLASH_MTD_WRITE_STATUS_CLOSE);
	assert(flash_mtd_close_result_status(-6, -1,
		FLASH_MTD_WRITE_STATUS_CLOSE) == -6);
	assert(FLASH_MTD_READ_STATUS_CLOSE < 0);
	assert(FLASH_MTD_WRITE_STATUS_CLOSE < 0);
}

static void
test_good_blocks_keep_the_original_offsets(void)
{
	struct fake_bad_blocks fake = { NULL, 0, 0, 0, 0 };
	size_t shift = 0, physical = (size_t)-1;

	assert(flash_mtd_map_good_erase_block(0, 4096, 16384, &shift,
		fake_bad_block_probe, &fake, &physical) ==
		FLASH_MTD_BAD_BLOCK_MAP_OK);
	assert(physical == 0);
	assert(shift == 0);
	assert(flash_mtd_map_good_erase_block(8192, 4096, 16384, &shift,
		fake_bad_block_probe, &fake, &physical) ==
		FLASH_MTD_BAD_BLOCK_MAP_OK);
	assert(physical == 8192);
	assert(shift == 0);
}

static void
test_bad_blocks_shift_every_following_logical_block(void)
{
	static const size_t bad[] = { 0, 4096, 12288 };
	struct fake_bad_blocks fake = { bad, 3, 0, 0, 0 };
	size_t shift = 0, physical = 0;

	assert(flash_mtd_map_good_erase_block(0, 4096, 32768, &shift,
		fake_bad_block_probe, &fake, &physical) ==
		FLASH_MTD_BAD_BLOCK_MAP_OK);
	assert(physical == 8192);
	assert(shift == 8192);

	assert(flash_mtd_map_good_erase_block(4096, 4096, 32768, &shift,
		fake_bad_block_probe, &fake, &physical) ==
		FLASH_MTD_BAD_BLOCK_MAP_OK);
	assert(physical == 16384);
	assert(shift == 12288);
}

static void
test_bad_block_mapping_fails_when_no_spare_block_remains(void)
{
	static const size_t bad[] = { 0, 4096 };
	struct fake_bad_blocks fake = { bad, 2, 0, 0, 0 };
	size_t shift = 0, physical = 123;

	errno = 0;
	assert(flash_mtd_map_good_erase_block(0, 4096, 8192, &shift,
		fake_bad_block_probe, &fake, &physical) ==
		FLASH_MTD_BAD_BLOCK_MAP_RANGE);
	assert(errno == ENOSPC);
	assert(shift == 8192);
	assert(physical == 123);
}

static void
test_bad_block_probe_errors_are_not_treated_as_good(void)
{
	static const size_t bad[] = { 0 };
	struct fake_bad_blocks fake = { bad, 1, 4096, 1, 0 };
	size_t shift = 0, physical = 123;

	errno = 0;
	assert(flash_mtd_map_good_erase_block(0, 4096, 8192, &shift,
		fake_bad_block_probe, &fake, &physical) ==
		FLASH_MTD_BAD_BLOCK_MAP_IO);
	assert(errno == EIO);
	assert(shift == 4096);
	assert(physical == 123);
}

static void
test_bad_block_mapping_rejects_invalid_boundaries(void)
{
	struct fake_bad_blocks fake = { NULL, 0, 0, 0, 0 };
	size_t shift = 0, physical = 123;

	errno = 0;
	assert(flash_mtd_map_good_erase_block(1, 4096, 8192, &shift,
		fake_bad_block_probe, &fake, &physical) ==
		FLASH_MTD_BAD_BLOCK_MAP_INVALID);
	assert(errno == EINVAL);
	assert(physical == 123);
	errno = 0;
	assert(flash_mtd_map_good_erase_block(4096, 4096, 8192, &shift,
		NULL, &fake, &physical) == FLASH_MTD_BAD_BLOCK_MAP_INVALID);
	assert(errno == EINVAL);
	assert(physical == 123);
	errno = 0;
	assert(flash_mtd_map_good_erase_block(4096, 4096, 4096, &shift,
		fake_bad_block_probe, &fake, &physical) ==
		FLASH_MTD_BAD_BLOCK_MAP_RANGE);
	assert(errno == ENOSPC);
	assert(physical == 123);
}


static void
test_logical_read_chunks_follow_bad_block_mapping(void)
{
	static const size_t bad[] = { 0, 4096, 12288 };
	struct fake_bad_blocks fake = { bad, 3, 0, 0, 0 };
	size_t shift = 0, physical = (size_t)-1, chunk = (size_t)-1;
	size_t logical = 4000, remaining = 10000;

	assert(flash_mtd_map_logical_read_chunk(
		logical, remaining, 4096, 32768, &shift,
		fake_bad_block_probe, &fake, &physical, &chunk) ==
		FLASH_MTD_BAD_BLOCK_MAP_OK);
	assert(physical == 12192);
	assert(chunk == 96);
	assert(shift == 8192);

	logical += chunk;
	remaining -= chunk;
	assert(flash_mtd_map_logical_read_chunk(
		logical, remaining, 4096, 32768, &shift,
		fake_bad_block_probe, &fake, &physical, &chunk) ==
		FLASH_MTD_BAD_BLOCK_MAP_OK);
	assert(physical == 16384);
	assert(chunk == 4096);
	assert(shift == 12288);

	logical += chunk;
	remaining -= chunk;
	assert(flash_mtd_map_logical_read_chunk(
		logical, remaining, 4096, 32768, &shift,
		fake_bad_block_probe, &fake, &physical, &chunk) ==
		FLASH_MTD_BAD_BLOCK_MAP_OK);
	assert(physical == 20480);
	assert(chunk == 4096);

	logical += chunk;
	remaining -= chunk;
	assert(flash_mtd_map_logical_read_chunk(
		logical, remaining, 4096, 32768, &shift,
		fake_bad_block_probe, &fake, &physical, &chunk) ==
		FLASH_MTD_BAD_BLOCK_MAP_OK);
	assert(physical == 24576);
	assert(chunk == 1712);
}

static void
test_logical_read_chunk_rejects_invalid_ranges_and_no_spare(void)
{
	static const size_t bad[] = { 0, 4096 };
	struct fake_bad_blocks fake = { bad, 2, 0, 0, 0 };
	size_t shift = 0, physical = 123, chunk = 456;

	errno = 0;
	assert(flash_mtd_map_logical_read_chunk(
		0, 0, 4096, 8192, &shift, fake_bad_block_probe,
		&fake, &physical, &chunk) == FLASH_MTD_BAD_BLOCK_MAP_INVALID);
	assert(errno == EINVAL);
	assert(physical == 123 && chunk == 456);

	shift = 0;
	errno = 0;
	assert(flash_mtd_map_logical_read_chunk(
		8190, 3, 4096, 8192, &shift, fake_bad_block_probe,
		&fake, &physical, &chunk) == FLASH_MTD_BAD_BLOCK_MAP_RANGE);
	assert(errno == ENOSPC);
	assert(physical == 123 && chunk == 456);

	shift = 0;
	errno = 0;
	assert(flash_mtd_map_logical_read_chunk(
		0, 1, 4096, 8192, &shift, fake_bad_block_probe,
		&fake, &physical, &chunk) == FLASH_MTD_BAD_BLOCK_MAP_RANGE);
	assert(errno == ENOSPC);
	assert(physical == 123 && chunk == 456);
}


static void
test_prefix_shift_accounts_for_bad_blocks_before_random_access(void)
{
	static const size_t bad[] = { 4096 };
	struct fake_bad_blocks fake = { bad, 1, 0, 0, 0 };
	size_t shift = 0, physical = 0, chunk = 0;

	assert(flash_mtd_map_logical_prefix_shift(
		8192, 4096, 32768, fake_bad_block_probe, &fake, &shift) ==
		FLASH_MTD_BAD_BLOCK_MAP_OK);
	assert(shift == 4096);
	assert(flash_mtd_map_logical_read_chunk(
		8192, 2048, 4096, 32768, &shift,
		fake_bad_block_probe, &fake, &physical, &chunk) ==
		FLASH_MTD_BAD_BLOCK_MAP_OK);
	assert(physical == 12288);
	assert(chunk == 2048);
}

static void
test_prefix_shift_counts_multiple_prior_bad_blocks(void)
{
	static const size_t bad[] = { 0, 4096, 12288 };
	struct fake_bad_blocks fake = { bad, 3, 0, 0, 0 };
	size_t shift = 0, physical = 0, chunk = 0;

	assert(flash_mtd_map_logical_prefix_shift(
		8192, 4096, 32768, fake_bad_block_probe, &fake, &shift) ==
		FLASH_MTD_BAD_BLOCK_MAP_OK);
	assert(shift == 12288);
	assert(flash_mtd_map_logical_read_chunk(
		8192, 1024, 4096, 32768, &shift,
		fake_bad_block_probe, &fake, &physical, &chunk) ==
		FLASH_MTD_BAD_BLOCK_MAP_OK);
	assert(physical == 20480);
	assert(chunk == 1024);
}

static void
test_prefix_probe_failure_preserves_shift(void)
{
	struct fake_bad_blocks fake = { NULL, 0, 4096, 1, 0 };
	size_t shift = 1234;

	errno = 0;
	assert(flash_mtd_map_logical_prefix_shift(
		8192, 4096, 32768, fake_bad_block_probe, &fake, &shift) ==
		FLASH_MTD_BAD_BLOCK_MAP_IO);
	assert(errno == EIO);
	assert(shift == 1234);
}

static void
test_prefix_shift_rejects_unaligned_target(void)
{
	struct fake_bad_blocks fake = { NULL, 0, 0, 0, 0 };
	size_t shift = 1234;

	errno = 0;
	assert(flash_mtd_map_logical_prefix_shift(
		8193, 4096, 32768, fake_bad_block_probe, &fake, &shift) ==
		FLASH_MTD_BAD_BLOCK_MAP_INVALID);
	assert(errno == EINVAL);
	assert(shift == 1234);
}


int
main(void)
{
	test_seek_errors_are_negative();
	test_read_requires_exact_requested_length();
	test_close_failure_is_reported_without_masking_primary_errors();
	test_good_blocks_keep_the_original_offsets();
	test_bad_blocks_shift_every_following_logical_block();
	test_bad_block_mapping_fails_when_no_spare_block_remains();
	test_bad_block_probe_errors_are_not_treated_as_good();
	test_bad_block_mapping_rejects_invalid_boundaries();
	test_logical_read_chunks_follow_bad_block_mapping();
	test_logical_read_chunk_rejects_invalid_ranges_and_no_spare();
	test_prefix_shift_accounts_for_bad_blocks_before_random_access();
	test_prefix_shift_counts_multiple_prior_bad_blocks();
	test_prefix_probe_failure_preserves_shift();
	test_prefix_shift_rejects_unaligned_target();
	return 0;
}
