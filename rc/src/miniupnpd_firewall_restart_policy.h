#ifndef MINIUPNPD_FIREWALL_RESTART_POLICY_H
#define MINIUPNPD_FIREWALL_RESTART_POLICY_H

#include <errno.h>
#include "process_inventory.h"

/*
 * A firewall restore flushes MiniUPnP's dynamic NAT chains. Do not start that
 * transaction unless procfs positively establishes daemon presence/absence.
 */
static inline int
miniupnpd_firewall_restart_preflight_status(enum process_presence state,
                                             int scan_error)
{
	if (state == PROCESS_PRESENCE_ABSENT ||
	    state == PROCESS_PRESENCE_RUNNING)
		return 0;
	if (state == PROCESS_PRESENCE_UNKNOWN)
		return scan_error > 0 ? scan_error : EIO;
	return EINVAL;
}

#endif /* MINIUPNPD_FIREWALL_RESTART_POLICY_H */
