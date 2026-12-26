#!/usr/bin/env python3
"""Guard PID 1's errno-preserving MiniUPnP boot start/containment calls."""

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
    upnp = region(
        boot,
        "if (upnp_boot_start_allowed) {",
        "\n\t\tlan_stp_read_status =",
    )
    compact = "".join(upnp.split())

    start_capture = (
        "errno=0;upnp_start_status=start_upnp();upnp_start_errno=errno;"
    )
    stop_capture = (
        "errno=0;upnp_stop_status=stop_upnp();upnp_stop_errno=errno;"
    )
    start_aggregate = (
        "start_status=rc_service_start_status_with_errno("
        "start_status,upnp_start_status,upnp_start_errno);"
    )
    stop_aggregate = (
        "start_status=rc_service_start_status_with_errno("
        "start_status,upnp_stop_status,upnp_stop_errno);"
    )
    require(
        "intupnp_start_status,upnp_start_errno;" in compact
        and "intupnp_stop_status,upnp_stop_errno;" in compact
        and start_capture in compact
        and stop_capture in compact
        and start_aggregate in compact
        and stop_aggregate in compact
        and "rc_first_service_start_status(start_status,start_upnp())" not in compact
        and "rc_first_service_start_status(start_status,upnp_stop_status)" not in compact,
        "MiniUPnP boot start and firewall containment must use errno-aware first-error aggregation",
    )

    start_call = compact.index("upnp_start_status=start_upnp();")
    start_errno = compact.index("upnp_start_errno=errno;", start_call)
    start_merge = compact.index(start_aggregate, start_errno)
    stop_call = compact.index("upnp_stop_status=stop_upnp();")
    stop_errno = compact.index("upnp_stop_errno=errno;", stop_call)
    stop_log = compact.index(
        '"UPnP was stopped because boot firewall/WAN prerequisites were not verified (status=%d, errno=%d)"',
        stop_errno,
    )
    stop_merge = compact.index(stop_aggregate, stop_log)
    stop_log_end = compact.index(");", stop_log)
    require(
        "upnp_stop_status,upnp_stop_errno);" in compact[stop_log:stop_log_end + 2]
        and start_call < start_errno < start_merge
        and stop_call < stop_errno < stop_log < stop_merge,
        "MiniUPnP operation errno must be captured before diagnostics and aggregation",
    )

    print("MiniUPnP PID 1 boot errno propagation contract: PASS")


if __name__ == "__main__":
    main()
