#!/usr/bin/env python3
"""Verify LPRng lock retry, unlock and fallback-errno integration."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/LPRng/src/src/common/lockfile.c"
POLICY = ROOT / "trunk/user/LPRng/src/src/include/lpd_lock_policy.h"
TEST = ROOT / "trunk/user/LPRng/src/src/tests/lpd_lock_policy.c"

source = SOURCE.read_text(encoding="utf-8")
policy = POLICY.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")
compact_source = "".join(source.split())
compact_policy = "".join(policy.split())
compact_test = "".join(test.split())

assert '#include "lpd_lock_policy.h"' in source

lock_start = source.index("int Do_lock(")
unlock_start = source.index("int Do_unlock(", lock_start)
device_start = source.index("int LockDevice(", unlock_start)
do_lock = source[lock_start:unlock_start]
do_unlock = source[unlock_start:device_start]
lock_device = source[device_start:]

# All three compile-time lock backends must use the bounded EINTR wrapper.
assert do_lock.count("lpd_lock_apply_with_retry(") == 3
for token in (
    "lpd_lock_flock_apply",
    "lpd_lock_lockf_apply",
    "lpd_lock_fcntl_apply",
):
    assert token in do_lock, token

# Unlock must release, not reacquire, each backend's lock.
assert "how=LOCK_UN;" in "".join(do_unlock.split())
assert "flock(fd,how)" in "".join(do_unlock.split())
assert "how=F_ULOCK;" in "".join(do_unlock.split())
assert "lockf(fd,how,0)" in "".join(do_unlock.split())
assert "file_lock.l_type=F_UNLCK" in "".join(do_unlock.split())
assert "fcntl(fd,how,&file_lock)" in "".join(do_unlock.split())

# TIOCEXCL failure must not mask the fallback lock's actual errno.
device_compact = "".join(lock_device.split())
fallback_pos = device_compact.index("lock=Do_lock(fd,block)")
result_pos = device_compact.index(
    "lock=lpd_lock_device_result_with_errno(lock,errno,&err)"
)
errno_pos = device_compact.index("errno=err;", result_pos)
assert fallback_pos < result_pos < errno_pos

# Bound retries to eight consecutive EINTRs and preserve all other errors.
assert "#defineLPD_LOCK_EINTR_RETRY_LIMIT8U" in compact_policy
assert "saved_errno=errno>0?errno:EIO" in compact_policy
assert "saved_errno!=EINTR||interruptions>=LPD_LOCK_EINTR_RETRY_LIMIT" in compact_policy
assert "++interruptions" in compact_policy
assert "errno=saved_errno" in compact_policy
assert "*saved_errno=fallback_errno>0?fallback_errno:EIO" in compact_policy
assert "*saved_errno=0" in compact_policy

# Pin the behavior at the unit-test boundary, including the real flock unlock.
for marker in (
    "test_lock_device_fallback_errno_replaces_tioc_excl_error",
    "test_flock_unlock_releases_the_exclusive_lock",
    "test_lock_acquisition_succeeds_after_eight_eintr",
    "test_persistent_eintr_is_bounded_and_preserved",
    "test_non_eintr_lock_error_is_not_retried",
    "test_missing_errno_is_normalized_to_eio",
    "test_invalid_arguments_fail_before_calling_lock",
    "assert(saved_errno==EWOULDBLOCK)",
    "assert(saved_errno==EIO)",
    "assert(errno==EINVAL)",
    "assert(flock(fd,LOCK_UN)==0)",
    "assert(script.calls==LPD_LOCK_EINTR_RETRY_LIMIT+1U)",
    "assert(errno==EINTR)",
):
    assert marker in compact_test, marker

print("LPRng lock fallback errno, EINTR retry and unlock source contracts: PASS")
