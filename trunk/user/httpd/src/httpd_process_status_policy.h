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

#endif /* HTTPD_PROCESS_STATUS_POLICY_H */
