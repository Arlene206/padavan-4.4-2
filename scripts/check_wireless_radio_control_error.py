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
    restart_policy = (ROOT / "wireless_restart_policy.h").read_text()
    tests = (ROOT / "tests/wireless_radio_policy.c").read_text()
    restart_tests = (ROOT / "tests/wireless_restart_policy.c").read_text()
    compact_restart_tests = compact(restart_tests)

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
    require(
        "wifname=find_wlan_if_for_radio_control(0);" in rt_apply and
        "find_wlan_if_up(" not in rt_apply,
        "2.4GHz radio control must fall back to a registered DOWN VIF after scheduled-off startup",
    )
    require("if(!wifname)return-ENODEV;" in rt_apply,
            "missing 2.4GHz control interface must remain a failure, not become a no-op success")
    inic_call = rt_apply.index("wireless_inic_radio_transition_report_cleanup(")
    inic_failure = rt_apply.index("if(status!=0)", inic_call)
    inic_preserve = rt_apply.index(
        "returnwireless_radio_normalize_error(status);", inic_failure
    )
    inic_success = rt_apply.index("return0;", inic_preserve)
    require(inic_call < inic_failure < inic_preserve < inic_success,
            "iNIC apply must preserve switch, driver, TxPower and NVRAM errors")
    require(
        "intcleanup_status=0;" in rt_apply and
        "fail-closedcleanup=%d" in rt_apply and
        "&cleanup_status" in rt_apply,
        "iNIC apply must log a secondary fail-closed rollback failure without replacing the primary error",
    )
    inic_policy = compact(function_body(
        policy, "wireless_inic_radio_transition_report_cleanup("
    ))
    require(
        "cleanup_status_out" in inic_policy and
        "wireless_radio_status_merge(" in inic_policy and
        "wireless_inic_radio_disable_hardware_report_cleanup(" in inic_policy,
        "iNIC transition must propagate failed isolation/power-off/publication compensation separately",
    )
    require("returnwireless_mlme_radio_apply(&context,LED_SW2G,is_on);" in rt_apply,
            "non-iNIC 2.4GHz apply must forward the normalized transition status")
    require("return1;" not in rt_apply,
            "2.4GHz MLME apply must use the RC status contract, not boolean success")

    inic_start = compact(function_body(
        source, "start_inic_mii(int inic_enabled, int radio_on,"
    ))
    bridge_record = (
        "operation_status=wireless_bridge_membership_record("
        "&all_started,ifname_inic,requires_8021x);"
    )
    bridge_failure_gate = "if(operation_status!=0)gotofail_start;"
    bridge_record_pos = inic_start.index(bridge_record)
    bridge_failure_pos = inic_start.index(bridge_failure_gate, bridge_record_pos)
    inic_test = compact(function_body(
        tests, "test_inic_start_failure_preserves_primary_errno(void)"
    ))
    require(
        inic_start.count("wireless_inic_radio_transition_report_cleanup(") == 2 and
        "wireless_radio_rollback_error_status(radio_transition_cleanup_status)" in inic_start and
        "radio-transition=%d" in inic_start and
        bridge_record_pos < bridge_failure_pos and
        "operation_status=-EIO;" not in inic_start[bridge_record_pos:bridge_failure_pos] and
        "wireless_radio_bridge_membership_operation_status(1,-1,EACCES)" in inic_test and
        "wireless_inic_start_failure_result(bridge_attach_status,EACCES)!=-EACCES" in inic_test,
        "iNIC startup must retain a concrete bridge-attach errno through rollback",
    )
    inic_health = compact(function_body(source, "check_inic_mii_rebooted(void)"))
    require(
        "wireless_inic_radio_transition_report_cleanup(" in inic_health and
        "fail-closedcleanup=%d" in inic_health and
        "&radio_cleanup_status" in inic_health,
        "periodic iNIC radio recovery must report secondary fail-closed cleanup failures",
    )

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
    hw_nat_call = 'hw_nat_wait_status=doSystem("iwpriv%ssethw_nat_register=%d",wifname,1);'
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
        '"%s:hardwareNATregistrationfailedfor%s(status=%d,wait_status=%d,errno=%d)"' in wif
        and "rc_service_lifecycle_restore_errno(-hw_nat_status);" in wif,
        "hw_nat registration failure must preserve useful diagnostics and errno after logging",
    )
    require("int hw_nat_status = doSystem(" not in wif,
            "hw_nat registration must not expose raw system() status")

    source_compact = compact(source)
    require(
        "staticintwireless_apcli_reconnect_command_status(intprevious_status," in source_compact and
        "intreconnect_apcli(constchar*ifname_apcli,intforce)" in source_compact,
        "AP-client command wrapper and reconnect entry point must retain explicit C return types",
    )
    apcli_command = compact(function_body(
        source,
        "wireless_apcli_reconnect_command_status(int previous_status,",
    ))
    require(
        "errno=0;" in apcli_command and
        "command_status=doSystem(" in apcli_command and
        "command_errno=errno;" in apcli_command and
        "wireless_radio_command_status_merge(previous_status,command_status,command_errno)" in apcli_command,
        "AP-client iwpriv commands must snapshot system() errno before normalizing the first failure",
    )
    apcli_reconnect = compact(function_body(
        source, "reconnect_apcli(const char *ifname_apcli, int force)"
    ))
    require(
        apcli_reconnect.count("wireless_apcli_reconnect_command_status(") == 6 and
        "doSystem(" not in apcli_reconnect,
        "all AP-client reconnect command variants must use the errno-preserving command wrapper",
    )
    wait_status = "status=wireless_radio_wait_status_merge(status,wait_status,wait_errno);"
    require(
        wait_status in apcli_reconnect and
        apcli_reconnect.index(wait_status) <
        apcli_reconnect.index("wireless_apcli_reconnect_command_status(status,ifname_apcli,\"ApCliEnable\",1);"),
        "AP-client settling wait must preserve its errno while still attempting re-enable",
    )
    require(
        "rc_service_lifecycle_restore_errno(-interface_status);" in apcli_reconnect and
        "rc_service_lifecycle_restore_errno(mode_status);" in apcli_reconnect and
        "rc_service_lifecycle_restore_errno(-status);" in apcli_reconnect,
        "AP-client reconnect must restore errno after interface, mode and command diagnostics",
    )
    command_policy = compact(function_body(
        policy, "wireless_radio_command_status_merge("
    ))
    wait_policy = compact(function_body(
        policy, "wireless_radio_wait_status_merge("
    ))
    require(
        "returnwireless_radio_command_error_status(operation_status,operation_errno);" in command_policy and
        "return-(wait_errno>0?wait_errno:EIO);" in wait_policy,
        "AP-client command and wait status helpers must retain their first concrete negative errno",
    )
    require(
        "test_apcli_command_and_wait_errors_preserve_first_errno" in tests and
        "test_apcli_command_and_wait_errors_preserve_first_errno()" in tests,
        "AP-client command and wait errno propagation requires executable policy regression",
    )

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
        "test_inic_radio_initial_isolation_rollback_failure_is_reported_separately",
        "test_inic_radio_power_enable_rollback_failure_is_reported_separately",
        "test_inic_radio_txpower_rollback_failures_are_reported_separately",
        "test_inic_radio_unisolation_rollback_failures_are_reported_separately",
        "test_inic_radio_disable_cleanup_failure_is_reported_separately",
        "test_inic_radio_publish_rollback_failures_are_reported_separately",
        "test_inic_radio_disable_publish_retry_failure_is_reported_separately",
        "test_inic_radio_txpower_failure_rolls_back_without_unisolation",
    ):
        require(regression in tests, f"missing C regression: {regression}")

    require("voidmlme_radio_wl(intis_on)" in compact(source) and
            "voidmlme_radio_rt(intis_on)" in compact(source),
            "legacy public void MLME radio entry points must remain ABI-compatible")


    # Main AP VIF bring-up is a multi-step transaction: an M2U failure after
    # the interface is already up/attached must quiesce it. Failed compensation
    # is passed to init_bridge() so br0 remains down.
    for signature, main_ifname, band in (
        (
            "start_wifi_ap_wl_internal(int radio_on, int mode_x,",
            "IFNAME_5G_MAIN",
            1,
        ),
        (
            "start_wifi_ap_rt_internal(int radio_on, int mode_x,",
            "IFNAME_2G_MAIN",
            0,
        ),
    ):
        body = compact(function_body(source, signature))
        m2u = f"m2u_status=wif_control_m2u({band},{main_ifname});"
        publish = (
            "all_started=wireless_radio_startup_status("
            "all_started,wireless_radio_status_success(m2u_status));"
        )
        fail_gate = "if(m2u_status!=0){"
        rollback = (
            f"wireless_interface_start_failure_rollback("
            f"{main_ifname},m2u_status,cleanup_failure_status_out);"
        )
        clear_at = body.rfind("errno=0;", 0, body.index(m2u))
        m2u_at = body.index(m2u)
        capture_at = body.index("operation_errno=errno;", m2u_at)
        normalize_at = body.index(
            "m2u_status=wireless_radio_shutdown_operation_status(m2u_status,operation_errno);",
            capture_at,
        )
        publish_at = body.index(publish, normalize_at)
        fail_at = body.index(fail_gate, publish_at)
        rollback_at = body.index(rollback, fail_at)
        restore_at = body.index(
            "rc_service_lifecycle_restore_errno(wireless_radio_startup_failure_errno(0,m2u_status));",
            rollback_at,
        )
        result_at = body.index(
            "returnwireless_radio_startup_result_with_status(all_started,m2u_status);",
            restore_at,
        )
        require(
            clear_at < m2u_at < capture_at < normalize_at < publish_at <
            fail_at < rollback_at < restore_at < result_at,
            f"{signature}: main-AP M2U error must survive rollback and startup result",
        )

        guest_ifname = "IFNAME_5G_GUEST" if band else "IFNAME_2G_GUEST"
        guest_body = body[body.index("if(guest_allowed)"):]
        guest_at = guest_body.index(
            f"m2u_status=wif_control_m2u({band},{guest_ifname});"
        )
        guest_capture = guest_body.index("operation_errno=errno;", guest_at)
        guest_normalize = guest_body.index(
            "m2u_status=wireless_radio_shutdown_operation_status(m2u_status,operation_errno);",
            guest_capture,
        )
        guest_fail = guest_body.index("if(m2u_status!=0){", guest_normalize)
        guest_rollback = guest_body.index(
            f"wireless_interface_start_failure_rollback({guest_ifname},m2u_status,cleanup_failure_status_out);",
            guest_fail,
        )
        guest_restore = guest_body.index(
            "rc_service_lifecycle_restore_errno(wireless_radio_startup_failure_errno(0,m2u_status));",
            guest_rollback,
        )
        guest_result = guest_body.index(
            "returnwireless_radio_startup_result_with_status(all_started,m2u_status);",
            guest_restore,
        )
        require(
            guest_at < guest_capture < guest_normalize < guest_fail <
            guest_rollback < guest_restore < guest_result,
            f"{signature}: guest-AP M2U error must survive rollback and startup result",
        )
        require(
            "test_m2u_operation_errno_is_preserved_by_startup_result" in tests and
            "test_m2u_operation_errno_is_preserved_by_startup_result() ||" in tests,
            "missing M2U errno normalization regression test",
        )

        isolation_assignment = "isolation_status=restart_guest_lan_isolation();"
        isolation_publish = (
            "all_started=wireless_radio_startup_status("
            "all_started,wireless_radio_status_success(isolation_status));"
        )
        isolation_count = body.count(isolation_assignment)
        require(isolation_count == (1 if band else 2),
                f"{signature}: every guest isolation update must be checked")
        isolation_offset = 0
        for _ in range(isolation_count):
            isolation_at = body.index(isolation_assignment, isolation_offset)
            publish_at = body.index(isolation_publish, isolation_at)
            failure_at = body.index("if(isolation_status!=0){", publish_at)
            restore_at = body.index(
                "rc_service_lifecycle_restore_errno(wireless_radio_startup_failure_errno(0,isolation_status));",
                failure_at,
            )
            result_at = body.index(
                "returnwireless_radio_startup_result_with_status(all_started,isolation_status);",
                restore_at,
            )
            fallback_at = body.index(
                "if(!all_started)returnwireless_radio_startup_result(all_started);",
                result_at,
            )
            require(isolation_at < publish_at < failure_at < restore_at < result_at < fallback_at,
                    f"{signature}: preserve guest isolation errno before aggregate fallback")
            isolation_offset = fallback_at + 1
        require(
            "test_guest_isolation_failure_preserves_errno" in tests and
            "test_guest_isolation_failure_preserves_errno() ||" in tests,
            "missing guest isolation errno test",
        )

        main_up_call = f"operation_status=wif_control({main_ifname},1);"
        errno_capture = "operation_errno=errno;"
        normalize = (
            "operation_status=wireless_radio_shutdown_operation_status("
            "operation_status,operation_errno);"
        )
        failure_gate = "if(operation_status!=0){"
        up_rollback = (
            f"wireless_interface_start_failure_rollback("
            f"{main_ifname},operation_status,cleanup_failure_status_out);"
        )
        main_up = body.index(main_up_call)
        errno_clear = body.rindex("errno=0;", 0, main_up)
        capture_at = body.index(errno_capture, main_up)
        normalize_at = body.index(normalize, capture_at)
        failure_at = body.index(failure_gate, normalize_at)
        rollback_at = body.index(up_rollback, failure_at)
        errno_restore_at = body.index("errno=-operation_status;", rollback_at)
        return_at = body.index("returnoperation_status;", errno_restore_at)
        require(
            errno_clear < main_up < capture_at < normalize_at
            < failure_at < rollback_at < errno_restore_at < return_at < m2u_at,
            f"{signature}: uncertain main-AP bring-up must preserve errno and quiesce before M2U",
        )

        mlme_publish = body.index(
            "all_started=wireless_radio_startup_status("
            "all_started,wireless_radio_status_success(mlme_status));"
        )
        mlme_failure = body.index("if(mlme_status!=0)", mlme_publish)
        mlme_failure_return = body.index(
            "returnwireless_radio_startup_result", mlme_failure
        )
        require(
            mlme_publish < mlme_failure < mlme_failure_return < main_up,
            f"{signature}: do not start AP VIF when MLME publication fails",
        )

    rollback_helper = compact(function_body(
        source, "wireless_interface_start_failure_rollback(const char *ifname, int startup_status,"
    ))
    require(
        "wireless_radio_registration_failure_rollback("
        "ifname,startup_status,wireless_bridge_attach_rollback_down,NULL,&rollback_status);"
        in rollback_helper,
        "main AP rollback must call the tested interface-down compensation policy",
    )
    require(
        "test_main_ap_m2u_failure_rolls_back_interface" in tests and
        "test_main_ap_m2u_failure_rolls_back_interface()" in compact(tests),
        "missing main AP M2U rollback regression",
    )

    # AP-client bridge membership failures must retain their errno through
    # the rollback transaction instead of collapsing to generic -EIO.
    membership_body = compact(function_body(
        source, "wireless_bridge_membership_record(int *all_started, const char *ifname, int is_add)"
    ))
    raw_bridge_call = "operation_status=br_add_del_if(IFNAME_BR,ifname,is_add);"
    errno_capture = "operation_errno=errno;"
    status_normalize = (
        "status=wireless_radio_bridge_membership_operation_status("
        "is_add,operation_status,operation_errno);"
    )
    require(
        "errno=0;" in membership_body and
        membership_body.index("errno=0;") < membership_body.index(raw_bridge_call) <
        membership_body.index(errno_capture) < membership_body.index(status_normalize) and
        "errno=-status;" in membership_body,
        "bridge membership helper must clear/capture errno and return a normalized negative RC status",
    )
    require(
        "wireless_radio_bridge_membership_operation_status" in policy and
        "test_bridge_membership_operation_status_preserves_errno" in tests and
        "test_bridge_membership_operation_status_preserves_errno()" in compact(tests),
        "missing bridge membership errno-preservation policy regression",
    )
    require(
        "wireless_radio_shutdown_operation_status" in policy and
        "wireless_radio_shutdown_error_status" in policy and
        "wireless_radio_shutdown_result_with_status" in policy and
        "test_shutdown_first_error_is_lossless" in tests and
        "test_shutdown_first_error_is_lossless()" in compact(tests),
        "missing first-error wireless shutdown errno regression",
    )
    for signature, bridge_managed in (
        (
            "start_wifi_apcli_wl_internal(int radio_on, int mode_snapshot_valid,",
            "1",
        ),
        (
            "start_wifi_apcli_rt_internal(int radio_on, int mode_snapshot_valid,",
            "bridge_managed",
        ),
    ):
        apcli = compact(function_body(source, signature))
        bridge_record = (
            "bridge_attach_status=wireless_bridge_membership_record("
            "&all_started,ifname_apcli,bridge_attach_to_lan);"
        )
        bridge_failure = (
            "if(bridge_attach_status!=0)returnwireless_apcli_start_fail("
            f"ifname_apcli,{bridge_managed},bridge_attach_status,cleanup_failure_status_out);"
        )
        record_at = apcli.index(bridge_record)
        failure_at = apcli.index(bridge_failure, record_at)
        require(record_at < failure_at,
                f"{signature}: AP-client bridge membership error must reach rollback unchanged")

    # WDS-only / APCLI-only radio modes also disable the AP VIF group.
    # Those two AP startup paths must not collapse teardown errno to -EIO.
    for signature in (
        "start_wifi_ap_wl_internal(int radio_on, int mode_x,",
        "start_wifi_ap_rt_internal(int radio_on, int mode_x,",
    ):
        ap_start = compact(function_body(source, signature))
        require(
            "cleanup_status=0" in ap_start and
            "if(cleanup_status!=0)rc_service_lifecycle_restore_errno("
            "wireless_radio_startup_failure_errno(0,cleanup_status));" in ap_start and
            "returnwireless_radio_startup_result_with_status(all_started,cleanup_status);" in ap_start,
            f"{signature}: AP VIF teardown must preserve its exact errno",
        )

    # When an unused APCLI must be disabled, preserve the first concrete
    # interface/bridge cleanup error instead of collapsing it to generic -EIO.
    for signature in (
        "start_wifi_apcli_wl_internal(int radio_on, int mode_snapshot_valid,",
        "start_wifi_apcli_rt_internal(int radio_on, int mode_snapshot_valid,",
    ):
        apcli_start = compact(function_body(source, signature))
        cleanup_error_errno = (
            "if(cleanup_status!=0)rc_service_lifecycle_restore_errno("
            "wireless_radio_startup_failure_errno(0,cleanup_status));"
        )
        result = (
            "returnwireless_radio_startup_result_with_status("
            "all_started,cleanup_status);"
        )
        require(
            "intcleanup_status=0,autoconnect_status;" in apcli_start and
            cleanup_error_errno in apcli_start and
            result in apcli_start and
            apcli_start.index(cleanup_error_errno) < apcli_start.index(result),
            f"{signature}: APCLI disable cleanup must preserve its exact errno",
        )
    require(
        "wireless_radio_startup_result_with_status(0,-ENODEV)!=-ENODEV" in compact(tests) and
        "wireless_radio_startup_failure_errno(0,-ENODEV)!=ENODEV" in compact(tests),
        "missing APCLI cleanup first-errno regression",
    )

    # AP-client interface cleanup must normalize the ifconfig -1/errno
    # convention before deciding whether ENODEV is an already-down VIF.
    apcli_down = compact(function_body(
        source, "wireless_apcli_cleanup_interface_down(void *opaque)"
    ))
    down_order = (
        "errno=0;",
        "operation_status=wif_control(context->ifname,0);",
        "operation_errno=errno;",
        "returnwireless_apcli_cleanup_interface_operation_status(operation_status,operation_errno);",
    )
    require(
        all(marker in apcli_down for marker in down_order) and
        [apcli_down.index(marker) for marker in down_order] ==
        sorted(apcli_down.index(marker) for marker in down_order),
        "AP-client interface rollback must normalize ifconfig errno before treating a missing VIF as already down",
    )
    require(
        "wireless_apcli_cleanup_interface_operation_status(-1,EACCES)!=-EACCES" in compact(tests) and
        "wireless_apcli_cleanup_interface_operation_status(-1,ENODEV)!=0" in compact(tests) and
        "wireless_apcli_cleanup_interface_operation_status(-1,0)!=-EIO" in compact(tests),
        "missing AP-client interface-down raw errno regression",
    )

    # AP-client rollback uses the same -1/errno bridge contract as normal
    # membership changes. An absent optional bridge port is already detached;
    # other errno values must remain visible to the caller.
    apcli_cleanup = compact(function_body(
        source, "wireless_apcli_cleanup_bridge_detach(void *opaque)"
    ))
    cleanup_clear_errno = "errno=0;"
    cleanup_raw_bridge = "operation_status=br_add_del_if(IFNAME_BR,context->ifname,0);"
    cleanup_capture_errno = "operation_errno=errno;"
    cleanup_normalize = (
        "status=wireless_radio_bridge_membership_operation_status("
        "0,operation_status,operation_errno);"
    )
    cleanup_policy = "returnwireless_apcli_cleanup_bridge_status(1,status);"
    cleanup_order = (
        cleanup_clear_errno,
        cleanup_raw_bridge,
        cleanup_capture_errno,
        cleanup_normalize,
        cleanup_policy,
    )
    require(
        all(marker in apcli_cleanup for marker in cleanup_order) and
        [apcli_cleanup.index(marker) for marker in cleanup_order] ==
        sorted(apcli_cleanup.index(marker) for marker in cleanup_order),
        "AP-client bridge cleanup must normalize br_add_del_if errno before the optional-port policy",
    )
    require(
        "wireless_apcli_cleanup_bridge_status(1," in compact(tests) and
        "0,-1,ENODEV" in compact(tests) and
        "0,-1,EACCES" in compact(tests) and
        "0,-1,0" in compact(tests),
        "missing AP-client optional bridge detach errno regression",
    )

    # AP bridge-add callers must retain concrete normalized operation status,
    # rather than converting it to aggregate -EIO or discarding the return.
    ap_bridge_contracts = (
        ("start_wifi_ap_wl_internal(int radio_on, int mode_x,", "IFNAME_5G_MAIN", True),
        ("start_wifi_ap_wl_internal(int radio_on, int mode_x,", "IFNAME_5G_GUEST", False),
        ("start_wifi_ap_rt_internal(int radio_on, int mode_x,", "IFNAME_INIC_GUEST_VLAN", False),
        ("start_wifi_ap_rt_internal(int radio_on, int mode_x,", "IFNAME_2G_MAIN", True),
        ("start_wifi_ap_rt_internal(int radio_on, int mode_x,", "IFNAME_2G_GUEST", False),
    )
    for signature, ifname, needs_rollback in ap_bridge_contracts:
        ap_start = compact(function_body(source, signature))
        bridge_call = (
            f"bridge_status=wireless_bridge_membership_record("
            f"&all_started,{ifname},1);"
        )
        gate = "if(bridge_status!=0){"
        restore_errno = "errno=wireless_radio_startup_failure_errno(0,bridge_status);"
        result_return = (
            "returnwireless_radio_startup_result_with_status(all_started,bridge_status);"
        )
        call_at = ap_start.index(bridge_call)
        gate_at = ap_start.index(gate, call_at)
        errno_at = ap_start.index(restore_errno, gate_at)
        result_at = ap_start.index(result_return, errno_at)
        if needs_rollback:
            rollback = (
                f"wireless_interface_start_failure_rollback("
                f"{ifname},bridge_status,cleanup_failure_status_out);"
            )
            rollback_at = ap_start.index(rollback, gate_at)
            require(
                call_at < gate_at < rollback_at < errno_at < result_at,
                f"{signature}: {ifname} bridge error must survive interface rollback",
            )
        else:
            require(
                call_at < gate_at < errno_at < result_at,
                f"{signature}: {ifname} bridge error must reach caller",
            )

    require(
        "wireless_radio_startup_result_with_status" in policy and
        "test_ap_bridge_startup_result_preserves_errno" in tests and
        "test_ap_bridge_startup_result_preserves_errno()" in compact(tests),
        "missing AP bridge startup first-errno regression",
    )

    # Shutdown uses the same -1/errno bridge normalization as APCLI rollback.
    # A VIF can disappear after its down probe but before SIOCBRDELIF; that
    # ENODEV is already detached, while other failures must remain fatal.
    stop_interface = compact(function_body(
        source, "wireless_stop_interface_status(const char *ifname, const char *bridge_ifname)"
    ))
    down_call = stop_interface.index("errno=0;ret=wif_control(ifname,0);")
    down_errno = stop_interface.index("operation_errno=errno;", down_call)
    down_check = stop_interface.index(
        "if(!wireless_radio_interface_stop_succeeded(ret)){", down_errno
    )
    down_status = stop_interface.index(
        "status=wireless_radio_shutdown_operation_status(ret,operation_errno);",
        down_check,
    )
    down_error = stop_interface.index("errno=-status;", down_status)
    down_return = stop_interface.index("returnstatus;", down_error)
    absent_vif = stop_interface.index(
        "if(ret==ENODEV){errno=0;return0;}", down_return
    )
    bridge_call = stop_interface.index(
        "errno=0;operation_status=br_add_del_if(IFNAME_BR,bridge_ifname,0);",
        absent_vif,
    )
    bridge_errno = stop_interface.index("operation_errno=errno;", bridge_call)
    bridge_status = stop_interface.index(
        "status=wireless_radio_bridge_membership_operation_status(0,operation_status,operation_errno);",
        bridge_errno,
    )
    bridge_error = stop_interface.index("if(status!=0){errno=-status;", bridge_status)
    bridge_return = stop_interface.index("returnstatus;", bridge_error)
    require(
        down_call < down_errno < down_check < down_status < down_error < down_return <
        absent_vif < bridge_call < bridge_errno < bridge_status < bridge_error < bridge_return,
        "wireless shutdown must return the exact down/detach errno and tolerate a raced-away optional VIF",
    )
    stop_wrapper = compact(function_body(
        source, "wireless_stop_interface(const char *ifname, const char *bridge_ifname)"
    ))
    require(
        "returnwireless_stop_interface_status(ifname,bridge_ifname)==0;" in stop_wrapper,
        "legacy wireless stop consumers must retain their boolean success contract",
    )

    # The band shutdown helpers now preserve a concrete negative errno. Every
    # restart caller must keep that first failure across rollback logging and
    # return it unchanged instead of replacing it with generic -EIO.
    for signature, stop_functions in (
        (
            "restart_wifi_wl(int radio_on, int need_reload_conf)",
            ("stop_wifi_all_wl", "stop_wifi_all_rt"),
        ),
        (
            "restart_wifi_rt(int radio_on, int need_reload_conf)",
            ("stop_wifi_all_rt", "stop_wifi_all_wl"),
        ),
    ):
        restart = compact(function_body(source, signature))
        cursor = 0
        for stop_function in stop_functions:
            call = f"stop_status={stop_function}();" 
            call = call.strip()
            call_at = restart.find(call, cursor)
            gate_at = restart.find("if(stop_status<0){", call_at + len(call))
            recovery_at = restart.find("wireless_restart_recover_after_stop_failure(", gate_at)
            return_at = restart.find("errno=-stop_status;returnstop_status;", recovery_at)
            require(
                call_at >= 0 and gate_at > call_at and recovery_at > gate_at and return_at > recovery_at,
                f"{signature}: preserve {stop_function} errno after rollback",
            )
            cursor = return_at + len("errno=-stop_status;returnstop_status;")

    for signature in ("stop_wifi_all_wl(void)", "stop_wifi_all_rt(void)"):
        shutdown = compact(function_body(source, signature))
        require(
            "intfirst_error=0;" in shutdown and
            "wireless_radio_shutdown_result_with_status(all_stopped,first_error)" in shutdown,
            f"{signature}: return the first concrete VIF shutdown errno instead of generic -EIO",
        )
    stop_record = compact(function_body(
        source, "wireless_radio_shutdown_record_status(int *all_stopped, int *first_error,"
    ))
    require(
        "wireless_radio_shutdown_operation_status(operation_status,operation_errno)" in stop_record and
        "wireless_radio_shutdown_error_status(*first_error,operation_status,operation_errno)" in stop_record,
        "radio shutdown must preserve normalized first error while continuing cleanup",
    )
    require(
        "wireless_radio_bridge_membership_operation_status(0,-1,ENODEV)" in compact(tests) and
        "wireless_radio_bridge_membership_operation_status(0,-1,EACCES)" in compact(tests),
        "missing wireless shutdown bridge-detach ENODEV/errno regression",
    )
    bridge_operation = compact(function_body(
        policy, "wireless_radio_bridge_membership_operation_status("
    ))
    bridge_operation_order = (
        "intstatus=wireless_radio_normalize_error(operation_status);",
        "if(operation_status==-1)status=operation_errno>0?-operation_errno:-EIO;",
        "returnwireless_radio_bridge_membership_status(is_add,status);",
    )
    require(
        all(marker in bridge_operation for marker in bridge_operation_order) and
        [bridge_operation.index(marker) for marker in bridge_operation_order] ==
        sorted(bridge_operation.index(marker) for marker in bridge_operation_order),
        "bridge detach must apply optional-port ENODEV policy after -1/errno normalization",
    )

    # The AP mode selectors are checked before entering the internal startup
    # helpers. The RT3352 iNIC-enable and auth-mode selectors now share one
    # transaction and one operation_status failure boundary.
    for signature, failures in (
        (
            "start_wifi_ap_wl_internal(int radio_on, int mode_x,",
            (
                ("guest_status", "5GHz AP startup aborted: cannot verify guest schedule"),
            ),
        ),
        (
            "start_wifi_ap_rt_internal(int radio_on, int mode_x,",
            (
                ("operation_status", "iNIC startup aborted: cannot read coherent startup configuration"),
                ("operation_status", "iNIC startup aborted: cannot verify guest AP schedule"),
                ("guest_status", "2.4GHz AP startup aborted: cannot verify guest schedule"),
            ),
        ),
    ):
        startup = compact(function_body(source, signature))
        for status, diagnostic in failures:
            diagnostic_at = startup.index("".join(diagnostic.split()))
            log_at = startup.rfind("logmessage(", 0, diagnostic_at)
            log_end = startup.index(");", diagnostic_at)
            restore = f"rc_service_lifecycle_restore_errno({status});"
            restore_at = startup.index(restore, log_end)
            return_at = startup.index(f"return-{status};", restore_at)
            require(
                log_at >= 0 and log_at < diagnostic_at < log_end < restore_at < return_at,
                f"{signature}: {status} must restore its errno after the startup diagnostic",
            )

    # Selector reads and snapshots now fail in dedicated preflight helpers,
    # before any AP internal startup is entered. Keep errno restoration checks
    # at those actual failure boundaries.
    for signature, diagnostic in (
        (
            "wireless_ap_startup_mode_read_status(",
            "%s startup aborted: cannot read mode_x",
        ),
        (
            "wireless_ap_startup_mode_snapshot_status(",
            "%s startup aborted: invalid mode_x snapshot",
        ),
        (
            "wireless_ap_startup_ap_mode_read_status(",
            "2.4GHz iNIC startup aborted: cannot verify AP/router mode",
        ),
    ):
        preflight = compact(function_body(source, signature))
        diagnostic_at = preflight.index("".join(diagnostic.split()))
        log_at = preflight.rfind("logmessage(", 0, diagnostic_at)
        log_end = preflight.index(");", diagnostic_at)
        restore_at = preflight.index("rc_service_lifecycle_restore_errno(status);", log_end)
        return_at = preflight.index("returnstatus;", restore_at)
        require(
            log_at >= 0 and log_at < diagnostic_at < log_end < restore_at < return_at,
            f"{signature}: must restore selector failure errno after the diagnostic",
        )

    # AP-client startup cleanup logs after the original preflight/driver
    # failure. Derive errno from the normalized primary result, not ambient
    # errno sampled after a caller's diagnostic has already run.
    apcli_failure = compact(function_body(
        source,
        "wireless_apcli_start_fail(const char *ifname, int bridge_managed,",
    ))
    apcli_errno_capture = (
        "saved_errno=wireless_apcli_start_failure_errno("
        "primary_status,0,errno);"
    )
    apcli_cleanup = "cleanup_status=wireless_apcli_start_cleanup_run("
    apcli_errno_restore = (
        "errno=wireless_apcli_start_failure_errno("
        "primary_status,cleanup_status,saved_errno);"
    )
    apcli_return = "returncleanup_status;"
    capture_at = apcli_failure.index(apcli_errno_capture)
    cleanup_at = apcli_failure.index(apcli_cleanup, capture_at)
    restore_at = apcli_failure.index(apcli_errno_restore, cleanup_at)
    return_at = apcli_failure.index(apcli_return, restore_at)
    last_diagnostic = apcli_failure.rfind("logmessage(", cleanup_at, restore_at)
    require(
        capture_at < cleanup_at < last_diagnostic < restore_at < return_at,
        "AP-client startup rollback must restore the initiating errno after all cleanup diagnostics",
    )
    failure_errno = compact(function_body(
        policy, "wireless_apcli_start_failure_errno(int primary_status,"
    ))
    require(
        "if(primary_status>0)returnprimary_status;" in failure_errno and
        "if(primary_status<0&&primary_status!=-1)returnwireless_radio_error_errno(primary_status);" in failure_errno and
        "if(cleanup_status>0)returncleanup_status;" in failure_errno and
        "if(cleanup_status<0&&cleanup_status!=-1)returnwireless_radio_error_errno(cleanup_status);" in failure_errno and
        "fallback_errno>0?fallback_errno:EIO" in failure_errno,
        "AP-client failure errno must prefer the primary status and use cleanup/fallback only when appropriate",
    )
    compact_tests = compact(tests)
    for marker in (
        "wireless_apcli_start_failure_errno(-EACCES,-EBUSY,EINTR)!=EACCES",
        "wireless_apcli_start_failure_errno(0,-EBUSY,EINTR)!=EBUSY",
        "wireless_apcli_start_failure_errno(-1,-EBUSY,ENOENT)!=ENOENT",
        "wireless_apcli_start_failure_errno(-1,-EBUSY,0)!=EIO",
        "wireless_apcli_start_failure_errno(INT_MIN,-EBUSY,EINTR)!=EIO",
    ):
        require(marker in compact_tests,
                "missing AP-client primary/cleanup errno regression: " + marker)

    # WDS keeps the first snapshot/interface/bridge/cleanup cause in one
    # status chain, then restores errno only after the final cleanup result.
    for signature in (
        "start_wifi_wds_wl_internal(int radio_on, int mode_snapshot_valid,",
        "start_wifi_wds_rt_internal(int radio_on, int mode_snapshot_valid,",
    ):
        wds_start = compact(function_body(source, signature))
        snapshot_failure = wds_start.index("if(snapshot_status!=0){")
        snapshot_error = wds_start.index("first_status=-snapshot_status;", snapshot_failure)
        cleanup_label = wds_start.index("cleanup_wds:")
        interface_error = wds_start.index(
            "first_status=wireless_radio_shutdown_error_status(first_status,operation_status,0);",
            snapshot_error,
        )
        bridge_error = wds_start.index(
            "first_status=wireless_radio_shutdown_error_status(first_status,bridge_status,0);",
            interface_error,
        )
        cleanup_error = wds_start.index(
            "first_status=wireless_radio_shutdown_error_status(first_status,cleanup_status,0);",
            cleanup_label,
        )
        result_status = wds_start.index(
            "result=wireless_radio_shutdown_result_with_status(all_started,first_status);",
            cleanup_error,
        )
        restore = (
            "rc_service_lifecycle_restore_errno("
            "wireless_radio_startup_failure_errno(snapshot_status,result));"
        )
        restore_at = wds_start.index(restore, result_status)
        final_return = wds_start.index("returnresult;", restore_at)
        require(
            snapshot_failure < snapshot_error < interface_error < bridge_error < cleanup_label
            < cleanup_error < result_status < restore_at < final_return,
            f"{signature}: preserve first WDS status through VIF, bridge and final cleanup",
        )
        require(
            "wireless_radio_shutdown_result_with_status(all_started,first_status)" in wds_start,
            f"{signature}: final result must include the concrete first startup error",
        )
    wds_errno_policy = compact(function_body(
        policy,
        "wireless_radio_startup_failure_errno(int snapshot_status, int result_status)",
    ))
    require(
        "if(snapshot_status==INT_MIN)returnEIO;" in wds_errno_policy and
        "if(snapshot_status>0)returnsnapshot_status;" in wds_errno_policy and
        "if(result_status>0)returnresult_status;" in wds_errno_policy and
        "if(result_status<0&&result_status!=-1)returnwireless_radio_error_errno(result_status);" in wds_errno_policy,
        "WDS startup errno must preserve snapshot cause or normalize the returned status",
    )
    compact_tests = compact(tests)
    for marker in (
        "wireless_radio_startup_failure_errno(EACCES,-EIO)!=EACCES",
        "wireless_radio_startup_failure_errno(0,-EIO)!=EIO",
        "wireless_radio_startup_failure_errno(0,-EACCES)!=EACCES",
        "wireless_radio_startup_failure_errno(0,EBUSY)!=EBUSY",
        "wireless_radio_startup_failure_errno(0,0)!=EIO",
        "wireless_radio_startup_failure_errno(INT_MIN,-EACCES)!=EIO",
        "wireless_radio_startup_failure_errno(0,INT_MIN)!=EIO",
    ):
        require(marker in compact_tests,
                "missing WDS result/errno regression: " + marker)

    # 802.1X stop must retain the process/command scan errno after logging.
    stop_auth = compact(function_body(
        source, "wireless_stop_8021x_service(const char *process_name)",
    ))
    stop_errno = stop_auth.index(
        "stop_errno=wireless_restart_authenticator_stop_errno("
    )
    stop_log = stop_auth.index(
        "logmessage(LOGNAME,\"802.1Xauthenticator%sstopincomplete",
        stop_errno,
    )
    stop_restore = stop_auth.index(
        "rc_service_lifecycle_restore_errno(stop_errno);", stop_log
    )
    stop_return = stop_auth.index("returnstatus;", stop_restore)
    require(
        stop_errno < stop_log < stop_restore < stop_return,
        "802.1X stop must restore its errno after failure diagnostics",
    )
    stop_errno_policy = compact(function_body(
        restart_policy,
        "wireless_restart_authenticator_stop_errno(int command_status,",
    ))
    require(
        "if(command_status!=0)returncommand_errno>0?command_errno:(command_status>0?command_status:EIO);" in stop_errno_policy and
        "if(process_running)returnEBUSY;" in stop_errno_policy and
        "returnscan_error>0?scan_error:EIO;" in stop_errno_policy,
        "802.1X stop errno policy must map command, lingering process and scan failures",
    )
    compact_tests = compact(tests)
    for marker in (
        "wireless_restart_authenticator_stop_errno(-EIO,EACCES,1,ENOENT)!=EACCES",
        "wireless_restart_authenticator_stop_errno(0,0,1,0)!=EBUSY",
        "wireless_restart_authenticator_stop_errno(0,0,0,ENOENT)!=ENOENT",
        "wireless_restart_authenticator_stop_errno(0,0,0,0)!=EIO",
    ):
        require(marker in compact_tests,
                "missing 802.1X stop errno policy regression: " + marker)

    # 802.1X setup aggregates authenticator and RSSI command errors. Later
    # RSSI operations/logging must not leave errno unrelated to the first result.
    for signature in ("start_8021x_wl(void)", "start_8021x_rt(void)"):
        start_auth = compact(function_body(source, signature))
        restore = (
            "rc_service_lifecycle_restore_errno("
            "wireless_radio_startup_failure_errno(0,start_status));"
        )

        restore_at = start_auth.rindex(restore)
        launch_at = start_auth.index("start_status=eval(")
        errno_capture_at = start_auth.index("operation_errno=errno;", launch_at)
        normalize_at = start_auth.index(
            "start_status=rc_service_eval_failure_errno(start_status,operation_errno);",
            errno_capture_at,
        )
        require(
            launch_at < errno_capture_at < normalize_at < restore_at,
            f"{signature}: normalize eval wait status before the aggregated errno is restored",
        )
        require(
            "start_status=rc_service_start_status_with_errno(0,start_status,operation_errno);"
            not in start_auth,
            f"{signature}: an eval child exit must not be treated as a positive errno",
        )
        final_return = start_auth.rindex("returnstart_status;")
        require(
            restore_at < final_return,
            f"{signature}: restore errno for the final aggregated startup result",
        )
        require(
            start_auth.rindex("start_status=wireless_radio_status_merge(start_status,status);")
            < restore_at,
            f"{signature}: all per-radio startup commands must finish before errno restore",
        )


    require(
        '#include "service_start_status.h"' in tests
        and "test_8021x_eval_child_exit_status_is_normalized_before_radio_errno" in tests
        and "test_8021x_eval_child_exit_status_is_normalized_before_radio_errno()" in tests,
        "missing 802.1X eval wait-status runtime regression",
    )
    for marker in (
        "rc_service_eval_failure_errno(17, 0)",
        "rc_service_eval_failure_errno(127, 0)",
        "wireless_radio_startup_failure_errno(0, result_status)",
        "rc_service_eval_failure_errno(-1, ENOENT)",
    ):
        require(marker in tests, "missing 802.1X wait-status regression case: " + marker)

    # The errno-style interface shutdown helper logs after setting errno.
    # Restore the negative status' positive errno after each diagnostic.
    stop_interface = compact(function_body(
        source,
        "wireless_stop_interface_status(const char *ifname, const char *bridge_ifname)",
    ))
    for diagnostic in (
        "failed to bring %s down before bridge detach",
        "failed to detach %s from %s after shutdown",
    ):
        diagnostic_compact = "".join(diagnostic.split())
        diagnostic_at = stop_interface.index(diagnostic_compact)
        log_at = stop_interface.rfind("logmessage(", 0, diagnostic_at)
        restore_at = stop_interface.index(
            "rc_service_lifecycle_restore_errno(-status);", diagnostic_at
        )
        return_at = stop_interface.index("returnstatus;", restore_at)
        require(
            log_at < diagnostic_at < restore_at < return_at,
            "wireless interface-stop status must restore errno after down/detach diagnostics",
        )

    # Guest restart/bridge rollback returns -EIO after attempting all cleanup.
    # Its final diagnostic must not replace the errno observed by callers.
    for signature, diagnostic in (
        (
            "wireless_guest_restart_fail_closed_with_context(const char *operation,",
            "rollback incomplete: %s failed first",
        ),
        (
            "wireless_guest_init_bridge_fail_closed(int rt_guest_was_up,",
            "LAN bridge guest AP rollback incomplete:",
        ),
    ):
        guest_rollback = compact(function_body(source, signature))
        diagnostic_at = guest_rollback.index("".join(diagnostic.split()))
        log_at = guest_rollback.rfind("logmessage(", 0, diagnostic_at)
        errno_restore = (
            "rc_service_lifecycle_restore_errno("
            "status.first_errno>0?status.first_errno:EIO);"
        )
        restore_at = guest_rollback.index(errno_restore, diagnostic_at)
        final_return = guest_rollback.index("returnresult;", restore_at)
        require(
            log_at < diagnostic_at < restore_at < final_return,
            f"{signature}: preserve fail-closed errno after rollback diagnostics",
        )


    # Mode, AP/router, scheduled radio targets and AP-client selectors all
    # belong to one NVRAM generation for a complete radio restart.
    start_snapshot = compact(function_body(
        source, "wireless_restart_start_snapshot_status("
    ))
    require(
        "wireless_restart_start_snapshot_read(" in start_snapshot and
        "wireless_restart_start_snapshot_read_radio_target" in start_snapshot and
        "wireless_restart_start_snapshot_read_mode" in source and
        "wireless_restart_start_snapshot_read_ap_mode" in source and
        "wireless_guest_schedule_config_status" in source and
        "wireless_guest_schedule_time_allowed" in source,
        "restart snapshot must include schedule targets and mode/AP-client selectors in one transaction",
    )
    for signature, stop_name, mode_vars in (
        ("restart_wifi_wl(int radio_on, int need_reload_conf)", "stop_wifi_all_wl", ("wl_mode_x", "rt_mode_x")),
        ("restart_wifi_rt(int radio_on, int need_reload_conf)", "stop_wifi_all_rt", ("rt_mode_x", "wl_mode_x")),
    ):
        restart = compact(function_body(source, signature))
        snapshot_call = "mode_snapshot_status=wireless_restart_start_snapshot_status("
        target_outputs = (
            "&radio_on,&snapshot_rt_radio_on,&wl_mode_x,&rt_mode_x,&is_ap_mode,"
            if "restart_wifi_wl" in signature else
            "&snapshot_wl_radio_on,&radio_on,&wl_mode_x,&rt_mode_x,&is_ap_mode,"
        )
        peer_radio = "rt_radio_on" if "restart_wifi_wl" in signature else "wl_radio_on"
        peer_target = f"{peer_radio}=snapshot_{peer_radio};"
        snapshot_failure = "if(mode_snapshot_status!=0){"
        require(
            snapshot_call in restart and target_outputs in restart and
            "!!need_reload_conf" in restart and
            "wireless_radio_restart_target_status(" not in restart and
            peer_target in restart and snapshot_failure in restart and
            restart.index(snapshot_call) < restart.index(snapshot_failure) <
            restart.index(peer_target) < restart.index(f"{stop_name}()"),
            f"{signature}: capture and validate scheduled primary/peer targets before stopping interfaces",
        )
        require(
            "wireless_restart_start_snapshot_status(" in restart and
            "start_wifi_ap_" in restart and
            "start_wifi_wds_" in restart and
            "start_wifi_apcli_" in restart,
            f"{signature}: restart must start AP/WDS/AP-client from captured selectors",
        )
    restore_band = compact(function_body(
        source, "wireless_restart_restore_band(int is_5g, int radio_on)"
    ))
    require(
        restore_band.index("wireless_restart_start_snapshot_status(") <
        restore_band.index("wireless_restart_restore_interfaces(") and
        "context.mode_x=is_5g?wl_mode_x:rt_mode_x;" in restore_band and
        "context.is_ap_mode=is_ap_mode;" in restore_band,
        "stop-failure restoration must reuse one validated mode/AP-mode snapshot",
    )

    # Preserve the first startup failure through primary/peer DBDC rollback.
    for signature, primary_band, peer_band, peer_radio in (
        ("restart_wifi_wl(int radio_on, int need_reload_conf)", "wl", "rt", "rt_radio_on"),
        ("restart_wifi_rt(int radio_on, int need_reload_conf)", "rt", "wl", "wl_radio_on"),
    ):
        restart = compact(function_body(source, signature))
        primary_mode = "wl_mode_x" if primary_band == "wl" else "rt_mode_x"
        peer_mode = "wl_mode_x" if peer_band == "wl" else "rt_mode_x"
        primary_ap = (
            f"start_wifi_ap_wl_with_mode_snapshot_and_cleanup_status(radio_on,{primary_mode},&startup_cleanup_status);"
            if primary_band == "wl" else
            f"start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status(radio_on,{primary_mode},is_ap_mode,&startup_cleanup_status);"
        )
        peer_ap = (
            f"start_wifi_ap_wl_with_mode_snapshot_and_cleanup_status({peer_radio},{peer_mode},&startup_cleanup_status);"
            if peer_band == "wl" else
            f"start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status({peer_radio},{peer_mode},is_ap_mode,&startup_cleanup_status);"
        )
        sequences = (
            f"errno=0;start_status={primary_ap}"
            f"if(start_status==0){{errno=0;start_status=start_wifi_wds_{primary_band}_with_mode_snapshot_and_cleanup_status(radio_on,{primary_mode},&startup_cleanup_status);}}"
            f"if(start_status==0){{errno=0;start_status=start_wifi_apcli_{primary_band}_internal(radio_on,1,{primary_mode},&{primary_band}_apcli_snapshot,&startup_cleanup_status);}}",
            f"errno=0;start_status={peer_ap}"
            f"if(start_status==0){{errno=0;start_status=start_wifi_wds_{peer_band}_with_mode_snapshot_and_cleanup_status({peer_radio},{peer_mode},&startup_cleanup_status);}}"
            f"if(start_status==0){{errno=0;start_status=start_wifi_apcli_{peer_band}_internal({peer_radio},1,{peer_mode},&{peer_band}_apcli_snapshot,&startup_cleanup_status);}}",
        )
        for sequence in sequences:
            require(sequence in restart,
                    f"{signature}: VIF startup must retain each sequential step's status")
        require(
            restart.count("start_errno=wireless_restart_failure_errno(start_status,errno);") == 2 and
            restart.count("start_status=wireless_restart_failure_status(start_status,errno);") == 2 and
            restart.count("failure_status=wireless_restart_rollback_status(restart_status,start_status);") == 2,
            f"{signature}: preserve primary and DBDC peer VIF startup errors",
        )
        require(
            restart.count("auth_start_errno=wireless_restart_failure_errno(auth_start_status,errno);") == 2 and
            restart.count("auth_failure_status=wireless_restart_failure_status(auth_start_status,errno);") == 2 and
            restart.count("failure_status=wireless_restart_rollback_status(restart_status,auth_failure_status);") == 2,
            f"{signature}: preserve primary and DBDC peer authenticator startup errors",
        )
        require(
            restart.count("rc_service_lifecycle_restore_errno(failure_errno);") == 4 and
            restart.count("returnfailure_status;") == 4,
            f"{signature}: restore initiating errno after every startup rollback",
        )
        require("returnwireless_restart_rollback_status(restart_status,-1);" not in restart,
                f"{signature}: failed startup must not collapse to generic -1")
        marker_capture=restart.index("restart_errno=wireless_restart_failure_errno(marker_status,errno);")
        require(marker_capture < restart.index("if(start_status<0){"),
                f"{signature}: capture marker errno before subsequent startup work")
        final_status=restart.index("result_status=wireless_radio_restart_status(restart_status,isolation_status);")
        final_restore=restart.index(
            "if(result_status!=0)rc_service_lifecycle_restore_errno(restart_errno>0?restart_errno:EIO);",
            final_status,
        )
        require(final_restore < restart.index("returnresult_status;",final_restore),
                f"{signature}: restore first errno after later diagnostics")
        require(
            "errno=0;isolation_status=restart_guest_lan_isolation();" in restart and
            "restart_errno=wireless_restart_first_failure_errno(restart_errno,isolation_status,errno);" in restart and
            "restart_errno=wireless_restart_first_failure_errno(restart_errno,wan_status,wan_errno);" in restart and
            "wireless_restart_system_failure_errno(iappd_restart_status,iappd_restart_errno)" in restart,
            f"{signature}: guest/WAN/IAPP failures must preserve first errno",
        )

    first_errno_policy = compact(function_body(
        restart_policy, "wireless_restart_first_failure_errno(int first_errno, int operation_status,"
    ))
    system_errno_policy = compact(function_body(
        restart_policy, "wireless_restart_system_failure_errno(int system_status, int saved_errno)"
    ))
    require(
        "if(first_errno>0)returnfirst_errno;" in first_errno_policy and
        "returnwireless_restart_failure_errno(operation_status,operation_errno);" in first_errno_policy and
        "if(system_status<0&&saved_errno>0)returnsaved_errno;" in system_errno_policy and
        "returnEIO;" in system_errno_policy,
        "first-stage/system errno mapping must preserve the first failure",
    )
    for marker in (
        "wireless_restart_first_failure_errno(0,-ENOSPC,0)!=ENOSPC",
        "wireless_restart_first_failure_errno(ENOSPC,-EACCES,EACCES)!=ENOSPC",
        "wireless_restart_system_failure_errno(-1,EACCES)!=EACCES",
        "wireless_restart_system_failure_errno(-1,0)!=EIO",
        "wireless_restart_system_failure_errno(256,EACCES)!=EIO",
    ):
        require(marker in compact_restart_tests,
                "missing first-errno regression: " + marker)

    failure_status_policy = compact(function_body(
        restart_policy, "wireless_restart_failure_status(int operation_status, int operation_errno)"
    ))
    failure_errno_policy = compact(function_body(
        restart_policy, "wireless_restart_failure_errno(int operation_status, int operation_errno)"
    ))
    require(
        "if(operation_status<0&&operation_status!=-1)returnoperation_status;" in failure_status_policy and
        "return-(operation_errno>0?operation_errno:EIO);" in failure_status_policy and
        "if(operation_status<0&&operation_status!=-1)return-operation_status;" in failure_errno_policy and
        "returnoperation_errno>0?operation_errno:EIO;" in failure_errno_policy,
        "restart status/errno mapping must preserve errno-style and legacy -1 failures",
    )
    for marker in (
        "wireless_restart_failure_status(-EACCES,EBUSY)!=-EACCES",
        "wireless_restart_failure_status(-1,ENOSPC)!=-ENOSPC",
        "wireless_restart_failure_status(-1,0)!=-EIO",
        "wireless_restart_failure_errno(-1,ENOSPC)!=ENOSPC",
    ):
        require(marker in compact_tests,
                "missing restart first-error regression: " + marker)


    # logmessage()/syslog may overwrite errno. Restore each radio backend's
    # operation error after its diagnostic, immediately before returning.
    for signature, diagnostic, restore, returned in (
        ("wireless_mlme_radio_get_power(void *opaque, int *is_on)",
         "cannot snapshot %s MLME radio state", "rc_service_lifecycle_restore_errno(status);",
         "returnstatus;"),
        ("wireless_mlme_radio_set_power(void *opaque, int is_on)",
         "%s RadioOn=%d failed", "rc_service_lifecycle_restore_errno(-error_status);",
         "returnerror_status;"),
        ("wireless_mlme_radio_publish_state(void *opaque, int is_on)",
         "failed to publish %s MLME radio state", "rc_service_lifecycle_restore_errno(status);",
         "returnstatus;"),
        ("wireless_inic_radio_set_power(void *opaque, int is_on)",
         "2.4GHz iNIC RadioOn=%d failed", "rc_service_lifecycle_restore_errno(-error_status);",
         "returnerror_status;"),
        ("wireless_inic_radio_set_isolation(void *opaque, int isolated)",
         "2.4GHz iNIC isolation=%d failed", "rc_service_lifecycle_restore_errno(-wireless_radio_normalize_error(status));",
         "returnstatus;"),
        ("wireless_inic_radio_prepare_on(void *opaque)",
         "cannot read 2.4GHz iNIC TxPower from NVRAM", "rc_service_lifecycle_restore_errno(read_status);",
         "returnread_status;"),
        ("wireless_inic_radio_prepare_on(void *opaque)",
         "2.4GHz iNIC TxPower=%d update failed", "rc_service_lifecycle_restore_errno(-error_status);",
         "returnerror_status;"),
        ("wireless_inic_radio_publish(void *opaque, int is_on)",
         "failed to publish 2.4GHz iNIC radio state", "rc_service_lifecycle_restore_errno(status);",
         "returnstatus;"),
    ):
        body = compact(function_body(source, signature))
        diagnostic_at = body.index("".join(diagnostic.split()))
        log_at = body.rfind("logmessage(", 0, diagnostic_at)
        restore_at = body.index("".join(restore.split()), diagnostic_at)
        return_at = body.index(returned, restore_at)
        require(log_at < diagnostic_at < restore_at < return_at,
                f"{signature}: restore backend errno after logging")

    mlme_apply = compact(function_body(
        source, "wireless_mlme_radio_apply(wireless_mlme_radio_context_t *context,"
    ))
    rollback_log = mlme_apply.rfind("logmessage(")
    apply_restore = mlme_apply.index(
        "rc_service_lifecycle_restore_errno(-wireless_radio_normalize_error(status));",
        rollback_log,
    )
    apply_return = mlme_apply.index(
        "returnwireless_radio_normalize_error(status);", apply_restore
    )
    require(rollback_log < apply_restore < apply_return,
            "MLME rollback diagnostics must not replace the original transition errno")


    # Radio enable and MLME state flags are strict binary settings. Keep the
    # generic parser for guest/schedule flags that have an independent ABI.
    parser_impl = compact(function_body(policy, "wireless_radio_nvram_flag_status_impl("))
    require(
        "if(require_binary&&parsed!=0&&parsed!=1)returnEINVAL;" in parser_impl,
        "binary radio parser must reject every successfully parsed value except 0/1",
    )
    require(
        "wireless_radio_nvram_flag_status_impl(api_result,saved_errno,value,enabled,0)" in
        compact(function_body(policy, "wireless_radio_nvram_flag_status(")) and
        "wireless_radio_nvram_flag_status_impl(api_result,saved_errno,value,enabled,1)" in
        compact(function_body(policy, "wireless_radio_nvram_binary_flag_status(")),
        "legacy and strict radio flag wrappers must select separate parser modes",
    )
    for signature in (
        "wireless_mlme_radio_get_power(void *opaque, int *is_on)",
        "check_inic_mii_rebooted(void)",
        "wireless_radio_enabled_status(int is_5g, int *enabled)",
    ):
        body = compact(function_body(source, signature))
        require("wireless_radio_nvram_binary_flag_status(" in body,
                f"{signature}: must reject non-binary persisted radio state")
    manual = compact(function_body(
        source, "manual_change_radio_status(int is_5g, int radio_on, int *was_enabled)"
    ))
    require(manual.count("wireless_radio_nvram_binary_flag_status(") == 2,
            "manual toggle and failed-write readback must both use strict binary state")
    require("wireless_radio_nvram_flag_status(" not in manual,
            "manual radio control must not use legacy truthiness")
    require("test_radio_nvram_binary_flag_status_rejects_nonbinary_values" in tests,
            "missing strict binary flag parser regression")
    legacy_flag_test = compact(function_body(
        tests, "test_radio_nvram_flag_status_fails_closed(void)"
    ))
    # compact() strips whitespace inside string literals, so " 2 " becomes "2".
    require(
        'wireless_radio_nvram_flag_status(1,0,"2",&enabled)!=0||enabled!=1'
        in legacy_flag_test,
        "legacy generic flag parser must continue accepting nonzero values",
    )

    snapshot_binary_reader = compact(function_body(
        source, "wireless_apcli_snapshot_binary_flag("
    ))
    require(
        "rc_wan_nvram_copy_value(wireless_apcli_snapshot_get,transaction,param_name,text,sizeof(text))"
        in snapshot_binary_reader and
        "wireless_radio_nvram_binary_flag_status(1,0,text,enabled)" in snapshot_binary_reader,
        "transaction-scoped radio selector reader must use checked copy and strict binary parsing",
    )
    for signature, required_call, forbidden_call in (
        ("wireless_restart_start_snapshot_read_radio_target(void *opaque, int is_5g,",
         "wireless_apcli_snapshot_binary_flag(&context->transaction,radio_key,&enabled)",
         "wireless_apcli_snapshot_int(&context->transaction,radio_key,&enabled)"),
        ("wireless_apcli_wisp_active_band_status(struct nvram_transaction *transaction,",
         "wireless_apcli_snapshot_binary_flag(transaction,radio_key,&radio_enabled)",
         "wireless_apcli_snapshot_int(transaction,radio_key,&radio_enabled)"),
        ("wireless_radio_schedule_state_status_internal(int is_5g, int *enabled_state,",
         "wireless_apcli_snapshot_binary_flag(&transaction,radio_key,&enabled)",
         "wireless_apcli_snapshot_int(&transaction,radio_key,&enabled)"),
        ("wireless_watchdog_schedule_snapshot_status(int is_5g, int *enabled_state,",
         "wireless_apcli_snapshot_binary_flag(&transaction,radio_key,&radio_enabled)",
         "wireless_apcli_snapshot_int(&transaction,radio_key,&radio_enabled)"),
    ):
        consumer = compact(function_body(source, signature))
        require(required_call in consumer and forbidden_call not in consumer,
                f"{signature}: radio selector must use the strict binary snapshot reader")


    # WISP uplink and STA auto-connect are persisted binary WebUI selectors.
    for signature, required_calls, forbidden_calls in (
        ("wireless_apcli_reconnect_snapshot_status(int is_5g, int check_sta_auto,",
         ("wireless_apcli_snapshot_binary_flag(&transaction,sta_auto_key,&sta_auto_value)",),
         ("wireless_apcli_snapshot_int(&transaction,sta_auto_key,&sta_auto_value)",)),
        ("wireless_restart_start_snapshot_read_apcli(\n\tvoid *opaque, int is_5g, int radio_on, int check_ap_mode,",
         ("wireless_apcli_snapshot_binary_flag(transaction,wisp_key,&wisp_enabled)",
          "wireless_apcli_snapshot_binary_flag(transaction,sta_auto_key,&sta_auto_value)"),
         ("wireless_apcli_snapshot_int(transaction,wisp_key,&wisp_enabled)",
          "wireless_apcli_snapshot_int(transaction,sta_auto_key,&sta_auto_value)")),
        ("wireless_apcli_start_snapshot_status(int is_5g, int radio_on,",
         ("wireless_apcli_snapshot_binary_flag(&transaction,wisp_key,&wisp_enabled)",
          "wireless_apcli_snapshot_binary_flag(&transaction,sta_auto_key,&sta_auto_value)"),
         ("wireless_apcli_snapshot_int(&transaction,wisp_key,&wisp_enabled)",
          "wireless_apcli_snapshot_int(&transaction,sta_auto_key,&sta_auto_value)")),
        ("wireless_apcli_wisp_band_status(struct nvram_transaction *transaction,",
         ("wireless_apcli_snapshot_binary_flag(transaction,wisp_key,&wisp_enabled)",),
         ("wireless_apcli_snapshot_int(transaction,wisp_key,&wisp_enabled)",)),
        ("wireless_apcli_wisp_active_band_status(struct nvram_transaction *transaction,",
         ("wireless_apcli_snapshot_binary_flag(transaction,wisp_key,&wisp_enabled)",),
         ("wireless_apcli_snapshot_int(transaction,wisp_key,&wisp_enabled)",)),
    ):
        consumer = compact(function_body(source, signature))
        for required_call in required_calls:
            require(required_call in consumer,
                    f"{signature}: missing strict binary selector read {required_call}")
        for forbidden_call in forbidden_calls:
            require(forbidden_call not in consumer,
                    f"{signature}: generic integer read remains for binary selector {forbidden_call}")

    print("Wireless radio-control exact error propagation and AP startup rollback contract: PASS")


if __name__ == "__main__":
    main()
