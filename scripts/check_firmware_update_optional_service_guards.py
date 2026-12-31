#!/usr/bin/env python3
"""Check that optional firmware-update restore callbacks are feature-gated."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/rc/src/rc.c"

# These callbacks are declared/defined only when their optional app is built.
OPTIONAL_RESTORERS = (
    ("TTYD", "APP_TTYD", "ttyd", "start_ttyd"),
    ("SHADOWSOCKS_TUNNEL", "APP_SHADOWSOCKS", "ss-tunnel", "start_ss_tunnel"),
    ("SMARTDNS", "APP_SMARTDNS", "smartdns", "start_smartdns"),
    ("ZEROTIER", "APP_ZEROTIER", "zerotier-one", "start_zerotier"),
    ("DNS_FORWARDER", "APP_DNSFORWARDER", "dns-forwarder", "start_dnsforwarder"),
    ("IPERF3", "APP_IPERF3", "iperf3", "start_iperf3"),
    ("VLMCSD", "APP_VLMCSD", "vlmcsd", "start_vlmcsd"),
    ("MENTOHUST", "APP_MENTOHUST", "bin_mentohust", "start_mentohust"),
    ("SCUTCLIENT", "APP_SCUT", "bin_scutclient", "start_scutclient"),
)


def case_body(source: str, slot: str) -> str:
    marker = f"case FIRMWARE_UPDATE_SERVICE_{slot}:"
    if source.count(marker) != 1:
        raise SystemExit(f"expected exactly one {marker!r} in {SOURCE}")
    start = source.index(marker) + len(marker)
    tail = source[start:]
    next_case = re.search(
        r"(?m)^[ \t]*(?:case FIRMWARE_UPDATE_SERVICE_[A-Z0-9_]+:|default:)",
        tail,
    )
    if not next_case:
        raise SystemExit(f"could not locate the end of {marker!r}")
    return tail[:next_case.start()]


def main() -> None:
    source = SOURCE.read_text()
    for slot, macro, process_name, callback in OPTIONAL_RESTORERS:
        body = case_body(source, slot)
        if f'process_name = "{process_name}";' not in body:
            raise SystemExit(f"{slot}: missing process identity {process_name!r}")
        if body.count(f"start_service = {callback};") != 1:
            raise SystemExit(f"{slot}: expected exactly one {callback} callback assignment")
        guard = re.compile(
            r"(?m)^[ \t]*#if[ \t]+defined\([ \t]*"
            + re.escape(macro)
            + r"[ \t]*\)[ \t]*\n"
            + r"[ \t]*start_service[ \t]*=[ \t]*"
            + re.escape(callback)
            + r"[ \t]*;[ \t]*\n"
            + r"[ \t]*#endif[ \t]*$"
        )
        if not guard.search(body):
            raise SystemExit(
                f"{slot}: {callback} must be referenced only inside #if defined({macro})"
            )

    stop_marker = 'else if (!strcmp(base, "stop_ftpsamba")) {'
    if source.count(stop_marker) != 1:
        raise SystemExit("expected exactly one stop_ftpsamba command dispatch")
    stop_start = source.index(stop_marker)
    storage_guard = source.rfind("#if defined (USE_STORAGE)", 0, stop_start)
    storage_end = source.find("#endif", stop_start)
    if storage_guard < 0 or storage_end < 0 or "#endif" in source[storage_guard:stop_start]:
        raise SystemExit("stop_ftpsamba dispatch must be compiled only with USE_STORAGE")
    if "ret = stop_ftpsamba();" not in source[stop_start:storage_end]:
        raise SystemExit("guarded stop_ftpsamba dispatch no longer invokes its handler")

    print("Firmware-update callbacks and storage-only RC dispatch are feature-gated: PASS")


if __name__ == "__main__":
    main()
