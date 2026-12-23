#!/usr/bin/env python3
"""Verify nftables rule caches reserve and preserve their NULL sentinels."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
MISC = (BASE / "netfilter_nft/nftnlrdr_misc.c").read_text()
POLICY = (BASE / "netfilter_nft/nftnlrdr_cache_policy.h").read_text()
CONSUMERS = (BASE / "netfilter_nft/nftnlrdr.c").read_text()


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


assert '#include "nftnlrdr_cache_policy.h"' in MISC
policy = " ".join(POLICY.split())
assert "maximum_slots = ((size_t)-1) / element_size;" in policy
assert "entries >= maximum_slots" in policy
assert "*slots_out = entries + 1;" in policy

redirect = " ".join(function_body(
    MISC, "reflesh_nft_redirect_cache(void)"
).split())
peer = " ".join(function_body(
    MISC, "reflesh_nft_peer_cache(void)"
).split())

for label, body, cache_name, count_expr in (
    ("redirect", redirect, "redirect_cache", "(size_t)len"),
    ("peer", peer, "peer_cache", "(size_t)rule_list_peer_length"),
):
    assert "miniupnpd_nft_cache_slots(" in body, label + " cache omits sentinel slot policy"
    assert "sizeof(*" + cache_name + "), &slots)" in body
    assert "calloc(slots, sizeof(*" + cache_name + "))" in body
    assert "if (" + cache_name + " == NULL)" in body
    assert "errno = saved_errno;" in body
    assert "free(" + cache_name + ");" in body
    assert cache_name + " = NULL;" in body
    assert "if (i >= " + count_expr + ")" in body
    assert cache_name + "[i++] = p;" in body
    assert "bzero(" not in body

assert "for (i = 0; peer_cache[i] != NULL; i++)" in CONSUMERS
assert "for (i = 0; redirect_cache[i] != NULL; i++)" in CONSUMERS

refresh = " ".join(function_body(
    MISC, "reflesh_nft_cache(uint32_t family)"
).split())
assert "peer_cache_status = reflesh_nft_peer_cache();" in refresh
assert "redirect_cache_status = reflesh_nft_redirect_cache();" in refresh
assert "miniupnpd_nft_cache_refresh_ready(peer_cache_status, redirect_cache_status)" in refresh
assert refresh.index("miniupnpd_nft_cache_refresh_ready") < refresh.index(
    "rule_list_validate = RULE_CACHE_VALID"
)
assert "rule_list_validate = RULE_CACHE_INVALID;" in refresh
incomplete = refresh.index("if (!miniupnpd_nft_cache_refresh_ready")
incomplete_return = refresh.index("return;", incomplete)
incomplete_block = refresh[incomplete:incomplete_return]
for cache_name in ("peer_cache", "redirect_cache"):
    assert f"free({cache_name});" in incomplete_block, (
        f"incomplete cache refresh must free {cache_name}"
    )
    assert f"{cache_name} = NULL;" in incomplete_block, (
        f"incomplete cache refresh must unpublish {cache_name}"
    )
    assert incomplete_block.index(f"free({cache_name});") < incomplete_block.index(
        f"{cache_name} = NULL;"
    )
assert "return -1;" in redirect
assert "return -1;" in peer
assert "return 0;" in redirect
assert "return 0;" in peer
for marker in (
    "test_cache_refresh_requires_both_views_to_succeed",
    "miniupnpd_nft_cache_refresh_ready(-1, 0) == 0",
    "miniupnpd_nft_cache_refresh_ready(0, -1) == 0",
):
    assert marker in (BASE / "tests/nftnlrdr_cache_policy_test.c").read_text(), marker


# A failed entry-count guard must discard the partially built snapshot before
# returning. Checking cleanup in the function somewhere is insufficient: it
# must happen inside the overflow branch, before the error return.
for cache_name, cache_body in (
    ("redirect_cache", redirect),
    ("peer_cache", peer),
):
    overflow = cache_body.find("if (i >= ")
    assert overflow >= 0, f"{cache_name} overflow guard missing"
    failure = cache_body.find("return -1;", overflow)
    assert failure > overflow, f"{cache_name} overflow failure return missing"
    overflow_block = cache_body[overflow:failure]
    assert f"free({cache_name});" in overflow_block, (
        f"{cache_name} partial cache must be freed on overflow"
    )
    assert f"{cache_name} = NULL;" in overflow_block, (
        f"{cache_name} partial cache must be unpublished on overflow"
    )


print("MiniUPnP nftables cache allocation, sentinel and refresh status contract: PASS")
