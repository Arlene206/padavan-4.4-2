#ifndef DETECT_LINK_NVRAM_POLICY_H
#define DETECT_LINK_NVRAM_POLICY_H

#include <errno.h>

typedef int (*detect_link_wan_status_write_fn)(void *context, int status);

/*
 * A negative link probe is an unknown sample, not link-down. Keep the
 * startup state unknown until the first successful switch read so callers
 * do not publish a fabricated initial zero to NVRAM.
 */
static inline int
detect_link_wan_sample_known(int was_known, int sample_result)
{
	return (was_known != 0 || sample_result >= 0);
}

/*
 * A previously known link value is not safe for renew/reconnect decisions
 * after the latest attempted PHY refresh failed. When no refresh was due,
 * the last successful sample remains the monitor's current cached state.
 */
static inline int
detect_link_wan_sample_actions_allowed(int sample_known,
					       int sample_attempted,
					       int sample_result)
{
	return sample_known != 0 &&
		(sample_attempted == 0 || sample_result >= 0);
}

/* Composite LAN LED mode 3 also consumes the WAN sample. */
static inline int
detect_link_lan_led_refresh_allowed(int led_mode, int wan_sample_valid)
{
	return (led_mode != 1 && led_mode != 3) || wan_sample_valid != 0;
}


static inline int
detect_link_wan_notification_required(int previous_link_status,
				      int current_link_status,
				      unsigned long poll_count)
{
	/*
	 * NVRAM/LED read failures may keep the handler active after the link
	 * transition was already processed. Do not replay the user hook unless
	 * the physical status itself changed; -1 permits one initial snapshot.
	 */
	return (previous_link_status != current_link_status && poll_count > 1);
}


static inline int
detect_link_wan_status_refresh_required(int previous_link_status,
					int current_link_status,
					int last_published_status,
					int wan_led_error,
					int lan_led_error)
{
	/*
	 * The previous handled link state starts at -1 so the first successful
	 * PHY sample enters the handler even when that sample is link-down (zero).
	 * The NVRAM mirror is tracked independently: a failed publication leaves
	 * it mismatched and keeps the handler active until the write succeeds.
	 */
	return (previous_link_status != current_link_status ||
		last_published_status != current_link_status ||
		wan_led_error != 0 || lan_led_error != 0);
}


static inline int
detect_link_publish_wan_status(int status, int *last_published,
			       detect_link_wan_status_write_fn write_status,
			       void *context)
{
	int result;

	if (!last_published || !write_status)
		return EINVAL;
	if (*last_published == status)
		return 0;

	result = write_status(context, status);
	if (result == 0)
		*last_published = status;

	return result;
}

/*
 * Update the cached AP/router topology only after a status-bearing NVRAM
 * read succeeds. On failure the caller keeps its last-known-good mode.
 */
static inline int
detect_link_apply_ap_mode_read(int read_status, int ap_mode,
			       int *cached_ap_mode)
{
	if (!cached_ap_mode)
		return EINVAL;
	if (read_status != 0)
		return read_status;
	*cached_ap_mode = ap_mode ? 1 : 0;
	return 0;
}

/*
 * Consume a queued post-WAN hook only after its argument snapshot is valid.
 * Read failures leave the event pending for the next detect_link poll.
 */
static inline int
detect_link_post_wan_script_completion_status(int snapshot_status, int *pending)
{
	if (!pending)
		return EINVAL;
	if (snapshot_status != 0)
		return snapshot_status > 0 ? snapshot_status : EIO;
	*pending = 0;
	return 0;
}

/*
 * Retain a queued hook when system() cannot confirm completion. A returned
 * wait status means the shell ran, even when it exited nonzero; retrying
 * could replay non-idempotent side effects.
 */
static inline int
detect_link_post_wan_script_dispatch_status(int dispatch_result,
					    int dispatch_errno,
					    int *pending)
{
	if (!pending)
		return EINVAL;
	if (dispatch_result < 0)
		return dispatch_errno > 0 ? dispatch_errno : EIO;
	*pending = 0;
	return 0;
}

#endif
