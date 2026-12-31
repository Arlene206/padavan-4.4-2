#ifndef PADAVAN_NETWORKMAP_DAEMON_POLICY_H
#define PADAVAN_NETWORKMAP_DAEMON_POLICY_H

#include <errno.h>
#include <sys/types.h>
#include "process_inventory.h"

enum networkmap_daemon_action {
	NETWORKMAP_DAEMON_ABORT = -1,
	NETWORKMAP_DAEMON_START = 0,
	NETWORKMAP_DAEMON_REFRESH = 1
};

/* Replacement start requires a complete inventory proving absence. */
static int
networkmap_start_allowed(enum process_presence state)
{
	return state == PROCESS_PRESENCE_ABSENT;
}

static enum networkmap_daemon_action
networkmap_action_for_presence(enum process_presence state)
{
	if (state == PROCESS_PRESENCE_ABSENT)
		return NETWORKMAP_DAEMON_START;
	if (state == PROCESS_PRESENCE_RUNNING)
		return NETWORKMAP_DAEMON_REFRESH;
	return NETWORKMAP_DAEMON_ABORT;
}

typedef enum process_presence (*networkmap_identity_validate_fn)(
	void *context, const struct process_identity *identity);
typedef int (*networkmap_signal_pid_fn)(void *context, pid_t pid, int sig);

/*
 * Preflight the complete snapshot before signalling; revalidate each PID/start
 * identity immediately before its targeted signal. Never signal on UNKNOWN.
 */
static int
networkmap_signal_snapshot(const struct process_snapshot *snapshot, int sig,
			   networkmap_identity_validate_fn validate,
			   networkmap_signal_pid_fn send_signal, void *context)
{
	size_t i;
	int saved_errno;
	int signalled = 0, vanished = 0;
	enum process_presence state;

	if (!snapshot || !validate || !send_signal || sig <= 0) {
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
		if (state == PROCESS_PRESENCE_ABSENT) {
			vanished = 1;
			continue;
		}
		if (state != PROCESS_PRESENCE_RUNNING) {
			errno = errno ? errno : EIO;
			return -1;
		}
		if (send_signal(context, snapshot->items[i].pid, sig) != 0) {
			saved_errno = errno ? errno : EIO;
			if (saved_errno == ESRCH) {
				vanished = 1;
				continue;
			}
			errno = saved_errno;
			return -1;
		}
		signalled = 1;
	}

	/*
	 * Any captured generation that disappears between preflight and signal
	 * invalidates the snapshot. Force the caller to rescan the complete
	 * process inventory even when another captured daemon was signalled.
	 */
	if (vanished) {
		errno = ESRCH;
		return -1;
	}
	if (!signalled) {
		errno = ESRCH;
		return -1;
	}
	return 0;
}


#define NETWORKMAP_REFRESH_RETRY_ATTEMPTS 3
#define NETWORKMAP_START_INITIAL_WAIT_SECONDS 1
#define NETWORKMAP_START_RETRY_WAIT_SECONDS 1
#define NETWORKMAP_START_PROBE_ATTEMPTS 4

/* eval() observes the daemonizing parent; verify that its detached child lives. */
static int
networkmap_start_postcondition(int launch_status,
			       enum process_presence process_state)
{
	if (launch_status != 0)
		return launch_status;
	return process_state == PROCESS_PRESENCE_RUNNING ? 0 : -1;
}


enum networkmap_start_probe_decision {
	NETWORKMAP_START_PROBE_ABORT = -1,
	NETWORKMAP_START_PROBE_RETRY = 0,
	NETWORKMAP_START_PROBE_READY = 1
};

/*
 * /proc identity collection may race a just-forked daemon's exec transition.
 * EAGAIN is transient: retry within the same bounded readiness window instead
 * of killing a child that may already be becoming the authoritative daemon.
 * Other UNKNOWN states remain fail-closed.
 */
static inline enum networkmap_start_probe_decision
networkmap_start_probe_decide(enum process_presence process_state,
			      int scan_error)
{
	if (networkmap_start_postcondition(0, process_state) == 0)
		return NETWORKMAP_START_PROBE_READY;
	if (process_state == PROCESS_PRESENCE_ABSENT ||
	    (process_state == PROCESS_PRESENCE_UNKNOWN && scan_error == EAGAIN))
		return NETWORKMAP_START_PROBE_RETRY;

	errno = process_state == PROCESS_PRESENCE_UNKNOWN && scan_error > 0 ?
		scan_error : EIO;
	return NETWORKMAP_START_PROBE_ABORT;
}

#endif
