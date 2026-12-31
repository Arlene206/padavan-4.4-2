#!/usr/bin/env python3
"""Require explicit ownership transfer after MiniUPnP IPTC deletion helpers."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/netfilter/iptcrdr.c").read_text()


def function_body(signature):
    start = SOURCE.index(signature)
    brace = SOURCE.index("{", start)
    depth = 0
    state = "code"
    index = brace
    while index < len(SOURCE):
        char = SOURCE[index]
        next_char = SOURCE[index + 1] if index + 1 < len(SOURCE) else ""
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
                    return SOURCE[brace + 1:index]
        elif state in ("string", "char"):
            if char == "\\":
                index += 1
            elif state == "string" and char == '"':
                state = "code"
            elif state == "char" and char == "'":
                state = "code"
        elif state == "block_comment":
            if char == "*" and next_char == "/":
                state = "code"
                index += 1
        elif state == "line_comment" and char == "\n":
            state = "code"
        index += 1
    raise AssertionError("unterminated function: " + signature)


delete_helper = function_body("delete_rule_and_commit(unsigned int index, IPTC_HANDLE h,")
delete_rules = function_body(
    "delete_redirect_and_filter_rules_ex(unsigned short eport, int proto, int *primary_removed)"
)
peer_delete_rules = function_body(
    "delete_peer_redirect_rule_ex(const struct miniupnpd_peer_rule_key *peer_key)"
)

# The helper closes its by-value handle on every result. Each caller must
# clear its own copy before the later conditional cleanup can inspect it.
assert "iptc_free(h);" in delete_helper
assert "iptc_free(&h);" in delete_helper
helper_start = SOURCE.index("delete_rule_and_commit(unsigned int index,")
helper_brace = SOURCE.index("{", helper_start)
assert "IPTC_HANDLE h" in SOURCE[helper_start:helper_brace]

needle = "delete_rule_and_commit("
calls = []
for owner, function in (("MAP NAT/filter", delete_rules), ("PCP PEER", peer_delete_rules)):
    search_from = 0
    while True:
        call = function.find(needle, search_from)
        if call < 0:
            break
        prefix = function[:call].rstrip()
        if any(prefix.endswith(lhs) for lhs in ("r =", "r2 =", "status =")):
            calls.append((owner, function, call))
        search_from = call + len(needle)

# MAP owns two independent inbound rules; the explicit full-tuple PEER API
# owns its outbound SNAT rule. Every helper consumes the caller's IPTC handle.
assert len(calls) == 3, "expected two MAP and one explicit PEER deletion-helper call sites"
for owner, function, call in calls:
    semicolon = function.find(";", call + len(needle))
    assert semicolon >= 0, "unterminated delete_rule_and_commit() call in " + owner
    following = function[semicolon + 1 :].lstrip()
    assert following.startswith("h = NULL;"), (
        "caller must clear consumed IPTC handle immediately after delete_rule_and_commit()"
    )

print("MiniUPnP IPTC delete-handle ownership contract: PASS")
