#ifndef XL2TPD_START_POLICY_H
#define XL2TPD_START_POLICY_H
#include <process_presence_start_policy.h>
#include <errno.h>
#include <string.h>

/* Shared daemon/control outcome is indeterminate; preserve its owner marker. */
#define XL2TPD_START_STATUS_UNKNOWN (-2)

/* sleep(3) returns the unslept seconds when a signal interrupts it. */
#define XL2TPD_START_MAX_DELAY_INTERRUPTS 8U

static inline int
xl2tpd_start_policy_wait_full_delay(unsigned int seconds,
				     unsigned int (*sleep_fn)(unsigned int))
{
	unsigned int interruptions = 0;

	if (seconds == 0)
		return 0;
	if (!sleep_fn) {
		errno = EINVAL;
		return -1;
	}
	while (seconds != 0) {
		unsigned int remaining = sleep_fn(seconds);

		if (remaining > seconds) {
			errno = EIO;
			return -1;
		}
		seconds = remaining;
		if (seconds != 0) {
			if (interruptions >= XL2TPD_START_MAX_DELAY_INTERRUPTS) {
				errno = EINTR;
				return -1;
			}
			interruptions++;
		}
	}
	return 0;
}

/* NVRAM setters use zero for success; retain close/ioctl errors on failure. */
static inline int
xl2tpd_start_policy_write_status(int api_result, int saved_errno)
{
	if (api_result == 0)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}

struct xl2tpd_config_flags {
	int use_vpn_server;
	int use_wan_lac;
	int use_vpnc;
	int vpnc_default_route;
};

/*
 * Preserve nvram_match()/nvram_invmatch() legacy semantics, but never
 * interpret a failed transaction as a disabled VPN or optional LAC.
 */
static inline int
xl2tpd_start_policy_config_flags(int read_status, int wan_proto,
				 int l2tp_proto, int rpl2tp_build,
				 const char *vpns_enable,
				 const char *vpns_type,
				 const char *vpnc_enable,
				 const char *vpnc_type,
				 const char *vpnc_dgw,
				 const char *wan_l2tpd,
				 struct xl2tpd_config_flags *flags)
{
	if (!flags)
		return EINVAL;
	memset(flags, 0, sizeof(*flags));
	if (read_status != 0)
		return read_status;
	if (!vpns_enable || !vpns_type || !vpnc_enable ||
	    !vpnc_type || !vpnc_dgw || !wan_l2tpd)
		return EINVAL;

	flags->use_vpn_server =
		(strcmp(vpns_enable, "1") == 0 && strcmp(vpns_type, "1") == 0);
	flags->use_wan_lac =
		(wan_proto == l2tp_proto &&
		 (!rpl2tp_build || strcmp(wan_l2tpd, "1") != 0));
	flags->use_vpnc =
		(strcmp(vpnc_enable, "1") == 0 && strcmp(vpnc_type, "1") == 0);
	flags->vpnc_default_route =
		(strcmp(vpnc_dgw, "1") == 0) ? 2 : 0;
	return 0;
}

/* 1 = running, 0 = absent, -1 = unknown (fail closed). */
static inline int
xl2tpd_start_policy_presence_failure_result(enum process_presence presence)
{
	/* Only a complete ABSENT snapshot permits dependency-marker rollback. */
	return presence == PROCESS_PRESENCE_ABSENT ? -1 :
		XL2TPD_START_STATUS_UNKNOWN;
}

static inline int
xl2tpd_start_policy_result(enum process_presence presence)
{
	if (presence == PROCESS_PRESENCE_RUNNING)
		return 1;
	if (presence == PROCESS_PRESENCE_ABSENT)
		return 0;
	return -1;
}

/*
 * Convert the launch result without confusing a positive child exit status
 * with the "already running" sentinel returned by xl2tpd_start_policy_result.
 */
static inline int
xl2tpd_start_policy_completion_result(int presence_status, int command_status)
{
	if (command_status != 0)
		return -1;
	if (presence_status == 1 || presence_status == 0)
		return presence_status;
	return -1;
}

#define XL2TPD_START_INITIAL_WAIT_SECONDS 1U
#define XL2TPD_START_RETRY_WAIT_SECONDS 1U
#define XL2TPD_START_PROBE_ATTEMPTS 4U

typedef enum process_presence (*xl2tpd_start_presence_fn)(
	void *context, int *scan_error);
typedef int (*xl2tpd_start_wait_fn)(unsigned int seconds, void *context);

/* eval() confirms the daemonizing parent, not the detached xl2tpd child. */
static inline int
xl2tpd_start_policy_wait_for_presence(xl2tpd_start_presence_fn presence_fn,
				      xl2tpd_start_wait_fn wait_fn,
				      void *context, int *failure_status,
				      enum process_presence *last_presence_out)
{
	unsigned int attempt;
	int wait_status, scan_error, presence_errno;
	enum process_presence presence;

	if (!failure_status || !last_presence_out) {
		if (failure_status)
			*failure_status = EINVAL;
		errno = EINVAL;
		return -1;
	}
	*last_presence_out = PROCESS_PRESENCE_UNKNOWN;
	if (!presence_fn || !wait_fn) {
		*failure_status = EINVAL;
		errno = EINVAL;
		return -1;
	}
	*failure_status = 0;
	wait_status = wait_fn(XL2TPD_START_INITIAL_WAIT_SECONDS, context);
	if (wait_status != 0) {
		*failure_status = wait_status > 0 ? wait_status : EIO;
		errno = *failure_status;
		return -1;
	}
	for (attempt = 0; attempt < XL2TPD_START_PROBE_ATTEMPTS; ++attempt) {
		scan_error = 0;
		presence = presence_fn(context, &scan_error);
		*last_presence_out = presence;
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
		if (attempt + 1U < XL2TPD_START_PROBE_ATTEMPTS) {
			wait_status = wait_fn(XL2TPD_START_RETRY_WAIT_SECONDS, context);
			if (wait_status != 0) {
				/*
				 * The previous ABSENT snapshot predates this failed delay.
				 * It cannot authorize rollback while a detached launch may
				 * still complete after the interrupted/failed wait.
				 */
				*last_presence_out = PROCESS_PRESENCE_UNKNOWN;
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

/* A failed RPL2TP session must roll back the daemon launched for it. */
static inline int
xl2tpd_start_policy_rpl2tp_failure_requires_cleanup(int session_status)
{
	return session_status != 0;
}

/* Preserve the primary session failure while recording daemon rollback failure. */
static inline int
xl2tpd_start_policy_rpl2tp_failure_status(int session_status, int stop_status)
{
	return session_status != 0 ? session_status : stop_status;
}

/* WAN PPP treats an already-running shared daemon as a successful start. */
static inline int
xl2tpd_start_policy_wan_launch_result(int start_status)
{
	if (start_status == 0 || start_status == 1)
		return 0;
	if (start_status == XL2TPD_START_STATUS_UNKNOWN)
		return XL2TPD_START_STATUS_UNKNOWN;
	return -1;
}
/* Undo a pre-published WAN dependency marker when its launch fails. */
static inline int
xl2tpd_start_policy_wan_marker_rollback_required(int marker_published,
					 int launch_status)
{
	return marker_published && launch_status != 0 &&
		launch_status != XL2TPD_START_STATUS_UNKNOWN;
}

/* A VPNC LAC must attach after either a fresh or an existing daemon start. */
static inline int
xl2tpd_start_policy_vpnc_connect_required(int start_status)
{
	return start_status == 0 || start_status == 1;
}

/* Acquire the VPN-client marker only when no caller already owns it. */
static inline int
xl2tpd_start_policy_vpnc_marker_publish_required(int use_vpnc,
					  int marker_active)
{
	return use_vpnc && marker_active == 0;
}

/* Undo a VPN-client reference only when this attempt published it and
 * the shared daemon failed to reach a confirmed running state. */
static inline int
xl2tpd_start_policy_vpnc_marker_rollback_required(int marker_published,
					   int completion_status)
{
	return marker_published && completion_status < 0 &&
		completion_status != XL2TPD_START_STATUS_UNKNOWN;
}

#endif /* XL2TPD_START_POLICY_H */
