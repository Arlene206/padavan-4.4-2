#include <assert.h>
#include <stdio.h>

#include "../netfilter/iptcrdr_update_policy.h"

static void
test_rollback_decision(void)
{
	assert(miniupnpd_portmapping_rollback_required(-1, -1) == 0);
	assert(miniupnpd_portmapping_rollback_required(0, 0) == 0);
	assert(miniupnpd_portmapping_rollback_required(0, -1) == 1);
	assert(miniupnpd_portmapping_rollback_required(0, 1) == 1);
}

static void
test_nat_delete_rollback_decision(void)
{
	assert(miniupnpd_nat_delete_rollback_required(-1, -1) == 0);
	assert(miniupnpd_nat_delete_rollback_required(0, 0) == 0);
	assert(miniupnpd_nat_delete_rollback_required(0, -1) == 1);
	assert(miniupnpd_nat_delete_rollback_required(-1, 0) == 0);
}

static void
test_filter_delete_failure_wins_over_failed_nat_restore(void)
{
	assert(miniupnpd_nat_delete_failure_result(-1, 0) == -1);
	assert(miniupnpd_nat_delete_failure_result(-1, -1) == -1);
	assert(miniupnpd_nat_delete_failure_result(0, -1) == -1);
	assert(miniupnpd_nat_delete_failure_result(0, 0) == 0);
}

static void
test_peer_delete_rollback_decision(void)
{
	assert(miniupnpd_peer_delete_rollback_required(-1, -1) == 0);
	assert(miniupnpd_peer_delete_rollback_required(0, 0) == 0);
	assert(miniupnpd_peer_delete_rollback_required(0, -1) == 1);
	assert(miniupnpd_peer_delete_rollback_required(-1, 0) == 0);
}

static void
test_dscp_failure_wins_over_failed_peer_restore(void)
{
	assert(miniupnpd_peer_delete_failure_result(-1, 0) == -1);
	assert(miniupnpd_peer_delete_failure_result(-1, -1) == -1);
	assert(miniupnpd_peer_delete_failure_result(0, -1) == -1);
	assert(miniupnpd_peer_delete_failure_result(0, 0) == 0);
}

static void
test_primary_failure_wins(void)
{
	assert(miniupnpd_portmapping_failure_result(-1, 0) == -1);
	assert(miniupnpd_portmapping_failure_result(-1, -1) == -1);
	assert(miniupnpd_portmapping_failure_result(-2, -1) == -2);
	assert(miniupnpd_portmapping_failure_result(0, -1) == -1);
	assert(miniupnpd_portmapping_failure_result(0, 0) == 0);
}

static void
test_peer_dscp_matches_internal_source_port(void)
{
	unsigned short internal_port = 49152;
	unsigned short remote_port = 443;

	assert(miniupnpd_peer_internal_port_matches(internal_port,
	                                            internal_port) == 1);
	/* A remote destination port must not match the internal source port. */
	assert(miniupnpd_peer_internal_port_matches(remote_port,
	                                            internal_port) == 0);
}

static void
test_peer_dscp_tuple_direction_matches_both_flowp_directions(void)
{
 uint32_t internal_address = 0xc000020aU;
 uint32_t peer_address = 0xc6336406U;
 uint32_t exact_mask = ~(uint32_t)0;
 uint16_t internal_port = 49152;
 uint16_t peer_port = 443;

 assert(miniupnpd_peer_dscp_tuple_direction(
  internal_address, exact_mask, peer_address, exact_mask,
  internal_port, internal_port, peer_port, peer_port,
  internal_address, internal_port, peer_address, peer_port) ==
  MINIUPNPD_PEER_DSCP_INTERNAL_TO_PEER);
 assert(miniupnpd_peer_dscp_tuple_direction(
  peer_address, exact_mask, internal_address, exact_mask,
  peer_port, peer_port, internal_port, internal_port,
  internal_address, internal_port, peer_address, peer_port) ==
  MINIUPNPD_PEER_DSCP_PEER_TO_INTERNAL);
 assert(miniupnpd_peer_dscp_tuple_direction(
  internal_address, exact_mask, internal_address, exact_mask,
  internal_port, internal_port, internal_port, internal_port,
  internal_address, internal_port, internal_address, internal_port) ==
  MINIUPNPD_PEER_DSCP_BOTH_DIRECTIONS);
}

static void
test_peer_dscp_tuple_direction_rejects_unrelated_and_broad_rules(void)
{
 uint32_t internal_address = 0xc000020aU;
 uint32_t peer_address = 0xc6336406U;
 uint32_t other_address = 0xc6336407U;
 uint32_t exact_mask = ~(uint32_t)0;
 uint16_t internal_port = 49152;
 uint16_t peer_port = 443;

 assert(miniupnpd_peer_dscp_tuple_direction(
  internal_address, exact_mask, other_address, exact_mask,
  internal_port, internal_port, peer_port, peer_port,
  internal_address, internal_port, peer_address, peer_port) == 0);
 assert(miniupnpd_peer_dscp_tuple_direction(
  internal_address, exact_mask, peer_address, exact_mask,
  internal_port, internal_port, peer_port, peer_port + 1,
  internal_address, internal_port, peer_address, peer_port) == 0);
 assert(miniupnpd_peer_dscp_tuple_direction(
  internal_address, 0, peer_address, exact_mask,
  internal_port, internal_port, peer_port, peer_port,
  internal_address, internal_port, peer_address, peer_port) == 0);
 assert(miniupnpd_peer_dscp_tuple_direction(
  internal_address, exact_mask, peer_address, exact_mask,
  internal_port, internal_port + 1, peer_port, peer_port,
  internal_address, internal_port, peer_address, peer_port) == 0);
}

int
main(void)
{
	test_rollback_decision();
	test_nat_delete_rollback_decision();
	test_filter_delete_failure_wins_over_failed_nat_restore();
	test_peer_delete_rollback_decision();
	test_dscp_failure_wins_over_failed_peer_restore();
	test_primary_failure_wins();
	test_peer_dscp_matches_internal_source_port();
	test_peer_dscp_tuple_direction_matches_both_flowp_directions();
	test_peer_dscp_tuple_direction_rejects_unrelated_and_broad_rules();
	puts("MiniUPnP NAT/filter update rollback policy: PASS");
	return 0;
}
