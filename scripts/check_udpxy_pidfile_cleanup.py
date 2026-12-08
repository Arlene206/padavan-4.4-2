#!/usr/bin/env python3
"""Pin UDPXY PID-file descriptor, path and lifecycle safety."""
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
UTIL = (ROOT / "trunk/user/udpxy/src/util.c").read_text(encoding="utf-8")
HDR = (ROOT / "trunk/user/udpxy/src/udpxy_pidfile_policy.h").read_text(encoding="utf-8")
TEST = (ROOT / "trunk/user/udpxy/src/test/udpxy_pidfile_policy.c").read_text(encoding="utf-8")
WRITE_TEST = (ROOT / "trunk/user/udpxy/src/test/udpxy_pidfile_write.c").read_text(encoding="utf-8")
UDPXY = (ROOT / "trunk/user/udpxy/src/udpxy.c").read_text(encoding="utf-8")
UDPXREC = (ROOT / "trunk/user/udpxy/src/udpxrec.c").read_text(encoding="utf-8")
assert "return status != 0 && fd >= 0;" in HDR
assert "udpxy_pidfile_close_on_error(rc, fd)" in UTIL
assert "O_NOFOLLOW" in HDR and "O_NONBLOCK" in HDR and "O_CLOEXEC" in HDR
assert "udpxy_pidfile_stat_is_safe" in UTIL and "geteuid()" in UTIL
assert "udpxy_pidfile_path_is_same" in UTIL and "udpxy_pidfile_unlink_if_same" in UTIL
assert "if (have_stat && (did_truncate || (created_by_us && lock_acquired)))" in UTIL
start = UTIL.index("make_pidfile_with_stat(")
end = UTIL.index("\nint\nmake_pidfile(", start)
writer = UTIL[start:end]
assert "O_CREAT | O_EXCL" in writer
assert "fd = open(fpath, open_flags)" in writer
assert writer.index("udpxy_pidfile_stat_is_safe") < writer.index("wlock_file(fd)")
assert writer.index("wlock_file(fd)") < writer.index("udpxy_pidfile_path_is_same")
assert writer.index("udpxy_pidfile_path_is_same") < writer.index("ftruncate(fd, 0)")
assert "write_buf(fd, buf, n, NULL)" in writer
main = UDPXY[UDPXY.index("udpxy_main( int argc"):]
assert "make_pidfile_with_stat" in main and "pidfile_owned = 1;" in main
assert "if( pidfile_owned )" in main and "udpxy_pidfile_unlink_if_same" in main
assert "unlink(pidfile)" not in main
rec = UDPXREC[UDPXREC.index("int udpxrec_main( int argc"):]
assert "make_pidfile_with_stat" in rec and "pidfile_owned = 1;" in rec
assert "if( pidfile_owned )" in rec and "udpxy_pidfile_unlink_if_same" in rec
assert "unlink(g_recopt.pidfile)" not in rec
assert rec.index("if( pidfile_owned )") > rec.index("while(0);")
for token in ("test_pidfile_open_policy", "test_pidfile_fd_validation",
              "test_pidfile_unlink_identity", "udpxy_pidfile_close_on_error(1, 0)",
              "UDPXY pid-file target and inode cleanup policy: PASS"):
    assert token in TEST, token
assert "test_make_pidfile_rejects_unsafe_existing_targets" in WRITE_TEST
print("UDPXY PID-file descriptor, path and lifecycle contract: PASS")
