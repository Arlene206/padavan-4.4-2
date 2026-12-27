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
    boot = region(
        source,
        "start_services_once(int is_ap_mode, int *fatal_rollback_status)",
        "\nint\nstop_services(int stopall)",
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
    stop_call_at = wireguard_boot.index("wireguard_start_status = stop_wireguard();")
    stop_errno_at = wireguard_boot.index("wireguard_start_errno = errno;", stop_call_at)
    stop_log_at = wireguard_boot.index('"WireGuard containment after firewall/WAN rejection failed (status=%d)"', stop_errno_at)
    require(start_call_at < start_errno_at < start_log_at and
            stop_call_at < stop_errno_at < stop_log_at,
            "WireGuard launcher errno must be captured before diagnostics can overwrite it")
    require('"WireGuard", "wireguard_enable", &wireguard_enable' in wrapper and
            "if (config_status != 0)" in wrapper and
            "if (wireguard_enable != 1)" in wrapper and
            'return eval("/usr/bin/wireguard.sh","start");' in wrapper,
            "WireGuard boot must preserve checked enable gating and launcher status")
    require('"WireGuard", "wireguard_enable", &wireguard_enable' in restart_wrapper and
            "if (config_status != 0)" in restart_wrapper and
            "if (wireguard_enable != 1)" in restart_wrapper and
            "return stop_wireguard();" in restart_wrapper and
            'return eval("/usr/bin/wireguard.sh","restart");' in restart_wrapper,
            "WireGuard restart must validate enable state before teardown and use one locked launcher action")
    require("WG_LIFECYCLE_LOCK_FILE=/tmp/.wireguard.lifecycle.lock" in launcher and
            "WG_LIFECYCLE_LOCK_WAIT_SECONDS=10" in launcher and
            "flock -n 9" in launcher and
            "wg_lifecycle_locked_action" in launcher and
            "wg_lifecycle_lock_run \"$1\"" in launcher,
            "WireGuard mutating actions must share the lifecycle lock")
    require("stop_wg || return $?" in launcher,
            "WireGuard restart must abort startup when teardown fails")

    print("WireGuard boot and serialized lifecycle source contract: PASS")


if __name__ == "__main__":
    main()
