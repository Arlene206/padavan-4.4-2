#include <assert.h>
#include <stdio.h>

#include "dhcp6c_rate_limit_policy.h"

static void
test_initial_burst_and_refill(void)
{
	struct dhcp6c_rate_limit_state state = { 0U, 0ULL, 0 };
	unsigned long long wait_ms = 0ULL;
	unsigned int i;

	for (i = 0; i < DHCP6C_RATE_LIMIT_BURST; i++)
		assert(dhcp6c_rate_limit_allow(&state, 0ULL, &wait_ms));
	assert(state.tokens == 0U);
	assert(!dhcp6c_rate_limit_allow(&state, 0ULL, &wait_ms));
	assert(wait_ms == 1000ULL);
	assert(!dhcp6c_rate_limit_allow(&state, 999ULL, &wait_ms));
	assert(wait_ms == 1ULL);
	assert(dhcp6c_rate_limit_allow(&state, 1000ULL, &wait_ms));
	assert(wait_ms == 0ULL);
	assert(!dhcp6c_rate_limit_allow(&state, 1000ULL, &wait_ms));
	assert(wait_ms == 1000ULL);
}

static void
test_idle_period_refills_full_burst(void)
{
	struct dhcp6c_rate_limit_state state = { 0U, 0ULL, 0 };
	unsigned long long wait_ms;
	unsigned int i;

	dhcp6c_rate_limit_reset(&state, 100ULL);
	for (i = 0; i < DHCP6C_RATE_LIMIT_BURST; i++)
		assert(dhcp6c_rate_limit_allow(&state, 100ULL, &wait_ms));
	assert(!dhcp6c_rate_limit_allow(&state, 100ULL, &wait_ms));
	assert(dhcp6c_rate_limit_allow(&state, 20100ULL, &wait_ms));
	for (i = 1; i < DHCP6C_RATE_LIMIT_BURST; i++)
		assert(dhcp6c_rate_limit_allow(&state, 20100ULL, &wait_ms));
	assert(!dhcp6c_rate_limit_allow(&state, 20100ULL, &wait_ms));
}

static void
test_full_bucket_discards_partial_idle_refill_before_burst(void)
{
	struct dhcp6c_rate_limit_state state = { 0U, 0ULL, 0 };
	unsigned long long wait_ms = 0ULL;
	unsigned long long burst_ms = 100ULL +
		DHCP6C_RATE_LIMIT_REFILL_INTERVAL_MS - 1ULL;
	unsigned int i;

	dhcp6c_rate_limit_reset(&state, 100ULL);
	for (i = 0; i < DHCP6C_RATE_LIMIT_BURST; i++)
		assert(dhcp6c_rate_limit_allow(&state, burst_ms, &wait_ms));

	/* The fractional time spent idle while full cannot shorten this wait. */
	assert(!dhcp6c_rate_limit_allow(&state, burst_ms + 1ULL, &wait_ms));
	assert(wait_ms == DHCP6C_RATE_LIMIT_REFILL_INTERVAL_MS - 1ULL);
	assert(!dhcp6c_rate_limit_allow(
		&state, burst_ms + DHCP6C_RATE_LIMIT_REFILL_INTERVAL_MS - 1ULL,
		&wait_ms));
	assert(wait_ms == 1ULL);
	assert(dhcp6c_rate_limit_allow(
		&state, burst_ms + DHCP6C_RATE_LIMIT_REFILL_INTERVAL_MS, &wait_ms));
}

static void
test_interfaces_have_independent_buckets(void)
{
	struct dhcp6c_rate_limit_state first = { 0U, 0ULL, 0 };
	struct dhcp6c_rate_limit_state second = { 0U, 0ULL, 0 };
	unsigned long long wait_ms;
	unsigned int i;

	dhcp6c_rate_limit_reset(&first, 0ULL);
	dhcp6c_rate_limit_reset(&second, 0ULL);
	for (i = 0; i < DHCP6C_RATE_LIMIT_BURST; i++)
		assert(dhcp6c_rate_limit_allow(&first, 0ULL, &wait_ms));
	assert(!dhcp6c_rate_limit_allow(&first, 0ULL, &wait_ms));
	assert(dhcp6c_rate_limit_allow(&second, 0ULL, &wait_ms));
}

static void
test_deferred_solicit_does_not_extend_advertise_collection_window(void)
{
	assert(dhcp6c_rate_limit_advertise_wait_ms(1, 100ULL, 1000ULL) == 0ULL);
	assert(dhcp6c_rate_limit_advertise_wait_ms(0, 100ULL, 1000ULL) == 900ULL);
	assert(dhcp6c_rate_limit_advertise_wait_ms(0, 1000ULL, 1000ULL) == 0ULL);
	assert(dhcp6c_rate_limit_advertise_wait_ms(0, 1001ULL, 1000ULL) == 0ULL);
}

static void
test_accepted_advert_cancels_only_superseded_solicit_retry(void)
{
	assert(dhcp6c_rate_limit_pending_after_advert(1, 1, 1) == 0);
	assert(dhcp6c_rate_limit_pending_after_advert(1, 1, 0) == 1);
	assert(dhcp6c_rate_limit_pending_after_advert(1, 0, 1) == 1);
	assert(dhcp6c_rate_limit_pending_after_advert(0, 1, 1) == 0);
}

static void
test_valid_reply_cancels_deferred_retransmit_before_local_retry(void)
{
	assert(dhcp6c_rate_limit_pending_after_valid_reply(1, 1) == 0);
	assert(dhcp6c_rate_limit_pending_after_valid_reply(0, 1) == 0);
	assert(dhcp6c_rate_limit_pending_after_valid_reply(1, 0) == 1);
}

static void
test_clock_rollback_does_not_mint_tokens(void)
{
	struct dhcp6c_rate_limit_state state = { 0U, 0ULL, 0 };
	unsigned long long wait_ms;
	unsigned int i;

	dhcp6c_rate_limit_reset(&state, 1000ULL);
	for (i = 0; i < DHCP6C_RATE_LIMIT_BURST; i++)
		assert(dhcp6c_rate_limit_allow(&state, 1000ULL, &wait_ms));
	assert(!dhcp6c_rate_limit_allow(&state, 500ULL, &wait_ms));
	assert(wait_ms == 1000ULL);
	assert(!dhcp6c_rate_limit_allow(&state, 1999ULL, &wait_ms));
	assert(wait_ms == 1ULL);
	assert(dhcp6c_rate_limit_allow(&state, 2000ULL, &wait_ms));
}

int
main(void)
{
	test_initial_burst_and_refill();
	test_idle_period_refills_full_burst();
	test_full_bucket_discards_partial_idle_refill_before_burst();
	test_interfaces_have_independent_buckets();
	test_accepted_advert_cancels_only_superseded_solicit_retry();
	test_deferred_solicit_does_not_extend_advertise_collection_window();
	test_valid_reply_cancels_deferred_retransmit_before_local_retry();
	test_clock_rollback_does_not_mint_tokens();
	puts("DHCPv6 transmit rate-limit policy: PASS");
	return 0;
}
