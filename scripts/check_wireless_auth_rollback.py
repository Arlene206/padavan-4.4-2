#!/usr/bin/env python3
"""Check 802.1X startup rollback and PID 1 readiness propagation."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"


def require(ok, message):
    if not ok:
        raise SystemExit("wireless auth rollback contract: FAIL: " + message)


def body(source, marker):
    start = source.find(marker)
    require(start >= 0, "missing function " + marker)
    brace = source.find("{", start + len(marker))
    require(brace >= 0, "missing body for " + marker)
    depth, state, escaped, index = 0, "code", False, brace
    while index < len(source):
        ch = source[index]
        nxt = source[index + 1] if index + 1 < len(source) else ""
        if state == "line":
            if ch == "\n":
                state = "code"
        elif state == "block":
            if ch == "*" and nxt == "/":
                state = "code"
                index += 1
        elif state == "string":
            if escaped:
                escaped = False
            elif ch == "\\":
                escaped = True
            elif ch == '"':
                state = "code"
        elif state == "char":
            if escaped:
                escaped = False
            elif ch == "\\":
                escaped = True
            elif ch == "'":
                state = "code"
        else:
            if ch == "/" and nxt == "/":
                state = "line"
                index += 1
            elif ch == "/" and nxt == "*":
                state = "block"
                index += 1
            elif ch == '"':
                state = "string"
            elif ch == "'":
                state = "char"
            elif ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return source[brace + 1:index]
        index += 1
    require(False, "unterminated function " + marker)


services = (RC / "services.c").read_text()
wifi_source = (RC / "net_wifi.c").read_text()
restart_policy = (RC / "wireless_restart_policy.h").read_text()
rc_source = (RC / "rc.c").read_text()
rc_header = (RC / "rc.h").read_text()
policy = (RC / "wireless_auth_start_rollback_policy.h").read_text()
test = (RC / "tests/wireless_auth_start_rollback_policy.c").read_text()
process = (ROOT / ".github/workflows/process-lifecycle-regression.yml").read_text()
xy = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()

service_body = body(services, "start_services_once(int is_ap_mode, int *fatal_rollback_status,")
require('#include "wireless_auth_start_rollback_policy.h"' in services,
        "missing rollback policy include")
service_compact = "".join(service_body.split())
require("if(!fatal_rollback_status||!fatal_rollback_errno)" in service_compact and
        "*fatal_rollback_status=0;*fatal_rollback_errno=0;" in service_compact,
        "fatal rollback status and errno outputs not validated and initialized")
require("wireless_auth_start_rollback_operation_errno" in policy,
        "missing primary rollback errno selector")

service_compact = "".join(service_body.split())
for band, start, stop, radio, rollback, stop_auth, stop_radio in (
    ("5GHz", "wl_auth_start_status", "wl_auth_stop_status", "wl_radio_stop_status",
     "wl_rollback_status", "stop_8021x_wl()", "wireless_restart_stop_band_with_retry(1)"),
    ("2.4GHz", "rt_auth_start_status", "rt_auth_stop_status", "rt_radio_stop_status",
     "rt_rollback_status", "stop_8021x_rt()", "wireless_restart_stop_band_with_retry(0)"),
):
    require(f"{start} = start_8021x_" in service_body, band + " start result not captured")
    require(f"{stop} = {stop_auth};" in service_body, band + " auth stop result discarded")
    require(f"{radio} = {stop_radio};" in service_body, band + " radio stop result discarded")
    require(f"{rollback} = wireless_auth_start_rollback_status(" in service_body,
            band + " rollback policy not invoked")
    require(f"*fatal_rollback_status = {rollback};" in service_body,
            band + " fatal result not propagated")
    radio_errno = radio.replace("_status", "_errno")
    auth_errno = stop.replace("_status", "_errno")
    require(f"{radio_errno} = errno;" in service_body,
            band + " radio-stop errno not captured")
    require(f"{auth_errno} = errno;" in service_body,
            band + " authenticator-stop errno not captured")
    require(f"*fatal_rollback_errno=rc_service_start_status_errno({rollback},"
            f"wireless_auth_start_rollback_operation_errno({radio},{radio_errno},{auth_errno}));"
            in service_compact,
            band + " primary rollback errno not propagated")

require("test_startup_retry_errno_follows_selected_stop" in
        (RC / "tests/wireless_restart_policy.c").read_text(),
        "missing stop-retry errno decision-table regression")
wifi_stop = body(wifi_source, "wireless_restart_stop_band_with_retry(int is_5g)")
wifi_stop_compact = "".join(wifi_stop.split())
require("errno=0;first_status=is_5g?stop_wifi_all_wl():stop_wifi_all_rt();" in wifi_stop_compact and
        "first_errno=errno;" in wifi_stop_compact and
        "errno=0;retry_status=is_5g?stop_wifi_all_wl():stop_wifi_all_rt();" in wifi_stop_compact and
        "retry_errno=errno;" in wifi_stop_compact,
        "wireless rollback stop helper must capture both stop errnos")
require("if(first_status==0){errno=0;return0;}" in wifi_stop_compact and
        "result_status=wireless_restart_stop_retry_status(first_status,retry_status);" in wifi_stop_compact and
        "errno=wireless_restart_stop_retry_errno(first_status,first_errno,retry_status,retry_errno);" in wifi_stop_compact and
        "returnresult_status;" in wifi_stop_compact,
        "wireless rollback stop helper must restore errno selected by the status policy")
retry_policy = body(restart_policy, "wireless_restart_stop_retry_status(")
require("if (retry_status == 0)" in retry_policy and
        "return 0;" in retry_policy and
        "return first_status != 0 ? first_status : retry_status;" in retry_policy,
        "wireless retry policy must accept successful recovery and preserve the first failure otherwise")
retry_errno_policy = body(restart_policy, "wireless_restart_stop_retry_errno(")
require("if (retry_status == 0)" in retry_errno_policy and
        "return 0;" in retry_errno_policy and
        "return first_status != 0 ? first_errno : retry_errno;" in retry_errno_policy,
        "wireless retry errno policy must match the selected status")

compact = "".join(service_body.split())
next_band_gate = "if(!wireless_auth_start_next_band_allowed(*fatal_rollback_status))"
require(next_band_gate in compact, "missing inter-band rollback gate")
next_band_gate_at = compact.index(next_band_gate)
next_band_start_at = compact.index("rt_auth_start_status=start_8021x_rt()")
require(next_band_gate_at < next_band_start_at,
        "2.4GHz authenticator starts before 5GHz rollback is checked")
require("returnstart_status;" in compact[next_band_gate_at:next_band_start_at],
        "incomplete 5GHz rollback does not abort remaining startup")
gate = "if(*fatal_rollback_status!=0)"
require(gate in compact, "missing early service-start gate")
require(compact.index(gate) < compact.index("start_httpd(0)"),
        "HTTP daemon starts before rollback is checked")

policy_body = body(policy, "wireless_auth_start_rollback_status(")
policy_markers = (
    "if (start_status == 0)",
    "if (radio_stop_status != 0)",
    "return radio_stop_status;",
    "return auth_stop_status;",
)
require(all(marker in policy_body for marker in policy_markers) and
        [policy_body.index(marker) for marker in policy_markers] ==
        sorted(policy_body.index(marker) for marker in policy_markers),
        "rollback helper must preserve radio shutdown failure and later auth-stop failure")
next_band_body = body(policy, "wireless_auth_start_next_band_allowed(")
require("return fatal_rollback_status == 0;" in next_band_body,
        "next-band policy must reject every nonzero rollback result")
for case in (
    "test_authenticator_stop_requires_confirmed_radio_shutdown",
    "test_successful_start_is_not_rolled_back",
    "test_complete_rollback_is_recoverable",
    "test_authenticator_stop_failure_is_fatal_after_radio_shutdown",
    "test_positive_authenticator_stop_failure_is_fatal_after_radio_shutdown",
    "test_radio_shutdown_failure_is_fatal",
    "test_positive_radio_shutdown_failure_is_fatal",
    "test_radio_error_precedes_skipped_authenticator_cleanup",
    "test_first_cleanup_error_is_preserved",
    "test_rollback_errno_follows_the_primary_cleanup_failure",
    "test_next_band_allowed_after_complete_rollback",
    "test_next_band_blocked_after_incomplete_rollback",
    "Wireless 802.1X failed-start rollback policy: PASS",
):
    require(case in test, "missing C regression " + case)


shutdown_body = body(rc_source, "shutdown_router(int level)")
compact_shutdown = "".join(shutdown_body.split())
require("stop_8021x_all()" not in compact_shutdown,
        "shutdown must not stop all authenticators before band teardown")
for band, radio_stop, auth_gate, auth_stop, skipped in (
    ("5GHz", "wifi_wl_stop_status=stop_wifi_all_wl();",
     "if(wireless_auth_cleanup_authenticator_allowed(wifi_wl_stop_status)){",
     "wl_auth_stop_status=stop_8021x_wl();",
     "else{wl_auth_stop_status=-ECANCELED;"),
    ("2.4GHz", "wifi_rt_stop_status=stop_wifi_all_rt();",
     "if(wireless_auth_cleanup_authenticator_allowed(wifi_rt_stop_status)){",
     "rt_auth_stop_status=stop_8021x_rt();",
     "else{rt_auth_stop_status=-ECANCELED;"),
):
    markers = (radio_stop, auth_gate, auth_stop, skipped)
    require(all(marker in compact_shutdown for marker in markers),
            band + " shutdown radio/authenticator safety gate is incomplete")
    positions = [compact_shutdown.index(marker) for marker in markers]
    require(positions == sorted(positions),
            band + " shutdown must confirm VIF teardown before stopping 802.1X")
    require(f"keeping{band}802.1Xactivebecauseradioshutdownisunconfirmed" in compact_shutdown,
            band + " shutdown must log that the authenticator is intentionally kept alive")
require("auth_stop_status=rc_first_service_start_status(wl_auth_stop_status,rt_auth_stop_status);" in compact_shutdown,
        "shutdown must aggregate both per-band authenticator cleanup results")
require("auth_stop_status==0" in compact_shutdown,
        "shutdown persistence gate must retain authenticator cleanup failure")
cleanup_body = body(policy, "wireless_auth_cleanup_authenticator_allowed(")
require("return radio_stop_status == 0;" in cleanup_body,
        "shared authenticator cleanup gate must require confirmed band shutdown")

init_body = body(rc_source, "init_router(void)")
compact_init = "".join(init_body.split())
require("intwireless_auth_rollback_status=0;" in compact_init and
        "intwireless_auth_rollback_errno=0;" in compact_init,
        "PID 1 rollback status/errno outputs not initialized")
require("start_services_once(is_ap_mode,&wireless_auth_rollback_status,&wireless_auth_rollback_errno)" in compact_init,
        "PID 1 does not receive both rollback outputs")
require("if(wireless_auth_rollback_status!=0)" in compact_init,
        "PID 1 is not fail-closed")
rollback_gate = compact_init.index("if(wireless_auth_rollback_status!=0)")
diagnostic = compact_init.index("errno=%d", rollback_gate)
errno_restore = compact_init.index(
    "rc_service_lifecycle_restore_errno(wireless_auth_rollback_errno);",
    diagnostic
)
fatal_return = compact_init.index("returnINIT_ROUTER_RESULT_FATAL;", errno_restore)
require(rollback_gate < diagnostic < errno_restore < fatal_return,
        "PID 1 must log and restore rollback errno before returning fatal")
for later in ("notify_leds_detect_link()", "start_rwfs_optware()",
              'system("/usr/bin/copyscripts.sh")'):
    require(fatal_return < compact_init.index(later),
            "boot continues after incomplete rollback: " + later)
rc_header_compact = "".join(rc_header.split())
require("intstart_services_once(intis_ap_mode,int*fatal_rollback_status,int*fatal_rollback_errno);" in
        rc_header_compact,
        "rc.h must declare both rollback status and errno outputs")

pull = process.index("\n  pull_request:")
jobs = process.index("\njobs:")
for name, section in (("push", process[:pull]), ("pull_request", process[pull:jobs])):
    for path in (
        "trunk/user/rc/src/wireless_auth_start_rollback_policy.h",
        "trunk/user/rc/src/tests/wireless_auth_start_rollback_policy.c",
        "scripts/check_wireless_auth_rollback.py",
    ):
        require('"' + path + '"' in section, name + " filter misses " + path)
require("wireless-auth-start-rollback" in process and
        "check_wireless_auth_rollback.py" in process,
        "process workflow omits rollback test/checker")

xy_jobs = xy.index("\njobs:")
require('"trunk/user/rc/src/wireless_auth_start_rollback_policy.h"' in xy[:xy_jobs],
        "XY-C1 push path filter misses rollback header")
print("Wireless 802.1X startup rollback -> PID 1 fatal gate: PASS")
