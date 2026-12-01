#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "vsf_sysutil_io_retry_policy.h"

static void
test_eight_consecutive_interruptions_are_retried_only(void)
{
  unsigned int retries = 0;
  unsigned int i;

  for (i = 0; i < VSF_SYSUTIL_IO_MAX_EINTR_RETRIES; ++i)
    assert(vsf_sysutil_io_retry_decision(-1, EINTR, &retries));
  assert(retries == VSF_SYSUTIL_IO_MAX_EINTR_RETRIES);
  assert(!vsf_sysutil_io_retry_decision(-1, EINTR, &retries));
  assert(retries == VSF_SYSUTIL_IO_MAX_EINTR_RETRIES);
}

static void
test_progress_resets_the_next_retry_streak(void)
{
  unsigned int retries = 0;
  unsigned int i;

  for (i = 0; i < VSF_SYSUTIL_IO_MAX_EINTR_RETRIES; ++i)
    assert(vsf_sysutil_io_retry_decision(-1, EINTR, &retries));
  assert(!vsf_sysutil_io_retry_decision(1, EINTR, &retries));
  assert(retries == 0);
  for (i = 0; i < VSF_SYSUTIL_IO_MAX_EINTR_RETRIES; ++i)
    assert(vsf_sysutil_io_retry_decision(-1, EINTR, &retries));
  assert(!vsf_sysutil_io_retry_decision(-1, EINTR, &retries));
}

static void
test_other_errors_and_invalid_counter_fail_without_retry(void)
{
  unsigned int retries = 0;
  assert(!vsf_sysutil_io_retry_decision(-1, EIO, &retries));
  assert(retries == 0);
  assert(!vsf_sysutil_io_retry_decision(-1, EINTR, NULL));
}

static void
test_enum_interruption_retry_budget_is_bounded(void)
{
  unsigned int retries = 0;
  unsigned int i;

  for (i = 0; i < VSF_SYSUTIL_IO_MAX_EINTR_RETRIES; ++i)
    assert(vsf_sysutil_io_retry_interrupted(&retries));
  assert(retries == VSF_SYSUTIL_IO_MAX_EINTR_RETRIES);
  assert(!vsf_sysutil_io_retry_interrupted(&retries));
  assert(retries == VSF_SYSUTIL_IO_MAX_EINTR_RETRIES);
  assert(!vsf_sysutil_io_retry_interrupted(NULL));
}

int
main(void)
{
  test_eight_consecutive_interruptions_are_retried_only();
  test_progress_resets_the_next_retry_streak();
  test_other_errors_and_invalid_counter_fail_without_retry();
  test_enum_interruption_retry_budget_is_bounded();
  puts("VSFTPD bounded EINTR I/O retry policy: PASS");
  return 0;
}
