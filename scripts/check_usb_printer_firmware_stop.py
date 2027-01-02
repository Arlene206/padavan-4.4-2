#!/usr/bin/env python3
"""Source-contract checks for transactional USB printer group-stop rollback."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
RC_DIR = ROOT / "trunk/user/rc/src"
usb = (RC_DIR / "services_usb.c").read_text()
rc = (RC_DIR / "rc.c").read_text()
services = (RC_DIR / "services.c").read_text()
rc_header = (RC_DIR / "rc.h").read_text()
policy = (RC_DIR / "usb_printer_stop_rollback_policy.h").read_text()
test = (RC_DIR / "tests/usb_printer_stop_rollback_policy.c").read_text()
p910nd_policy = (RC_DIR / "usb_printer_p910nd_policy.h").read_text()
p910nd_test = (RC_DIR / "tests/usb_printer_p910nd_policy.c").read_text()


def function_body(source, signature):
    start = source.find(signature)
    if start < 0:
        raise AssertionError("missing function: " + signature)
    brace = source.find("{", start + len(signature))
    if brace < 0:
        raise AssertionError("missing function body: " + signature)

    depth = 0
    state = "code"
    index = brace
    while index < len(source):
        char = source[index]
        following = source[index + 1] if index + 1 < len(source) else ""
        if state == "code":
            if char == "/" and following == "*":
                state = "block"
                index += 1
            elif char == "/" and following == "/":
                state = "line"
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
                    return source[start:index + 1]
        elif state in ("string", "char"):
            if char == "\\":
                index += 1
            elif (state == "string" and char == '"') or (
                state == "char" and char == "'"
            ):
                state = "code"
        elif state == "block" and char == "*" and following == "/":
            state = "code"
            index += 1
        elif state == "line" and char == "\n":
            state = "code"
        index += 1

    raise AssertionError("unterminated function: " + signature)


snapshot = function_body(
    usb, "usb_printer_stop_rollback_snapshot(unsigned int *running_mask)"
)
restore = function_body(
    usb, "usb_printer_stop_rollback_restore_unlocked(unsigned int running_mask)"
)
rollback_declaration = """/*
 * The caller holds the shared printer lifecycle lock across this snapshot,
 * stop and any compensating restart. Share the same transaction with firmware
 * shutdown and reconfigure/restart so a partial stop cannot strand the group.
 */
static int
usb_printer_stop_spoolers_with_rollback_unlocked(void)"""
assert rollback_declaration in usb
assert "\nint\n" + rollback_declaration not in usb
rollback_helper = function_body(
    usb, "usb_printer_stop_spoolers_with_rollback_unlocked(void)"
)
transaction = function_body(
    usb, "stop_usb_printer_spoolers_with_rollback(void)"
)
start_transaction = function_body(
    usb, "usb_printer_spoolers_start_transaction(int call_fw)"
)
generic_stop = function_body(usb, "stop_usb_printer_spoolers(void)")
firmware = function_body(rc, "flash_firmware(void)")

assert '#include "usb_printer_stop_rollback_policy.h"' in usb
record_snapshot = function_body(
    usb, "usb_printer_stop_rollback_record_daemon(unsigned int *running_mask,"
)
assert "usb_printer_daemon_presence_status(process_name, &is_running)" in record_snapshot
assert "usb_printer_stop_rollback_snapshot_record(" in record_snapshot
assert 'running_mask, "u2ec", USB_PRINTER_STOP_ROLLBACK_U2EC_BIT' in snapshot
assert 'running_mask, "lpd", USB_PRINTER_STOP_ROLLBACK_LPD_BIT' in snapshot
assert 'char process_name[] = "p9100d";' in snapshot
assert "process_name[4] = (char)('0' + port);" in snapshot
assert "port < 10" in snapshot
legacy_p910nd_at = snapshot.index(
    'running_mask, "p910nd", USB_PRINTER_STOP_ROLLBACK_P910_BIT(0)'
)
port_loop_at = snapshot.index("for (port = 0; port < 10; port++)")
assert legacy_p910nd_at < port_loop_at

# Snapshot every enabled daemon while the caller holds the common lock.
snapshot_at = rollback_helper.index(
    "usb_printer_stop_rollback_snapshot(&running_mask)"
)
snapshot_abort = rollback_helper.index("if (snapshot_status != 0)", snapshot_at)
stop_at = rollback_helper.index("stop_usb_printer_spoolers_unlocked()", snapshot_abort)
stop_errno_at = rollback_helper.index("stop_errno = errno;", stop_at)
rollback_gate = rollback_helper.index(
    "usb_printer_stop_rollback_required(snapshot_status, stop_status)",
    stop_errno_at,
)
rollback_at = rollback_helper.index(
    "usb_printer_stop_rollback_restore_unlocked(", rollback_gate
)
rollback_errno_at = rollback_helper.index("rollback_errno = errno;", rollback_at)
primary_errno_at = rollback_helper.index(
    "usb_printer_stop_rollback_result_errno(", rollback_errno_at
)
assert snapshot_at < snapshot_abort < stop_at < stop_errno_at < rollback_gate < rollback_at < rollback_errno_at < primary_errno_at
assert "errno = snapshot_status;" in rollback_helper[snapshot_abort:stop_at]
assert "errno = saved_errno;" in rollback_helper[primary_errno_at:]
assert "errno = 0;" in rollback_helper[rollback_at:]
# Firmware and reconfigure callers use the same helper while holding the lock.
lock_at = transaction.index("usb_printer_lifecycle_lock_acquire()")
helper_at = transaction.index("usb_printer_stop_spoolers_with_rollback_unlocked()")
finish_at = transaction.index("usb_printer_lifecycle_finish(lock_fd, stop_status)")
assert lock_at < helper_at < finish_at
start_lock = start_transaction.index("usb_printer_lifecycle_lock_acquire()")
authorization = start_transaction.index("services_protected_listener_start_status(")
start_helper = start_transaction.index("usb_printer_stop_spoolers_with_rollback_unlocked()")
start_abort = start_transaction.index("if (stop_status != 0)", start_helper)
start_exec = start_transaction.index("exec_printer_daemons(call_fw)", start_abort)
assert start_lock < authorization < start_helper < start_abort < start_exec
assert "prior group restored where possible" in start_transaction
assert "stop_usb_printer_spoolers_with_rollback()" not in generic_stop

# Roll back only members confirmed RUNNING before the stop. Keep attempting
# independent members, and preserve the first rollback-start error for logs.
for bit, starter in (
    ("USB_PRINTER_STOP_ROLLBACK_U2EC_BIT", "start_u2ec()"),
    ("USB_PRINTER_STOP_ROLLBACK_LPD_BIT", "start_lpd()"),
):
    assert "if (running_mask & " + bit + ")" in restore
    assert starter in restore
assert "port < 10" in restore
assert "USB_PRINTER_STOP_ROLLBACK_P910_BIT(port)" in restore
assert 'devlp[sizeof("/dev/usb/lp") - 1]' in restore
assert "start_p910nd(devlp)" in restore
assert "usb_printer_record_rollback_start_status(" in restore
assert "first_status != 0 ? first_errno : 0" in restore

# stop_services() contains the generic printer stop hooks. The dedicated
# transaction must run first, while the original daemon group is still live;
# the later generic stop calls then observe ABSENT members and are harmless.
assert "int stop_usb_printer_spoolers_with_rollback(void);" in rc_header
firmware_stop_at = firmware.index(
    "usb_stop_status = stop_usb_printer_spoolers_with_rollback();"
)
firmware_stop_failure = firmware.index("if (usb_stop_status != 0)", firmware_stop_at)
firmware_background_restore = firmware.index(
    "firmware_update_restore_background_services(&background_services);",
    firmware_stop_failure,
)
firmware_abort_errno = firmware.index(
    "rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO);",
    firmware_stop_failure,
)
firmware_abort_return = firmware.index("return -1;", firmware_abort_errno)
services_group = function_body(
    services, "stop_services_internal(int stopall, int stop_usb_printer)"
)
generic_services = function_body(services, "stop_services(int stopall)")
services_without_printer = function_body(
    services, "stop_services_without_usb_printer(int stopall)"
)
assert "if (stop_usb_printer)" in services_group
for hook in ("stop_p910nd()", "stop_lpd()", "stop_u2ec()"):
    assert hook in services_group
assert "return stop_services_internal(stopall, 1);" in generic_services
assert "return stop_services_internal(stopall, 0);" in services_without_printer
assert "int stop_services_without_usb_printer(int stopall);" in rc_header
services_stop_at = firmware.index(
    "service_stop_status = stop_services_without_usb_printer(0);"
)
storage_eject_at = firmware.index("safe_remove_all_stor_devices_with_snapshot(")
assert firmware_stop_at < firmware_stop_failure < firmware_background_restore < firmware_abort_errno < firmware_abort_return
assert firmware_stop_at < services_stop_at < storage_eject_at
assert "service_stop_status = stop_services(0);" not in firmware
assert firmware.count("stop_usb_printer_spoolers_with_rollback()") == 1
assert "usb_stop_status = stop_usb_printer_spoolers();" not in firmware

assert "usb_printer_stop_rollback_snapshot_record(" in policy
assert "usb_printer_stop_rollback_required(" in policy
assert "usb_printer_stop_rollback_result_errno(" in policy
for marker in (
    "test_snapshot_records_only_verified_running_daemons",
    "test_legacy_p910nd_alias_shares_port_zero_rollback_slot",
    "test_unknown_inventory_aborts_snapshot_without_mutating_mask",
    "test_invalid_snapshot_arguments_fail_closed",
    "test_failed_group_stop_requires_a_complete_snapshot_before_restore",
    "test_original_stop_errno_wins_over_rollback_failure",
):
    assert marker + "();" in test

p910nd_scan = function_body(
    usb, "usb_printer_p910nd_start_presence(void *context, int *scan_error)"
)
p910nd_start = function_body(usb, "int\nstart_p910nd(char *devlp)")
p910nd_scan_compact = "".join(p910nd_scan.split())
assert "usb_printer_daemon_scan(context,&current_error)" in p910nd_scan_compact
assert 'strcmp(process_name,"p9100d")==0' in p910nd_scan_compact
assert (
    'if(current_presence==PROCESS_PRESENCE_ABSENT&&process_name&&'
    'strcmp(process_name,"p9100d")==0)legacy_presence='
    'usb_printer_daemon_scan((void*)"p910nd",&legacy_error);'
) in p910nd_scan_compact
assert (
    "usb_printer_p910nd_presence_merge(current_presence,current_error,"
    "legacy_presence,legacy_error,scan_error)" in p910nd_scan_compact
)
assert "usb_printer_p910nd_start_presence" in p910nd_start
assert "usb_printer_p910nd_presence_merge" in p910nd_policy
assert "current_presence != PROCESS_PRESENCE_ABSENT" in p910nd_policy
assert "legacy_error > 0 ? legacy_error : EIO" in p910nd_policy
assert "test_legacy_p910nd_alias_presence_is_fail_closed" in p910nd_test

print("USB printer firmware-stop rollback source contract: PASS")
