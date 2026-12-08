#include <arpa/inet.h>
#include <assert.h>
#include <stddef.h>
#include <string.h>

#include "wan6_address_policy.h"
#include "wan6_sixrd_prefix_policy.h"

static int
is_usable(const char *text)
{
	struct in6_addr address;

	if (!text || inet_pton(AF_INET6, text, &address) != 1)
		return 0;
	return wan6_address_is_usable_unicast(&address);
}

static int
is_usable_sixrd_prefix(const char *text, int prefix_len)
{
	struct in6_addr address;

	if (!text || inet_pton(AF_INET6, text, &address) != 1)
		return 0;
	return wan6_sixrd_prefix_normalize_usable(&address, prefix_len);
}

static void
test_sixrd_prefix_mapping_bounds(void)
{
	/* IPv4 suffix bits must fit after the delegated IPv6 prefix. */
	assert(wan6_sixrd_prefix_mapping_is_valid(0, 96));
	assert(wan6_sixrd_prefix_mapping_is_valid(24, 120));
	assert(wan6_sixrd_prefix_mapping_is_valid(32, 128));
	assert(!wan6_sixrd_prefix_mapping_is_valid(0, 97));
	assert(!wan6_sixrd_prefix_mapping_is_valid(24, 121));
	assert(!wan6_sixrd_prefix_mapping_is_valid(31, 128));
	assert(!wan6_sixrd_prefix_mapping_is_valid(-1, 96));
	assert(!wan6_sixrd_prefix_mapping_is_valid(33, 128));
	assert(!wan6_sixrd_prefix_mapping_is_valid(32, 129));
}

static void
test_sixrd_global_unicast_boundaries(void)
{
	assert(is_usable_sixrd_prefix("2000::1", 3));
	assert(is_usable_sixrd_prefix("3fff:ffff:ffff:ffff::1", 3));
	assert(!is_usable_sixrd_prefix("1fff::1", 3));
	assert(!is_usable_sixrd_prefix("4000::1", 3));
}

int
main(void)
{
	test_sixrd_prefix_mapping_bounds();
	test_sixrd_global_unicast_boundaries();
	assert(!wan6_address_is_usable_unicast(NULL));
	assert(is_usable("2001:db8::1"));
	assert(is_usable("fd12:3456::1"));
	assert(is_usable("fe80::1"));
	assert(is_usable("64:ff9b::c000:201"));
	assert(!is_usable("::"));
	assert(!is_usable("::1"));
	assert(!is_usable("::192.0.2.1"));
	assert(!is_usable("::ffff:192.0.2.1"));
	assert(!is_usable("ff02::1"));
	assert(!is_usable("ff00::1"));
	assert(!is_usable("not-an-ipv6-address"));

	/* 6rd ignores host bits and requires the SP's global-unicast prefix space. */
	assert(is_usable_sixrd_prefix("2001:db8:abcd::1", 32));
	assert(!is_usable_sixrd_prefix("fd12:3456::1", 32));
	assert(!is_usable_sixrd_prefix("fe80::1", 10));
	assert(!is_usable_sixrd_prefix("64:ff9b::c000:201", 96));
	assert(!is_usable_sixrd_prefix("ff02::1", 16));
	assert(!is_usable_sixrd_prefix("::ffff:192.0.2.1", 96));
	assert(!is_usable_sixrd_prefix("2001:db8::1", 0));
	assert(!is_usable_sixrd_prefix("2001:db8::1", 129));
	assert(!is_usable_sixrd_prefix("::1", 0));
	return 0;
}
