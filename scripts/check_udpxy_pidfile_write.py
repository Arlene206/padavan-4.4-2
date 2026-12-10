#!/usr/bin/env python3
"""Pin full PID-file writes and rollback through the production helper."""
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/udpxy/src/util.c").read_text(encoding="utf-8")
TEST = (ROOT / "trunk/user/udpxy/src/test/udpxy_pidfile_write.c").read_text(encoding="utf-8")
HDR = (ROOT / "trunk/user/udpxy/src/udpxy_pidfile_policy.h").read_text(encoding="utf-8")
start = SOURCE.index("make_pidfile_with_stat(")
end = SOURCE.index("\nint\nmake_pidfile(", start)
body = SOURCE[start:end]
assert "O_CREAT | O_EXCL" in body and "fd = open(fpath, open_flags)" in body
assert "udpxy_pidfile_stat_is_safe" in body
assert body.index("udpxy_pidfile_stat_is_safe") < body.index("wlock_file(fd)")
assert body.index("wlock_file(fd)") < body.index("ftruncate(fd, 0)")
assert "udpxy_pidfile_path_is_same" in body
assert "write_buf(fd, buf, n, NULL)" in body
assert "udpxy_pidfile_unlink_if_same" in body
assert "O_NOFOLLOW" in HDR and "O_NONBLOCK" in HDR and "O_CLOEXEC" in HDR
for token in ("udpxy_test_write", "pwrite(fd, buffer, chunk, write_offset)",
              "write_calls == 2", "make_pidfile_with_stat(path, (pid_t)123456, NULL",
              "fail_after_first = 1", "errno == EIO",
              "access(failure_path, F_OK) == -1 && errno == ENOENT",
              "test_make_pidfile_rejects_unsafe_existing_targets"):
    assert token in TEST, token
print("UDPXY PID-file write and rollback contract: PASS")
