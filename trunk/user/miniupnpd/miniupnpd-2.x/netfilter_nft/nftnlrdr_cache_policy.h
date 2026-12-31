#ifndef MINIUPNPD_NFTNL_CACHE_POLICY_H
#define MINIUPNPD_NFTNL_CACHE_POLICY_H

#include <errno.h>
#include <stddef.h>

/*
 * Cache consumers walk pointer arrays until a NULL sentinel. Reserve one
 * element beyond the advertised entry count and reject allocation overflow.
 */
static inline int
miniupnpd_nft_cache_slots(size_t entries, size_t element_size,
                          size_t *slots_out)
{
	size_t maximum_slots;

	if (!slots_out || element_size == 0) {
		errno = EINVAL;
		return -1;
	}
	maximum_slots = ((size_t)-1) / element_size;
	if (entries >= maximum_slots) {
		errno = EOVERFLOW;
		return -1;
	}
	*slots_out = entries + 1;
	return 0;
}

/*
 * Publish a cache snapshot only after both independently allocated views
 * have succeeded. A zero-entry view is represented by success plus NULL.
 */
static inline int
miniupnpd_nft_cache_refresh_ready(int peer_status, int redirect_status)
{
	return peer_status == 0 && redirect_status == 0;
}

/* Retry only interrupted netlink dumps, and only within a bounded budget. */
static inline int
miniupnpd_nft_dump_should_retry(int error_code, unsigned int retries,
                                unsigned int max_retries)
{
	return error_code == EINTR && retries < max_retries;
}

/*
 * Preserve a specific callback/backend error, using a deterministic fallback
 * when a failing library call does not populate errno.
 */
static inline int
miniupnpd_nft_refresh_error_code(int actual_errno, int fallback_errno)
{
	if (actual_errno != 0)
		return actual_errno;
	if (fallback_errno != 0)
		return fallback_errno;
	return EIO;
}

#endif /* MINIUPNPD_NFTNL_CACHE_POLICY_H */
