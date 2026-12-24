#!/usr/bin/env python3
"""Guard the nftables backend's common port-mapping update/delete contract."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
BACKEND = (BASE / "netfilter_nft/nftnlrdr.c").read_text()
MISC = (BASE / "netfilter_nft/nftnlrdr_misc.c").read_text()
MISC_HEADER = (BASE / "netfilter_nft/nftnlrdr_misc.h").read_text()
BACKEND_HEADER = (BASE / "netfilter_nft/nftnlrdr.h").read_text()

for symbol in ("delete_redirect_and_filter_rules_ex",
               "update_portmapping",
               "update_portmapping_desc_timestamp"):
    assert ("int\n" + symbol + "(") in BACKEND, (
        "nft backend is missing implementation: " + symbol
    )
    assert symbol in BACKEND_HEADER, "nft backend header omits " + symbol

assert "nft_cache_is_valid(void)" in MISC
assert "nft_cache_is_valid(void);" in MISC_HEADER
assert "nft_send_request_replace(struct nft_rule *rule);" in MISC_HEADER
assert "NFT_RULE_ATTR_HANDLE, handle_num" in MISC
assert "NFT_RULE_ATTR_POSITION, handle_num" not in MISC

delete_start = BACKEND.index("delete_redirect_and_filter_rules_ex(")
delete_end = BACKEND.index("\n}\n", delete_start)
delete_body = BACKEND[delete_start:delete_end]
assert "*primary_removed = 0" in delete_body
assert "nft_send_request(deletion, NFT_MSG_DELRULE)" in delete_body
assert "*primary_removed = 1" in delete_body
assert delete_body.index("*primary_removed = 1") > delete_body.index(
    "nft_send_request(deletion, NFT_MSG_DELRULE)"
)
assert "nft_cache_is_valid()" in delete_body

# Generic MAP/UPnP/NAT-PMP removal is deliberately isolated from outbound
# PCP PEER SNAT state. PEER teardown uses its exact seven-field flow key.
for forbidden in (
    "miniupnpd_nft_peer_snat_rule_matches(",
    "miniupnpd_nft_peer_chain",
    "NFT_NAT_SNAT",
    "rule_del_handle(peer_rule)",
    "delete_peer_redirect_rule_ex(",
):
    assert forbidden not in delete_body, forbidden

peer_delete_start = BACKEND.index(
    "delete_peer_redirect_rule_ex(const struct miniupnpd_peer_rule_key *peer_key)"
)
peer_delete_end = BACKEND.index("\\nint\\ndelete_redirect_and_filter_rules(", peer_delete_start)
peer_delete_body = BACKEND[peer_delete_start:peer_delete_end]
for field in ("eaddr", "iaddr", "rhost", "eport", "iport", "rport", "proto"):
    assert "peer_rule->" + field in peer_delete_body, field
assert "rule_del_handle(peer_rule)" in peer_delete_body
assert "nft_send_request(deletion, NFT_MSG_DELRULE)" in peer_delete_body
assert "miniupnpd_peer_metadata_remove(&peer_metadata_list, peer_key)" in peer_delete_body

update_start = BACKEND.index("update_portmapping(")
update_end = BACKEND.index("\n}\n", update_start)
update_body = BACKEND[update_start:update_end]
assert "rule_set_dnat(" in update_body
assert "rule_set_filter(" in update_body
assert update_body.count("nft_send_request_replace(") >= 3
assert "rollback_status = nft_send_request_replace(replacement)" in update_body

desc_start = BACKEND.index("update_portmapping_desc_timestamp(")
desc_end = BACKEND.index("\n}\n", desc_start)
desc_body = BACKEND[desc_start:desc_end]
assert "rule_set_dnat(" in desc_body
assert "nft_send_request_replace(replacement)" in desc_body

assert "NLM_F_CREATE | NLM_F_REPLACE | NLM_F_ACK" in MISC
assert "NLM_F_APPEND | NLM_F_CREATE" in MISC
assert "offsetof(struct udphdr, dest)" in MISC
assert "EPROTONOSUPPORT" in MISC

print("MiniUPnP nft update/delete backend contract: PASS")
