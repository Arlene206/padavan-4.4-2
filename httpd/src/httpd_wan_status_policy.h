/* SPDX-License-Identifier: GPL-2.0 */
#ifndef HTTPD_WAN_STATUS_POLICY_H
#define HTTPD_WAN_STATUS_POLICY_H

#include <process_inventory.h>

/* Keep the legacy PPP status values stable and reserve 10 for UNKNOWN. */
#define HTTPD_WAN_PPP_STATUS_WAIT     6
#define HTTPD_WAN_PPP_STATUS_INACTIVE 7
#define HTTPD_WAN_PPP_STATUS_UNKNOWN 10

/*
 * pids() intentionally treats an incomplete inventory as present for
 * fail-closed service guards. A status display must preserve the distinction:
 * RUNNING is waiting for a PPP address, ABSENT is inactive, and UNKNOWN must
 * not be presented as either state.
 */
static inline int
httpd_wan_ppp_status(enum process_presence presence)
{
	switch (presence) {
	case PROCESS_PRESENCE_RUNNING:
		return HTTPD_WAN_PPP_STATUS_WAIT;
	case PROCESS_PRESENCE_ABSENT:
		return HTTPD_WAN_PPP_STATUS_INACTIVE;
	case PROCESS_PRESENCE_UNKNOWN:
	default:
		return HTTPD_WAN_PPP_STATUS_UNKNOWN;
	}
}

#endif /* HTTPD_WAN_STATUS_POLICY_H */
