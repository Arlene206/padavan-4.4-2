#include <errno.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <unistd.h>

#include "usb_printer_child_reap_policy.h"

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL %s:%d: %s (errno=%d)\n", __FILE__, __LINE__, #expr, errno); return 1; } } while (0)

static int fake_calls;
static pid_t fake_child;
static int fake_status;
static unsigned int fake_interruptions_remaining;
static int fake_wait_error;
static int verify_sigchld_blocked;
static int fake_kill_calls;
static pid_t fake_kill_child;
static int fake_kill_signal;
static int fake_kill_error;
static unsigned int fake_kill_interruptions_remaining;

static int
fake_kill_child_process(pid_t child, int signal_number)
{
    fake_kill_calls++;
    fake_kill_child = child;
    if (verify_sigchld_blocked) {
        sigset_t current_mask;
        if (sigprocmask(SIG_SETMASK, NULL, &current_mask) < 0 ||
            sigismember(&current_mask, SIGCHLD) != 1) {
            errno = EPERM;
            return -1;
        }
    }
    fake_kill_signal = signal_number;
    if (fake_kill_interruptions_remaining > 0) {
        fake_kill_interruptions_remaining--;
        errno = EINTR;
        return -1;
    }
    if (fake_kill_error) {
        errno = fake_kill_error;
        return -1;
    }
    return 0;
}

static pid_t
fake_waitpid_retry(pid_t child, int *status, int options)
{
    fake_calls++;
    if (verify_sigchld_blocked) {
        sigset_t current_mask;
        if (sigprocmask(SIG_SETMASK, NULL, &current_mask) < 0 ||
            sigismember(&current_mask, SIGCHLD) != 1) {
            errno = EPERM;
            return -1;
        }
    }
    if (child != fake_child || options != 0) {
        errno = EINVAL;
        return -1;
    }
    if (fake_interruptions_remaining > 0) {
        fake_interruptions_remaining--;
        errno = EINTR;
        return -1;
    }
    if (fake_wait_error) {
        errno = fake_wait_error;
        return -1;
    }
    *status = fake_status;
    return child;
}

static pid_t
fake_waitpid_no_child(pid_t child, int *status, int options)
{
    (void)child;
    (void)status;
    (void)options;
    fake_calls++;
    errno = ECHILD;
    return -1;
}

static int
test_exec_cleanup_status_requires_both_operations(void)
{
    CHECK(usb_printer_exec_cleanup_status(0, 0) == 0);
    CHECK(usb_printer_exec_cleanup_status(ECHILD, 0) == ECHILD);
    CHECK(usb_printer_exec_cleanup_status(0, EPERM) == EPERM);
    CHECK(usb_printer_exec_cleanup_status(ECHILD, EPERM) == ECHILD);
    CHECK(usb_printer_exec_cleanup_status(-1, 0) == EIO);
    CHECK(usb_printer_exec_cleanup_status(0, -1) == EIO);
    return 0;
}

static int
test_waitpid_retries_eintr(void)
{
    int status = 0;

    fake_calls = 0;
    fake_child = 321;
    fake_status = 127 << 8;
    fake_interruptions_remaining = 2;
    fake_wait_error = 0;
    errno = EBUSY;
    CHECK(usb_printer_reap_failed_exec_child(fake_child, &status, fake_waitpid_retry) == 0);
    CHECK(fake_calls == 3);
    CHECK(status == fake_status);
    CHECK(errno == EBUSY);
    return 0;
}

static int
test_waitpid_eintr_retries_are_bounded(void)
{
    int status = 0;
    int result;

    fake_calls = 0;
    fake_child = 321;
    fake_interruptions_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
    fake_wait_error = 0;
    errno = 0;
    result = usb_printer_reap_failed_exec_child(
        fake_child, &status, fake_waitpid_retry);
    CHECK(result == EINTR);
    CHECK(errno == EINTR);
    CHECK(fake_calls == (int)(RC_IO_MAX_EINTR_RETRIES + 1U));
    return 0;
}

static int
test_invalid_arguments_fail(void)
{
    int status = 0;

    errno = 0;
    CHECK(usb_printer_reap_failed_exec_child(0, &status, fake_waitpid_retry) == EINVAL);
    CHECK(errno == EINVAL);
    errno = 0;
    CHECK(usb_printer_reap_failed_exec_child(1, NULL, fake_waitpid_retry) == EINVAL);
    CHECK(errno == EINVAL);
    errno = 0;
    CHECK(usb_printer_reap_failed_exec_child(1, &status, NULL) == EINVAL);
    CHECK(errno == EINVAL);
    errno = 0;
    CHECK(usb_printer_terminate_and_reap_child(0, &status,
                                                fake_kill_child_process,
                                                fake_waitpid_retry) == EINVAL);
    CHECK(errno == EINVAL);
    errno = 0;
    CHECK(usb_printer_terminate_and_reap_child(1, NULL,
                                                fake_kill_child_process,
                                                fake_waitpid_retry) == EINVAL);
    CHECK(errno == EINVAL);
    errno = 0;
    CHECK(usb_printer_terminate_and_reap_child(1, &status, NULL,
                                                fake_waitpid_retry) == EINVAL);
    CHECK(errno == EINVAL);
    errno = 0;
    CHECK(usb_printer_terminate_and_reap_child(1, &status,
                                                fake_kill_child_process,
                                                NULL) == EINVAL);
    CHECK(errno == EINVAL);
    return 0;
}

static int
test_waitpid_error_is_preserved(void)
{
    int status = 0;

    fake_calls = 0;
    errno = 0;
    CHECK(usb_printer_reap_failed_exec_child(321, &status, fake_waitpid_no_child) == ECHILD);
    CHECK(errno == ECHILD);
    CHECK(fake_calls == 1);
    return 0;
}

static int
test_real_exec_failure_child_is_reaped(void)
{
    pid_t child;
    int status = 0;

    child = fork();
    CHECK(child >= 0);
    if (child == 0)
        _exit(127);

    CHECK(usb_printer_reap_failed_exec_child(child, &status, waitpid) == 0);
    CHECK(WIFEXITED(status));
    CHECK(WEXITSTATUS(status) == 127);

    errno = 0;
    CHECK(waitpid(child, &status, WNOHANG) == -1);
    CHECK(errno == ECHILD);
    return 0;
}

static int
test_sigchld_mask_blocks_and_restores_exact_caller_state(void)
{
    sigset_t original_mask, requested_mask, saved_mask, current_mask;
    int original_blocked, desired_blocked, before_member, after_member;
    int signal_number, status;

    CHECK(sigprocmask(SIG_SETMASK, NULL, &original_mask) == 0);
    original_blocked = sigismember(&original_mask, SIGCHLD);
    CHECK(original_blocked == 0 || original_blocked == 1);

    /* Exercise both states and preserve every unrelated blocked signal. */
    for (desired_blocked = 0; desired_blocked <= 1; desired_blocked++) {
        requested_mask = original_mask;
        if (desired_blocked)
            CHECK(sigaddset(&requested_mask, SIGCHLD) == 0);
        else
            CHECK(sigdelset(&requested_mask, SIGCHLD) == 0);
        CHECK(sigprocmask(SIG_SETMASK, &requested_mask, NULL) == 0);

        status = usb_printer_sigchld_block_with_ops(
            &saved_mask, sigemptyset, sigaddset, sigprocmask);
        CHECK(status == 0);
        CHECK(sigismember(&saved_mask, SIGCHLD) == desired_blocked);
        CHECK(sigprocmask(SIG_SETMASK, NULL, &current_mask) == 0);
        CHECK(sigismember(&current_mask, SIGCHLD) == 1);

        CHECK(usb_printer_sigchld_restore_mask_with_ops(
                  &saved_mask, sigprocmask) == 0);
        CHECK(sigprocmask(SIG_SETMASK, NULL, &current_mask) == 0);
        for (signal_number = 1; signal_number < _NSIG; signal_number++) {
            before_member = sigismember(&requested_mask, signal_number);
            after_member = sigismember(&current_mask, signal_number);
            if (before_member >= 0)
                CHECK(after_member == before_member);
        }
    }

    CHECK(sigprocmask(SIG_SETMASK, &original_mask, NULL) == 0);
    CHECK(sigismember(&original_mask, SIGCHLD) == original_blocked);
    return 0;
}

static int
test_terminate_and_reap_requires_sigchld_blocked_by_caller(void)
{
    sigset_t saved_mask;
    int child_status = 0;
    int result;

    CHECK(usb_printer_sigchld_block_with_ops(
              &saved_mask, sigemptyset, sigaddset, sigprocmask) == 0);
    fake_calls = 0;
    fake_child = 321;
    fake_status = 127 << 8;
    fake_interruptions_remaining = 0;
    fake_wait_error = 0;
    fake_kill_calls = 0;
    fake_kill_error = 0;
    fake_kill_interruptions_remaining = 0;
    verify_sigchld_blocked = 1;

    result = usb_printer_terminate_and_reap_child(
        fake_child, &child_status, fake_kill_child_process, fake_waitpid_retry);
    verify_sigchld_blocked = 0;
    CHECK(result == 0);
    CHECK(fake_kill_calls == 1);
    CHECK(fake_calls == 1);
    CHECK(usb_printer_sigchld_restore_mask_with_ops(
              &saved_mask, sigprocmask) == 0);
    return 0;
}

static int
test_terminate_and_reap_retries_kill_and_wait_interruptions(void)
{
    int status = 0;

    fake_calls = 0;
    fake_child = 321;
    fake_status = 127 << 8;
    fake_interruptions_remaining = 2;
    fake_wait_error = 0;
    fake_kill_calls = 0;
    fake_kill_error = 0;
    fake_kill_interruptions_remaining = 1;

    errno = EBUSY;
    CHECK(usb_printer_terminate_and_reap_child(
              fake_child, &status, fake_kill_child_process,
              fake_waitpid_retry) == 0);
    CHECK(fake_kill_calls == 2);
    CHECK(fake_kill_child == 321);
    CHECK(fake_kill_signal == SIGKILL);
    CHECK(fake_calls == 3);
    CHECK(status == fake_status);
    CHECK(errno == 0);
    return 0;
}

static int
test_terminate_and_reap_treats_esrch_and_echild_as_already_gone(void)
{
    int status = 0;

    fake_kill_calls = 0;
    fake_kill_error = ESRCH;
    fake_kill_interruptions_remaining = 0;
    fake_calls = 0;
    errno = 0;
    CHECK(usb_printer_terminate_and_reap_child(
              321, &status, fake_kill_child_process,
              fake_waitpid_no_child) == 0);
    CHECK(fake_kill_calls == 1);
    CHECK(fake_calls == 1);
    CHECK(errno == 0);
    return 0;
}

static int
test_terminate_and_reap_does_not_block_after_kill_error(void)
{
    int status = 0;

    fake_kill_calls = 0;
    fake_kill_error = EPERM;
    fake_kill_interruptions_remaining = 0;
    fake_calls = 0;
    errno = 0;
    CHECK(usb_printer_terminate_and_reap_child(
              321, &status, fake_kill_child_process,
              fake_waitpid_retry) == EPERM);
    CHECK(errno == EPERM);
    CHECK(fake_kill_calls == 1);
    CHECK(fake_calls == 0);
    return 0;
}

static int
test_waitpid_error_after_sigkill_is_reported(void)
{
    int status = 0;

    fake_kill_calls = 0;
    fake_kill_error = 0;
    fake_kill_interruptions_remaining = 0;
    fake_calls = 0;
    fake_interruptions_remaining = 0;
    fake_wait_error = EIO;
    errno = 0;
    CHECK(usb_printer_terminate_and_reap_child(
              321, &status, fake_kill_child_process,
              fake_waitpid_retry) == EIO);
    CHECK(errno == EIO);
    CHECK(fake_kill_calls == 1);
    CHECK(fake_calls == 1);
    fake_wait_error = 0;
    return 0;
}

static int
test_terminate_and_reap_bounds_persistent_kill_eintr(void)
{
    int status = 0;

    fake_kill_calls = 0;
    fake_kill_error = 0;
    fake_kill_interruptions_remaining =
        RC_IO_MAX_EINTR_RETRIES + 1U;
    fake_calls = 0;
    errno = 0;
    CHECK(usb_printer_terminate_and_reap_child(
              321, &status, fake_kill_child_process,
              fake_waitpid_retry) == EINTR);
    CHECK(errno == EINTR);
    CHECK(fake_kill_calls == (int)(RC_IO_MAX_EINTR_RETRIES + 1U));
    CHECK(fake_calls == 0);
    return 0;
}

static int
test_real_running_child_is_terminated_and_reaped(void)
{
    pid_t child;
    int status = 0;

    child = fork();
    CHECK(child >= 0);
    if (child == 0) {
        for (;;)
            pause();
    }

    CHECK(usb_printer_terminate_and_reap_child(
              child, &status, kill, waitpid) == 0);
    CHECK(WIFSIGNALED(status));
    CHECK(WTERMSIG(status) == SIGKILL);

    errno = 0;
    CHECK(waitpid(child, &status, WNOHANG) == -1);
    CHECK(errno == ECHILD);
    return 0;
}

int
main(void)
{
    CHECK(test_exec_cleanup_status_requires_both_operations() == 0);
    CHECK(test_waitpid_retries_eintr() == 0);
    CHECK(test_waitpid_eintr_retries_are_bounded() == 0);
    CHECK(test_invalid_arguments_fail() == 0);
    CHECK(test_waitpid_error_is_preserved() == 0);
    CHECK(test_real_exec_failure_child_is_reaped() == 0);
    CHECK(test_sigchld_mask_blocks_and_restores_exact_caller_state() == 0);
    CHECK(test_terminate_and_reap_requires_sigchld_blocked_by_caller() == 0);
    CHECK(test_terminate_and_reap_retries_kill_and_wait_interruptions() == 0);
    CHECK(test_terminate_and_reap_treats_esrch_and_echild_as_already_gone() == 0);
    CHECK(test_terminate_and_reap_does_not_block_after_kill_error() == 0);
    CHECK(test_waitpid_error_after_sigkill_is_reported() == 0);
    CHECK(test_terminate_and_reap_bounds_persistent_kill_eintr() == 0);
    CHECK(test_real_running_child_is_terminated_and_reaped() == 0);
    puts("USB printer failed-exec child reap policy: PASS");
    return 0;
}
