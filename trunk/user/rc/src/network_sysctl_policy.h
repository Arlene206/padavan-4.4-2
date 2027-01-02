#ifndef RC_NETWORK_SYSCTL_POLICY_H
#define RC_NETWORK_SYSCTL_POLICY_H
#include <errno.h>
#include <limits.h>
#include <stdlib.h>

/* Attempt every independent setting and preserve the first failure. */
typedef int (*rc_network_sysctl_operation_fn)(void *context, unsigned int operation);
static inline int
rc_network_sysctl_apply(unsigned int operation_count,
			rc_network_sysctl_operation_fn operation, void *context)
{
	unsigned int i;
	int first_status = 0;
	int first_errno = 0;
	if (operation_count == 0)
		return 0;
	if (!operation)
		return EINVAL;
	for (i = 0; i < operation_count; ++i) {
		int status, operation_errno;

		/* Capture each callback's errno before attempting the next write. */
		errno = 0;
		status = operation(context, i);
		operation_errno = errno;
		if (first_status == 0 && status != 0) {
			first_status = status;
			if (status > 0)
				first_errno = status;
			else if (status == -1)
				first_errno = operation_errno > 0 ? operation_errno : EIO;
			else if (status == INT_MIN)
				first_errno = EIO;
			else
				first_errno = -status;
		}
	}
	/* Preserve errno paired with the first failure, even after later callbacks. */
	if (first_status != 0)
		errno = first_errno;
	return first_status;
}

/*
 * Resolve the legacy IGMP/MLD value domains only after both checked NVRAM
 * reads have succeeded. Read errors must not be converted to sysctl defaults.
 */
static inline int
rc_network_sysctl_multicast_values_resolve(int igmp_read_status,
					   int igmp_value,
					   int mld_read_status,
					   int mld_value,
					   int *effective_igmp,
					   int *effective_mld)
{
	if (!effective_igmp || !effective_mld)
		return EINVAL;
	*effective_igmp = 0;
	*effective_mld = 0;
	if (igmp_read_status != 0)
		return igmp_read_status > 0 ? igmp_read_status : EIO;
	if (mld_read_status != 0)
		return mld_read_status > 0 ? mld_read_status : EIO;

	*effective_igmp = (igmp_value >= 0 && igmp_value <= 2) ?
		igmp_value : 2;
	*effective_mld = (mld_value >= 0 && mld_value <= 1) ?
		mld_value : 0;
	return 0;
}


/* An explicitly enabled SYN-cookie setting is a WAN admission prerequisite. */
static inline int
rc_network_sysctl_tcp_syncookies_allows_wan(int syncookies_required,
					     int syncookies_write_status)
{
	return !syncookies_required || syncookies_write_status == 0;
}


/* Preserve the legacy missing-key default, but never treat backend errors as disabled. */
static inline int
rc_network_sysctl_parse_syncookies_status(int read_result, int read_errno,
					  const char *value, int *enabled)
{
	if (!enabled)
		return EINVAL;
	if (read_result < 0)
		return read_errno > 0 ? read_errno : EIO;
	if (read_result > 1 || (read_result == 1 && !value))
		return EIO;

	if (read_result == 0) {
		*enabled = 0;
		return 0;
	}

	/* strtol() otherwise accepts leading whitespace and an optional sign. */
	if (value[0] < '0' || value[0] > '9')
		return EINVAL;

	{
		char *end;
		long parsed_value;

		errno = 0;
		parsed_value = strtol(value, &end, 10);
		if (errno == ERANGE)
			return ERANGE;
		if (end == value || *end != '\0' ||
		    (parsed_value != 0 && parsed_value != 1))
			return EINVAL;
		*enabled = (int)parsed_value;
	}
	return 0;
}

#endif /* RC_NETWORK_SYSCTL_POLICY_H */
