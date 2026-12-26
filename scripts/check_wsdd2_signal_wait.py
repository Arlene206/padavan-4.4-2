#!/usr/bin/env python3
"""Guard WSDD2's stop/restart select loop against a lost-signal race."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/wsdd2/src/wsdd2.c").read_text(encoding="utf-8")
POLICY = (ROOT / "trunk/user/wsdd2/src/wsd_signal_wait_policy.h").read_text(encoding="utf-8")
TEST = (ROOT / "trunk/user/wsdd2/src/tests/wsd_signal_wait_policy_test.c").read_text(encoding="utf-8")
RUNNER = (ROOT / "scripts/test_wsdd2_signal_wait.sh").read_text(encoding="utf-8")
WORKFLOW = (ROOT / ".github/workflows/wsdd2-signal-wait.yml").read_text(encoding="utf-8")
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


main = function_body(SOURCE, "int main(")
compact = re.sub(r"\s+", " ", main)
assert '#include "wsd_signal_wait_policy.h"' in SOURCE
assert "struct timeval select_timeout" in main
assert "wsd_signal_wait_timeout_reset(&select_timeout)" in compact
assert "select(nfds + 1, &rfds, NULL, NULL, &select_timeout)" in compact
assert "select(nfds + 1, &rfds, NULL, NULL, NULL)" not in compact
assert compact.index("wsd_signal_wait_timeout_reset(&select_timeout)") < compact.index(
    "select(nfds + 1, &rfds, NULL, NULL, &select_timeout)"
)
for token in (
    "WSD_SIGNAL_WAIT_TIMEOUT_SECONDS 1",
    "timeout->tv_sec = WSD_SIGNAL_WAIT_TIMEOUT_SECONDS",
    "timeout->tv_usec = 0",
    "errno = EINVAL",
):
    assert token in POLICY, token
assert "#include <stddef.h>" in TEST
for token in (
    "test_timeout_is_initialized_and_reinitialized",
    "test_rejects_missing_timeout",
    "timeout.tv_usec = 500000",
):
    assert token in TEST, token
assert "-std=gnu89 -Wall -Wextra -Werror" in RUNNER
assert "-fsanitize=address,undefined" in RUNNER
assert "wsd_signal_wait_policy_test.c" in RUNNER
for path in (
    ".github/workflows/wsdd2-signal-wait.yml",
    "trunk/user/wsdd2/src/wsdd2.c",
    "trunk/user/wsdd2/src/wsd_signal_wait_policy.h",
    "trunk/user/wsdd2/src/tests/wsd_signal_wait_policy_test.c",
    "scripts/test_wsdd2_signal_wait.sh",
    "scripts/check_wsdd2_signal_wait.py",
):
    assert path in WORKFLOW, path
assert "trunk/user/wsdd2/**" in XY_WORKFLOW
print("wsdd2 signal wakeup race regression: PASS")
