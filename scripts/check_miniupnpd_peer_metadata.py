#!/usr/bin/env python3
"""Check PCP PEER sidecars are isolated by the full translated flow key."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"


def function_body(source: str, name: str) -> str:
    # Select a declaration, not a call in the PCP PEER startup cleanup helper.
    marker = name + "("
    search_from = 0
    while True:
        start = source.find(marker, search_from)
        if start < 0:
            raise AssertionError("missing function " + name)
        line_start = source.rfind("\n", 0, start) + 1
        prefix = source[line_start:start].strip()
        if not prefix:
            previous_lines = source[:line_start].splitlines()
            prefix = previous_lines[-1].strip() if previous_lines else ""
        if prefix in ("int", "static int", "void", "static void"):
            brace = source.find("{", start + len(marker))
            semicolon = source.find(";", start + len(marker))
            if brace >= 0 and (semicolon < 0 or brace < semicolon):
                break
        search_from = start + len(marker)

    depth = 0
    state = "code"
    index = brace
    while index < len(source):
        char = source[index]
        next_char = source[index + 1] if index + 1 < len(source) else ""
        if state == "code":
            if char == '"':
                state = "string"
            elif char == "'":
                state = "char"
            elif char == "/" and next_char == "*":
                state = "block_comment"
                index += 1
            elif char == "/" and next_char == "/":
                state = "line_comment"
                index += 1
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[brace:index + 1]
        elif state in ("string", "char"):
            if char == "\\":
                index += 1
            elif (state == "string" and char == '"') or (state == "char" and char == "'"):
                state = "code"
        elif state == "block_comment":
            if char == "*" and next_char == "/":
                state = "code"
                index += 1
        elif state == "line_comment" and char == "\n":
            state = "code"
        index += 1
    raise AssertionError("unterminated function " + name)



ipt = (BASE / "netfilter/iptcrdr.c").read_text()
nft = (BASE / "netfilter_nft/nftnlrdr.c").read_text()
header = (BASE / "miniupnpd_peer_metadata_policy.h").read_text()
rule_policy = (BASE / "miniupnpd_peer_rule_policy.h").read_text()
workflow = (ROOT / ".github/workflows/miniupnpd-config-stability.yml").read_text()

assert "miniupnpd_peer_rule_key_equal(&head->key, key)" in header
assert "miniupnpd_peer_metadata_remove(head, &entry->key)" in header
assert "miniupnpd_peer_metadata_clear" in header

ipt_add = function_body(ipt, "add_peer_redirect_rule2")
assert "miniupnpd_peer_metadata_prepare" in ipt_add
assert "miniupnpd_peer_metadata_publish" in ipt_add
assert "inet_aton" in ipt_add
assert "miniupnpd_peer_rule_key_is_usable(&peer_key)" in ipt_add
assert ipt_add.index("miniupnpd_peer_rule_key_is_usable(&peer_key)") < ipt_add.index("miniupnpd_peer_metadata_prepare(&peer_key")
assert "prepare_redirect_desc" not in ipt_add
assert "publish_redirect_desc" not in ipt_add

ipt_get = function_body(ipt, "get_peer_rule_by_index")
assert "miniupnpd_peer_metadata_find" in ipt_get
assert "current_peer_key.rhost = e->ip.dst.s_addr" in ipt_get
assert "peer_metadata->timestamp" in ipt_get
assert "get_redirect_desc" not in ipt_get

ipt_delete = function_body(ipt, "delete_peer_redirect_rule_ex")
assert "miniupnpd_peer_metadata_remove" in ipt_delete
ipt_compat_delete = function_body(ipt, "delete_redirect_and_filter_rules_ex")
# MAP/UPnP/NAT-PMP deletion must not inspect or remove independent PEER
# SNAT/FlowP metadata; the exact-tuple PEER deleter owns that sidecar.
for forbidden in (
    "peer_metadata_key",
    "miniupnpd_peer_metadata_remove",
    "get_peer_rule_by_index(",
    "delete_peer_redirect_rule_ex(",
    "miniupnpd_nat_postrouting_chain",
):
    assert forbidden not in ipt_compat_delete, forbidden

nft_add = function_body(nft, "add_peer_redirect_rule2")
assert "miniupnpd_peer_metadata_prepare" in nft_add
assert "miniupnpd_peer_metadata_publish" in nft_add
assert "miniupnpd_peer_rule_key_is_usable(&peer_key)" in nft_add
assert nft_add.index("miniupnpd_peer_rule_key_is_usable(&peer_key)") < nft_add.index("miniupnpd_peer_metadata_prepare(&peer_key")
assert "miniupnpd_nft_timestamp_prepare" not in nft_add

nft_get = function_body(nft, "get_peer_rule_by_index")
assert "miniupnpd_peer_metadata_find" in nft_get
assert "peer_metadata->timestamp" in nft_get
assert "miniupnpd_nft_timestamp_get" not in nft_get

nft_delete = function_body(nft, "delete_peer_redirect_rule_ex")
assert "miniupnpd_peer_metadata_remove" in nft_delete
nft_compat_delete = function_body(nft, "delete_redirect_and_filter_rules_ex")
for forbidden in (
    "miniupnpd_peer_metadata_remove",
    "miniupnpd_nft_peer_chain",
    "miniupnpd_nft_peer_snat_rule_matches(",
    "delete_peer_redirect_rule_ex(",
):
    assert forbidden not in nft_compat_delete, forbidden

ipt_init = function_body(ipt, "init_redirect")
assert "miniupnpd_clear_stale_peer_rules()" in ipt_init
ipt_clear = function_body(ipt, "miniupnpd_clear_stale_peer_rules")
assert "get_peer_rule_by_index(" in ipt_clear
assert "delete_peer_redirect_rule_ex(&peer_key)" in ipt_clear

ipt_get = function_body(ipt, "get_peer_rule_by_index")
assert "miniupnpd_peer_rule_is_exact_snat(" in ipt_get
assert 'target->u.user.name, "SNAT"' in ipt_get
assert "e->ip.smsk.s_addr != INADDR_NONE" in ipt_get
assert "e->ip.dmsk.s_addr != INADDR_NONE" in ipt_get
assert "match->u.user.match_size !=" in ipt_get
assert "target->u.user.target_size !=" in ipt_get
assert "peer_index++;" in ipt_get
assert "if (peer_index == index)" in ipt_get
assert "IPPROTO_TCP" in ipt_get and "IPPROTO_UDP" in ipt_get

ipt_delete = function_body(ipt, "delete_peer_redirect_rule_ex")
assert "miniupnpd_peer_rule_key_is_usable(peer_key)" in ipt_delete
assert "entry->target_offset < offsetof(struct ipt_entry, elems)" in ipt_delete
assert "entry->target_offset > entry->next_offset" in ipt_delete
assert "match->u.user.match_size !=" in ipt_delete
assert "target->u.user.target_size !=" in ipt_delete
assert 'target->u.user.name, "SNAT"' in ipt_delete
assert "mr->rangesize != 1" in ipt_delete
assert "mr->range[0].max_ip != peer_key->eaddr" in ipt_delete
assert "mr->range[0].max.all != htons(peer_key->eport)" in ipt_delete
assert "miniupnpd_peer_rule_is_exact_snat(" in ipt_delete
assert "entry_len = entry->next_offset;" in ipt_delete

nft_init = function_body(nft, "init_redirect")
assert "miniupnpd_clear_stale_peer_rules()" in nft_init
nft_clear = function_body(nft, "miniupnpd_clear_stale_peer_rules")
assert "get_peer_rule_by_index(" in nft_clear
assert "delete_peer_redirect_rule_ex(&peer_key)" in nft_clear

nft_get = function_body(nft, "get_peer_rule_by_index")
assert "r->type != RULE_NAT" in nft_get
assert "r->nat_type != NFT_NAT_SNAT" in nft_get
assert "peer_index++;" in nft_get
assert "if (index == peer_index)" in nft_get

assert "miniupnpd_peer_rule_is_exact_snat" in rule_policy
assert "miniupnpd_peer_rule_key_is_usable" in rule_policy
endpoint_policy = (BASE / "pcp_peer_endpoint_policy.h").read_text()
assert "miniupnpd_peer_rule_ipv4_address_is_usable(address)" in endpoint_policy
policy_test = (BASE / "tests/miniupnpd_peer_rule_policy_test.c").read_text()
assert "test_peer_rule_key_validation" in policy_test

for makefile_name in ("Makefile", "Makefile.linux", "Makefile.linux_nft"):
    makefile = (BASE / makefile_name).read_text()
    pcp_dependencies = "\n".join(
        line for line in makefile.splitlines() if line.startswith("pcpserver.o:")
    )
    assert "pcp_peer_endpoint_policy.h" in pcp_dependencies, makefile_name
    assert "miniupnpd_peer_rule_policy.h" in pcp_dependencies, makefile_name

assert "test_exact_snat_peer_candidates" in policy_test

push_paths, pr_paths = workflow.split("  pull_request:", 1)
for path in (
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_peer_metadata_policy.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/tests/miniupnpd_peer_metadata_policy_test.c",
    "scripts/check_miniupnpd_peer_metadata.py",
):
    assert path in push_paths, "push filter missing " + path
    assert path in pr_paths, "pull_request filter missing " + path
assert "python3 scripts/check_miniupnpd_peer_metadata.py" in workflow
assert "miniupnpd_peer_metadata_policy_test.c" in workflow

print("MiniUPnP PCP PEER per-flow metadata isolation contract: PASS")
