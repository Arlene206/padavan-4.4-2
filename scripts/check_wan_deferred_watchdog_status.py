#!/usr/bin/env python3
"""Verify watchdog startup failures are propagated when WAN reconnect is deferred."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
WAN = (RC / "net_wan.c").read_text()
WATCHDOG = (RC / "watchdog.c").read_text()
HEADER = (RC / "rc.h").read_text()
DEFERRED_TEST = (RC / "tests/wan_deferred_reconnect_policy.c").read_text()


def body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    state = "code"
    quote = ""
    index = opening
    while index < len(source):
        char = source[index]
        nxt = source[index + 1] if index + 1 < len(source) else ""
        if state == "code":
            if char == "/" and nxt == "*":
                state = "block"
                index += 2
                continue
            if char == "/" and nxt == "/":
                state = "line"
                index += 2
                continue
            if char in ("'", '"'):
                state = "quote"
                quote = char
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:index]
        elif state == "quote":
            if char == chr(92):
                index += 2
                continue
            if char == quote:
                state = "code"
        elif state == "line" and char == chr(10):
            state = "code"
        elif state == "block" and char == "*" and nxt == "/":
            state = "code"
            index += 2
            continue
        index += 1
    raise AssertionError("unterminated function: " + signature)


def require(condition, message):
    if not condition:
        raise SystemExit("deferred WAN watchdog status contract: FAIL: " + message)


notification = body(WAN, "queue_internet_lost_action_from_policy(int *skip_hook)")
priority_write = "priority_status = wan_nvram_int_status("
priority_key = '"modem_prio",'
priority_gate = "if (priority_status != 0)"
priority_log = "cannot publish modem priority before automatic reconnect"
priority_queue = 'queue_internet_lost_action("auto_wan_reconnect",'
write_pos = notification.index(priority_write)
key_pos = notification.index(priority_key, write_pos)
gate_pos = notification.index(priority_gate, key_pos)
log_pos = notification.index(priority_log, gate_pos)
queue_pos = notification.index(priority_queue, log_pos)
require(write_pos < key_pos < gate_pos < log_pos < queue_pos,
        "automatic USB-WAN reconnect must be gated on checked modem-priority publication")
require("nvram_set_int(\"modem_prio\"" not in notification,
        "modem reconnect priority must not use the unchecked direct NVRAM setter")
require("return action_error;" in notification[gate_pos:queue_pos],
        "failed modem-priority publication must abort before the automatic reconnect enqueue")

priority_helper = body(WAN, "wan_nvram_int_status(const char *param_name, int value)")
require("api_result = nvram_set_int(param_name, value);" in priority_helper
        and "saved_errno = errno;" in priority_helper
        and "rc_wan_nvram_write_status(api_result, saved_errno)" in priority_helper,
        "persistent modem-priority writes must preserve the original setter semantics and API errno")

reconnect = body(WAN, "try_wan_reconnect(int try_use_modem, long pause_in_seconds)")
require(
    any(line.strip().split() == ["int", "start_watchdog(void);"]
        for line in HEADER.splitlines()),
    "watchdog startup must have a status-returning public contract",
)
watchdog_start = body(WATCHDOG, "start_watchdog(void)")
watchdog_start_compact = "".join(watchdog_start.split())
require(
    "PROCESS_PRESENCE_START_ABORT" in watchdog_start
    and 'returnwatchdog_rollback_failed_start(launch_status,launch_errno,"launcher");'
    in watchdog_start_compact
    and 'returnwatchdog_rollback_failed_start(-1,ETIMEDOUT,"readinesstimeout");'
    in watchdog_start_compact,
    "watchdog inventory, launcher and readiness failures must remain visible",
)

deferred_start = reconnect.index("if (pause_in_seconds > 0)")
deferred = reconnect[deferred_start:]
schedule_call = "status = schedule_deferred_wan_reconnect_status("
watchdog_call = "status = start_watchdog();"
schedule_pos = deferred.index(schedule_call)
schedule_gate = deferred.index("if (status != 0)", schedule_pos)
schedule_error = deferred.index("cannot publish deferred WAN reconnect deadline", schedule_gate)
schedule_return = deferred.index("return wan_start_abort_with_error_state(status);", schedule_error)
watchdog_pos = deferred.index(watchdog_call, schedule_return)
watchdog_gate = deferred.index("if (status != 0)", watchdog_pos)
watchdog_error = deferred.index(
    "cannot schedule deferred WAN reconnect because watchdog startup failed",
    watchdog_gate,
)
watchdog_return = deferred.index("return wan_start_abort_with_error_state(status);", watchdog_error)
success_log = deferred.index(
    'logmessage(LOGNAME, "WAN up delay: %lds.", pause_in_seconds);',
    watchdog_return,
)
success_return = deferred.index("return 0;", success_log)
positions = (
    schedule_pos,
    schedule_gate,
    schedule_error,
    schedule_return,
    watchdog_pos,
    watchdog_gate,
    watchdog_error,
    watchdog_return,
    success_log,
    success_return,
)
require(positions == tuple(sorted(positions)),
        "checked deadline publication and watchdog errors must precede reconnect success")
require('nvram_set_int_temp("deferred_wanup_t"' not in WAN,
        "deferred reconnect must use checked NVRAM publication")
policy = (RC / "wan_deferred_reconnect_policy.h").read_text()
require("wan_deferred_reconnect_schedule" in policy and "INT_MAX" in policy,
        "deferred reconnect policy must enforce the watchdog integer deadline domain")
pause_reader = "".join(body(WAN, "get_nvram_int_checked_status(const char *param_name, int *value)").split())
require("rc_wan_nvram_read_int_status(api_result,saved_errno,stored_value,0,value)" in pause_reader,
        "deferred reconnect delay must retain the legacy missing-key zero default")

pause = body(WAN, "auto_wan_reconnect_pause(void)")
pause_read = 'status = get_nvram_int_checked_status("di_recon_pause", &pause_seconds);'
pause_gate = "if (status != 0)"
pause_abort = "aborting automatic WAN reconnect because delay configuration is unavailable"
pause_return = "return status;"
pause_start = "return try_wan_reconnect(1, pause_seconds);"
pause_positions = (
    pause.index(pause_read),
    pause.index(pause_gate),
    pause.index(pause_abort),
    pause.index(pause_return, pause.index(pause_gate)),
    pause.index(pause_start),
)
require(pause_positions == tuple(sorted(pause_positions)),
        "automatic reconnect must abort before stop/start when its delay NVRAM read fails")
require('nvram_get_int("di_recon_pause")' not in pause,
        "automatic reconnect delay must not collapse NVRAM errors into immediate reconnect")

deferred_connect = body(WAN, "deferred_wan_connect(void)")
deferred_compact = "".join(deferred_connect.split())
deadline_read = deferred_compact.index(
    'status=get_nvram_int_checked_status("deferred_wanup_t",&deferred_deadline);'
)
deadline_policy = deferred_compact.index(
    "status=wan_deferred_reconnect_deadline_due(deferred_deadline,now,&deferred_due);"
)
due_guard = deferred_compact.index("if(!deferred_due)return0;")
mode_read = deferred_compact.index(
    "ap_mode_status=get_ap_mode_status(&is_ap_mode);"
)
mode_action = deferred_compact.index(
    "status=wan_deferred_reconnect_mode_action(ap_mode_status,is_ap_mode,&start_allowed,&cancel_pending);"
)
mode_gate = deferred_compact.index("if(status!=0){", mode_action)
mode_error = deferred_compact.index(
    "cannotverifyAP/routermodebeforedeferredWANreconnect", mode_gate
)
mode_return = deferred_compact.index("returnstatus;", mode_error)
cancel_gate = deferred_compact.index("if(cancel_pending){", mode_return)
cancel_call = deferred_compact.index(
    "status=clear_deferred_wan_reconnect_status();", cancel_gate
)
cancel_error_gate = deferred_compact.index("if(status!=0)", cancel_call)
cancel_return = deferred_compact.index("returnstatus;", cancel_error_gate)
router_guard = deferred_compact.index("if(!start_allowed)returnEINVAL;", cancel_return)
script_check = deferred_compact.index(
    'script_link_state=ppp_callback_link_state_with("/sbin/rc",SCRIPT_UDHCPC_WAN,&ppp_callback_link_system_ops)'
)
script_errno = deferred_compact.index("script_link_errno=errno;", script_check)
script_decision = deferred_compact.index(
    "script_status=wan_deferred_reconnect_callback_ready(script_link_state,script_link_errno,&script_exists);",
    script_errno,
)
script_error = deferred_compact.index("if(script_status!=0){", script_decision)
script_return = deferred_compact.index("returnscript_status;", script_error)
script_guard = deferred_compact.index("if(script_exists)return0;", script_return)
modem_select = deferred_compact.index("status=select_usb_modem_to_wan();")
select_gate = deferred_compact.index("if(status!=0){", modem_select)
select_return = deferred_compact.index("returnstatus;", select_gate)
deadline_clear = deferred_compact.index(
    "status=clear_deferred_wan_reconnect_status();", select_return
)
clear_gate = deferred_compact.index("if(status!=0){", deadline_clear)
clear_return = deferred_compact.index("returnstatus;", clear_gate)
wan_start = deferred_compact.index("status=start_wan_with_remote_service_status(&wan_remote_service_status);")
require("int wan_remote_service_status = 0;" in deferred_connect,
        "deferred L2TP gate must use the separately captured WAN route readiness")
l2tp_errno_capture = deferred_compact.index(
    "wan_start_errno=errno;", wan_start
)
l2tp_merge = deferred_compact.index(
    "returnmerge_l2tp_server_start_status(status,wan_remote_service_status,wan_start_errno);",
    l2tp_errno_capture,
)
require("int wan_start_errno;" in deferred_connect,
        "deferred reconnect must declare the WAN startup errno handoff")
require(wan_start < l2tp_errno_capture < l2tp_merge,
        "deferred reconnect must capture WAN errno before L2TP status merging")
deferred_positions = (
    deadline_read, deadline_policy, due_guard, mode_read, mode_action,
    mode_gate, mode_error, mode_return, cancel_gate, cancel_call,
    cancel_error_gate, cancel_return, router_guard, script_check,
    script_errno, script_decision, script_error, script_return, script_guard,
    modem_select, select_gate, select_return,
    deadline_clear, clear_gate, clear_return, wan_start, l2tp_merge,
)
require(deferred_positions == tuple(sorted(deferred_positions)),
        "deferred reconnect must verify current router/AP mode before inspecting DHCP state or selecting a modem")
require(
    "wan_deferred_reconnect_mode_action" in (RC / "wan_deferred_reconnect_policy.h").read_text()
    and "test_deferred_reconnect_requires_verified_router_mode" in DEFERRED_TEST,
    "router/AP mode gate must have a policy helper and a registered regression",
)

require(
    "wan_deferred_reconnect_callback_ready" in policy
    and "test_deferred_callback_marker_requires_exact_owned_link" in DEFERRED_TEST,
    "deferred reconnect must verify exact managed callback identity before treating it as active",
)
require(
    "check_if_file_exist_status(SCRIPT_UDHCPC_WAN" not in deferred_compact,
    "generic DHCP callback path existence must not suppress a deferred reconnect",
)
require(
    "wan_deferred_reconnect_deadline_due" in policy
    and "deadline <= now" in policy
    and "deadline < 0" in policy,
    "deferred deadline policy must reject stale and malformed queue events",
)
require(
    "test_deadline_due_only_for_published_expired_requests" in DEFERRED_TEST,
    "deadline due/future/cleared/invalid policy regression must be present",
)

print("Deferred WAN reconnect reports publication and watchdog failures: PASS")
