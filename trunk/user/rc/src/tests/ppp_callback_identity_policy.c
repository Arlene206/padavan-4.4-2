#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "ppp_callback_identity_policy.h"

static void
expect_valid(const char *value, const char *prefix, unsigned int max_units,
             int expected)
{
	int index = -99;

	assert(ppp_callback_parse_index(value, prefix, max_units, &index) == 0);
	assert(index == expected);
}

static void
expect_invalid(const char *value, const char *prefix, unsigned int max_units)
{
	int index = 123;

	assert(ppp_callback_parse_index(value, prefix, max_units, &index) == -1);
	assert(index == -1);
}

static void
expect_wan_link_valid(const char *value, unsigned int max_links,
                      int expected_unit)
{
	int unit = -99;

	assert(ppp_callback_parse_wan_link_unit(
		value, max_links, &unit) == 0);
	assert(unit == expected_unit);
}

static void
expect_wan_link_invalid(const char *value, unsigned int max_links)
{
	int unit = 123;

	assert(ppp_callback_parse_wan_link_unit(
		value, max_links, &unit) == -1);
	assert(unit == -1);
}

int
main(void)
{
	expect_valid("ppp0", "ppp", 8, 0);
	expect_valid("ppp7", "ppp", 8, 7);
	/* WAN PPPoE-MWAN can receive any dynamically allocated kernel PPP unit;
	 * VPNC_PPP_UNIT is a VPN minunit, not a WAN IFNAME ceiling. */
	expect_valid("ppp254", "ppp", (unsigned int)INT_MAX, 254);
	expect_valid("ppp2147483646", "ppp", (unsigned int)INT_MAX, INT_MAX - 1);
	expect_invalid("ppp2147483647", "ppp", (unsigned int)INT_MAX);
	expect_invalid("ppp0", "ppp", UINT_MAX);
	expect_valid("ppp2147483647", "ppp", (unsigned int)INT_MAX + 1U, INT_MAX);
	expect_invalid("ppp2147483648", "ppp", (unsigned int)INT_MAX + 1U);
	expect_invalid("ppp2147483647", "ppp", (unsigned int)INT_MAX + 2U);
	expect_valid("wan0", "wan", 1, 0);

	expect_invalid(NULL, "ppp", 8);
	expect_invalid("ppp0", NULL, 8);
	expect_invalid("ppp", "ppp", 8);
	expect_invalid("pppx", "ppp", 8);
	expect_invalid("ppp-1", "ppp", 8);
	expect_invalid("ppp+1", "ppp", 8);
	expect_invalid("ppp00", "ppp", 8);
	expect_invalid("ppp0junk", "ppp", 8);
	expect_invalid("ppp8", "ppp", 8);
	expect_invalid("ppp999999999999999999999999", "ppp", 8);
	expect_invalid("wan1", "wan", 1);
	expect_invalid("wan0garbage", "wan", 1);
	expect_invalid("wan00", "wan", 1);
	expect_invalid("WAN0", "wan", 1);
	expect_invalid("wan", "wan", 1);
	expect_invalid("wan0", "wan", 0);
	expect_invalid("ppp0", "ppp", 0);

	/* Every PPPoE-MWAN link shares the one configured logical WAN unit. */
	expect_wan_link_valid("wan0", 255U, 0);
	expect_wan_link_valid("wan1", 255U, 0);
	expect_wan_link_valid("wan2", 255U, 0);
	expect_wan_link_valid("wan254", 255U, 0);
	expect_wan_link_invalid("wan255", 255U);
	expect_wan_link_invalid("wan256", 255U);
	expect_wan_link_invalid("wan00", 255U);
	expect_wan_link_invalid("wan0suffix", 255U);
	expect_wan_link_invalid("WAN0", 255U);
	expect_wan_link_invalid(NULL, 255U);
	assert(ppp_callback_parse_wan_link_unit("wan0", 255U, NULL) == -1);

	puts("PPP callback identity and PPPoE-MWAN link mapping regression: PASS");
	return 0;
}
