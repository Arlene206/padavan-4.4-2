#include <assert.h>

#include "flash_mtd_read_status_policy.h"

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

int
main(void)
{
	test_seek_errors_are_negative();
	test_read_requires_exact_requested_length();
	return 0;
}
