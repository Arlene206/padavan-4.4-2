#!/usr/bin/env python3
"""Guard PID 1's errno-preserving MiniUPnP boot start and pre-service stop."""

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
    services_ex = (ROOT / "trunk/user/rc/src/services_ex.c").read_text()
    boot = region(
        source,
        "start_services_once(int is_ap_mode, int *fatal_rollback_status,",
        "\nint\nstop_services(int stopall)",
    )
    upnp = region(
        boot,
        "if (upnp_boot_start_allowed) {",
        "\n\t\tlan_stp_read_status =",
    )
    start_compact = "".join(upnp.split())
    start_capture = (
        "errno=0;upnp_start_status=start_upnp();upnp_start_errno=errno;"
    )
    start_aggregate = (
        "start_status=rc_service_start_status_with_errno("
        "start_status,upnp_start_status,upnp_start_errno);"
    )
    require(
        "intupnp_start_status,upnp_start_errno;" in start_compact
        and start_capture in start_compact
        and start_aggregate in start_compact
        and "stop_upnp()" not in start_compact
        and "upnp_stop_status" not in start_compact
        and "rc_first_service_start_status(start_status,start_upnp())" not in start_compact,
        "MiniUPnP boot launch must capture errno and preserve first-error status",
    )
    start_call = start_compact.index("upnp_start_status=start_upnp();")
    start_errno = start_compact.index("upnp_start_errno=errno;", start_call)
    start_merge = start_compact.index(start_aggregate, start_errno)
    require(
        start_call < start_errno < start_merge,
        "MiniUPnP launch errno must be captured before aggregation",
    )

    stop_registry = region(
        source,
        "services_upnp_boot_stop_functions[] = {",
        "\n};",
    )
    require(
        "stop_upnp" in stop_registry,
        "denied UPnP must be stopped through its lifecycle-lock-owned callback",
    )

    preflight = region(
        source,
        "services_prepare_boot_listener_policy(int allow_protected_listeners,",
        "\n}",
    )
    preflight_compact = "".join(preflight.split())
    required = (
        "firewall_startup_policy_stop_boot_listener_groups_if_denied(",
        "allow_upnp",
        "services_upnp_boot_stop_functions",
        "&upnp_result",
        "upnp_result.status",
        "upnp_result.saved_errno",
        "first_errno=upnp_result.saved_errno",
        "if(status!=0)errno=first_errno;",
        "returnstatus;",
    )
    for token in required:
        require(token in preflight_compact, "UPnP pre-service stop contract missing: " + token)
    require(
        preflight.index("firewall_startup_policy_stop_boot_listener_groups_if_denied(")
        < preflight.index("upnp_result.status")
        < preflight.index("first_errno = upnp_result.saved_errno")
        < preflight.index("if (status != 0)")
        < preflight.index("return status;"),
        "UPnP stop result must be captured and propagated before service startup",
    )
    require(
        '"UPnP pre-service containment failed (status=%d errno=%d)"' in preflight
        and "upnp_result.status, upnp_result.saved_errno" in preflight,
        "UPnP pre-service stop failure must be logged with its saved errno",
    )


    launch_region = region(
        services_ex,
        'launch_status = eval("/usr/bin/miniupnpd");',
        "if (miniupnpd_failed_start_may_leave_daemon(rollback_presence))",
    )
    launch_compact = "".join(launch_region.split())
    require(
        "launch_errno=errno;" in launch_compact
        and "start_errno=launch_status!=0?rc_service_eval_failure_errno(launch_status,launch_errno):rc_service_start_failure_errno(start_status,errno);" in launch_compact
        and "(start_status>0?start_status:EIO)" not in launch_compact,
        "MiniUPnP startup must distinguish launcher wait status from readiness status",
    )

    print("MiniUPnP PID 1 boot errno and pre-service containment contract: PASS")


if __name__ == "__main__":
    main()
