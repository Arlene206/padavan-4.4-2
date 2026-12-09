#ifndef MINIUPNPD_LEASE_TIME_POLICY_H
#define MINIUPNPD_LEASE_TIME_POLICY_H

#include <errno.h>
#include <limits.h>
#include <time.h>

static inline int
miniupnpd_lease_time_is_valid(time_t value)
{
	return value != (time_t)-1;
}

/* Convert a lease duration to the unsigned 32-bit backend expiry format. */
static inline int
miniupnpd_lease_expiry_from_time(time_t now, unsigned int duration,
                                 unsigned int *expiry)
{
	unsigned long long now_value;

	if (expiry == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (duration == 0) {
		*expiry = 0;
		return 0;
	}
	if (!miniupnpd_lease_time_is_valid(now)) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}
	now_value = (unsigned long long)now;
	if (now_value > (unsigned long long)UINT_MAX ||
	    (unsigned long long)duration >
	    (unsigned long long)UINT_MAX - now_value) {
		errno = ERANGE;
		return -1;
	}
	*expiry = (unsigned int)(now_value + duration);
	return 0;
}

/* Never translate a failed clock read into UPnP's permanent-lease value 0. */
static inline int
miniupnpd_lease_remaining_from_time(time_t now, unsigned int expiry,
                                    unsigned int *remaining)
{
	unsigned long long now_value;

	if (remaining == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (expiry == 0) {
		*remaining = 0;
		return 0;
	}
	if (!miniupnpd_lease_time_is_valid(now)) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}
	now_value = (unsigned long long)now;
	if (now_value > (unsigned long long)UINT_MAX) {
		errno = ERANGE;
		return -1;
	}
	*remaining = expiry > (unsigned int)now_value
	             ? expiry - (unsigned int)now_value : 0;
	return 0;
}

#endif /* MINIUPNPD_LEASE_TIME_POLICY_H */
