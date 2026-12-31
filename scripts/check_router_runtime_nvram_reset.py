#!/usr/bin/env python3
"""Verify fail-closed production wiring for per-boot runtime NVRAM resets."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for position in range(brace, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:position]
    raise AssertionError("unterminated function: " + signature)


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def main() -> None:
    rc_path = ROOT / "trunk/user/rc/src/rc.c"
    policy_path = ROOT / "trunk/user/rc/src/router_runtime_nvram_reset_policy.h"
    test_path = ROOT / "trunk/user/rc/src/tests/router_runtime_nvram_reset_policy.c"
    workflow_path = ROOT / ".github/workflows/router-runtime-nvram-reset.yml"

    rc = rc_path.read_text()
    lan = (ROOT / "trunk/user/rc/src/net_lan.c").read_text()
    policy = policy_path.read_text()
    test = test_path.read_text()
    workflow = workflow_path.read_text()

    require('#include "router_runtime_nvram_reset_policy.h"' in rc,
            "rc.c must include the tested batch-reset policy")
    setter = function_body(rc, "rc_router_runtime_nvram_set(void *context,")
    require("nvram_set_int_temp(name, integer_value)" in setter and
            "nvram_set_temp(name, string_value)" in setter,
            "production writer must use the matching integer/string NVRAM APIs")

    table = function_body(rc, "reset_router_runtime_nvram_state(int sw_mode)")
    keys = (
        "login_timestamp", "networkmap_fullscan", "link_internet", "link_wan",
        "led_front_t", "led_ether_t", "reload_svc_wl", "reload_svc_rt",
        "usb_hotplug_ms", "usb_hotplug_lp", "usb_hotplug_md", "usb_unplug_lp",
        "usb_unplug_md", "usb_opt_start", "l2tp_wan_t", "l2tp_cli_t",
        "l2tp_srv_t", "vpnc_state_t", "deferred_wanup_t", "vpnc_dns_t",
        "vpnc_dom_t", "viptv_ifname", "RSTATS_NVKEY_24", "RSTATS_NVKEY_DM",
    )
    for key in keys:
        require(key in table, "runtime reset table is missing " + key)
    require("router_runtime_nvram_reset_apply(" in table,
            "runtime reset table must use the tested all-attempts helper")

    converter = function_body(rc, "nvram_convert_misc_values(void)")
    reset_call = converter.find("status = reset_router_runtime_nvram_state(sw_mode);")
    reset_check = converter.find("if (status != 0)", reset_call)
    reset_errno = converter.find(
        "runtime_reset_errno = rc_service_start_failure_errno(status, errno);",
        reset_check,
    )
    reset_log = converter.find("cannot reset volatile runtime NVRAM state", reset_errno)
    reset_restore = converter.find(
        "rc_service_lifecycle_restore_errno(runtime_reset_errno);", reset_log
    )
    reset_return = converter.find("return status;", reset_restore)
    wan_start = converter.find("status = set_wan0_vars();")
    require(reset_call >= 0 and reset_check > reset_call and
            reset_errno > reset_check and reset_log > reset_errno and
            reset_restore > reset_log and reset_return > reset_restore and
            wan_start > reset_return,
            "runtime reset failure must preserve errno across its diagnostic and abort before WAN setup")


    require("first_status = status;" in policy and
            "first_errno = saved_errno;" in policy and
            "errno = first_errno;" in policy,
            "batch helper must preserve first status and errno")
    for marker in (
        "test_all_resets_are_attempted_and_first_error_wins",
        "test_first_error_with_zero_errno_does_not_leak_later_errno",
        "test_invalid_batch_has_no_side_effects",
    ):
        require(marker in test, "missing regression case " + marker)

    # LAN identity and temporary-address resets are part of the same early
    # boot NVRAM conversion gate. Preserve their first error across syslog.
    ntp_reset = function_body(rc, "nvram_convert_misc_values(void)")
    ntpc_call = ntp_reset.index(
        'errno = 0;\n\tntpc_counter_reset_status = nvram_set_temp("ntpc_counter", "0000000000");'
    )
    ntpc_errno = ntp_reset.index("ntpc_counter_reset_errno = errno;", ntpc_call)
    ntp_ready_call = ntp_reset.index(
        'errno = 0;\n\tntp_ready_reset_status = nvram_set_int("ntp_ready", 0);',
        ntpc_errno,
    )
    ntp_ready_errno = ntp_reset.index("ntp_ready_reset_errno = errno;", ntp_ready_call)
    ntp_failure = ntp_reset.index(
        "if (!init_router_ntp_state_reset_succeeded(", ntp_ready_errno
    )
    ntp_status = ntp_reset.index(
        "ntp_reset_status = rc_first_service_start_status(", ntp_failure
    )
    ntp_first_errno = ntp_reset.index(
        "ntp_reset_errno = rc_first_service_start_errno(", ntp_status
    )
    ntp_second_errno = ntp_reset.index(
        "ntp_reset_errno = rc_first_service_start_errno(", ntp_first_errno + 1
    )
    ntp_log = ntp_reset.index(
        "cannot reset per-boot NTP readiness state", ntp_second_errno
    )
    ntp_restore = ntp_reset.index(
        "rc_service_lifecycle_restore_errno(ntp_reset_errno);", ntp_log
    )
    ntp_return = ntp_reset.index("return ntp_reset_status;", ntp_restore)
    require(
        ntpc_call < ntpc_errno < ntp_ready_call < ntp_ready_errno < ntp_failure
        < ntp_status < ntp_first_errno < ntp_second_errno < ntp_log
        < ntp_restore < ntp_return,
        "NTP readiness reset must preserve the first write errno across both attempts and fatal logging",
    )

    reset_lan_vars = function_body(lan, "reset_lan_vars_status(void)")
    for diagnostic in (
        "cannot read required LAN hardware address",
        "cannot publish required LAN hardware address",
    ):
        diagnostic_at = reset_lan_vars.index(diagnostic)
        log_at = reset_lan_vars.rfind("logmessage(", 0, diagnostic_at)
        errno_before = reset_lan_vars.rfind("errno = status;", 0, log_at)
        errno_after = reset_lan_vars.index("errno = status;", diagnostic_at)
        return_at = reset_lan_vars.index("return status;", errno_after)
        require(errno_before >= 0 and log_at < diagnostic_at < errno_after < return_at,
                "LAN identity reset must restore errno after " + diagnostic)

    reset_lan_temp = function_body(lan, "reset_lan_temp_status(void)")
    temp_diag = reset_lan_temp.index(
        "cannot initialize required LAN address/runtime NVRAM state")
    temp_log = reset_lan_temp.rfind("logmessage(", 0, temp_diag)
    temp_before = reset_lan_temp.rfind("errno = status;", 0, temp_log)
    temp_after = reset_lan_temp.index("errno = status;", temp_diag)
    temp_return = reset_lan_temp.index("return status;", temp_after)
    require(temp_before >= 0 and temp_log < temp_diag < temp_after < temp_return,
            "LAN runtime NVRAM reset must restore errno after diagnostics")

    init_router = function_body(rc, "init_router(void)")
    init_router_compact = "".join(init_router.split())
    nvram_gate = init_router_compact.index("if(nvram_setup_status!=0)")
    nvram_errno = init_router_compact.index(
        "intnvram_setup_errno=rc_service_start_failure_errno(nvram_setup_status,errno);",
        nvram_gate,
    )
    nvram_diag = init_router_compact.index("WAN0NVRAMsetupfailed", nvram_gate)
    nvram_log = init_router_compact.rfind("logmessage(", 0, nvram_diag)
    nvram_restore = init_router_compact.index(
        "rc_service_lifecycle_restore_errno(nvram_setup_errno);", nvram_diag
    )
    nvram_return = init_router_compact.index("returnINIT_ROUTER_RESULT_FATAL;", nvram_restore)
    require(nvram_errno < nvram_log < nvram_diag < nvram_restore < nvram_return,
            "PID 1 must preserve the underlying runtime NVRAM errno across its fatal diagnostic")

    require("python3 scripts/check_router_runtime_nvram_reset.py" in workflow,
            "workflow must execute production source contract")
    for path in (
        ".github/workflows/router-runtime-nvram-reset.yml",
        "scripts/check_router_runtime_nvram_reset.py",
        "trunk/user/rc/src/rc.c",
        "trunk/user/rc/src/router_runtime_nvram_reset_policy.h",
        "trunk/user/rc/src/tests/router_runtime_nvram_reset_policy.c",
    ):
        require(f'"{path}"' in workflow, "workflow path filter is missing " + path)

    print("Router runtime NVRAM reset fail-closed source contract: PASS")


if __name__ == "__main__":
    main()
