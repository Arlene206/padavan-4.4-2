#!/usr/bin/env python3
"""Verify UDPXY server loops check every signal-mask transition."""
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/udpxy/src"
SELECT = (BASE / "sloop_s.c").read_text(encoding="utf-8")
PSELECT = (BASE / "sloop_p.c").read_text(encoding="utf-8")
HEADER = (BASE / "udpxy_signal_mask_policy.h").read_text(encoding="utf-8")
TEST = (BASE / "test/udpxy_signal_mask_policy.c").read_text(encoding="utf-8")
WORKFLOW = (ROOT / ".github/workflows/udpxy-signal-handler-safety.yml").read_text(encoding="utf-8")
def function_body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
    raise AssertionError("unterminated function: " + signature)
def verify_source(source, expected_unblocks):
    body = function_body(source, "srv_loop( const char* ipaddr, int port,")
    assert '#include "udpxy_signal_mask_policy.h"' in source
    assert "sigprocmask (" not in body
    assert "sigemptyset (&bset) < 0" in body
    for name in ("SIGINT", "SIGQUIT", "SIGCHLD", "SIGTERM"):
        assert f"sigaddset (&bset, {name}) < 0" in body
    assert body.count("udpxy_signal_mask_apply(SIG_BLOCK, &bset, &oset)") == 1
    assert body.count("udpxy_signal_mask_apply(SIG_SETMASK, &oset, NULL)") == 1
    assert body.count("udpxy_signal_mask_apply(SIG_UNBLOCK, &bset, NULL)") == expected_unblocks
    assert "if (mask_saved &&" in body
    assert "goto cleanup;" in body and "cleanup:" in body
verify_source(SELECT, 1)
verify_source(PSELECT, 0)
select_body = function_body(SELECT, "srv_loop( const char* ipaddr, int port,")
assert "udpxy_signal_mask_apply(SIG_BLOCK, &bset, NULL)" in select_body
assert "udpxy_signal_mask_apply(SIG_UNBLOCK, &bset, NULL)" in select_body
assert "udpxy_signal_mask_apply_with" in HEADER
assert "errno = EINVAL;" in HEADER and "errno = EIO;" in HEADER
assert "return sigprocmask(how, set, old_set);" in HEADER
for marker in (
    "test_block_forwards_all_managed_signals_and_saves_old_mask",
    "test_unblock_and_restore_are_forwarded",
    "test_hard_failure_preserves_errno",
    "test_missing_errno_becomes_eio",
    "test_invalid_arguments_fail_without_system_call",
):
    assert marker in TEST
assert "udpxy_signal_mask_policy.c" in WORKFLOW
assert "scripts/check_udpxy_signal_mask.py" in WORKFLOW
assert "fsanitize=address,undefined" in WORKFLOW
print("UDPXY server-loop signal-mask failure integration: PASS")
