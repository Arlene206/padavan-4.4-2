#!/usr/bin/env python3
"""Pin LPRng lock EINTR retry semantics and all production backend call sites."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/LPRng/src/src/common/lockfile.c").read_text()
POLICY = (ROOT / "trunk/user/LPRng/src/src/include/lpd_lock_policy.h").read_text()
TEST = (ROOT / "trunk/user/LPRng/src/src/tests/lpd_lock_policy.c").read_text()


def compact(text):
    return re.sub(r"\s+", "", text)


def function_body(source, name):
    match = re.search(r"\b" + re.escape(name) + r"\s*\([^;]*?\)\s*\{", source, re.S)
    assert match is not None, ("function not found", name)
    opening = source.index("{", match.start())
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:index]
    raise AssertionError(("unterminated function", name))


assert '#include "lpd_lock_policy.h"' in SOURCE
policy_compact = compact(POLICY)
assert "#defineLPD_LOCK_EINTR_RETRY_LIMIT8U" in policy_compact
retry = compact(function_body(POLICY, "lpd_lock_apply_with_retry"))
assert "if(fd<0||!apply_fn)" in retry
assert "saved_errno=errno>0?errno:EIO;" in retry
assert "if(saved_errno!=EINTR||interruptions>=LPD_LOCK_EINTR_RETRY_LIMIT)" in retry
assert "++interruptions;" in retry

for name, syscall in (
    ("lpd_lock_flock_apply", "returnflock(fd,operation);"),
    ("lpd_lock_lockf_apply", "returnlockf(fd,operation,0);"),
    ("lpd_lock_fcntl_apply", "returnfcntl(fd,operation,(structflock*)context);"),
):
    assert syscall in compact(function_body(SOURCE, name)), name

lock_device = compact(function_body(SOURCE, "LockDevice"))
assert "lock=Do_lock(fd,block);" in lock_device
assert "lock=lpd_lock_device_result_with_errno(lock,errno,&err);" in lock_device
device_errno = compact(function_body(POLICY, "lpd_lock_device_result_with_errno"))
assert "if(!saved_errno)" in device_errno
assert "errno=EINVAL;" in device_errno
assert "if(lock_result<0)*saved_errno=fallback_errno>0?fallback_errno:EIO;" in device_errno
assert "else*saved_errno=0;" in device_errno
assert "returnlock_result;" in device_errno

do_lock = compact(function_body(SOURCE, "Do_lock"))
for call in (
    "lpd_lock_apply_with_retry(fd,how,lpd_lock_flock_apply,NULL)",
    "lpd_lock_apply_with_retry(fd,how,lpd_lock_lockf_apply,NULL)",
    "lpd_lock_apply_with_retry(fd,how,lpd_lock_fcntl_apply,&file_lock)",
):
    assert call in do_lock, call
assert "file_lock.l_type=F_WRLCK;" in do_lock
assert "file_lock.l_whence=SEEK_SET;" in do_lock
unlock = compact(function_body(SOURCE, "Do_unlock"))
assert "how=LOCK_UN;" in unlock
assert "how=LOCK_EX|LOCK_UN;" not in unlock
assert "lpd_lock_apply_with_retry" not in unlock
assert "test_flock_unlock_releases_the_exclusive_lock" in TEST
assert "test_lock_device_fallback_errno_replaces_tioc_excl_error" in TEST
assert "LPRng LockDevice fallback errno regression: PASS" in TEST

for token in (
    "test_lock_acquisition_succeeds_after_eight_eintr",
    "test_persistent_eintr_is_bounded_and_preserved",
    "test_non_eintr_lock_error_is_not_retried",
    "test_missing_errno_is_normalized_to_eio",
    "test_invalid_arguments_fail_before_calling_lock",
    "LPD_LOCK_EINTR_RETRY_LIMIT + 1U",
    "assert(errno == EWOULDBLOCK);",
    "assert(errno == EIO);",
    "LPRng bounded lock acquisition EINTR regression: PASS",
):
    assert token in TEST, ("lock regression missing", token)

print("LPRng flock/lockf/fcntl bounded EINTR retry integration: PASS")
