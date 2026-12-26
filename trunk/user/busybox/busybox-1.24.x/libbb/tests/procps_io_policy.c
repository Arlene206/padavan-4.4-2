#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "procps_io_policy.h"

struct fake_open_state {
	unsigned int interruptions_before_result;
	unsigned int calls;
	int result_fd;
	int error;
};

static int
fake_open(const char *path, int flags, void *opaque)
{
	struct fake_open_state *state = (struct fake_open_state *)opaque;

	assert(strcmp(path, "/proc/123/stat") == 0);
	assert(flags == O_RDONLY);
	++state->calls;
	if (state->calls <= state->interruptions_before_result) {
		errno = EINTR;
		return -1;
	}
	if (state->error) {
		errno = state->error;
		return -1;
	}
	return state->result_fd;
}

struct fake_readdir_state {
	unsigned int interruptions_before_result;
	unsigned int calls;
	int return_entry;
	int error;
	struct dirent entry;
};

static struct dirent *
fake_readdir(DIR *directory, void *opaque)
{
	struct fake_readdir_state *state = (struct fake_readdir_state *)opaque;

	(void)directory;
	++state->calls;
	if (state->calls <= state->interruptions_before_result) {
		errno = EINTR;
		return NULL;
	}
	if (state->error) {
		errno = state->error;
		return NULL;
	}
	return state->return_entry ? &state->entry : NULL;
}

struct fake_read_state {
	unsigned int interruptions_before_result;
	unsigned int calls;
	ssize_t result;
	int error;
};

static ssize_t
fake_read(int fd, void *buffer, size_t length, void *opaque)
{
	struct fake_read_state *state = (struct fake_read_state *)opaque;

	(void)fd;
	++state->calls;
	if (state->calls <= state->interruptions_before_result) {
		errno = EINTR;
		return -1;
	}
	if (state->error) {
		errno = state->error;
		return -1;
	}
	if (state->result > 0 && length > 0)
		((char *)buffer)[0] = 'r';
	return state->result;
}

struct fake_record_state {
	const char *data;
	size_t data_length;
	size_t data_offset;
	size_t max_chunk;
	unsigned int calls;
	unsigned int interruptions_before_result;
	unsigned int fail_call;
	int fail_error;
};

static ssize_t
fake_record_read(int fd, void *buffer, size_t length, void *opaque)
{
	struct fake_record_state *state = (struct fake_record_state *)opaque;
	size_t count;

	(void)fd;
	++state->calls;
	if (state->calls <= state->interruptions_before_result) {
		errno = EINTR;
		return -1;
	}
	if (state->fail_call != 0 && state->calls == state->fail_call) {
		errno = state->fail_error;
		return -1;
	}
	if (state->data_offset == state->data_length)
		return 0;
	count = state->data_length - state->data_offset;
	if (count > length)
		count = length;
	if (state->max_chunk != 0 && count > state->max_chunk)
		count = state->max_chunk;
	memcpy(buffer, state->data + state->data_offset, count);
	state->data_offset += count;
	return (ssize_t)count;
}

static void
test_bounded_record_respects_uint16_argv_limit(void)
{
	size_t maximum = (size_t)UINT16_MAX;
	char *payload = malloc(maximum + 1U);
	char *record = NULL;
	size_t length = 0;
	struct fake_record_state state;

	assert(payload != NULL);
	memset(payload, 'x', maximum + 1U);
	payload[maximum - 1U] = '\0';

	memset(&state, 0, sizeof(state));
	state.data = payload;
	state.data_length = maximum;
	state.max_chunk = 997U;
	assert(procps_read_bounded_record_alloc_with(
		7, &record, &length, maximum, 1024U,
		fake_record_read, &state) == 0);
	assert(length == maximum);
	assert(memcmp(record, payload, maximum) == 0);
	assert(record[length] == '\0');
	assert(state.data_offset == maximum);
	free(record);

	record = NULL;
	length = 0;
	memset(&state, 0, sizeof(state));
	state.data = payload;
	state.data_length = maximum + 1U;
	state.max_chunk = 997U;
	assert(procps_read_bounded_record_alloc_with(
		7, &record, &length, maximum, 1024U,
		fake_record_read, &state) == -1);
	assert(errno == EOVERFLOW);
	assert(record == NULL);
	assert(length == 0);
	free(payload);
}

static void
test_only_vanished_process_errors_are_skippable(void)
{
	assert(procps_scan_error_is_gone(ENOENT));
	assert(procps_scan_error_is_gone(ESRCH));
	assert(!procps_scan_error_is_gone(EACCES));
	assert(!procps_scan_error_is_gone(EPERM));
	assert(!procps_scan_error_is_gone(EIO));
	assert(!procps_scan_error_is_gone(EINTR));
	assert(!procps_scan_error_is_gone(ENOMEM));
	assert(!procps_scan_error_is_gone(0));
}

static void
test_retries_after_interrupted_opens(void)
{
	struct fake_open_state state = { 3U, 0U, 9, 0 };
	int fd = procps_open_with_retry_cb(
		"/proc/123/stat", O_RDONLY, fake_open, &state);

	assert(fd == 9);
	assert(state.calls == 4U);
}

static void
test_open_interrupt_retries_are_bounded(void)
{
	struct fake_open_state state = {
		PROCPS_READ_MAX_INTERRUPTS + 1U, 0U, 9, 0
	};
	int fd;

	errno = 0;
	fd = procps_open_with_retry_cb(
		"/proc/123/stat", O_RDONLY, fake_open, &state);
	assert(fd == -1);
	assert(errno == EINTR);
	assert(state.calls == PROCPS_READ_MAX_INTERRUPTS + 1U);
}

static void
test_non_interrupted_open_errors_are_not_retried(void)
{
	struct fake_open_state state = { 0U, 0U, 9, EACCES };
	int fd;

	errno = 0;
	fd = procps_open_with_retry_cb(
		"/proc/123/stat", O_RDONLY, fake_open, &state);
	assert(fd == -1);
	assert(errno == EACCES);
	assert(state.calls == 1U);
}

static void
test_invalid_open_callback_fails_closed(void)
{
	errno = 0;
	assert(procps_open_with_retry_cb("/proc/123/stat", O_RDONLY,
					 NULL, NULL) == -1);
	assert(errno == EINVAL);
}

static void
test_retries_after_interrupted_directory_reads(void)
{
	struct fake_readdir_state state;
	struct dirent *entry;

	memset(&state, 0, sizeof(state));
	state.interruptions_before_result = 2U;
	state.return_entry = 1;
	entry = procps_readdir_with_retry_cb((DIR *)(void *)&state,
					    fake_readdir, &state);
	assert(entry == &state.entry);
	assert(state.calls == 3U);
}

static void
test_directory_read_interrupt_retries_are_bounded(void)
{
	struct fake_readdir_state state;
	struct dirent *entry;

	memset(&state, 0, sizeof(state));
	state.interruptions_before_result = PROCPS_READ_MAX_INTERRUPTS + 1U;
	errno = 0;
	entry = procps_readdir_with_retry_cb((DIR *)(void *)&state,
					    fake_readdir, &state);
	assert(entry == NULL);
	assert(state.calls == PROCPS_READ_MAX_INTERRUPTS + 1U);
	assert(errno == EINTR);
}

static void
test_directory_read_preserves_non_eintr_errors(void)
{
	struct fake_readdir_state state;

	memset(&state, 0, sizeof(state));
	state.error = EIO;
	errno = 0;
	assert(procps_readdir_with_retry_cb((DIR *)(void *)&state,
					    fake_readdir, &state) == NULL);
	assert(state.calls == 1U);
	assert(errno == EIO);
}

static void
test_directory_eof_clears_stale_errno(void)
{
	struct fake_readdir_state state;

	memset(&state, 0, sizeof(state));
	errno = EIO;
	assert(procps_readdir_with_retry_cb((DIR *)(void *)&state,
					    fake_readdir, &state) == NULL);
	assert(state.calls == 1U);
	assert(errno == 0);
}

static void
test_invalid_readdir_callback_fails_closed(void)
{
	struct fake_readdir_state state;

	memset(&state, 0, sizeof(state));
	errno = 0;
	assert(procps_readdir_with_retry_cb((DIR *)(void *)&state,
					    NULL, &state) == NULL);
	assert(errno == EINVAL);
}

static void
test_retries_after_interrupted_reads(void)
{
	struct fake_read_state state = { 3U, 0U, 1, 0 };
	char buffer[4] = {0};
	ssize_t result = procps_read_with_retry_cb(
		7, buffer, sizeof(buffer), fake_read, &state);

	assert(result == 1);
	assert(state.calls == 4U);
	assert(buffer[0] == 'r');
}

static void
test_interrupt_retries_are_bounded(void)
{
	struct fake_read_state state = {
		PROCPS_READ_MAX_INTERRUPTS + 1U, 0U, 1, 0
	};
	char buffer[4] = {0};
	ssize_t result;

	errno = 0;
	result = procps_read_with_retry_cb(
		7, buffer, sizeof(buffer), fake_read, &state);
	assert(result == -1);
	assert(errno == EINTR);
	assert(state.calls == PROCPS_READ_MAX_INTERRUPTS + 1U);
}

static void
test_non_interrupted_errors_are_not_retried(void)
{
	struct fake_read_state state = { 0U, 0U, -1, EIO };
	char buffer[4] = {0};
	ssize_t result;

	errno = 0;
	result = procps_read_with_retry_cb(
		7, buffer, sizeof(buffer), fake_read, &state);
	assert(result == -1);
	assert(errno == EIO);
	assert(state.calls == 1U);
}

static void
test_eof_is_returned_without_retry(void)
{
	struct fake_read_state state = { 0U, 0U, 0, 0 };
	ssize_t result = procps_read_with_retry_cb(
		7, NULL, 0U, fake_read, &state);

	assert(result == 0);
	assert(state.calls == 1U);
}

static void
test_invalid_callback_fails_closed(void)
{
	char buffer[1] = {0};
	ssize_t result;

	errno = 0;
	result = procps_read_with_retry_cb(7, buffer, sizeof(buffer), NULL, NULL);
	assert(result == -1);
	assert(errno == EINVAL);
}

static void
test_bounded_record_collects_short_reads(void)
{
	const char payload[] = "daemon\0--config\0/tmp/service.conf";
	struct fake_record_state state;
	char *record = NULL;
	size_t length = 0;

	memset(&state, 0, sizeof(state));
	state.data = payload;
	state.data_length = sizeof(payload) - 1U;
	state.max_chunk = 3U;
	state.interruptions_before_result = 2U;
	assert(procps_read_bounded_record_alloc_with(
		7, &record, &length, sizeof(payload) - 1U, 2U,
		fake_record_read, &state) == 0);
	assert(length == sizeof(payload) - 1U);
	assert(memcmp(record, payload, length) == 0);
	assert(record[length] == '\0');
	assert(state.calls > 3U);
	assert(errno == 0);
	free(record);
}

static void
test_bounded_record_accepts_empty_kernel_thread_cmdline(void)
{
	struct fake_record_state state;
	char *record = NULL;
	size_t length = 99U;

	memset(&state, 0, sizeof(state));
	state.data = "";
	state.data_length = 0;
	assert(procps_read_bounded_record_alloc_with(
		7, &record, &length, (size_t)UINT16_MAX, 16U,
		fake_record_read, &state) == 0);
	assert(record != NULL);
	assert(length == 0);
	assert(record[0] == '\0');
	assert(state.calls == 1U);
	assert(errno == 0);
	free(record);
}

static void
test_bounded_record_accepts_exact_capacity(void)
{
	const char payload[] = "1234";
	struct fake_record_state state;
	char record[sizeof(payload)];
	size_t length = 99U;

	memset(&state, 0, sizeof(state));
	state.data = payload;
	state.data_length = sizeof(payload) - 1U;
	state.max_chunk = 2U;
	assert(procps_read_bounded_record_with(
		7, record, sizeof(record), &length, fake_record_read, &state) == 0);
	assert(length == sizeof(payload) - 1U);
	assert(memcmp(record, payload, length) == 0);
	assert(record[length] == '\0');
}

static void
test_bounded_record_rejects_overflow(void)
{
	const char payload[] = "12345";
	struct fake_record_state state;
	char record[5];
	size_t length = 77U;
	char *allocated = NULL;
	size_t allocated_length = 66U;

	memset(&state, 0, sizeof(state));
	state.data = payload;
	state.data_length = sizeof(payload) - 1U;
	state.max_chunk = 2U;
	assert(procps_read_bounded_record_with(
		7, record, sizeof(record), &length, fake_record_read, &state) == -1);
	assert(errno == EOVERFLOW);
	assert(length == 77U);

	memset(&state, 0, sizeof(state));
	state.data = payload;
	state.data_length = sizeof(payload) - 1U;
	state.max_chunk = 2U;
	assert(procps_read_bounded_record_alloc_with(
		7, &allocated, &allocated_length, 4U, 2U,
		fake_record_read, &state) == -1);
	assert(errno == EOVERFLOW);
	assert(allocated == NULL);
	assert(allocated_length == 66U);
}

static void
test_bounded_record_propagates_read_errors(void)
{
	const char payload[] = "abcdef";
	struct fake_record_state state;
	char *record = NULL;
	size_t length = 55U;

	memset(&state, 0, sizeof(state));
	state.data = payload;
	state.data_length = sizeof(payload) - 1U;
	state.max_chunk = 2U;
	state.fail_call = 2U;
	state.fail_error = EACCES;
	assert(procps_read_bounded_record_alloc_with(
		7, &record, &length, 64U, 2U, fake_record_read, &state) == -1);
	assert(errno == EACCES);
	assert(record == NULL);
	assert(length == 55U);
}

int
main(void)
{
	test_bounded_record_collects_short_reads();
	test_bounded_record_accepts_empty_kernel_thread_cmdline();
	test_bounded_record_accepts_exact_capacity();
	test_bounded_record_rejects_overflow();
	test_bounded_record_propagates_read_errors();
	test_bounded_record_respects_uint16_argv_limit();
	test_only_vanished_process_errors_are_skippable();
	test_retries_after_interrupted_directory_reads();
	test_directory_read_interrupt_retries_are_bounded();
	test_directory_read_preserves_non_eintr_errors();
	test_directory_eof_clears_stale_errno();
	test_invalid_readdir_callback_fails_closed();
	test_retries_after_interrupted_opens();
	test_open_interrupt_retries_are_bounded();
	test_non_interrupted_open_errors_are_not_retried();
	test_invalid_open_callback_fails_closed();
	test_retries_after_interrupted_reads();
	test_interrupt_retries_are_bounded();
	test_non_interrupted_errors_are_not_retried();
	test_eof_is_returned_without_retry();
	test_invalid_callback_fails_closed();
	puts("BusyBox procps interrupted-read policy regression: PASS");
	return 0;
}
