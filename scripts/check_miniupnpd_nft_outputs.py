#!/usr/bin/env python3
"""Verify NFT API address outputs are written to their own caller buffers."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
SOURCE = (BASE / "netfilter_nft/nftnlrdr.c").read_text()
MISC = (BASE / "netfilter_nft/nftnlrdr_misc.c").read_text()
POLICY = (BASE / "netfilter_nft/nftnlrdr_output_policy.h").read_text()
LOOKUP_POLICY = (BASE / "netfilter_nft/nftnlrdr_lookup_policy.h").read_text()


def function_body(source, signature):
    position = source.index(signature)
    brace = source.index("{", position)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[position:index + 1]
    raise AssertionError("unterminated function: " + signature)


assert '#include "nftnlrdr_output_policy.h"' in SOURCE
assert '#include "nftnlrdr_lookup_policy.h"' in SOURCE
assert '#include "nftnlrdr_lookup_policy.h"' in MISC
policy = " ".join(POLICY.split())
assert "destination_length <= 0" in policy
assert "destination[destination_length - 1] = '\\0';" in policy

for signature in (
    "int\\nget_peer_rule_by_index(",
    "int\\nget_redirect_rule_by_index(",
):
    body = " ".join(function_body(SOURCE, signature).split())
    assert "miniupnpd_nft_copy_output_text(iaddr, iaddrlen, addr_str)" in body
    assert "miniupnpd_nft_copy_output_text(rhost, rhostlen, addr_str)" in body
    assert "miniupnpd_nft_copy_output_text(desc, desclen, r->desc)" in body

nat = " ".join(function_body(
    SOURCE, "get_nat_redirect_rule(const char * nat_chain_name, const char * ifname,"
).split())
assert "miniupnpd_nft_redirect_rule_matches(" in nat
assert "p->table, nat_chain_name" in nat
assert "p->chain, miniupnpd_nft_nat_chain" in nat
assert "p->type, RULE_NAT" in nat
assert "p->nat_type, NFT_NAT_DNAT" in nat
assert "UNUSED(nat_chain_name)" not in nat
assert "miniupnpd_nft_copy_output_text(iaddr, iaddrlen, addr_str)" in nat
assert "miniupnpd_nft_copy_output_text(rhost, rhostlen, addr_str)" in nat
assert "miniupnpd_nft_copy_output_text(desc, desclen, p->desc)" in nat

assert "strncpy(desc, r->desc, desclen)" not in SOURCE
assert "strncpy(desc, p->desc, desclen)" not in SOURCE
assert "strncpy(iaddr , addr_str, rhostlen)" not in SOURCE
assert "strncpy(iaddr , addr_str, iaddrlen)" not in SOURCE

lookup_policy = " ".join(LOOKUP_POLICY.split())
assert "miniupnpd_nft_is_redirect_dnat" in lookup_policy
assert "miniupnpd_nft_filter_rule_matches" in lookup_policy

delete = " ".join(function_body(
    SOURCE, "delete_redirect_and_filter_rules_ex(unsigned short eport, int proto,"
).split())
assert "miniupnpd_nft_redirect_rule_matches(" in delete
assert "miniupnpd_nft_filter_rule_matches(" in delete
assert "p->type == RULE_NAT || p->type == RULE_SNAT" not in delete
wrapper = " ".join(function_body(
    SOURCE, "delete_redirect_and_filter_rules(unsigned short eport, int proto)"
).split())
assert "delete_redirect_and_filter_rules_ex(eport, proto, NULL)" in wrapper

port_range = " ".join(function_body(
    SOURCE, "get_portmappings_in_range(unsigned short startport, unsigned short endport,"
).split())
assert "miniupnpd_nft_is_redirect_dnat(" in port_range
assert "if (number == NULL)" in port_range
assert "errno = EINVAL;" in port_range
assert port_range.index("if (number == NULL)") < port_range.index("*number = 0;")
refresh = port_range.index("reflesh_nft_cache(NFPROTO_IPV4)")
iterate = port_range.index("LIST_FOREACH(p, &head, entry)")
assert refresh > port_range.index("*number = 0;") and iterate > refresh, (
    "UPnP range enumeration must refresh the invalidated nft snapshot before walking it"
)

cache = " ".join(function_body(MISC, "reflesh_nft_redirect_cache(void)").split())
assert "miniupnpd_nft_is_redirect_dnat(" in cache
assert "p->type == RULE_NAT || p->type == RULE_SNAT" not in cache
print("MiniUPnP nftables redirect query isolation source contract: PASS")
