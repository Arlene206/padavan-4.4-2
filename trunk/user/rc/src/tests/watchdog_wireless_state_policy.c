#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "watchdog_wireless_state_policy.h"
static void test_snapshot_preserves_cache_on_backend_error(void)
{
	int cached = 1;
	assert(watchdog_wireless_state_snapshot(EIO, 0, &cached) == EIO);
	assert(cached == 1);
	assert(watchdog_wireless_state_snapshot(EACCES, 0, &cached) == EACCES);
	assert(cached == 1);
}
static void test_snapshot_rejects_unknown_values_without_mutating_cache(void)
{
	int cached = 0;
	assert(watchdog_wireless_state_snapshot(0, -1, &cached) == EINVAL);
	assert(cached == 0);
	assert(watchdog_wireless_state_snapshot(0, 2, &cached) == EINVAL);
	assert(cached == 0);
	assert(watchdog_wireless_state_snapshot(0, 1, NULL) == EINVAL);
}
static void test_verified_snapshot_updates_cache(void)
{
	int cached = -1;
	assert(watchdog_wireless_state_snapshot(0, 1, &cached) == 0);
	assert(cached == 1);
	assert(watchdog_wireless_state_snapshot(0, 0, &cached) == 0);
	assert(cached == 0);
}
static void test_notifications_require_known_state_changes(void)
{
	int requested = -1, changed = 0;
	assert(watchdog_wireless_state_change(0, 0, 1, &requested, &changed) == 0);
	assert(requested == 1 && changed == 1);
	assert(watchdog_wireless_state_change(0, 1, 1, &requested, &changed) == 0);
	assert(requested == 1 && changed == 0);
	assert(watchdog_wireless_state_change(0, -1, 0, &requested, &changed) == 0);
	assert(requested == 0 && changed == 1);
}
static void test_failed_guest_snapshot_preserves_cache_and_never_requests_on(void)
{
	int requested = 0, changed = 1;
	assert(watchdog_wireless_state_change(EIO, 0, 1, &requested, &changed) == EIO);
	assert(requested == 0 && changed == 0);
	assert(watchdog_wireless_state_change(EACCES, -1, 1, &requested, &changed) == EACCES);
	assert(requested == -1 && changed == 0);
}
static void test_unknown_guest_value_preserves_cache(void)
{
	int requested = 1, changed = 1;
	assert(watchdog_wireless_state_change(0, 0, -1, &requested, &changed) == EINVAL);
	assert(requested == 0 && changed == 0);
	assert(watchdog_wireless_state_change(0, 1, 2, &requested, &changed) == EINVAL);
	assert(requested == 1 && changed == 0);
}
static void test_reload_marker_read_errors_are_not_treated_as_clear(void)
{
	int reload = 1;
	assert(watchdog_wireless_reload_marker_status(EIO, 0, &reload) == EIO);
	assert(reload == 0);
	assert(watchdog_wireless_reload_marker_status(EACCES, 1, &reload) == EACCES);
	assert(reload == 0);
	assert(watchdog_wireless_reload_marker_status(0, 0, &reload) == 0);
	assert(reload == 0);
	assert(watchdog_wireless_reload_marker_status(0, 1, &reload) == 0);
	assert(reload == 1);
}
static void test_reload_marker_clear_pending_survives_failed_readback(void)
{
	assert(watchdog_wireless_reload_marker_reset_pending_after_read(0, 1, 0));
	assert(watchdog_wireless_reload_marker_reset_pending_after_read(EIO, 0, 1));
	assert(watchdog_wireless_reload_marker_reset_pending_after_read(0, 0, 1));
	assert(!watchdog_wireless_reload_marker_reset_pending_after_read(0, 0, 0));
	assert(!watchdog_wireless_reload_marker_reset_pending_after_read(EACCES, 1, 0));
	assert(watchdog_wireless_reload_marker_reset_pending_after_read(0, 2, 1));
	assert(!watchdog_wireless_reload_marker_reset_pending_after_read(0, 2, 0));
}

static void test_reload_marker_write_failure_requires_confirmed_clear(void)
{
	/* A successful setter is authoritative; no readback is needed. */
	assert(watchdog_wireless_reload_marker_write_allows_cache_reset(0, EIO, 1));

	/* A late close/lock error is safe only after a checked zero readback. */
	assert(watchdog_wireless_reload_marker_write_allows_cache_reset(EIO, 0, 0));
	assert(!watchdog_wireless_reload_marker_write_allows_cache_reset(EIO, 0, 1));
	assert(!watchdog_wireless_reload_marker_write_allows_cache_reset(EIO, EACCES, 0));
	assert(!watchdog_wireless_reload_marker_write_allows_cache_reset(EIO, 0, 2));
}

static void test_reload_marker_write_failure_gates_manual_cache_refresh(void)
{
	int radio_cache = 0;
	int guest_cache = 1;

	/* A retained marker or unreadable readback must preserve the old cache. */
	if (watchdog_wireless_reload_marker_write_allows_cache_reset(EIO, EACCES, 0)) {
		radio_cache = 1;
		guest_cache = 0;
	}
	assert(radio_cache == 0 && guest_cache == 1);
	if (watchdog_wireless_reload_marker_write_allows_cache_reset(EIO, 0, 1)) {
		radio_cache = 1;
		guest_cache = 0;
	}
	assert(radio_cache == 0 && guest_cache == 1);

	/* Only a checked zero readback makes the manual snapshot publishable. */
	if (watchdog_wireless_reload_marker_write_allows_cache_reset(EIO, 0, 0)) {
		radio_cache = 1;
		guest_cache = 0;
	}
	assert(radio_cache == 1 && guest_cache == 0);
}

static void test_manual_cache_clear_failure_sets_shared_scheduler_pending(void)
{
	int pending = 0;
	int radio_cache = 0, guest_cache = 1;

	/* The manual path cannot confirm whether a failed clear committed. */
	pending = watchdog_wireless_reload_marker_retry_pending_after_write(
		EIO, EACCES, 0);
	assert(pending == 1);

	/* A later scheduler read error must retain that pending invalidation. */
	pending = watchdog_wireless_reload_marker_reset_pending_after_read(
		EIO, 0, pending);
	assert(pending == 1);

	/* A later checked zero read consumes the shared latch and invalidates both. */
	pending = watchdog_wireless_reload_marker_reset_pending_after_read(
		0, 0, pending);
	assert(pending == 1);
	if (pending) {
		radio_cache = -1;
		guest_cache = -1;
		pending = 0;
	}
	assert(radio_cache == -1 && guest_cache == -1 && pending == 0);

	/* A same-tick checked zero read needs no deferred reconciliation. */
	assert(!watchdog_wireless_reload_marker_retry_pending_after_write(
		EIO, 0, 0));

	/* Successful writes are authoritative even if readback is unavailable. */
	assert(!watchdog_wireless_reload_marker_retry_pending_after_write(
		0, EACCES, 1));

	/* An invalid marker is UNKNOWN, not proof that the clear completed. */
	assert(watchdog_wireless_reload_marker_retry_pending_after_write(
		EIO, 0, 2));
	assert(watchdog_wireless_reload_marker_retry_pending_after_write(
		EIO, 0, -1));
}

static void test_reload_marker_rejects_non_boolean_values(void)
{
	int reload = 1;
	assert(watchdog_wireless_reload_marker_status(0, 2, &reload) == EINVAL);
	assert(reload == 0);
	assert(watchdog_wireless_reload_marker_status(0, -1, &reload) == EINVAL);
	assert(reload == 0);
	assert(watchdog_wireless_reload_marker_status(0, 1, NULL) == EINVAL);
}

static void test_invalid_schedule_config_requests_fail_closed_off(void)
{
	int requested = 1, changed = 0;

	assert(watchdog_wireless_schedule_config_error_tag(EINVAL) == -EINVAL);
	assert(watchdog_wireless_schedule_config_error_tag(ENAMETOOLONG) ==
	       -ENAMETOOLONG);
	assert(watchdog_wireless_schedule_config_error_tag(EIO) == EIO);
	assert(watchdog_wireless_schedule_config_error_requires_shutdown(-EINVAL));
	assert(watchdog_wireless_schedule_config_error_requires_shutdown(-ENAMETOOLONG));
	assert(!watchdog_wireless_schedule_config_error_requires_shutdown(EINVAL));
	assert(!watchdog_wireless_schedule_config_error_requires_shutdown(ENAMETOOLONG));
	assert(!watchdog_wireless_schedule_config_error_requires_shutdown(EOVERFLOW));
	assert(!watchdog_wireless_schedule_config_error_requires_shutdown(EIO));
	assert(!watchdog_wireless_schedule_config_error_requires_shutdown(EACCES));

	assert(watchdog_wireless_state_change(0, 1, 0, &requested, &changed) == 0);
	assert(requested == 0 && changed == 1);
	assert(watchdog_wireless_state_change(0, -1, 0, &requested, &changed) == 0);
	assert(requested == 0 && changed == 1);
	assert(watchdog_wireless_state_change(0, 0, 0, &requested, &changed) == 0);
	assert(requested == 0 && changed == 0);
}

static void test_transaction_einval_preserves_wireless_cache(void)
{
	int requested = 0, changed = 1;
	int status = EINVAL;

	/* Transaction begin/end errno is UNKNOWN, not invalid schedule data. */
	assert(!watchdog_wireless_schedule_config_error_requires_shutdown(status));
	assert(watchdog_wireless_state_change(status, 1, 0,
					      &requested, &changed) == EINVAL);
	assert(requested == 1 && changed == 0);
}

static void test_transaction_enametoolong_preserves_wireless_cache(void)
{
	int requested = 0, changed = 1;
	int status = ENAMETOOLONG;

	/* Raw backend errors bypass the parser/copy error tag. */
	assert(!watchdog_wireless_schedule_config_error_requires_shutdown(status));
	assert(watchdog_wireless_state_change(status, 1, 0,
					      &requested, &changed) == ENAMETOOLONG);
	assert(requested == 1 && changed == 0);
}

static void test_guest_enable_flag_errors_keep_their_origin(void)
{
	/* A raw read error is transient, even when errno matches truncation. */
	assert(watchdog_wireless_guest_enable_status(EIO, 0) == EIO);
	assert(watchdog_wireless_guest_enable_status(ENAMETOOLONG, 0) ==
	       ENAMETOOLONG);

	/* Checked-copy overflow and malformed parsed values fail closed. */
	assert(watchdog_wireless_guest_enable_status(-ENAMETOOLONG, 0) ==
	       -ENAMETOOLONG);
	assert(watchdog_wireless_guest_enable_status(0, EINVAL) == -EINVAL);
	assert(watchdog_wireless_guest_enable_status(0, EIO) == EIO);
}

static void test_time_conversion_overflow_preserves_cached_state(void)
{
	int requested = 0, changed = 1;

	/* localtime() may report EOVERFLOW; never force OFF on that transient error. */
	assert(watchdog_wireless_state_change(
		EOVERFLOW, 1, 0, &requested, &changed) == EOVERFLOW);
	assert(requested == 1 && changed == 0);
}

static void test_guest_on_waits_for_verified_main_ap(void)
{
	int requested = 0, changed = 1;
	int cached_guest = 0;
	int status;

	status = watchdog_wireless_guest_main_ready_status(1, 0, 0);
	assert(status == -ENETDOWN);
	assert(watchdog_wireless_state_change(status, cached_guest, 1,
					      &requested, &changed) == -ENETDOWN);
	assert(requested == cached_guest && changed == 0);

	status = watchdog_wireless_guest_main_ready_status(1, -EIO, 0);
	assert(status == -EIO);
	assert(watchdog_wireless_state_change(status, cached_guest, 1,
					      &requested, &changed) == -EIO);
	assert(requested == cached_guest && changed == 0);

	status = watchdog_wireless_guest_main_ready_status(1, 0, 1);
	assert(status == 0);
	assert(watchdog_wireless_state_change(status, cached_guest, 1,
					      &requested, &changed) == 0);
	assert(requested == 1 && changed == 1);

	assert(watchdog_wireless_guest_main_ready_status(0, -EIO, 0) == 0);
	assert(watchdog_wireless_guest_main_ready_status(0, 0, 0) == 0);
	assert(watchdog_wireless_guest_main_ready_status(1, 0, 2) == -EINVAL);
	assert(watchdog_wireless_guest_main_ready_status(-1, 0, 1) == -EINVAL);
}

static void
test_disabled_band_invalidates_guest_cache(void)
{
	int guest_cache = 1;
	int previous_guest_error = EIO;

	assert(watchdog_wireless_disabled_band_guest_cache_reset_required(0, 0));
	if (watchdog_wireless_disabled_band_guest_cache_reset_required(0, 0)) {
		guest_cache = -1;
		previous_guest_error = 0;
	}
	assert(guest_cache == -1 && previous_guest_error == 0);

	/* Other states retain the existing scheduler's normal reconciliation. */
	assert(!watchdog_wireless_disabled_band_guest_cache_reset_required(0, 1));
	assert(!watchdog_wireless_disabled_band_guest_cache_reset_required(1, 0));
	assert(!watchdog_wireless_disabled_band_guest_cache_reset_required(1, 1));
}

int main(void)
{
	test_snapshot_preserves_cache_on_backend_error();
	test_snapshot_rejects_unknown_values_without_mutating_cache();
	test_verified_snapshot_updates_cache();
	test_notifications_require_known_state_changes();
	test_guest_on_waits_for_verified_main_ap();
	test_failed_guest_snapshot_preserves_cache_and_never_requests_on();
	test_unknown_guest_value_preserves_cache();
	test_reload_marker_read_errors_are_not_treated_as_clear();
	test_reload_marker_clear_pending_survives_failed_readback();
	test_reload_marker_write_failure_requires_confirmed_clear();
	test_reload_marker_write_failure_gates_manual_cache_refresh();
	test_manual_cache_clear_failure_sets_shared_scheduler_pending();
	test_reload_marker_rejects_non_boolean_values();
	test_invalid_schedule_config_requests_fail_closed_off();
	test_transaction_einval_preserves_wireless_cache();
	test_transaction_enametoolong_preserves_wireless_cache();
	test_guest_enable_flag_errors_keep_their_origin();
	test_time_conversion_overflow_preserves_cached_state();
	test_disabled_band_invalidates_guest_cache();
	puts("watchdog wireless tri-state cache policy: PASS");
	return 0;
}
