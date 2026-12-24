#ifndef MINIUPNPD_IPTCRDR_UPDATE_POLICY_H
#define MINIUPNPD_IPTCRDR_UPDATE_POLICY_H

#include <stdint.h>

/* Undo a completed first-table write when the second-table write fails. */
static inline int
miniupnpd_portmapping_rollback_required(int first_status, int second_status)
{
	return first_status == 0 && second_status != 0;
}

/* Keep the primary update error if its compensating rollback also fails. */
static inline int
miniupnpd_portmapping_failure_result(int update_status, int rollback_status)
{
	return update_status != 0 ? update_status : rollback_status;
}

/* A committed NAT deletion is compensated when the filter deletion fails. */
static inline int
miniupnpd_nat_delete_rollback_required(int nat_status, int filter_status)
{
	return nat_status == 0 && filter_status != 0;
}

/* Keep the filter-side failure if restoring NAT also fails. */
static inline int
miniupnpd_nat_delete_failure_result(int filter_status, int rollback_status)
{
	return filter_status != 0 ? filter_status : rollback_status;
}

/* Restore peer SNAT when a later mangle/DSCP deletion fails. */
static inline int
miniupnpd_peer_delete_rollback_required(int peer_status, int dscp_status)
{
	return peer_status == 0 && dscp_status != 0;
}

static inline int
miniupnpd_peer_delete_failure_result(int dscp_status, int rollback_status)
{
	return dscp_status != 0 ? dscp_status : rollback_status;
}

/* Peer SNAT and DSCP tuples identify the internal endpoint by source port. */
static inline int
miniupnpd_peer_internal_port_matches(unsigned short rule_source_port,
                                     unsigned short internal_port)
{
	return rule_source_port == internal_port;
}

#define MINIUPNPD_PEER_DSCP_INTERNAL_TO_PEER 1
#define MINIUPNPD_PEER_DSCP_PEER_TO_INTERNAL 2
#define MINIUPNPD_PEER_DSCP_BOTH_DIRECTIONS 3

/*
 * Match only exact PCP PEER FlowP tuples. Wildcards, address prefixes and
 * source/destination port ranges may be shared with unrelated traffic.
 */
static inline int
miniupnpd_peer_dscp_tuple_direction(uint32_t rule_source_address,
                                    uint32_t rule_source_mask,
                                    uint32_t rule_destination_address,
                                    uint32_t rule_destination_mask,
                                    uint16_t source_port_min,
                                    uint16_t source_port_max,
                                    uint16_t destination_port_min,
                                    uint16_t destination_port_max,
                                    uint32_t internal_address,
                                    uint16_t internal_port,
                                    uint32_t peer_address,
                                    uint16_t peer_port)
{
 int forward;
 int reverse;

 if (rule_source_mask != ~(uint32_t)0 ||
     rule_destination_mask != ~(uint32_t)0 ||
     source_port_min != source_port_max ||
     destination_port_min != destination_port_max)
  return 0;

 forward = rule_source_address == internal_address &&
           source_port_min == internal_port &&
           rule_destination_address == peer_address &&
           destination_port_min == peer_port;
 reverse = rule_source_address == peer_address &&
           source_port_min == peer_port &&
           rule_destination_address == internal_address &&
           destination_port_min == internal_port;

 if (forward && reverse)
  return MINIUPNPD_PEER_DSCP_BOTH_DIRECTIONS;
 if (forward)
  return MINIUPNPD_PEER_DSCP_INTERNAL_TO_PEER;
 if (reverse)
  return MINIUPNPD_PEER_DSCP_PEER_TO_INTERNAL;
 return 0;
}

#endif
