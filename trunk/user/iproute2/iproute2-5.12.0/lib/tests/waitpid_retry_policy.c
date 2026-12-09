#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>

#include "../iproute2_waitpid_policy.h"

struct wait_result {
    pid_t result;
    int error_number;
    int status;
};

static struct wait_result *scripted_results;
static size_t scripted_count;
static size_t scripted_index;
static pid_t expected_pid;
static int expected_options;
static int *expected_status;

static void
set_wait_script(struct wait_result *results, size_t count,
                pid_t child_pid, int *status, int options)
{
    scripted_results = results;
    scripted_count = count;
    scripted_index = 0;
    expected_pid = child_pid;
    expected_status = status;
    expected_options = options;
}

static pid_t
scripted_waitpid(pid_t child_pid, int *status, int options)
{
    struct wait_result current;

    assert(child_pid == expected_pid);
    assert(expected_status == NULL || status == expected_status);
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
test_wait_retries_repeated_eintr_for_exact_child(void)
{
    struct wait_result results[] = {
        { -1, EINTR, 0 },
        { -1, EINTR, 0 },
        { 4242, 0, 0x1234 }
    };
    int status = -1;

    set_wait_script(results, sizeof(results) / sizeof(results[0]),
                    4242, &status, 0);
    assert(iproute2_wait_for_child(4242, &status, scripted_waitpid) == 4242);
    assert(status == 0x1234);
    assert(scripted_index == 3);
}

static void
test_wait_preserves_terminal_error_after_eintr(void)
{
    struct wait_result results[] = {
        { -1, EINTR, 0 },
        { -1, ECHILD, 0 }
    };
    int status = -1;

    set_wait_script(results, sizeof(results) / sizeof(results[0]),
                    4242, &status, 0);
    errno = 0;
    assert(iproute2_wait_for_child(4242, &status, scripted_waitpid) == -1);
    assert(errno == ECHILD);
    assert(scripted_index == 2);
}

static void
test_unexpected_nonblocking_results_are_rejected(void)
{
    struct wait_result no_child[] = { { 0, 0, 0 } };
    struct wait_result wrong_child[] = { { 4343, 0, 0 } };
    int status = -1;

    set_wait_script(no_child, 1, 4242, &status, 0);
    errno = 0;
    assert(iproute2_wait_for_child(4242, &status, scripted_waitpid) == -1);
    assert(errno == ECHILD);
    assert(scripted_index == 1);

    set_wait_script(wrong_child, 1, 4242, &status, 0);
    errno = 0;
    assert(iproute2_wait_for_child(4242, &status, scripted_waitpid) == -1);
    assert(errno == ECHILD);
    assert(scripted_index == 1);
}

static void
test_invalid_wait_arguments_are_rejected(void)
{
    int status = -1;

    errno = 0;
    assert(iproute2_wait_for_child(4242, &status, NULL) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(iproute2_wait_for_child(0, &status, scripted_waitpid) == -1);
    assert(errno == EINVAL);
}


static void
test_reaper_retries_eintr_and_decrements_each_child(void)
{
    struct wait_result results[] = {
        { -1, EINTR, 0 }, { -1, EINTR, 0 },
        { 1001, 0, 0 }, { 1002, 0, 0 }, { 0, 0, 0 }
    };
    int children = 3;

    set_wait_script(results, sizeof(results) / sizeof(results[0]),
                    -1, NULL, WNOHANG);
    assert(iproute2_reap_children(&children, scripted_waitpid) == 2);
    assert(children == 1);
    assert(scripted_index == 5);
}

static void
test_reaper_echild_reconciles_stale_child_count(void)
{
    struct wait_result results[] = { { -1, ECHILD, 0 } };
    int children = 2;

    set_wait_script(results, 1, -1, NULL, WNOHANG);
    assert(iproute2_reap_children(&children, scripted_waitpid) == 0);
    assert(children == 0);
    assert(scripted_index == 1);
}

static void
test_reaper_preserves_non_echild_error_and_count(void)
{
    struct wait_result results[] = {
        { -1, EINTR, 0 }, { -1, EIO, 0 }
    };
    int children = 2;

    set_wait_script(results, 2, -1, NULL, WNOHANG);
    errno = 0;
    assert(iproute2_reap_children(&children, scripted_waitpid) == -1);
    assert(errno == EIO);
    assert(children == 2);
    assert(scripted_index == 2);
}

static void
test_reaper_bounds_repeated_eintr_and_preserves_child_count(void)
{
    struct wait_result results[] = {
        { -1, EINTR, 0 }, { -1, EINTR, 0 }, { -1, EINTR, 0 },
        { -1, EINTR, 0 }, { -1, EINTR, 0 }, { -1, EINTR, 0 },
        { -1, EINTR, 0 }, { -1, EINTR, 0 }, { -1, EINTR, 0 }
    };
    int children = 2;

    set_wait_script(results, sizeof(results) / sizeof(results[0]),
                    -1, NULL, WNOHANG);
    errno = 0;
    assert(iproute2_reap_children(&children, scripted_waitpid) == -1);
    assert(errno == EINTR);
    assert(children == 2);
    assert(scripted_index == 9);
}


static void
test_reaper_zero_children_does_not_wait(void)
{
    struct wait_result unused[] = { { 0, 0, 0 } };
    int children = 0;

    set_wait_script(unused, 1, -1, NULL, WNOHANG);
    assert(iproute2_reap_children(&children, scripted_waitpid) == 0);
    assert(scripted_index == 0);
}

int
main(void)
{
    test_wait_retries_repeated_eintr_for_exact_child();
    test_wait_preserves_terminal_error_after_eintr();
    test_unexpected_nonblocking_results_are_rejected();
    test_invalid_wait_arguments_are_rejected();
    test_reaper_retries_eintr_and_decrements_each_child();
    test_reaper_echild_reconciles_stale_child_count();
    test_reaper_preserves_non_echild_error_and_count();
    test_reaper_bounds_repeated_eintr_and_preserves_child_count();
    test_reaper_zero_children_does_not_wait();
    puts("iproute2 exact-child waitpid EINTR policy: PASS");
    return 0;
}
