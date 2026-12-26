#!/usr/bin/env python3
"""Verify LPRng lock retry, unlock and fallback-errno integration."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/LPRng/src/src/common/lockfile.c"
POLICY = ROOT / "trunk/user/LPRng/src/src/include/lpd_lock_policy.h"
TEST = ROOT / "trunk/user/LPRng/src/src/tests/lpd_lock_policy.c"
JOBS = ROOT / "trunk/user/LPRng/src/src/common/lpd_jobs.c"
QUEUE_POLICY = ROOT / "trunk/user/LPRng/src/src/include/lpd_queue_owner_policy.h"
QUEUE_TEST = ROOT / "trunk/user/LPRng/src/src/tests/lpd_queue_owner_policy.c"

source = SOURCE.read_text(encoding="utf-8")
policy = POLICY.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")
jobs = JOBS.read_text(encoding="utf-8")
queue_policy = QUEUE_POLICY.read_text(encoding="utf-8")
queue_test = QUEUE_TEST.read_text(encoding="utf-8")
compact_source = "".join(source.split())
compact_policy = "".join(policy.split())
compact_test = "".join(test.split())
compact_jobs = "".join(jobs.split())
compact_queue_policy = "".join(queue_policy.split())
compact_queue_test = "".join(queue_test.split())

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

# Verify that a queue lock stores a PID generation and that only a validated
# process identity can be signalled when the advisory lock is contended.
assert '#include "lpd_queue_owner_policy.h"' in jobs
assert '#include <process_inventory.h>' in jobs
assert '#include <process_pidfile.h>' in jobs
identity_start = jobs.index("lpd_get_self_start_time(")
writer_start = jobs.index("lpd_write_process_identity(")
writer_end = jobs.index("static int Done_count", writer_start)
identity_capture = "".join(jobs[identity_start:writer_start].split())
queue_writer = "".join(jobs[writer_start:writer_end].split())
assert 'process_inventory_scan("lpd",&snapshot)' in identity_capture
assert 'snapshot.items[i].pid!=getpid()' in identity_capture
assert 'process_identity_validate("lpd",&snapshot.items[i])' in identity_capture
assert 'Lpd_identity_pid==getpid()' in identity_capture
assert 'lpd_get_self_start_time(&start_time)' in queue_writer
assert 'lpd_queue_owner_record_format(record,sizeof(record),getpid(),start_time)' in queue_writer
assert 'Write_pid(fd,0,record)' in queue_writer
assert "lpd_queue_owner_generation_matches" in compact_queue_policy
for marker in (
    "test_recorded_job_owner_requires_exact_pid_generation",
    "987654322ULL",
    "assert(errno==ESRCH)",
    "assert(errno==EPROTO)",
):
    assert marker in compact_queue_test, marker

queue_start = jobs.index("int Do_queue_jobs(")
queue_end = jobs.index("void Service_worker(", queue_start)
queue_body = "".join(jobs[queue_start:queue_end].split())
for required in (
    "Checkwrite(path,&statb,O_RDWR,1,1)",
    "fstat(lock_fd,&statb)",
    "S_ISREG(statb.st_mode)",
    "statb.st_uid!=0",
    "statb.st_nlink!=1",
    "fchmod(lock_fd,0600)",
    "lpd_lock_error_is_contention(lock_errno)",
    'process_pidfile_signal(path,"lpd",SIGUSR1)',
    "lpd_write_process_identity(lock_fd)",
):
    assert required in queue_body, required
assert "kill(pid,SIGUSR1)" not in queue_body
assert queue_body.index('process_pidfile_signal(path,"lpd",SIGUSR1)') < queue_body.index("if(path)free(path)")

assert "lpd_lock_error_is_contention" in compact_policy
assert "error==EACCES||error==EAGAIN||error==EWOULDBLOCK" in compact_policy
for marker in (
    "test_lock_error_classifies_only_real_contention",
    "assert(lpd_lock_error_is_contention(EACCES))",
    "assert(!lpd_lock_error_is_contention(EINTR))",
    "assert(!lpd_lock_error_is_contention(EIO))",
):
    assert marker in compact_test, marker

for marker in (
    "lpd_queue_owner_record_format",
    "pid<=1",
    "start_time==0",
    '"%ld%llu"',
):
    assert marker in compact_queue_policy, marker
for marker in (
    "test_record_preserves_legacy_pid_prefix",
    "test_invalid_pid_and_start_time_are_rejected",
    "test_format_bounds_and_null_arguments",
    'strcmp(record,"1234987654321")==0',
):
    assert marker in compact_queue_test, marker

print("LPRng queue lock PID-generation and fail-closed signal contracts: PASS")
