#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <sys/types.h>

#include "vsf_ptrace_wait_policy.h"

static void
test_echild_forgets_child_identity_before_cleanup(void)
{
  pid_t tracked_pid = (pid_t) 24680;

  assert(vsf_ptrace_wait_error_forgets_child(-1, ECHILD, &tracked_pid));
  assert(tracked_pid == (pid_t) -1);
}

static void
test_non_echild_errors_preserve_child_identity(void)
{
  pid_t tracked_pid = (pid_t) 24680;

  assert(!vsf_ptrace_wait_error_forgets_child(-1, EIO, &tracked_pid));
  assert(tracked_pid == (pid_t) 24680);
  assert(!vsf_ptrace_wait_error_forgets_child(-1, EINTR, &tracked_pid));
  assert(tracked_pid == (pid_t) 24680);
}

static void
test_successful_wait_does_not_discard_child_identity(void)
{
  pid_t tracked_pid = (pid_t) 24680;

  assert(!vsf_ptrace_wait_error_forgets_child(
      (int) tracked_pid, ECHILD, &tracked_pid));
  assert(tracked_pid == (pid_t) 24680);
}

static void
test_missing_identity_pointer_fails_closed(void)
{
  assert(!vsf_ptrace_wait_error_forgets_child(-1, ECHILD, NULL));
}

static void
test_reaped_exit_status_forgets_child_identity_before_cleanup(void)
{
  pid_t tracked_pid = (pid_t) 24680;
  int exited_status = 0;

  assert(WIFEXITED(exited_status));
  assert(vsf_ptrace_wait_status_forgets_child(
      (int) tracked_pid, exited_status, &tracked_pid));
  assert(tracked_pid == (pid_t) -1);
}

static void
test_reaped_signal_status_forgets_child_identity_before_cleanup(void)
{
  pid_t tracked_pid = (pid_t) 24680;
  int signaled_status = SIGKILL;

  assert(WIFSIGNALED(signaled_status));
  assert(vsf_ptrace_wait_status_forgets_child(
      (int) tracked_pid, signaled_status, &tracked_pid));
  assert(tracked_pid == (pid_t) -1);
}

static void
test_ptrace_stop_and_unmatched_pid_preserve_child_identity(void)
{
  pid_t tracked_pid = (pid_t) 24680;
  int stopped_status = (SIGSTOP << 8) | 0x7f;

  assert(WIFSTOPPED(stopped_status));
  assert(!vsf_ptrace_wait_status_forgets_child(
      (int) tracked_pid, stopped_status, &tracked_pid));
  assert(tracked_pid == (pid_t) 24680);
  assert(!vsf_ptrace_wait_status_forgets_child(
      (int) tracked_pid + 1, 0, &tracked_pid));
  assert(tracked_pid == (pid_t) 24680);
  assert(!vsf_ptrace_wait_status_forgets_child(
      (int) tracked_pid, 0, NULL));
}

int
main(void)
{
  test_echild_forgets_child_identity_before_cleanup();
  test_non_echild_errors_preserve_child_identity();
  test_successful_wait_does_not_discard_child_identity();
  test_missing_identity_pointer_fails_closed();
  test_reaped_exit_status_forgets_child_identity_before_cleanup();
  test_reaped_signal_status_forgets_child_identity_before_cleanup();
  test_ptrace_stop_and_unmatched_pid_preserve_child_identity();
  puts("VSFTPD ptrace PID ownership regression: PASS");
  return 0;
}
