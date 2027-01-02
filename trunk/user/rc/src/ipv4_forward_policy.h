#ifndef RC_IPV4_FORWARD_POLICY_H
#define RC_IPV4_FORWARD_POLICY_H
#include <errno.h>
#include <limits.h>

typedef int (*rc_ipv4_forward_write_fn)(void *context, int enabled);

/*
 * Preserve errno-style writer results and decode negative status conventions.
 * Raw -1 carries errno; values below -1 encode -errno.
 */
static inline int
rc_ipv4_forward_apply(int enabled, rc_ipv4_forward_write_fn write_fn,
		      void *context)
{
	int status, operation_errno;

	if (!write_fn)
		return EINVAL;

	errno = 0;
	status = write_fn(context, enabled ? 1 : 0);
	operation_errno = errno;
	if (status == 0)
		return 0;
	if (status > 0)
		return status;
	if (status == -1)
		return operation_errno > 0 ? operation_errno : EIO;
	if (status == INT_MIN)
		return EIO;
	return -status;
}
#endif
