#!/usr/bin/env python3
from pathlib import Path
import re
root = Path(__file__).resolve().parents[1]
source = (root / "trunk/user/httpd/src/httpd.c").read_text()
policy = (root / "trunk/user/httpd/src/httpd_pidfile_policy.h").read_text()
test = (root / "trunk/user/httpd/src/tests/httpd_pidfile_policy.c").read_text()
makefile = (root / "trunk/user/httpd/src/Makefile").read_text()
workflow = (root / ".github/workflows/httpd-pidfile-regression.yml").read_text()
compact = lambda value: re.sub(r"\s+", " ", value).strip()
assert '#include "httpd_pidfile_policy.h"' in source
assert 'httpd_pidfile_publish("/var/run/httpd.pid", pid, NULL)' in compact(source)
assert "Unable to publish HTTPD pid file" in source
assert 'fopen("/var/run/httpd.pid", "w")' not in source
assert "FILE *pid_fp;" not in source
assert "httpd.o: httpd_select_fd_policy.h httpd_pidfile_policy.h" in makefile
for marker in ("return mkstemp(p)", "FD_CLOEXEC", "HTTPD_PIDFILE_MAX_EINTR_RETRIES 8U",
               "return fchmod(f, m)", "return fsync(f)", "return rename(s, d)",
               "return unlink(p)", "written == 0"):
    assert marker in compact(policy), marker
for marker in ("test_atomic_replace", "test_symlink_replace",
               "test_short_write_and_eintr", "test_failures"):
    assert marker in test, marker
for path in (".github/workflows/httpd-pidfile-regression.yml",
             "trunk/user/httpd/src/httpd.c",
             "trunk/user/httpd/src/httpd_pidfile_policy.h",
             "trunk/user/httpd/src/tests/httpd_pidfile_policy.c",
             "trunk/user/httpd/src/Makefile",
             "scripts/test_httpd_pidfile.sh",
             "scripts/check_httpd_pidfile.py"):
    assert path in workflow, path
assert 'snprintf(staging, sizeof(staging), "%s.tmp.XXXXXX", path)' in compact(policy)
assert "flags | FD_CLOEXEC" in compact(policy)
assert "saved_errno = errno > 0 ? errno : EIO;" in compact(policy)
print("HTTPD PID-file atomic publication and startup integration contract: PASS")
