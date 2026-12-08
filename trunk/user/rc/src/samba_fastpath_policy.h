#ifndef PADAVAN_SAMBA_FASTPATH_POLICY_H
#define PADAVAN_SAMBA_FASTPATH_POLICY_H

#include <errno.h>

#include "process_inventory.h"

/* Hardware SMB acceleration is valid only while smbd is verified RUNNING. */
static inline int
samba_fastpath_should_enable(int configured,
			    enum process_presence smbd_presence)
{
	return configured == 1 && smbd_presence == PROCESS_PRESENCE_RUNNING;
}

/* A failed/malformed NVRAM selector must never masquerade as "disabled". */
static inline int
samba_fastpath_selector_status(int read_status, int value, int *configured)
{
	if (!configured)
		return EINVAL;
	if (read_status != 0)
		return read_status > 0 ? read_status : EIO;
	if (value != 0 && value != 1)
		return EINVAL;
	*configured = value;
	return 0;
}

/* Preserve the sysfs write errno; ENOENT means no optional hook on this target. */
static inline int
samba_fastpath_config_status(int write_status)
{
	if (write_status == 0 || write_status == ENOENT)
		return 0;
	return write_status > 0 ? write_status : EIO;
}

/*
 * Process inventory UNKNOWN must not masquerade as a confirmed no-daemon
 * state. Preserve its scanner error so service callers can retry/fail closed.
 */
static inline int
samba_fastpath_presence_status(enum process_presence presence, int scan_error)
{
	switch (presence) {
	case PROCESS_PRESENCE_RUNNING:
	case PROCESS_PRESENCE_ABSENT:
		return 0;
	case PROCESS_PRESENCE_UNKNOWN:
		return scan_error > 0 ? scan_error : EIO;
	default:
		return EINVAL;
	}
}

/*
 * EADDRNOTAVAIL means the bridge has no configured IPv4 address; socket,
 * ioctl, and descriptor failures are real probe errors, not "disabled".
 */
static inline int
samba_fastpath_address_status(int lookup_status, int address_is_available,
			     int *available)
{
	if (!available)
		return EINVAL;
	*available = 0;
	if (lookup_status == EADDRNOTAVAIL)
		return 0;
	if (lookup_status != 0)
		return lookup_status > 0 ? lookup_status : EIO;
	if (address_is_available != 0 && address_is_available != 1)
		return EINVAL;
	*available = address_is_available;
	return 0;
}

/* A daemon stop is not complete while stale SMB acceleration remains set. */
static inline int
samba_fastpath_stop_result(int daemon_stop_status, int fastpath_write_status)
{
	if (daemon_stop_status != 0)
		return daemon_stop_status;
	/* ENOENT means this target has no optional SMB fastpath proc hook. */
	return fastpath_write_status == 0 || fastpath_write_status == ENOENT ?
		0 : -1;
}

#endif /* PADAVAN_SAMBA_FASTPATH_POLICY_H */
