/* SPDX-License-Identifier: GPL-2.0 */
#ifndef UDHCP_LEASE_EXPIRY_POLICY_H
#define UDHCP_LEASE_EXPIRY_POLICY_H

#include <stdint.h>

/*
 * udhcp stores lease deadlines as uint32_t seconds since the epoch.
 * Equality is expired: the address is reclaimable at its deadline.
 * A failed/unrepresentable time() result must not expire every lease.
 */
static inline int
udhcp_lease_expiry_reached(uint32_t expires, int64_t now)
{
    if (now < 0 || (uint64_t)now > UINT32_MAX)
        return 0;
    return expires <= (uint32_t)now;
}

#endif /* UDHCP_LEASE_EXPIRY_POLICY_H */
