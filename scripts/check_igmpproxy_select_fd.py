#!/usr/bin/env python3
"""Check the pinned IGMPproxy 0.3 patch's descriptor and startup contracts."""
from pathlib import Path
import re
ROOT = Path(__file__).resolve().parents[1]
PACKAGE = ROOT / "trunk/user/igmpproxy"
HEADER = PACKAGE / "src/igmpproxy_select_fd_policy.h"
PATCH = PACKAGE / "patches/100-select-fd-and-mroute-init.patch"
PATCH_IFCONF = PACKAGE / "patches/101-fail-closed-ifconf-inventory.patch"
PATCH_CAPACITY = PACKAGE / "patches/102-ifdesc-capacity-and-oom.patch"
PATCH_IOCTL = PACKAGE / "patches/103-fail-closed-interface-detail-ioctls.patch"
MAKEFILE = PACKAGE / "Makefile"
patch_text = PATCH.read_text(encoding="utf-8")
patch_ifconf_text = PATCH_IFCONF.read_text(encoding="utf-8")
patch_capacity_text = PATCH_CAPACITY.read_text(encoding="utf-8")
patch_ioctl_text = PATCH_IOCTL.read_text(encoding="utf-8")
def assert_patch_hunk_counts(patch):
    """Reject truncated or miscounted unified-diff hunks before application."""
    lines = patch.splitlines()
    for index, line in enumerate(lines):
        if not line.startswith("@@"):
            continue
        match = re.match(r"^@@ -\d+(?:,(\d+))? \+\d+(?:,(\d+))? @@", line)
        assert match, f"invalid patch hunk header at line {index + 1}"
        old_remaining = int(match.group(1) or 1)
        new_remaining = int(match.group(2) or 1)
        cursor = index + 1
        while old_remaining or new_remaining:
            assert cursor < len(lines), f"truncated patch hunk at line {index + 1}"
            item = lines[cursor]
            assert not item.startswith(("@@", "--- ", "+++ ")), (
                f"patch hunk at line {index + 1} ended early at line {cursor + 1}"
            )
            if item.startswith(" "):
                old_remaining -= 1
                new_remaining -= 1
            elif item.startswith("+"):
                new_remaining -= 1
            elif item.startswith("-"):
                old_remaining -= 1
            elif item.startswith("\\ No newline at end of file"):
                pass
            else:
                raise AssertionError(f"invalid patch line at line {cursor + 1}: {item!r}")
            assert old_remaining >= 0 and new_remaining >= 0, (
                f"patch hunk line count overrun at line {cursor + 1}"
            )
            cursor += 1


assert_patch_hunk_counts(patch_ioctl_text)
header_text = HEADER.read_text(encoding="utf-8")
makefile_text = MAKEFILE.read_text(encoding="utf-8")
policy_test = (PACKAGE / "tests/igmpproxy_select_fd_policy.c").read_text()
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
assert "igmpproxy_ifconf_length_is_valid(int returned_length, size_t buffer_size)" in header_text
assert "return returned_length >= 0 && (size_t)returned_length < buffer_size;" in header_text
assert "assert(!igmpproxy_ifconf_length_is_valid(-1, 256U));" in policy_test
assert "assert(igmpproxy_ifconf_length_is_valid(0, 256U));" in policy_test
assert "assert(!igmpproxy_ifconf_length_is_valid(256, 256U));" in policy_test
assert "IGMPproxy interface inventory length boundary policy: PASS" in policy_test
assert "igmpproxy_ifdesc_slot_is_valid(size_t used_slots, size_t slot_capacity)" in header_text
assert "return used_slots < slot_capacity;" in header_text
assert "assert(igmpproxy_ifdesc_slot_is_valid(3U, 4U));" in policy_test
assert "assert(!igmpproxy_ifdesc_slot_is_valid(4U, 4U));" in policy_test
assert "IGMPproxy interface descriptor capacity policy: PASS" in policy_test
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

# The follow-up patch treats SIOCGIFCONF as an untrusted inventory boundary.
# Both startup and rescan must check ioctl status and reject full/invalid spans
# before computing IfEp or mutating VIF state.
assert "int buildIfVc( void );" in patch_ifconf_text
header_patch = patch_ifconf_text.split("--- a/src/igmpproxy.h\n+++ b/src/igmpproxy.h\n", 1)[1].split("--- a/src/ifvc.c", 1)[0]
assert "-void buildIfVc( void );\n+int buildIfVc( void );" in header_patch
assert header_patch.count("-void buildIfVc( void );") == 1
assert header_patch.count("+int buildIfVc( void );") == 1
assert "Err = buildIfVc();" in patch_ifconf_text
assert "Unable to enumerate network interfaces" in patch_ifconf_text
rebuild_ifvc = patch_ifconf_text.split("--- a/src/ifvc.c", 1)[1]
rebuild_ioctl = rebuild_ifvc.index('ioctl( Sock, SIOCGIFCONF, &IoCtlReq ) < 0')
rebuild_failure = rebuild_ifvc.index("close(Sock);", rebuild_ioctl)
rebuild_return = rebuild_ifvc.index("return err;", rebuild_failure)
rebuild_length = rebuild_ifvc.index("igmpproxy_ifconf_length_is_valid", rebuild_ioctl)
rebuild_lost = rebuild_ifvc.index("Dp->state = IF_STATE_LOST;", rebuild_length)
rebuild_end = rebuild_ifvc.index("IfEp = (void *)((char *)IfVc + IoCtlReq.ifc_len);", rebuild_lost)
assert rebuild_ioctl < rebuild_failure < rebuild_return < rebuild_length < rebuild_lost < rebuild_end
build_start = rebuild_ifvc.index("int buildIfVc(void)")
build_socket = rebuild_ifvc.index("socket( AF_INET, SOCK_DGRAM, 0 )", build_start)
build_socket_error = rebuild_ifvc.index("return err;", build_socket)
build_ioctl = rebuild_ifvc.index("ioctl( Sock, SIOCGIFCONF, &IoCtlReq ) < 0", build_socket_error)
build_close = rebuild_ifvc.index("close(Sock);", build_ioctl)
build_return = rebuild_ifvc.index("return err;", build_close)
build_length = rebuild_ifvc.index("igmpproxy_ifconf_length_is_valid", build_ioctl)
build_end = rebuild_ifvc.index("IfEp = (void *)((char *)IfVc + IoCtlReq.ifc_len);", build_length)
assert build_socket < build_socket_error < build_ioctl < build_close < build_return < build_length < build_end
assert "return 0;" in rebuild_ifvc[build_end:]
assert "igmpproxy_ioctl_error_code(int result, int saved_errno)" in header_text
assert "return saved_errno > 0 ? saved_errno : EIO;" in header_text
assert "assert(igmpproxy_ioctl_error_code(0, EACCES) == 0);" in policy_test
assert "assert(igmpproxy_ioctl_error_code(-1, EACCES) == EACCES);" in policy_test
assert "assert(igmpproxy_ioctl_error_code(-1, 0) == EIO);" in policy_test
assert "IGMPproxy interface ioctl failure policy: PASS" in policy_test

# Fail closed on every interface-detail ioctl before consuming its output.
ioctl_patch = patch_ioctl_text.split("--- a/src/ifvc.c", 1)[1]
for function_name in ("int rebuildIfVc ()", "int buildIfVc(void)"):
    function_body = ioctl_patch.split(function_name, 1)[1]
    if function_name == "int rebuildIfVc ()":
        function_body = function_body.split("int buildIfVc(void)", 1)[0]
    assert function_body.count("ioctl_result = ioctl(") == 3
    assert function_body.count("igmpproxy_ioctl_error_code(ioctl_result, errno)") == 3
    for request, output_use in (
        ("SIOCGIFNETMASK", "mask = s_addr_from_sockaddr(&"),
        ("SIOCGIFFLAGS", "->Flags = IfReq.ifr_flags;"),
        ("SIOCGIFDSTADDR", "addr = s_addr_from_sockaddr(&IfReq.ifr_dstaddr);"),
    ):
        call = function_body.index("ioctl_result = ioctl(Sock, " + request)
        status = function_body.index("err = igmpproxy_ioctl_error_code(ioctl_result, errno);", call)
        failure = function_body.index("if (err != 0)", status)
        close = function_body.index("close(Sock);", failure)
        returned = function_body.index("return err;", close)
        consumed = function_body.index(output_use, returned)
        assert call < status < failure < close < returned < consumed, request
main_call = patch_ifconf_text.index("Err = buildIfVc();")
main_fail = patch_ifconf_text.index("return 0;", main_call)
main_configure = patch_ifconf_text.index("configureVifs();", main_call)
assert main_call < main_fail < main_configure

# Bound both initial enumeration and rescan before writing a new IfDesc, and
# fail with ENOMEM before dereferencing either newly allocated subnet node.
capacity_ifvc = patch_capacity_text.split("--- a/src/ifvc.c", 1)[1]
rebuild_capacity = capacity_ifvc.index("igmpproxy_ifdesc_slot_is_valid")
rebuild_full = capacity_ifvc.index("return ENOSPC;", rebuild_capacity)
rebuild_name = capacity_ifvc.index("strncpy( Dp->Name", rebuild_capacity)
assert rebuild_capacity < rebuild_full < rebuild_name
rebuild_alloc = capacity_ifvc.index("Dp->allowednets = (struct SubnetList *)malloc", rebuild_name)
rebuild_null = capacity_ifvc.index("if (Dp->allowednets == NULL)", rebuild_alloc)
rebuild_close = capacity_ifvc.index("close(Sock);", rebuild_null)
rebuild_oom = capacity_ifvc.index("return ENOMEM;", rebuild_close)
rebuild_deref = capacity_ifvc.index("Dp->allowednets->next", rebuild_null)
assert rebuild_alloc < rebuild_null < rebuild_close < rebuild_oom < rebuild_deref
build_loop = capacity_ifvc.index("for ( IfPt = IfVc; IfPt < IfEp; IfPt = IfNext )")
build_capacity = capacity_ifvc.index("igmpproxy_ifdesc_slot_is_valid", build_loop)
build_full = capacity_ifvc.index("return ENOSPC;", build_capacity)
build_next = capacity_ifvc.index("IfNext = (struct ifreq *)", build_capacity)
assert build_loop < build_capacity < build_full < build_next
build_alloc = capacity_ifvc.index("IfDescEp->allowednets = (struct SubnetList *)malloc", build_next)
build_null = capacity_ifvc.index("if (IfDescEp->allowednets == NULL)", build_alloc)
build_close = capacity_ifvc.index("close(Sock);", build_null)
build_oom = capacity_ifvc.index("return ENOMEM;", build_close)
build_deref = capacity_ifvc.index("IfDescEp->allowednets->next", build_null)
assert build_alloc < build_null < build_close < build_oom < build_deref
