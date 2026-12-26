#include <assert.h>
#include <errno.h>
#include <sys/types.h>

#include "lpd_fork_failure_policy.h"

struct fake_printer_state {
    int printer_busy;
    pid_t printer_pid;
    int nvram_busy;
    int client_open;
    int rollback_count;
};

static void
fake_rollback(void *context)
{
    struct fake_printer_state *state =
        (struct fake_printer_state *)context;

    state->printer_busy = 0;
    state->printer_pid = 0;
    state->nvram_busy = 0;
    state->client_open = 0;
    state->rollback_count++;
    errno = EBADF;
}

static void
reset_state(struct fake_printer_state *state)
{
    state->printer_busy = 1;
    state->printer_pid = 1234;
    state->nvram_busy = 1;
    state->client_open = 1;
    state->rollback_count = 0;
}

int
main(void)
{
    struct fake_printer_state state;

    reset_state(&state);
    errno = EDOM;
    assert(lpd_handle_fork_result((pid_t)42, fake_rollback, &state) == 0);
    assert(errno == EDOM);
    assert(state.printer_busy == 1);
    assert(state.printer_pid == 1234);
    assert(state.nvram_busy == 1);
    assert(state.client_open == 1);
    assert(state.rollback_count == 0);

    reset_state(&state);
    errno = EDOM;
    assert(lpd_handle_fork_result((pid_t)0, fake_rollback, &state) == 0);
    assert(errno == EDOM);
    assert(state.rollback_count == 0);

    reset_state(&state);
    errno = EAGAIN;
    assert(lpd_handle_fork_result((pid_t)-1, fake_rollback, &state) == -1);
    assert(errno == EAGAIN);
    assert(state.printer_busy == 0);
    assert(state.printer_pid == 0);
    assert(state.nvram_busy == 0);
    assert(state.client_open == 0);
    assert(state.rollback_count == 1);

    reset_state(&state);
    errno = 0;
    assert(lpd_handle_fork_result((pid_t)-1, fake_rollback, &state) == -1);
    assert(errno == EAGAIN);
    assert(state.printer_busy == 0);
    assert(state.printer_pid == 0);
    assert(state.nvram_busy == 0);
    assert(state.client_open == 0);
    assert(state.rollback_count == 1);

    errno = EIO;
    assert(lpd_handle_fork_result((pid_t)-1, 0, 0) == -1);
    assert(errno == EINVAL);

    return 0;
}
