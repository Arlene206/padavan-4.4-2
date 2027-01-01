#ifndef WSD_SIGNAL_WAIT_POLICY_H
#define WSD_SIGNAL_WAIT_POLICY_H

#include <errno.h>
#include <sys/time.h>

/* Periodic wakeup closes the flag-check to select() blocking race. */
#define WSD_SIGNAL_WAIT_TIMEOUT_SECONDS 1

static inline int
wsd_signal_wait_timeout_reset(struct timeval *timeout)
{
	if (!timeout) {
		errno = EINVAL;
		return -1;
	}
	timeout->tv_sec = WSD_SIGNAL_WAIT_TIMEOUT_SECONDS;
	timeout->tv_usec = 0;
	return 0;
}

#endif /* WSD_SIGNAL_WAIT_POLICY_H */
