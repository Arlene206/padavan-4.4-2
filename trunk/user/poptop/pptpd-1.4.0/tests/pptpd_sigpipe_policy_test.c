#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stddef.h>
#include <string.h>

#include "../pptpd_sigpipe_policy.h"

struct reader_state {
    int expected_fd;
    ssize_t result;
    int result_errno;
    int calls;
    int interrupt_first;
    int value;
};
static struct reader_state reader_state;

static ssize_t scripted_read(int fd, void *buffer, size_t length)
{
    size_t copy_length;

    reader_state.calls++;
    assert(fd == reader_state.expected_fd);
    assert(length == sizeof(reader_state.value));
    if (reader_state.interrupt_first && reader_state.calls == 1) {
        errno = EINTR;
        return -1;
    }
    if (reader_state.result > 0) {
        copy_length = (size_t)reader_state.result;
        if (copy_length > length)
            copy_length = length;
        memcpy(buffer, &reader_state.value, copy_length);
    }
    errno = reader_state.result_errno;
    return reader_state.result;
}

static void reset_reader(int fd, ssize_t result, int error, int value)
{
    memset(&reader_state, 0, sizeof(reader_state));
    reader_state.expected_fd = fd;
    reader_state.result = result;
    reader_state.result_errno = error;
    reader_state.value = value;
}

static void test_pipe_read_returns_exact_signal(void)
{
    int signum = -1;
    reset_reader(9, (ssize_t)sizeof(signum), 0, SIGTERM);
    assert(pptpd_sigpipe_read_event(9, &signum, scripted_read) == 0);
    assert(signum == SIGTERM && reader_state.calls == 1);
}

static void test_pipe_read_retries_eintr(void)
{
    int signum = -1;
    reset_reader(9, (ssize_t)sizeof(signum), 0, SIGCHLD);
    reader_state.interrupt_first = 1;
    assert(pptpd_sigpipe_read_event(9, &signum, scripted_read) == 0);
    assert(signum == SIGCHLD && reader_state.calls == 2);
}

static void test_pipe_read_propagates_errno(void)
{
    int signum = -1;
    reset_reader(9, -1, EAGAIN, 0);
    errno = EDOM;
    assert(pptpd_sigpipe_read_event(9, &signum, scripted_read) == -1);
    assert(errno == EAGAIN && reader_state.calls == 1);
}

static void test_pipe_read_rejects_eof_and_short_records(void)
{
    int signum = -1;
    reset_reader(9, 0, 0, 0);
    assert(pptpd_sigpipe_read_event(9, &signum, scripted_read) == -1);
    assert(errno == EPIPE);
    reset_reader(9, (ssize_t)sizeof(signum) - 1, 0, SIGTERM);
    assert(pptpd_sigpipe_read_event(9, &signum, scripted_read) == -1);
    assert(errno == EIO);
}

static void test_pipe_read_rejects_invalid_arguments(void)
{
    int signum = 0;
    reset_reader(9, (ssize_t)sizeof(signum), 0, SIGTERM);
    errno = EDOM;
    assert(pptpd_sigpipe_read_event(-1, &signum, scripted_read) == -1);
    assert(errno == EINVAL && reader_state.calls == 0);
    assert(pptpd_sigpipe_read_event(9, NULL, scripted_read) == -1);
    assert(errno == EINVAL && reader_state.calls == 0);
    assert(pptpd_sigpipe_read_event(9, &signum, NULL) == -1);
    assert(errno == EINVAL && reader_state.calls == 0);
}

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

struct fcntl_state {
    int fd;
    int descriptor_flags;
    int status_flags;
    int fail_command;
    int fail_errno;
    int calls;
    int commands[4];
    int arguments[4];
};

static struct fcntl_state fcntl_state;

struct sigaction_state {
    int expected_signum;
    void (*expected_handler)(int);
    int result;
    int result_errno;
    int calls;
    int saw_empty_mask;
    int saw_null_old_action;
};
static struct sigaction_state sigaction_state;
static void scripted_handler(int signum) { (void)signum; }
static int scripted_sigaction(int signum, const struct sigaction *action,
                              struct sigaction *old_action)
{
    sigaction_state.calls++;
    assert(signum == sigaction_state.expected_signum);
    assert(action != NULL);
    assert(action->sa_handler == sigaction_state.expected_handler);
    sigaction_state.saw_empty_mask =
        sigismember(&action->sa_mask, SIGCHLD) == 0 &&
        sigismember(&action->sa_mask, SIGTERM) == 0;
    sigaction_state.saw_null_old_action = old_action == NULL;
    if (sigaction_state.result < 0)
        errno = sigaction_state.result_errno;
    return sigaction_state.result;
}
static void reset_sigaction_state(int signum, int result, int error)
{
    memset(&sigaction_state, 0, sizeof(sigaction_state));
    sigaction_state.expected_signum = signum;
    sigaction_state.expected_handler = scripted_handler;
    sigaction_state.result = result;
    sigaction_state.result_errno = error;
}
static void test_signal_handler_assignment_succeeds(void)
{
    reset_sigaction_state(SIGTERM, 0, 0);
    assert(pptpd_sigpipe_assign_handler(SIGTERM, scripted_handler,
                                         scripted_sigaction) == 0);
    assert(sigaction_state.calls == 1);
    assert(sigaction_state.saw_empty_mask && sigaction_state.saw_null_old_action);
}
static void test_signal_handler_assignment_propagates_failure(void)
{
    reset_sigaction_state(SIGCHLD, -1, EINVAL);
    errno = EDOM;
    assert(pptpd_sigpipe_assign_handler(SIGCHLD, scripted_handler,
                                         scripted_sigaction) == -1);
    assert(errno == EINVAL && sigaction_state.calls == 1);
}
static void test_signal_handler_assignment_rejects_invalid_input(void)
{
    reset_sigaction_state(SIGTERM, 0, 0);
    errno = EDOM;
    assert(pptpd_sigpipe_assign_handler(0, scripted_handler,
                                         scripted_sigaction) == -1);
    assert(errno == EINVAL && sigaction_state.calls == 0);
    assert(pptpd_sigpipe_assign_handler(SIGTERM, NULL,
                                         scripted_sigaction) == -1);
    assert(errno == EINVAL && sigaction_state.calls == 0);
}

static int scripted_fcntl(int fd, int command, int argument)
{
    int call = fcntl_state.calls++;

    assert(fd == fcntl_state.fd);
    assert(call < 4);
    fcntl_state.commands[call] = command;
    fcntl_state.arguments[call] = argument;

    if (command == fcntl_state.fail_command) {
        errno = fcntl_state.fail_errno;
        return -1;
    }
    if (command == F_GETFD)
        return fcntl_state.descriptor_flags;
    if (command == F_SETFD) {
        fcntl_state.descriptor_flags = argument;
        return 0;
    }
    if (command == F_GETFL)
        return fcntl_state.status_flags;
    if (command == F_SETFL) {
        fcntl_state.status_flags = argument;
        return 0;
    }

    errno = EINVAL;
    return -1;
}

static void reset_fcntl_state(int fd)
{
    memset(&fcntl_state, 0, sizeof(fcntl_state));
    fcntl_state.fd = fd;
    fcntl_state.descriptor_flags = 0x20;
    fcntl_state.status_flags = 0x40;
    fcntl_state.fail_command = -1;
    fcntl_state.fail_errno = EIO;
}

static void test_pipe_descriptor_flags_are_preserved(void)
{
    reset_fcntl_state(11);
    assert(pptpd_sigpipe_configure_descriptor(11, 0,
                                                scripted_fcntl) == 0);
    assert(fcntl_state.calls == 2);
    assert(fcntl_state.commands[0] == F_GETFD);
    assert(fcntl_state.commands[1] == F_SETFD);
    assert((fcntl_state.descriptor_flags & FD_CLOEXEC) != 0);
    assert((fcntl_state.descriptor_flags & 0x20) != 0);
    assert(fcntl_state.status_flags == 0x40);

    reset_fcntl_state(12);
    assert(pptpd_sigpipe_configure_descriptor(12, O_NONBLOCK,
                                                scripted_fcntl) == 0);
    assert(fcntl_state.calls == 4);
    assert((fcntl_state.descriptor_flags & FD_CLOEXEC) != 0);
    assert((fcntl_state.descriptor_flags & 0x20) != 0);
    assert((fcntl_state.status_flags & O_NONBLOCK) != 0);
    assert((fcntl_state.status_flags & 0x40) != 0);
}

static void test_pipe_descriptor_configuration_stops_on_fcntl_failure(void)
{
    const int commands[] = { F_GETFD, F_SETFD, F_GETFL, F_SETFL };
    unsigned int i;

    for (i = 0; i < sizeof(commands) / sizeof(commands[0]); ++i) {
        reset_fcntl_state(15);
        fcntl_state.fail_command = commands[i];
        errno = ENOENT;
        assert(pptpd_sigpipe_configure_descriptor(15, O_NONBLOCK,
                                                   scripted_fcntl) == -1);
        assert(errno == EIO);
        assert(fcntl_state.calls == (int)i + 1);
    }
}

static void test_invalid_pipe_descriptor_is_rejected(void)
{
    reset_fcntl_state(19);
    errno = EDOM;
    assert(pptpd_sigpipe_configure_descriptor(-1, O_NONBLOCK,
                                               scripted_fcntl) == -1);
    assert(errno == EINVAL);
    assert(fcntl_state.calls == 0);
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

static void test_termination_and_child_events_are_prioritized(void)
{
    assert(pptpd_sigpipe_prefer_events(SIGCHLD, 1, 1,
                                       SIGCHLD, SIGTERM) == SIGTERM);
    assert(pptpd_sigpipe_prefer_events(SIGHUP, 1, 0,
                                       SIGCHLD, SIGTERM) == SIGCHLD);
    assert(pptpd_sigpipe_prefer_events(SIGHUP, 0, 0,
                                       SIGCHLD, SIGTERM) == SIGHUP);
    assert(pptpd_sigpipe_prefer_events(SIGTERM, 0, 0,
                                       SIGCHLD, SIGTERM) == SIGTERM);
}

int main(void)
{
    test_pipe_read_returns_exact_signal();
    test_pipe_read_retries_eintr();
    test_pipe_read_propagates_errno();
    test_pipe_read_rejects_eof_and_short_records();
    test_pipe_read_rejects_invalid_arguments();
    test_signal_handler_assignment_succeeds();
    test_signal_handler_assignment_propagates_failure();
    test_signal_handler_assignment_rejects_invalid_input();
    test_pipe_descriptor_flags_are_preserved();
    test_pipe_descriptor_configuration_stops_on_fcntl_failure();
    test_invalid_pipe_descriptor_is_rejected();
    test_success_preserves_errno();
    test_full_pipe_is_reported_without_errno_leak();
    test_short_write_fails_closed();
    test_eintr_retries();
    test_invalid_input_does_not_call_writer();
    test_termination_and_child_events_are_prioritized();
    return 0;
}
