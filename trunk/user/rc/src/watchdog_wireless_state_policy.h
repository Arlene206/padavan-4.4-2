#ifndef WATCHDOG_WIRELESS_STATE_POLICY_H
#define WATCHDOG_WIRELESS_STATE_POLICY_H
#include <errno.h>
/* Apply an observation only after its source read completed. */
static inline int
watchdog_wireless_state_snapshot(int read_status, int observed_state,
                                 int *resolved_state)
{
	if (!resolved_state)
		return EINVAL;
	if (read_status != 0)
		return read_status;
	if (observed_state != 0 && observed_state != 1)
		return EINVAL;
	*resolved_state = observed_state;
	return 0;
}
/* Prepare a notification only for a verified binary state transition. */
static inline int
watchdog_wireless_state_change(int read_status, int current_state,
                               int observed_state, int *requested_state,
                               int *changed)
{
	if (!requested_state || !changed)
		return EINVAL;
	*requested_state = current_state;
	*changed = 0;
	if (read_status != 0)
		return read_status;
	if (observed_state != 0 && observed_state != 1)
		return EINVAL;
	*requested_state = observed_state;
	*changed = (current_state != observed_state);
	return 0;
}

/*
 * Remember a previously observed reload marker until a successful later read
 * confirms it is clear. This closes the gap where the write committed but
 * the immediate readback also failed.
 */
static inline int
watchdog_wireless_reload_marker_reset_pending_after_read(
	int read_status, int marker, int previously_pending)
{
	if (read_status != 0 || (marker != 0 && marker != 1))
		return !!previously_pending;
	return !!previously_pending || !!marker;
}

/*
 * A failed temporary NVRAM setter may report a close/lock-release error after
 * the clear ioctl committed. Invalidate scheduler caches only when a fresh
 * checked read confirms that the reload marker is actually zero.
 */
static inline int
watchdog_wireless_reload_marker_write_allows_cache_reset(
	int write_status, int readback_status, int persisted_marker)
{
	if (write_status == 0)
		return 1;
	return readback_status == 0 && persisted_marker == 0;
}

/* Share an unconfirmed manual clear with the timer-driven cache reconciler. */
static inline int
watchdog_wireless_reload_marker_retry_pending_after_write(
	int write_status, int readback_status, int persisted_marker)
{
	return write_status != 0 &&
		!watchdog_wireless_reload_marker_write_allows_cache_reset(
			write_status, readback_status, persisted_marker);
}

/* A reload marker is trusted only when its NVRAM read and value are valid. */
static inline int
watchdog_wireless_reload_marker_status(int read_status, int marker,
                                       int *reload_required)
{
	if (!reload_required)
		return EINVAL;
	*reload_required = 0;
	if (read_status != 0)
		return read_status;
	if (marker != 0 && marker != 1)
		return EINVAL;
	*reload_required = marker;
	return 0;
}

/*
 * Tag only failures originating in persisted schedule field validation/copy.
 * NVRAM transaction begin/end failures can return the same errno values and
 * must preserve the last-known radio state rather than look like bad config.
 */
static inline int
watchdog_wireless_schedule_config_error_tag(int status)
{
	if (status == EINVAL || status == ENAMETOOLONG)
		return -status;
	return status;
}

/*
 * Only parse failures after a successful checked read describe malformed
 * persisted guest-enable data. Keep backend/read errors (including a raw
 * ENAMETOOLONG) retryable; the checked string reader tags stored-value
 * truncation before this helper is called.
 */
static inline int
watchdog_wireless_guest_enable_status(int value_read_status, int parse_status)
{
	if (value_read_status != 0)
		return value_read_status;
	return watchdog_wireless_schedule_config_error_tag(parse_status);
}

/*
 * Only tagged schedule-data errors request fail-closed OFF. Raw errno values
 * from transaction, backend and clock operations remain retryable UNKNOWN.
 */
static inline int
watchdog_wireless_schedule_config_error_requires_shutdown(int status)
{
	return status == -EINVAL || status == -ENAMETOOLONG;
}

/*
 * A scheduled guest AP is subordinate to the main AP. If that interface is
 * absent, down, or cannot be inspected, keep the guest cache unchanged so a
 * later watchdog tick retries the ON transition instead of caching a no-op.
 * Guest OFF must remain possible even while the main AP is down.
 */
static inline int
watchdog_wireless_guest_main_ready_status(int guest_on,
					  int main_ap_read_status,
					  int main_ap_is_up)
{
	if (guest_on != 0 && guest_on != 1)
		return -EINVAL;
	if (!guest_on)
		return 0;
	if (main_ap_read_status != 0)
		return main_ap_read_status;
	if (main_ap_is_up != 0 && main_ap_is_up != 1)
		return -EINVAL;
	return main_ap_is_up ? 0 : -ENETDOWN;
}

/*
 * A disabled radio band also tears down its guest VIF. Do not carry a stale
 * guest-ON notification cache into a later radio re-enable.
 */
static inline int
watchdog_wireless_disabled_band_guest_cache_reset_required(int enabled,
							int radio_on)
{
	return !enabled && !radio_on;
}

#endif /* WATCHDOG_WIRELESS_STATE_POLICY_H */
