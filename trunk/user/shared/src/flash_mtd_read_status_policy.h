#ifndef FLASH_MTD_READ_STATUS_POLICY_H
#define FLASH_MTD_READ_STATUS_POLICY_H

#include <stddef.h>

/* flash_mtd_read() returns zero only when the full requested range is read. */
enum flash_mtd_read_status {
	FLASH_MTD_READ_STATUS_OK = 0,
	FLASH_MTD_READ_STATUS_INVALID = -1,
	FLASH_MTD_READ_STATUS_OPEN = -2,
	FLASH_MTD_READ_STATUS_RANGE = -3,
	FLASH_MTD_READ_STATUS_IO = -4,
	FLASH_MTD_READ_STATUS_SEEK = -5,
	FLASH_MTD_READ_STATUS_SHORT = -6,
	FLASH_MTD_READ_STATUS_CLOSE = -7
};

enum flash_mtd_write_status {
	FLASH_MTD_WRITE_STATUS_CLOSE = -8
};

/* lseek() has a nonnegative success result and exactly -1 on failure. */
static inline int
flash_mtd_read_seek_status(long seek_result)
{
	return seek_result == -1L ? FLASH_MTD_READ_STATUS_SEEK :
		FLASH_MTD_READ_STATUS_OK;
}

/* A successful MTD read must fill the complete caller-requested buffer. */
static inline int
flash_mtd_read_length_status(long read_result, size_t expected_length)
{
	if (read_result < 0L)
		return FLASH_MTD_READ_STATUS_IO;
	if ((size_t)read_result != expected_length)
		return FLASH_MTD_READ_STATUS_SHORT;
	return FLASH_MTD_READ_STATUS_OK;
}

/* A successful operation is not complete until close() succeeds. Preserve
 * an earlier failure rather than allowing a secondary close error to mask it. */
static inline int
flash_mtd_close_result_status(int operation_status, int close_status,
					 int close_failure_status)
{
	if (operation_status != 0)
		return operation_status;
	return close_status < 0 ? close_failure_status : 0;
}

#endif /* FLASH_MTD_READ_STATUS_POLICY_H */
