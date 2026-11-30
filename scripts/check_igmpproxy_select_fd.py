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
upstream_guard = main_source.index("if (!igmpproxy_has_upstream_vif((size_t)upsvifcount))")
upstream_cleanup = main_source.index("disableMRouter();", upstream_guard)
upstream_failure = main_source.index("return 0;", upstream_cleanup)
upstream_igmp_init = main_source.index("// Initialize IGMP", upstream_failure)
assert upstream_guard < upstream_cleanup < upstream_failure < upstream_igmp_init
assert "igmpproxy_has_upstream_vif(size_t upstream_count)" in header_text
assert "return upstream_count > 0U;" in header_text
assert "assert(!igmpproxy_has_upstream_vif(0U));" in policy_test
assert "assert(igmpproxy_has_upstream_vif(1U));" in policy_test
assert "IGMPproxy rejects startup without an upstream VIF: PASS" in policy_test
assert "if (daemon_pid < 0)" in main_source
assert "int ExitStatus = EXIT_FAILURE;" in main_source
assert "return ExitStatus;" in main_source
init_at = main_source.index("switch ( Err = enableMRouter() )")
init_fail = main_source.index("if (Err != 0)", init_at)
vif_setup = main_source.index("Err = addVIF(Dp);", init_at)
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
policy_test = (PACKAGE / "tests/igmpproxy_select_fd_policy.c").read_text()
header_source = patched_file("src/igmpproxy.h")
ifvc_source = patched_file("src/ifvc.c")
assert "int addVIF( struct IfDesc *Dp );" in header_source
assert "int rebuildIfVc( void );" in header_source
add_vif_at = mroute_source.index("int addVIF( struct IfDesc *IfDp )")
vif_capacity = mroute_source.index("igmpproxy_vif_slot_index(", add_vif_at)
vif_capacity_fail = mroute_source.index("return ENOMEM;", vif_capacity)
vif_kernel_add = mroute_source.index("setsockopt(MRouterFD, IPPROTO_IP, MRT_ADD_VIF", vif_capacity_fail)
vif_index_publish = mroute_source.index("IfDp->index = (unsigned int)vif_index;", vif_kernel_add)
assert add_vif_at < vif_capacity < vif_capacity_fail < vif_kernel_add < vif_index_publish
assert "return err;" in mroute_source[vif_kernel_add:vif_index_publish]
assert "Err = addVIF(Dp);" in main_source
assert "if (Err != 0)" in main_source
assert "if (config->rescanVif && rebuildIfVc() != 0)" in main_source
assert "int rebuildIfVc ()" in ifvc_source
assert "err = addVIF(Dp);" in ifvc_source
assert "close(Sock);" in ifvc_source
assert "return err;" in ifvc_source
assert "igmpproxy_vif_slot_index(4U, 4U) == -1" in policy_test
assert "IGMPproxy select descriptor and VIF slot boundary policy: PASS" in policy_test
print("IGMPproxy select-fd, VIF capacity and fail-closed lifecycle source contract: PASS")
