#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "../pptpd_manager_policy.h"
#include "../pptpd_wait_policy.h"
#include <stddef.h>
#include <sys/types.h>
#include <sys/wait.h>

static void
test_reaped_companion_child_pid_is_cleared_only_on_exact_match(void)
{
    pid_t tracked_child = 4242;

    assert(pptpd_clear_reaped_child_pid(4242, &tracked_child) == 1);
    assert(tracked_child == 0);

    tracked_child = 5151;
    assert(pptpd_clear_reaped_child_pid(6161, &tracked_child) == 0);
    assert(tracked_child == 5151);
    assert(pptpd_clear_reaped_child_pid(0, &tracked_child) == 0);
    assert(tracked_child == 5151);
    assert(pptpd_clear_reaped_child_pid(-1, &tracked_child) == 0);
    assert(tracked_child == 5151);
    assert(pptpd_clear_reaped_child_pid(5151, NULL) == 0);
}

static void
test_manager_errors_return_to_daemon_cleanup(void)
{
    errno = 0;
    assert(pptpd_manager_error_status(EADDRINUSE) == -1);
    assert(errno == EADDRINUSE);
    errno = 0;
    assert(pptpd_manager_error_status(0) == -1);
    assert(errno == EIO);
    errno = 0;
    assert(pptpd_manager_error_status(EPERM) < 0);
    assert(errno == EPERM);
}
struct scripted_wait_result {
    pid_t result;
    int error_number;
    int status;
};

static struct scripted_wait_result *wait_script;
static size_t wait_script_count;
static size_t wait_script_index;
static pid_t expected_child;
static int expected_options;

static void
set_wait_script(struct scripted_wait_result *results, size_t count,
                pid_t child, int options)
{
    wait_script = results;
    wait_script_count = count;
    wait_script_index = 0;
    expected_child = child;
    expected_options = options;
}

static pid_t
scripted_waitpid(pid_t child, int *status, int options)
{
    struct scripted_wait_result result;

    assert(child == expected_child);
    assert(options == expected_options);
    assert(wait_script_index < wait_script_count);

    result = wait_script[wait_script_index++];
    if (result.result < 0)
        errno = result.error_number;
    else if (result.result > 0 && status != NULL)
        *status = result.status;
    return result.result;
}

static void
test_nonblocking_reaper_retries_eintr(void)
{
    struct scripted_wait_result results[] = {
        { -1, EINTR, 0 }, { -1, EINTR, 0 },
        { 4242, 0, 0x1234 }, { 0, 0, 0 }
    };
    int status = -1;

    set_wait_script(results, sizeof(results) / sizeof(results[0]), -1, WNOHANG);
    assert(pptpd_waitpid_retry(-1, &status, WNOHANG, scripted_waitpid) == 4242);
    assert(status == 0x1234);
    assert(wait_script_index == 3);
    assert(pptpd_waitpid_retry(-1, &status, WNOHANG, scripted_waitpid) == 0);
    assert(wait_script_index == 4);
}

static void
test_exact_control_child_wait_retries_eintr(void)
{
    struct scripted_wait_result results[] = {
        { -1, EINTR, 0 }, { -1, EINTR, 0 }, { 5151, 0, 0 }
    };

    set_wait_script(results, sizeof(results) / sizeof(results[0]), 5151, 0);
    assert(pptpd_wait_for_child(5151, NULL, scripted_waitpid) == 0);
    assert(wait_script_index == 3);
}

static void
test_exact_control_child_wait_preserves_terminal_error(void)
{
    struct scripted_wait_result results[] = {
        { -1, EINTR, 0 }, { -1, EIO, 0 }
    };

    set_wait_script(results, sizeof(results) / sizeof(results[0]), 5151, 0);
    errno = 0;
    assert(pptpd_wait_for_child(5151, NULL, scripted_waitpid) == -1);
    assert(errno == EIO);
    assert(wait_script_index == 2);
}

static void
test_exact_control_child_wait_rejects_wrong_result(void)
{
    struct scripted_wait_result results[] = { { 6161, 0, 0 } };

    set_wait_script(results, 1, 5151, 0);
    errno = 0;
    assert(pptpd_wait_for_child(5151, NULL, scripted_waitpid) == -1);
    assert(errno == ECHILD);
    assert(wait_script_index == 1);
}

static void
test_wait_policy_rejects_missing_function_and_invalid_child(void)
{
    errno = 0;
    assert(pptpd_waitpid_retry(-1, NULL, WNOHANG, NULL) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(pptpd_wait_for_child(0, NULL, scripted_waitpid) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_manager_errors_return_to_daemon_cleanup();
    test_reaped_companion_child_pid_is_cleared_only_on_exact_match();
    test_nonblocking_reaper_retries_eintr();
    test_exact_control_child_wait_retries_eintr();
    test_exact_control_child_wait_preserves_terminal_error();
    test_exact_control_child_wait_rejects_wrong_result();
    test_wait_policy_rejects_missing_function_and_invalid_child();
    puts("PoPToP manager and control child wait policies: PASS");
    return 0;
}
