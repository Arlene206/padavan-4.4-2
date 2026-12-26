#ifndef LPD_SELECT_ERROR_POLICY_H
#define LPD_SELECT_ERROR_POLICY_H

#include <errno.h>

/* Interrupted waits are retriable; other select failures invalidate the
 * listener loop and must be handled as fatal instead of busy-looped. */
static inline int
lpd_select_error_should_retry(int select_result, int error_number)
{
	return select_result < 0 && error_number == EINTR;
}

#endif /* LPD_SELECT_ERROR_POLICY_H */
