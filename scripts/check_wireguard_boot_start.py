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
    require("WG_LIFECYCLE_LOCK_FILE=/tmp/.wireguard.lifecycle.lock" in launcher and
            "WG_LIFECYCLE_LOCK_WAIT_SECONDS=10" in launcher and
            "flock -n 9" in launcher and
            "wg_lifecycle_locked_action" in launcher and
            "wg_lifecycle_lock_run \"$1\"" in launcher,
            "WireGuard mutating actions must share the lifecycle lock")
    require("stop_wg || return $?" in launcher,
            "WireGuard restart must abort startup when teardown fails")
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
        start_locked_action.index("wg_runtime_authorization_check || return $?") <
        start_locked_action.index("start_wg"),
        "WireGuard start must revalidate authorization before launch under the lifecycle lock",
    )
    require(
        "stop_wg || return $?" in restart_locked_action and
        "wg_runtime_authorization_check || return $?" in restart_locked_action and
        restart_locked_action.index("stop_wg || return $?") <
        restart_locked_action.index("wg_runtime_authorization_check || return $?") <
        restart_locked_action.index("start_wg"),
        "WireGuard restart must complete teardown before revalidating authorization and launching",
    )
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
