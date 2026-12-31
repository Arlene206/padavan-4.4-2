#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>

#include "../rp_l2tp_signal_pipe_policy.h"

static unsigned int write_calls;
static int observed_fd;
static unsigned char observed_signal;
static size_t observed_length;
static ssize_t scripted_write_result;
static int scripted_write_errno;

static ssize_t
failing_write(int fd, const void *buffer, size_t length)
{
    write_calls++;
    observed_fd = fd;
    observed_length = length;
    if (buffer != NULL && length > 0)
        observed_signal = *(const unsigned char *)buffer;
    errno = scripted_write_errno;
    return scripted_write_result;
}

static void
test_failed_signal_pipe_write_preserves_errno(void)
{
    volatile sig_atomic_t pipe_full = 0;

    write_calls = 0;
    scripted_write_result = -1;
    scripted_write_errno = EAGAIN;
    errno = ERANGE;
    rp_l2tp_signal_pipe_wakeup(17, &pipe_full, SIGTERM, failing_write);

    assert(errno == ERANGE);
    assert(pipe_full == 1);
    assert(write_calls == 1);
    assert(observed_fd == 17);
    assert(observed_length == 1);
    assert(observed_signal == (unsigned char)SIGTERM);
}

static void
test_interrupted_write_keeps_pipe_flag_clear_for_retry(void)
{
    volatile sig_atomic_t pipe_full = 0;

    write_calls = 0;
    scripted_write_result = -1;
    scripted_write_errno = EINTR;
    errno = EDOM;
    rp_l2tp_signal_pipe_wakeup(17, &pipe_full, SIGCHLD, failing_write);

    assert(errno == EDOM);
    assert(pipe_full == 0);
    assert(write_calls == 1);
}

static void
test_successful_write_marks_pipe_readable(void)
{
    volatile sig_atomic_t pipe_full = 0;

    write_calls = 0;
    scripted_write_result = 1;
    scripted_write_errno = 0;
    errno = EBUSY;
    rp_l2tp_signal_pipe_wakeup(17, &pipe_full, SIGUSR1, failing_write);

    assert(errno == EBUSY);
    assert(pipe_full == 1);
    assert(write_calls == 1);
}

static void
test_full_pipe_does_not_write_or_change_errno(void)
{
    volatile sig_atomic_t pipe_full = 1;

    write_calls = 0;
    errno = EDOM;
    rp_l2tp_signal_pipe_wakeup(17, &pipe_full, SIGCHLD, failing_write);

    assert(errno == EDOM);
    assert(pipe_full == 1);
    assert(write_calls == 0);
}

int
main(void)
{
    test_failed_signal_pipe_write_preserves_errno();
    test_interrupted_write_keeps_pipe_flag_clear_for_retry();
    test_successful_write_marks_pipe_readable();
    test_full_pipe_does_not_write_or_change_errno();
    puts("rp-l2tp signal-pipe errno preservation policy: PASS");
    return 0;
}
