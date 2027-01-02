#ifndef PADAVAN_INIT_ROUTER_RESULT_POLICY_H
#define PADAVAN_INIT_ROUTER_RESULT_POLICY_H

#include <errno.h>
#include <sys/types.h>

/*
 * A router with failed optional boot services is still alive. Keep that state
 * distinct from fatal prerequisites so PID 1 can continue recovery events.
 */
enum init_router_result {
	INIT_ROUTER_RESULT_FATAL = -1,
	INIT_ROUTER_RESULT_READY = 0,
	INIT_ROUTER_RESULT_DEGRADED = 1
};

/* PATH is the only required base environment entry; remaining entries are optional. */
enum { INIT_ROUTER_REQUIRED_ENVIRONMENT_COUNT = 1 };

/* A failed chdir("/") is a fatal PID 1 router-startup prerequisite. */
static inline int
init_router_result_from_chdir(int call_status, int saved_errno)
{
	if (call_status == 0)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}

/* Accept an existing PID 1 session only when both kernel identities match. */
static inline int
init_router_session_identity_matches(pid_t pid, pid_t process_group,
				     pid_t session)
{
	return pid == (pid_t)1 && process_group == pid && session == pid;
}

/* EPERM is harmless only if PID 1 already owns its session and process group. */
static inline int
init_router_result_from_setsid(int call_status, int saved_errno,
			       int already_session_leader)
{
	if (call_status >= 0)
		return 0;
	if (saved_errno == EPERM && already_session_leader == 1)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}

/* Record a failed putenv without hiding earlier environment failures. */
static inline int
init_router_result_from_putenv(int first_status, int call_status,
			       int saved_errno)
{
	if (first_status != 0)
		return first_status;
	if (call_status == 0)
		return 0;
	return saved_errno > 0 ? saved_errno : ENOMEM;
}

/* Retain the earliest nonzero status while independent boot work continues. */
static inline int
init_router_result_first_error(int first_status, int next_status)
{
	return first_status != 0 ? first_status : next_status;
}

static inline int
init_router_result_from_boot_status(int boot_status)
{
	return boot_status == 0 ? INIT_ROUTER_RESULT_READY :
				  INIT_ROUTER_RESULT_DEGRADED;
}

static inline int
init_router_status_is_ready(int status)
{
	return status == INIT_ROUTER_RESULT_READY ||
	       status == INIT_ROUTER_RESULT_DEGRADED;
}

static inline int
init_router_status_is_degraded(int status)
{
	return status == INIT_ROUTER_RESULT_DEGRADED;
}

/*
 * Early clock/sysctl errors degrade a running router but must not mask fatal gates.
 * Preserve unknown router states rather than promoting them to READY.
 */
static inline int
init_router_result_merge_boot_status(int router_status, int component_status)
{
	if (router_status != INIT_ROUTER_RESULT_READY &&
	    router_status != INIT_ROUTER_RESULT_DEGRADED)
		return router_status;
	if (router_status == INIT_ROUTER_RESULT_DEGRADED || component_status != 0)
		return INIT_ROUTER_RESULT_DEGRADED;
	return INIT_ROUTER_RESULT_READY;
}

/*
 * A rejected firewall must leave IPv4 and, when enabled, IPv6 forwarding
 * disabled. Failure to establish that containment is fatal, not degraded:
 * PID 1 must not publish router-ready state while forwarding remains unknown.
 */
static inline int
init_router_result_require_firewall_containment(
	int router_status, int forwarding_disable_status)
{
	if (!init_router_status_is_ready(router_status))
		return router_status;
	if (forwarding_disable_status != 0)
		return INIT_ROUTER_RESULT_FATAL;
	return router_status;
}

/* Preserve the older name for existing boot components and source contracts. */
static inline int
init_router_result_merge_sysctl_status(int router_status, int sysctl_status)
{
	return init_router_result_merge_boot_status(router_status, sysctl_status);
}

/*
 * Scheduled watchdog actions may trust ntp_ready only after this boot's
 * temporary NTP-step counter and persistent readiness flag were both reset.
 */
static inline int
init_router_ntp_state_reset_succeeded(int ntpc_counter_status,
                                      int ntp_ready_status)
{
	return ntpc_counter_status == 0 && ntp_ready_status == 0;
}

#endif /* PADAVAN_INIT_ROUTER_RESULT_POLICY_H */
