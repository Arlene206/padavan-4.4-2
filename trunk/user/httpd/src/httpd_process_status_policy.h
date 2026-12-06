/* SPDX-License-Identifier: GPL-2.0 */
#ifndef HTTPD_PROCESS_STATUS_POLICY_H
#define HTTPD_PROCESS_STATUS_POLICY_H

#include <process_inventory.h>

/*
 * WebUI status contract: 1 = confirmed RUNNING, 0 = confirmed ABSENT,
 * -1 = UNKNOWN. The legacy pids() Boolean adapter intentionally maps UNKNOWN
 * to true for fail-closed duplicate-launch guards and is not a status API.
 */
static inline int
httpd_process_status_code(enum process_presence presence)
{
	if (presence == PROCESS_PRESENCE_RUNNING)
		return 1;
	if (presence == PROCESS_PRESENCE_ABSENT)
		return 0;
	return -1;
}

/* Aggregate alternative processes without converting UNKNOWN to RUNNING. */
static inline enum process_presence
httpd_process_presence_any(enum process_presence current,
			   enum process_presence candidate)
{
	if (current == PROCESS_PRESENCE_RUNNING ||
	    candidate == PROCESS_PRESENCE_RUNNING)
		return PROCESS_PRESENCE_RUNNING;
	if (current == PROCESS_PRESENCE_ABSENT &&
	    candidate == PROCESS_PRESENCE_ABSENT)
		return PROCESS_PRESENCE_ABSENT;
	return PROCESS_PRESENCE_UNKNOWN;
}

#endif /* HTTPD_PROCESS_STATUS_POLICY_H */
