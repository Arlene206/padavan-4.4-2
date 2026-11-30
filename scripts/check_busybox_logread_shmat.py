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

print("BusyBox logread shmat sentinel integration: PASS")
