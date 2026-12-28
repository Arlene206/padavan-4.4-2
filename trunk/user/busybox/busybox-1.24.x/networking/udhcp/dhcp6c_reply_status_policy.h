/* DHCPv6 top-level Reply status retry policy. */
#ifndef DHCP6C_REPLY_STATUS_POLICY_H
#define DHCP6C_REPLY_STATUS_POLICY_H

#include <limits.h>
#include <stdint.h>

/* RFC 8415 Status Code values: UnspecFail=1 and UseMulticast=5. */
static inline int
dhcp6c_reply_status_requires_retry(uint16_t status_code)
{
	return status_code == 1U || status_code == 5U;
}

static inline int
dhcp6c_reply_status_is_unspecfail(uint16_t status_code)
{
	return status_code == 1U;
}

/*
 * UnspecFail requires rate- and duration-limited retries. Preserve an
 * existing protocol MRC; otherwise cap a previously unbounded exchange at
 * ten additional timeout/retransmission attempts.
 */
static inline long
dhcp6c_reply_status_retry_limit(long current_limit, long timeouts)
{
	if (current_limit > 0)
		return current_limit;
	if (timeouts < 0)
		timeouts = 0;
	if (timeouts > LONG_MAX - 10L)
		return LONG_MAX;
	return timeouts + 10L;
}

#endif /* DHCP6C_REPLY_STATUS_POLICY_H */
