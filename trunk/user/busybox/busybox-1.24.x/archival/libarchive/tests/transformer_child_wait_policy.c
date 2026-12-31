#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "../transformer_child_wait_policy.h"

struct wait_result {
    pid_t result;
    int error_number;
    int status;
};

static struct wait_result *scripted_results;
static size_t scripted_count;
static size_t scripted_index;
static pid_t expected_child;
static int expected_options;

static void
set_wait_script(struct wait_result *results, size_t count,
                pid_t child, int options)
{
    scripted_results = results;
    scripted_count = count;
    scripted_index = 0;
    expected_child = child;
    expected_options = options;
}

static pid_t
scripted_waitpid(pid_t child, int *status, int options)
{
    struct wait_result current;

    assert(child == expected_child);
    assert(options == expected_options);
    assert(scripted_index < scripted_count);

    current = scripted_results[scripted_index++];
    if (current.result < 0)
        errno = current.error_number;
    else if (current.result > 0 && status != NULL)
        *status = current.status;
    return current.result;
}

static void
test_blocking_reap_retries_eintr_and_checks_every_child(void)
{
    struct wait_result results[] = {
        { -1, EINTR, 0 },
        { 101, 0, 0 },
        { 102, 0, 0x0100 },
        { -1, ECHILD, 0 }
    };

    set_wait_script(results, sizeof(results) / sizeof(results[0]), -1, 0);
    errno = 0;
    assert(bb_transformer_check_children(0, scripted_waitpid) == 1);
    assert(scripted_index == 4);
}

static void
test_nonblocking_reap_retries_eintr_and_stops_on_zero(void)
{
    struct wait_result results[] = {
        { -1, EINTR, 0 },
        { 201, 0, 0x0100 },
        /* A zero result must stop; status storage is not updated. */
        { 0, 0, 0 }
    };

    set_wait_script(results, sizeof(results) / sizeof(results[0]), -1, WNOHANG);
    errno = 0;
    assert(bb_transformer_check_children(SIGCHLD, scripted_waitpid) == 1);
    assert(scripted_index == 3);
}

static void
test_nonblocking_no_child_does_not_reuse_stale_status(void)
{
    struct wait_result results[] = {
        { 0, 0, 0 }
    };

    set_wait_script(results, 1, -1, WNOHANG);
    assert(bb_transformer_check_children(SIGCHLD, scripted_waitpid) == 0);
    assert(scripted_index == 1);
}

static void
test_terminal_wait_error_is_preserved_after_eintr(void)
{
    struct wait_result results[] = {
        { -1, EINTR, 0 },
        { -1, EACCES, 0 }
    };

    set_wait_script(results, sizeof(results) / sizeof(results[0]), -1, 0);
    errno = 0;
    assert(bb_transformer_check_children(0, scripted_waitpid) == -1);
    assert(errno == EACCES);
    assert(scripted_index == 2);
}

static void
test_missing_waitpid_function_is_rejected(void)
{
    errno = 0;
    assert(bb_transformer_check_children(0, NULL) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_blocking_reap_retries_eintr_and_checks_every_child();
    test_nonblocking_reap_retries_eintr_and_stops_on_zero();
    test_nonblocking_no_child_does_not_reuse_stale_status();
    test_terminal_wait_error_is_preserved_after_eintr();
    test_missing_waitpid_function_is_rejected();
    puts("BusyBox archive transformer child wait policy: PASS");
    return 0;
}
