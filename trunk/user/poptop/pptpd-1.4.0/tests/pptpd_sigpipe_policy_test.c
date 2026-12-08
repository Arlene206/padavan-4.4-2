#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <string.h>

#include "../pptpd_sigpipe_policy.h"

struct writer_state {
    int expected_fd;
    int expected_signum;
    int calls;
    ssize_t result;
    int result_errno;
    int interrupt_first;
    int observed_signum;
    size_t observed_length;
};

static struct writer_state state;

static ssize_t scripted_write(int fd, const void *buffer, size_t length)
{
    int value;

    state.calls++;
    assert(fd == state.expected_fd);
    state.observed_length = length;
    assert(length == sizeof(value));
    memcpy(&value, buffer, sizeof(value));
    state.observed_signum = value;
    assert(value == state.expected_signum);

    if (state.interrupt_first && state.calls == 1) {
        errno = EINTR;
        return -1;
    }
    errno = state.result_errno;
    return state.result;
}

static void reset_writer(int fd, int signum, ssize_t result, int result_errno)
{
    memset(&state, 0, sizeof(state));
    state.expected_fd = fd;
    state.expected_signum = signum;
    state.result = result;
    state.result_errno = result_errno;
}

static void test_success_preserves_errno(void)
{
    reset_writer(9, SIGCHLD, (ssize_t)sizeof(int), EACCES);
    errno = EDOM;
    assert(pptpd_sigpipe_write_event(9, SIGCHLD, scripted_write) == 0);
    assert(errno == EDOM);
    assert(state.calls == 1);
    assert(state.observed_length == sizeof(int));
    assert(state.observed_signum == SIGCHLD);
}

static void test_full_pipe_is_reported_without_errno_leak(void)
{
    reset_writer(4, SIGTERM, -1, EAGAIN);
    errno = ENOENT;
    assert(pptpd_sigpipe_write_event(4, SIGTERM, scripted_write) == EAGAIN);
    assert(errno == ENOENT);
    assert(state.calls == 1);
}

static void test_short_write_fails_closed(void)
{
    reset_writer(5, SIGCHLD, (ssize_t)sizeof(int) - 1, 0);
    errno = EBUSY;
    assert(pptpd_sigpipe_write_event(5, SIGCHLD, scripted_write) == EIO);
    assert(errno == EBUSY);
}

static void test_eintr_retries(void)
{
    reset_writer(6, SIGCHLD, (ssize_t)sizeof(int), 0);
    state.interrupt_first = 1;
    errno = ECHILD;
    assert(pptpd_sigpipe_write_event(6, SIGCHLD, scripted_write) == 0);
    assert(errno == ECHILD);
    assert(state.calls == 2);
}

static void test_invalid_input_does_not_call_writer(void)
{
    reset_writer(7, SIGCHLD, (ssize_t)sizeof(int), 0);
    errno = EDOM;
    assert(pptpd_sigpipe_write_event(-1, SIGCHLD, scripted_write) == EINVAL);
    assert(errno == EDOM);
    assert(state.calls == 0);
}

static void test_termination_pending_wins_over_queued_child_event(void)
{
    assert(pptpd_sigpipe_prefer_termination(SIGCHLD, 1, SIGTERM) == SIGTERM);
    assert(pptpd_sigpipe_prefer_termination(SIGCHLD, 0, SIGTERM) == SIGCHLD);
    assert(pptpd_sigpipe_prefer_termination(SIGTERM, 0, SIGTERM) == SIGTERM);
}

int main(void)
{
    test_success_preserves_errno();
    test_full_pipe_is_reported_without_errno_leak();
    test_short_write_fails_closed();
    test_eintr_retries();
    test_invalid_input_does_not_call_writer();
    test_termination_pending_wins_over_queued_child_event();
    return 0;
}
