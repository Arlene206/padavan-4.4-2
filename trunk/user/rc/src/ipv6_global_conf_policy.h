#ifndef __IPV6_GLOBAL_CONF_POLICY_H__
#define __IPV6_GLOBAL_CONF_POLICY_H__
#include <errno.h>
#include <limits.h>
#include <stddef.h>

struct rc_ipv6_conf_operation {
	const char *ifname;
	const char *param;
	int value;
};

typedef int (*rc_ipv6_conf_write_fn)(void *, const char *, const char *, int);

/*
 * Normalize both -errno and -1/errno callbacks before a later operation can
 * overwrite errno. Positive status-returning helpers remain authoritative.
 */
static inline int
rc_ipv6_conf_operation_status(int operation_status, int operation_errno)
{
	if (operation_status == 0)
		return 0;
	if (operation_status == INT_MIN)
		return EIO;
	if (operation_status < -1)
		return -operation_status;
	if (operation_status == -1)
		return operation_errno > 0 ? operation_errno : EIO;
	return operation_status;
}

/* Attempt every requested write while retaining the first failure and cause. */
static inline int
rc_ipv6_conf_apply(const struct rc_ipv6_conf_operation *operations,
		   size_t operation_count,
		   rc_ipv6_conf_write_fn write_operation, void *context)
{
	size_t i;
	int first_status = 0;

	if (operation_count == 0) {
		errno = 0;
		return 0;
	}
	if (!operations || !write_operation) {
		errno = EINVAL;
		return EINVAL;
	}
	for (i = 0; i < operation_count; ++i) {
		int operation_status, operation_errno;

		errno = 0;
		operation_status = write_operation(
			context, operations[i].ifname, operations[i].param,
			operations[i].value);
		operation_errno = errno;
		operation_status = rc_ipv6_conf_operation_status(
			operation_status, operation_errno);
		if (first_status == 0 && operation_status != 0)
			first_status = operation_status;
	}
	errno = first_status;
	return first_status;
}
#endif
