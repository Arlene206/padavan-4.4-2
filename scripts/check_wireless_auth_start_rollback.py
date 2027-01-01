#!/usr/bin/env python3
"""Verify fail-closed 802.1X startup, shutdown and firmware update paths."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"


def function_body(source: str, signature: str) -> str:
    """Return a C function body, skipping prototypes with the same signature."""
    position = 0
    while True:
        start = source.find(signature, position)
        if start < 0:
            raise AssertionError("missing function definition: " + signature)
        after = start + len(signature)
        brace = source.find("{", after)
        if brace < 0:
            raise AssertionError("missing function body: " + signature)
        if source.find(";", after, brace) >= 0:
            position = after
            continue
        depth = 0
        for cursor in range(brace, len(source)):
            if source[cursor] == "{":
                depth += 1
            elif source[cursor] == "}":
                depth -= 1
                if depth == 0:
                    return source[brace + 1:cursor]
        raise AssertionError("unterminated function: " + signature)


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


services = (RC / "services.c").read_text()
router = (RC / "rc.c").read_text()
wireless = (RC / "net_wifi.c").read_text()
rollback_policy = (RC / "wireless_auth_start_rollback_policy.h").read_text()
rc_header = (RC / "rc.h").read_text()
restart_policy = (RC / "wireless_restart_policy.h").read_text()
policy_tests = (RC / "tests/wireless_auth_start_rollback_policy.c").read_text()
snapshot_policy = (RC / "wireless_auth_start_snapshot_policy.h").read_text()
snapshot_tests = (RC / "tests/wireless_auth_start_snapshot_policy.c").read_text()

require('#include "wireless_auth_start_rollback_policy.h"' in services,
        "services.c must include the tested rollback policy")
require("wireless_auth_start_config_snapshot_read_with" in snapshot_policy and
        "rc_wan_nvram_copy_snapshot" in snapshot_policy and
        "WIRELESS_AUTH_START_VALUE_SIZE" in snapshot_policy and
        "wireless_radio_nvram_int_status" in snapshot_policy and
        "wireless_auth_mode_resolve_status" in snapshot_policy,
        "802.1X startup snapshot policy is incomplete")

snapshot_cases = (
    "test_all_startup_values_share_one_transaction",
    "test_guest_only_start_does_not_read_unused_auth_mode",
    "test_missing_values_keep_legacy_zero_and_disabled_defaults",
    "test_read_failure_closes_transaction_and_invalidates_tuple",
    "test_transaction_close_failure_invalidates_tuple",
    "test_begin_failure_has_no_partial_reads",
    "test_malformed_threshold_rejects_complete_snapshot",
    "test_invalid_auth_mode_key_is_rejected_without_opening_transaction",
)
for case in snapshot_cases:
    require(f"{case}(void)" in snapshot_tests and f"{case}()" in snapshot_tests,
            "missing or uncalled startup snapshot test: " + case)

require("wireless_auth_start_rollback_status" in rollback_policy and
        "wireless_auth_start_rollback_operation_errno" in rollback_policy and
        "wireless_auth_cleanup_authenticator_allowed" in rollback_policy and
        "wireless_auth_start_next_band_allowed" in rollback_policy,
        "rollback policy API is incomplete")

boot = function_body(services,
                     "start_services_once(int is_ap_mode, int *fatal_rollback_status,")
compact = "".join(boot.split())
require("if(!fatal_rollback_status||!fatal_rollback_errno){errno=EINVAL;returnEINVAL;}" in compact and
        "*fatal_rollback_status=0;*fatal_rollback_errno=0;" in compact,
        "fatal rollback status and errno outputs must be validated and initialized")
require("start_services_once(int is_ap_mode, int *fatal_rollback_status," in rc_header and
        "int *fatal_rollback_errno);" in rc_header,
        "rc.h must expose both fatal rollback outputs")

for prefix, band, whole_band in (("wl", "5GHz", 1), ("rt", "2.4GHz", 0)):
    markers = (
        f"{prefix}_auth_start_status=start_8021x_{prefix}();",
        f"{prefix}_auth_start_errno=errno;",
        f"if({prefix}_auth_start_status!=0){{",
        f"errno=0;{prefix}_radio_stop_status=wireless_restart_stop_band_with_retry({whole_band});",
        f"{prefix}_radio_stop_errno=errno;",
        "if(wireless_auth_cleanup_authenticator_allowed("
        f"{prefix}_radio_stop_status)){{",
        f"errno=0;{prefix}_auth_stop_status=stop_8021x_{prefix}();",
        f"{prefix}_auth_stop_errno=errno;",
        f"}}else{{{prefix}_auth_stop_status=-ECANCELED;",
        f"{prefix}_rollback_status=wireless_auth_start_rollback_status("
        f"{prefix}_auth_start_status,{prefix}_auth_stop_status,"
        f"{prefix}_radio_stop_status);",
        f"if({prefix}_rollback_status!=0){{",
        f"if(*fatal_rollback_status==0){{*fatal_rollback_status={prefix}_rollback_status;",
        f"*fatal_rollback_errno=rc_service_start_status_errno({prefix}_rollback_status,wireless_auth_start_rollback_operation_errno({prefix}_radio_stop_status,{prefix}_radio_stop_errno,{prefix}_auth_stop_errno));}}",
        "start_status=rc_service_start_status_with_errno("
        f"start_status,{prefix}_auth_start_status,{prefix}_auth_start_errno);",
    )
    positions = []
    for marker in markers:
        require(marker in compact, f"{band} rollback contract missing: {marker}")
        positions.append(compact.index(marker))
    require(positions == sorted(positions),
            f"{band} radio-before-auth cleanup and startup errno order changed")
    auth_gate = (
        f"if(wireless_auth_cleanup_authenticator_allowed({prefix}_radio_stop_status)){{"
    )
    auth_stop_call = f"{prefix}_auth_stop_status=stop_8021x_{prefix}();"
    skip_auth_branch = f"}}else{{{prefix}_auth_stop_status=-ECANCELED;"
    require(auth_gate in compact and auth_stop_call in compact and
            skip_auth_branch in compact and
            compact.index(auth_gate) < compact.index(auth_stop_call) <
            compact.index(skip_auth_branch),
            f"{band} authenticator cleanup must be gated by confirmed radio shutdown")
    require(
        f'{prefix}_auth_stop_status=-ECANCELED;logmessage(LOGNAME,"{band}bootrollbackkeeps802.1Xactive'
        in compact,
        f"{band} skipped authenticator teardown must be explicitly logged",
    )

next_gate = compact.index(
    "if(!wireless_auth_start_next_band_allowed(*fatal_rollback_status))"
)
rt_start = compact.index("rt_auth_start_status=start_8021x_rt();")
require(next_gate < rt_start and
        "returnstart_status;" in compact[next_gate:rt_start],
        "2.4GHz authenticator must remain gated by 5GHz rollback completion")

fatal_gate = compact.index("if(*fatal_rollback_status!=0)")
lan_probe = compact.index("lan_interface_readiness_status()")
require(fatal_gate < lan_probe and
        "returnstart_status;" in compact[fatal_gate:lan_probe],
        "remaining boot services must not start after incomplete rollback")

retry = function_body(wireless,
                      "wireless_restart_stop_band_with_retry(int is_5g)")
retry_compact = "".join(retry.split())
first_stop = retry_compact.index(
    "errno=0;first_status=is_5g?stop_wifi_all_wl():stop_wifi_all_rt();"
)
first_errno = retry_compact.index("first_errno=errno;", first_stop)
retry_gate = retry_compact.index("if(first_status==0)", first_errno)
second_stop = retry_compact.index(
    "errno=0;retry_status=is_5g?stop_wifi_all_wl():stop_wifi_all_rt();",
    retry_gate
)
retry_errno = retry_compact.index("retry_errno=errno;", second_stop)
retry_result = retry_compact.index(
    "result_status=wireless_restart_stop_retry_status(first_status,retry_status);",
    retry_errno
)
retry_restore = retry_compact.index(
    "errno=wireless_restart_stop_retry_errno(first_status,first_errno,retry_status,retry_errno);",
    retry_result
)
retry_return = retry_compact.index("returnresult_status;", retry_restore)
require(first_stop < first_errno < retry_gate < second_stop < retry_errno <
        retry_result < retry_restore < retry_return,
        "whole-band retry must preserve errno for its selected stop failure")
restart_compact = "".join(restart_policy.split())
require("if(retry_status==0)return0;" in restart_compact and
        "returnfirst_status!=0?first_status:retry_status;" in restart_compact and
        "wireless_restart_stop_retry_errno" in restart_compact and
        "returnfirst_status!=0?first_errno:retry_errno;" in restart_compact,
        "retry must select status and errno from the same stop attempt")

init = function_body(router, "init_router(void)")
init_compact = "".join(init.split())
start_call = init_compact.index(
    "intservice_start_status=start_services_once(is_ap_mode,&wireless_auth_rollback_status,&wireless_auth_rollback_errno);"
)
aggregate = init_compact.index(
    "boot_services_status=rc_first_service_start_status(boot_services_status,service_start_status);",
    start_call
)
fatal = init_compact.index("if(wireless_auth_rollback_status!=0)", aggregate)
fatal_errno = init_compact.index("rc_service_lifecycle_restore_errno(wireless_auth_rollback_errno);", fatal)
fatal_return = init_compact.index("returnINIT_ROUTER_RESULT_FATAL;", fatal_errno)
later_service = init_compact.index("notify_leds_detect_link();", fatal_return)
require(start_call < aggregate < fatal < fatal_errno < fatal_return < later_service and
        "wireless_auth_rollback_errno" in init_compact[fatal:fatal_return],
        "PID 1 must abort before later services after failed wireless rollback")


# Firmware preparation does not bring WAN/AP interfaces down. Keep their
# authenticators running through fallible preparation; successful mtd_write
# requests reboot, which takes down the interfaces and their daemons together.
firmware = function_body(router, "flash_firmware(void)")
firmware_compact = "".join(firmware.split())
for auth_stop in (
    "stop_auth_eapol();",
    "stop_auth_kabinet();",
    "stop_8021x_all();",
):
    require(auth_stop not in firmware_compact,
            "firmware update must keep WAN/AP authenticators alive until reboot: " + auth_stop)
pppoe_stop = firmware_compact.index("pppoe_stop_status=set_passthrough_pppoe(0);")
pppoe_gate = firmware_compact.index("if(pppoe_stop_status!=0){", pppoe_stop)
flash_write = firmware_compact.index(
    'flash_status=eval("/tmp/mtd_write","-r","write",FW_IMG_NAME,FW_MTD_NAME);'
)
require(pppoe_stop < pppoe_gate < flash_write,
        "PPPoE relay stop failure must abort before the irreversible firmware write")
require("firmware_update_restore_background_services(&background_services)" in firmware_compact,
        "firmware-update failure must retain background-service rollback")

cases = (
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
)
for case in cases:
    require(f"{case}(void)" in policy_tests, "missing regression case: " + case)
    require(f"{case}()" in policy_tests, "regression case is not called by main: " + case)


# Each band uses one coherent transaction for the applied RSSI and auth settings.
for signature, band, is_5g in (
    ("start_8021x_wl(void)", "wl", 1),
    ("start_8021x_rt(void)", "rt", 0),
):
    startup = function_body(wireless, signature)
    compact_startup = "".join(startup.split())
    snapshot_call = f"read_status=wireless_auth_start_config_snapshot_read({is_5g},include_auth_mode,&auth_config);"
    require(snapshot_call in compact_startup,
            f"{band} startup must use a coherent configuration snapshot")
    require("include_auth_mode=main_ap_ready;" in compact_startup,
            f"{band} auth selector must be included only for an active main AP")
    require("wireless_nvram_get_int_status(" not in compact_startup and
            "wireless_nvram_get_text_status(" not in compact_startup,
            f"{band} startup must not perform independent NVRAM reads")
    require(f"{band}_KickStaRssiLow=auth_config.kick_sta_rssi_low;" in compact_startup and
            f"{band}_AssocReqRssiThres=auth_config.assoc_req_rssi_thres;" in compact_startup,
            f"{band} RSSI values must come from the coherent snapshot")
    require("if(main_ap_ready&&auth_config.requires_8021x){" in compact_startup,
            f"{band} authenticator must use the snapshot selector")
    recheck_at = compact_startup.index("wireless_radio_main_ap_recheck_status(")
    snapshot_at = compact_startup.index(snapshot_call)
    effects = [p for p in (compact_startup.find("eval("), compact_startup.find('doSystem("iwpriv')) if p >= 0]
    require(snapshot_at > recheck_at and (not effects or snapshot_at < min(effects)),
            f"{band} snapshot must follow AP recheck and precede side effects")

# Every fail-closed 802.1X readiness/read failure must preserve its primary
# errno after the diagnostic, before returning the same status to PID 1.
for signature, prefix, band in (
    ("start_8021x_wl(void)", "5GHz", "wl"),
    ("start_8021x_rt(void)", "2.4GHz", "rt"),
):
    startup = function_body(wireless, signature)
    for variable, diagnostic in (
        ("read_status", f"{prefix} 802.1X startup deferred: cannot resolve effective radio schedule"),
        ("interface_status", f"{prefix} 802.1X startup deferred: cannot inspect main AP interface"),
        ("read_status", f"{prefix} 802.1X startup deferred: cannot read coherent startup configuration"),
        ("interface_status", f"{prefix} 802.1X startup deferred: cannot confirm main AP interface"),
        ("interface_status", f"{prefix} 802.1X startup aborted: main AP went down during VIF discovery"),
        ("bridge_start_error", f"{prefix} 802.1X authenticator startup refused: br0 readiness is not confirmed"),
    ):
        diagnostic_at = startup.index(diagnostic)
        log_at = startup.rfind("logmessage(", 0, diagnostic_at)
        if variable == "interface_status":
            # RC status is negative errno; errno itself must remain positive.
            errno_expression = "-interface_status"
            normalized_at = startup.rfind("interface_status = -interface_status;", 0, log_at)
            require(normalized_at >= 0,
                    f"{band} interface failure must use the negative RC status convention")
        else:
            errno_expression = variable
        errno_assignment = "errno = " + errno_expression + ";"
        errno_before = startup.rfind(errno_assignment, 0, log_at)
        errno_after = startup.index(errno_assignment, diagnostic_at)
        return_at = startup.index("return " + variable + ";", errno_after)
        require(errno_before >= 0, f"{band} {variable} errno must be captured before diagnostics")
        require(log_at < diagnostic_at < errno_after < return_at,
                f"{band} {diagnostic} must restore positive errno before returning")
        if variable == "interface_status":
            require("errno = interface_status;" not in startup[normalized_at:return_at],
                    f"{band} {diagnostic} must not assign negative RC status to errno")

print("Wireless 802.1X boot rollback source and caller contract: PASS")
