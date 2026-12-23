#!/usr/bin/env python3
"""Verify nftables rule callback ownership and allocation failure cleanup."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
SOURCE = (BASE / "netfilter_nft/nftnlrdr_misc.c").read_text()
POLICY = (BASE / "netfilter_nft/nftnlrdr_rule_policy.h").read_text()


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


body = " ".join(function_body(
    SOURCE, "table_cb(const struct nlmsghdr *nlh, void *data)"
).split())
policy = " ".join(POLICY.split())

assert "miniupnpd_nft_userdata_dup" in policy
assert "copy[length] = '\\0';" in policy
assert "if (length == (size_t)-1)" in policy

assert "r = calloc(1, sizeof(*r));" in body
assert "if (r == NULL)" in body
assert "r->table = strdup(table);" in body
assert "r->chain = strdup(chain);" in body
assert "miniupnpd_nft_userdata_dup(attr_data, (size_t)len, &r->desc)" in body
assert "r->desc = (char *)nft_rule_attr_get_data" not in body
assert "nft_rule_expr_iter_destroy(itr);" in body
assert "if (itr != NULL)" in body
assert "if (r != NULL)" in body
assert "free(r->desc);" in body
assert "free(r->table);" in body
assert "free(r->chain);" in body
assert "nft_rule_free(t);" in body
assert body.index("miniupnpd_nft_userdata_dup") < body.index("nft_rule_free(t)")
assert body.index("free(r->desc)") < body.index("free(r);")
assert "MNL_CB_ERROR" in body
print("MiniUPnP nftables rule callback ownership source contract: PASS")
