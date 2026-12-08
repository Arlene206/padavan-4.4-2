#!/usr/bin/env python3
from pathlib import Path

SOURCE = Path("trunk/user/LPRng/src/src/common/lpd.c").read_text()
POLICY = Path("trunk/user/LPRng/src/src/include/lpd_status_file_policy.h").read_text()


def body(signature):
    start = SOURCE.rindex(signature)
    opening = SOURCE.index("{", start)
    depth = 0
    for position in range(opening, len(SOURCE)):
        if SOURCE[position] == "{":
            depth += 1
        elif SOURCE[position] == "}":
            depth -= 1
            if depth == 0:
                return SOURCE[opening + 1:position]
    raise AssertionError("unterminated function: " + signature)


assert '#include "lpd_status_file_policy.h"' in SOURCE
assert "openat(dirfd, leaf," in POLICY
assert "O_NOFOLLOW" in POLICY and "O_NONBLOCK" in POLICY
assert "file_stat.st_nlink != 1" in POLICY
assert "file_stat.st_uid != geteuid()" in POLICY
assert "(file_stat.st_mode & 022) != 0" in POLICY
assert "ftruncate(fd, 0)" in POLICY
open_status = body("static FILE *lpd_open_status_file(")
assert "lpd_status_file_open(directory, leaf, 0644)" in open_status
assert 'fdopen(fd, "w")' in open_status
assert "(void)close(fd);" in open_status
reaper = body("static void lpd_record_reaped_child(")
assert 'lpd_open_status_file("/var/state/parport", "svr_status")' in reaper
assert "cannot open printer session status file safely" in reaper
assert "fclose(statusFp)" in reaper
process = body("int processReq(int sockfd, int reject_busy)")
assert 'lpd_open_status_file("/var/state/parport", "svr_status")' in process
assert "cannot publish printer session status file" in process
status = body("void check_prn_status(")
assert 'lpd_open_status_file("/var/state", "printstatus.txt")' in status
assert "cannot publish printer status file" in status
assert "fclose(STATUSFILE)" in status
assert 'fopen(STATUS_FILE, "w")' not in SOURCE
assert 'fopen(STATUS_FILE , "w")' not in SOURCE
assert 'fopen("/var/state/printstatus.txt", "w")' not in SOURCE
print("LPRng privileged status-file source contract: PASS")
