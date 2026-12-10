#!/usr/bin/env python3
"""Guard PPPD PID-file cleanup ordering against interface-reuse races."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
MAIN = ROOT / "trunk/user/pppd/ppp-2.4.7/pppd/main.c"
SYS_LINUX = ROOT / "trunk/user/pppd/ppp-2.4.7/pppd/sys-linux.c"


def body(text: str, marker: str) -> str:
    start = text.find(marker)
    if start < 0:
        raise AssertionError("missing function: " + marker)
    brace = text.find("{", start + len(marker))
    if brace < 0:
        raise AssertionError("missing function body: " + marker)
    depth = 0
    for pos in range(brace, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:pos]
    raise AssertionError("unterminated function: " + marker)


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


try:
    main = MAIN.read_text()
    sys_linux = SYS_LINUX.read_text()
    cleanup = body(main, "static void\ncleanup()")
    disestablish = body(sys_linux, "void generic_disestablish_ppp(int dev_fd)")

    system_cleanup = cleanup.index("sys_cleanup();")
    remove_pidfiles = cleanup.index("remove_pidfiles(0);")
    release_ppp_unit = cleanup.index("the_channel->disestablish_ppp(devfd)")
    channel_cleanup = cleanup.index("(*the_channel->cleanup)()")

    require(system_cleanup < remove_pidfiles < release_ppp_unit < channel_cleanup,
            "PPPD must remove its PID records after route/interface teardown but before channel cleanup and PPP-unit release")
    require(cleanup.count("remove_pidfiles(0);") == 1,
            "PPPD cleanup must remove PID records exactly once")
    require("close(ppp_dev_fd);" in disestablish and
            "ppp_dev_fd = -1;" in disestablish,
            "the PPP disestablish path must retain ownership of PPP-unit release")

    print("PPPD PID-file cleanup precedes PPP-unit release: PASS")
except (AssertionError, OSError) as exc:
    print("PPPD PID-file cleanup ordering: FAIL: " + str(exc), file=sys.stderr)
    raise SystemExit(1)
