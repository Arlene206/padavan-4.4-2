#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "usb_printer_exec_pipe_policy.h"

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %s:%d: %s (errno=%d)\\n", \
                __FILE__, __LINE__, #condition, errno); \
        return 1; \
    } \
} while (0)

struct fake_read_state {
    int actions[16];
    int errors[16];
    size_t action_count;
    size_t calls;
    const unsigned char *source;
    size_t source_length;
    size_t source_offset;
};

static ssize_t
fake_read(void *context, int fd, void *buffer, size_t count)
{
    struct fake_read_state *state = (struct fake_read_state *)context;
    int action;
    (void)fd;

    if (!state || state->calls >= state->action_count) {
        errno = EIO;
        return -1;
    }
    action = state->actions[state->calls];
    if (action < 0) {
        errno = state->errors[state->calls];
        state->calls++;
        return -1;
    }
    state->calls++;
    if ((size_t)action > count ||
        (size_t)action > state->source_length - state->source_offset) {
        errno = EIO;
        return -1;
    }
    if (action > 0) {
        memcpy(buffer, state->source + state->source_offset,
               (size_t)action);
        state->source_offset += (size_t)action;
    }
    return (ssize_t)action;
}

struct fake_write_state {
    int actions[16];
    int errors[16];
    size_t action_count;
    size_t calls;
    unsigned char output[32];
    size_t output_length;
};

static ssize_t
fake_write(void *context, int fd, const void *buffer, size_t count)
{
    struct fake_write_state *state = (struct fake_write_state *)context;
    int action;
    (void)fd;

    if (!state || state->calls >= state->action_count) {
        errno = EIO;
        return -1;
    }
    action = state->actions[state->calls];
    if (action < 0) {
        errno = state->errors[state->calls];
        state->calls++;
        return -1;
    }
    state->calls++;
    if ((size_t)action > count ||
        (size_t)action > sizeof(state->output) - state->output_length) {
        errno = EIO;
        return -1;
    }
    if (action > 0) {
        memcpy(state->output + state->output_length, buffer,
               (size_t)action);
        state->output_length += (size_t)action;
    }
    return (ssize_t)action;
}

static int
test_read_handles_partial_frames_and_eintr(void)
{
    static const unsigned char source[] = { 'E', 'R', 'R', '!' };
    struct fake_read_state fake;
    unsigned char frame[sizeof(source)] = { 0 };
    size_t transferred = 99;

    memset(&fake, 0, sizeof(fake));
    fake.actions[0] = 2;
    fake.actions[1] = -1;
    fake.errors[1] = EINTR;
    fake.actions[2] = 2;
    fake.action_count = 3;
    fake.source = source;
    fake.source_length = sizeof(source);

    CHECK(usb_printer_exec_pipe_read_status(7, frame, sizeof(frame),
                                            &transferred, fake_read,
                                            &fake) == 0);
    CHECK(transferred == sizeof(source));
    CHECK(fake.calls == 3);
    CHECK(memcmp(frame, source, sizeof(source)) == 0);
    return 0;
}

static int
test_read_eof_reports_short_frame(void)
{
    static const unsigned char source[] = { 'E', 'R' };
    struct fake_read_state fake;
    unsigned char frame[4] = { 0 };
    size_t transferred = 99;

    memset(&fake, 0, sizeof(fake));
    fake.actions[0] = 2;
    fake.actions[1] = 0;
    fake.action_count = 2;
    fake.source = source;
    fake.source_length = sizeof(source);

    CHECK(usb_printer_exec_pipe_read_status(7, frame, sizeof(frame),
                                            &transferred, fake_read,
                                            &fake) == 0);
    CHECK(transferred == 2);
    CHECK(memcmp(frame, source, sizeof(source)) == 0);
    return 0;
}

static int
test_read_persistent_eintr_is_bounded(void)
{
    struct fake_read_state fake;
    unsigned char frame[4] = { 0 };
    size_t transferred = 99;
    size_t i;

    memset(&fake, 0, sizeof(fake));
    for (i = 0; i <= USB_PRINTER_EXEC_PIPE_MAX_EINTR_RETRIES; i++) {
        fake.actions[i] = -1;
        fake.errors[i] = EINTR;
    }
    fake.action_count = USB_PRINTER_EXEC_PIPE_MAX_EINTR_RETRIES + 1U;

    errno = 0;
    CHECK(usb_printer_exec_pipe_read_status(7, frame, sizeof(frame),
                                            &transferred, fake_read,
                                            &fake) == EINTR);
    CHECK(errno == EINTR);
    CHECK(transferred == 0);
    CHECK(fake.calls == USB_PRINTER_EXEC_PIPE_MAX_EINTR_RETRIES + 1U);
    return 0;
}

static int
test_read_preserves_non_eintr_error_after_partial_data(void)
{
    static const unsigned char source[] = { 'E', 'R' };
    struct fake_read_state fake;
    unsigned char frame[4] = { 0 };
    size_t transferred = 99;

    memset(&fake, 0, sizeof(fake));
    fake.actions[0] = 2;
    fake.actions[1] = -1;
    fake.errors[1] = EIO;
    fake.action_count = 2;
    fake.source = source;
    fake.source_length = sizeof(source);

    CHECK(usb_printer_exec_pipe_read_status(7, frame, sizeof(frame),
                                            &transferred, fake_read,
                                            &fake) == EIO);
    CHECK(errno == EIO);
    CHECK(transferred == 2);
    CHECK(memcmp(frame, source, sizeof(source)) == 0);
    return 0;
}

static int
test_write_completes_partial_frame_across_eintr(void)
{
    static const unsigned char frame[] = { 1, 2, 3, 4 };
    struct fake_write_state fake;
    size_t transferred = 99;

    memset(&fake, 0, sizeof(fake));
    fake.actions[0] = 1;
    fake.actions[1] = -1;
    fake.errors[1] = EINTR;
    fake.actions[2] = 3;
    fake.action_count = 3;

    CHECK(usb_printer_exec_pipe_write_status(7, frame, sizeof(frame),
                                             &transferred, fake_write,
                                             &fake) == 0);
    CHECK(transferred == sizeof(frame));
    CHECK(fake.calls == 3);
    CHECK(fake.output_length == sizeof(frame));
    CHECK(memcmp(fake.output, frame, sizeof(frame)) == 0);
    return 0;
}

static int
test_write_persistent_eintr_is_bounded(void)
{
    static const unsigned char frame[] = { 1, 2, 3, 4 };
    struct fake_write_state fake;
    size_t transferred = 99;
    size_t i;

    memset(&fake, 0, sizeof(fake));
    for (i = 0; i <= USB_PRINTER_EXEC_PIPE_MAX_EINTR_RETRIES; i++) {
        fake.actions[i] = -1;
        fake.errors[i] = EINTR;
    }
    fake.action_count = USB_PRINTER_EXEC_PIPE_MAX_EINTR_RETRIES + 1U;

    errno = 0;
    CHECK(usb_printer_exec_pipe_write_status(7, frame, sizeof(frame),
                                             &transferred, fake_write,
                                             &fake) == EINTR);
    CHECK(errno == EINTR);
    CHECK(transferred == 0);
    CHECK(fake.calls == USB_PRINTER_EXEC_PIPE_MAX_EINTR_RETRIES + 1U);
    return 0;
}

static int
test_write_zero_progress_and_errors_fail_closed(void)
{
    static const unsigned char frame[] = { 1, 2, 3, 4 };
    struct fake_write_state fake;
    size_t transferred = 99;

    memset(&fake, 0, sizeof(fake));
    fake.actions[0] = 0;
    fake.action_count = 1;
    CHECK(usb_printer_exec_pipe_write_status(7, frame, sizeof(frame),
                                             &transferred, fake_write,
                                             &fake) == EIO);
    CHECK(errno == EIO && transferred == 0);

    memset(&fake, 0, sizeof(fake));
    fake.actions[0] = -1;
    fake.errors[0] = EPIPE;
    fake.action_count = 1;
    CHECK(usb_printer_exec_pipe_write_status(7, frame, sizeof(frame),
                                             &transferred, fake_write,
                                             &fake) == EPIPE);
    CHECK(errno == EPIPE && transferred == 0);
    return 0;
}

static int
test_invalid_arguments_fail_closed(void)
{
    unsigned char frame[4] = { 0 };
    size_t transferred = 99;

    CHECK(usb_printer_exec_pipe_read_status(7, frame, sizeof(frame),
                                            NULL, fake_read, NULL) == EINVAL);
    CHECK(usb_printer_exec_pipe_read_status(7, frame, sizeof(frame),
                                            &transferred, NULL, NULL) == EINVAL);
    CHECK(usb_printer_exec_pipe_write_status(7, frame, sizeof(frame),
                                             NULL, fake_write, NULL) == EINVAL);
    CHECK(usb_printer_exec_pipe_write_status(7, frame, sizeof(frame),
                                             &transferred, NULL, NULL) == EINVAL);
    return 0;
}

int
main(void)
{
    CHECK(test_read_handles_partial_frames_and_eintr() == 0);
    CHECK(test_read_eof_reports_short_frame() == 0);
    CHECK(test_read_persistent_eintr_is_bounded() == 0);
    CHECK(test_read_preserves_non_eintr_error_after_partial_data() == 0);
    CHECK(test_write_completes_partial_frame_across_eintr() == 0);
    CHECK(test_write_persistent_eintr_is_bounded() == 0);
    CHECK(test_write_zero_progress_and_errors_fail_closed() == 0);
    CHECK(test_invalid_arguments_fail_closed() == 0);
    puts("USB printer exec-pipe bounded I/O policy: PASS");
    return 0;
}
