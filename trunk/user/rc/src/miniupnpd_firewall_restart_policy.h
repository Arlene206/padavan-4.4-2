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

/*
 * UPnP must only run while current AP/router mode is positively verified as
 * router mode. The immutable boot authorization is insufficient after a
 * runtime mode transition or an NVRAM read failure.
 */
static inline int
miniupnpd_runtime_mode_authorization_status(int mode_read_status,
                                             int is_ap_mode)
{
	if (mode_read_status != 0)
		return mode_read_status > 0 ? mode_read_status : EIO;
	if (is_ap_mode == 1)
		return EPERM;
	if (is_ap_mode != 0)
		return EINVAL;
	return 0;
}

#endif /* MINIUPNPD_FIREWALL_RESTART_POLICY_H */
