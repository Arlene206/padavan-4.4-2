#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "storage_time_file_policy.h"

static unsigned int storage_time_sync_fsync_calls;
static int storage_time_sync_fsync_error;
static unsigned int storage_time_file_fsync_calls;
static unsigned int storage_time_file_fsync_eintr_failures;
static int storage_time_file_fsync_error;

static int
storage_time_test_fsync(int fd)
{
	struct stat st;

	if (fstat(fd, &st) != 0)
		return -1;
	if (S_ISDIR(st.st_mode)) {
		++storage_time_sync_fsync_calls;
		if (storage_time_sync_fsync_error != 0) {
			errno = storage_time_sync_fsync_error;
			return -1;
		}
		return fsync(fd);
	}
	if (!S_ISREG(st.st_mode)) {
		errno = EINVAL;
		return -1;
	}
	++storage_time_file_fsync_calls;
	if (storage_time_file_fsync_eintr_failures != 0) {
		--storage_time_file_fsync_eintr_failures;
		errno = EINTR;
		return -1;
	}
	if (storage_time_file_fsync_error != 0) {
		errno = storage_time_file_fsync_error;
		return -1;
	}
	return fsync(fd);
}

#define CONFIG_FILE_SYNC_FSYNC(fd) storage_time_test_fsync(fd)
#include "config_file_sync.h"

static void
test_decimal_epoch_is_parsed_exactly(void)
{
	time_t value = (time_t)0;

	assert(rc_storage_time_parse_status("1790000000", 10U, &value) == 0);
	assert(value == (time_t)1790000000UL);
	assert(rc_storage_time_parse_status("1790000000\n", 11U, &value) == 0);
	assert(value == (time_t)1790000000UL);
}

static void
test_empty_zero_and_non_decimal_values_are_rejected(void)
{
	static const char *const invalid[] = {
		"", "0", "+1790000000", "-1790000000", " 1790000000",
		"1790000000 ", "0x6aa7e900", "1790000000junk", "17\n90000000"
	};
	size_t i;
	time_t value = (time_t)77;

	for (i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++)
		assert(rc_storage_time_parse_status(
			invalid[i], strlen(invalid[i]), &value) == EINVAL);
	assert(value == (time_t)77);
}

static void
test_overflow_and_invalid_arguments_fail_closed(void)
{
	char too_large[32];
	time_t value = (time_t)77;
	unsigned long overflow = (unsigned long)LONG_MAX + 1UL;

	assert(snprintf(too_large, sizeof(too_large), "%lu", overflow) > 0);
	assert(rc_storage_time_parse_status(
		too_large, strlen(too_large), &value) == EOVERFLOW);
	assert(value == (time_t)77);
	assert(rc_storage_time_parse_status(NULL, 1U, &value) == EINVAL);
	assert(rc_storage_time_parse_status("1", 1U, NULL) == EINVAL);
}

static void
test_missing_persisted_file_is_optional_but_other_open_errors_are_not(void)
{
	assert(rc_storage_time_restore_open_status(-1, ENOENT) == 0);
	assert(rc_storage_time_restore_open_status(3, 0) == 0);
	assert(rc_storage_time_restore_open_status(-1, EACCES) == EACCES);
	assert(rc_storage_time_restore_open_status(-1, 0) == EIO);
	assert(rc_storage_time_restore_open_status(-1, -1) == EIO);
}

static void
test_restore_syscall_failures_are_normalized(void)
{
	assert(rc_storage_time_restore_operation_status(0, EACCES, EIO) == 0);
	assert(rc_storage_time_restore_operation_status(-1, EACCES, EIO) == EACCES);
	assert(rc_storage_time_restore_operation_status(-1, 0, EOVERFLOW) == EOVERFLOW);
	assert(rc_storage_time_restore_operation_status(-1, 0, 0) == EIO);
}

static void
test_later_restore_failure_does_not_mask_first_error(void)
{
	assert(rc_storage_time_restore_first_error(0, EACCES) == EACCES);
	assert(rc_storage_time_restore_first_error(EINVAL, EIO) == EINVAL);
	assert(rc_storage_time_restore_first_error(EINVAL, EBADF) == EINVAL);
	assert(rc_storage_time_restore_first_error(EINVAL, EACCES) == EINVAL);
	assert(rc_storage_time_restore_first_error(
		EINVAL, rc_storage_time_restore_operation_status(-1, EBADF, EIO)) == EINVAL);
	assert(rc_storage_time_restore_first_error(
		EINVAL, rc_storage_time_restore_operation_status(-1, 0, EIO)) == EINVAL);
	assert(rc_storage_time_restore_first_error(EINVAL, 0) == EINVAL);
}

static void
test_parent_directory_sync_failure_is_reported_and_retry_succeeds(void)
{
	char directory[] = "/tmp/storage-time-sync.XXXXXX";
	char target[128];

	assert(mkdtemp(directory) != NULL);
	assert(snprintf(target, sizeof(target), "%s/system_time", directory) > 0);

	storage_time_sync_fsync_calls = 0;
	storage_time_sync_fsync_error = EIO;
	errno = 0;
	assert(config_file_sync_parent(target) == -1);
	assert(errno == EIO);
	assert(storage_time_sync_fsync_calls == 1);

	/* A later retry must be able to durably sync the same parent directory. */
	storage_time_sync_fsync_error = 0;
	errno = 0;
	assert(config_file_sync_parent(target) == 0);
	assert(storage_time_sync_fsync_calls == 2);
	assert(rmdir(directory) == 0);
}


static void
test_file_sync_retries_eintr_and_caps_retries(void)
{
	char path[] = "/tmp/storage-time-file-sync.XXXXXX";
	int fd = mkstemp(path);

	assert(fd >= 0);

	storage_time_file_fsync_calls = 0;
	storage_time_file_fsync_eintr_failures = 2U;
	errno = 0;
	assert(config_file_sync_fd(fd) == 0);
	assert(storage_time_file_fsync_calls == 3U);
	assert(storage_time_file_fsync_eintr_failures == 0U);

	/* Initial attempt plus the documented bounded retry count. */
	storage_time_file_fsync_calls = 0;
	storage_time_file_fsync_eintr_failures =
		CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U;
	errno = 0;
	assert(config_file_sync_fd(fd) == -1);
	assert(errno == EINTR);
	assert(storage_time_file_fsync_calls ==
		CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U);

	storage_time_file_fsync_calls = 0;
	storage_time_file_fsync_eintr_failures = 0;
	storage_time_file_fsync_error = EIO;
	errno = 0;
	assert(config_file_sync_fd(fd) == -1);
	assert(errno == EIO);
	assert(storage_time_file_fsync_calls == 1U);
	storage_time_file_fsync_error = 0;

	assert(close(fd) == 0);
	assert(unlink(path) == 0);
}

int
main(void)
{
	test_decimal_epoch_is_parsed_exactly();
	test_empty_zero_and_non_decimal_values_are_rejected();
	test_overflow_and_invalid_arguments_fail_closed();
	test_missing_persisted_file_is_optional_but_other_open_errors_are_not();
	test_restore_syscall_failures_are_normalized();
	test_later_restore_failure_does_not_mask_first_error();
	test_parent_directory_sync_failure_is_reported_and_retry_succeeds();
	test_file_sync_retries_eintr_and_caps_retries();
	puts("RC persisted system-time parser and durable publication: PASS");
	return 0;
}
