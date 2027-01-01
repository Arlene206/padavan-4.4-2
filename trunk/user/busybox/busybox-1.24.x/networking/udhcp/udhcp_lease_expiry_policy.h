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

/*
 * Build an absolute lease deadline without wrapping the 32-bit on-disk/in-memory
 * epoch representation. On failure, leave the caller's output untouched.
 */
static inline int
udhcp_lease_deadline_from_now(uint32_t duration, int64_t now, uint32_t *deadline)
{
    uint32_t base;

    if (!deadline || now < 0 || (uint64_t)now > UINT32_MAX)
        return 0;

    base = (uint32_t)now;
    if (duration > UINT32_MAX - base)
        return 0;

    *deadline = base + duration;
    return 1;
}

#endif /* UDHCP_LEASE_EXPIRY_POLICY_H */
