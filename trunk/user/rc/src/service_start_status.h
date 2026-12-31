#ifndef RC_SERVICE_START_STATUS_H
#define RC_SERVICE_START_STATUS_H

#include <errno.h>
#include <limits.h>

/* logmessage()/syslog may overwrite errno; restore the lifecycle failure. */
static inline void
rc_service_lifecycle_restore_errno(int saved_errno)
{
	errno = saved_errno > 0 ? saved_errno : EIO;
}

/*
 * Stop hooks may return a nonzero status without writing errno (for example,
 * system() can return a shell wait status). Clear stale errno before invoking
 * each hook, then normalize an errno-less failure for the aggregate report.
 */
#define RC_SERVICE_STOP_INVOKE(status_lvalue, operation) do { \
	errno = 0; \
	(status_lvalue) = (operation); \
} while (0)

static inline int
rc_service_stop_failure_errno(int status, int operation_errno)
{
	if (status == 0)
		return 0;
	return operation_errno > 0 ? operation_errno : EIO;
}

/* Capture a daemon launch failure before logging or rollback can change errno. */
static inline int
rc_service_start_failure_errno(int status, int operation_errno)
{
	if (operation_errno > 0)
		return operation_errno;
	return status > 0 ? status : EIO;
}

/*
 * eval() and _eval() return a normal child's exit code as a positive status.
 * That wait status is not errno; only a captured syscall errno is a cause.
 */
static inline int
rc_service_eval_failure_errno(int status, int operation_errno)
{
	if (status == 0)
		return 0;
	return operation_errno > 0 ? operation_errno : EIO;
}

/*
 * Network helpers may return -errno, while daemon wrappers use -1 with errno.
 * Resolve either convention before caller-side cleanup/logging can overwrite
 * the original failure. A bare -1 without errno is reported as EIO.
 */
static inline int
rc_service_start_status_errno(int status, int operation_errno)
{
	/* Negating INT_MIN is undefined and cannot yield a positive errno. */
	if (status == INT_MIN)
		return EIO;
	if (status < -1)
		return -status;
	if (status > 0)
		return status;
	if (status == -1 && operation_errno > 0)
		return operation_errno;
	return EIO;
}

/* Record both the first nonzero status and its errno side channel. */
static inline void
rc_service_start_record_first_failure(int *first_status, int *first_errno,
				      int operation_status,
				      int operation_errno)
{
	if (operation_status == 0 || *first_status != 0)
		return;
	*first_status = operation_status;
	*first_errno = rc_service_start_status_errno(
		operation_status, operation_errno);
}

/*
 * Capture errno only for the raw -1/errno convention. A negative -errno
 * status already carries its cause and remains authoritative in the result.
 */
static inline int
rc_service_start_first_negative_errno(int first_status, int first_errno,
				      int operation_status,
				      int operation_errno)
{
	if (first_errno > 0 || first_status != 0 || operation_status != -1)
		return first_errno;
	return operation_errno > 0 ? operation_errno : EIO;
}

/*
 * Preserve an errno side channel for the first negative start result,
 * including APIs that return -errno directly. Positive status APIs already
 * carry their own failure cause in the return value.
 */
static inline int
rc_service_start_first_failure_errno(int first_status, int first_errno,
				     int operation_status,
				     int operation_errno)
{
	if (first_errno > 0 || first_status != 0 || operation_status >= 0)
		return first_errno;
	return rc_service_start_status_errno(operation_status, operation_errno);
}

/*
 * system(3) returns a wait status for child failures, not an errno. Only a
 * return of -1 describes a system() execution/wait failure and carries errno.
 */
static inline int
rc_service_system_command_status(int system_status, int system_errno)
{
	if (system_status == 0)
		return 0;
	if (system_status == -1 && system_errno > 0)
		return system_errno;
	return EIO;
}

/*
 * Preserve the first boot error while upgrading errno-style daemon wrapper
 * failures (-1) to their saved positive errno. Positive status-returning
 * services remain authoritative over unrelated errno values.
 */
static inline int
rc_service_start_status_with_errno(int first_status, int operation_status,
				   int operation_errno)
{
	if (first_status != 0)
		return first_status;
	if (operation_status == 0)
		return 0;
	if (operation_status > 0)
		return operation_status;
	/* Negative values below -1 already encode -errno; ignore stale errno. */
	return rc_service_start_status_errno(operation_status, operation_errno);
}

/*
 * A rejected identity check is the first failure even if lock release fails.
 * A stale callback (status zero) is an intentional no-op, so failed lock
 * release is its only error.
 */
static inline int
rc_service_callback_gate_release_errno(int validation_status,
                                       int validation_errno,
                                       int release_errno)
{
	if (validation_status < 0)
		return validation_errno > 0 ? validation_errno : EIO;
	return release_errno > 0 ? release_errno : EIO;
}

/* Keep the first failed storage start's errno across later starts. */
static inline int
rc_first_service_start_errno(int first_errno, int next_status,
			     int next_errno)
{
	if (first_errno > 0 || next_status == 0)
		return first_errno;
	return rc_service_start_status_with_errno(0, next_status, next_errno);
}

/* A failed enable-setting read must not be interpreted as a disabled service. */
static inline int
rc_service_enabled_mode_decide(int read_status, int configured_mode, int *enabled)
{
	if (!enabled)
		return EINVAL;
	if (read_status != 0)
		return read_status;
	*enabled = (configured_mode == 1);
	return 0;
}

/* Keep the first nonzero boot-service status without skipping later starts. */
static inline int
rc_first_service_start_status(int first_status, int next_status)
{
	return first_status != 0 ? first_status : next_status;
}

/* Only recreate daemons whose previous stop completed successfully. */
static inline int
rc_service_restart_after_stop(int stop_status)
{
	return stop_status == 0;
}

/* Rebuild AP LAN only after the old client was conclusively stopped. */
static inline int
rc_lan_ap_teardown_recovery_required(int dhcp_stop_status, int cleanup_status)
{
	return dhcp_stop_status == 0 && cleanup_status != 0;
}

/* A queued storage event is acknowledged only after required starts pass. */
static inline int
rc_service_start_event_is_complete(int start_status)
{
	return start_status == 0;
}

/* The AP LAN DHCP client depends on PHY readiness, not monitor notification status. */
static inline int
rc_lan_ap_dhcp_start_allowed_after_phy_wait(int phy_wait_status)
{
	return phy_wait_status == 0;
}

/*
 * A WAN protocol client must not expose a path until the required firewall
 * rebuild, including configured extension hooks and snapshot cleanup, succeeds.
 */
static inline int
rc_wan_firewall_start_allows_protocol(int firewall_status)
{
	return firewall_status == 0;
}

/*
 * A stale static IPoE address must not remain on an administratively up
 * physical WAN interface when address setup or authentication cleanup fails.
 */
static inline int
rc_wan_static_ipoe_clear_failure_requires_ifdown(int is_static_ipoe, int clear_status)
{
	return is_static_ipoe && clear_status != 0;
}

#endif
