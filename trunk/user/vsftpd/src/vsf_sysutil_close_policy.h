#ifndef VSF_SYSUTIL_CLOSE_POLICY_H
#define VSF_SYSUTIL_CLOSE_POLICY_H

#include <errno.h>

/*
 * On Linux, close(2) releases the descriptor before it can report EINTR.
 * Treat that result as terminal: retrying may close a descriptor that another
 * operation has since reused. Other close errors remain failures.
 */
static inline int
vsf_sysutil_close_is_terminal(int close_result, int close_error)
{
  return close_result == 0 ||
         (close_result < 0 && close_error == EINTR);
}

#endif /* VSF_SYSUTIL_CLOSE_POLICY_H */
