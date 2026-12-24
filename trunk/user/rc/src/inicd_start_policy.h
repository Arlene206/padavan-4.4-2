#ifndef PADAVAN_INICD_START_POLICY_H
#define PADAVAN_INICD_START_POLICY_H

#include <errno.h>
#include <process_inventory.h>

/* The parent command must observe the detached child after full initialization. */
#define INICD_START_PROBE_ATTEMPTS 4U
#define INICD_START_RETRY_WAIT_SECONDS 1U

static inline int
inicd_start_presence_status(enum process_presence presence, int scan_error)
{
	if (presence == PROCESS_PRESENCE_RUNNING)
		return 0;
	if (presence == PROCESS_PRESENCE_ABSENT)
		return EAGAIN;
	return scan_error > 0 ? scan_error : EIO;
}

/*
 * An ABSENT PID-file probe is the expected readiness delay. A transient
 * UNKNOWN/EAGAIN can also occur while procfs or the atomically published PID
 * file changes; retry only that one UNKNOWN cause and keep the same bound.
 */
static inline int
inicd_start_should_retry(enum process_presence presence, int scan_error,
			 unsigned int attempt)
{
	if (attempt >= INICD_START_PROBE_ATTEMPTS - 1U)
		return 0;
	return presence == PROCESS_PRESENCE_ABSENT ||
		(presence == PROCESS_PRESENCE_UNKNOWN && scan_error == EAGAIN);
}

/* Starting a new monitor is safe only after a complete ABSENT inventory. */
static inline int
inicd_start_presence_allows_launch(enum process_presence presence)
{
	return presence == PROCESS_PRESENCE_ABSENT;
}

#endif /* PADAVAN_INICD_START_POLICY_H */
