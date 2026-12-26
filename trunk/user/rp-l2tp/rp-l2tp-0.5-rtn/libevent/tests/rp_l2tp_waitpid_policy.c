#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "../rp_l2tp_waitpid_policy.h"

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
static int *expected_status;

static void
set_wait_script(struct wait_result *results, size_t count,
                pid_t child, int *status, int options)
{
    scripted_results = results;
    scripted_count = count;
    scripted_index = 0;
    expected_child = child;
    expected_status = status;
    expected_options = options;
}

static pid_t
scripted_waitpid(pid_t child, int *status, int options)
{
    struct wait_result current;

    assert(child == expected_child);
    assert(status == expected_status);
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
test_child_reaper_wait_retries_repeated_eintr(void)
{
    struct wait_result results[] = {
        { -1, EINTR, 0 },
        { -1, EINTR, 0 },
        { 4242, 0, 0x1234 },
        { 0, 0, 0 }
    };
    int status = -1;

    set_wait_script(results, sizeof(results) / sizeof(results[0]),
                    -1, &status, WNOHANG);
    assert(rp_l2tp_waitpid_retry(-1, &status, WNOHANG,
                                 scripted_waitpid) == 4242);
    assert(status == 0x1234);
    assert(scripted_index == 3);

    assert(rp_l2tp_waitpid_retry(-1, &status, WNOHANG,
                                 scripted_waitpid) == 0);
    assert(scripted_index == 4);
}

static void
test_child_reaper_preserves_terminal_error(void)
{
    struct wait_result results[] = {
        { -1, EINTR, 0 },
        { -1, ECHILD, 0 }
    };
    int status = -1;

    set_wait_script(results, sizeof(results) / sizeof(results[0]),
                    -1, &status, WNOHANG);
    errno = 0;
    assert(rp_l2tp_waitpid_retry(-1, &status, WNOHANG,
                                 scripted_waitpid) == -1);
    assert(errno == ECHILD);
    assert(scripted_index == 2);
}

static void
test_child_reaper_rejects_missing_wait_function(void)
{
    int status = -1;

    errno = 0;
    assert(rp_l2tp_waitpid_retry(-1, &status, WNOHANG, NULL) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_child_reaper_wait_retries_repeated_eintr();
    test_child_reaper_preserves_terminal_error();
    test_child_reaper_rejects_missing_wait_function();
    puts("rp-l2tp child reaper waitpid EINTR policy: PASS");
    return 0;
}
