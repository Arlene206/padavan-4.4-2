#!/usr/bin/env python3
"""Ensure static-route teardown treats an already-absent kernel route as success."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/rc/src/net.c"
POLICY = ROOT / "trunk/user/rc/src/route_status_policy.h"
TEST = ROOT / "trunk/user/rc/src/tests/route_status_policy.c"


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    policy = POLICY.read_text(encoding="utf-8")
    test = TEST.read_text(encoding="utf-8")

    start = source.index("int\ncontrol_static_routes(")
    end = source.index("\nchar*\nsanity_hostname", start)
    control = source[start:end]

    assert "route_del(ifname, (int)metric_value, ipaddr, gateway, netmask)" in control
    assert re.search(
        r"if\\s*\\(is_add\\)\\s*"
        r"route_status\\s*=\\s*route_status_idempotent_add\\(route_status\\)\\s*;\\s*"
        r"else\\s*"
        r"route_status\\s*=\\s*route_status_idempotent_delete\\(route_status\\)\\s*;",
        control,
    ), "static-route delete must normalize ESRCH independently from add EEXIST"

    normalize_at = control.index("route_status_idempotent_delete(route_status)")
    accumulate_at = control.index(
        "status = route_status_accumulate(status, route_status)", normalize_at
    )
    assert normalize_at < accumulate_at, "normalize delete status before aggregation"

    assert "route_status_idempotent_delete(int operation_status)" in policy
    assert "return operation_status == ESRCH ? 0 : operation_status;" in policy
    assert "route_status_idempotent_delete(ESRCH) == 0" in test
    assert "route_status_idempotent_delete(EIO) == EIO" in test
    print("Static-route teardown idempotence integration: PASS")


if __name__ == "__main__":
    main()
