#!/usr/bin/env python3
from pathlib import Path

source = Path(
    "trunk/user/busybox/busybox-1.24.x/sysklogd/logread.c"
).read_text()
policy = Path(
    "trunk/user/busybox/busybox-1.24.x/include/logread_shmat_policy.h"
).read_text()
test = Path(
    "trunk/user/busybox/busybox-1.24.x/sysklogd/tests/logread_shmat_policy_test.c"
).read_text()

assert '#include "logread_shmat_policy.h"' in source
assert "return result != (const void *)-1;" in policy
assert "logread_shmat_result_is_valid(shbuf)" in source
assert "if (shbuf == NULL)" not in source

_attach = source.index("shbuf = shmat(log_shmid, NULL, SHM_RDONLY);")
_check = source.index("if (!logread_shmat_result_is_valid(shbuf))", _attach)
_failure = source.index(
    'bb_perror_msg_and_die("can\'t %s syslogd buffer", "access");', _check
)
_semget = source.index("log_semid = semget(KEY_ID, 0, 0);", _check)
assert _attach < _check < _failure < _semget

for marker in (
    "test_shmat_failure_sentinel_is_rejected",
    "test_null_and_normal_mappings_are_not_misclassified",
    "BusyBox logread shmat sentinel policy: PASS",
):
    assert marker in test, marker

layout_policy = Path(
    "trunk/user/busybox/busybox-1.24.x/include/logread_shm_layout_policy.h"
).read_text()
layout_test = Path(
    "trunk/user/busybox/busybox-1.24.x/sysklogd/tests/logread_shm_layout_policy_test.c"
).read_text()
assert '#include "logread_shm_layout_policy.h"' in source
for marker in ("logread_shm_segment_size_valid", "logread_shm_header_valid",
               "logread_shm_cursor_valid", "logread_shm_sentinel_valid"):
    assert marker in layout_policy, marker
_shmget = source.index("log_shmid = shmget(KEY_ID, 0, 0);")
_shmctl = source.index("shmctl(log_shmid, IPC_STAT, &shbuf_status)", _shmget)
_segcheck = source.index("logread_shm_segment_size_valid(", _shmctl)
_attach = source.index("shbuf = shmat(log_shmid, NULL, SHM_RDONLY);", _segcheck)
assert _shmget < _shmctl < _segcheck < _attach
_lock = source.index("if (semop(log_semid, SMrdn, 2) == -1)")
_header = source.index("logread_shm_header_valid(", _lock)
_sentinel = source.index("logread_shm_sentinel_valid(shbuf->data[shbuf->size])", _header)
_cursor = source.index("cur = shbuf_tail;", _sentinel)
_cursor_check = source.index("logread_shm_cursor_valid(cur, shbuf->size)", _cursor)
assert _lock < _header < _sentinel < _cursor < _cursor_check
for marker in ("test_valid_layout", "test_invalid_segment_sizes",
               "test_corrupt_header", "test_cursor_and_sentinel",
               "BusyBox logread shared-memory layout policy: PASS"):
    assert marker in layout_test, marker

print("BusyBox logread shmat and shared-memory layout integration: PASS")
