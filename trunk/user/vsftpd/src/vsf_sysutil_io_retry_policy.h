#ifndef VSF_SYSUTIL_IO_RETRY_POLICY_H
#define VSF_SYSUTIL_IO_RETRY_POLICY_H

#include <errno.h>

#define VSF_SYSUTIL_IO_MAX_EINTR_RETRIES 8U

/* Bound one uninterrupted syscall retry streak; any progress starts afresh. */
static inline int
vsf_sysutil_io_retry_decision(int syscall_result, int error_number,
                              unsigned int *retry_count)
{
  if (!retry_count)
    return 0;
  if (syscall_result >= 0)
  {
    *retry_count = 0;
    return 0;
  }
  if (error_number != EINTR ||
      *retry_count >= VSF_SYSUTIL_IO_MAX_EINTR_RETRIES)
    return 0;
  ++*retry_count;
  return 1;
}

/* Retry an interrupted API whose error is surfaced as a separate enum. */
static inline int
vsf_sysutil_io_retry_interrupted(unsigned int *retry_count)
{
  if (!retry_count ||
      *retry_count >= VSF_SYSUTIL_IO_MAX_EINTR_RETRIES)
    return 0;
  ++*retry_count;
  return 1;
}

#endif /* VSF_SYSUTIL_IO_RETRY_POLICY_H */
