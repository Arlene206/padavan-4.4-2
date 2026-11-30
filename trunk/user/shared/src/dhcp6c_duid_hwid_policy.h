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

#endif /* DHCP6C_DUID_HWID_POLICY_H */
