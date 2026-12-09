#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "../../include/timeout_wait_policy.h"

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
test_wait_retries_repeated_eintr_for_exact_monitor(void)
{
    struct wait_result results[] = {
        { -1, EINTR, 0 },
        { -1, EINTR, 0 },
        { 4242, 0, 0x1234 }
    };
    int status = -1;

    set_wait_script(results, sizeof(results) / sizeof(results[0]), 4242, 0);
    assert(timeout_wait_for_child(4242, &status, scripted_waitpid) == 0);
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

    set_wait_script(results, sizeof(results) / sizeof(results[0]), 4242, 0);
    errno = 0;
    assert(timeout_wait_for_child(4242, &status, scripted_waitpid) == -1);
    assert(errno == ECHILD);
    assert(scripted_index == 2);
}

static void
test_wait_rejects_zero_or_unexpected_child(void)
{
    struct wait_result no_child[] = { { 0, 0, 0 } };
    struct wait_result wrong_child[] = { { 4343, 0, 0x4321 } };
    int status = -1;

    set_wait_script(no_child, 1, 4242, 0);
    errno = 0;
    assert(timeout_wait_for_child(4242, &status, scripted_waitpid) == -1);
    assert(errno == ECHILD);
    assert(scripted_index == 1);

    set_wait_script(wrong_child, 1, 4242, 0);
    errno = 0;
    assert(timeout_wait_for_child(4242, &status, scripted_waitpid) == -1);
    assert(errno == ECHILD);
    assert(scripted_index == 1);
}

static void
test_invalid_wait_arguments_are_rejected(void)
{
    int status = -1;

    errno = 0;
    assert(timeout_wait_for_child(0, &status, scripted_waitpid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(timeout_wait_for_child(4242, NULL, scripted_waitpid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(timeout_wait_for_child(4242, &status, NULL) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_wait_retries_repeated_eintr_for_exact_monitor();
    test_wait_preserves_terminal_error_after_eintr();
    test_wait_rejects_zero_or_unexpected_child();
    test_invalid_wait_arguments_are_rejected();
    puts("BusyBox timeout exact-child wait policy: PASS");
    return 0;
}
