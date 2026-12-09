#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUSYBOX = ROOT / "trunk/user/busybox/busybox-1.24.x"
SOURCE = (BUSYBOX / "archival/libarchive/open_transformer.c").read_text()
HELPER = (BUSYBOX / "archival/libarchive/transformer_child_wait_policy.h").read_text()
KBUILD = (BUSYBOX / "archival/libarchive/Kbuild.src").read_text()
TEST = (BUSYBOX / "archival/libarchive/tests/transformer_child_wait_policy.c").read_text()

assert '#include "transformer_child_wait_policy.h"' in SOURCE
assert "bb_transformer_check_children(signo, waitpid)" in SOURCE
assert "wait(&status)" not in SOURCE
assert "wait_any_nohang(&status)" not in SOURCE
assert "while (waited < 0 && errno == EINTR)" in HELPER
assert "if (waited == 0)" in HELPER
assert "if (errno == ECHILD)" in HELPER
assert "open_transformer.o" in KBUILD

for marker in (
    "test_blocking_reap_retries_eintr_and_checks_every_child",
    "test_nonblocking_reap_retries_eintr_and_stops_on_zero",
    "test_nonblocking_no_child_does_not_reuse_stale_status",
    "test_terminal_wait_error_is_preserved_after_eintr",
    "test_missing_waitpid_function_is_rejected",
):
    assert marker in TEST

print("BusyBox archive transformer child wait/reap integration: PASS")
