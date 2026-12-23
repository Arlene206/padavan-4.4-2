#!/usr/bin/env python3
"""Guard legacy libiptc redirect lookup errno semantics."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/netfilter/iptcrdr.c").read_text()
WORKFLOW = (ROOT / ".github/workflows/miniupnpd-config-stability.yml").read_text()


def body(signature, last=False):
    position = SOURCE.rindex(signature) if last else SOURCE.index(signature)
    start = SOURCE.index("{", position)
    depth = 0
    for end in range(start, len(SOURCE)):
        if SOURCE[end] == "{":
            depth += 1
        elif SOURCE[end] == "}":
            depth -= 1
            if depth == 0:
                return SOURCE[position:end + 1]
    raise AssertionError("unterminated " + signature)


for signature, last in (("get_nat_redirect_rule(", True),
                        ("get_redirect_rule_by_index(", False)):
    content = body(signature, last)
    assert content.index("errno = 0;") < content.index('iptc_init("nat")')
    assert "errno == 0" in content and "errno = EIO;" in content
    assert "errno = ENOENT;" in content
    assert content.index("errno = ENOENT;") < content.rindex("return r;")

assert "scripts/check_miniupnpd_iptables_errno.py" in WORKFLOW
print("legacy libiptc redirect lookup errno contract: PASS")
