/* DHCPv6 client transmit rate-limiting policy (RFC 9915 Section 14.1). */
#ifndef DHCP6C_RATE_LIMIT_POLICY_H
#define DHCP6C_RATE_LIMIT_POLICY_H

#ifndef DHCP6C_RATE_LIMIT_BURST
#define DHCP6C_RATE_LIMIT_BURST 20U
#endif

#ifndef DHCP6C_RATE_LIMIT_REFILL_INTERVAL_MS
#define DHCP6C_RATE_LIMIT_REFILL_INTERVAL_MS 1000ULL
#endif

#if DHCP6C_RATE_LIMIT_BURST < 1
#error "DHCPv6 rate-limit burst must be non-zero"
#endif

#if DHCP6C_RATE_LIMIT_REFILL_INTERVAL_MS < 1
#error "DHCPv6 rate-limit refill interval must be non-zero"
#endif

struct dhcp6c_rate_limit_state {
	unsigned int tokens;
	unsigned long long last_refill_ms;
	int initialized;
};

/* A valid Advertise replaces a queued retry only for its Solicit exchange. */
static inline int
dhcp6c_rate_limit_pending_after_advert(int pending, int accepted, int soliciting)
{
	return pending && !(accepted && soliciting);
}

/* A deferred Solicit already passed its retransmission deadline. */
static inline unsigned long long
dhcp6c_rate_limit_advertise_wait_ms(int deferred_solicit,
	unsigned long long elapsed_ms, unsigned long long init_retrans_ms)
{
	if (deferred_solicit || elapsed_ms > init_retrans_ms)
		return 0ULL;
	return init_retrans_ms - elapsed_ms;
}

/* An accepted Reply supersedes any queued retransmission of that exchange. */
static inline int
dhcp6c_rate_limit_pending_after_valid_reply(int pending, int valid_reply)
{
	return pending && !valid_reply;
}

static inline void
dhcp6c_rate_limit_reset(struct dhcp6c_rate_limit_state *state,
	unsigned long long now_ms)
{
	state->tokens = DHCP6C_RATE_LIMIT_BURST;
	state->last_refill_ms = now_ms;
	state->initialized = 1;
}

static inline int
dhcp6c_rate_limit_allow(struct dhcp6c_rate_limit_state *state,
	unsigned long long now_ms, unsigned long long *wait_ms)
{
	unsigned long long elapsed_ms;
	unsigned long long refill_tokens;

	if (!state->initialized) {
		dhcp6c_rate_limit_reset(state, now_ms);
	} else if (state->tokens > DHCP6C_RATE_LIMIT_BURST) {
		state->tokens = DHCP6C_RATE_LIMIT_BURST;
	}

	if (now_ms >= state->last_refill_ms) {
		/*
		 * Discard fractional refill time while the bucket is full. Keeping
		 * that idle credit would let the next burst consume a token almost
		 * immediately instead of waiting a full refill interval.
		 */
		if (state->tokens == DHCP6C_RATE_LIMIT_BURST)
			state->last_refill_ms = now_ms;
		elapsed_ms = now_ms - state->last_refill_ms;
		refill_tokens = elapsed_ms / DHCP6C_RATE_LIMIT_REFILL_INTERVAL_MS;
		if (refill_tokens != 0ULL) {
			if (state->tokens >= DHCP6C_RATE_LIMIT_BURST ||
			    refill_tokens >= (unsigned long long)
				(DHCP6C_RATE_LIMIT_BURST - state->tokens)) {
				state->tokens = DHCP6C_RATE_LIMIT_BURST;
				state->last_refill_ms = now_ms;
			} else {
				state->tokens += (unsigned int)refill_tokens;
				state->last_refill_ms +=
					refill_tokens * DHCP6C_RATE_LIMIT_REFILL_INTERVAL_MS;
			}
		}
	}

	if (state->tokens != 0U) {
		state->tokens--;
		if (wait_ms != 0)
			*wait_ms = 0ULL;
		return 1;
	}

	if (wait_ms != 0) {
		elapsed_ms = now_ms >= state->last_refill_ms ?
			now_ms - state->last_refill_ms : 0ULL;
		*wait_ms = elapsed_ms < DHCP6C_RATE_LIMIT_REFILL_INTERVAL_MS ?
			DHCP6C_RATE_LIMIT_REFILL_INTERVAL_MS - elapsed_ms : 1ULL;
	}
	return 0;
}

#endif /* DHCP6C_RATE_LIMIT_POLICY_H */
