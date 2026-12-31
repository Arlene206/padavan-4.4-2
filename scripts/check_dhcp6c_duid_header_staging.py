#!/usr/bin/env python3
"""Guard the RC and BusyBox DHCPv6 DUID shared-header include contracts."""

from pathlib import Path
import shutil
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]


def require(condition, message):
    if not condition:
        raise SystemExit("DHCPv6 DUID staged-header contract: FAIL: " + message)


def read(relative):
    path = ROOT / relative
    require(path.is_file(), "missing required input: " + relative)
    return path.read_text(encoding="utf-8")


rc_source = read("trunk/user/rc/src/net_wan6.c")
shared_header = ROOT / "trunk/user/shared/src/dhcp6c_duid_file_policy.h"
shared_hwid_header = ROOT / "trunk/user/shared/src/dhcp6c_duid_hwid_policy.h"
shared_duid_type_header = ROOT / "trunk/user/shared/src/dhcp6c_duid_type_policy.h"
busybox_cli_source = read("trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcp6c.c")
duid_type_test = read("trunk/user/shared/src/tests/dhcp6c_duid_type_policy.c")
shared_make = read("trunk/user/shared/src/Makefile")
shared_package = read("trunk/user/shared/Makefile")
rc_package = read("trunk/user/rc/Makefile")
user_make = read("trunk/user/Makefile")
busybox_make = read("trunk/user/busybox/Makefile")
busybox_source = read(
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcp6c_common.c"
)
duid_test = read("trunk/user/shared/src/tests/dhcp6c_duid_file_policy.c")
package_make = read("trunk/include/package.mk")
workflow = read(".github/workflows/xy-c1-firmware-validation.yml")

require(rc_source.count("#include <dhcp6c_duid_file_policy.h>") == 1,
        "net_wan6.c must include the public DUID policy header by staged name")
require("../../shared/src/dhcp6c_duid_file_policy.h" not in rc_source,
        "source-tree-relative shared header lookup is invalid in staged RC builds")
require(shared_header.is_file(), "canonical DHCPv6 DUID policy header is missing")
require("HEADERS := $(shell ls *.h)" in shared_make and
        "$(INSTALL) -d $(DESTDIR)/include/shared" in shared_make and
        "$(INSTALL) -m 644 $(HEADERS) $(DESTDIR)/include/shared" in shared_make,
        "shared package must install root-level headers under include/shared")
require("$(STAGING_DIR)/include/shared" in rc_package and
        "$(eval $(call BuildPackage,rc))" in rc_package,
        "RC package must compile against the staged shared-header directory")
require("$(eval $(call BuildPackage,shared))" in shared_package,
        "shared package registration is missing")

shared_order = user_make.find("+= shared")
rc_order = user_make.find("+= rc")
require(shared_order >= 0 and rc_order >= 0 and shared_order < rc_order,
        "shared package must be built before RC")

# BusyBox is ordered before shared, so it intentionally consumes the canonical
# source-tree header. The initial package build receives MAKE_VARS, but its
# custom romfs re-entry must propagate them explicitly as well.
busybox_order = user_make.find("+= busybox")
require(busybox_order >= 0 and shared_order > busybox_order,
        "BusyBox source-header lookup must not assume shared is staged first")
require('#include "dhcp6c_duid_file_policy.h"' in busybox_source,
        "BusyBox DHCPv6 source must include the shared DUID file policy header")
require('#include "dhcp6c_duid_hwid_policy.h"' in busybox_source,
        "BusyBox DHCPv6 source must include the shared DUID hardware-identity policy header")
require('#include "dhcp6c_duid_type_policy.h"' in busybox_cli_source,
        "BusyBox DHCPv6 CLI must include the shared DUID type policy header")
require(shared_duid_type_header.is_file(),
        "canonical DHCPv6 DUID type policy header is missing")
require("dhcp6c_duid_type_parse(str_D, &G.duid_type)" in busybox_cli_source and
        'bb_error_msg_and_die("invalid DUID type (expected LL or LLT)")' in busybox_cli_source,
        "explicit -D values outside LL/LLT must fail instead of selecting the default")
for test_name in (
    "test_duid_type_parse_accepts_only_ll_and_llt",
    "test_duid_type_parse_rejects_invalid_values",
):
    require(test_name in duid_type_test and test_name + "();" in duid_type_test,
            "missing DUID type argument regression: " + test_name)
require("dhcp6c_duid_hwid_status(hwlen, errno)" in busybox_source,
        "empty or failed hardware identity discovery must block DUID publication")
gethwid_start = busybox_source.index("static ssize_t gethwid(")
gethwid_end = busybox_source.index("\nint get_duid(", gethwid_start)
gethwid = busybox_source[gethwid_start:gethwid_end]
probe_loop = gethwid.split("/* search for acceptable hwaddr */", 1)[1].split(
    "if (l > 0)", 1
)[0]
require("int probe_errno = 0;" in gethwid,
        "hardware-address scan must start with no inherited probe error")
probe_loop_compact = "".join(probe_loop.split())
require(probe_loop_compact.index("probe_retries=0;") <
        probe_loop_compact.index("errno=0;") <
        probe_loop_compact.index("ioctl(skfd,SIOCGIFHWADDR,ifr)") <
        probe_loop_compact.index("dhcp6c_duid_hwid_probe_should_retry(probe_status,&probe_retries)") <
        probe_loop_compact.index("dhcp6c_duid_hwid_probe_errno(probe_errno,probe_status)"),
        "each hardware-address probe must clear errno, retry only bounded EINTR and preserve its final error")
require("if (l == 0 && probe_errno > 0)" in gethwid and
        "saved_errno = probe_errno;" in gethwid,
        "hard interface-probe errors must survive only when no usable address is found")
hwid_test = read("trunk/user/shared/src/tests/dhcp6c_duid_hwid_policy.c")
for test_name in (
    "test_expected_interface_probe_misses_are_ignored",
    "test_first_hard_interface_probe_error_is_preserved",
    "test_errno_less_interface_probe_failure_becomes_eio",
    "test_interrupted_interface_probes_retry_with_a_bound",
    "test_only_interrupted_probes_are_retryable",
):
    require(test_name in hwid_test and test_name + "();" in hwid_test,
            "missing hardware-address probe regression: " + test_name)
hwid_policy_text = shared_hwid_header.read_text(encoding="utf-8")
require("dhcp6c_duid_hwid_probe_errno" in hwid_policy_text and
        "DHCP6C_DUID_HWID_MAX_RETRIES 4U" in hwid_policy_text and
        "probe_errno != EINTR" in hwid_policy_text,
        "shared hardware-identity header must expose errno and bounded EINTR retry policy")
require("dhcp6c_duid_writev_all(fd, iov, 2, writev)" in busybox_source,
        "BusyBox must retry bounded EINTR and complete partial DUID writes")
get_duid_start = busybox_source.index("int get_duid(")
get_duid_end = busybox_source.index(chr(10) + "void dhcp6_init_options", get_duid_start)
get_duid = busybox_source[get_duid_start:get_duid_end]
duid_cleanup = get_duid[get_duid.index("fail:"):]
require("errno = dhcp6c_duid_failure_errno(" in duid_cleanup,
        "DUID cleanup must restore the primary errno after close/unlink")
require("close_status = close(fd);" in duid_cleanup and
        "unlink_status = unlink(idfile);" in duid_cleanup,
        "DUID failure cleanup must capture close and unlink outcomes")
require("saved_errno = errno > 0 ? errno : EIO;" in duid_cleanup,
        "DUID failure cleanup must normalize missing primary errno to EIO")
require("cannot remove incomplete DUID file" in duid_cleanup,
        "DUID cleanup failure must not silently leave a partial identity file")
duid_create_start = get_duid.index("fd = dhcp6c_duid_open_create(idfile);")
duid_create_end = get_duid.index("duid_file_created = 1;", duid_create_start)
duid_create_failure = get_duid[duid_create_start:duid_create_end]
require("dhcp6c_duid_create_failure_errno(errno)" in duid_create_failure and
        "bb_perror_msg(" in duid_create_failure and "goto fail;" in duid_create_failure,
        "failure to persist a generated DUID must fail closed")
require("return 0;" not in duid_create_failure,
        "an ephemeral DUID must not be used when persistent storage failed")
require("dhcp6c_duid_create_failure_errno(ENOSPC) == ENOSPC" in duid_test and
        "dhcp6c_duid_create_failure_errno(EEXIST) == EEXIST" in duid_test and
        "dhcp6c_duid_create_failure_errno(0) == EIO" in duid_test,
        "DUID creation failure errno policy must be regression tested")
require("dhcp6c_duid_failure_errno(ENOSPC, -1, EIO, -1, EACCES) == ENOSPC" in duid_test and
        "dhcp6c_duid_failure_errno(0, -1, EIO, -1, EACCES) == EIO" in duid_test and
        "dhcp6c_duid_failure_errno(0, 0, 0, -1, EACCES) == EACCES" in duid_test,
        "DUID cleanup errno precedence must have regression coverage")
require("DHCP6C_DUID_WRITEV_MAX_EINTR_RETRIES 8U" in
        shared_header.read_text(encoding="utf-8"),
        "shared DUID writer must bound consecutive EINTR retries")
for test_name in (
    "test_duid_writev_all_partial_progress_and_bounded_eintr",
    "test_duid_writev_all_stops_after_eintr_budget",
    "test_duid_writev_all_preserves_hard_error_and_rejects_zero_progress",
    "test_duid_writev_all_rejects_unsupported_vector_count",
):
    require(test_name in duid_test and test_name + "();" in duid_test,
            "missing DUID writev regression: " + test_name)
require("#include <dhcp6c_duid_file_policy.h>" in rc_source and
        "dhcp6c_duid_file_write_status(" in shared_header.read_text(encoding="utf-8"),
        "RC DUID writer must use the shared DUID write-status policy")
duid_write_start = rc_source.index("duid_write_status = 0;")
duid_write_end = rc_source.index("if (duid_error != 0) {", duid_write_start)
duid_writer = rc_source[duid_write_start:duid_write_end]
require(duid_writer.count("fwrite(") == 3,
        "DUID serialization must write exactly the three DUID-LL chunks")
require(duid_writer.count("if (duid_write_status == 0)") == 2,
        "later DUID chunks must be skipped after the first write failure")
require(duid_writer.index("duid_write_errno = errno ? errno : EIO;") <
        duid_writer.index("fwrite(&duid3") <
        duid_writer.rindex("fwrite(&ea"),
        "DUID serialization must preserve the first write errno and ordered chunks")
require(duid_writer.index("duid_close_status = fclose(fp);") <
        duid_writer.index("dhcp6c_duid_file_write_status("),
        "DUID close status must be combined after preserving write status")
require("duid_done" not in duid_writer,
        "DUID write failures must not be collapsed into generic EIO")
require("EXTRA_CFLAGS += -I$(ROOTDIR)/user/shared/src" in busybox_make,
        "BusyBox must expose the canonical shared source-header directory")
romfs_recipe = busybox_make.split("romfs:", 1)[1]
make_vars_pos = romfs_recipe.find("$(MAKE_VARS)")
make_cmd_pos = romfs_recipe.find("$(MAKE) -C $(PKG_BUILD_DIR)")
require(make_vars_pos >= 0 and make_cmd_pos > make_vars_pos,
        "BusyBox ROMFS recursive Kbuild must propagate MAKE_VARS before make")
require('CFLAGS="$(TARGET_CFLAGS) $(EXTRA_CFLAGS) $(TARGET_CPPFLAGS) $(EXTRA_CPPFLAGS)"'
        in package_make,
        "package MAKE_VARS must pass EXTRA_CFLAGS as CFLAGS")

required_paths = (
    "trunk/user/rc/src/net_wan6.c",
    "trunk/user/rc/Makefile",
    "trunk/user/shared/src/Makefile",
    "trunk/user/busybox/Makefile",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcp6c_common.c",
    "trunk/user/shared/src/dhcp6c_duid_hwid_policy.h",
    "trunk/user/shared/src/dhcp6c_duid_type_policy.h",
    "trunk/user/shared/src/tests/dhcp6c_duid_hwid_policy.c",
    "trunk/user/shared/src/tests/dhcp6c_duid_type_policy.c",
    "trunk/user/shared/src/tests/dhcp6c_duid_file_policy.c",
    "scripts/check_dhcp6c_duid_header_staging.py",
)
for path in required_paths:
    require(workflow.count(f'      - "{path}"') == 1,
            "XY-C1 push filter must include exactly one entry for " + path)
require("on:\n  push:\n" in workflow and "workflow_dispatch:" in workflow,
        "XY-C1 workflow must retain push and manual validation triggers")
require("pull_request:" not in workflow,
        "XY-C1 workflow must remain push-only")

check_step = ("      - name: Verify DHCPv6 DUID staged-header contract\n"
              "        run: python3 scripts/check_dhcp6c_duid_header_staging.py")
build_step = "      - name: Build XY-C1\n"
require(check_step in workflow and workflow.index(check_step) < workflow.index(build_step),
        "DUID/BusyBox regression must run before the target firmware build")

compiler = shutil.which("cc")
require(compiler is not None, "host C compiler 'cc' is unavailable")

with tempfile.TemporaryDirectory(prefix="dhcp6c-duid-stage-") as directory:
    stage_include = Path(directory) / "stage" / "include" / "shared"
    stage_include.mkdir(parents=True)
    shutil.copy2(shared_header, stage_include / "dhcp6c_duid_file_policy.h")
    shutil.copy2(shared_hwid_header, stage_include / "dhcp6c_duid_hwid_policy.h")
    shutil.copy2(shared_duid_type_header, stage_include / "dhcp6c_duid_type_policy.h")

    staged_probe = Path(directory) / "rc_dhcp6c_duid_stage_probe.c"
    staged_probe.write_text(
        """#include <dhcp6c_duid_file_policy.h>
#include <dhcp6c_duid_hwid_policy.h>
#include <dhcp6c_duid_type_policy.h>
int rc_dhcp6c_duid_stage_probe(const char *path)
{
    int fd = dhcp6c_duid_open_existing(path);
    int duid_type = 0;
    if (fd >= 0)
        close(fd);
    if (dhcp6c_duid_type_parse("LL", &duid_type) != 0 || duid_type != 3)
        return -1;
    return dhcp6c_duid_hwid_status(0, 0);
}
""",
        encoding="utf-8",
    )
    subprocess.run(
        [compiler, "-std=gnu89", "-Wall", "-Wextra", "-Werror",
         "-fsyntax-only", "-I" + str(stage_include), str(staged_probe)],
        check=True,
    )

    busybox_probe = Path(directory) / "busybox_dhcp6c_duid_source_probe.c"
    busybox_probe.write_text(
        """#include "dhcp6c_duid_file_policy.h"
#include "dhcp6c_duid_hwid_policy.h"
#include "dhcp6c_duid_type_policy.h"
int busybox_dhcp6c_duid_source_probe(const char *path)
{
    int fd = dhcp6c_duid_open_existing(path);
    int duid_type = 0;
    if (fd >= 0)
        close(fd);
    if (dhcp6c_duid_type_parse("LLT", &duid_type) != 0 || duid_type != 1)
        return -1;
    return dhcp6c_duid_hwid_status(0, 0);
}
""",
        encoding="utf-8",
    )
    subprocess.run(
        [compiler, "-std=gnu89", "-Wall", "-Wextra", "-Werror",
         "-fsyntax-only", "-I" + str(shared_header.parent), str(busybox_probe)],
        check=True,
    )

print("DHCPv6 DUID public header compiles through staged include/shared: PASS")
print("RC package shared include path and shared-before-RC build order: PASS")
print("BusyBox DUID header compiles through source include path: PASS")
print("BusyBox DUID type argument parser and invalid-value rejection contract: PASS")
print("BusyBox ROMFS Makefile propagates MAKE_VARS/CFLAGS: PASS")
print("XY-C1 source and push-filter coverage: PASS")
