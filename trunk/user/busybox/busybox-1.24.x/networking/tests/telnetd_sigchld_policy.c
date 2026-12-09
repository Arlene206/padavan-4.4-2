#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "../telnetd_sigchld_policy.h"

struct wait_result {
    pid_t pid;
    int error_number;
    int status;
};

static const struct wait_result *scripted_results;
static unsigned int scripted_count;
static unsigned int scripted_index;
static pid_t reaped_pids[8];
static int reaped_statuses[8];
static unsigned int callback_count;

static void
set_wait_script(const struct wait_result *results, unsigned int count)
{
    scripted_results = results;
    scripted_count = count;
    scripted_index = 0;
    callback_count = 0;
    memset(reaped_pids, 0, sizeof(reaped_pids));
    memset(reaped_statuses, 0, sizeof(reaped_statuses));
}

static pid_t
scripted_waitpid(pid_t child, int *status, int options)
{
    const struct wait_result *result;

    assert(child == -1);
    assert(options == WNOHANG);
    if (scripted_index >= scripted_count)
        return 0;
    result = &scripted_results[scripted_index++];
    if (result->error_number) {
        errno = result->error_number;
        return -1;
    }
    if (result->pid > 0 && status)
        *status = result->status;
    return result->pid;
}

static void
record_reaped(pid_t child, int status, void *opaque)
{
    (void)opaque;
    assert(callback_count < sizeof(reaped_pids) / sizeof(reaped_pids[0]));
    reaped_pids[callback_count] = child;
    reaped_statuses[callback_count] = status;
    ++callback_count;
}

static void
test_signal_flag_coalesces_and_clears(void)
{
    telnetd_sigchld_flag pending = 0;

    telnetd_sigchld_record(&pending);
    telnetd_sigchld_record(&pending);
    assert(pending == 1);
    assert(telnetd_sigchld_take(&pending) == 1);
    assert(pending == 0);
    assert(telnetd_sigchld_take(&pending) == 0);
}

static void
test_reaper_retries_eintr_and_drains_children(void)
{
    const struct wait_result results[] = {
        { -1, EINTR, 0 },
        { -1, EINTR, 0 },
        { 1201, 0, 0x1201 },
        { 1202, 0, 0x1202 },
        { 0, 0, 0 }
    };

    set_wait_script(results, sizeof(results) / sizeof(results[0]));
    assert(telnetd_reap_ready_children(scripted_waitpid, record_reaped, NULL) == 2);
    assert(scripted_index == 5);
    assert(callback_count == 2);
    assert(reaped_pids[0] == 1201 && reaped_statuses[0] == 0x1201);
    assert(reaped_pids[1] == 1202 && reaped_statuses[1] == 0x1202);
}

static void
test_no_ready_child_does_not_call_callback(void)
{
    const struct wait_result results[] = { { 0, 0, 0 } };

    set_wait_script(results, 1);
    assert(telnetd_reap_ready_children(scripted_waitpid, record_reaped, NULL) == 0);
    assert(scripted_index == 1);
    assert(callback_count == 0);
}

static void
test_echild_means_reap_queue_is_empty(void)
{
    const struct wait_result results[] = { { -1, ECHILD, 0 } };

    set_wait_script(results, 1);
    assert(telnetd_reap_ready_children(scripted_waitpid, record_reaped, NULL) == 0);
    assert(scripted_index == 1);
    assert(callback_count == 0);
}

static void
test_unexpected_error_is_propagated(void)
{
    const struct wait_result results[] = {
        { -1, EINTR, 0 },
        { -1, EIO, 0 }
    };

    set_wait_script(results, 2);
    errno = 0;
    assert(telnetd_reap_ready_children(scripted_waitpid, record_reaped, NULL) == -1);
    assert(errno == EIO);
    assert(scripted_index == 2);
    assert(callback_count == 0);
}

static void
test_reaper_bounds_repeated_eintr_for_next_event_loop_turn(void)
{
    const struct wait_result results[] = {
        { -1, EINTR, 0 }, { -1, EINTR, 0 },
        { -1, EINTR, 0 }, { -1, EINTR, 0 },
        { -1, EINTR, 0 }, { -1, EINTR, 0 },
        { -1, EINTR, 0 }, { -1, EINTR, 0 },
        { -1, EINTR, 0 }
    };

    set_wait_script(results, sizeof(results) / sizeof(results[0]));
    errno = 0;
    assert(telnetd_reap_ready_children(scripted_waitpid, record_reaped, NULL) == -1);
    assert(errno == EINTR);
    assert(scripted_index == 9);
    assert(callback_count == 0);
}


static void
test_invalid_callbacks_are_rejected(void)
{
    errno = 0;
    assert(telnetd_reap_ready_children(NULL, record_reaped, NULL) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(telnetd_reap_ready_children(scripted_waitpid, NULL, NULL) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_signal_flag_coalesces_and_clears();
    test_reaper_retries_eintr_and_drains_children();
    test_no_ready_child_does_not_call_callback();
    test_echild_means_reap_queue_is_empty();
    test_unexpected_error_is_propagated();
    test_reaper_bounds_repeated_eintr_for_next_event_loop_turn();
    test_invalid_callbacks_are_rejected();
    puts("BusyBox telnetd deferred SIGCHLD child-reaper policy: PASS");
    return 0;
}
