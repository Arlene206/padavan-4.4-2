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

int
main(void)
{
  test_echild_forgets_child_identity_before_cleanup();
  test_non_echild_errors_preserve_child_identity();
  test_successful_wait_does_not_discard_child_identity();
  test_missing_identity_pointer_fails_closed();
  puts("VSFTPD ptrace ECHILD PID ownership regression: PASS");
  return 0;
}
