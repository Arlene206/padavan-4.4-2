#!/usr/bin/env python3
"""Guard the RC boot-to-WireGuard service integration."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def region(source: str, start: str, end: str) -> str:
    begin = source.find(start)
    if begin < 0:
        raise AssertionError(f"missing source marker: {start}")
    finish = source.find(end, begin + len(start))
    if finish < 0:
        raise AssertionError(f"missing source marker: {end}")
    return source[begin:finish]


def main() -> None:
    source = (ROOT / "trunk/user/rc/src/services.c").read_text()
    service_status = (ROOT / "trunk/user/rc/src/service_start_status.h").read_text()
    service_status_test = (ROOT / "trunk/user/rc/src/tests/service_start_status.c").read_text()
    boot = region(
        source,
        "start_services_once(int is_ap_mode, int *fatal_rollback_status,",
        "\nint\nstop_services(int stopall)",
    )
    action_runner = region(
        source,
        "static int\nwireguard_run_action(const char *action)",
        "\nint stop_wireguard(void){",
    )
    stop_wrapper = region(
        source,
        "int stop_wireguard(void){",
        "\nstatic int\nwireguard_start_authorization_status(void)",
    )
    wrapper = region(
        source,
        "int start_wireguard(void){",
        "\nint restart_wireguard(void){",
    )
    restart_wrapper = region(
        source,
        "int restart_wireguard(void){",
        "\n#endif",
    )
    launcher = (ROOT / "trunk/user/wireguard/wireguard.sh").read_text()
    wireguard_test = (ROOT / "trunk/user/wireguard/tests/wireguard_lifecycle.sh").read_text()
    dev_init = (ROOT / "trunk/user/scripts/files/sbin/dev_init.sh").read_text()
    dev_init_test = (ROOT / "trunk/user/scripts/tests/dev_init_boot_policy.sh").read_text()
    workflow = (ROOT / ".github/workflows/wireguard-lifecycle.yml").read_text()

    wireguard_boot = region(
        boot,
        "#if defined(APP_WIREGUARD)",
        "#endif",
    )
    remote_group = source[source.index(
        "services_remote_listener_boot_stop_functions[]"
    ):].split("};", 1)[0]
    upnp_group = source[source.index(
        "services_upnp_boot_stop_functions[]"
    ):].split("};", 1)[0]
    require("#if defined(APP_WIREGUARD)" in remote_group and
            "stop_wireguard" in remote_group and "stop_vpn_server" in remote_group and
            "stop_upnp" in upnp_group and
            "wireguard_start_status = start_wireguard();" in wireguard_boot and
            "if (vpn_server_boot_start_allowed)" in wireguard_boot and
            "wireguard_start_status = stop_wireguard();" not in wireguard_boot,
            "WireGuard and UPnP denied-stop cleanup must complete in the pre-service boot barrier")
    wireguard_boot_compact = "".join(wireguard_boot.split())
    start_capture = (
        "errno=0;wireguard_start_status=start_wireguard();"
        "wireguard_start_errno=errno;"
    )
    require('"WireGuard boot startup failed (status=%d)"' in boot and
            "intwireguard_start_status,wireguard_start_errno;" in wireguard_boot_compact and
            start_capture in wireguard_boot_compact and
            "start_status=rc_service_start_status_with_errno("
            "start_status,wireguard_start_status,wireguard_start_errno);" in wireguard_boot_compact and
            "rc_first_service_start_status(start_status,wireguard_start_status)" not in wireguard_boot_compact,
            "WireGuard boot startup must retain launcher errno in the first-error aggregate")
    # Search ordering in raw source: whitespace normalization above also strips
    # spaces inside C string literals, so those log messages cannot match compact.
    start_call_at = wireguard_boot.index("wireguard_start_status = start_wireguard();")
    start_errno_at = wireguard_boot.index("wireguard_start_errno = errno;", start_call_at)
    start_log_at = wireguard_boot.index('"WireGuard boot startup failed (status=%d)"', start_errno_at)
    require(start_call_at < start_errno_at < start_log_at,
            "WireGuard launcher errno must be captured before diagnostics can overwrite it")
    launch_at = action_runner.index('launch_status = eval("/usr/bin/wireguard.sh", action);')
    errno_clear_at = action_runner.rfind("errno = 0;", 0, launch_at)
    errno_capture_at = action_runner.index("launch_errno = errno;", launch_at)
    success_gate_at = action_runner.index("if (launch_status == 0)", errno_capture_at)
    normalize_at = action_runner.index(
        "failure_errno = rc_service_eval_failure_errno(",
        success_gate_at,
    )
    log_at = action_runner.index("logmessage(", normalize_at)
    errno_restore_at = action_runner.index("errno = failure_errno;", log_at)
    failure_return_at = action_runner.index("return failure_errno;", errno_restore_at)
    require(
        errno_clear_at < launch_at < errno_capture_at < success_gate_at
        < normalize_at < log_at < errno_restore_at < failure_return_at and
        "return launch_status;" not in action_runner,
        "WireGuard stop/start/restart must normalize child wait status and restore errno after diagnostics",
    )
    require(
        "rc_service_eval_failure_errno(int status, int operation_errno)" in service_status and
        "test_eval_child_exit_status_is_not_errno" in service_status_test and
        "rc_service_eval_failure_errno(17, 0) == EIO" in service_status_test and
        "rc_service_eval_failure_errno(127, 0) == EIO" in service_status_test,
        "shared GNU89 regression must cover raw launcher exit statuses as EIO",
    )
    require('return wireguard_run_action("stop");' in stop_wrapper,
            "WireGuard stop must use the shared launch-status adapter")
    require('"WireGuard", "wireguard_enable", &wireguard_enable' in wrapper and
            "if (config_status != 0)" in wrapper and
            "if (wireguard_enable != 1)" in wrapper and
            'return wireguard_run_action("start");' in wrapper,
            "WireGuard boot must preserve checked enable gating and normalize launcher status")
    require('"WireGuard", "wireguard_enable", &wireguard_enable' in restart_wrapper and
            "if (config_status != 0)" in restart_wrapper and
            "if (wireguard_enable != 1)" in restart_wrapper and
            "return stop_wireguard();" in restart_wrapper and
            'return wireguard_run_action("restart");' in restart_wrapper,
            "WireGuard restart must validate enable state before teardown and use one locked launcher action")
    lock_run = region(
        launcher,
        "wg_lifecycle_lock_run()",
        "\nrequired_setting()",
    )
    require("WG_LIFECYCLE_LOCK_FILE=/var/lock/wireguard/lifecycle.lock" in launcher and
            "WG_LIFECYCLE_LOCK_WAIT_SECONDS=10" in launcher and
            "wg_lock_parent_dir" in lock_run and
            'stat -c \'%u %a\' "$wg_lock_parent_dir"' in lock_run and
            '[ "$2" != 1777 ]' in lock_run and
            'stat -c \'%u %a\' "$wg_lock_dir"' in lock_run and
            '[ "$2" != 700 ]' in lock_run and
            "flock -n 9" in lock_run and
            "wg_lifecycle_locked_action" in launcher and
            "wg_lifecycle_lock_run \"$1\"" in launcher,
            "WireGuard mutating actions must use a PID1-provisioned private lifecycle lock")
    prepare_settings = region(
        launcher,
        "wg_prepare_start_settings()",
        "\nwg_clear_start_settings()",
    )
    start_prepared = region(
        launcher,
        "wg_start_prepared()",
        "\nremove_firewall_rules()",
    )
    start_body = region(
        launcher,
        "start_wg()",
        "\nwg_start_prepared()",
    )
    require(
        "require_commands nvram ip wg iptables chmod rm mkdir rmdir grep" in prepare_settings and
        "required_setting wireguard_localip" in prepare_settings and
        "required_setting wireguard_localkey" in prepare_settings and
        "required_setting wireguard_peerkey" in prepare_settings and
        "required_setting wireguard_peerip" in prepare_settings and
        prepare_settings.index("required_setting wireguard_localip") <
        prepare_settings.index("required_setting wireguard_peerip") <
        prepare_settings.index("WG_START_SETTINGS_READY=1") and
        "required_setting wireguard_" not in start_body,
        "WireGuard must capture every required setting once, before destructive restart teardown",
    )
    require(
        '[ "$WG_START_SETTINGS_READY" -ne 1 ]' in start_body and
        "if start_wg; then" in start_prepared and
        "wg_clear_start_settings" in start_prepared and
        "return \"$prepared_start_status\"" in start_prepared,
        "WireGuard start must consume a preflighted snapshot and clear secret settings after use",
    )
    require(
        "WG_TEST_NVRAM_FAIL_KEY=wireguard_peerip" in wireguard_test and
        "WG_TEST_NVRAM_FAIL_STATUS=1" in wireguard_test and
        "failed replacement-config preflight removed the working interface" in wireguard_test and
        "failed replacement-config preflight performed a tunnel teardown" in wireguard_test,
        "WireGuard lifecycle regression must preserve the active tunnel when replacement config is unavailable",
    )
    runtime_publisher = region(
        source,
        "static int\nservices_publish_vpn_server_runtime_authorization(int allow)",
        "\nint\nservices_set_vpn_server_runtime_start_allowed",
    )
    runtime_setter = region(
        source,
        "int\nservices_set_vpn_server_runtime_start_allowed(int allow_vpn_server_start)",
        "\nstatic int optional_daemon_start_status",
    )
    runtime_auth = region(
        launcher,
        "wg_runtime_authorization_check()",
        "\nwg_lifecycle_locked_action()",
    )
    locked_action = region(
        launcher,
        "wg_lifecycle_locked_action()",
        "\n# RC boot and delayed autostart can both request WireGuard transitions.",
    )
    require(
        '"/tmp/.wireguard.runtime-authorized"' in runtime_publisher and
        'lstat("/tmp", &directory_status)' in runtime_publisher and
        'directory_status.st_uid != 0' in runtime_publisher and
        'mkstemp(temporary)' in runtime_publisher and
        'fchmod(descriptor, 0600)' in runtime_publisher and
        'rename(temporary, "/tmp/.wireguard.runtime-authorized")' in runtime_publisher and
        'unlink("/tmp/.wireguard.runtime-authorized")' in runtime_publisher,
        "WireGuard authorization marker must be atomically root-owned, private and fail-closed",
    )
    require(
        "services_publish_vpn_server_runtime_authorization(runtime_allowed)" in runtime_setter and
        "vpn_server_runtime_start_allowed = 0;" in runtime_setter and
        "return publish_errno;" in runtime_setter and
        "return 0;" in runtime_setter,
        "runtime authorization publication failure must deny future RC starts and propagate its status",
    )
    require(
        "WG_RUNTIME_AUTH_FILE=/tmp/.wireguard.runtime-authorized" in launcher and
        "WG_RUNTIME_AUTH_UID=0" in launcher and
        "stat -c '%u %a %h %s' \"$WG_RUNTIME_AUTH_FILE\"" in runtime_auth and
        '[ ! -L "$WG_RUNTIME_AUTH_FILE" ]' in runtime_auth and
        '[ "$wg_runtime_metadata" = "$WG_RUNTIME_AUTH_UID 600 1 2" ]' in runtime_auth,
        "WireGuard shell authorization marker must reject unsafe ownership, links, mode or contents",
    )
    start_locked_action = region(
        locked_action, "\t\tstart)\n", "\n\t\t\t;;"
    )
    restart_locked_action = region(
        locked_action, "\t\trestart)\n", "\n\t\t\t;;"
    )
    require(
        "wg_runtime_authorization_check || return $?" in start_locked_action and
        "wg_prepare_start_settings || return $?" in start_locked_action and
        start_locked_action.index("wg_runtime_authorization_check || return $?") <
        start_locked_action.index("wg_prepare_start_settings || return $?") <
        start_locked_action.index("wg_start_prepared"),
        "WireGuard start must authorize and preflight its settings before launch under the lifecycle lock",
    )
    require(
        "wg_runtime_authorization_check || return $?" in restart_locked_action and
        "wg_prepare_start_settings || return $?" in restart_locked_action and
        "if stop_wg; then" in restart_locked_action and
        "wg_clear_start_settings" in restart_locked_action and
        restart_locked_action.index("wg_runtime_authorization_check || return $?") <
        restart_locked_action.index("wg_prepare_start_settings || return $?") <
        restart_locked_action.index("if stop_wg; then") <
        restart_locked_action.index("wg_start_prepared"),
        "WireGuard restart must authorize and validate replacement config before teardown, then reuse the captured settings",
    )
    lock_parent_line = 'required_dir 1777 /var/lock || exit 1'
    lock_dir_line = 'required_dir 700 /var/lock/wireguard || exit 1'
    mdev_line = 'mdev -s || exit 1'
    require(lock_parent_line in dev_init and lock_dir_line in dev_init and mdev_line in dev_init and
            dev_init.index(lock_parent_line) < dev_init.index(lock_dir_line) < dev_init.index(mdev_line),
            "PID1 must reserve WireGuard's private lock namespace below sticky /var/lock before mdev")
    require("wireguard_lock_dir_line" in dev_init_test and
            '"$wireguard_lock_dir_line" -lt "$mdev_scan_line"' in dev_init_test and
            '"-p /var/lock/wireguard"' in dev_init_test and
            '"700 /var/lock/wireguard"' in dev_init_test and
            '"$mkdir_calls" -eq 8' in dev_init_test and
            '"$chmod_calls" -eq 6' in dev_init_test,
            "dev_init regression must verify WireGuard lock directory creation and pre-coldplug ordering")
    require('name: Check and run PID1 pre-coldplug WireGuard lock namespace regression' in workflow and
            'sh trunk/user/scripts/tests/dev_init_boot_policy.sh' in workflow,
            "WireGuard workflow must execute PID1 lock namespace regression")
    require("shared-dir squatting and unsafe parents" in wireguard_test and
            "pre-created lock directory file" in wireguard_test and
            "symlinked private lock directory" in wireguard_test,
            "WireGuard lifecycle regression must cover lock-directory squatting and unsafe parents")

    require(
        "WG_TEST_RUNTIME_AUTH_FILE" in wireguard_test and
        "assert_status 77 \"$status\"" in wireguard_test and
        "chmod 644 \"$WG_TEST_RUNTIME_AUTH_FILE\"" in wireguard_test and
        "symlinked runtime authorization target was modified" in wireguard_test,
        "WireGuard lifecycle host tests must cover revoked and unsafe runtime authorization markers",
    )


    print("WireGuard boot and serialized lifecycle source contract: PASS")


if __name__ == "__main__":
    main()
