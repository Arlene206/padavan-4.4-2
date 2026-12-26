#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "iapp_event_log_policy.h"
#include "iapp_event_log_poll_policy.h"

static void
test_event_log_poll_uses_monotonic_elapsed_time(void)
{
	struct timespec last, now;

	last.tv_sec = 100;
	last.tv_nsec = 900000000L;
	now.tv_sec = 101;
	now.tv_nsec = 899999999L;
	assert(iapp_event_log_poll_due(&now, &last) == 0);

	now.tv_nsec = 900000000L;
	assert(iapp_event_log_poll_due(&now, &last) == 1);

	now.tv_sec = 102;
	now.tv_nsec = 0;
	assert(iapp_event_log_poll_due(&now, &last) == 1);

	/* A backwards clock sample must not trigger a spurious poll. */
	now.tv_sec = 99;
	now.tv_nsec = 999999999L;
	assert(iapp_event_log_poll_due(&now, &last) == 0);

	now.tv_sec = 100;
	now.tv_nsec = 800000000L;
	assert(iapp_event_log_poll_due(&now, &last) == 0);

	assert(iapp_event_log_poll_due(NULL, &last) == -1);
	assert(iapp_event_log_poll_due(&now, NULL) == -1);
	now.tv_sec = -1;
	now.tv_nsec = 0;
	assert(iapp_event_log_poll_due(&now, &last) == -1);
	now.tv_sec = 100;
	last.tv_sec = -1;
	assert(iapp_event_log_poll_due(&now, &last) == -1);
	last.tv_sec = 100;
	now.tv_nsec = -1;
	assert(iapp_event_log_poll_due(&now, &last) == -1);
	now.tv_nsec = 1000000000L;
	assert(iapp_event_log_poll_due(&now, &last) == -1);
}


#define FILE_CAPACITY 128

struct fake_file {
	unsigned char data[FILE_CAPACITY];
	size_t length, bytes_written, fail_after, max_write;
	int fail_writes, interrupt_writes, fail_truncate, zero_write, truncate_calls;
};

static void init_file(struct fake_file *file, const char *initial)
{
	memset(file, 0, sizeof(*file));
	file->length = strlen(initial);
	memcpy(file->data, initial, file->length);
}

static ssize_t fake_write(int fd, const void *buffer, size_t length, void *context)
{
	struct fake_file *file = (struct fake_file *)context;
	size_t amount = length;
	(void)fd;
	if (file->interrupt_writes > 0) {
		file->interrupt_writes--;
		errno = EINTR;
		return -1;
	}
	if (file->zero_write)
		return 0;
	if (file->fail_writes && file->bytes_written >= file->fail_after) {
		errno = ENOSPC;
		return -1;
	}
	if (file->max_write != 0 && amount > file->max_write)
		amount = file->max_write;
	if (file->fail_writes && amount > file->fail_after - file->bytes_written)
		amount = file->fail_after - file->bytes_written;
	if (amount == 0) {
		errno = ENOSPC;
		return -1;
	}
	assert(file->length + amount <= sizeof(file->data));
	memcpy(file->data + file->length, buffer, amount);
	file->length += amount;
	file->bytes_written += amount;
	return (ssize_t)amount;
}

static int fake_truncate(int fd, off_t length, void *context)
{
	struct fake_file *file = (struct fake_file *)context;
	(void)fd;
	file->truncate_calls++;
	if (file->fail_truncate) {
		errno = EPERM;
		return -1;
	}
	assert(length >= 0 && (size_t)length <= file->length);
	file->length = (size_t)length;
	return 0;
}

static int append_transaction(struct fake_file *file, const void *records,
			      size_t count, size_t record_size,
			      int *rollback_succeeded)
{
	return iapp_event_log_append_transaction(
		10, records, count, record_size, 3,
		fake_write, fake_truncate, file, rollback_succeeded);
}

static void test_transaction_handles_short_writes_and_eintr(void)
{
	struct fake_file file;
	const char records[] = "ONETWO";
	int rollback_succeeded = 0;
	init_file(&file, "abc");
	file.max_write = 2;
	file.interrupt_writes = 1;
	assert(append_transaction(&file, records, 2, 3, &rollback_succeeded) == 0);
	assert(rollback_succeeded == 1 && file.length == 9);
	assert(memcmp(file.data, "abcONETWO", 9) == 0 && file.truncate_calls == 0);
}

static void test_partial_record_write_rolls_back_entire_batch(void)
{
	struct fake_file file;
	const char records[] = "ONETWO";
	int rollback_succeeded = 0;
	init_file(&file, "abc");
	file.fail_writes = 1;
	file.fail_after = 2;
	assert(append_transaction(&file, records, 2, 3, &rollback_succeeded) == -1);
	assert(errno == ENOSPC && rollback_succeeded == 1);
	assert(file.length == 3 && memcmp(file.data, "abc", 3) == 0);
	assert(file.truncate_calls == 1);
}

static void test_failed_rollback_does_not_mask_write_error(void)
{
	struct fake_file file;
	const char records[] = "ONETWO";
	int rollback_succeeded = 1;
	init_file(&file, "abc");
	file.fail_writes = 1;
	file.fail_after = 2;
	file.fail_truncate = 1;
	assert(append_transaction(&file, records, 2, 3, &rollback_succeeded) == -1);
	assert(errno == ENOSPC && rollback_succeeded == 0);
	assert(file.length == 5 && file.truncate_calls == 1);
}

static void test_zero_write_rolls_back_with_eio(void)
{
	struct fake_file file;
	const char records[] = "ONETWO";
	int rollback_succeeded = 0;
	init_file(&file, "abc");
	file.zero_write = 1;
	assert(append_transaction(&file, records, 2, 3, &rollback_succeeded) == -1);
	assert(errno == EIO && rollback_succeeded == 1 && file.length == 3);
}

static void test_invalid_arguments_and_size_overflow(void)
{
	struct fake_file file;
	const char record[] = "xx";
	int rollback_succeeded = 0;
	init_file(&file, "abc");
	assert(iapp_event_log_append_transaction(
		-1, record, 1, 2, 3, fake_write, fake_truncate,
		&file, &rollback_succeeded) == -1);
	assert(errno == EINVAL);
	assert(iapp_event_log_append_transaction(
		10, record, ((size_t)-1) / 2 + 1, 2, 3,
		fake_write, fake_truncate, &file, &rollback_succeeded) == -1);
	assert(errno == EOVERFLOW && file.length == 3);
}


int
main(void)
{
	const size_t header_size = 4;
	const size_t record_size = 12;
	const size_t maximum_events = 30;
	const size_t maximum_size = header_size + maximum_events * record_size;

	test_event_log_poll_uses_monotonic_elapsed_time();

	assert(iapp_event_log_table_fits(header_size, 0, maximum_events,
					 header_size, record_size, maximum_size));
	assert(iapp_event_log_table_fits(header_size + 2 * record_size, 2,
					 maximum_events, header_size,
					 record_size, maximum_size));
	assert(iapp_event_log_table_fits(maximum_size, maximum_events,
					 maximum_events, header_size,
					 record_size, maximum_size));

	assert(!iapp_event_log_table_fits(header_size - 1, 0, maximum_events,
					  header_size, record_size, maximum_size));
	assert(!iapp_event_log_table_fits(header_size + 2 * record_size - 1,
					 2, maximum_events, header_size,
					 record_size, maximum_size));
	assert(!iapp_event_log_table_fits(maximum_size, maximum_events + 1,
					 maximum_events, header_size,
					 record_size, maximum_size));
	assert(!iapp_event_log_table_fits(maximum_size + 1, 1,
					 maximum_events, header_size,
					 record_size, maximum_size));
	assert(!iapp_event_log_table_fits(header_size, 1, maximum_events,
					 header_size, 0, maximum_size));
	assert(!iapp_event_log_table_fits(header_size, 0, maximum_events,
					 header_size + 1, record_size, maximum_size));


	test_transaction_handles_short_writes_and_eintr();
	test_partial_record_write_rolls_back_entire_batch();
	test_failed_rollback_does_not_mask_write_error();
	test_zero_write_rolls_back_with_eio();
	test_invalid_arguments_and_size_overflow();
	puts("Ralink IAPP event-log policy and append transaction: PASS");
	return 0;
}
