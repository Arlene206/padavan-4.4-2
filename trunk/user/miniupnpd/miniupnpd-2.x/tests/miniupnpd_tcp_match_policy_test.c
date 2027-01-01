#include <assert.h>
#include <stdio.h>

#include "../netfilter/ipt_tcp_match_policy.h"

static void
test_unconstrained_tcp_rule_is_accepted(void)
{
	assert(!miniupnpd_tcp_match_has_non_port_constraints(0, 0, 0, 0));
}

static void
test_flags_mask_is_rejected(void)
{
	assert(miniupnpd_tcp_match_has_non_port_constraints(0, 0x02, 0, 0));
}

static void
test_flags_compare_is_rejected_even_without_mask(void)
{
	assert(miniupnpd_tcp_match_has_non_port_constraints(0, 0, 0x02, 0));
}

static void
test_tcp_option_match_is_rejected(void)
{
	assert(miniupnpd_tcp_match_has_non_port_constraints(2, 0, 0, 0));
}

static void
test_inverted_flags_are_rejected(void)
{
	assert(miniupnpd_tcp_match_has_non_port_constraints(0, 0, 0, 0x04));
}

static void
test_any_flag_field_is_independently_checked(void)
{
	assert(miniupnpd_tcp_match_has_non_port_constraints(0, 0x12, 0x02, 0x04));
	assert(!miniupnpd_tcp_match_has_non_port_constraints(0, 0, 0, 0));
}

int
main(void)
{
	test_unconstrained_tcp_rule_is_accepted();
	test_flags_mask_is_rejected();
	test_flags_compare_is_rejected_even_without_mask();
	test_tcp_option_match_is_rejected();
	test_inverted_flags_are_rejected();
	test_any_flag_field_is_independently_checked();
	puts("MiniUPnP TCP xtables flag-match policy: PASS");
	return 0;
}
