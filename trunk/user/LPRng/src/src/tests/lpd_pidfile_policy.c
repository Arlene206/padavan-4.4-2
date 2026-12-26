#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <process_io_retry_policy.h>
#include "lpd_pidfile_policy.h"
#include "lpd_select_error_policy.h"

static void expect_valid(const char *text, size_t length, pid_t expected)
{
	pid_t pid = 0;
	assert(lpd_pidfile_parse(text, length, &pid) == 0);
	assert(pid == expected);
}

static void expect_invalid(const char *text, size_t length)
{
	pid_t pid = 0;
	assert(lpd_pidfile_parse(text, length, &pid) == -1);
	assert(errno == EINVAL);
}


struct fake_read_state {
    unsigned int interruptions;
    unsigned int calls;
    int failure_errno;
    const char *data;
    size_t data_length;
    size_t data_offset;
};

static ssize_t fake_process_read(int fd, void *buffer, size_t length,
                                 void *context)
{
    struct fake_read_state *state = (struct fake_read_state *)context;
    size_t copy_length;

    assert(fd == 7);
    ++state->calls;
    if (state->calls <= state->interruptions) {
        errno = EINTR;
        return -1;
    }
    if (state->failure_errno != 0) {
        errno = state->failure_errno;
        return -1;
    }
    if (state->data_offset >= state->data_length)
        return 0;
    copy_length = state->data_length - state->data_offset;
    if (copy_length > length)
        copy_length = length;
    memcpy(buffer, state->data + state->data_offset, copy_length);
    state->data_offset += copy_length;
    return (ssize_t)copy_length;
}

static void test_legacy_pid_read_succeeds_after_eight_interruptions(void)
{
    struct fake_read_state state;
    char buffer[4] = { 0, 0, 0, 0 };
    size_t used = 0;

    memset(&state, 0, sizeof(state));
    state.interruptions = PROCESS_IO_MAX_INTERRUPTS;
    state.data = "123";
    state.data_length = 3;
    assert(lpd_pidfile_read_legacy_bounded(7, buffer, sizeof(buffer) - 1,
                                           &used, fake_process_read, &state) == 0);
    assert(used == 3);
    assert(state.calls == PROCESS_IO_MAX_INTERRUPTS + 2U);
    assert(strcmp(buffer, "123") == 0);
}

static void test_legacy_pid_read_stops_after_retry_budget(void)
{
    struct fake_read_state state;
    char buffer[4];
    size_t used = 0;

    memset(&state, 0, sizeof(state));
    state.interruptions = PROCESS_IO_MAX_INTERRUPTS + 1U;
    errno = 0;
    assert(lpd_pidfile_read_legacy_bounded(7, buffer, sizeof(buffer) - 1,
                                           &used, fake_process_read, &state) == -1);
    assert(errno == EINTR);
    assert(used == 0);
    assert(state.calls == PROCESS_IO_MAX_INTERRUPTS + 1U);
}

static void test_legacy_pid_read_propagates_non_eintr_error(void)
{
    struct fake_read_state state;
    char buffer[4];
    size_t used = 0;

    memset(&state, 0, sizeof(state));
    state.failure_errno = EIO;
    errno = 0;
    assert(lpd_pidfile_read_legacy_bounded(7, buffer, sizeof(buffer) - 1,
                                           &used, fake_process_read, &state) == -1);
    assert(errno == EIO);
    assert(state.calls == 1U);
}

static void test_legacy_pid_read_rejects_oversized_records(void)
{
    struct fake_read_state state;
    char buffer[4];
    size_t used = 0;

    memset(&state, 0, sizeof(state));
    state.data = "1234";
    state.data_length = 4;
    errno = 0;
    assert(lpd_pidfile_read_legacy_bounded(7, buffer, sizeof(buffer) - 1,
                                           &used, fake_process_read, &state) == -1);
    assert(errno == EOVERFLOW);
    assert(used == 3);
    assert(memcmp(buffer, "123", 3) == 0);
    assert(state.calls == 2U);
}


struct fake_write_state {
    unsigned int interruptions;
    unsigned int calls;
    int failure_errno;
    const char *expected_data;
    size_t expected_length;
};

static ssize_t fake_process_write(int fd, const void *buffer, size_t length,
                                  void *context)
{
    struct fake_write_state *state = (struct fake_write_state *)context;

    assert(fd == 8);
    ++state->calls;
    assert(length == state->expected_length);
    assert(memcmp(buffer, state->expected_data, length) == 0);
    if (state->calls <= state->interruptions) {
        errno = EINTR;
        return -1;
    }
    if (state->failure_errno != 0) {
        errno = state->failure_errno;
        return -1;
    }
    return (ssize_t)length;
}

static void test_stream_write_succeeds_after_eight_interruptions(void)
{
    struct fake_write_state state;
    const char output[] = "xyz";

    memset(&state, 0, sizeof(state));
    state.interruptions = PROCESS_IO_MAX_INTERRUPTS;
    state.expected_data = output;
    state.expected_length = sizeof(output) - 1;
    assert(process_io_write_with_retry(8, output, sizeof(output) - 1,
                                       fake_process_write, &state) == 3);
    assert(state.calls == PROCESS_IO_MAX_INTERRUPTS + 1U);
}

static void test_stream_write_stops_after_retry_budget(void)
{
    struct fake_write_state state;
    const char output[] = "x";

    memset(&state, 0, sizeof(state));
    state.interruptions = PROCESS_IO_MAX_INTERRUPTS + 1U;
    state.expected_data = output;
    state.expected_length = sizeof(output) - 1;
    errno = 0;
    assert(process_io_write_with_retry(8, output, sizeof(output) - 1,
                                       fake_process_write, &state) == -1);
    assert(errno == EINTR);
    assert(state.calls == PROCESS_IO_MAX_INTERRUPTS + 1U);
}

static void test_stream_write_propagates_non_eintr_error(void)
{
    struct fake_write_state state;
    const char output[] = "x";

    memset(&state, 0, sizeof(state));
    state.failure_errno = EIO;
    state.expected_data = output;
    state.expected_length = sizeof(output) - 1;
    errno = 0;
    assert(process_io_write_with_retry(8, output, sizeof(output) - 1,
                                       fake_process_write, &state) == -1);
    assert(errno == EIO);
    assert(state.calls == 1U);
}

static void test_lpd_listener_select_retries_only_after_eintr(void)
{
	assert(lpd_select_error_should_retry(-1, EINTR));
	assert(!lpd_select_error_should_retry(-1, EBADF));
	assert(!lpd_select_error_should_retry(-1, EIO));
	assert(!lpd_select_error_should_retry(-1, 0));
	assert(!lpd_select_error_should_retry(0, EINTR));
	assert(!lpd_select_error_should_retry(1, EINTR));
}

int main(void)
{
	char maximum[32];

	test_legacy_pid_read_succeeds_after_eight_interruptions();
	test_legacy_pid_read_stops_after_retry_budget();
	test_legacy_pid_read_propagates_non_eintr_error();
	test_legacy_pid_read_rejects_oversized_records();
	test_stream_write_succeeds_after_eight_interruptions();
	test_stream_write_stops_after_retry_budget();
	test_stream_write_propagates_non_eintr_error();
	test_lpd_listener_select_retries_only_after_eintr();
	expect_valid("2", 1, (pid_t)2);
	expect_valid("00042", 5, (pid_t)42);
	snprintf(maximum, sizeof(maximum), "%d", INT_MAX);
	expect_valid(maximum, strlen(maximum), (pid_t)INT_MAX);

	expect_invalid("", 0);
	expect_invalid("0", 1);
	expect_invalid("1", 1);
	expect_invalid("+2", 2);
	expect_invalid("-2", 2);
	expect_invalid(" 2", 2);
	expect_invalid("2 ", 2);
	expect_invalid("2\n", 2);
	expect_invalid("2x", 2);
	expect_invalid("2147483648", 10);
	expect_invalid("999999999999999999999999999999", 30);
	expect_invalid("12345678901234567890123456789012", 32);

	puts("LPD PID-file and raw-stream bounded I/O regression: PASS");
	return 0;
}
