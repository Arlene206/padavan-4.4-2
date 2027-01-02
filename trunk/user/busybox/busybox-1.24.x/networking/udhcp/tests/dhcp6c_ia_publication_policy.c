#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stddef.h>
#include "dhcp6c_ia_policy.h"
#include "dhcp6c_reply_status_policy.h"

struct fake_target {
	int id;
	int installed;
	int failures_left;
	int attempts;
};

static int
reconcile(struct fake_target *targets, size_t count, int server_interface)
{
	size_t i;

	for (i = 0; i < count; ++i) {
		if (!dhcp6c_ia_pd_target_needs_apply(
		    targets[i].id == server_interface, targets[i].installed))
			continue;
		++targets[i].attempts;
		if (targets[i].failures_left > 0) {
			--targets[i].failures_left;
			return EIO;
		}
		targets[i].installed = 1;
	}
	return 0;
}

static void
test_partial_pd_failure_is_retried_without_reapplying_successes(void)
{
	struct fake_target targets[] = {
		{ 1, 0, 0, 0 }, /* DHCP-facing interface: never assign here */
		{ 2, 0, 0, 0 },
		{ 3, 0, 1, 0 }, /* transient kernel failure on first attempt */
		{ 4, 0, 0, 0 }
	};
	int status;

	status = reconcile(targets, sizeof(targets) / sizeof(targets[0]), 1);
	assert(status == EIO);
	assert(!targets[0].installed && targets[0].attempts == 0);
	assert(targets[1].installed && targets[1].attempts == 1);
	assert(!targets[2].installed && targets[2].attempts == 1);
	assert(!targets[3].installed && targets[3].attempts == 0);

	status = reconcile(targets, sizeof(targets) / sizeof(targets[0]), 1);
	assert(status == 0);
	assert(targets[0].attempts == 0);
	assert(targets[1].installed && targets[1].attempts == 1);
	assert(targets[2].installed && targets[2].attempts == 2);
	assert(targets[3].installed && targets[3].attempts == 1);

	assert(reconcile(targets, sizeof(targets) / sizeof(targets[0]), 1) == 0);
	assert(targets[1].attempts == 1);
	assert(targets[2].attempts == 2);
	assert(targets[3].attempts == 1);
}

static void
test_operation_error_is_retryable(void)
{
	assert(dhcp6c_ia_operation_error(0, EIO) == 0);
	assert(dhcp6c_ia_operation_error(-1, EAGAIN) == EAGAIN);
	assert(dhcp6c_ia_operation_error(-1, 0) == EIO);
	assert(dhcp6c_ia_retry_required(
		dhcp6c_ia_operation_error(-1, ENOMEM)));
	assert(!dhcp6c_ia_retry_required(
		dhcp6c_ia_operation_error(0, 0)));
}

static void
test_authparam_failure_keeps_reply_retryable(void)
{
	assert(dhcp6c_ia_auth_failure_status(-1, ENOMEM, 0, 0) == ENOMEM);
	assert(dhcp6c_ia_auth_failure_status(-1, ENOMEM, -1, EBUSY) == ENOMEM);
	assert(dhcp6c_ia_auth_failure_status(-1, 0, -1, EBUSY) == EIO);
	assert(dhcp6c_ia_retry_required(
		dhcp6c_ia_auth_failure_status(-1, ENOMEM, 0, 0)));
	assert(dhcp6c_ia_retry_required(
		dhcp6c_ia_auth_failure_status(-1, ENOMEM, -1, EBUSY)));
}

static void
test_invalidated_ia_cleanup_failure_keeps_reply_retryable(void)
{
	int cleanup_error = dhcp6c_ia_operation_error(-1, EBUSY);

	assert(cleanup_error == EBUSY);
	assert(dhcp6c_ia_retry_required(cleanup_error));
	assert(!dhcp6c_ia_retry_required(dhcp6c_ia_operation_error(0, EIO)));
}

static void
test_control_socket_open_failure_is_retryable(void)
{
	static const int errors[] = { EMFILE, ENODEV, ENXIO, 0 };
	size_t i;

	for (i = 0; i < sizeof(errors) / sizeof(errors[0]); ++i) {
		assert(dhcp6c_ia_retry_required(
			dhcp6c_ia_operation_error(-1, errors[i])));
	}
}

static void
test_nobinding_is_detected_before_ia_suboption_application(void)
{
	assert(dhcp6c_ia_nobinding_requires_request(1, 1));
	assert(dhcp6c_ia_nobinding_requires_request(1, 1)); /* Renew and Rebind */
	assert(!dhcp6c_ia_nobinding_requires_request(0, 1));
	assert(!dhcp6c_ia_nobinding_requires_request(1, 0));
	assert(!dhcp6c_ia_nobinding_requires_request(0, 0));
}

static void
test_first_error_and_retry_gate(void)
{
	int status = 0;
	status = dhcp6c_ia_first_error(status, EIO);
	status = dhcp6c_ia_first_error(status, EINVAL);
	assert(status == EIO);
	assert(dhcp6c_ia_retry_required(status));
	assert(!dhcp6c_ia_retry_required(0));
	assert(dhcp6c_ia_first_error(0, 0) == 0);
}

struct fake_remove_target {
	int pending;
	int error;
	int attempts;
};

static int
remove_targets(struct fake_remove_target *targets, size_t count)
{
	size_t i;
	int first_error = 0;

	for (i = 0; i < count; ++i) {
		if (!targets[i].pending)
			continue;
		++targets[i].attempts;
		if (!dhcp6c_ia_ifaddr_change_complete(0, targets[i].error, 1)) {
			first_error = dhcp6c_ia_first_error(
				first_error, targets[i].error ? targets[i].error : EIO);
			continue;
		}
		targets[i].pending = 0;
	}
	return first_error;
}

static void
test_failed_address_removal_is_retained_and_retried(void)
{
	struct fake_remove_target targets[] = {
		{ 1, 0, 0 },
		{ 1, EIO, 0 },
		{ 1, ENOENT, 0 }
	};

	assert(remove_targets(targets, sizeof(targets) / sizeof(targets[0])) == EIO);
	assert(!targets[0].pending && targets[0].attempts == 1);
	assert(targets[1].pending && targets[1].attempts == 1);
	assert(!targets[2].pending && targets[2].attempts == 1);

	targets[1].error = 0;
	assert(remove_targets(targets, sizeof(targets) / sizeof(targets[0])) == 0);
	assert(!targets[1].pending && targets[1].attempts == 2);
	assert(remove_targets(targets, sizeof(targets) / sizeof(targets[0])) == 0);
	assert(targets[0].attempts == 1 && targets[1].attempts == 2);
	assert(targets[2].attempts == 1);
}

static void
test_multiple_pd_cleanup_failures_preserve_first_error(void)
{
	struct fake_remove_target targets[] = {
		{ 1, EBUSY, 0 },
		{ 1, EINVAL, 0 },
		{ 1, EIO, 0 }
	};

	assert(remove_targets(targets, sizeof(targets) / sizeof(targets[0])) == EBUSY);
	assert(targets[0].attempts == 1 && targets[0].pending);
	assert(targets[1].attempts == 1 && targets[1].pending);
	assert(targets[2].attempts == 1 && targets[2].pending);
}

static void
test_missing_pd_interfaces_complete_cleanup(void)
{
	struct fake_remove_target targets[] = {
		{ 1, ENODEV, 0 },
		{ 1, EIO, 0 },
		{ 1, ENXIO, 0 }
	};

	/* Removed downstream links are complete; real I/O failures still retry. */
	assert(remove_targets(targets, sizeof(targets) / sizeof(targets[0])) == EIO);
	assert(!targets[0].pending && targets[0].attempts == 1);
	assert(targets[1].pending && targets[1].attempts == 1);
	assert(!targets[2].pending && targets[2].attempts == 1);
}

static void
test_address_change_absent_and_duplicate_errors(void)
{
	assert(DHCP6C_IA_CLEANUP_RETRY_DELAY_MS == 5000ULL);
	assert(dhcp6c_ia_ifaddr_change_complete(1, 0, 0));
	assert(!dhcp6c_ia_ifaddr_change_complete(1, EEXIST, 0));
	assert(dhcp6c_ia_ifaddr_change_complete(1, EEXIST, 1));
	assert(!dhcp6c_ia_ifaddr_change_complete(1, ENOENT, 1));
	assert(dhcp6c_ia_ifaddr_change_complete(0, 0, 0));
	assert(dhcp6c_ia_ifaddr_change_complete(0, ENOENT, 0));
	assert(dhcp6c_ia_ifaddr_change_complete(0, EADDRNOTAVAIL, 0));
	assert(!dhcp6c_ia_ifaddr_change_complete(0, EEXIST, 1));
	assert(!dhcp6c_ia_ifaddr_change_complete(0, EIO, 1));
	assert(dhcp6c_ia_ifaddr_change_complete(0, ENODEV, 1));
	assert(dhcp6c_ia_ifaddr_change_complete(0, ENXIO, 1));
	assert(!dhcp6c_ia_ifaddr_change_complete(1, ENODEV, 1));
	assert(!dhcp6c_ia_ifaddr_change_complete(1, ENXIO, 1));
}

static void
test_missing_interface_completes_pending_address_removal(void)
{
	struct fake_remove_target target = { 1, ENODEV, 0 };

	assert(remove_targets(&target, 1) == 0);
	assert(!target.pending && target.attempts == 1);

	target.pending = 1;
	target.error = ENXIO;
	target.attempts = 0;
	assert(remove_targets(&target, 1) == 0);
	assert(!target.pending && target.attempts == 1);

	target.pending = 1;
	target.error = EIO;
	target.attempts = 0;
	assert(remove_targets(&target, 1) == EIO);
	assert(target.pending && target.attempts == 1);
}

static void
test_shutdown_waits_for_ia_cleanup_and_release_events(void)
{
	assert(!dhcp6c_ia_shutdown_ready(1, 0));
	assert(!dhcp6c_ia_shutdown_ready(0, 1));
	assert(!dhcp6c_ia_shutdown_ready(1, 1));
	assert(dhcp6c_ia_shutdown_ready(0, 0));
	assert(dhcp6c_ia_select_failure_requires_shutdown(-1, 0));
	assert(!dhcp6c_ia_select_failure_requires_shutdown(-1, 1));
	assert(!dhcp6c_ia_select_failure_requires_shutdown(0, 0));
	assert(!dhcp6c_ia_select_failure_requires_shutdown(1, 0));
	assert(dhcp6c_ia_client_start_allowed(0, 0));
	assert(!dhcp6c_ia_client_start_allowed(1, 0));
	assert(!dhcp6c_ia_client_start_allowed(0, 1));
	assert(!dhcp6c_ia_client_start_allowed(1, 1));
}


static void
test_release_completion_waits_for_pending_kernel_cleanup(void)
{
	/* RELEASE Reply/timeout removes its event before cleanup timers finish. */
	assert(!dhcp6c_ia_shutdown_ready(1, 0));
	assert(!dhcp6c_ia_shutdown_ready(1, 1));
	assert(!dhcp6c_ia_shutdown_ready(0, 1));
	assert(dhcp6c_ia_shutdown_ready(0, 0));
}

static void
test_config_reload_waits_for_pending_ia_and_release_cleanup(void)
{
	assert(!dhcp6c_ia_restart_ready(1, 0));
	assert(!dhcp6c_ia_restart_ready(0, 1));
	assert(!dhcp6c_ia_restart_ready(1, 1));
	assert(dhcp6c_ia_restart_ready(0, 0));
}

static void
test_retryable_top_level_reply_status_keeps_transaction(void)
{
	assert(dhcp6c_reply_status_requires_retry(1U)); /* UnspecFail */
	assert(dhcp6c_reply_status_requires_retry(5U)); /* UseMulticast */
	assert(!dhcp6c_reply_status_requires_retry(0U));
	assert(!dhcp6c_reply_status_requires_retry(2U));
	assert(!dhcp6c_reply_status_requires_retry(3U));
	assert(!dhcp6c_reply_status_requires_retry(4U));
	assert(!dhcp6c_reply_status_requires_retry(6U));
	assert(!dhcp6c_reply_status_requires_retry(7U));

	assert(dhcp6c_reply_status_is_unspecfail(1U));
	assert(!dhcp6c_reply_status_is_unspecfail(5U));
	assert(!dhcp6c_reply_status_is_unspecfail(0U));

	/* Existing REQUEST MRC is retained; only unbounded exchanges are capped. */
	assert(dhcp6c_reply_status_retry_limit(10L, 3L) == 10L);
	assert(dhcp6c_reply_status_retry_limit(0L, 0L) == 11L);
	assert(dhcp6c_reply_status_retry_limit(0L, 4L) == 15L);
	assert(dhcp6c_reply_status_retry_limit(0L, -1L) == 11L);
	assert(dhcp6c_reply_status_retry_limit(0L, LONG_MAX - 11L) == LONG_MAX);
	assert(dhcp6c_reply_status_retry_limit(0L, LONG_MAX) == LONG_MAX);

	/*
	 * client6_timo() increments timeouts and checks the MRC before sending.
	 * Verify the resulting cap permits exactly ten new transmissions,
	 * both before and after earlier retransmissions in the same exchange.
	 */
	{
		long timeouts = 0L;
		long retry_limit = dhcp6c_reply_status_retry_limit(0L, timeouts);
		long retransmissions = 0L;

		for (;;) {
			++timeouts;
			if (timeouts >= retry_limit)
				break;
			++retransmissions;
		}
		assert(retransmissions ==
		       DHCP6C_REPLY_STATUS_EXTRA_RETRANSMISSIONS);
	}
	{
		long timeouts = 4L;
		long retry_limit = dhcp6c_reply_status_retry_limit(0L, timeouts);
		long retransmissions = 0L;

		for (;;) {
			++timeouts;
			if (timeouts >= retry_limit)
				break;
			++retransmissions;
		}
		assert(retransmissions ==
		       DHCP6C_REPLY_STATUS_EXTRA_RETRANSMISSIONS);
	}
}

static void
test_no_resource_status_rejects_IA_leases(void)
{
	assert(dhcp6c_ia_status_allows_lease_update(0U));
	assert(dhcp6c_ia_status_allows_lease_update(1U));
	assert(!dhcp6c_ia_status_allows_lease_update(2U));
	assert(dhcp6c_ia_status_allows_lease_update(3U));
	assert(dhcp6c_ia_status_allows_lease_update(4U));
	assert(dhcp6c_ia_status_allows_lease_update(5U));
	assert(!dhcp6c_ia_status_allows_lease_update(6U));
	assert(dhcp6c_ia_status_allows_lease_update(7U));
}

static void
test_nested_resource_status_requires_success_before_lease_update(void)
{
	/* Only the NUM16 representation of the Status Code option is applicable. */
	assert(dhcp6c_ia_resource_status_entry_is_applicable(1, 1));
	assert(!dhcp6c_ia_resource_status_entry_is_applicable(0, 1));
	assert(!dhcp6c_ia_resource_status_entry_is_applicable(1, 0));
	assert(!dhcp6c_ia_resource_status_entry_is_applicable(0, 0));

	/* No nested Status Code is implicit Success; explicit failures are not. */
	assert(dhcp6c_ia_resource_status_allows_lease_update(0U));
	assert(!dhcp6c_ia_resource_status_allows_lease_update(1U));
	assert(!dhcp6c_ia_resource_status_allows_lease_update(2U));
	assert(!dhcp6c_ia_resource_status_allows_lease_update(3U));
	assert(!dhcp6c_ia_resource_status_allows_lease_update(4U));
	assert(!dhcp6c_ia_resource_status_allows_lease_update(5U));
	assert(!dhcp6c_ia_resource_status_allows_lease_update(6U));
	assert(!dhcp6c_ia_resource_status_allows_lease_update(7U));
	assert(!dhcp6c_ia_resource_status_allows_lease_update(0xffffU));
}

static void
test_invalid_ia_timer_values_discard_only_that_ia(void)
{
	assert(dhcp6c_ia_timer_values_valid(0U, 0U));
	assert(dhcp6c_ia_timer_values_valid(1800U, 0U));
	assert(dhcp6c_ia_timer_values_valid(0U, 1U));
	assert(dhcp6c_ia_timer_values_valid(1800U, 1800U));
	assert(dhcp6c_ia_timer_values_valid(1800U, 3600U));

	/* A nonzero T1 greater than a nonzero T2 rejects just this IA. */
	assert(!dhcp6c_ia_timer_values_valid(3601U, 3600U));
	assert(!dhcp6c_ia_timer_values_valid(0xffffffffU, 0xfffffffeU));
}

static void
test_default_ia_timer_ratios_do_not_overflow(void)
{
	assert(dhcp6c_ia_t2_from_duration(0U) == 0U);
	assert(dhcp6c_ia_t2_from_duration(1U) == 0U);
	assert(dhcp6c_ia_t2_from_duration(5U) == 4U);
	assert(dhcp6c_ia_t2_from_duration(1800U) == 1440U);
	assert(dhcp6c_ia_t2_from_duration(2000000000U) == 1600000000U);
	assert(dhcp6c_ia_t2_from_duration(0xfffffffeU) == 3435973835U);

	assert(dhcp6c_ia_t1_from_t2(0U) == 0U);
	assert(dhcp6c_ia_t1_from_duration(0U) == 0U);
	assert(dhcp6c_ia_t1_from_duration(1U) == 1U);
	assert(dhcp6c_ia_t1_from_duration(2U) == 1U);
	assert(dhcp6c_ia_t1_from_duration(3U) == 1U);
	assert(dhcp6c_ia_t1_from_duration(4U) == 2U);
	assert(dhcp6c_ia_t1_from_t2(1U) == 1U);
	assert(dhcp6c_ia_t1_from_t2(8U) == 5U);
	assert(dhcp6c_ia_t2_after_t1(1800U, 2880U) == 2880U);
	assert(dhcp6c_ia_t2_after_t1(3500U, 2880U) == 3501U);
	assert(dhcp6c_ia_t2_after_t1(0xffffffffU, 2880U) == 0xffffffffU);
	assert(dhcp6c_ia_t2_minimum_if_local(15U, 1, 30U) == 30U);
	assert(dhcp6c_ia_t2_minimum_if_local(15U, 0, 30U) == 15U);
	assert(dhcp6c_ia_t1_from_t2(2000000000U) == 1250000000U);
	assert(dhcp6c_ia_t1_from_t2(0xfffffffeU) == 2684354558U);
}

static void
test_server_timer_values_are_preserved_when_the_other_value_is_local(void)
{
	/* A supplied T1 is never reduced to fit a locally selected T2. */
	assert(dhcp6c_ia_t2_after_t1(3500U, 2880U) == 3501U);

	/* A supplied T2 is not raised to the local minimum. */
	assert(dhcp6c_ia_t2_minimum_if_local(15U, 0, 30U) == 15U);
	assert(dhcp6c_ia_t2_minimum_if_local(15U, 1, 30U) == 30U);

	/* Every nonzero local T2 schedules Renew after at least one second. */
	assert(dhcp6c_ia_t1_from_t2(1U) == 1U);
	assert(dhcp6c_ia_t1_from_t2(2U) == 1U);
	/* With a server T2 of one second, a local T1 derived from a one-second
	 * remaining lifetime must also be nonzero and no later than T2. */
	assert(dhcp6c_ia_t1_from_duration(1U) == 1U);
	assert(dhcp6c_ia_t1_from_duration(1U) <= 1U);
}

static void
test_zero_preferred_lifetime_uses_valid_lifetime_for_local_timers(void)
{
	uint32_t duration, t1, t2;

	duration = dhcp6c_ia_local_timer_duration(0U, 3600U, 30U);
	assert(duration == 3600U);
	t1 = duration / 2U;
	t2 = dhcp6c_ia_t2_from_duration(duration);
	assert(t1 == 1800U && t2 == 2880U);

	/* A server-supplied T2 shorter than the preferred-lifetime fallback
	 * still constrains locally derived T1 without making it immediate. */
	t1 = dhcp6c_ia_t1_from_t2(80U);
	assert(t1 == 50U && t1 != 0U);

	/* A finite T2 can be derived from the valid lifetime when T1 is set. */
	duration = dhcp6c_ia_local_timer_duration(0U, 3600U, 30U);
	t2 = dhcp6c_ia_t2_from_duration(duration);
	assert(t2 == 2880U);

	/* Infinite valid lifetimes remain infinite; exhausted lifetimes still
	 * receive a bounded non-zero schedule rather than an immediate send. */
	assert(dhcp6c_ia_local_timer_duration(
		0U, 0xffffffffU, 30U) == 0xffffffffU);
	assert(dhcp6c_ia_local_timer_duration(0U, 0U, 30U) == 30U);
	assert(dhcp6c_ia_local_timer_duration(
		1800U, 3600U, 30U) == 1800U);

	assert(dhcp6c_ia_valid_lifetime_remaining(
		3600U, 1000ULL, 0xffffffffU) == 3599U);
	assert(dhcp6c_ia_valid_lifetime_remaining(
		3600U, 3600000ULL, 0xffffffffU) == 0U);
	assert(dhcp6c_ia_valid_lifetime_remaining(
		0xffffffffU, ~0ULL, 0xffffffffU) == 0xffffffffU);
}

static void
test_preferred_lifetime_uses_monotonic_elapsed_time(void)
{
	/* Fractional seconds retain the existing whole-second rounding. */
	assert(dhcp6c_ia_preferred_lifetime_remaining(
		7200U, 0ULL, 0xffffffffU) == 7200U);
	assert(dhcp6c_ia_preferred_lifetime_remaining(
		7200U, 999ULL, 0xffffffffU) == 7200U);
	assert(dhcp6c_ia_preferred_lifetime_remaining(
		7200U, 1000ULL, 0xffffffffU) == 7199U);
	assert(dhcp6c_ia_preferred_lifetime_remaining(
		7200U, 2500ULL, 0xffffffffU) == 7198U);
	assert(dhcp6c_ia_preferred_lifetime_remaining(
		7200U, 7200000ULL, 0xffffffffU) == 0U);
	assert(dhcp6c_ia_preferred_lifetime_remaining(
		7200U, 7200001ULL, 0xffffffffU) == 0U);
	assert(dhcp6c_ia_preferred_lifetime_remaining(
		0xfffffffeU, 0ULL, 0xffffffffU) == 0xfffffffeU);
	assert(dhcp6c_ia_preferred_lifetime_remaining(
		0xffffffffU, 0ULL, 0xffffffffU) == 0xffffffffU);
	assert(dhcp6c_ia_preferred_lifetime_remaining(
		0xffffffffU, 1000ULL, 0xffffffffU) == 0xffffffffU);
	assert(dhcp6c_ia_preferred_lifetime_remaining(
		0xffffffffU, ~0ULL, 0xffffffffU) == 0xffffffffU);
}

static void
test_preferred_lifetime_greater_than_valid_is_discarded(void)
{
	const uint32_t infinite = 0xffffffffU;

	assert(dhcp6c_ia_lifetimes_valid(100U, 200U, infinite));
	assert(dhcp6c_ia_lifetimes_valid(200U, 200U, infinite));
	assert(dhcp6c_ia_lifetimes_valid(0U, 0U, infinite));
	assert(dhcp6c_ia_lifetimes_valid(0U, 200U, infinite));
	assert(dhcp6c_ia_lifetimes_valid(200U, infinite, infinite));
	assert(dhcp6c_ia_lifetimes_valid(infinite, infinite, infinite));
	assert(!dhcp6c_ia_lifetimes_valid(201U, 200U, infinite));
	assert(!dhcp6c_ia_lifetimes_valid(infinite, 200U, infinite));
	assert(!dhcp6c_ia_lifetimes_valid(1U, 0U, infinite));
}

static void
test_prefix_expiry_is_required_for_finite_lifetimes(void)
{
	assert(!dhcp6c_ia_prefix_expiry_timer_required(0UL, 0xffffffffUL));
	assert(dhcp6c_ia_prefix_expiry_timer_required(1UL, 0xffffffffUL));
	assert(dhcp6c_ia_prefix_expiry_timer_required(3600UL, 0xffffffffUL));
	assert(dhcp6c_ia_prefix_expiry_timer_required(0xfffffffeUL, 0xffffffffUL));
	assert(!dhcp6c_ia_prefix_expiry_timer_required(0xffffffffUL, 0xffffffffUL));
}

static void
test_only_configured_ia_pd_expiry_requests_lan_reconciliation(void)
{
	assert(dhcp6c_ia_pd_expiry_callback_required(1, 1, 1));
	assert(!dhcp6c_ia_pd_expiry_callback_required(1, 1, 0));
	assert(!dhcp6c_ia_pd_expiry_callback_required(1, 0, 1));
	assert(!dhcp6c_ia_pd_expiry_callback_required(0, 1, 1));
	assert(!dhcp6c_ia_pd_expiry_callback_required(0, 0, 1));
}

static void
test_pd_expiry_notification_survives_prefix_delete_retry(void)
{
	int prefix_expiry_pending;

	prefix_expiry_pending =
		dhcp6c_ia_pd_expiry_callback_latch_required(1, 0, 1);
	assert(prefix_expiry_pending);
	assert(!dhcp6c_ia_pd_expiry_callback_latch_required(1, 1, 1));
	assert(!dhcp6c_ia_pd_expiry_callback_latch_required(0, 0, 1));
	assert(!dhcp6c_ia_pd_expiry_callback_latch_required(1, 0, 0));
	assert(!dhcp6c_ia_pd_expiry_callback_promote(prefix_expiry_pending, 0));
	assert(dhcp6c_ia_pd_expiry_callback_promote(prefix_expiry_pending, 1));
	assert(!dhcp6c_ia_pd_expiry_callback_promote(0, 1));
}

static void
test_pd_expiry_callback_without_timer_is_retried_by_event_loop(void)
{
	assert(dhcp6c_ia_pd_expiry_retry_required(1, 0));
	assert(!dhcp6c_ia_pd_expiry_retry_required(1, 1));
	assert(!dhcp6c_ia_pd_expiry_retry_required(0, 0));
	assert(!dhcp6c_ia_pd_expiry_retry_required(0, 1));
}

static void
test_pd_expiry_callback_preserves_failure_errno(void)
{
	assert(dhcp6c_ia_pd_callback_failure_errno(-1, EAGAIN) == EAGAIN);
	assert(dhcp6c_ia_pd_callback_failure_errno(-1, ENOENT) == ENOENT);
	assert(dhcp6c_ia_pd_callback_failure_errno(-1, 0) == EIO);
	assert(dhcp6c_ia_pd_callback_failure_errno(1, EAGAIN) == EIO);
	assert(dhcp6c_ia_pd_callback_failure_errno(1, 0) == EIO);
}

static void
test_unowned_ia_na_collision_is_never_claimed_or_removed(void)
{
	int address_owned = 0;

	if (dhcp6c_ia_ifaddr_change_complete(1, EEXIST, address_owned))
		address_owned = 1;
	assert(address_owned == 0);
	assert(!dhcp6c_ia_na_address_needs_remove(address_owned));
}

static void
test_owned_ia_na_address_can_be_reconciled_and_removed(void)
{
	int address_owned = 0;

	if (dhcp6c_ia_ifaddr_change_complete(1, 0, address_owned))
		address_owned = 1;
	assert(address_owned == 1);
	assert(dhcp6c_ia_ifaddr_change_complete(1, EEXIST, address_owned));
	assert(dhcp6c_ia_na_address_needs_remove(address_owned));
}

static void
test_nobinding_request_requires_watchdog_before_state_transition(void)
{
	enum { TEST_IAS_RENEW, TEST_IAS_REQUEST };
	int state = TEST_IAS_RENEW;

	/* Timer allocation failure must leave RENEW/REBIND retryable. */
	if (dhcp6c_ia_request_start_allowed(0))
		state = TEST_IAS_REQUEST;
	assert(state == TEST_IAS_RENEW);

	/* Only an available watchdog permits the REQUEST state transition. */
	if (dhcp6c_ia_request_start_allowed(1))
		state = TEST_IAS_REQUEST;
	assert(state == TEST_IAS_REQUEST);
}

static void
test_nobinding_request_has_a_bounded_retry_watchdog(void)
{
	assert(DHCP6C_IA_REQUEST_RETRY_DELAY_MS == 240000ULL);
	assert(dhcp6c_ia_request_retry_delay(1, 1) == 240000ULL);
	assert(dhcp6c_ia_request_retry_delay(0, 1) == 5000ULL);
	assert(dhcp6c_ia_request_retry_delay(1, 0) == 0ULL);
	assert(dhcp6c_ia_request_nobinding_is_duplicate(1, 1));
	assert(!dhcp6c_ia_request_nobinding_is_duplicate(1, 0));
	assert(!dhcp6c_ia_request_nobinding_is_duplicate(0, 1));
}

static void
test_release_preparation_failure_retries_before_local_cleanup(void)
{
	int release_pending = 0;
	int release_started = 0;
	int cleanup_attempts = 0;
	int prepare_attempts = 0;

	assert(DHCP6C_IA_RELEASE_RETRY_DELAY_MS == 5000ULL);
	assert(dhcp6c_ia_release_needs_prepare(release_started, release_pending, 0));

	/* Failed preparation must keep the IA data for a later attempt. */
	++prepare_attempts;
	release_pending = 1;
	assert(dhcp6c_ia_release_retry_delay(release_pending, 1) == 5000ULL);
	assert(!dhcp6c_ia_release_needs_prepare(release_started, release_pending, 1));
	assert(cleanup_attempts == 0);

	/* Repeated allocation failure remains retryable and must not clean early. */
	++prepare_attempts;
	assert(dhcp6c_ia_release_retry_delay(release_pending, 1) == 5000ULL);
	assert(cleanup_attempts == 0);

	/* Once event construction succeeds, local cleanup starts exactly once. */
	++prepare_attempts;
	release_pending = 0;
	release_started = 1;
	++cleanup_attempts;
	assert(dhcp6c_ia_release_retry_delay(release_pending, 1) == 0ULL);
	assert(!dhcp6c_ia_release_needs_prepare(release_started, release_pending, 1));
	assert(prepare_attempts == 3 && cleanup_attempts == 1);

	/* A timerless pending Release must remain retained and be retried by the
	 * main-loop fallback rather than being treated as permanently blocked. */
	release_started = 0;
	release_pending = 1;
	assert(dhcp6c_ia_release_retry_delay(release_pending, 0) == 0ULL);
	assert(dhcp6c_ia_release_timerless_retry_required(0, release_pending, 0));
	assert(!dhcp6c_ia_release_timerless_retry_required(0, release_pending, 1));
	assert(!dhcp6c_ia_release_timerless_retry_required(0, 0, 0));
	/* Release is already sent while prefix cleanup is still pending. */
	assert(!dhcp6c_ia_release_timerless_retry_required(1, release_pending, 0));
	assert(dhcp6c_ia_release_needs_prepare(release_started, release_pending, 0));
	assert(!dhcp6c_ia_release_needs_prepare(release_started, release_pending, 1));
	assert(!dhcp6c_ia_release_needs_prepare(1, release_pending, 0));
	assert(cleanup_attempts == 1);
}

static void
test_prefix_cleanup_retries_without_a_watchdog_timer(void)
{
	assert(dhcp6c_ia_prefix_cleanup_timerless_retry_required(1, 0));
	assert(!dhcp6c_ia_prefix_cleanup_timerless_retry_required(1, 1));
	assert(!dhcp6c_ia_prefix_cleanup_timerless_retry_required(0, 0));
	assert(!dhcp6c_ia_prefix_cleanup_timerless_retry_required(0, 1));
}

static void
test_ia_cleanup_retries_all_remaining_prefixes(void)
{
	/* IA teardown retries later prefixes even if they were never marked. */
	assert(dhcp6c_ia_prefix_cleanup_retry_required(1, 0, 1));
	assert(dhcp6c_ia_prefix_cleanup_retry_required(1, 0, 0));
	assert(dhcp6c_ia_prefix_cleanup_retry_required(1, 1, 1));
	/* Independent expiry retries only after its timerless marker is set. */
	assert(dhcp6c_ia_prefix_cleanup_retry_required(0, 1, 0));
	assert(!dhcp6c_ia_prefix_cleanup_retry_required(0, 1, 1));
	assert(!dhcp6c_ia_prefix_cleanup_retry_required(0, 0, 0));
	assert(!dhcp6c_ia_prefix_cleanup_retry_required(0, 0, 1));
}

static void
test_late_reply_cannot_reuse_ia_during_pending_teardown(void)
{
	assert(dhcp6c_ia_reply_reuse_allowed(0));
	assert(!dhcp6c_ia_reply_reuse_allowed(1));
}

static void
test_successful_lease_refresh_cancels_stale_prefix_cleanup(void)
{
	int cleanup_pending = 1;

	dhcp6c_ia_prefix_cleanup_apply_complete(&cleanup_pending, EIO);
	assert(cleanup_pending == 1);
	dhcp6c_ia_prefix_cleanup_apply_complete(&cleanup_pending, 0);
	assert(cleanup_pending == 0);
	assert(dhcp6c_ia_pd_expiry_callback_cancel_required(1, 1, 1));
	assert(!dhcp6c_ia_pd_expiry_callback_cancel_required(1, 0, 1));
	assert(!dhcp6c_ia_pd_expiry_callback_cancel_required(0, 1, 1));
	assert(!dhcp6c_ia_pd_expiry_callback_cancel_required(1, 1, 0));
	dhcp6c_ia_prefix_cleanup_apply_complete(&cleanup_pending, 0);
	assert(cleanup_pending == 0);
}

static void
test_ia_event_timer_is_retained_until_rebind_is_ready(void)
{
	assert(DHCP6C_IA_EVENT_RETRY_DELAY_MS == 5000ULL);
	assert(dhcp6c_ia_event_timer_action(0, 1, 1) == DHCP6C_IA_EVENT_TIMER_KEEP_T2);
	assert(dhcp6c_ia_event_timer_action(0, 0, 1) == DHCP6C_IA_EVENT_TIMER_KEEP_T2);
	assert(dhcp6c_ia_event_timer_action(1, 0, 1) == DHCP6C_IA_EVENT_TIMER_RETRY_REBIND);
	assert(dhcp6c_ia_event_timer_action(1, 1, 1) == DHCP6C_IA_EVENT_TIMER_REMOVE_REBIND);
	assert(dhcp6c_ia_event_timer_action(1, 0, 0) == DHCP6C_IA_EVENT_TIMER_NONE);
	assert(dhcp6c_ia_event_timer_action(0, 0, 0) == DHCP6C_IA_EVENT_TIMER_NONE);
}

static void
test_same_reply_retry_preserves_first_monotonic_receipt_time(void)
{
	struct dhcp6c_ia_reply_state reply = {0};

	assert(dhcp6c_ia_reply_begin(&reply, 0x123456U, 1000ULL));
	assert(reply.received_ms == 1000ULL);
	assert(!dhcp6c_ia_reply_begin(&reply, 0x123456U, 7000ULL));
	assert(reply.received_ms == 1000ULL);
	assert(dhcp6c_ia_reply_elapsed_ms(&reply, 7000ULL) == 6000ULL);
	assert(dhcp6c_ia_lifetime_remaining(1800U, 6000ULL, 0xffffffffU) == 1794U);
	assert(dhcp6c_ia_lifetime_remaining(30U, 29999ULL, 0xffffffffU) == 1U);
	assert(dhcp6c_ia_lifetime_remaining(30U, 30000ULL, 0xffffffffU) == 0U);
	assert(dhcp6c_ia_lifetime_remaining(0xffffffffU, ~0ULL, 0xffffffffU) ==
	       0xffffffffU);
}

static void
test_fully_applied_reply_is_skipped_until_a_new_xid(void)
{
	struct dhcp6c_ia_reply_state reply = {0};

	assert(dhcp6c_ia_reply_begin(&reply, 0x00abcdefU, 500ULL));
	assert(!dhcp6c_ia_reply_should_skip(&reply, 0x00abcdefU));
	dhcp6c_ia_reply_mark_applied(&reply, 360U, 720U, 1500ULL);
	assert(dhcp6c_ia_reply_should_skip(&reply, 0x00abcdefU));
	assert(dhcp6c_ia_reply_elapsed_since_apply_ms(&reply, 7500ULL) == 6000ULL);
	assert(reply.t1 == 360U && reply.t2 == 720U);
	assert(dhcp6c_ia_reply_begin(&reply, 0x000001U, 9000ULL));
	assert(!dhcp6c_ia_reply_should_skip(&reply, 0x000001U));
	assert(reply.received_ms == 9000ULL && reply.applied_ms == 0ULL);
	assert(reply.t1 == 0U && reply.t2 == 0U);
	assert(reply.t1_relative == 0U && reply.t2_relative == 0U);
}

static void
test_server_and_local_t2_deadlines_do_not_restart_after_delayed_apply(void)
{
	struct dhcp6c_ia_reply_state reply = {0};
	unsigned long long elapsed_reply, elapsed_apply;
	uint32_t t1_remaining, server_t2_remaining, local_t2_remaining;

	assert(dhcp6c_ia_reply_begin(&reply, 77U, 10000ULL));
	dhcp6c_ia_reply_mark_applied(&reply, 0U, 2700U, 610000ULL);
	elapsed_reply = dhcp6c_ia_reply_elapsed_ms(&reply, 1210000ULL);
	elapsed_apply = dhcp6c_ia_reply_elapsed_since_apply_ms(&reply, 1210000ULL);
	t1_remaining = dhcp6c_ia_lifetime_remaining(1800U, elapsed_reply, 0xffffffffU);
	server_t2_remaining = dhcp6c_ia_lifetime_remaining(2700U, elapsed_reply, 0xffffffffU);
	local_t2_remaining = dhcp6c_ia_lifetime_remaining(2700U, elapsed_apply, 0xffffffffU);
	assert(t1_remaining == 600U);
	assert(server_t2_remaining == 1500U);
	assert(local_t2_remaining == 2100U);
}

int
main(void)
{
	test_partial_pd_failure_is_retried_without_reapplying_successes();
	test_operation_error_is_retryable();
	test_authparam_failure_keeps_reply_retryable();
	test_invalidated_ia_cleanup_failure_keeps_reply_retryable();
	test_control_socket_open_failure_is_retryable();
	test_nobinding_is_detected_before_ia_suboption_application();
	test_first_error_and_retry_gate();
	test_retryable_top_level_reply_status_keeps_transaction();
		test_no_resource_status_rejects_IA_leases();
	test_nested_resource_status_requires_success_before_lease_update();
	test_invalid_ia_timer_values_discard_only_that_ia();
	test_default_ia_timer_ratios_do_not_overflow();
	test_server_timer_values_are_preserved_when_the_other_value_is_local();
	test_zero_preferred_lifetime_uses_valid_lifetime_for_local_timers();
	test_preferred_lifetime_uses_monotonic_elapsed_time();
	test_prefix_expiry_is_required_for_finite_lifetimes();
	test_only_configured_ia_pd_expiry_requests_lan_reconciliation();
	test_pd_expiry_notification_survives_prefix_delete_retry();
	test_pd_expiry_callback_without_timer_is_retried_by_event_loop();
	test_pd_expiry_callback_preserves_failure_errno();
	test_preferred_lifetime_greater_than_valid_is_discarded();
	test_failed_address_removal_is_retained_and_retried();
	test_multiple_pd_cleanup_failures_preserve_first_error();
	test_missing_pd_interfaces_complete_cleanup();
	test_shutdown_waits_for_ia_cleanup_and_release_events();
	test_release_completion_waits_for_pending_kernel_cleanup();
	test_config_reload_waits_for_pending_ia_and_release_cleanup();
	test_address_change_absent_and_duplicate_errors();
	test_missing_interface_completes_pending_address_removal();
	test_unowned_ia_na_collision_is_never_claimed_or_removed();
	test_owned_ia_na_address_can_be_reconciled_and_removed();
	test_release_preparation_failure_retries_before_local_cleanup();
	test_prefix_cleanup_retries_without_a_watchdog_timer();
	test_ia_cleanup_retries_all_remaining_prefixes();
	test_late_reply_cannot_reuse_ia_during_pending_teardown();
	test_successful_lease_refresh_cancels_stale_prefix_cleanup();
	test_ia_event_timer_is_retained_until_rebind_is_ready();
	test_nobinding_request_requires_watchdog_before_state_transition();
	test_nobinding_request_has_a_bounded_retry_watchdog();
	test_same_reply_retry_preserves_first_monotonic_receipt_time();
	test_fully_applied_reply_is_skipped_until_a_new_xid();
	test_server_and_local_t2_deadlines_do_not_restart_after_delayed_apply();
	puts("DHCPv6 IA delegated-prefix retry and removal policy: PASS");
	return 0;
}
