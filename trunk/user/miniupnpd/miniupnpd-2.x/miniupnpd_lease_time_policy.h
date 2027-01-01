#ifndef MINIUPNPD_LEASE_TIME_POLICY_H
#define MINIUPNPD_LEASE_TIME_POLICY_H

#include <errno.h>
#include <limits.h>
#include <time.h>

/* Lease expiry fields are unsigned 32-bit epoch seconds in all backends. */
static inline int
miniupnpd_lease_time_to_uint(time_t value, unsigned int *seconds)
{
	unsigned long long wide_value;

	if (seconds == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (value == (time_t)-1) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}
	wide_value = (unsigned long long)value;
	if (wide_value > (unsigned long long)UINT_MAX) {
		errno = ERANGE;
		return -1;
	}
	*seconds = (unsigned int)wide_value;
	return 0;
}

/* Convert a lease duration to the unsigned 32-bit backend expiry format. */
static inline int
miniupnpd_lease_expiry_from_time(time_t now, unsigned int duration,
                                 unsigned int *expiry)
{
	unsigned int now_seconds;

	if (expiry == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (duration == 0) {
		*expiry = 0;
		return 0;
	}
	if (miniupnpd_lease_time_to_uint(now, &now_seconds) != 0)
		return -1;
	if (duration > UINT_MAX - now_seconds) {
		errno = ERANGE;
		return -1;
	}
	*expiry = now_seconds + duration;
	return 0;
}

/* Never translate a failed clock read into UPnP's permanent-lease value 0. */
static inline int
miniupnpd_lease_remaining_from_time(time_t now, unsigned int expiry,
                                    unsigned int *remaining)
{
	unsigned int now_seconds;

	if (remaining == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (expiry == 0) {
		*remaining = 0;
		return 0;
	}
	if (miniupnpd_lease_time_to_uint(now, &now_seconds) != 0)
		return -1;
	*remaining = expiry > now_seconds ? expiry - now_seconds : 0;
	return 0;
}

/*
 * Read the wall clock and build a backend expiry timestamp. A zero duration
 * keeps the established permanent-lease sentinel and does not need the clock.
 */
static inline int
miniupnpd_lease_expiry_now(unsigned int duration, unsigned int *expiry)
{
	time_t now;

	if (expiry == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (duration == 0) {
		*expiry = 0;
		return 0;
	}
	errno = 0;
	now = time(NULL);
	return miniupnpd_lease_expiry_from_time(now, duration, expiry);
}

/* Read the wall clock before returning a finite remaining lease. */
static inline int
miniupnpd_lease_remaining_now(unsigned int expiry, unsigned int *remaining)
{
	time_t now;

	if (remaining == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (expiry == 0) {
		*remaining = 0;
		return 0;
	}
	errno = 0;
	now = time(NULL);
	return miniupnpd_lease_remaining_from_time(now, expiry, remaining);
}

#endif /* MINIUPNPD_LEASE_TIME_POLICY_H */
