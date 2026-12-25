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
    require("#if defined(APP_WIREGUARD)" in boot and
            "wireguard_start_status = start_wireguard();" in wireguard_boot and
            "if (vpn_server_boot_start_allowed)" in wireguard_boot and
            "wireguard_start_status = stop_wireguard();" in wireguard_boot,
            "WireGuard is a WAN-reachable VPN listener and must share the verified firewall/WAN boot gate")
    require('"WireGuard boot startup failed (status=%d)"' in boot and
            "start_status, wireguard_start_status" in boot and
            "rc_first_service_start_status(" in boot,
            "WireGuard boot failure must be logged and merged into the first-error status")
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
