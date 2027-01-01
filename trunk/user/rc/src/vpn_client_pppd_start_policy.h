#ifndef PADAVAN_VPN_CLIENT_PPPD_START_POLICY_H
#define PADAVAN_VPN_CLIENT_PPPD_START_POLICY_H

#include <errno.h>
#include "process_presence_start_policy.h"

/* Callback status is zero on success or a positive errno value on failure. */
typedef enum process_presence (*vpn_client_pppd_presence_fn)(
	void *context, int *scan_error);
typedef int (*vpn_client_pppd_wait_fn)(unsigned int seconds, void *context);

static inline int
vpn_client_pppd_start_policy_wait_for_identity(
	vpn_client_pppd_presence_fn presence_fn,
	vpn_client_pppd_wait_fn wait_fn,
	void *context, int *failure_status)
{
	unsigned int attempt;
	int wait_status, scan_error, presence_errno;
	enum process_presence presence;

	if (!failure_status) {
		errno = EINVAL;
		return -1;
	}
	*failure_status = 0;
	if (!presence_fn || !wait_fn) {
		*failure_status = EINVAL;
		errno = EINVAL;
		return -1;
	}

	wait_status = wait_fn(PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS,
			      context);
	if (wait_status != 0) {
		*failure_status = wait_status > 0 ? wait_status : EIO;
		errno = *failure_status;
		return -1;
	}

	for (attempt = 0; attempt < PROCESS_PRESENCE_START_PROBE_ATTEMPTS;
	     ++attempt) {
		scan_error = 0;
		presence = presence_fn(context, &scan_error);
		if (presence == PROCESS_PRESENCE_RUNNING)
			return 0;
		if (presence == PROCESS_PRESENCE_UNKNOWN) {
			presence_errno = scan_error > 0 ? scan_error : EIO;
			if (!process_presence_start_retryable_unknown(
				    presence, presence_errno)) {
				*failure_status = presence_errno;
				errno = *failure_status;
				return -1;
			}
		} else if (presence != PROCESS_PRESENCE_ABSENT) {
			*failure_status = EIO;
			errno = *failure_status;
			return -1;
		}
		if (attempt + 1U < PROCESS_PRESENCE_START_PROBE_ATTEMPTS) {
			wait_status = wait_fn(
				PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS, context);
			if (wait_status != 0) {
				*failure_status = wait_status > 0 ? wait_status : EIO;
				errno = *failure_status;
				return -1;
			}
		}
	}

	*failure_status = ETIMEDOUT;
	errno = ETIMEDOUT;
	return -1;
}


/* Rollback callback returns zero on success, nonzero when cleanup is incomplete. */
typedef int (*vpn_client_pppd_rollback_fn)(void *context);

/*
 * A failed generation fence means an ip-up/ip-down callback may still be
 * operating under the current token. Never terminate pppd until the fence
 * succeeds; otherwise a late callback can publish stale routes after rollback.
 * Callbacks return zero on success or errno/-1 on failure.
 */
static inline int
vpn_client_pppd_start_policy_rollback_after_fence(
	vpn_client_pppd_rollback_fn fence_fn,
	vpn_client_pppd_rollback_fn stop_fn,
	void *context, int *fence_status, int *stop_status)
{
	int status;

	if (!fence_status || !stop_status || !fence_fn || !stop_fn) {
		if (fence_status)
			*fence_status = EINVAL;
		if (stop_status)
			*stop_status = 0;
		errno = EINVAL;
		return EINVAL;
	}
	*fence_status = 0;
	*stop_status = 0;

	status = fence_fn(context);
	if (status < 0)
		status = errno > 0 ? errno : EIO;
	*fence_status = status;
	if (status != 0) {
		errno = status;
		return status;
	}

	status = stop_fn(context);
	if (status < 0)
		status = errno > 0 ? errno : EIO;
	*stop_status = status;
	if (status != 0)
		errno = status;
	return status;
}

static inline int
vpn_client_pppd_start_policy_wait_for_identity_with_rollback(
	vpn_client_pppd_presence_fn presence_fn,
	vpn_client_pppd_wait_fn wait_fn,
	vpn_client_pppd_rollback_fn rollback_fn,
	void *context, int *failure_status, int *rollback_status)
{
	int original_status, cleanup_result;

	if (failure_status)
		*failure_status = 0;
	if (rollback_status)
		*rollback_status = 0;
	if (!failure_status || !rollback_status || !presence_fn ||
	    !wait_fn || !rollback_fn) {
		if (failure_status)
			*failure_status = EINVAL;
		errno = EINVAL;
		return -1;
	}

	if (vpn_client_pppd_start_policy_wait_for_identity(
		    presence_fn, wait_fn, context, failure_status) == 0)
		return 0;

	original_status = *failure_status > 0 ? *failure_status :
		(errno > 0 ? errno : EIO);
	cleanup_result = rollback_fn(context);
	if (cleanup_result < 0)
		cleanup_result = errno > 0 ? errno : EIO;
	*rollback_status = cleanup_result;
	*failure_status = original_status;
	errno = original_status;
	return -1;
}


/* A live PPP/L2TP endpoint owns its saved route lease. Replay is permitted
 * only after process inventory proves the old endpoint absent. */
typedef int (*vpn_client_pppd_route_lease_replay_fn)(void *context);

static inline int
vpn_client_pppd_start_policy_prepare_route_lease(
	enum process_presence presence,
	vpn_client_pppd_route_lease_replay_fn replay_fn,
	void *context, int *already_running)
{
	enum process_presence_start_action action;
	int status;

	if (!already_running) {
		errno = EINVAL;
		return EINVAL;
	}
	*already_running = 0;
	action = process_presence_start_action_for_state(presence);
	if (action == PROCESS_PRESENCE_START_ABORT) {
		errno = EIO;
		return EIO;
	}
	if (action == PROCESS_PRESENCE_START_NOTIFY) {
		*already_running = 1;
		return 0;
	}
	if (!replay_fn) {
		errno = EINVAL;
		return EINVAL;
	}
	status = replay_fn(context);
	if (status < 0)
		status = errno > 0 ? errno : EIO;
	if (status != 0)
		errno = status;
	return status;
}


/* Merge independent PPP owner probes without treating UNKNOWN as ABSENT.
 * RUNNING wins because it must prevent another protocol from taking the lease. */
static inline enum process_presence
vpn_client_pppd_start_policy_combine_presence(
	enum process_presence pppd_presence,
	enum process_presence l2tp_presence)
{
	if (pppd_presence == PROCESS_PRESENCE_RUNNING ||
	    l2tp_presence == PROCESS_PRESENCE_RUNNING)
		return PROCESS_PRESENCE_RUNNING;
	if (pppd_presence == PROCESS_PRESENCE_ABSENT &&
	    l2tp_presence == PROCESS_PRESENCE_ABSENT)
		return PROCESS_PRESENCE_ABSENT;
	return PROCESS_PRESENCE_UNKNOWN;
}

/* OpenVPN has a separate PID lease from pppd/xl2tpd. Always include it in
 * protocol arbitration, even when NVRAM currently selects a PPP profile. */
static inline enum process_presence
vpn_client_pppd_start_policy_combine_presence_with_openvpn(
	enum process_presence pppd_presence,
	enum process_presence configured_vpn_presence,
	enum process_presence openvpn_presence)
{
	enum process_presence combined;

	combined = vpn_client_pppd_start_policy_combine_presence(
		pppd_presence, configured_vpn_presence);
	return vpn_client_pppd_start_policy_combine_presence(
		combined, openvpn_presence);
}

#endif /* PADAVAN_VPN_CLIENT_PPPD_START_POLICY_H */
