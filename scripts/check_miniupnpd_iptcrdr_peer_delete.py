#!/usr/bin/env python3
"""Verify PCP PEER teardown is exact-tuple-only and transactionally removes FlowP."""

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


map_delete = function_body(
    SOURCE,
    "delete_redirect_and_filter_rules_ex(unsigned short eport, int proto, int *primary_removed)",
)
peer_delete = function_body(
    SOURCE,
    "delete_peer_redirect_rule_ex(const struct miniupnpd_peer_rule_key *peer_key)",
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

# MAP/UPnP/NAT-PMP deletion is confined to DNAT/filter state. PEER teardown
# requires the explicit complete tuple API below; an overlapping external
# port and protocol are never sufficient to select an outbound flow.
for forbidden in (
    "miniupnpd_nat_postrouting_chain",
    "miniupnpd_nft_peer_chain",
    "delete_peer_dscp_rules2(",
    "miniupnpd_peer_metadata_remove(",
):
    assert forbidden not in map_delete, forbidden

assert "miniupnpd_peer_rule_key_is_usable(peer_key)" in peer_delete
assert "entry->ip.src.s_addr != peer_key->iaddr" in peer_delete
assert "entry->ip.dst.s_addr != peer_key->rhost" in peer_delete
assert "entry->ip.smsk.s_addr != INADDR_NONE" in peer_delete
assert "entry->ip.dmsk.s_addr != INADDR_NONE" in peer_delete
assert "entry->ip.flags != 0 || entry->ip.invflags != 0" in peer_delete
assert 'strncmp(target->u.user.name, "SNAT"' in peer_delete
assert "mr->rangesize != 1" in peer_delete
for field in ("eaddr", "eport", "iport", "rport", "proto"):
    assert f"peer_key->{field}" in peer_delete
assert "peer_internal_port != peer_key->iport" in peer_delete
assert "peer_remote_port != peer_key->rport" in peer_delete
assert "miniupnpd_peer_rule_is_exact_snat(" in peer_delete
assert "entry_len = entry->next_offset" in peer_delete
assert "backup = malloc(entry_len)" in peer_delete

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

# Modern distro UAPI headers dropped the obsolete cache-hint macros while
# retaining ipt_entry.nfcache. Keep the original Linux UAPI values available
# to this legacy backend without overriding headers that still provide them.
assert "#include <linux/netfilter_ipv4.h>" in SOURCE
for macro, value in (
    ("NFC_UNKNOWN", "0x4000"),
    ("NFC_IP_SRC_PT", "0x0200"),
    ("NFC_IP_DST_PT", "0x0400"),
):
    assert f"#ifndef {macro}" in SOURCE
    assert f"#define {macro} {value}" in SOURCE

# The two directions are removed in descending index order and committed once
# only after every selected rule has been staged successfully.
assert "iptc_delete_num_entry(miniupnpd_nat_chain, delete_index, h)" in batch
assert "iptc_delete_num_entry(miniupnpd_nat_chain, delete_index, &h)" in batch
assert batch.index("iptc_delete_num_entry(miniupnpd_nat_chain, delete_index, h)") < batch.index("iptc_commit(h)")
assert batch.index("iptc_delete_num_entry(miniupnpd_nat_chain, delete_index, &h)") < batch.index("iptc_commit(&h)")
assert "miniupnpd_restore_errno_on_failure(-1, saved_errno)" in batch
assert "if (remove_all &&" in batch
assert "saved_errno == ENOENT || saved_errno == ENOPROTOOPT" in batch
assert "free(rules);" in batch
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

# A FlowP failure rolls back only the exact SNAT tuple that was just removed.
snat_delete = peer_delete.index("status = delete_rule_and_commit(")
dscp_delete = peer_delete.index("dscp_status = delete_peer_dscp_rules2(", snat_delete)
rollback = peer_delete.index("rollback_status = insert_rule_and_commit(", dscp_delete)
assert snat_delete < dscp_delete < rollback
assert "if (dscp_status != 0)" in peer_delete
assert "miniupnpd_peer_metadata_remove(&peer_metadata_list, peer_key)" in peer_delete[rollback:]
assert "delete_peer_redirect_rule_ex(const struct miniupnpd_peer_rule_key *peer_key)" in HEADER

# The entries are u16 offsets. The preceding target_offset <= next_offset
# guard makes these conversions to size_t safe and avoids signed compares.
assert "(size_t)(e->next_offset - e->target_offset) <" in SOURCE
assert "(size_t)(entry->next_offset - entry->target_offset) <" in SOURCE
print("MiniUPnP MAP/PEER deletion isolation and exact bidirectional FlowP cleanup: PASS")
