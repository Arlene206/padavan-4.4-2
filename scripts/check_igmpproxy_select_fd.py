#!/usr/bin/env python3
"""Check the pinned IGMPproxy 0.3 patch's descriptor and startup contracts."""
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
PACKAGE = ROOT / "trunk/user/igmpproxy"
HEADER = PACKAGE / "src/igmpproxy_select_fd_policy.h"
PATCH = PACKAGE / "patches/100-select-fd-and-mroute-init.patch"
MAKEFILE = PACKAGE / "Makefile"
patch_text = PATCH.read_text(encoding="utf-8")
header_text = HEADER.read_text(encoding="utf-8")
makefile_text = MAKEFILE.read_text(encoding="utf-8")
assert "PKG_VERSION:=0.3" in makefile_text
assert "PKG_HASH:=d1fc244cb2fbbf99f720bda3e841fe59ece9b6919073790b4b892739b1b844eb" in makefile_text
assert "fd >= 0 && fd < FD_SETSIZE" in header_text

def patched_file(path):
    marker = f"--- a/{path}\n+++ b/{path}\n"
    assert marker in patch_text, path
    section = patch_text.split(marker, 1)[1]
    lines = []
    in_hunk = False
    for line in section.splitlines():
        if line.startswith("--- a/"):
            break
        if line.startswith("@@"):
            in_hunk = True
            continue
        if not in_hunk:
            continue
        if line.startswith((" ", "+")):
            lines.append(line[1:])
        elif line.startswith("-"):
            continue
        else:
            break
    return "\n".join(lines)

main_source = patched_file("src/igmpproxy.c")
mroute_source = patched_file("src/mroute-api.c")
assert '#include "igmpproxy_select_fd_policy.h"' in main_source
assert '#include "igmpproxy_select_fd_policy.h"' in mroute_source
assert "int     igmpProxyRun(void);" in main_source
assert "int igmpProxyRun(void)" in main_source
assert "if (daemon_pid < 0)" in main_source
assert "int ExitStatus = EXIT_FAILURE;" in main_source
assert "return ExitStatus;" in main_source
init_at = main_source.index("switch ( Err = enableMRouter() )")
init_fail = main_source.index("if (Err != 0)", init_at)
vif_setup = main_source.index("addVIF( Dp )", init_at)
assert init_at < init_fail < vif_setup
assert "return 0;" in main_source[init_fail:vif_setup]
run_at = main_source.index("int igmpProxyRun(void)")
run_guard = main_source.index("if (!igmpproxy_select_fd_is_valid(MRouterFD))", run_at)
run_fdset = main_source.index("FD_SET( MRouterFD, &ReadFDS );", run_at)
assert run_at < run_guard < run_fdset
assert "return EXIT_FAILURE;" in main_source[run_guard:run_fdset]
assert "return EXIT_SUCCESS;" in main_source[run_fdset:]
socket_open = mroute_source.index("MRouterFD = socket(AF_INET, SOCK_RAW, IPPROTO_IGMP);")
socket_fail = mroute_source.index("if (MRouterFD < 0)", socket_open)
range_guard = mroute_source.index("if (!igmpproxy_select_fd_is_valid(MRouterFD))", socket_fail)
mrt_init = mroute_source.index("if (setsockopt(MRouterFD, IPPROTO_IP, MRT_INIT", range_guard)
assert socket_open < socket_fail < range_guard < mrt_init
assert "return err;" in mroute_source[socket_fail:range_guard]
assert "close(MRouterFD)" in mroute_source[range_guard:mrt_init]
assert "MRouterFD = -1;" in mroute_source[range_guard:mrt_init]
mrt_log = mroute_source.index("IGMP socket close after MRT_INIT failure", mrt_init)
mrt_reset = mroute_source.index("MRouterFD = -1;", mrt_log)
assert mrt_init < mrt_log < mrt_reset
assert "void disableMRouter(void)\n{\n    if (MRouterFD < 0)" in mroute_source
print("IGMPproxy select-fd, socket ownership and startup source contract: PASS")
