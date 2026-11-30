#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sys/types.h>

#include "lpd_socket_send_policy.h"

struct fake_send_step {
    ssize_t result;
    int error_number;
};

struct fake_send_state {
    struct fake_send_step steps[16];
    unsigned int length;
    unsigned int calls;
    char output[32];
    size_t output_length;
};

static ssize_t
real_socket_send(int fd, const void *buffer, size_t length, void *opaque)
{
    (void)opaque;
    return lpd_socket_send_no_sigpipe(fd, buffer, length);
}

static void
test_disconnected_peer_returns_epipe_without_sigpipe(void)
{
    int sockets[2];
    const char payload[] = "peer disconnected";
    sigset_t pipe_set, previous_set, pending_set;
    struct sigaction default_action, previous_action;

    assert(sigemptyset(&pipe_set) == 0);
    assert(sigaddset(&pipe_set, SIGPIPE) == 0);
    assert(sigprocmask(SIG_BLOCK, &pipe_set, &previous_set) == 0);

    memset(&default_action, 0, sizeof(default_action));
    default_action.sa_handler = SIG_DFL;
    assert(sigemptyset(&default_action.sa_mask) == 0);
    assert(sigaction(SIGPIPE, &default_action, &previous_action) == 0);
    assert(sigpending(&pending_set) == 0);
    assert(sigismember(&pending_set, SIGPIPE) == 0);

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    assert(close(sockets[1]) == 0);
    errno = 0;
    assert(lpd_send_all_with_retry(sockets[0], payload, sizeof(payload) - 1,
                                   real_socket_send, NULL) == -1);
    assert(errno == EPIPE);
    assert(sigpending(&pending_set) == 0);
    assert(sigismember(&pending_set, SIGPIPE) == 0);
    assert(close(sockets[0]) == 0);

    assert(sigaction(SIGPIPE, &previous_action, NULL) == 0);
    assert(sigprocmask(SIG_SETMASK, &previous_set, NULL) == 0);
}

static ssize_t
fake_send(int fd, const void *buffer, size_t length, void *opaque)
{
    struct fake_send_state *state = (struct fake_send_state *)opaque;
    unsigned int index = state->calls++;
    ssize_t result;

    assert(fd == 17);
    assert(index < state->length);
    result = state->steps[index].result;
    if (result < 0) {
        errno = state->steps[index].error_number;
        return result;
    }
    if ((size_t)result <= length && result > 0) {
        assert(state->output_length + (size_t)result <= sizeof(state->output));
        memcpy(state->output + state->output_length, buffer, (size_t)result);
        state->output_length += (size_t)result;
    }
    return result;
}

static void
test_partial_sends_and_eintr_deliver_complete_payload(void)
{
    struct fake_send_state state;
    const char payload[] = "abcdef";

    memset(&state, 0, sizeof(state));
    state.length = 3;
    state.steps[0].result = 2;
    state.steps[1].result = -1;
    state.steps[1].error_number = EINTR;
    state.steps[2].result = 4;

    assert(lpd_send_all_with_retry(17, payload, sizeof(payload) - 1,
                                   fake_send, &state) == 0);
    assert(state.calls == 3);
    assert(state.output_length == sizeof(payload) - 1);
    assert(memcmp(state.output, payload, sizeof(payload) - 1) == 0);
}

static void
test_retry_budget_resets_after_progress(void)
{
    struct fake_send_state state;
    const char payload[] = "abcdef";
    unsigned int i;

    memset(&state, 0, sizeof(state));
    state.length = PROCESS_IO_MAX_INTERRUPTS + 2U;
    state.steps[0].result = 1;
    for (i = 1; i <= PROCESS_IO_MAX_INTERRUPTS; ++i) {
        state.steps[i].result = -1;
        state.steps[i].error_number = EINTR;
    }
    state.steps[i].result = 5;

    assert(lpd_send_all_with_retry(17, payload, sizeof(payload) - 1,
                                   fake_send, &state) == 0);
    assert(state.calls == PROCESS_IO_MAX_INTERRUPTS + 2U);
    assert(state.output_length == sizeof(payload) - 1);
    assert(memcmp(state.output, payload, sizeof(payload) - 1) == 0);
}

static void
test_eintr_exhaustion_is_bounded(void)
{
    struct fake_send_state state;
    const char payload[] = "x";
    unsigned int i;

    memset(&state, 0, sizeof(state));
    state.length = PROCESS_IO_MAX_INTERRUPTS + 1U;
    for (i = 0; i < state.length; ++i) {
        state.steps[i].result = -1;
        state.steps[i].error_number = EINTR;
    }

    errno = 0;
    assert(lpd_send_all_with_retry(17, payload, 1, fake_send, &state) == -1);
    assert(errno == EINTR);
    assert(state.calls == PROCESS_IO_MAX_INTERRUPTS + 1U);
    assert(state.output_length == 0);
}

static void
test_non_eintr_and_zero_progress_fail_without_retry(void)
{
    struct fake_send_state state;
    const char payload[] = "x";

    memset(&state, 0, sizeof(state));
    state.length = 1;
    state.steps[0].result = -1;
    state.steps[0].error_number = EPIPE;
    errno = 0;
    assert(lpd_send_all_with_retry(17, payload, 1, fake_send, &state) == -1);
    assert(errno == EPIPE);
    assert(state.calls == 1);

    memset(&state, 0, sizeof(state));
    state.length = 1;
    state.steps[0].result = 0;
    errno = 0;
    assert(lpd_send_all_with_retry(17, payload, 1, fake_send, &state) == -1);
    assert(errno == EIO);
    assert(state.calls == 1);
}

static void
test_zero_byte_ack_is_sent_as_one_binary_byte(void)
{
    struct fake_send_state state;
    const unsigned char success_ack = 0;

    memset(&state, 0, sizeof(state));
    state.length = 1;
    state.steps[0].result = 1;

    assert(lpd_send_all_with_retry(17, &success_ack, sizeof(success_ack),
                                   fake_send, &state) == 0);
    assert(state.calls == 1);
    assert(state.output_length == 1);
    assert((unsigned char)state.output[0] == 0U);
}

static void
test_invalid_arguments_and_empty_payload(void)
{
    struct fake_send_state state;
    const char payload[] = "x";

    memset(&state, 0, sizeof(state));
    state.length = 1;
    errno = 0;
    assert(lpd_send_all_with_retry(-1, payload, 1, fake_send, &state) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(lpd_send_all_with_retry(17, payload, 1, NULL, &state) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(lpd_send_all_with_retry(17, NULL, 1, fake_send, &state) == -1);
    assert(errno == EINVAL);

    state.calls = 0;
    assert(lpd_send_all_with_retry(17, NULL, 0, fake_send, &state) == 0);
    assert(state.calls == 0);
}

int
main(void)
{
    test_partial_sends_and_eintr_deliver_complete_payload();
    test_retry_budget_resets_after_progress();
    test_eintr_exhaustion_is_bounded();
    test_non_eintr_and_zero_progress_fail_without_retry();
    test_zero_byte_ack_is_sent_as_one_binary_byte();
    test_invalid_arguments_and_empty_payload();
    test_disconnected_peer_returns_epipe_without_sigpipe();
    puts("LPRng TCP response short-write/EINTR policy: PASS");
    return 0;
}
