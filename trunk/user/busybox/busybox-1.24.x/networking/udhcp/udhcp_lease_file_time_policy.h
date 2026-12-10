/* SPDX-License-Identifier: GPL-2.0 */
#ifndef UDHCP_LEASE_FILE_TIME_POLICY_H
#define UDHCP_LEASE_FILE_TIME_POLICY_H

#include <stdint.h>

#define UDHCP_LEASE_FILE_MAX_CLOCK_SKEW (12 * 60 * 60)

/*
 * Lease files store relative lease durations alongside a wall-clock stamp.
 * Accept a bounded future stamp caused by NTP clock correction and treat it
 * as zero elapsed time. Reject larger clock deltas and invalid timestamps.
 */
static inline int
udhcp_lease_file_time_delta_valid(int64_t now, int64_t written_at,
                                  int64_t *time_passed)
{
    if (now < 0 || written_at < 0)
        return 0;

    if (written_at > now) {
        if (written_at - now > UDHCP_LEASE_FILE_MAX_CLOCK_SKEW)
            return 0;
        *time_passed = 0;
        return 1;
    }

    *time_passed = now - written_at;
    return *time_passed <= UDHCP_LEASE_FILE_MAX_CLOCK_SKEW;
}

/*
 * Lease records store absolute uint32 deadlines; persisted remaining durations
 * are signed_leasetime_t values when read back.
 */
static inline int
udhcp_lease_file_clock_is_representable(int64_t now)
{
    return now >= 0 && (uint64_t)now <= UINT32_MAX;
}

static inline uint32_t
udhcp_lease_file_remaining_duration(uint32_t expires, uint32_t now)
{
    uint32_t remaining;

    if (expires <= now)
        return 0;

    remaining = expires - now;
    if (remaining > INT32_MAX)
        remaining = INT32_MAX;
    return remaining;
}

#endif /* UDHCP_LEASE_FILE_TIME_POLICY_H */
