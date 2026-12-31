/* DHCPv6 SOL_MAX_RT and INF_MAX_RT parameter policy (RFC 9915). */
#ifndef DHCP6C_MAX_RT_POLICY_H
#define DHCP6C_MAX_RT_POLICY_H

#include <stdint.h>

#define DHCP6C_MAX_RT_MIN_SECONDS       60U
#define DHCP6C_MAX_RT_DEFAULT_SECONDS   3600U
#define DHCP6C_MAX_RT_MAX_SECONDS       86400U
#define DHCP6C_SOL_MAX_RT_OPTION        82
#define DHCP6C_INF_MAX_RT_OPTION        83

static inline int
dhcp6c_max_rt_value_valid(uint32_t seconds)
{
	return seconds >= DHCP6C_MAX_RT_MIN_SECONDS &&
	       seconds <= DHCP6C_MAX_RT_MAX_SECONDS;
}

/* A zero interface value means that no server override has been received. */
static inline uint32_t
dhcp6c_max_rt_resolve(uint32_t configured_seconds)
{
	return dhcp6c_max_rt_value_valid(configured_seconds) ?
		configured_seconds : DHCP6C_MAX_RT_DEFAULT_SECONDS;
}

static inline unsigned long
dhcp6c_max_rt_milliseconds(uint32_t configured_seconds)
{
	return (unsigned long)dhcp6c_max_rt_resolve(configured_seconds) * 1000UL;
}

/*
 * Record a validated server override for this interface and, when the
 * matching exchange is already active, update its live retransmission cap.
 */
/*
 * RFC 9915 Section 18.2.9 requires processing both options in Advertise;
 * Section 18.2.10 requires processing both in Reply.
 */
static inline int
dhcp6c_max_rt_message_allowed(int option_code, int message_type,
	int advertise_type, int reply_type)
{
	if (option_code == DHCP6C_SOL_MAX_RT_OPTION ||
	    option_code == DHCP6C_INF_MAX_RT_OPTION)
		return message_type == advertise_type ||
			message_type == reply_type;
	return 0;
}

struct dhcp6c_max_rt_advertise_state {
	uint32_t value;
	int seen;
	int conflict;
};

/*
 * RFC 9915 Section 18.2.9: use a value from Advertise messages only when all
 * Advertise messages containing that option agree. A conflict selects the
 * protocol default (represented by zero) for the rest of this Solicit round.
 */
static inline void
dhcp6c_max_rt_advertise_reset(struct dhcp6c_max_rt_advertise_state *state)
{
	state->value = 0U;
	state->seen = 0;
	state->conflict = 0;
}

static inline int
dhcp6c_max_rt_advertise_update(
	struct dhcp6c_max_rt_advertise_state *state,
	uint32_t received_seconds, uint32_t *configured_seconds)
{
	if (!dhcp6c_max_rt_value_valid(received_seconds))
		return 0;

	if (state->conflict) {
		*configured_seconds = 0U;
		return 1;
	}

	if (!state->seen) {
		state->value = received_seconds;
		state->seen = 1;
	} else if (state->value != received_seconds) {
		state->conflict = 1;
		*configured_seconds = 0U;
		return 1;
	}

	*configured_seconds = state->value;
	return 1;
}

static inline int
dhcp6c_max_rt_apply(uint32_t *configured_seconds,
	long *active_max_retrans_time, uint32_t received_seconds,
	int active_exchange)
{
	if (!dhcp6c_max_rt_value_valid(received_seconds))
		return 0;

	*configured_seconds = received_seconds;
	if (active_exchange)
		*active_max_retrans_time =
			dhcp6c_max_rt_milliseconds(received_seconds);
	return 1;
}

static inline int
dhcp6c_max_rt_request_option(int state, int solicit_state, int inforeq_state)
{
	if (state == solicit_state)
		return DHCP6C_SOL_MAX_RT_OPTION;
	if (state == inforeq_state)
		return DHCP6C_INF_MAX_RT_OPTION;
	return 0;
}

#endif /* DHCP6C_MAX_RT_POLICY_H */
