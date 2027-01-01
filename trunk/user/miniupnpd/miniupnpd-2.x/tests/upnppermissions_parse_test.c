#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>

struct upnpperm {
	enum { UPNPPERM_ALLOW = 1, UPNPPERM_DENY = 2 } type;
	u_short eport_min, eport_max;
	struct in_addr address, mask;
	u_short iport_min, iport_max;
};

#include "../upnppermissions_parse_policy.h"

static void
expect_valid(const char *line, int type,
             unsigned short eport_min, unsigned short eport_max,
             const char *address, const char *mask,
             unsigned short iport_min, unsigned short iport_max)
{
	struct upnpperm perm;

	memset(&perm, 0, sizeof(perm));
	assert(upnppermissions_parse_policy_line(&perm, line) == 0);
	assert((int)perm.type == type);
	assert(perm.eport_min == eport_min);
	assert(perm.eport_max == eport_max);
	assert(perm.iport_min == iport_min);
	assert(perm.iport_max == iport_max);

	{
		struct in_addr expected;

		assert(inet_aton(address, &expected) != 0);
		assert(perm.address.s_addr == expected.s_addr);
		assert(inet_aton(mask, &expected) != 0);
		assert(perm.mask.s_addr == expected.s_addr);
	}
}

static void
expect_invalid_without_publication(const char *line)
{
	struct upnpperm perm;

	memset(&perm, 0, sizeof(perm));
	perm.type = UPNPPERM_DENY;
	perm.eport_min = 11;
	perm.eport_max = 22;
	perm.address.s_addr = htonl(0x01020304U);
	perm.mask.s_addr = htonl(0xffffff00U);
	perm.iport_min = 33;
	perm.iport_max = 44;
	assert(upnppermissions_parse_policy_line(&perm, line) == -1);
	assert(perm.type == UPNPPERM_DENY);
	assert(perm.eport_min == 11 && perm.eport_max == 22);
	assert(perm.address.s_addr == htonl(0x01020304U));
	assert(perm.mask.s_addr == htonl(0xffffff00U));
	assert(perm.iport_min == 33 && perm.iport_max == 44);
}

static void
test_valid_permission_forms(void)
{
	expect_valid("allow 1024-65535 192.168.3.0/24 1024-65535",
	             UPNPPERM_ALLOW, 1024, 65535,
	             "192.168.3.0", "255.255.255.0", 1024, 65535);
	expect_valid("deny 0-65535 0.0.0.0/0 0-65535",
	             UPNPPERM_DENY, 0, 65535,
	             "0.0.0.0", "0.0.0.0", 0, 65535);
	expect_valid(" allow 80 192.168.1.1 80 \t\r\n",
	             UPNPPERM_ALLOW, 80, 80,
	             "192.168.1.1", "255.255.255.255", 80, 80);
	expect_valid("deny 0-0 10.1.2.3/255.255.0.0 0",
	             UPNPPERM_DENY, 0, 0,
	             "10.1.2.3", "255.255.0.0", 0, 0);
	expect_valid("allow 65535 255.255.255.255/32 65535",
	             UPNPPERM_ALLOW, 65535, 65535,
	             "255.255.255.255", "255.255.255.255", 65535, 65535);
}

static void
test_invalid_port_values_and_ranges(void)
{
	expect_invalid_without_publication("allow 65536 192.0.2.1 80");
	expect_invalid_without_publication("allow 999999999999999999999 192.0.2.1 80");
	expect_invalid_without_publication("allow -1 192.0.2.1 80");
	expect_invalid_without_publication("allow +80 192.0.2.1 80");
	expect_invalid_without_publication("allow 90-80 192.0.2.1 80");
	expect_invalid_without_publication("allow 80- 192.0.2.1 80");
	expect_invalid_without_publication("allow 80-65536 192.0.2.1 80");
	expect_invalid_without_publication("allow 80-90junk 192.0.2.1 80");
	expect_invalid_without_publication("allow 80 192.0.2.1 999999999999999999999");
	expect_invalid_without_publication("allow 80 192.0.2.1 80-90junk");
}

static void
test_invalid_prefix_and_address_values(void)
{
	expect_invalid_without_publication("allow 80 192.0.2.1/ 80");
	expect_invalid_without_publication("allow 80 192.0.2.1/33 80");
	expect_invalid_without_publication("allow 80 192.0.2.1/999999999999999999999 80");
	expect_invalid_without_publication("allow 80 192.0.2.1/24junk 80");
	expect_invalid_without_publication("allow 80 192.0.2.1/24/8 80");
	expect_invalid_without_publication("allow 80 192.0.2.999 80");
	expect_invalid_without_publication("allow 80 0x7f000001 80");
	expect_invalid_without_publication("allow 80 0x7f.0.0.1 80");
	expect_invalid_without_publication("allow 80 192.0.2.1/255.255.0.999 80");
}

static void
test_invalid_keyword_delimiters_and_trailing_input(void)
{
	expect_invalid_without_publication("allow80 80 192.0.2.1 80");
	expect_invalid_without_publication("allowing 80 192.0.2.1 80");
	expect_invalid_without_publication("deny80 80 192.0.2.1 80");
	expect_invalid_without_publication("allow 80 192.0.2.1 80 extra");
	expect_invalid_without_publication("allow 80 192.0.2.1");
	expect_invalid_without_publication("allow 80 192.0.2.1 80x");
}

static void
test_high_bit_bytes_are_safe(void)
{
	char leading_high_bit[] = { (char)0xff, 'a', 'l', 'l', 'o', 'w',
		' ', '8', '0', ' ', '1', '9', '2', '.', '0', '.', '2', '.',
		'1', ' ', '8', '0', '\0' };
	char digit_high_bit[] = { 'a', 'l', 'l', 'o', 'w', ' ', '8', '0',
		' ', '1', '9', '2', '.', '0', '.', '2', '.', '1', ' ',
		(char)0xff, '8', '0', '\0' };
	char address_high_bit[] = { 'a', 'l', 'l', 'o', 'w', ' ', '8', '0',
		' ', '1', '9', '2', '.', '0', '.', (char)0xff, '.', '1', ' ',
		'8', '0', '\0' };

	expect_invalid_without_publication(leading_high_bit);
	expect_invalid_without_publication(digit_high_bit);
	expect_invalid_without_publication(address_high_bit);
}

int
main(void)
{
	test_valid_permission_forms();
	test_invalid_port_values_and_ranges();
	test_invalid_prefix_and_address_values();
	test_invalid_keyword_delimiters_and_trailing_input();
	test_high_bit_bytes_are_safe();
	puts("PASS: MiniUPnP permission parser rejects malformed numeric and token input");
	return 0;
}
