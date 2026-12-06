/* SPDX-License-Identifier: GPL-2.0 */
#ifndef DHCP6C_DUID_HWID_POLICY_H
#define DHCP6C_DUID_HWID_POLICY_H

#include <errno.h>
#include <sys/types.h>

/*
 * A DUID-LL/LLT must contain a usable link-layer address. Treat an empty
 * interface inventory as ENODEV, and preserve a real acquisition error.
 */
static inline int
dhcp6c_duid_hwid_status(ssize_t length, int saved_errno)
{
	if (length > 0)
		return 0;
	if (length == 0)
		return ENODEV;
	return saved_errno > 0 ? saved_errno : EIO;
}

/*
 * Walking SIOCGIFCONF results races interface removal and includes interface
 * types that do not implement SIOCGIFHWADDR. Ignore those expected misses,
 * but retain the first hard failure if no usable link-layer address exists.
 */
static inline int
dhcp6c_duid_hwid_probe_errno(int first_errno, int probe_errno)
{
	if (probe_errno == ENODEV || probe_errno == ENXIO ||
	    probe_errno == EOPNOTSUPP || probe_errno == ENOTTY)
		return first_errno;
	if (first_errno > 0)
		return first_errno;
	return probe_errno > 0 ? probe_errno : EIO;
}


/*
 * SIOCGIFHWADDR is a read-only query. Retry an interrupted ioctl, but bound
 * retries per interface so repeated signals cannot stall DHCPv6 startup.
 */
#define DHCP6C_DUID_HWID_MAX_RETRIES 4U

static inline int
dhcp6c_duid_hwid_probe_should_retry(int probe_errno,
                                    unsigned int *retry_count)
{
	if (probe_errno != EINTR || retry_count == NULL ||
	    *retry_count >= DHCP6C_DUID_HWID_MAX_RETRIES)
		return 0;

	++*retry_count;
	return 1;
}

#endif /* DHCP6C_DUID_HWID_POLICY_H */
