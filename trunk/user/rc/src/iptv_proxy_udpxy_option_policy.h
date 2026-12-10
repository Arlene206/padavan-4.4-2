#ifndef PADAVAN_IPTV_PROXY_UDPXY_OPTION_POLICY_H
#define PADAVAN_IPTV_PROXY_UDPXY_OPTION_POLICY_H

#include <errno.h>

#define IPTV_PROXY_UDPXY_CLIENTS_MIN 1U
#define IPTV_PROXY_UDPXY_CLIENTS_MAX 5000U
#define IPTV_PROXY_UDPXY_CLIENTS_DEFAULT 3U
#define IPTV_PROXY_UDPXY_MCAST_REFRESH_MIN 30U
#define IPTV_PROXY_UDPXY_MCAST_REFRESH_MAX 64000U
#define IPTV_PROXY_UDPXY_MCAST_REFRESH_DEFAULT 0U

/* Parse checked NVRAM decimal input without atoi() overflow or prefix parsing. */
static inline int
iptv_proxy_udpxy_parse_bounded_decimal(const char *text,
				       unsigned int maximum,
				       unsigned int empty_default,
				       unsigned int *value_out)
{
	const unsigned char *cursor;
	unsigned int value = 0;

	if (text == NULL || value_out == NULL)
		return EINVAL;
	if (text[0] == '\0') {
		*value_out = empty_default;
		return 0;
	}

	for (cursor = (const unsigned char *)text; *cursor != '\0'; ++cursor) {
		unsigned int digit;

		if (*cursor < '0' || *cursor > '9')
			return EINVAL;
		digit = (unsigned int)(*cursor - '0');
		if (digit > maximum || value > (maximum - digit) / 10U)
			return ERANGE;
		value = value * 10U + digit;
	}

	*value_out = value;
	return 0;
}

/* udpxy accepts 1..5000 clients; its own default is three clients. */
static inline int
iptv_proxy_udpxy_clients_status(const char *text, unsigned int *clients_out)
{
	unsigned int clients;
	int status;

	if (clients_out == NULL)
		return EINVAL;
	status = iptv_proxy_udpxy_parse_bounded_decimal(
		text, IPTV_PROXY_UDPXY_CLIENTS_MAX,
		IPTV_PROXY_UDPXY_CLIENTS_DEFAULT, &clients);
	if (status != 0)
		return status;
	if (clients < IPTV_PROXY_UDPXY_CLIENTS_MIN)
		return ERANGE;
	*clients_out = clients;
	return 0;
}

/* -M accepts zero (disable refresh) or a period in 30..64000 seconds. */
static inline int
iptv_proxy_udpxy_mcast_refresh_status(const char *text,
				     unsigned int *period_out)
{
	unsigned int period;
	int status;

	if (period_out == NULL)
		return EINVAL;
	status = iptv_proxy_udpxy_parse_bounded_decimal(
		text, IPTV_PROXY_UDPXY_MCAST_REFRESH_MAX,
		IPTV_PROXY_UDPXY_MCAST_REFRESH_DEFAULT, &period);
	if (status != 0)
		return status;
	if (period != 0 && period < IPTV_PROXY_UDPXY_MCAST_REFRESH_MIN)
		return ERANGE;
	*period_out = period;
	return 0;
}

#endif /* PADAVAN_IPTV_PROXY_UDPXY_OPTION_POLICY_H */
