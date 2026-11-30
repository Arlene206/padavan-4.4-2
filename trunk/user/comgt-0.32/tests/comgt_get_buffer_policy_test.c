#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "../comgt_get_buffer_policy.h"
#include "../comgt_string_policy.h"
#include "../comgt_io_policy.h"
#include "../comgt_waitfor_policy.h"
#include "../comgt_token_policy.h"

struct guarded_buffer {
    unsigned char before;
    char data[8];
    unsigned char after;
};

/* A diagnostic needs prefix + truncated text + ellipsis + NUL. */
struct guarded_diagnostic_buffer {
    unsigned char before;
    char data[11];
    unsigned char after;
};

static void test_modem_buffer_boundaries(void)
{
    struct guarded_buffer guarded;
    size_t used = 0;
    int truncated = 0;
    char one[1] = {'x'};
    size_t one_used = 0;
    int one_truncated = 0;

    guarded.before = 0xa5;
    guarded.after = 0x5a;
    memset(guarded.data, 'x', sizeof(guarded.data));
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'a') == 1);
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'b') == 1);
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'c') == 1);
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'd') == 1);
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'e') == 1);
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'f') == 1);
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'g') == 1);
    assert(used == 7 && strcmp(guarded.data, "abcdefg") == 0);
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'h') == 0);
    assert(used == 7 && truncated == 1 && guarded.data[7] == '\0');
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'i') == 0);
    assert(guarded.before == 0xa5 && guarded.after == 0x5a);

    assert(comgt_get_buffer_append(one, sizeof(one), &one_used,
                                   &one_truncated, 'z') == 0);
    assert(one[0] == '\0' && one_used == 0 && one_truncated == 1);
    errno = 0;
    assert(comgt_get_buffer_append(NULL, 1, &one_used, &one_truncated,
                                   'x') == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(comgt_get_buffer_append(one, 0, &one_used, &one_truncated,
                                   'x') == -1);
    assert(errno == EINVAL);
    one_used = sizeof(one);
    errno = 0;
    assert(comgt_get_buffer_append(one, sizeof(one), &one_used,
                                   &one_truncated, 'x') == -1);
    assert(errno == EINVAL);
}

static void test_string_append_overflow_is_atomic(void)
{
    struct guarded_buffer guarded;

    guarded.before = 0xa5;
    guarded.after = 0x5a;
    strcpy(guarded.data, "abcdef");
    assert(comgt_string_append_char(guarded.data, sizeof(guarded.data), 'g') == 0);
    assert(strcmp(guarded.data, "abcdefg") == 0);
    errno = 0;
    assert(comgt_string_append_char(guarded.data, sizeof(guarded.data), 'h') == -1);
    assert(errno == EOVERFLOW && strcmp(guarded.data, "abcdefg") == 0);
    assert(guarded.before == 0xa5 && guarded.after == 0x5a);
}

static void test_string_copy_append_and_overlap(void)
{
    char value[16] = "router";
    char replacement[8] = "old";

    assert(comgt_string_append_n(value, sizeof(value), value + 2, 4) == 0);
    assert(strcmp(value, "routeruter") == 0);
    assert(comgt_string_copy(replacement, sizeof(replacement), "1234567") == 0);
    assert(strcmp(replacement, "1234567") == 0);
    errno = 0;
    assert(comgt_string_copy(replacement, sizeof(replacement), "12345678") == -1);
    assert(errno == EOVERFLOW && replacement[0] == '\0');
}

static void test_formatted_append(void)
{
    char value[16] = "prefix";
    char small[8] = "base";

    assert(comgt_string_appendf(value, sizeof(value), "-%02d", 42) == 0);
    assert(strcmp(value, "prefix-42") == 0);
    errno = 0;
    assert(comgt_string_appendf(small, sizeof(small), "-%s", "long") == -1);
    assert(errno == EOVERFLOW && strcmp(small, "base") == 0);
}

static void test_string_policy_rejects_invalid_inputs(void)
{
    char bytes[3] = {'a', 'b', 'c'};

    errno = 0;
    assert(comgt_string_append(NULL, 1, "x") == -1 && errno == EINVAL);
    errno = 0;
    assert(comgt_string_append(bytes, sizeof(bytes), "x") == -1 && errno == EINVAL);
    errno = 0;
    assert(comgt_string_append(bytes, 0, "x") == -1 && errno == EINVAL);
    errno = 0;
    assert(comgt_string_appendf(bytes, sizeof(bytes), "%s", "x") == -1 && errno == EINVAL);
}


static void test_comgt_select_read_byte_policy(void)
{
    static const unsigned char bytes[] = {0x00, 0x7f, 0x80, 0xff};
    struct timeval timeout;
    unsigned char value = 0xaa;
    int pipe_fds[2];
    int i;

    assert(pipe(pipe_fds) == 0);
    timeout.tv_sec = 0;
    timeout.tv_usec = 10000;
    assert(comgt_select_read_byte(pipe_fds[0], &timeout, &value) == 0);
    assert(value == 0xaa);
    /* The helper must not consume the caller's timeout structure. */
    assert(timeout.tv_sec == 0 && timeout.tv_usec == 10000);

    timeout.tv_usec = 100000;
    for (i = 0; i < (int)(sizeof(bytes) / sizeof(bytes[0])); ++i) {
        assert(write(pipe_fds[1], &bytes[i], 1) == 1);
        assert(comgt_select_read_byte(pipe_fds[0], &timeout, &value) == 1);
        assert(value == bytes[i]);
    }

    assert(close(pipe_fds[1]) == 0);
    errno = 0;
    assert(comgt_select_read_byte(pipe_fds[0], &timeout, &value) == -1);
    assert(errno == EIO);
    assert(close(pipe_fds[0]) == 0);
}

static void test_comgt_select_read_byte_rejects_bad_descriptors(void)
{
    struct timeval timeout;
    unsigned char value;
    int pipe_fds[2];
    int closed_fd;

    timeout.tv_sec = 0;
    timeout.tv_usec = 10000;
    errno = 0;
    assert(comgt_select_read_byte(-1, &timeout, &value) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(comgt_select_read_byte(FD_SETSIZE, &timeout, &value) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(comgt_select_read_byte(0, NULL, &value) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(comgt_select_read_byte(0, &timeout, NULL) == -1);
    assert(errno == EINVAL);

    assert(pipe(pipe_fds) == 0);
    closed_fd = pipe_fds[0];
    assert(close(pipe_fds[0]) == 0);
    errno = 0;
    assert(comgt_select_read_byte(closed_fd, &timeout, &value) == -1);
    assert(errno == EBADF);
    assert(close(pipe_fds[1]) == 0);
}


struct injected_write_state {
    int calls;
    unsigned char value;
};

static struct injected_write_state injected_write;

static ssize_t
retry_once_writer(int fd, const void *buffer, size_t count)
{
    const unsigned char *value = (const unsigned char *)buffer;

    (void)fd;
    assert(count == 1);
    ++injected_write.calls;
    if (injected_write.calls == 1) {
        errno = EINTR;
        return -1;
    }
    injected_write.value = value[0];
    return 1;
}

static ssize_t
fail_write_writer(int fd, const void *buffer, size_t count)
{
    (void)fd;
    (void)buffer;
    (void)count;
    errno = EPIPE;
    return -1;
}

static ssize_t
zero_write_writer(int fd, const void *buffer, size_t count)
{
    (void)fd;
    (void)buffer;
    (void)count;
    return 0;
}

static void
test_comgt_write_byte_retries_interruption(void)
{
    int pipe_fds[2];
    unsigned char received = 0;

    injected_write.calls = 0;
    injected_write.value = 0;
    assert(comgt_write_byte_with(7, 0xa5, retry_once_writer) == 1);
    assert(injected_write.calls == 2);
    assert(injected_write.value == 0xa5);

    assert(pipe(pipe_fds) == 0);
    assert(comgt_write_byte(pipe_fds[1], 0x80) == 1);
    assert(read(pipe_fds[0], &received, 1) == 1);
    assert(received == 0x80);
    assert(close(pipe_fds[0]) == 0);
    assert(close(pipe_fds[1]) == 0);
}

static void
test_comgt_write_byte_reports_real_errors(void)
{
    errno = 0;
    assert(comgt_write_byte_with(7, 'x', fail_write_writer) == -1);
    assert(errno == EPIPE);

    errno = 0;
    assert(comgt_write_byte_with(7, 'x', zero_write_writer) == -1);
    assert(errno == EIO);

    errno = 0;
    assert(comgt_write_byte_with(-1, 'x', retry_once_writer) == -1);
    assert(errno == EINVAL);

    errno = 0;
    assert(comgt_write_byte_with(7, 'x', NULL) == -1);
    assert(errno == EINVAL);
}



struct guarded_waitfor_state {
    unsigned char before;
    struct comgt_waitfor_state state;
    unsigned char after;
};

static void test_waitfor_pattern_boundaries(void)
{
    struct guarded_waitfor_state guarded;
    char pattern[COMGT_WAITFOR_PATTERN_SIZE];
    char overlong[COMGT_WAITFOR_PATTERN_SIZE + 1];
    int i;

    guarded.before = 0xa5;
    guarded.after = 0x5a;
    comgt_waitfor_init(&guarded.state, 0);
    for (i = 0; i < COMGT_WAITFOR_MAX_PATTERNS; ++i) {
        snprintf(pattern, sizeof(pattern), "pattern-%02d", i);
        assert(comgt_waitfor_add_pattern(&guarded.state, pattern) == 0);
    }
    assert(guarded.state.pattern_count == COMGT_WAITFOR_MAX_PATTERNS);
    errno = 0;
    assert(comgt_waitfor_add_pattern(&guarded.state, "overflow") == -1);
    assert(errno == E2BIG);
    assert(guarded.state.pattern_count == COMGT_WAITFOR_MAX_PATTERNS);
    assert(guarded.before == 0xa5 && guarded.after == 0x5a);

    comgt_waitfor_init(&guarded.state, 0);
    memset(pattern, 'x', sizeof(pattern) - 1);
    pattern[sizeof(pattern) - 1] = '\0';
    assert(comgt_waitfor_add_pattern(&guarded.state, pattern) == 0);
    assert(guarded.state.pattern_lengths[0] == COMGT_WAITFOR_PATTERN_SIZE - 1);

    memset(overlong, 'y', sizeof(overlong) - 1);
    overlong[sizeof(overlong) - 1] = '\0';
    comgt_waitfor_init(&guarded.state, 0);
    errno = 0;
    assert(comgt_waitfor_add_pattern(&guarded.state, overlong) == -1);
    assert(errno == EOVERFLOW && guarded.state.pattern_count == 0);
    errno = 0;
    assert(comgt_waitfor_add_pattern(&guarded.state, "") == -1);
    assert(errno == EINVAL && guarded.state.pattern_count == 0);
}

static void test_waitfor_incremental_and_case_insensitive_match(void)
{
    struct comgt_waitfor_state state;
    const char *stream = "xxCONNECT";
    size_t i;
    int matched = -1;

    comgt_waitfor_init(&state, 0);
    assert(comgt_waitfor_add_pattern(&state, "CONNECT") == 0);
    assert(comgt_waitfor_add_pattern(&state, "NO CARRIER") == 0);
    for (i = 0; stream[i] != '\0'; ++i)
        matched = comgt_waitfor_feed_byte(&state, (unsigned char)stream[i]);
    assert(matched == 0);

    comgt_waitfor_init(&state, 1);
    assert(comgt_waitfor_add_pattern(&state, "OK") == 0);
    assert(comgt_waitfor_feed_byte(&state, 'o') == -1);
    assert(comgt_waitfor_feed_byte(&state, 'K') == 0);
}

static void test_waitfor_sliding_window_and_partial_prefix(void)
{
    struct comgt_waitfor_state state;
    size_t i;
    int matched = -1;

    comgt_waitfor_init(&state, 0);
    assert(comgt_waitfor_add_pattern(&state, "CONNECT") == 0);
    for (i = 0; i < COMGT_WAITFOR_WINDOW_SIZE; ++i)
        assert(comgt_waitfor_feed_byte(&state, 'x') == -1);
    assert(comgt_waitfor_feed_byte(&state, 'C') == -1);
    assert(comgt_waitfor_feed_byte(&state, 'O') == -1);
    assert(comgt_waitfor_feed_byte(&state, 'N') == -1);
    assert(comgt_waitfor_feed_byte(&state, 'N') == -1);
    assert(comgt_waitfor_feed_byte(&state, 'E') == -1);
    assert(comgt_waitfor_feed_byte(&state, 'C') == -1);
    matched = comgt_waitfor_feed_byte(&state, 'T');
    assert(matched == 0);

    errno = 0;
    assert(comgt_waitfor_feed_byte(NULL, 'x') == -2);
    assert(errno == EINVAL);
}


struct guarded_token_buffer {
    unsigned char before;
    char value[5];
    unsigned char after;
};

static void test_token_append_preserves_capacity_and_terminator(void)
{
    struct guarded_token_buffer guarded;
    size_t used = 0;
    const char *word = "ABCDE";
    size_t i;

    guarded.before = 0xa5;
    guarded.after = 0x5a;
    guarded.value[0] = '\0';
    for (i = 0; i < sizeof(guarded.value) - 1; ++i)
        assert(comgt_token_append(guarded.value, sizeof(guarded.value),
                                  &used, (unsigned char)word[i]) == 0);
    assert(used == sizeof(guarded.value) - 1);
    assert(strcmp(guarded.value, "ABCD") == 0);
    errno = 0;
    assert(comgt_token_append(guarded.value, sizeof(guarded.value),
                              &used, (unsigned char)word[4]) == -1);
    assert(errno == EOVERFLOW);
    assert(used == sizeof(guarded.value) - 1);
    assert(strcmp(guarded.value, "ABCD") == 0);
    assert(guarded.before == 0xa5 && guarded.after == 0x5a);
}

static void test_token_append_rejects_invalid_destinations(void)
{
    char token[2] = "";
    size_t used = 0;

    errno = 0;
    assert(comgt_token_append(NULL, sizeof(token), &used, 'x') == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(comgt_token_append(token, 0, &used, 'x') == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(comgt_token_append(token, sizeof(token), NULL, 'x') == -1);
    assert(errno == EINVAL);
    assert(comgt_token_append(token, sizeof(token), &used, 'x') == 0);
    errno = 0;
    assert(comgt_token_append(token, sizeof(token), &used, 'y') == -1);
    assert(errno == EOVERFLOW && strcmp(token, "x") == 0);
}


static void test_command_output_composition_boundaries(void)
{
    struct guarded_buffer guarded;

    guarded.before = 0xa5;
    guarded.after = 0x5a;
    assert(comgt_string_copy(guarded.data, sizeof(guarded.data), "exec ") == 0);
    assert(comgt_string_append(guarded.data, sizeof(guarded.data), "ab") == 0);
    assert(strcmp(guarded.data, "exec ab") == 0);
    errno = 0;
    assert(comgt_string_append(guarded.data, sizeof(guarded.data), "c") == -1);
    assert(errno == EOVERFLOW);
    assert(strcmp(guarded.data, "exec ab") == 0);
    assert(guarded.before == 0xa5 && guarded.after == 0x5a);

    guarded.data[0] = '\0';
    assert(comgt_string_append(guarded.data, sizeof(guarded.data), "1234") == 0);
    assert(comgt_string_appendf(guarded.data, sizeof(guarded.data), "%d", 567) == 0);
    assert(strcmp(guarded.data, "1234567") == 0);
    errno = 0;
    assert(comgt_string_append(guarded.data, sizeof(guarded.data), "8") == -1);
    assert(errno == EOVERFLOW && strcmp(guarded.data, "1234567") == 0);
}


static void test_path_buffer_composition_boundaries(void)
{
    struct guarded_buffer guarded;

    guarded.before = 0xa5;
    guarded.after = 0x5a;
    assert(comgt_string_copy(guarded.data, sizeof(guarded.data), "/etc/") == 0);
    assert(comgt_string_append(guarded.data, sizeof(guarded.data), "ab") == 0);
    assert(strcmp(guarded.data, "/etc/ab") == 0);
    errno = 0;
    assert(comgt_string_append(guarded.data, sizeof(guarded.data), "c") == -1);
    assert(errno == EOVERFLOW);
    assert(strcmp(guarded.data, "/etc/ab") == 0);
    assert(guarded.before == 0xa5 && guarded.after == 0x5a);

    guarded.data[0] = '\0';
    assert(comgt_string_copy(guarded.data, sizeof(guarded.data), "1234567") == 0);
    errno = 0;
    assert(comgt_string_append(guarded.data, sizeof(guarded.data), "8") == -1);
    assert(errno == EOVERFLOW);
    assert(strcmp(guarded.data, "1234567") == 0);
}


struct guarded_com_token {
    unsigned char before;
    char token[20];
    unsigned char after;
};

static void test_com_speed_token_copy_bounds(void)
{
    struct guarded_com_token guarded;
    char maximum[20];
    char overlong[21];

    guarded.before = 0xa5;
    guarded.after = 0x5a;
    memset(maximum, '1', sizeof(maximum) - 1);
    maximum[sizeof(maximum) - 1] = '\0';
    assert(comgt_string_copy(guarded.token, sizeof(guarded.token), maximum) == 0);
    assert(strlen(guarded.token) == sizeof(guarded.token) - 1);

    memset(overlong, '2', sizeof(overlong) - 1);
    overlong[sizeof(overlong) - 1] = '\0';
    errno = 0;
    assert(comgt_string_copy(guarded.token, sizeof(guarded.token), overlong) == -1);
    assert(errno == EOVERFLOW && guarded.token[0] == '\0');
    assert(guarded.before == 0xa5 && guarded.after == 0x5a);
}


static void test_diagnostic_append_treats_percent_as_data(void)
{
    char message[16] = "device:";

    assert(comgt_string_append(message, sizeof(message), "%n%s%%") == 0);
    assert(strcmp(message, "device:%n%s%%") == 0);
}


static void test_long_diagnostic_text_is_bounded(void)
{
    struct guarded_diagnostic_buffer guarded;
    const char long_text[] = "abcdefghijklmnopqrstuvwxyz";
    size_t used;
    size_t available;
    size_t copy_length;

    guarded.before = 0xa5;
    guarded.after = 0x5a;
    assert(comgt_string_copy(guarded.data, sizeof(guarded.data), "@123 ") == 0);
    used = strlen(guarded.data);
    available = sizeof(guarded.data) - used - 1;
    assert(available > 3);
    copy_length = available - 3;
    assert(comgt_string_append_n(guarded.data, sizeof(guarded.data),
                                 long_text, copy_length) == 0);
    assert(comgt_string_append(guarded.data, sizeof(guarded.data), "...") == 0);
    assert(strcmp(guarded.data, "@123 ab...") == 0);
    errno = 0;
    assert(comgt_string_append_char(guarded.data, sizeof(guarded.data), '!') == -1);
    assert(errno == EOVERFLOW);
    assert(guarded.before == 0xa5 && guarded.after == 0x5a);
}

int main(void)
{
    test_modem_buffer_boundaries();
    test_string_append_overflow_is_atomic();
    test_string_copy_append_and_overlap();
    test_formatted_append();
    test_string_policy_rejects_invalid_inputs();
    test_comgt_select_read_byte_policy();
    test_comgt_select_read_byte_rejects_bad_descriptors();
    test_comgt_write_byte_retries_interruption();
    test_comgt_write_byte_reports_real_errors();
    test_waitfor_pattern_boundaries();
    test_waitfor_incremental_and_case_insensitive_match();
    test_waitfor_sliding_window_and_partial_prefix();
    test_token_append_preserves_capacity_and_terminator();
    test_token_append_rejects_invalid_destinations();
    test_command_output_composition_boundaries();
    test_path_buffer_composition_boundaries();
    test_com_speed_token_copy_bounds();
    test_diagnostic_append_treats_percent_as_data();
    test_long_diagnostic_text_is_bounded();
    puts("comgt bounded modem GET buffer regression: PASS");
    puts("comgt bounded string composition policy regression: PASS");
    puts("comgt nonblocking serial select/read regression: PASS");
    puts("comgt WAITFOR pattern bounds and matcher regression: PASS");
    puts("comgt bounded token parser regression: PASS");
    puts("comgt command/output composition bounds regression: PASS");
    puts("comgt command-line path bounds regression: PASS");
    puts("comgt script COM path bound regression: PASS");
    puts("comgt COM speed token copy regression: PASS");
    puts("comgt untrusted diagnostic composition regression: PASS");
    puts("comgt long diagnostic truncation regression: PASS");
    return 0;
}
