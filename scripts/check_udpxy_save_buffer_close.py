#!/usr/bin/env python3
"""Pin save_buffer() create/write/close error propagation and injected regressions."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/udpxy/src/util.c"
TEST = ROOT / "trunk/user/udpxy/src/test/udpxy_save_buffer_close.c"
WORKFLOW = ROOT / ".github/workflows/udpxy-save-buffer-close.yml"

source = SOURCE.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")
workflow = WORKFLOW.read_text(encoding="utf-8")

start = source.index("save_buffer( const void* buf")
end = source.index("/* read text file into a buffer", start)
body = source[start:end]

for token in (
    "int saved_errno = errno;",
    "if (close(fd) != 0)",
    "int close_errno = errno ? errno : EIO;",
    'perror("write");\n            errno = err;',
    'perror("close");\n                errno = close_errno;',
    "errno = saved_errno ? saved_errno : EIO;",
    "rc = -1;",
):
    assert token in body, token

create_start = body.index("if( -1 == fd )")
create_end = body.index("for( p =", create_start)
create_branch = body[create_start:create_end]
for token in (
    "int err = errno ? errno : EIO;",
    'perror("creat");\n        errno = err;',
    "return -1;",
):
    assert token in create_branch, token
assert "return 1;" not in create_branch

for token in (
    "udpxy_test_write",
    "udpxy_test_close",
    "udpxy_test_creat",
    "injected_close_errno = EIO;",
    "injected_write_errno = EACCES;",
    "injected_creat_errno = EACCES;",
    "assert(errno == EIO);",
    "assert(errno == EACCES);",
    "save_buffer(payload, sizeof(payload) - 1, path) == -1",
    "UDPXY save_buffer close-error regression: PASS",
):
    assert token in test, token

for event in ("push:", "pull_request:"):
    assert event in workflow, event
assert workflow.count('      - "trunk/user/udpxy/src/util.c"') == 2
assert workflow.count('      - "trunk/user/udpxy/src/test/udpxy_save_buffer_close.c"') == 2
assert workflow.count('      - "scripts/check_udpxy_save_buffer_close.py"') == 2
assert "-Dclose=udpxy_test_close" in workflow
assert "-Dwrite=udpxy_test_write" in workflow
assert "-Dcreat=udpxy_test_creat" in workflow
assert "ASAN_OPTIONS=detect_leaks=1:abort_on_error=1" in workflow

print("UDPXY save_buffer create/write/close error source contract: PASS")
