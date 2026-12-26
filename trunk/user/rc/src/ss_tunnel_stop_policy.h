#ifndef SS_TUNNEL_STOP_POLICY_H
#define SS_TUNNEL_STOP_POLICY_H

#include <errno.h>

#include "process_inventory.h"

/*
 * The legacy launcher is no longer packaged, but an older firmware process
 * can survive an upgrade. A missing helper permits stop success only after
 * a complete inventory confirms that the daemon is absent.
 */
static inline int
ss_tunnel_missing_helper_stop_status(enum process_presence presence,
				     int scan_error)
{
	if (presence == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (presence == PROCESS_PRESENCE_RUNNING)
		return EBUSY;
	if (presence == PROCESS_PRESENCE_UNKNOWN)
		return scan_error > 0 ? scan_error : EIO;
	return EIO;
}

#endif /* SS_TUNNEL_STOP_POLICY_H */
