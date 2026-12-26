/* GNU89 regression tests for fail-closed DHCP address probing. */
#include <assert.h>
#include <stdio.h>

#include "udhcp_arp_probe_policy.h"

static void
test_only_a_completed_no_conflict_probe_may_allocate(void)
{
	assert(udhcp_arp_probe_decision_from_result(1) == UDHCP_ARP_PROBE_USE);
}

static void
test_address_conflicts_are_skipped(void)
{
	assert(udhcp_arp_probe_decision_from_result(0) == UDHCP_ARP_PROBE_SKIP);
}

static void
test_probe_errors_and_unknown_results_abort(void)
{
	assert(udhcp_arp_probe_decision_from_result(-1) == UDHCP_ARP_PROBE_ABORT);
	assert(udhcp_arp_probe_decision_from_result(-2) == UDHCP_ARP_PROBE_ABORT);
	assert(udhcp_arp_probe_decision_from_result(2) == UDHCP_ARP_PROBE_ABORT);
}

int
main(void)
{
	test_only_a_completed_no_conflict_probe_may_allocate();
	test_address_conflicts_are_skipped();
	test_probe_errors_and_unknown_results_abort();
	puts("DHCP ARP probe fail-closed allocation policy regression: PASS");
	return 0;
}
