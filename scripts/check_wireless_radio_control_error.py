#!/usr/bin/env python3
"""Guard the runtime wireless radio-control error propagation contract."""

from pathlib import Path


ROOT = Path("trunk/user/rc/src")


def function_body(source: str, signature: str) -> str:
    start = source.find(signature)
    if start < 0:
        raise AssertionError(f"missing function: {signature}")
    brace = source.find("{", start + len(signature))
    if brace < 0:
        raise AssertionError(f"missing body: {signature}")
    depth = 0
    for position in range(brace, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:position]
    raise AssertionError(f"unterminated body: {signature}")


def compact(value: str) -> str:
    return "".join(value.split())


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def main() -> None:
    source = (ROOT / "net_wifi.c").read_text()
    policy = (ROOT / "wireless_radio_policy.h").read_text()
    tests = (ROOT / "tests/wireless_radio_policy.c").read_text()

    common = compact(function_body(
        source, "wireless_mlme_radio_apply(wireless_mlme_radio_context_t *context,"
    ))
    transition = common.index("status=wireless_radio_state_transition(")
    failure = common.index("if(status!=0)", transition)
    preserve = common.index("returnwireless_radio_normalize_error(status);", failure)
    led = common.index("LED_CONTROL(", preserve)
    success = common.index("return0;", led)
    require(transition < failure < preserve < led < success,
            "MLME radio transition must preserve the exact error and publish the LED only after success")
    require("return1;" not in common,
            "MLME radio apply must use the RC status contract, not boolean success")

    wl_apply = compact(function_body(source, "mlme_radio_wl_apply(int is_on)"))
    require("if(!context.ifname)return-ENODEV;" in wl_apply,
            "missing 5GHz control interface must remain a failure, not become a no-op success")
    require("returnwireless_mlme_radio_apply(&context,LED_SW5G,is_on);" in wl_apply,
            "5GHz MLME apply must forward the normalized transition status")

    rt_apply = compact(function_body(source, "mlme_radio_rt_apply(int is_on)"))
    require("if(!wifname)return-ENODEV;" in rt_apply,
            "missing 2.4GHz control interface must remain a failure, not become a no-op success")
    inic_call = rt_apply.index("wireless_inic_radio_transition(")
    inic_failure = rt_apply.index("if(status!=0)", inic_call)
    inic_preserve = rt_apply.index(
        "returnwireless_radio_normalize_error(status);", inic_failure
    )
    inic_success = rt_apply.index("return0;", inic_preserve)
    require(inic_call < inic_failure < inic_preserve < inic_success,
            "iNIC apply must preserve switch, driver, TxPower and NVRAM errors")
    require("returnwireless_mlme_radio_apply(&context,LED_SW2G,is_on);" in rt_apply,
            "non-iNIC 2.4GHz apply must forward the normalized transition status")
    require("return1;" not in rt_apply,
            "2.4GHz MLME apply must use the RC status contract, not boolean success")

    for signature, apply_name, wan_call, guard in (
        (
            "control_radio_wl(int radio_on, int manual)",
            "mlme_radio_wl_apply(radio_on)",
            "check_apcli_wan(1,radio_on,0,0)",
            "#if defined(USE_IWPRIV_RADIO_5G)",
        ),
        (
            "control_radio_rt(int radio_on, int manual)",
            "mlme_radio_rt_apply(radio_on)",
            "check_apcli_wan(0,radio_on,0,0)",
            "#if defined(USE_IWPRIV_RADIO_2G)||defined(USE_RT3352_MII)",
        ),
    ):
        body = compact(function_body(source, signature))
        branch_start = body.index(compact(guard))
        branch_end = body.index("#else", branch_start)
        branch = body[branch_start:branch_end]
        apply_pos = branch.index(f"status={apply_name};")
        error_gate = branch.index("if(status!=0)returnstatus;", apply_pos)
        reconcile = branch.index(wan_call, error_gate)
        require(apply_pos < error_gate < reconcile,
                f"{signature}: stop on the exact apply error before AP-client WAN recovery")
        require("return-EIO;" not in branch,
                f"{signature}: must not collapse a backend error to generic EIO")

    # hw_nat registration is a required shell operation. Keep its raw
    # wait status diagnostic-only and propagate a normalized negative errno.
    wif = compact(function_body(source, "wif_control(const char *wifname, int is_up)"))
    hw_nat_call = 'hw_nat_wait_status=doSystem("iwpriv %s set hw_nat_register=%d",wifname,1);'
    hw_nat_call_at = wif.index(hw_nat_call)
    hw_nat_errno_clear_at = wif.rfind("errno=0;", 0, hw_nat_call_at)
    hw_nat_errno_capture_at = wif.index("hw_nat_errno=errno;", hw_nat_call_at)
    hw_nat_normalize = (
        "hw_nat_status=wireless_radio_command_error_status("
        "hw_nat_wait_status,hw_nat_errno);"
    )
    hw_nat_normalize_at = wif.index(hw_nat_normalize, hw_nat_errno_capture_at)
    hw_nat_failure_gate = wif.index("if(hw_nat_status!=0)", hw_nat_normalize_at)
    hw_nat_rollback = (
        "wireless_radio_registration_failure_rollback(wifname,hw_nat_status,"
    )
    hw_nat_rollback_at = wif.index(hw_nat_rollback, hw_nat_failure_gate)
    require(
        hw_nat_errno_clear_at < hw_nat_call_at < hw_nat_errno_capture_at <
        hw_nat_normalize_at < hw_nat_failure_gate < hw_nat_rollback_at,
        "hw_nat registration must clear/capture errno and pass normalized status into rollback",
    )
    require(
        '"%s: hardware NAT registration failed for %s (status=%d, wait_status=%d, errno=%d)"' in wif
        and "rc_service_lifecycle_restore_errno(-hw_nat_status);" in wif,
        "hw_nat registration failure must preserve useful diagnostics and errno after logging",
    )
    require("int hw_nat_status = doSystem(" not in wif,
            "hw_nat registration must not expose raw system() status")

    # The watchdog-notification settling wait is consumed by the manual
    # radio/guest state-change APIs. Preserve the wait's exact errno in both
    # the negative RC return value and errno after logging.
    wait_update = compact(function_body(
        source, "wait_wifi_watchdog_update(const char *radio_name)"
    ))
    wait_error = "status=errno>0?errno:EIO;"
    wait_log = wait_update.index(
        'logmessage(LOGNAME,"watchdogWi-Finotificationsettlingwaitfailed'
    )
    wait_restore = wait_update.index(
        "rc_service_lifecycle_restore_errno(status);", wait_log
    )
    wait_return = wait_update.index("return-status;", wait_restore)
    require(
        wait_update.index(wait_error) < wait_log < wait_restore < wait_return,
        "watchdog notification settling wait must preserve its exact errno after logging",
    )
    require("return-1;" not in wait_update,
            "watchdog notification settling wait must not collapse errno to generic -1")

    require("wireless_radio_normalize_error" in policy,
            "missing positive-errno to negative-RC status normalizer")
    for regression in (
        "test_wireless_radio_error_status_is_negative_and_lossless",
        "test_radio_state_transition_preserves_primary_and_rollback_errors",
        "test_radio_state_transition_read_failure_prevents_power_change",
        "test_inic_radio_unisolation_failure_rolls_back_and_preserves_cause",
        "test_inic_radio_txpower_failure_rolls_back_without_unisolation",
    ):
        require(regression in tests, f"missing C regression: {regression}")

    require("voidmlme_radio_wl(intis_on)" in compact(source) and
            "voidmlme_radio_rt(intis_on)" in compact(source),
            "legacy public void MLME radio entry points must remain ABI-compatible")
    print("Wireless radio-control exact error propagation contract: PASS")


if __name__ == "__main__":
    main()
