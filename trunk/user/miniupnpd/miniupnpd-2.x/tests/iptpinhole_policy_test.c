#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "miniupnpd_pinhole_policy.h"

struct uid_fixture {
	unsigned short blocked[8];
	size_t blocked_count;
	int block_all;
};

static int
uid_is_used(unsigned short uid, void *context)
{
	struct uid_fixture *fixture = (struct uid_fixture *)context;
	size_t i;

	if (fixture->block_all)
		return 1;
	for (i = 0; i < fixture->blocked_count; ++i) {
		if (fixture->blocked[i] == uid)
			return 1;
	}
	return 0;
}

static void
test_uid_selection(void)
{
	struct uid_fixture fixture;
	unsigned short selected = 0;

	memset(&fixture, 0, sizeof(fixture));
	fixture.blocked[0] = 7;
	fixture.blocked[1] = 8;
	fixture.blocked[2] = 9;
	fixture.blocked_count = 3;
	assert(miniupnpd_pinhole_find_free_uid(7, uid_is_used, &fixture,
	                                      &selected) == 0);
	assert(selected == 10);
}

static void
test_uid_wraparound(void)
{
	struct uid_fixture fixture;
	unsigned short selected = 0;

	memset(&fixture, 0, sizeof(fixture));
	fixture.blocked[0] = 65535;
	fixture.blocked[1] = 1;
	fixture.blocked_count = 2;
	assert(miniupnpd_pinhole_find_free_uid(65535, uid_is_used, &fixture,
	                                      &selected) == 0);
	assert(selected == 2);
}

static void
test_uid_space_exhausted(void)
{
	struct uid_fixture fixture;
	unsigned short selected = 4321;

	memset(&fixture, 0, sizeof(fixture));
	fixture.block_all = 1;
	errno = 0;
	assert(miniupnpd_pinhole_find_free_uid(1, uid_is_used, &fixture,
	                                      &selected) == -1);
	assert(errno == ENOSPC);
	assert(selected == 4321);
	errno = 0;
	assert(miniupnpd_pinhole_find_free_uid(1, NULL, &fixture,
	                                      &selected) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(miniupnpd_pinhole_find_free_uid(1, uid_is_used, &fixture,
	                                      NULL) == -1);
	assert(errno == EINVAL);
}

static void
assert_zero_address(const struct in6_addr *address)
{
	static const struct in6_addr zero = IN6ADDR_ANY_INIT;
	assert(memcmp(address, &zero, sizeof(zero)) == 0);
}

static void
test_input_interface_selectors(void)
{
	char name[8];
	char mask[8];
	size_t i;

	memset(name, 0xa5, sizeof(name));
	memset(mask, 0x5a, sizeof(mask));
	assert(miniupnpd_pinhole_prepare_input_interface(
		       name, sizeof(name), mask, sizeof(mask), "wan0") == 0);
	assert(strcmp(name, "wan0") == 0);
	for (i = 0; i < sizeof(mask); ++i)
		assert((unsigned char)mask[i] == 0xff);

	assert(miniupnpd_pinhole_prepare_input_interface(
		       name, sizeof(name), mask, sizeof(mask), "eth+") == 0);
	assert(strcmp(name, "eth") == 0);
	for (i = 0; i < 3; ++i)
		assert((unsigned char)mask[i] == 0xff);
	for (; i < sizeof(mask); ++i)
		assert(mask[i] == 0);

	/* An empty selector retains ip6tables' any-interface behavior. */
	assert(miniupnpd_pinhole_prepare_input_interface(
		       name, sizeof(name), mask, sizeof(mask), NULL) == 0);
	for (i = 0; i < sizeof(name); ++i) {
		assert(name[i] == 0);
		assert(mask[i] == 0);
	}
	assert(miniupnpd_pinhole_prepare_input_interface(
		       name, sizeof(name), mask, sizeof(mask), "") == 0);

	/* The longest exact selector still leaves room for the terminating NUL. */
	assert(miniupnpd_pinhole_prepare_input_interface(
		       name, sizeof(name), mask, sizeof(mask), "1234567") == 0);
	assert(strcmp(name, "1234567") == 0);
	for (i = 0; i < sizeof(mask); ++i)
		assert((unsigned char)mask[i] == 0xff);

	/* A trailing '+' is a prefix selector, not part of the interface name. */
	assert(miniupnpd_pinhole_prepare_input_interface(
		       name, sizeof(name), mask, sizeof(mask), "123456+") == 0);
	assert(strcmp(name, "123456") == 0);
	for (i = 0; i < 6; ++i)
		assert((unsigned char)mask[i] == 0xff);
	for (; i < sizeof(mask); ++i)
		assert(mask[i] == 0);

	memset(name, 'N', sizeof(name));
	memset(mask, 'M', sizeof(mask));
	errno = 0;
	assert(miniupnpd_pinhole_prepare_input_interface(
		       name, sizeof(name), mask, sizeof(mask), "12345678") == -1);
	assert(errno == ENAMETOOLONG);
	for (i = 0; i < sizeof(name); ++i) {
		assert(name[i] == 'N');
		assert(mask[i] == 'M');
	}

	errno = 0;
	assert(miniupnpd_pinhole_prepare_input_interface(
		       name, sizeof(name), mask, sizeof(mask), "+") == -1);
	assert(errno == EINVAL);
	assert(miniupnpd_pinhole_prepare_input_interface(
		       name, sizeof(name), mask, sizeof(mask) - 1, "wan0") == -1);
	assert(errno == EINVAL);
}


static void
test_interface_rule_identity(void)
{
	char rule_name[8] = "eth0";
	char rule_mask[8];
	char saved_name[8] = "eth0";
	char saved_mask[8];

	memset(rule_mask, 0xff, sizeof(rule_mask));
	memset(saved_mask, 0xff, sizeof(saved_mask));
	assert(miniupnpd_pinhole_interface_matches(
		       rule_name, rule_mask, saved_name, saved_mask,
		       sizeof(rule_name)) == 1);

	/* Same tuple on another ingress interface is not this pinhole. */
	strcpy(rule_name, "wan0");
	assert(miniupnpd_pinhole_interface_matches(
		       rule_name, rule_mask, saved_name, saved_mask,
		       sizeof(rule_name)) == 0);

	/* Same interface name with a different mask is a different selector. */
	strcpy(rule_name, "eth0");
	memset(rule_mask, 0, sizeof(rule_mask));
	assert(miniupnpd_pinhole_interface_matches(
		       rule_name, rule_mask, saved_name, saved_mask,
		       sizeof(rule_name)) == 0);

	errno = 0;
	assert(miniupnpd_pinhole_interface_matches(
		       NULL, rule_mask, saved_name, saved_mask,
		       sizeof(rule_name)) == 0);
	assert(errno == EINVAL);
}


static void
test_wildcard_remote_hosts(void)
{
	struct in6_addr address;
	int wildcard = 0;

	memset(&address, 0xff, sizeof(address));
	assert(miniupnpd_pinhole_parse_remote_ipv6(NULL, &address,
	                                          &wildcard) == 0);
	assert(wildcard == 1);
	assert_zero_address(&address);
	memset(&address, 0xff, sizeof(address));
	wildcard = 0;
	assert(miniupnpd_pinhole_parse_remote_ipv6("", &address,
	                                          &wildcard) == 0);
	assert(wildcard == 1);
	assert_zero_address(&address);
	memset(&address, 0xff, sizeof(address));
	wildcard = 0;
	assert(miniupnpd_pinhole_parse_remote_ipv6("*", &address,
	                                          &wildcard) == 0);
	assert(wildcard == 1);
	assert_zero_address(&address);
}

static void
test_specific_remote_host(void)
{
	struct in6_addr address;
	struct in6_addr expected;
	int wildcard = 1;

	assert(inet_pton(AF_INET6, "2001:db8::42", &expected) == 1);
	assert(miniupnpd_pinhole_parse_remote_ipv6("2001:db8::42", &address,
	                                          &wildcard) == 0);
	assert(wildcard == 0);
	assert(memcmp(&address, &expected, sizeof(address)) == 0);
}

static void
test_invalid_remote_host(void)
{
	struct in6_addr address;
	struct in6_addr original;
	int wildcard = 7;

	memset(&address, 0x5a, sizeof(address));
	original = address;
	errno = 0;
	assert(miniupnpd_pinhole_parse_remote_ipv6("not-an-ip", &address,
	                                          &wildcard) == -1);
	assert(errno == EINVAL);
	assert(memcmp(&address, &original, sizeof(address)) == 0);
	assert(wildcard == 7);
	errno = 0;
	assert(miniupnpd_pinhole_parse_remote_ipv6("192.0.2.1", &address,
	                                          &wildcard) == -1);
	assert(errno == EINVAL);
	/* A literal unspecified address would alias the wildcard source tuple. */
	errno = 0;
	assert(miniupnpd_pinhole_parse_remote_ipv6("::", &address,
	                                          &wildcard) == -1);
	assert(errno == EINVAL);
	assert(memcmp(&address, &original, sizeof(address)) == 0);
	assert(wildcard == 7);
}

static void
test_internal_client_validation(void)
{
	struct in6_addr address;
	struct in6_addr original;

	assert(miniupnpd_pinhole_parse_internal_ipv6("2001:db8::1",
	                                             &address) == 0);
	memset(&address, 0xa5, sizeof(address));
	original = address;
	errno = 0;
	assert(miniupnpd_pinhole_parse_internal_ipv6("bad-address",
	                                             &address) == -1);
	assert(errno == EINVAL);
	assert(memcmp(&address, &original, sizeof(address)) == 0);
	errno = 0;
	assert(miniupnpd_pinhole_parse_internal_ipv6("::", &address) == -1);
	assert(errno == EINVAL);
	assert(memcmp(&address, &original, sizeof(address)) == 0);
	assert(miniupnpd_pinhole_parse_internal_ipv6(NULL, &address) == -1);
	assert(miniupnpd_pinhole_parse_internal_ipv6("2001:db8::1", NULL) == -1);
}


static void
test_description_copy_truncates_and_terminates(void)
{
	struct {
		unsigned char before;
		char text[5];
		unsigned char after;
	} guarded;
	memset(&guarded, 0xa5, sizeof(guarded));
	assert(miniupnpd_pinhole_copy_description(guarded.text,
	                                          sizeof(guarded.text),
	                                          "abcdef") == 0);
	assert(memcmp(guarded.text, "abcd\0", sizeof(guarded.text)) == 0);
	assert(guarded.before == 0xa5);
	assert(guarded.after == 0xa5);
}

static void
test_description_copy_exact_fit_and_small_capacity(void)
{
	struct {
		unsigned char before;
		char text[6];
		unsigned char after;
	} guarded;
	memset(&guarded, 0x5a, sizeof(guarded));
	assert(miniupnpd_pinhole_copy_description(guarded.text,
	                                          sizeof(guarded.text),
	                                          "hello") == 0);
	assert(strcmp(guarded.text, "hello") == 0);
	assert(guarded.before == 0x5a);
	assert(guarded.after == 0x5a);

	memset(guarded.text, 0xa5, sizeof(guarded.text));
	assert(miniupnpd_pinhole_copy_description(guarded.text, 1, "x") == 0);
	assert(guarded.text[0] == '\0');
	assert(guarded.after == 0x5a);
}

static void
test_description_copy_rejects_invalid_capacity_without_writing(void)
{
	char output[6];
	char original[sizeof(output)];
	memset(output, 0x3c, sizeof(output));
	memcpy(original, output, sizeof(output));

	errno = 0;
	assert(miniupnpd_pinhole_copy_description(output, 0, "description") == -1);
	assert(errno == EINVAL);
	assert(memcmp(output, original, sizeof(output)) == 0);

	errno = 0;
	assert(miniupnpd_pinhole_copy_description(output, -1, "description") == -1);
	assert(errno == EINVAL);
	assert(memcmp(output, original, sizeof(output)) == 0);
}

static void
test_description_copy_rejects_null_arguments(void)
{
	char output[4] = { 'x', 'x', 'x', 'x' };
	errno = 0;
	assert(miniupnpd_pinhole_copy_description(NULL, sizeof(output),
	                                          "test") == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(miniupnpd_pinhole_copy_description(output, sizeof(output),
	                                          NULL) == -1);
	assert(errno == EINVAL);
	assert(memcmp(output, "xxxx", sizeof(output)) == 0);
}



static void
test_ipv6_format_uses_exact_required_capacity(void)
{
	struct in6_addr address;
	struct {
		unsigned char before;
		char text[sizeof("2001:db8::42")];
		unsigned char after;
	} guarded;
	assert(inet_pton(AF_INET6, "2001:db8::42", &address) == 1);
	memset(&guarded, 0x6b, sizeof(guarded));
	assert(miniupnpd_pinhole_format_ipv6(guarded.text,
	                                     sizeof(guarded.text),
	                                     &address) == 0);
	assert(strcmp(guarded.text, "2001:db8::42") == 0);
	assert(guarded.before == 0x6b);
	assert(guarded.after == 0x6b);
}

static void
test_ipv6_format_rejects_short_or_invalid_capacity_without_writing(void)
{
	struct in6_addr address;
	char output[8];
	char original[sizeof(output)];
	assert(inet_pton(AF_INET6, "2001:db8::42", &address) == 1);
	memset(output, 0x4d, sizeof(output));
	memcpy(original, output, sizeof(output));

	errno = 0;
	assert(miniupnpd_pinhole_format_ipv6(output, sizeof(output),
	                                     &address) == -1);
	assert(errno == ENOSPC);
	assert(memcmp(output, original, sizeof(output)) == 0);

	errno = 0;
	assert(miniupnpd_pinhole_format_ipv6(output, 0, &address) == -1);
	assert(errno == EINVAL);
	assert(memcmp(output, original, sizeof(output)) == 0);

	errno = 0;
	assert(miniupnpd_pinhole_format_ipv6(output, -1, &address) == -1);
	assert(errno == EINVAL);
	assert(memcmp(output, original, sizeof(output)) == 0);

	errno = 0;
	assert(miniupnpd_pinhole_format_ipv6(NULL, sizeof(output),
	                                     &address) == -1);
	assert(errno == EINVAL);
	assert(miniupnpd_pinhole_format_ipv6(output, sizeof(output), NULL) == -1);
	assert(errno == EINVAL);
	assert(memcmp(output, original, sizeof(output)) == 0);
}


struct test_xt_tcp_payload {
	unsigned short spts[2];
	unsigned short dpts[2];
	unsigned char option;
	unsigned char flags_mask;
	unsigned char flags_compare;
	unsigned char inverse_flags;
};

struct test_xt_udp_payload {
	unsigned short spts[2];
	unsigned short dpts[2];
	unsigned char inverse_flags;
};

static void
test_protocol_specific_kernel_match_payload_sizes(void)
{
	size_t selected = 0;

	assert(sizeof(struct test_xt_tcp_payload) >
	       sizeof(struct test_xt_udp_payload));
	assert(miniupnpd_pinhole_match_data_size(
		       IPPROTO_TCP, sizeof(struct test_xt_tcp_payload),
		       sizeof(struct test_xt_udp_payload), &selected) == 0);
	assert(selected == sizeof(struct test_xt_tcp_payload));

	selected = 0;
	assert(miniupnpd_pinhole_match_data_size(
		       IPPROTO_UDP, sizeof(struct test_xt_tcp_payload),
		       sizeof(struct test_xt_udp_payload), &selected) == 0);
	assert(selected == sizeof(struct test_xt_udp_payload));

	selected = 0;
	assert(miniupnpd_pinhole_match_data_size(
		       IPPROTO_UDPLITE, sizeof(struct test_xt_tcp_payload),
		       sizeof(struct test_xt_udp_payload), &selected) == 0);
	assert(selected == sizeof(struct test_xt_udp_payload));
}

static void
test_invalid_match_protocol_preserves_size_output(void)
{
	size_t selected = 123;

	errno = 0;
	assert(miniupnpd_pinhole_match_data_size(
		       IPPROTO_ICMP, sizeof(struct test_xt_tcp_payload),
		       sizeof(struct test_xt_udp_payload), &selected) == -1);
	assert(errno == EPROTONOSUPPORT);
	assert(selected == 123);

	errno = 0;
	assert(miniupnpd_pinhole_match_data_size(
		       IPPROTO_TCP, 0, sizeof(struct test_xt_udp_payload),
		       &selected) == -1);
	assert(errno == EINVAL);
	assert(selected == 123);

	errno = 0;
	assert(miniupnpd_pinhole_match_data_size(
		       IPPROTO_TCP, sizeof(struct test_xt_tcp_payload), 0,
		       &selected) == -1);
	assert(errno == EINVAL);
	assert(selected == 123);

	errno = 0;
	assert(miniupnpd_pinhole_match_data_size(
		       IPPROTO_TCP, sizeof(struct test_xt_tcp_payload),
		       sizeof(struct test_xt_udp_payload), NULL) == -1);
	assert(errno == EINVAL);
}

static void
test_pinhole_counter_defaults(void)
{
	u_int64_t packets = 123;
	u_int64_t bytes = 456;

	miniupnpd_pinhole_reset_counters(&packets, &bytes);
	assert(packets == 0);
	assert(bytes == 0);

	packets = 789;
	miniupnpd_pinhole_reset_counters(&packets, NULL);
	assert(packets == 0);
	bytes = 987;
	miniupnpd_pinhole_reset_counters(NULL, &bytes);
	assert(bytes == 0);
	miniupnpd_pinhole_reset_counters(NULL, NULL);
}

int
main(void)
{
	test_uid_selection();
	test_uid_wraparound();
	test_uid_space_exhausted();
	test_input_interface_selectors();
	test_interface_rule_identity();
	test_wildcard_remote_hosts();
	test_specific_remote_host();
	test_invalid_remote_host();
	test_internal_client_validation();
	test_description_copy_truncates_and_terminates();
	test_description_copy_exact_fit_and_small_capacity();
	test_description_copy_rejects_invalid_capacity_without_writing();
	test_description_copy_rejects_null_arguments();
		test_ipv6_format_uses_exact_required_capacity();
	test_ipv6_format_rejects_short_or_invalid_capacity_without_writing();
test_protocol_specific_kernel_match_payload_sizes();
	test_invalid_match_protocol_preserves_size_output();
	test_pinhole_counter_defaults();
	puts("MiniUPnP IPv6 pinhole and counter policy: PASS");
	return 0;
}
