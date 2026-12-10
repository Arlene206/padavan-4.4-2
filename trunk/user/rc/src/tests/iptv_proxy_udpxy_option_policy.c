#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>

#include "iptv_proxy_udpxy_option_policy.h"

static void
check_clients(const char *text, int expected_status, unsigned int expected)
{
	unsigned int clients = 999U;
	assert(iptv_proxy_udpxy_clients_status(text, &clients) == expected_status);
	if (expected_status == 0)
		assert(clients == expected);
}

static void
check_refresh(const char *text, int expected_status, unsigned int expected)
{
	unsigned int period = 999U;
	assert(iptv_proxy_udpxy_mcast_refresh_status(text, &period) == expected_status);
	if (expected_status == 0)
		assert(period == expected);
}

int
main(void)
{
	check_clients("", 0, 3U);
	check_clients("1", 0, 1U);
	check_clients("5000", 0, 5000U);
	check_clients("0003", 0, 3U);
	check_clients("0", ERANGE, 0U);
	check_clients("5001", ERANGE, 0U);
	check_clients("2147483648", ERANGE, 0U);
	check_clients("999999999999999", ERANGE, 0U);
	check_clients("-1", EINVAL, 0U);
	check_clients("+1", EINVAL, 0U);
	check_clients("3x", EINVAL, 0U);
	check_clients(" 3", EINVAL, 0U);
	check_clients(NULL, EINVAL, 0U);
	assert(iptv_proxy_udpxy_clients_status("3", NULL) == EINVAL);

	check_refresh("", 0, 0U);
	check_refresh("0", 0, 0U);
	check_refresh("30", 0, 30U);
	check_refresh("64000", 0, 64000U);
	check_refresh("00030", 0, 30U);
	check_refresh("1", ERANGE, 0U);
	check_refresh("29", ERANGE, 0U);
	check_refresh("64001", ERANGE, 0U);
	check_refresh("65536", ERANGE, 0U);
	check_refresh("999999999999999", ERANGE, 0U);
	check_refresh("-1", EINVAL, 0U);
	check_refresh("30x", EINVAL, 0U);
	check_refresh(NULL, EINVAL, 0U);
	assert(iptv_proxy_udpxy_mcast_refresh_status("0", NULL) == EINVAL);

	puts("UDPXY launcher option validation regression: PASS");
	return 0;
}
