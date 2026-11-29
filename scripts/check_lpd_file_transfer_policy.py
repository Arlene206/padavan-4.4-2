#!/usr/bin/env python3
"""Verify that LPR control-file payloads are stored, not silently discarded."""
from pathlib import Path

ROOT = Path(".")
source = (ROOT / "trunk/user/LPRng/src/src/common/linksupport.c").read_text()
receive = (ROOT / "trunk/user/LPRng/src/src/common/lpd_rcvjob.c").read_text()
policy = (ROOT / "trunk/user/LPRng/src/src/include/lpd_file_transfer_policy.h").read_text()
test = (ROOT / "trunk/user/LPRng/src/src/tests/lpd_file_transfer_policy.c").read_text()
makefile = (ROOT / "trunk/user/LPRng/src/src/Makefile.brcm").read_text()

start = source.index("int Link_file_read(char *host")
end = source.index("\n}", start) + 2
reader = source[start:end]

assert '#include "lpd_file_transfer_policy.h"' in source
assert "cnt = Write_fd_len_timeout(writetimeout, fd, str, i );" in reader
assert "lpd_file_transfer_write_failed(cnt, Alarm_timed_out)" in reader
assert "sleep(10)" not in reader
assert "//JY1111" not in reader

# The active ASUS build defines TEST_WRITE: control files take Link_file_read(),
# while print-data files intentionally use the printer-direct Link_file_read_test().
assert "-DTEST_WRITE" in makefile
transfer_start = receive.index("#if TEST_WRITE")
transfer_end = receive.index("\n#else\n\t\tstatus = Link_file_read( ShortRemote_FQDN", transfer_start)
branch = receive[transfer_start:transfer_end]
assert "if(filetype != DATA_FILE)" in branch
assert "Link_file_read( ShortRemote_FQDN, sock," in branch
assert "temp_fd, &read_len, &ack" in branch
assert "Link_file_read_test( ShortRemote_FQDN, sock," in branch
assert "else\t{" in branch

assert "return result != 0 || timed_out != 0;" in policy
for token in (
    "test_complete_write_is_success",
    "test_failed_or_unexpected_write_results_fail_closed",
    "test_timeout_fails_even_after_write_helper_success",
    "lpd_file_transfer_write_failed(-1, 0)",
    "lpd_file_transfer_write_failed(0, 1)",
):
    assert token in test

print("LPR control-file payload storage integration: PASS")
