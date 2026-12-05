#ifndef PPPOE_RELAY_POLICY_H
#define PPPOE_RELAY_POLICY_H

#include <errno.h>
#include <string.h>
#include "process_inventory.h"
#include "wan_ifname_policy.h"

/*
 * Match the legacy nvram_match("fw_pt_pppoe", "1") result for an absent or
 * different value, but keep backend read failures distinguishable.
 */
static inline int
pppoe_relay_enabled_setting_status(int api_result, int saved_errno,
                                   const char *value, int *enabled)
{
	if (!enabled)
		return EINVAL;
	*enabled = 0;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0)
		return 0;
	if (api_result != 1 || !value)
		return EIO;

	*enabled = (strcmp(value, "1") == 0);
	return 0;
}


/* Resolve the MAN interface without hiding NVRAM backend failures. */
static inline int
pppoe_relay_interface_snapshot_status(int read_status, const char *value,
                                      char *destination, size_t destination_size)
{
	if (!destination || destination_size == 0)
		return EINVAL;
	destination[0] = '\0';
	if (read_status != 0)
		return read_status > 0 ? read_status : EIO;
	return wan_ifname_copy(destination, destination_size, value);
}


/* Starting is safe only when the complete process inventory proves ABSENT. */
static inline int
pppoe_relay_should_start(enum process_presence presence)
{
	return presence == PROCESS_PRESENCE_ABSENT;
}


typedef enum process_presence (*pppoe_relay_scan_fn)(
	void *context, int *scan_error);
typedef int (*pppoe_relay_stop_fn)(void *context);

/*
 * A failed launcher may still have detached a child. Re-scan after every
 * failure, stop only after a complete RUNNING inventory, then independently
 * require a fresh ABSENT inventory before declaring rollback complete.
 */
static inline int
pppoe_relay_failed_start_rollback_with_ops(
	int failure_status, int failure_errno,
	pppoe_relay_scan_fn scan, pppoe_relay_stop_fn stop, void *context,
	int *rollback_status, enum process_presence *final_presence,
	int *final_scan_error)
{
	enum process_presence presence;
	int scan_error = 0;
	int stop_status = 0;
	int stop_errno = 0;

	if (failure_status == 0 || !scan || !stop || !rollback_status ||
	    !final_presence || !final_scan_error) {
		errno = EINVAL;
		return EINVAL;
	}

	*rollback_status = 0;
	*final_presence = PROCESS_PRESENCE_UNKNOWN;
	*final_scan_error = 0;

	presence = scan(context, &scan_error);
	if (presence == PROCESS_PRESENCE_ABSENT) {
		*final_presence = presence;
	} else if (presence == PROCESS_PRESENCE_RUNNING) {
		errno = 0;
		stop_status = stop(context);
		stop_errno = errno;
		scan_error = 0;
		presence = scan(context, &scan_error);
		*final_presence = presence;
		*final_scan_error = scan_error;
		if (presence == PROCESS_PRESENCE_ABSENT) {
			/* The postcondition is decisive even if stop reported a race. */
			*rollback_status = 0;
		} else if (presence == PROCESS_PRESENCE_RUNNING) {
			if (stop_status > 0)
				*rollback_status = stop_status;
			else if (stop_status < 0)
				*rollback_status = stop_errno > 0 ? stop_errno : EIO;
			else
				*rollback_status = EBUSY;
		} else {
			*final_presence = PROCESS_PRESENCE_UNKNOWN;
			*rollback_status = scan_error > 0 ? scan_error :
				(stop_status < 0 && stop_errno > 0 ? stop_errno : EIO);
		}
	} else {
		*final_presence = PROCESS_PRESENCE_UNKNOWN;
		*final_scan_error = scan_error;
		*rollback_status = presence == PROCESS_PRESENCE_UNKNOWN ?
			(scan_error > 0 ? scan_error : EIO) : EIO;
	}

	errno = failure_errno > 0 ? failure_errno :
		(failure_status > 0 ? failure_status : EIO);
	return failure_status;
}

/* A successful launcher exit is not proof that its detached child survived. */
static inline int
pppoe_relay_start_status(int launch_status, enum process_presence presence)
{
	if (launch_status != 0)
		return launch_status;
	if (presence == PROCESS_PRESENCE_RUNNING)
		return 0;
	if (presence == PROCESS_PRESENCE_ABSENT)
		return ESRCH;
	return EIO;
}

#endif
