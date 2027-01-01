#ifndef PADAVAN_MINIUPNPD_DAEMON_POLICY_H
#define PADAVAN_MINIUPNPD_DAEMON_POLICY_H

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <stddef.h>
#include <process_inventory.h>
#include "ether_addr_parse_policy.h"

#define MINIUPNPD_START_WAIT_ATTEMPTS 4

/* eval() observes the daemonizing parent, not necessarily its child. */
static int
miniupnpd_start_policy_status(int launch_status, int daemon_running)
{
	if (launch_status != 0)
		return launch_status;
	return daemon_running ? 0 : ESRCH;
}

/* Do not proceed with WAN/firewall transitions while the old daemon remains. */
static int
miniupnpd_stop_policy_status(int stop_status, int daemon_running)
{
	if (stop_status != 0)
		return stop_status;
	return daemon_running ? EBUSY : 0;
}

/*
 * Lifecycle callers use both errno-style positive statuses and -1 with errno.
 * Prefer a positive status over stale errno; preserve errno for negative
 * process-lifecycle results, and never leak a zero/stale errno for a failure.
 */
static int
miniupnpd_operation_errno(int operation_status, int operation_errno)
{
	if (operation_status == 0)
		return 0;
	if (operation_status > 0)
		return operation_status;
	return operation_errno > 0 ? operation_errno : EIO;
}

typedef int (*miniupnpd_lan_snapshot_begin_fn)(void *context);
typedef int (*miniupnpd_lan_snapshot_copy_fn)(void *context,
					     const char *name,
					     char *destination,
					     size_t destination_size);
typedef int (*miniupnpd_lan_snapshot_end_fn)(void *context);

struct miniupnpd_lan_snapshot_ops {
	miniupnpd_lan_snapshot_begin_fn begin_fn;
	miniupnpd_lan_snapshot_copy_fn copy_fn;
	miniupnpd_lan_snapshot_end_fn end_fn;
};

static int
miniupnpd_lan_snapshot_copy_status(
	const struct miniupnpd_lan_snapshot_ops *ops, void *context,
	const char *name, char *destination, size_t destination_size)
{
	int status, saved_errno;

	errno = 0;
	status = ops->copy_fn(context, name, destination, destination_size);
	saved_errno = errno;
	status = miniupnpd_operation_errno(status, saved_errno);
	if (status != 0)
		errno = status;
	return status;
}

/*
 * The LAN interface, address, netmask and MAC form one identity. Read all
 * four values under one NVRAM transaction so reconfiguration cannot publish
 * a mixed-generation daemon configuration.
 */
static int
miniupnpd_lan_identity_snapshot_with(
	const struct miniupnpd_lan_snapshot_ops *ops, void *context,
	char *lan_addr, size_t lan_addr_size,
	char *lan_mask, size_t lan_mask_size,
	char *lan_hwaddr, size_t lan_hwaddr_size,
	char *lan_ifname, size_t lan_ifname_size)
{
	int status, saved_errno, end_status, end_errno;

	if (!ops || !ops->begin_fn || !ops->copy_fn || !ops->end_fn ||
	    !lan_addr || lan_addr_size == 0 ||
	    !lan_mask || lan_mask_size == 0 ||
	    !lan_hwaddr || lan_hwaddr_size == 0 ||
	    !lan_ifname || lan_ifname_size == 0) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	status = ops->begin_fn(context);
	saved_errno = errno;
	status = miniupnpd_operation_errno(status, saved_errno);
	if (status != 0) {
		errno = status;
		return status;
	}

	status = miniupnpd_lan_snapshot_copy_status(
		ops, context, "lan_ipaddr", lan_addr, lan_addr_size);
	if (status == 0)
		status = miniupnpd_lan_snapshot_copy_status(
			ops, context, "lan_netmask", lan_mask, lan_mask_size);
	if (status == 0)
		status = miniupnpd_lan_snapshot_copy_status(
			ops, context, "lan_hwaddr", lan_hwaddr, lan_hwaddr_size);
	if (status == 0)
		status = miniupnpd_lan_snapshot_copy_status(
			ops, context, "lan_ifname", lan_ifname, lan_ifname_size);

	/*
	 * Once begin succeeds, end is mandatory even after a failed read. Keep
	 * the first read error if releasing the transaction fails as well.
	 */
	errno = 0;
	end_status = ops->end_fn(context);
	end_errno = errno;
	end_status = miniupnpd_operation_errno(end_status, end_errno);
	if (status == 0 && end_status != 0)
		status = end_status;
	if (status != 0)
		errno = status;
	return status;
}

/*
 * The LAN address contributes to miniupnpd's SSDP UUID. Do not silently
 * turn a malformed or missing NVRAM MAC into an all-zero device identity.
 */
static int
miniupnpd_lan_hwaddr_status(const char *value, unsigned char address[6])
{
	return ether_addr_parse_policy(value, address) ? 0 : EINVAL;
}

/* A failed detached start must treat UNKNOWN as possibly still active. */
/*
 * Public lifecycle wrappers return positive errno-style statuses as well as
 * setting errno for callers that aggregate the first operation error. Restore
 * this value after logmessage(), which may overwrite errno.
 */
static int
miniupnpd_lock_failure_restore_errno(int saved_errno)
{
	if (saved_errno <= 0)
		saved_errno = EIO;
	errno = saved_errno;
	return saved_errno;
}

static int
miniupnpd_failed_start_may_leave_daemon(enum process_presence state)
{
	return state != PROCESS_PRESENCE_ABSENT;
}


enum miniupnpd_daemon_action {
	MINIUPNPD_DAEMON_ABORT = -1,
	MINIUPNPD_DAEMON_START = 0,
	MINIUPNPD_DAEMON_NOTIFY = 1,
	MINIUPNPD_DAEMON_SKIP = 2
};

static int
miniupnpd_start_allowed(enum process_presence state)
{
	return state == PROCESS_PRESENCE_ABSENT;
}

/* Keep an already-running daemon aligned with the current service prerequisites. */
static int
miniupnpd_update_should_stop(int upnp_enabled, int nat_enabled, int ap_mode)
{
	return !upnp_enabled || !nat_enabled || ap_mode;
}

/*
 * Checked transaction reads keep nvram_get_int() defaults for absent keys,
 * while refusing to turn an NVRAM backend or malformed-value error into 0.
 */
static int
miniupnpd_nvram_int_status(int api_result, int saved_errno,
			   const char *value, int missing_value, int *number)
{
	const char *cursor;
	char *end;
	long parsed;

	if (!number)
		return EINVAL;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0) {
		if (value)
			return EIO;
		*number = missing_value;
		return 0;
	}
	if (api_result != 1 || !value)
		return EIO;

	cursor = value;
	while (*cursor && isspace((unsigned char)*cursor))
		++cursor;
	if (!*cursor) {
		*number = 0;
		return 0;
	}

	errno = 0;
	parsed = strtol(cursor, &end, 10);
	if (errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX)
		return ERANGE;
	if (end == cursor)
		return EINVAL;
	while (*end && isspace((unsigned char)*end))
		++end;
	if (*end)
		return EINVAL;

	*number = (int)parsed;
	return 0;
}

/* get_ap_mode() historically matches this value exactly; missing means false. */
static int
miniupnpd_nvram_bridge_status(int api_result, int saved_errno,
			      const char *value, int *bridged)
{
	if (!bridged)
		return EINVAL;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0) {
		if (value)
			return EIO;
		*bridged = 0;
		return 0;
	}
	if (api_result != 1 || !value)
		return EIO;

	*bridged = strcmp(value, "IP_Bridged") == 0;
	return 0;
}

/* Do not make a stop/start decision unless all three settings were read. */
static int
miniupnpd_update_status(int upnp_status, int upnp_enabled,
			int nat_status, int nat_enabled,
			int bridge_status, int bridged, int *should_stop)
{
	if (!should_stop)
		return EINVAL;
	if (upnp_status != 0)
		return upnp_status;
	if (nat_status != 0)
		return nat_status;
	if (bridge_status != 0)
		return bridge_status;

	*should_stop = miniupnpd_update_should_stop(upnp_enabled,
						    nat_enabled, bridged);
	return 0;
}

static enum miniupnpd_daemon_action
miniupnpd_action_for_presence(enum process_presence state, int allow_start)
{
	if (allow_start != 0 && allow_start != 1)
		return MINIUPNPD_DAEMON_ABORT;
	if (state == PROCESS_PRESENCE_ABSENT)
		return allow_start ? MINIUPNPD_DAEMON_START : MINIUPNPD_DAEMON_SKIP;
	if (state == PROCESS_PRESENCE_RUNNING)
		return MINIUPNPD_DAEMON_NOTIFY;
	return MINIUPNPD_DAEMON_ABORT;
}

static int
miniupnpd_presence_error(enum process_presence state, int scan_error)
{
	if (state == PROCESS_PRESENCE_RUNNING || state == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (state == PROCESS_PRESENCE_UNKNOWN)
		return scan_error > 0 ? scan_error : EIO;
	return EINVAL;
}

typedef enum process_presence (*miniupnpd_identity_validate_fn)(
	void *context, const struct process_identity *identity);
typedef int (*miniupnpd_signal_pid_fn)(void *context, pid_t pid, int sig);

/* Signal only a complete snapshot after PID/start-time preflight/revalidation. */
static int
miniupnpd_signal_snapshot(const struct process_snapshot *snapshot, int sig,
			  miniupnpd_identity_validate_fn validate,
			  miniupnpd_signal_pid_fn send_signal, void *context)
{
	size_t i;
	int saved_errno;
	int signalled = 0;
	enum process_presence state;

	if (!snapshot || !validate || !send_signal || sig != SIGUSR1) {
		errno = EINVAL;
		return -1;
	}
	if (snapshot->state != PROCESS_PRESENCE_RUNNING ||
	    !snapshot->items || snapshot->count == 0) {
		errno = snapshot->state == PROCESS_PRESENCE_ABSENT ? ESRCH : EIO;
		return -1;
	}

	for (i = 0; i < snapshot->count; i++) {
		errno = 0;
		state = validate(context, &snapshot->items[i]);
		if (state == PROCESS_PRESENCE_UNKNOWN) {
			errno = errno ? errno : EIO;
			return -1;
		}
		if (state != PROCESS_PRESENCE_RUNNING &&
		    state != PROCESS_PRESENCE_ABSENT) {
			errno = EIO;
			return -1;
		}
	}

	for (i = 0; i < snapshot->count; i++) {
		errno = 0;
		state = validate(context, &snapshot->items[i]);
		if (state == PROCESS_PRESENCE_ABSENT)
			continue;
		if (state != PROCESS_PRESENCE_RUNNING) {
			errno = errno ? errno : EIO;
			return -1;
		}
		if (send_signal(context, snapshot->items[i].pid, sig) != 0) {
			saved_errno = errno ? errno : EIO;
			if (saved_errno == ESRCH)
				continue;
			errno = saved_errno;
			return -1;
		}
		signalled++;
	}

	/* A disappearing snapshot is not a successful reload if no daemon
	 * accepted the notification. The caller must not report the refresh as
	 * complete after every target exited between validation and signal. */
	if (!signalled) {
		errno = ESRCH;
		return -1;
	}
	return 0;
}

#endif /* PADAVAN_MINIUPNPD_DAEMON_POLICY_H */
