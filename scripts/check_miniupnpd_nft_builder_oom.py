#!/usr/bin/env python3
"""Static checks that nft rule builders propagate allocation errors."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/netfilter_nft/nftnlrdr_misc.c").read_text()


def body(signature: str) -> str:
    p = SRC.index(signature)
    b = SRC.index("{", p)
    d = 0
    state = "code"
    quote = ""
    i = b
    while i < len(SRC):
        c = SRC[i]
        n = SRC[i + 1] if i + 1 < len(SRC) else ""
        if state == "line":
            if c == "\n": state = "code"
        elif state == "block":
            if c == "*" and n == "/": state = "code"; i += 1
        elif state == "quote":
            if c == "\\": i += 1
            elif c == quote: state = "code"
        elif c == "/" and n == "/": state = "line"; i += 1
        elif c == "/" and n == "*": state = "block"; i += 1
        elif c in ('"', "'"): state = "quote"; quote = c
        elif c == "{": d += 1
        elif c == "}":
            d -= 1
            if d == 0: return SRC[p:i + 1]
        i += 1
    raise AssertionError("unterminated function " + signature)


helpers = ("expr_add_payload(", "expr_add_cmp(", "expr_add_meta(",
           "expr_set_reg_val_u32(", "expr_set_reg_val_u16(",
           "expr_set_reg_verdict(", "expr_add_nat(")
for sig in helpers:
    fn = body(sig)
    assert "exit(EXIT_FAILURE)" not in fn
    assert "return nft_expr_allocation_failed(" in fn or "return -1;" in fn

builders = ("rule_set_snat(", "rule_set_dnat(", "rule_set_filter(", "rule_del_handle(")
for sig in builders:
    fn = body(sig)
    assert "exit(EXIT_FAILURE)" not in fn
    assert "return nft_rule_allocation_failed();" in fn

for sig in builders[:3]:
    fn = body(sig)
    for helper in helpers:
        offset = 0
        while True:
            at = fn.find(helper, offset)
            if at < 0: break
            line = fn.rfind("\n", 0, at) + 1
            assert "if (" in fn[line:at], "unchecked expression helper " + helper
            assert "< 0)" in fn[line:at + 500]
            offset = at + len(helper)

sender = body("nft_send_request_flags(struct nft_rule *rule, uint16_t cmd, uint16_t flags)")
assert "miniupnpd_nft_null_rule_errno(errno)" in sender
print("MiniUPnP nft rule-builder OOM source contract: PASS")
