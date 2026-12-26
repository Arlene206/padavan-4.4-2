/* SPDX-License-Identifier: GPL-2.0 */
#ifndef RAETH_LRO_RELINQUISH_POLICY_H
#define RAETH_LRO_RELINQUISH_POLICY_H

/*
 * The hardware relinquish handshake normally completes well below the
 * maximum 10 ms LRO aggregation interval. Allow 100 ms for slower silicon
 * revisions and fail startup rather than spinning forever.
 */
#define RAETH_LRO_RELINQUISH_TIMEOUT_NS 100000000ULL
#define RAETH_LRO_RELINQUISH_POLL_MIN_US 100U
#define RAETH_LRO_RELINQUISH_POLL_MAX_US 200U

static inline int
raeth_lro_relinquish_ready(unsigned int status, unsigned int mask)
{
	return (status & mask) == 0U;
}

static inline int
raeth_lro_relinquish_timed_out(unsigned long long start_ns,
			       unsigned long long now_ns)
{
	/* Unsigned subtraction remains correct across monotonic counter wrap. */
	return now_ns - start_ns >= RAETH_LRO_RELINQUISH_TIMEOUT_NS;
}

#endif /* RAETH_LRO_RELINQUISH_POLICY_H */
