#!/usr/bin/env python3
from pathlib import Path

SOURCE = Path(
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/d6_dhcpc.c"
)
XY_WORKFLOW = Path(".github/workflows/xy-c1-firmware-validation.yml")

source = SOURCE.read_text()
xy_workflow = XY_WORKFLOW.read_text()

loop_start = source.index("/* Main event loop. select() waits on signal pipe")
declaration = "unsigned timestamp_before_wait = 0;"
decl_pos = source.index(declaration, loop_start)
assert "unsigned timestamp_before_wait = timestamp_before_wait;" not in source
stamp_pos = source.index(
    "timestamp_before_wait = (unsigned)monotonic_sec();", decl_pos
)
select_pos = source.index(
    "retval = select(max_fd + 1, &rfds, NULL, NULL, &tv);", stamp_pos
)
elapsed_pos = source.index(
    "already_waited_sec += (unsigned)monotonic_sec() - timestamp_before_wait;",
    select_pos,
)
assert loop_start < decl_pos < stamp_pos < select_pos < elapsed_pos

path = '"' + SOURCE.as_posix() + '"'
assert xy_workflow.count(path) == 1

print("DHCPv6 wait timestamp initialization contract: PASS")
