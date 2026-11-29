#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "lpd_printer_io_policy.h"

struct status_state {
    int result;
    int error_number;
    int reported_status;
    int calls;
};

static int
fake_status(int fd, int *status, void *context)
{
    struct status_state *state = (struct status_state *)context;
    assert(fd == 9);
    state->calls++;
    if (state->result != 0) {
        errno = state->error_number;
        return state->result;
    }
    *status = state->reported_status;
    return 0;
}

static void
test_status_query_requires_a_real_success(void)
{
    struct status_state state;
    int status = 123;
    state.result = 0; state.error_number = 0;
    state.reported_status = 0x18; state.calls = 0;
    assert(lpd_printer_status_with(9, &status, fake_status, &state) == 0);
    assert(status == 0x18 && state.calls == 1);

    state.result = -1; state.error_number = EACCES;
    status = 0x7f; errno = 0;
    assert(lpd_printer_status_with(9, &status, fake_status, &state) == -1);
    assert(errno == EACCES && status == 0 && state.calls == 2);

    state.error_number = 0; errno = 0;
    assert(lpd_printer_status_with(9, &status, fake_status, &state) == -1);
    assert(errno == EIO && status == 0 && state.calls == 3);

    state.result = 1; state.error_number = 0; errno = 0;
    assert(lpd_printer_status_with(9, &status, fake_status, &state) == -1);
    assert(errno == EIO && status == 0 && state.calls == 4);
}

static void
test_status_query_rejects_invalid_inputs(void)
{
    struct status_state state;
    int status = 77;
    state.result = 0; state.error_number = 0;
    state.reported_status = 1; state.calls = 0;
    errno = 0;
    assert(lpd_printer_status_with(-1, &status, fake_status, &state) == -1);
    assert(errno == EINVAL && state.calls == 0);
    errno = 0;
    assert(lpd_printer_status_with(9, NULL, fake_status, &state) == -1);
    assert(errno == EINVAL && state.calls == 0);
    errno = 0;
    assert(lpd_printer_status_with(9, &status, NULL, &state) == -1);
    assert(errno == EINVAL && state.calls == 0);
}

static void
test_write_progress_accepts_bounded_counts(void)
{
    int completed = 0;
    assert(lpd_printer_write_progress(4096, &completed, 1024) == 0);
    assert(completed == 1024);
    assert(lpd_printer_write_progress(4096, &completed, 0) == 0);
    assert(completed == 1024);
    assert(lpd_printer_write_progress(4096, &completed, 3072) == 0);
    assert(completed == 4096);
    errno = 0;
    assert(lpd_printer_write_progress(4096, &completed, 1) == -1);
    assert(errno == EIO && completed == 4096);
}

static void
test_negative_and_oversized_writes_never_advance(void)
{
    int completed = 17;
    errno = EPIPE;
    assert(lpd_printer_write_progress(4096, &completed, -1) == -1);
    assert(errno == EPIPE && completed == 17);
    errno = 0;
    assert(lpd_printer_write_progress(4096, &completed, 5000) == -1);
    assert(errno == EIO && completed == 17);
    errno = 0;
    assert(lpd_printer_write_progress(4096, &completed, -1) == -1);
    assert(errno == EIO && completed == 17);
}

static void
test_write_progress_rejects_invalid_state(void)
{
    int completed = -1;
    errno = 0;
    assert(lpd_printer_write_progress(4096, &completed, 1) == -1);
    assert(errno == EINVAL && completed == -1);
    completed = 4097; errno = 0;
    assert(lpd_printer_write_progress(4096, &completed, 0) == -1);
    assert(errno == EINVAL && completed == 4097);
    completed = 0; errno = 0;
    assert(lpd_printer_write_progress(0, &completed, 0) == -1);
    assert(errno == EINVAL && completed == 0);
}

int
main(void)
{
    test_status_query_requires_a_real_success();
    test_status_query_rejects_invalid_inputs();
    test_write_progress_accepts_bounded_counts();
    test_negative_and_oversized_writes_never_advance();
    test_write_progress_rejects_invalid_state();
    puts("LPD printer status and write-count policy: PASS");
    return 0;
}
