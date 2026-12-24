#!/usr/bin/env python3
"""Require exact, transactional bidirectional PCP PEER FlowP cleanup."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
SOURCE = (BASE / "netfilter/iptcrdr.c").read_text()
HEADER = (BASE / "netfilter/iptcrdr.h").read_text()
POLICY = (BASE / "netfilter/iptcrdr_update_policy.h").read_text()
POLICY_TEST = (BASE / "tests/iptcrdr_update_policy_test.c").read_text()
MAKEFILE = (BASE / "Makefile.linux").read_text()


def function_body(source, signature):
    position = source.index(signature)
    while True:
        brace = source.find("{", position)
        semicolon = source.find(";", position)
        assert brace >= 0, "function definition missing: " + signature
        if semicolon >= 0 and semicolon < brace:
            position = source.find(signature, position + len(signature))
            assert position >= 0, "function definition missing: " + signature
            continue
        depth = 0
        for index in range(brace, len(source)):
            if source[index] == "{":
                depth += 1
            elif source[index] == "}":
                depth -= 1
                if depth == 0:
                    return " ".join(source[position:index + 1].split())
        raise AssertionError("unterminated function: " + signature)


delete = function_body(
    SOURCE,
    "delete_redirect_and_filter_rules_ex(unsigned short eport, int proto, int *primary_removed)",
)
batch = function_body(
    SOURCE,
    "miniupnpd_modify_peer_dscp_rules2(const char *iaddr, unsigned short iport,",
)
delete_wrapper = function_body(
    SOURCE,
    "delete_peer_dscp_rules2(const char *iaddr, unsigned short iport,",
)
rollback_wrapper = function_body(
    SOURCE,
    "rollback_peer_dscp_rules2(const char *iaddr, unsigned short iport,",
)
peer_scan_start = delete.index("iptc_first_rule(miniupnpd_nat_postrouting_chain")
peer_scan_end = delete.index("peer_backup = malloc(peer_entry_len)", peer_scan_start)
peer_scan = delete[peer_scan_start:peer_scan_end]

for marker in (
    '"SNAT"',
    "e->ip.src.s_addr != iaddr",
    "e->ip.smsk.s_addr != INADDR_NONE",
    "e->ip.dmsk.s_addr != INADDR_NONE",
    "e->ip.flags != 0",
    "e->ip.invflags != 0",
    "miniupnpd_tcp_match_has_non_port_constraints(",
    "info->option",
    "info->flg_mask",
    "info->flg_cmp",
    "info->invflags",
    "info->spts[0] != info->spts[1]",
    "info->dpts[0] != info->dpts[1]",
    "peer_internal_port = info->spts[0]",
    "peer_remote_port = info->dpts[0]",
    "peer_internal_address.s_addr = e->ip.src.s_addr",
    "peer_remote_address.s_addr = e->ip.dst.s_addr",
    "miniupnpd_peer_internal_port_matches(peer_internal_port, iport)",
    "peer_tuple_valid = 1",
):
    assert marker in peer_scan, marker

for marker in (
    '"DSCP"',
    "target->u.target_size",
    "miniupnpd_peer_dscp_tuple_direction(",
    "e->ip.src.s_addr",
    "e->ip.smsk.s_addr",
    "e->ip.dst.s_addr",
    "e->ip.dmsk.s_addr",
    "source_port_min",
    "source_port_max",
    "destination_port_min",
    "destination_port_max",
    "miniupnpd_peer_dscp_rule_has_unrestricted_interfaces(&e->ip)",
    "miniupnpd_tcp_match_has_non_port_constraints(",
    "info->option",
    "info->flg_mask",
    "info->flg_cmp",
    "info->invflags",
    "rules[count].index = index;",
    "rules[count].dscp = dscp_info->dscp;",
    "rules[count].direction = direction;",
    "count++;",
    "new_capacity = capacity == 0 ? 8 : capacity * 2;",
    "new_rules = realloc(rules, new_capacity * sizeof(*rules));",
    "for (i = count; i > 0; i--)",
):
    assert marker in batch, marker

for marker in (
    "MINIUPNPD_PEER_DSCP_INTERNAL_TO_PEER",
    "MINIUPNPD_PEER_DSCP_PEER_TO_INTERNAL",
    "MINIUPNPD_PEER_DSCP_BOTH_DIRECTIONS",
    "source_port_min != source_port_max",
    "destination_port_min != destination_port_max",
):
    assert marker in POLICY, marker

assert "test_peer_dscp_tuple_direction_matches_both_flowp_directions" in POLICY_TEST
assert "test_peer_dscp_tuple_direction_rejects_unrelated_and_broad_rules" in POLICY_TEST
assert "delete_peer_dscp_rules2(" in HEADER
assert "rollback_peer_dscp_rules2(" in HEADER
assert "iptcrdr_update_policy.h" in MAKEFILE

# Delete in descending order and commit exactly once only after the full batch succeeds.
assert "iptc_delete_num_entry(miniupnpd_nat_chain, delete_index, h)" in batch
assert "iptc_delete_num_entry(miniupnpd_nat_chain, delete_index, &h)" in batch
assert batch.index("iptc_delete_num_entry(miniupnpd_nat_chain, delete_index, h)") < batch.index("iptc_commit(h)")
assert batch.index("iptc_delete_num_entry(miniupnpd_nat_chain, delete_index, &h)") < batch.index("iptc_commit(&h)")
assert "miniupnpd_restore_errno_on_failure(-1, saved_errno)" in batch
# Teardown is a no-op if the kernel has no mangle table; selective rollback
# must still report the missing table so installation failure is not hidden.
assert "if (remove_all &&" in batch
assert "saved_errno == ENOENT || saved_errno == ENOPROTOOPT" in batch

assert "free(rules);" in batch
assert "rules[count].dscp = dscp_info->dscp;" in batch
assert "rules[count].direction = direction;" in batch
assert "last_upstream = index;" in batch
assert "previous_upstream = last_upstream;" in batch
assert "last_downstream = index;" in batch
assert "previous_downstream = last_downstream;" in batch
assert "selected[0] == selected[1]" in batch
assert "selected[1] = previous_upstream;" in batch
assert "selected[1] = previous_downstream;" in batch
assert "dscp_info->dscp == dscp_up" in batch
assert "dscp_info->dscp == dscp_down" in batch
assert "proto, 1, 0, 0, 0, 0" in delete_wrapper
assert "proto, 0, dscp_up, dscp_down" in rollback_wrapper

# A failed DSCP batch must still restore the deleted peer SNAT entry.
assert "delete_peer_dscp_rules2(" in delete
assert "peer_tuple_valid" in delete
peer_delete = delete.index("delete_rule_and_commit(index, h, miniupnpd_nat_postrouting_chain")
dscp_cleanup = delete.index("delete_peer_dscp_rules2(", peer_delete)
rollback_gate = delete.index(
    "miniupnpd_peer_delete_rollback_required(peer_delete_status, r2)", dscp_cleanup
)
restore = delete.index(
    'insert_rule_and_commit( peer_index, peer_backup, "nat", miniupnpd_nat_postrouting_chain, "delete_redirect_and_filter_rules")',
    rollback_gate,
)
assert peer_delete < dscp_cleanup < rollback_gate < restore
assert "miniupnpd_peer_delete_failure_result(r2, rollback_status)" in delete[rollback_gate:]
assert "errno = failure_errno;" in delete[rollback_gate:]
assert delete.index("free(peer_backup)", rollback_gate) > restore
print("MiniUPnP exact bidirectional PCP PEER FlowP cleanup contract: PASS")
