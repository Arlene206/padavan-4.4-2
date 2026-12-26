#!/usr/bin/env python3
"""Keep WSDD2 hostname acquisition bounded and NUL-terminated."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/wsdd2/src/wsdd2.c").read_text(encoding="utf-8")
POLICY = (ROOT / "trunk/user/wsdd2/src/wsd_hostname_policy.h").read_text(encoding="utf-8")
TEST = (ROOT / "trunk/user/wsdd2/src/tests/wsd_hostname_policy_test.c").read_text(encoding="utf-8")
RUNNER = (ROOT / "scripts/test_wsdd2_hostname_policy.sh").read_text(encoding="utf-8")
WORKFLOW = (ROOT / ".github/workflows/wsdd2-hostname-policy.yml").read_text(encoding="utf-8")
XY_WORKFLOW = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text(encoding="utf-8")


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


body = function_body(SOURCE, "char *ip2uri(const char *ip)")
compact = re.sub(r"\s+", " ", body)
assert '#include "wsd_hostname_policy.h"' in SOURCE
assert "char name[HOST_NAME_MAX + 1] = {0};" in body
assert "gethostname(name, sizeof name) == 0" in compact
assert "wsd_hostname_is_terminated(name, sizeof name)" in compact
assert "sizeof name - 1" not in body
for token in (
    "capacity == 0",
    "memchr(hostname, '\\0', capacity)",
    "errno = EINVAL",
    "errno = ENAMETOOLONG",
):
    assert token in POLICY, token
for token in (
    "test_accepts_hostname_at_full_limit",
    "test_rejects_unterminated_hostname",
    "test_rejects_invalid_spans",
    "ENAMETOOLONG",
):
    assert token in TEST, token
assert "-std=gnu89 -Wall -Wextra -Werror" in RUNNER
assert "-fsanitize=address,undefined" in RUNNER
assert "wsd_hostname_policy_test.c" in RUNNER
for path in (
    ".github/workflows/wsdd2-hostname-policy.yml",
    "trunk/user/wsdd2/src/wsdd2.c",
    "trunk/user/wsdd2/src/wsd_hostname_policy.h",
    "trunk/user/wsdd2/src/tests/wsd_hostname_policy_test.c",
    "scripts/test_wsdd2_hostname_policy.sh",
    "scripts/check_wsdd2_hostname_policy.py",
):
    assert path in WORKFLOW, path
assert "trunk/user/wsdd2/**" in XY_WORKFLOW
print("wsdd2 hostname boundary source contract: PASS")
