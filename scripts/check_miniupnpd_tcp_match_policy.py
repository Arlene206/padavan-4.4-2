#!/usr/bin/env python3
"""Verify the legacy iptables backend uses the real xt_tcp non-port match fields."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/netfilter/iptcrdr.c").read_text()
HEADER = (ROOT / "trunk/linux-4.4.x/include/uapi/linux/netfilter/xt_tcpudp.h").read_text()
POLICY = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/netfilter/ipt_tcp_match_policy.h").read_text()
TEST = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/tests/miniupnpd_tcp_match_policy_test.c").read_text()

assert "info->flags" not in SOURCE
# The peer-specific helper is checked by both enumeration and exact deletion;
# generic MAP deletion no longer scans the independent PEER SNAT chain.
assert SOURCE.count("miniupnpd_tcp_match_has_non_port_constraints(") == 2
# The exact PCP PEER SNAT deletion path must reject TCP matches with
# option/flag constraints just like the generic redirect enumeration paths.
peer_delete_start = SOURCE.index("delete_peer_redirect_rule_ex(")
peer_delete_end = SOURCE.index("delete_redirect_and_filter_rules_ex(", peer_delete_start)
peer_delete = SOURCE[peer_delete_start:peer_delete_end]
assert "miniupnpd_tcp_match_has_non_port_constraints(" in peer_delete
assert "info->option" in peer_delete
assert "info->flg_mask" in peer_delete
assert "info->flg_cmp" in peer_delete
assert "info->invflags" in peer_delete
assert "info->option" in SOURCE
assert "info->flg_mask" in SOURCE
assert "info->flg_cmp" in SOURCE
assert "info->invflags" in SOURCE
assert "struct xt_tcp" in HEADER
assert "__u8 option;" in HEADER
assert "__u8 flg_mask;" in HEADER
assert "__u8 flg_cmp;" in HEADER
assert "__u8 invflags;" in HEADER
for name in (
    "test_unconstrained_tcp_rule_is_accepted",
    "test_flags_mask_is_rejected",
    "test_flags_compare_is_rejected_even_without_mask",
    "test_tcp_option_match_is_rejected",
    "test_inverted_flags_are_rejected",
):
    assert name in TEST
assert "miniupnpd_tcp_match_has_non_port_constraints" in POLICY
print("MiniUPnP TCP xtables non-port field integration contract: PASS")
