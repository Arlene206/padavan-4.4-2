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

int
main(void)
{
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

	/* 6rd ignores host bits, then validates the canonical delegated prefix. */
	assert(is_usable_sixrd_prefix("2001:db8:abcd::1", 32));
	assert(!is_usable_sixrd_prefix("ff02::1", 16));
	assert(!is_usable_sixrd_prefix("::ffff:192.0.2.1", 96));
	assert(!is_usable_sixrd_prefix("2001:db8::1", 0));
	assert(!is_usable_sixrd_prefix("2001:db8::1", 129));
	/* Invalid DHCP prefixes must be rejected before replacing the saved tuple. */
	assert(!is_usable_sixrd_prefix("ff02::1", 16));
	assert(!is_usable_sixrd_prefix("::ffff:192.0.2.1", 96));
	assert(!is_usable_sixrd_prefix("::1", 0));
	return 0;
}
