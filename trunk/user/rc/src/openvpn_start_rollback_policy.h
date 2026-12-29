#ifndef OPENVPN_START_ROLLBACK_POLICY_H
#define OPENVPN_START_ROLLBACK_POLICY_H

#include <errno.h>
#include <process_inventory.h>
#include "process_presence_start_policy.h"
#include "detached_daemon_start_policy.h"
#include "service_start_status.h"

/* Normalize system(3)'s encoded wait result before it enters errno-style
 * TUN/TAP lifecycle APIs; restore the normalized errno for callers. */
static inline int
openvpn_command_wait_status(int wait_status, int command_errno)
{
	int status = rc_service_system_command_status(wait_status, command_errno);

	if (status != 0)
		errno = status;
	return status;
}
#define OPENVPN_START_ROLLBACK_CONFIRM_SCANS 2
#define OPENVPN_START_ROLLBACK_CONFIRM_WAIT_SECONDS 1

typedef enum process_presence (*openvpn_start_rollback_scan_fn)(
	void *context, int *scan_error);
typedef int (*openvpn_start_rollback_stop_fn)(void *context);
typedef int (*openvpn_start_rollback_wait_fn)(void *context,
					      unsigned int seconds);

/* Two clean full-inventory snapshots, separated in time, are required before
 * rollback may infer that no detached OpenVPN child remains. */
static inline enum process_presence
openvpn_start_rollback_confirm_absent_with_ops(
	openvpn_start_rollback_scan_fn scan,
	openvpn_start_rollback_wait_fn wait,
	void *context, int *scan_error_out)
{
	unsigned int attempt;

	if (scan_error_out)
		*scan_error_out = 0;
	if (!scan || !wait) {
		errno = EINVAL;
		if (scan_error_out)
			*scan_error_out = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	for (attempt = 0; attempt < OPENVPN_START_ROLLBACK_CONFIRM_SCANS;
	     ++attempt) {
		int scan_error = 0;
		enum process_presence state = scan(context, &scan_error);

		if (state == PROCESS_PRESENCE_ABSENT) {
			if (attempt + 1 < OPENVPN_START_ROLLBACK_CONFIRM_SCANS) {
				errno = 0;
				if (wait(context,
					 OPENVPN_START_ROLLBACK_CONFIRM_WAIT_SECONDS) != 0) {
					int saved_errno = errno ? errno : EINTR;
					errno = saved_errno;
					if (scan_error_out)
						*scan_error_out = saved_errno;
					return PROCESS_PRESENCE_UNKNOWN;
				}
			}
			continue;
		}
		if (state == PROCESS_PRESENCE_UNKNOWN) {
			int saved_errno = scan_error > 0 ? scan_error : EIO;
			errno = saved_errno;
			if (scan_error_out)
				*scan_error_out = saved_errno;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		if (state == PROCESS_PRESENCE_RUNNING)
			return PROCESS_PRESENCE_RUNNING;

		errno = EIO;
		if (scan_error_out)
			*scan_error_out = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	return PROCESS_PRESENCE_ABSENT;
}

#define OPENVPN_START_ROLLBACK_GRACE_WAIT_SECONDS 1U
#define OPENVPN_START_ROLLBACK_GRACE_ATTEMPTS 3U

/*
 * Before daemon launch, rollback only confirms absence. After launch was
 * attempted, stop the exact role PID-file identity and watch for a late child.
 */
static inline enum process_presence
openvpn_start_rollback_reconcile_with_ops(
	int daemon_launch_attempted, int start_status, int start_errno,
	openvpn_start_rollback_stop_fn stop,
	openvpn_start_rollback_scan_fn scan,
	openvpn_start_rollback_wait_fn wait,
	void *context, int *stop_status_out, int *scan_error_out)
{
	int stop_status = 0, scan_error = 0;
	enum process_presence process_state;

	if (stop_status_out)
		*stop_status_out = 0;
	if (scan_error_out)
		*scan_error_out = 0;
	if (daemon_launch_attempted != 0 && daemon_launch_attempted != 1) {
		errno = EINVAL;
		if (scan_error_out)
			*scan_error_out = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (!daemon_launch_attempted) {
		process_state = openvpn_start_rollback_confirm_absent_with_ops(
			scan, wait, context, &scan_error);
	} else {
		process_state = PROCESS_PRESENCE_UNKNOWN;
		(void)detached_daemon_start_rollback_with_grace_ops(
			start_status, start_errno, stop, scan, wait, context,
			OPENVPN_START_ROLLBACK_GRACE_WAIT_SECONDS,
			OPENVPN_START_ROLLBACK_GRACE_ATTEMPTS,
			&stop_status, &process_state, &scan_error);
	}
	if (stop_status_out)
		*stop_status_out = stop_status;
	if (scan_error_out)
		*scan_error_out = scan_error;
	return process_state;
}

/*
 * 0 permits a new launch; 1 means this role is already running; -1 means
 * exact process identity is unknown and startup must fail closed.
 */
static inline int
openvpn_start_role_preflight_status(enum process_presence process_state,
				    int scan_error)
{
	enum process_presence_start_action action;

	action = process_presence_start_action_for_state(process_state);
	if (action == PROCESS_PRESENCE_START_NEW)
		return 0;
	if (action == PROCESS_PRESENCE_START_NOTIFY)
		return 1;
	errno = scan_error > 0 ? scan_error : EIO;
	return -1;
}

/* Both conditions are mandatory: never remove pre-existing resources, and
 * never remove newly-created resources while a daemon might still be alive. */
static inline int
openvpn_start_rollback_cleanup_owned(enum process_presence process_state,
				     int resource_created)
{
	return resource_created == 1 &&
		process_state == PROCESS_PRESENCE_ABSENT;
}

/* Detach only membership added by this failed attempt. A newly-created TAP
 * device is removed by the full interface cleanup path instead. */
/* Only a pre-existing TAP device may have its saved state restored. */
static inline int
openvpn_start_rollback_restore_existing_tap_state(
		enum process_presence process_state, int interface_created,
		int snapshot_valid, int bridge_membership_created,
		int bridge_detach_status)
{
	/*
	 * If this startup attached the TAP device to the bridge, restoration
	 * must wait until that membership has been removed successfully.
	 */
	return process_state == PROCESS_PRESENCE_ABSENT &&
		interface_created == 0 && snapshot_valid == 1 &&
		(bridge_membership_created == 0 ||
		 (bridge_membership_created == 1 && bridge_detach_status == 0));
}

static inline int
openvpn_start_rollback_cleanup_bridge_membership(
		enum process_presence process_state,
		int bridge_membership_created, int interface_created)
{
	return bridge_membership_created == 1 && interface_created == 0 &&
		process_state == PROCESS_PRESENCE_ABSENT;
}

#endif /* OPENVPN_START_ROLLBACK_POLICY_H */
