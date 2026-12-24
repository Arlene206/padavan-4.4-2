#ifndef MINIUPNPD_NATPMP_POLICY_H
#define MINIUPNPD_NATPMP_POLICY_H

#include <errno.h>
#include <time.h>

#include "miniupnpd_lease_time_policy.h"

/*
 * A NAT-PMP retry may find a mapping created by another control protocol.
 * Report its actual remaining lease, capped at the lifetime requested by the
 * retrying client. A permanent mapping (expiry zero) has no finite lease to
 * cap against and retains the requested lifetime.
 */
static inline int
miniupnpd_natpmp_existing_mapping_lifetime_at(
	unsigned int requested_lifetime, unsigned int expiry, time_t now,
	unsigned int *response_lifetime)
{
	unsigned int remaining;

	if (response_lifetime == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (expiry == 0) {
		*response_lifetime = requested_lifetime;
		return 0;
	}
	if (miniupnpd_lease_remaining_from_time(now, expiry, &remaining) != 0)
		return -1;
	if (remaining == 0) {
		errno = ENOENT;
		return -1;
	}
	*response_lifetime = remaining < requested_lifetime
	                     ? remaining : requested_lifetime;
	return 0;
}

/* Wall-clock wrapper used by the NAT-PMP request path. */
static inline int
miniupnpd_natpmp_existing_mapping_lifetime(
	unsigned int requested_lifetime, unsigned int expiry,
	unsigned int *response_lifetime)
{
	time_t now;

	if (expiry == 0)
		return miniupnpd_natpmp_existing_mapping_lifetime_at(
			requested_lifetime, expiry, (time_t)0, response_lifetime);
	errno = 0;
	now = time(NULL);
	return miniupnpd_natpmp_existing_mapping_lifetime_at(
		requested_lifetime, expiry, now, response_lifetime);
}

#endif /* MINIUPNPD_NATPMP_POLICY_H */
