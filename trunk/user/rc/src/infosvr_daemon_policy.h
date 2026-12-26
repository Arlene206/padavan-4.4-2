#ifndef INFOSVR_DAEMON_POLICY_H
#define INFOSVR_DAEMON_POLICY_H

#include <errno.h>
#include "process_inventory.h"

/*
 * The stop command is diagnostic once a complete inventory confirms absence.
 * A failed signal/wait operation must not strand an already-exited daemon.
 */
static inline int
infosvr_restart_can_start(int stop_status, enum process_presence process_state)
{
	(void)stop_status;
	return process_state == PROCESS_PRESENCE_ABSENT;
}


#define INFOSVR_START_INITIAL_WAIT_SECONDS 1
#define INFOSVR_START_RETRY_WAIT_SECONDS 1
#define INFOSVR_START_PROBE_ATTEMPTS 4

/* eval() observes the daemonizing parent; verify that the detached child lives. */
static inline int
infosvr_start_postcondition(int launch_status,
			    enum process_presence process_state)
{
	if (launch_status != 0)
		return -1;
	return process_state == PROCESS_PRESENCE_RUNNING ? 0 : -1;
}


enum infosvr_start_probe_decision { INFOSVR_START_PROBE_ABORT=-1, INFOSVR_START_PROBE_RETRY=0, INFOSVR_START_PROBE_READY=1 };
static inline enum infosvr_start_probe_decision
infosvr_start_probe_decide(int launch_status, enum process_presence state, int scan_error)
{
	if (launch_status != 0) { errno = EIO; return INFOSVR_START_PROBE_ABORT; }
	if (infosvr_start_postcondition(launch_status, state) == 0) return INFOSVR_START_PROBE_READY;
	if (state == PROCESS_PRESENCE_ABSENT || (state == PROCESS_PRESENCE_UNKNOWN && scan_error == EAGAIN))
		return INFOSVR_START_PROBE_RETRY;
	errno = state == PROCESS_PRESENCE_UNKNOWN && scan_error > 0 ? scan_error : EIO;
	return INFOSVR_START_PROBE_ABORT;
}

#endif
