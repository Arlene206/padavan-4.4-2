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

static inline int
inicd_start_should_retry(enum process_presence presence, unsigned int attempt)
{
	return presence == PROCESS_PRESENCE_ABSENT &&
		attempt < INICD_START_PROBE_ATTEMPTS - 1U;
}

#endif /* PADAVAN_INICD_START_POLICY_H */
