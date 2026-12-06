#!/usr/bin/env python3
"""Verify all passwd/group/shadow publishers share one outer transaction lock."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    state = "code"
    escaped = False
    index = opening
    while index < len(source):
        char = source[index]
        next_char = source[index + 1] if index + 1 < len(source) else ""
        if state == "line_comment":
            if char == "\n":
                state = "code"
        elif state == "block_comment":
            if char == "*" and next_char == "/":
                state = "code"
                index += 1
        elif state in ("string", "char"):
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif (state == "string" and char == '"') or (
                state == "char" and char == "'"
            ):
                state = "code"
        else:
            if char == "/" and next_char == "/":
                state = "line_comment"
                index += 1
            elif char == "/" and next_char == "*":
                state = "block_comment"
                index += 1
            elif char == '"':
                state = "string"
            elif char == "'":
                state = "char"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:index]
        index += 1
    raise AssertionError(f"unterminated function: {signature}")


shutils = (ROOT / "trunk/user/shared/src/shutils.c").read_text()
shutils_h = (ROOT / "trunk/user/shared/src/shutils.h").read_text()
services = (ROOT / "trunk/user/rc/src/services_stor.c").read_text()

assert '#define PASSWD_ACCOUNT_TRANSACTION_LOCK_TAG "passwd_account_update"' in shutils_h
assert '#include "bin_sem_asus.h"' in shutils
assert '#include "bin_sem_asus.h"' in services
assert '#include "shutils.h"' in services
assert "recreate_passwd_unix_snapshot_locked" in shutils_h

snapshot_locked = function_body(shutils, "recreate_passwd_unix_snapshot_locked(")
assert "passwd_file_publish_transaction_retain(" in snapshot_locked
assert "passwd_file_rollback_transaction(" in snapshot_locked

snapshot_wrapper = function_body(shutils, "recreate_passwd_unix_snapshot(")
assert snapshot_wrapper.index("file_lock(PASSWD_ACCOUNT_TRANSACTION_LOCK_TAG)") < snapshot_wrapper.index(
    "recreate_passwd_unix_snapshot_locked("
)
assert snapshot_wrapper.index("recreate_passwd_unix_snapshot_locked(") < snapshot_wrapper.index(
    "file_unlock(account_lock_fd)"
)

account_boot = function_body(shutils, "recreate_passwd_unix(int force_create)")
assert account_boot.index("file_lock(PASSWD_ACCOUNT_TRANSACTION_LOCK_TAG)") < account_boot.index(
    "nvram_transaction_begin("
)
assert "recreate_passwd_unix_snapshot_locked(" in account_boot
assert "recreate_passwd_unix_snapshot(" not in account_boot
assert account_boot.index("recreate_passwd_unix_snapshot_locked(") < account_boot.index(
    "file_unlock(account_lock_fd)"
)

samba = function_body(services, "run_samba(void)")
account_lock_at = samba.index("file_lock(PASSWD_ACCOUNT_TRANSACTION_LOCK_TAG)")
samba_lock_at = samba.index("samba_config_transaction_lock_acquire(")
assert account_lock_at < samba_lock_at
assert account_lock_at < samba.index("nvram_transaction_begin(")
assert account_lock_at < samba.index("samba_config_transaction_begin_with_accounts(")
assert "recreate_passwd_unix_snapshot_locked(" in samba
assert "recreate_passwd_unix_snapshot(" not in samba

lock_fail_at = samba.index("if (lock_fd < 0)", samba_lock_at)
lock_fail_end = samba.index("\n\t}", lock_fail_at)
assert "file_unlock(account_lock_fd)" in samba[lock_fail_at:lock_fail_end]
samba_release_at = samba.rindex("samba_config_transaction_lock_release(")
account_release_at = samba.rindex("file_unlock(account_lock_fd)")
assert samba_release_at < account_release_at

print("passwd/account cross-process transaction lock contract: PASS")
