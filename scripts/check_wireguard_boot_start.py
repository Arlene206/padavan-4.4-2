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
        "start_services_once(int is_ap_mode)",
        "\nint\nstop_services(int stopall)",
    )
    wrapper = region(
        source,
        "int start_wireguard(void){",
        "\nint restart_wireguard(void){",
    )

    require("#if defined(APP_WIREGUARD)" in boot and
            "int wireguard_start_status = start_wireguard();" in boot,
            "APP_WIREGUARD must start its service in the normal boot path")
    require('"WireGuard boot startup failed (status=%d)"' in boot and
            "start_status, wireguard_start_status" in boot and
            "rc_first_service_start_status(" in boot,
            "WireGuard boot failure must be logged and merged into the first-error status")
    require('"WireGuard", "wireguard_enable", &wireguard_enable' in wrapper and
            "if (config_status != 0)" in wrapper and
            "if (wireguard_enable != 1)" in wrapper and
            'return eval("/usr/bin/wireguard.sh","start");' in wrapper,
            "WireGuard boot must preserve checked enable gating and launcher status")

    print("WireGuard normal boot integration source contract: PASS")


if __name__ == "__main__":
    main()
