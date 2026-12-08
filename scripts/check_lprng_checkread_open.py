#!/usr/bin/env python3
"""Pin LPRng Checkread FIFO safety and Checkwrite errno preservation."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/LPRng/src/src/common/fileopen.c"
POLICY = ROOT / "trunk/user/LPRng/src/src/include/lprng_checkread_open_policy.h"
TEST = ROOT / "trunk/user/LPRng/src/src/tests/lprng_checkread_open_policy.c"

source = SOURCE.read_text(encoding="utf-8")
policy = POLICY.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")

assert '#include "lprng_checkread_open_policy.h"' in source
checkread_start = source.index("\nint Checkread(")
checkwrite_start = source.index("\nint Checkwrite(", checkread_start)
checkread = source[checkread_start:checkwrite_start]

ordered = (
    "lprng_checkread_open_nonblocking(file)",
    "fstat( fd, statb )",
    "S_ISREG(statb->st_mode)",
    "lprng_checkread_restore_blocking(fd)",
)
positions = [checkread.index(token) for token in ordered]
assert positions == sorted(positions)
assert "if( status < 0 && fd >= 0 )" in checkread
assert "memset( statb, 0, sizeof(*statb) )" in checkread

assert "O_RDONLY | O_NOCTTY | O_NONBLOCK" in policy
assert "open(path," in policy
assert "fcntl(fd, F_GETFL, 0)" in policy
assert "flags & ~O_NONBLOCK" in policy
assert "stat(path" not in policy
assert "lstat(" not in policy


checkwrite_start = source.index(chr(10) + "int Checkwrite(")
checkwrite_end = source.index(chr(10) + "int Checkwrite_timeout(", checkwrite_start)
checkwrite = source[checkwrite_start:checkwrite_end]
assert "lprng_checkwrite_get_flags(fd, &mask, &err)" in checkwrite
assert "mask = fcntl( fd, F_GETFL, 0 )" not in checkwrite
policy_compact = "".join(policy.split())
assert "lprng_checkwrite_apply_create_flags(intflags)" in policy_compact
assert "if(flags&O_CREAT)flags|=O_NOFOLLOW" in policy_compact
create_policy_pos = checkwrite.index("lprng_checkwrite_apply_create_flags(options)")
open_pos = checkwrite.index("open( file, options")
assert create_policy_pos < open_pos
assert "test_checkwrite_created_files_do_not_follow_symlinks" in test
assert "errno == ELOOP" in test
assert "lprng_checkwrite_apply_create_flags(O_WRONLY | O_APPEND)" in test
assert "lprng_checkwrite_get_flags(intfd,int*flags,int*saved_errno)" in policy_compact
assert "*saved_errno=errno" in policy_compact
assert "test_checkwrite_get_flags_preserves_failure_errno" in test
assert "saved_error == EBADF" in test
assert "errno == EBADF" in test

assert "lprng_checkwrite_reject_directory(statb->st_mode, &err)" in checkwrite
assert "lprng_checkwrite_reject_directory(mode_tmode,int*saved_errno)" in policy_compact
assert "if(S_ISDIR(mode)){*saved_errno=EISDIR;return-1;}" in policy_compact
assert "test_checkwrite_directory_error_is_deterministic" in test
assert "test_checkwrite_directory_error_is_deterministic();" in test
test_main = test[test.index("\nint\nmain(void)") :]
assert "test_checkwrite_directory_error_is_deterministic();" in test_main
assert "lprng_checkwrite_should_duplicate_fd_zero(fd, status)" in checkwrite
assert "lprng_checkwrite_should_duplicate_fd_zero(intfd,intstatus)" in policy_compact
assert "fd==STDIN_FILENO&&status>=0" in policy_compact
assert "test_checkwrite_fd_zero_is_not_duplicated_after_failure();" in test_main
assert "reject_directory(S_IFDIR, &saved_error) == -1" in test
assert "saved_error == EISDIR" in test
assert "lprng_checkwrite_validate_args(file, statb)" in checkwrite
validation_pos = checkwrite.index("lprng_checkwrite_validate_args(file, statb)")
first_use_pos = min(
    checkwrite.index("DEBUG3("),
    checkwrite.index("memset( statb"),
    checkwrite.index("open( file"),
)
assert validation_pos < first_use_pos
assert "lprng_checkwrite_validate_args(constchar*path,conststructstat*statb)" in policy_compact
assert "test_checkwrite_validates_required_arguments" in test
assert "validate_args(NULL, &status) == -1" in test
assert "validate_args(path, NULL) == -1" in test

for marker in (
    "test FIFO",
    "mkfifo(fifo",
    "64U",
    "count_open_fds",
    "S_ISREG(statb->st_mode)",
    "lprng_checkread_restore_blocking(fd)",
    "O_NONBLOCK",
    "symlink(regular, symlink_path)",
):
    if marker == "test FIFO":
        assert "mkfifo(fifo" in test
    else:
        assert marker in test, marker

print("LPRng Checkread and Checkwrite source contracts: PASS")
