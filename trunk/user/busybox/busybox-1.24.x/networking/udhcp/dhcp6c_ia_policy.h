/* SPDX-License-Identifier: GPL-2.0 */
#ifndef DHCP6C_IA_POLICY_H
#define DHCP6C_IA_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdint.h>

#define DHCP6C_IA_CLEANUP_RETRY_DELAY_MS 5000ULL

#define DHCP6C_IA_EVENT_RETRY_DELAY_MS 5000ULL

/*
 * RFC 8415 Section 18.2.10.1 excludes an IA containing NoAddrsAvail or
 * NoPrefixAvail from the set of leases/configuration the client may use.
 */
static inline int
dhcp6c_ia_status_allows_lease_update(uint16_t status_code)
{
	return status_code != 2U && status_code != 6U;
}

/*
 * IAADDR and IAPREFIX carry their own operation status in nested options.
 * An absent Status Code is implicit success; an explicit non-success must
 * never be treated as a granted/renewed resource.
 */
static inline int
dhcp6c_ia_resource_status_allows_lease_update(uint16_t status_code)
{
	return status_code == 0U;
}

/* Other nested numeric options are not IAADDR/IAPREFIX Status Codes. */
static inline int
dhcp6c_ia_resource_status_entry_is_applicable(int is_status_code,
					       int is_num16)
{
	return is_status_code && is_num16;
}

/*
 * A REQUEST exchange has MRC=10 and MRT=30 seconds. Its ten jittered
 * retransmission intervals can span about 196 seconds; leave four minutes
 * before starting a replacement exchange so the original event has expired.
 */
#define DHCP6C_IA_REQUEST_RETRY_DELAY_MS 240000ULL
#define DHCP6C_IA_RELEASE_RETRY_DELAY_MS 5000ULL

static inline unsigned long long
dhcp6c_ia_request_retry_delay(int request_event_active, int timer_present)
{
	if (!timer_present)
		return 0ULL;
	return request_event_active ? DHCP6C_IA_REQUEST_RETRY_DELAY_MS :
		DHCP6C_IA_EVENT_RETRY_DELAY_MS;
}

/* A NoBinding recovery must not enter IAS_REQUEST without a retry watchdog. */
static inline int dhcp6c_ia_request_start_allowed(int watchdog_timer_present)
{
	return watchdog_timer_present != 0;
}

/* Retry Release setup without freeing the IA or duplicating an active event. */
static inline int
dhcp6c_ia_release_needs_prepare(int release_started, int release_pending,
				int timer_present)
{
	/* A timerless pending setup must be retried by the event-loop fallback. */
	return !release_started && (!release_pending || !timer_present);
}

static inline int
dhcp6c_ia_release_timerless_retry_required(int release_started,
					  int release_pending, int timer_present)
{
	return !release_started && release_pending && !timer_present;
}

/* A failed kernel prefix deletion may have no retry timer after allocation fails. */
static inline int
dhcp6c_ia_prefix_cleanup_timerless_retry_required(int cleanup_pending,
						  int timer_present)
{
	return cleanup_pending && !timer_present;
}

/* A pending IA teardown must resume every prefix after a partial cleanup. */
static inline int
dhcp6c_ia_prefix_cleanup_retry_required(int ia_cleanup_pending,
						int cleanup_pending,
						int timer_present)
{
	return ia_cleanup_pending ||
		dhcp6c_ia_prefix_cleanup_timerless_retry_required(
			cleanup_pending, timer_present);
}

/* A retained IA awaiting kernel teardown must not be revived by a late Reply. */
static inline int
dhcp6c_ia_reply_reuse_allowed(int cleanup_pending)
{
	return !cleanup_pending;
}

/* A successfully reapplied lease cancels a stale prefix-removal retry. */
static inline void
dhcp6c_ia_prefix_cleanup_apply_complete(int *cleanup_pending, int status)
{
	if (cleanup_pending != NULL && status == 0)
		*cleanup_pending = 0;
}

static inline unsigned long long
dhcp6c_ia_release_retry_delay(int release_pending, int timer_present)
{
	if (!release_pending || !timer_present)
		return 0ULL;
	return DHCP6C_IA_RELEASE_RETRY_DELAY_MS;
}

static inline int
dhcp6c_ia_request_nobinding_is_duplicate(int is_request, int contains_nobinding)
{
	return is_request && contains_nobinding;
}

enum dhcp6c_ia_event_timer_action {
	DHCP6C_IA_EVENT_TIMER_NONE,
	DHCP6C_IA_EVENT_TIMER_KEEP_T2,
	DHCP6C_IA_EVENT_TIMER_RETRY_REBIND,
	DHCP6C_IA_EVENT_TIMER_REMOVE_REBIND
};

static inline enum dhcp6c_ia_event_timer_action
dhcp6c_ia_event_timer_action(int is_rebind, int event_prepared,
			     int timer_present)
{
	if (!timer_present)
		return DHCP6C_IA_EVENT_TIMER_NONE;
	if (!is_rebind)
		return DHCP6C_IA_EVENT_TIMER_KEEP_T2;
	return event_prepared ? DHCP6C_IA_EVENT_TIMER_REMOVE_REBIND
			      : DHCP6C_IA_EVENT_TIMER_RETRY_REBIND;
}

/*
 * RFC 8415 Sections 21.4 and 21.22 require discarding an IA_NA/IA_PD
 * option when both nonzero server timers have T1 greater than T2. This
 * rejects only that option; it is not a transient local-application error.
 */
static inline int
dhcp6c_ia_timer_values_valid(uint32_t t1, uint32_t t2)
{
	return t2 == 0U || t1 <= t2;
}

/*
 * Calculate the 4/5 and 5/8 timer ratios without overflowing 32-bit DHCP
 * lifetime fields before division. Quotient/remainder arithmetic is exact.
 */
static inline uint32_t dhcp6c_ia_t2_from_duration(uint32_t duration)
{
	return (duration / 5U) * 4U + ((duration % 5U) * 4U) / 5U;
}

static inline uint32_t
dhcp6c_ia_t1_from_duration(uint32_t duration)
{
	uint32_t t1 = duration / 2U;

	/* A positive local duration must not schedule an immediate Renew. */
	return duration != 0U && t1 == 0U ? 1U : t1;
}

static inline uint32_t dhcp6c_ia_t1_from_t2(uint32_t t2)
{
	uint32_t t1;

	t1 = (t2 / 8U) * 5U + ((t2 % 8U) * 5U) / 8U;
	/* A locally selected T1 must not cause an immediate Renew. */
	return t2 != 0U && t1 == 0U ? 1U : t1;
}

static inline uint32_t
dhcp6c_ia_t2_after_t1(uint32_t t1, uint32_t derived_t2)
{
	if (derived_t2 > t1)
		return derived_t2;
	/* UINT32_MAX is the infinite-lifetime sentinel. */
	return t1 == 0xffffffffU ? 0xffffffffU : t1 + 1U;
}

static inline uint32_t
dhcp6c_ia_t2_minimum_if_local(uint32_t t2, int locally_derived,
			      uint32_t minimum)
{
	return locally_derived && t2 < minimum ? minimum : t2;
}

/*
 * Derive a remaining preferred lifetime from elapsed monotonic milliseconds.
 * Infinite lifetimes never decay; finite lifetimes saturate at zero. Wall-clock
 * adjustments therefore cannot extend or prematurely expire an IA's T1/T2.
 */
static inline uint32_t
dhcp6c_ia_preferred_lifetime_remaining(uint32_t lifetime,
				      unsigned long long elapsed_ms,
				      uint32_t infinite_lifetime)
{
	unsigned long long elapsed_seconds;

	if (lifetime == infinite_lifetime)
		return infinite_lifetime;

	elapsed_seconds = elapsed_ms / 1000ULL;
	if (elapsed_seconds >= (unsigned long long)lifetime)
		return 0U;
	return lifetime - (uint32_t)elapsed_seconds;
}

/*
 * A zero preferred lifetime does not make an IA invalid while its valid
 * lifetime remains. In that case use the shortest remaining valid lifetime
 * to derive missing T1/T2 values, and retain a non-zero floor if both have
 * expired by the time the reply is applied.
 */
static inline uint32_t
dhcp6c_ia_local_timer_duration(uint32_t preferred_duration,
			       uint32_t valid_duration,
			       uint32_t minimum_duration)
{
	if (preferred_duration != 0U)
		return preferred_duration;
	if (valid_duration != 0U)
		return valid_duration;
	return minimum_duration;
}

static inline uint32_t
dhcp6c_ia_valid_lifetime_remaining(uint32_t lifetime,
				   unsigned long long elapsed_ms,
				   uint32_t infinite_lifetime)
{
	return dhcp6c_ia_preferred_lifetime_remaining(
		lifetime, elapsed_ms, infinite_lifetime);
}
static inline int
dhcp6c_ia_pd_target_needs_apply(int is_dhcp_interface, int already_installed)
{
	return !is_dhcp_interface && !already_installed;
}
static inline int
dhcp6c_ia_first_error(int first_error, int next_error)
{
	return first_error != 0 ? first_error : next_error;
}
static inline int
dhcp6c_ia_operation_error(int status, int saved_errno)
{
	if (status == 0)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}

/*
 * Updating authentication state is part of accepting an IA Reply. Preserve
 * that primary error even if removing the now-unusable IA also fails; either
 * failure must keep the Reply event retryable.
 */
static inline int
dhcp6c_ia_auth_failure_status(int auth_status, int auth_errno,
			      int cleanup_status, int cleanup_errno)
{
	int first_error = dhcp6c_ia_operation_error(auth_status, auth_errno);
	int cleanup_error = dhcp6c_ia_operation_error(cleanup_status, cleanup_errno);

	return dhcp6c_ia_first_error(first_error, cleanup_error);
}

static inline int
dhcp6c_ia_nobinding_requires_request(int is_renew_or_rebind,
				     int contains_nobinding)
{
	return is_renew_or_rebind && contains_nobinding;
}

static inline int
dhcp6c_ia_retry_required(int status)
{
	return status != 0;
}

/* A duplicate add or deletion of an absent address already has the target state. */
static inline int
dhcp6c_ia_ifaddr_change_complete(int is_add, int error, int already_owned)
{
	if (error == 0)
		return 1;
	if (is_add)
		return error == EEXIST && already_owned;
	/* A deleted interface cannot retain an address; cleanup is complete. */
	return error == ENOENT || error == EADDRNOTAVAIL ||
	       error == ENODEV || error == ENXIO;
}

static inline int
dhcp6c_ia_na_address_needs_remove(int address_owned)
{
	return address_owned != 0;
}

/*
 * RFC 3315 IA Address and RFC 3633 IA_PD Prefix options must be discarded
 * when preferred lifetime exceeds valid lifetime. Infinity is UINT32_MAX.
 */
static inline int
dhcp6c_ia_lifetimes_valid(uint32_t preferred_lifetime,
			  uint32_t valid_lifetime,
			  uint32_t infinite_lifetime)
{
	return valid_lifetime == infinite_lifetime ||
		(preferred_lifetime != infinite_lifetime &&
		 preferred_lifetime <= valid_lifetime);
}

/* Only finite, nonzero valid lifetimes need an expiry timer. */
static inline int
dhcp6c_ia_prefix_expiry_timer_required(unsigned long valid_lifetime,
				       unsigned long infinite_lifetime)
{
	return valid_lifetime != 0UL && valid_lifetime != infinite_lifetime;
}

/* Publish LAN address changes only after a configured IA_PD publisher loses a prefix. */
static inline int
dhcp6c_ia_pd_expiry_callback_required(int is_pd, int prefix_removed,
					       int script_configured)
{
	return is_pd && prefix_removed && script_configured;
}

/* Latch only genuine PD expiry, not prefixes removed as part of IA teardown. */
static inline int
dhcp6c_ia_pd_expiry_callback_latch_required(int is_pd, int ia_cleanup_pending,
					   int script_configured)
{
	return is_pd && !ia_cleanup_pending && script_configured;
}

/* Promote a latched notification only after kernel prefix deletion succeeds. */
static inline int
dhcp6c_ia_pd_expiry_callback_promote(int prefix_expiry_pending,
				     int prefix_removed)
{
	return prefix_expiry_pending && prefix_removed;
}

/* A successfully reconciled live lease cancels a deferred expiry notification. */
static inline int
dhcp6c_ia_pd_expiry_callback_cancel_required(int is_pd, int lease_active,
					    int reconciliation_complete)
{
	return is_pd && lease_active && reconciliation_complete;
}

/* Event-loop fallback covers a failed callback whose watchdog could not persist. */
static inline int
dhcp6c_ia_pd_expiry_retry_required(int callback_pending, int timer_present)
{
	return callback_pending && !timer_present;
}

/* Retain the callback's concrete errno; use EIO only when none was set. */
static inline int
dhcp6c_ia_pd_callback_failure_errno(int callback_status,
						      int callback_errno)
{
	/* spawn failure preserves errno; child exit failure has no useful errno. */
	return callback_status < 0 && callback_errno != 0 ?
		callback_errno : EIO;
}
/* EINTR only wakes the event loop; other select failures require shutdown. */
static inline int
dhcp6c_ia_select_failure_requires_shutdown(int select_result, int interrupted)
{
	return select_result < 0 && !interrupted;
}

/* Drain kernel cleanup retries before a SIGTERM shutdown may exit. */
static inline int dhcp6c_ia_shutdown_ready(int pending_ias, int pending_events)
{
	return pending_ias == 0 && pending_events == 0;
}

/* Do not start a new exchange while shutting down or draining for reload. */
static inline int dhcp6c_ia_client_start_allowed(int shutting_down,
						 int restart_pending)
{
	return !shutting_down && !restart_pending;
}

/* Do not reuse the old IAID until old IA and Release events drain. */
static inline int dhcp6c_ia_restart_ready(int pending_ias, int pending_events)
{
	return pending_ias == 0 && pending_events == 0;
}

/*
 * Keep server lease deadlines tied to the first accepted processing of a
 * Reply. The same event/XID can be replayed while IA publication or the
 * configuration callback is being retried.
 */
struct dhcp6c_ia_reply_state {
	uint32_t xid;
	uint32_t t1;
	uint32_t t2;
	unsigned int xid_valid;
	unsigned int applied;
	unsigned int t1_relative;
	unsigned int t2_relative;
	unsigned long long received_ms;
	unsigned long long applied_ms;
};

static inline int
dhcp6c_ia_reply_begin(struct dhcp6c_ia_reply_state *state, uint32_t xid,
		      unsigned long long now_ms)
{
	if (state == NULL)
		return 0;
	if (state->xid_valid && state->xid == xid)
		return 0;
	state->xid = xid;
	state->t1 = 0U;
	state->t2 = 0U;
	state->xid_valid = 1;
	state->applied = 0;
	state->t1_relative = 0;
	state->t2_relative = 0;
	state->received_ms = now_ms;
	state->applied_ms = 0ULL;
	return 1;
}

static inline int
dhcp6c_ia_reply_should_skip(const struct dhcp6c_ia_reply_state *state,
			    uint32_t xid)
{
	return state != NULL && state->xid_valid &&
		state->xid == xid && state->applied;
}

static inline void
dhcp6c_ia_reply_mark_applied(struct dhcp6c_ia_reply_state *state,
			     uint32_t t1, uint32_t t2,
			     unsigned long long now_ms)
{
	if (state != NULL && !state->applied) {
		state->t1 = t1;
		state->t2 = t2;
		state->applied = 1;
		state->applied_ms = now_ms;
	}
}

static inline unsigned long long
dhcp6c_ia_reply_elapsed_ms(const struct dhcp6c_ia_reply_state *state,
			   unsigned long long now_ms)
{
	if (state == NULL || now_ms <= state->received_ms)
		return 0ULL;
	return now_ms - state->received_ms;
}

static inline unsigned long long
dhcp6c_ia_reply_elapsed_since_apply_ms(
	const struct dhcp6c_ia_reply_state *state, unsigned long long now_ms)
{
	if (state == NULL || !state->applied || now_ms <= state->applied_ms)
		return 0ULL;
	return now_ms - state->applied_ms;
}

static inline uint32_t
dhcp6c_ia_lifetime_remaining(uint32_t lifetime,
			     unsigned long long elapsed_ms,
			     uint32_t infinite_lifetime)
{
	unsigned long long elapsed_seconds;

	if (lifetime == infinite_lifetime)
		return infinite_lifetime;
	elapsed_seconds = elapsed_ms / 1000ULL;
	if (elapsed_seconds >= (unsigned long long)lifetime)
		return 0U;
	return lifetime - (uint32_t)elapsed_seconds;
}

#endif /* DHCP6C_IA_POLICY_H */
