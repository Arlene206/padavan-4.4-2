#!/usr/bin/env python3
"""Check legacy nftables backend names are mapped to the public nftnl API."""

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
NFT = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/netfilter_nft"
COMPAT = (NFT / "nftnlrdr_compat.h").read_text()
MISC_HEADER = (NFT / "nftnlrdr_misc.h").read_text()
SOURCES = [
    (NFT / "nftnlrdr.c").read_text(),
    (NFT / "nftnlrdr_misc.c").read_text(),
    MISC_HEADER,
]

assert "#include <libnftnl/common.h>" in COMPAT
assert "#include <libnftnl/rule.h>" in COMPAT
assert "#include <libnftnl/expr.h>" in COMPAT
assert MISC_HEADER.index('#include "nftnlrdr_compat.h"') < MISC_HEADER.index(
    "struct nft_rule;"
), "compatibility aliases must precede legacy type declarations"

required_aliases = {
    "nft_rule": "nftnl_rule",
    "nft_rule_expr": "nftnl_expr",
    "nft_rule_expr_iter": "nftnl_expr_iter",
    "nft_rule_alloc": "nftnl_rule_alloc",
    "nft_rule_free": "nftnl_rule_free",
    "nft_rule_nlmsg_parse": "nftnl_rule_nlmsg_parse",
    "nft_rule_nlmsg_build_hdr": "nftnl_rule_nlmsg_build_hdr",
    "nft_rule_nlmsg_build_payload": "nftnl_rule_nlmsg_build_payload",
    "nft_rule_add_expr": "nftnl_rule_add_expr",
    "nft_rule_attr_get_data": "nftnl_rule_get_data",
    "nft_rule_attr_get_u32": "nftnl_rule_get_u32",
    "nft_rule_attr_set": "nftnl_rule_set",
    "nft_rule_attr_set_data": "nftnl_rule_set_data",
    "nft_rule_attr_set_u32": "nftnl_rule_set_u32",
    "nft_rule_attr_set_u64": "nftnl_rule_set_u64",
    "nft_rule_expr_alloc": "nftnl_expr_alloc",
    "nft_rule_expr_get": "nftnl_expr_get",
    "nft_rule_expr_get_str": "nftnl_expr_get_str",
    "nft_rule_expr_get_u32": "nftnl_expr_get_u32",
    "nft_rule_expr_get_u64": "nftnl_expr_get_u64",
    "nft_rule_expr_set": "nftnl_expr_set",
    "nft_rule_expr_set_u16": "nftnl_expr_set_u16",
    "nft_rule_expr_set_u32": "nftnl_expr_set_u32",
    "nft_rule_expr_iter_create": "nftnl_expr_iter_create",
    "nft_rule_expr_iter_destroy": "nftnl_expr_iter_destroy",
    "nft_rule_expr_iter_next": "nftnl_expr_iter_next",
}
for old, new in required_aliases.items():
    assert re.search(rf"^#define\s+{old}\s+{new}$", COMPAT, re.M), (
        f"missing nftnl compatibility alias: {old} -> {new}"
    )

legacy_token = re.compile(
    r"\b(?:NFT_RULE_ATTR_[A-Z0-9_]+|NFT_RULE_EXPR_ATTR_[A-Z0-9_]+|"
    r"NFT_EXPR_[A-Z0-9_]+|NFT_OUTPUT_[A-Z0-9_]+|nft_rule_[a-z0-9_]+)\b"
)
used = set()
for source in SOURCES:
    used.update(legacy_token.findall(source))

defined = set(re.findall(r"^#define\s+([A-Za-z_][A-Za-z0-9_]*)\s+", COMPAT, re.M))
# Internal failure helpers follow the nft_rule_* naming convention but are
# not aliases for legacy libnftnl API symbols.
non_api_helpers = {"nft_rule_allocation_failed", "nft_rule_free_error"}
missing = sorted(token for token in used if token not in defined
                 and token not in non_api_helpers
                 and token != "NFT_RULE_DUMP_MAX_RETRIES")
assert not missing, "unmapped legacy nftnl tokens: " + ", ".join(missing)

for prefix in ("NFT_RULE_ATTR_", "NFT_RULE_EXPR_ATTR_", "NFT_EXPR_", "NFT_OUTPUT_"):
    for token in sorted(t for t in used if t.startswith(prefix)):
        line = re.search(rf"^#define\s+{token}\s+([A-Za-z_][A-Za-z0-9_]*)$", COMPAT, re.M)
        assert line, f"missing value mapping for {token}"
        assert line.group(1).startswith("NFTNL_"), (
            f"{token} must map to a public NFTNL enum, got {line.group(1)}"
        )

print("MiniUPnP legacy nft API compatibility map: PASS")
