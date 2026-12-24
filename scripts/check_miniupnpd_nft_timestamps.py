#!/usr/bin/env python3
"""Verify nftables preserves UPnP lease timestamps beside redirect rules."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
SOURCE = (BASE / "netfilter_nft/nftnlrdr.c").read_text()
POLICY = (BASE / "netfilter_nft/nftnlrdr_timestamp_policy.h").read_text()
MISC = (BASE / "netfilter_nft/nftnlrdr_misc.c").read_text()

for symbol in (
    "miniupnpd_nft_timestamp_prepare",
    "miniupnpd_nft_timestamp_get",
    "miniupnpd_nft_timestamp_publish",
    "miniupnpd_nft_timestamp_remove",
    "miniupnpd_nft_timestamp_clear",
):
    assert symbol in POLICY, "timestamp policy omits " + symbol

assert '#include "nftnlrdr_timestamp_policy.h"' in SOURCE
assert "r->eport = proto_min_val;" in MISC
assert "proto_min_reg == NFT_REG_1" not in MISC
assert "redirect_timestamps" in SOURCE

def body(signature):
    start = SOURCE.index(signature)
    brace = SOURCE.index("{", start)
    depth = 0
    for pos in range(brace, len(SOURCE)):
        if SOURCE[pos] == "{":
            depth += 1
        elif SOURCE[pos] == "}":
            depth -= 1
            if depth == 0:
                return SOURCE[start:pos + 1]
    raise AssertionError("unterminated " + signature)

add = body("add_redirect_rule2(")
assert "miniupnpd_nft_timestamp_prepare(eport, proto, timestamp)" in add
assert "miniupnpd_nft_timestamp_publish(&redirect_timestamps" in add
assert "free(timestamp_entry)" in add

desc = body("update_portmapping_desc_timestamp(")
assert "miniupnpd_nft_timestamp_prepare(eport, proto, timestamp)" in desc
assert "miniupnpd_nft_timestamp_publish(&redirect_timestamps" in desc
assert "free(timestamp_entry)" in desc

update = body("update_portmapping(")
assert "miniupnpd_nft_timestamp_prepare(eport, proto, timestamp)" in update
assert "miniupnpd_nft_timestamp_publish(&redirect_timestamps" in update
assert "free(timestamp_entry)" in update

assert "miniupnpd_nft_timestamp_get(" in body("get_nat_redirect_rule(const char * nat_chain_name,")
assert "miniupnpd_nft_timestamp_get(" in body("get_redirect_rule_by_index(int index,")
peer_add = body("add_peer_redirect_rule2(")
assert "miniupnpd_peer_metadata_prepare" in peer_add
assert "miniupnpd_peer_metadata_publish" in peer_add
assert "miniupnpd_nft_timestamp_prepare" not in peer_add

peer_get = body("get_peer_rule_by_index(int index,")
assert "miniupnpd_peer_metadata_find" in peer_get
assert "peer_metadata->timestamp" in peer_get
assert "miniupnpd_nft_timestamp_get(" not in peer_get

delete = body("delete_redirect_and_filter_rules_ex(")
assert "miniupnpd_nft_timestamp_remove(&redirect_timestamps, eport, proto)" in delete
assert "No inbound DNAT mapping remains" in delete
# MAP deletion owns only inbound DNAT/filter state. Outbound PCP PEER state
# is addressed by the separate exact-tuple deletion API below.
for forbidden in (
    "miniupnpd_nft_peer_snat_rule_matches(",
    "miniupnpd_nft_peer_chain",
    "NFT_NAT_SNAT",
    "rule_del_handle(peer_rule)",
    "miniupnpd_peer_metadata_remove(",
):
    assert forbidden not in delete, forbidden
assert "miniupnpd_nft_timestamp_clear(&redirect_timestamps)" in body("int init_redirect(void)")
assert "miniupnpd_nft_timestamp_clear(&redirect_timestamps)" in body("void shutdown_redirect(void)")

peer_delete = body("delete_peer_redirect_rule_ex(const struct miniupnpd_peer_rule_key *peer_key)")
for field in ("eaddr", "iaddr", "rhost", "eport", "iport", "rport", "proto"):
    assert "peer_rule->" + field in peer_delete, field
assert "rule_del_handle(peer_rule)" in peer_delete
assert "nft_send_request(deletion, NFT_MSG_DELRULE)" in peer_delete
assert "miniupnpd_peer_metadata_remove(&peer_metadata_list, peer_key)" in peer_delete
assert "miniupnpd_nft_timestamp_remove" not in peer_delete

print("MiniUPnP nft lease timestamp and MAP/PEER deletion ownership source contract: PASS")
