#define _GNU_SOURCE 1
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

#include "vsf_sysutil_close_policy.h"

static void
test_linux_close_eintr_does_not_retry_reused_descriptor(void)
{
  int original_fd, replacement_fd;

  original_fd = open("/dev/null", O_RDONLY | O_CLOEXEC);
  assert(original_fd >= 0);

  /* Emulate Linux close(2): the original descriptor is released first. */
  assert(close(original_fd) == 0);
  replacement_fd = open("/dev/null", O_RDONLY | O_CLOEXEC);
  assert(replacement_fd >= 0);
  if (replacement_fd != original_fd)
  {
    assert(dup2(replacement_fd, original_fd) == original_fd);
    assert(close(replacement_fd) == 0);
    replacement_fd = original_fd;
  }

  /* EINTR is terminal, so a caller must not retry against the new owner. */
  assert(vsf_sysutil_close_is_terminal(-1, EINTR));
  assert(fcntl(replacement_fd, F_GETFD) >= 0);
  assert(close(replacement_fd) == 0);
}

static void
test_only_success_and_linux_eintr_are_terminal(void)
{
  assert(vsf_sysutil_close_is_terminal(0, 0));
  assert(vsf_sysutil_close_is_terminal(0, EIO));
  assert(vsf_sysutil_close_is_terminal(-1, EINTR));
  assert(!vsf_sysutil_close_is_terminal(-1, EBADF));
  assert(!vsf_sysutil_close_is_terminal(-1, EIO));
  assert(!vsf_sysutil_close_is_terminal(1, EINTR));
}

int
main(void)
{
  test_only_success_and_linux_eintr_are_terminal();
  test_linux_close_eintr_does_not_retry_reused_descriptor();
  puts("VSFTPD Linux close(EINTR) descriptor-reuse regression: PASS");
  return 0;
}
