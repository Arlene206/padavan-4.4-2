#!/usr/bin/env python3
"""Check PID 1 gates router startup on required boot environment setup."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
init = (root / "trunk/user/rc/src/init.c").read_text()
signal_policy = (root / "trunk/user/rc/src/pid1_signal_policy.h").read_text()
signal_test = (root / "trunk/user/rc/src/tests/pid1_signal_policy.c").read_text()
sync_wait_policy = (root / "trunk/user/rc/src/pid1_sync_child_wait_policy.h").read_text()
sync_wait_test = (root / "trunk/user/rc/src/tests/pid1_sync_child_wait_policy.c").read_text()
console_policy = (root / "trunk/user/rc/src/pid1_console_policy.h").read_text()
console_test = (root / "trunk/user/rc/src/tests/pid1_console_policy.c").read_text()
net = (root / "trunk/user/rc/src/net.c").read_text()
net6 = (root / "trunk/user/rc/src/net6.c").read_text()
net_lan = (root / "trunk/user/rc/src/net_lan.c").read_text()
wan_nvram_policy = (root / "trunk/user/rc/src/wan_nvram_status_policy.h").read_text()
wan_nvram_test = (root / "trunk/user/rc/src/tests/wan_nvram_status_policy.c").read_text()
rc_header = (root / "trunk/user/rc/src/rc.h").read_text()
service_start_status_test = (root / "trunk/user/rc/src/tests/service_start_status.c").read_text()
storage_optware_start_test = (root / "trunk/user/rc/src/tests/storage_optware_start_policy.c").read_text()
storage_optware_revoke_test = (root / "trunk/user/rc/src/tests/storage_optware_revoke_policy.c").read_text()
bridge_policy_test = (root / "trunk/user/rc/src/tests/bridge_init_policy.c").read_text()
tcp_policy = (root / "trunk/user/rc/src/tcp_tweaks_policy.h").read_text()
tcp_test = (root / "trunk/user/rc/src/tests/tcp_tweaks_policy.c").read_text()
gai_policy = (root / "trunk/user/rc/src/libc_gai_policy.h").read_text()
gai_test = (root / "trunk/user/rc/src/tests/libc_gai_policy.c").read_text()
rc = (root / "trunk/user/rc/src/rc.c").read_text()
common_ex = (root / "trunk/user/rc/src/common_ex.c").read_text()
services_ex = (root / "trunk/user/rc/src/services_ex.c").read_text()
file_presence_policy = (root / "trunk/user/rc/src/file_presence_policy.h").read_text()
file_presence_test = (root / "trunk/user/rc/src/tests/file_presence_policy.c").read_text()
router_mode_policy = (root / "trunk/user/rc/src/router_mode_nvram_policy.h").read_text()
router_mode_test = (root / "trunk/user/rc/src/tests/router_mode_nvram_policy.c").read_text()
legacy_migration_policy = (root / "trunk/user/rc/src/rc_nvram_legacy_migration_policy.h").read_text()
legacy_migration_test = (root / "trunk/user/rc/src/tests/rc_nvram_legacy_migration_policy.c").read_text()
result_policy = (root / "trunk/user/rc/src/init_router_result_policy.h").read_text()
result_test = (root / "trunk/user/rc/src/tests/init_router_result_policy.c").read_text()
script = (root / "trunk/user/scripts/files/sbin/dev_init.sh").read_text()
file_lock_source = (root / "trunk/user/shared/src/bin_sem_asus.c").read_text()
file_lock_directory_policy = (root / "trunk/user/shared/src/file_lock_directory_policy.h").read_text()
storage_operation_lock = (root / "trunk/user/rc/src/storage_operation_lock.h").read_text()
mtd_storage_script = (root / "trunk/user/scripts/files/sbin/mtd_storage.sh").read_text()
rwfs2ubi_script = (root / "trunk/user/scripts/files/sbin/rwfs2ubi.sh").read_text()
copyscripts = (root / "trunk/user/scripts/files/usr/bin/copyscripts.sh").read_text()
workflow = (root / ".github/workflows/process-lifecycle-regression.yml").read_text()
mdev_workflow = (root / ".github/workflows/init-mdev-security.yml").read_text()
xy_workflow = (root / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
retry_policy = (root / "trunk/user/rc/src/init_mdev_retry_policy.h").read_text()
retry_test = (root / "trunk/user/rc/src/tests/init_mdev_retry_policy.c").read_text()
clock_policy = (root / "trunk/user/rc/src/pid1_clock_policy.h").read_text()
clock_test = (root / "trunk/user/rc/src/tests/pid1_clock_policy.c").read_text()
boot_device_policy = (root / "trunk/user/rc/src/boot_device_node_policy.h").read_text()
boot_device_test = (root / "trunk/user/rc/src/tests/boot_device_node_policy.c").read_text()
mdev_config_policy = (root / "trunk/user/rc/src/init_mdev_config_file.h").read_text()
mdev_config_test = (root / "trunk/user/rc/src/tests/init_mdev_config_file.c").read_text()
shell_test = (root / "trunk/user/scripts/tests/dev_init_boot_policy.sh").read_text()


def shell_function(name):
    start = script.index(name + "()")
    brace = script.index("{", start)
    depth = 0
    for index in range(brace, len(script)):
        if script[index] == "{":
            depth += 1
        elif script[index] == "}":
            depth -= 1
            if depth == 0:
                return script[start:index + 1]
    raise AssertionError("unterminated shell function: " + name)


def c_function(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start:index + 1]
    raise AssertionError("unterminated C function: " + signature)


def has_discarded_int_call(source, function_name):
    """Detect an integer-returning C call used as a statement, not a value."""
    # Mask comments and literals before searching so explanatory mentions and
    # quoted diagnostics cannot become false call sites.
    code = list(source)
    state = "code"
    quote = ""
    index = 0
    while index < len(source):
        char = source[index]
        nxt = source[index + 1] if index + 1 < len(source) else ""
        if state == "code":
            if char == "/" and nxt == "*":
                code[index] = code[index + 1] = " "
                state = "block"
                index += 2
                continue
            if char == "/" and nxt == "/":
                code[index] = code[index + 1] = " "
                state = "line"
                index += 2
                continue
            if char in ('"', "'"):
                quote = char
                code[index] = " "
                state = "literal"
        elif state == "block":
            if char == "*" and nxt == "/":
                code[index] = code[index + 1] = " "
                state = "code"
                index += 2
                continue
            if char != "\n":
                code[index] = " "
        elif state == "line":
            if char == "\n":
                state = "code"
            else:
                code[index] = " "
        elif state == "literal":
            if char == "\\":
                code[index] = " "
                if index + 1 < len(source) and source[index + 1] != "\n":
                    code[index + 1] = " "
                    index += 1
            elif char == quote:
                code[index] = " "
                state = "code"
            elif char != "\n":
                code[index] = " "
        index += 1

    code = "".join(code)
    pattern = re.compile(r"\b" + re.escape(function_name) + r"\s*\(")
    for match in pattern.finditer(code):
        opening = code.find("(", match.start(), match.end())
        depth = 0
        closing = -1
        for index in range(opening, len(code)):
            if code[index] == "(":
                depth += 1
            elif code[index] == ")":
                depth -= 1
                if depth == 0:
                    closing = index
                    break
        if closing < 0 or code[closing + 1:].lstrip()[:1] != ";":
            continue

        boundary = max(code.rfind(token, 0, match.start())
                       for token in (";", "{", "}"))
        prefix = code[boundary + 1:match.start()].strip()
        if prefix in ("", "(void)") or re.fullmatch(
                r"(?:if|else\s+if|while|for)\s*\(.*\)|else|do|"
                r"case\b.*:|default:",
                prefix, flags=re.S):
            return True
    return False

mount_policy = shell_function("required_mount")
dir_policy = shell_function("required_dir")
assert 'mount "$@"' in mount_policy and "return 1" in mount_policy
assert 'mkdir -p "$@"' in dir_policy and 'chmod "$dir_mode" "$@"' in dir_policy
assert dir_policy.count("return 1") == 2

assert ((root / "trunk/user/scripts/files/sbin/dev_init.sh").stat().st_mode & 0o111) == 0o111, (
    "PID 1 device initialization script must remain executable"
)
normalized = [" ".join(line.split()) for line in script.splitlines()]
assert normalized[:5] == [
    "#!/bin/sh",
    "",
    "# PID 1 enters device initialization before publishing the router's normal PATH.",
    "PATH=/sbin:/bin:/usr/sbin:/usr/bin",
    "export PATH",
], "dev_init must establish a trusted command PATH before using external tools"
required_mounts = (
    "required_mount -t proc proc /proc || exit 1",
    "required_mount -t sysfs sysfs /sys || exit 1",
    "required_mount -t tmpfs tmpfs /dev -o size=8K,mode=0755 || exit 1",
    "required_mount -t tmpfs tmpfs /etc -o size=$size_etc,noatime,mode=0755 || exit 1",
    "required_mount -t tmpfs tmpfs /home -o size=1M,mode=0755 || exit 1",
    "required_mount -t tmpfs tmpfs /media -o size=8K,mode=0755 || exit 1",
    "required_mount -t tmpfs tmpfs /mnt -o size=8K,mode=0755 || exit 1",
    "required_mount -t tmpfs tmpfs /tmp -o size=$size_tmp || exit 1",
    "required_mount -t tmpfs tmpfs /var -o size=$size_var,mode=0755 || exit 1",
    "required_mount -t devpts devpts /dev/pts || exit 1",
)
for command in required_mounts:
    assert command in normalized, "missing required mount guard: " + command

home_mount = normalized.index("required_mount -t tmpfs tmpfs /home -o size=1M,mode=0755 || exit 1")
mnt_mount = normalized.index("required_mount -t tmpfs tmpfs /mnt -o size=8K,mode=0755 || exit 1")
mdev_scan = normalized.index("mdev -s || exit 1")
assert home_mount < mdev_scan, (
    "/home must be a root-managed namespace before mdev coldplug"
)
assert mnt_mount < mdev_scan, (
    "/mnt must remain a root-managed mount-point namespace"
)

assert "required_dir 1777 /var/tmp || exit 1" in normalized, (
    "/var/tmp must be created and chmodded sticky, with failure propagated"
)
assert "mkdir -p -m 777 /var/tmp" not in normalized, (
    "non-sticky world-writable /var/tmp permits users to remove each other's temporary files"
)

var_run_guard = normalized.index("required_dir 777 /var/run || exit 1")
var_lock_guard = normalized.index("required_dir 1777 /var/lock || exit 1")
storage_lock_provision = normalized.index(
    "required_lock_file /var/lock/storage.lock || exit 1")
adguardhome_lock_dir_provision = normalized.index(
    "required_dir 700 /var/lock/adguardhome || exit 1")
rwfs2ubi_lock_dir_provision = normalized.index(
    "required_dir 700 /var/lock/rwfs2ubi || exit 1")
var_mount = normalized.index(
    "required_mount -t tmpfs tmpfs /var -o size=$size_var,mode=0755 || exit 1"
)
tmp_guard = normalized.index("required_dir 1777 /tmp || exit 1")
dhcp_route_state_provision = normalized.index(
    "required_dir 700 /tmp/.dhcp-route-ownership || exit 1"
)
watchdog_lock_provision = normalized.index(
    "required_lock_file /tmp/watchdog.lock || exit 1")
samba_lock_provision = normalized.index(
    "required_lock_file /tmp/samba-config.lock || exit 1")
detect_wan_lock_provision = normalized.index(
    "required_lock_file /tmp/detect_wan.lock || exit 1")
detect_link_lock_provision = normalized.index(
    "required_lock_file /tmp/detect_link.lock || exit 1")
detect_internet_lock_provision = normalized.index(
    "required_lock_file /tmp/detect_internet.lock || exit 1")
httpd_private_dir_provision = normalized.index(
    "required_dir 700 /tmp/.httpd-private || exit 1")
dev_mount = normalized.index(
    "required_mount -t tmpfs tmpfs /dev -o size=8K,mode=0755 || exit 1"
)
mdev_scan = normalized.index("mdev -s || exit 1")
assert dev_mount < mdev_scan, (
    "/dev must be mounted without world-writable sticky permissions before mdev coldplug"
)
file_lock = c_function(file_lock_source, "file_lock(char *tag)")
file_lock_compact = " ".join(file_lock.split())
assert '#define BIN_SEM_LOCK_DIR "/var/lock"' in file_lock_source
assert '#define STORAGE_OPERATION_LOCK_TAG "storage"' in storage_operation_lock
assert "file_lock_directory_policy_validate(&lock_dir_status)" in file_lock
assert 'path_length = snprintf(fn, sizeof(fn), "%s/%s.lock", BIN_SEM_LOCK_DIR, tag);' in file_lock_compact
assert var_mount < var_run_guard < var_lock_guard < storage_lock_provision < adguardhome_lock_dir_provision < rwfs2ubi_lock_dir_provision < mdev_scan, (
    "storage, AdGuardHome and RWFS private lock namespaces must be root-provisioned before coldplug")
assert "operation_lock_dir=/var/lock/rwfs2ubi" in rwfs2ubi_script
assert "operation_lock_dir=/tmp/.rwfs2ubi" not in rwfs2ubi_script
assert tmp_guard < dhcp_route_state_provision < watchdog_lock_provision < mdev_scan, (
    "DHCP route ownership namespace must be root-provisioned before coldplug"
)
assert (tmp_guard < watchdog_lock_provision < samba_lock_provision
        < detect_wan_lock_provision < detect_link_lock_provision
        < detect_internet_lock_provision < httpd_private_dir_provision < mdev_scan), (
    "watchdog, Samba, WAN, link, Internet and MTD storage lock namespaces must be root-provisioned before device coldplug")
assert "mkdir -p -m 777 /var/lock" not in normalized
assert "required_lock_file /var/run/samba-config.lock || exit 1" not in normalized
assert "required_lock_file /var/run/watchdog.lock || exit 1" not in normalized
assert "required_lock_file /var/run/detect_wan.lock || exit 1" not in normalized
assert "required_lock_file /var/run/detect_link.lock || exit 1" not in normalized
assert "required_lock_file /var/run/detect_internet.lock || exit 1" not in normalized
assert "required_lock_file /var/run/.watchdog/watchdog.lock || exit 1" not in normalized
assert "mkdir -p -m 777 /var/run" not in normalized

for path in ("/tmp/rc_notification", "/tmp/rc_action_incomplete",
             "/tmp/.httpd-private"):
    assert any(line.endswith(path + " || exit 1") and
               line.startswith("required_dir 700 ")
               for line in normalized), "missing private directory guard: " + path
assert "required_dir 1777 /tmp || exit 1" in normalized
storage_load_policy = shell_function("required_storage_load")
assert "mtd_storage.sh load" in storage_load_policy
assert "if mtd_storage.sh load; then" in storage_load_policy
assert 'storage_load_status=$?' in storage_load_policy
assert 'case "$storage_load_status" in' in storage_load_policy
assert "2)" in storage_load_policy and "factory defaults will be generated" in storage_load_policy
assert "return 1" in storage_load_policy
assert "required_storage_load || exit 1" in normalized
storage_fill_policy = shell_function("required_storage_fill")
assert "mtd_storage.sh fill" in storage_fill_policy
assert "storage_fill_status=$?" in storage_fill_policy
assert 'return "$storage_fill_status"' in storage_fill_policy
assert "required_storage_fill || exit 1" in normalized
storage_load_call = normalized.index("required_storage_load || exit 1")
storage_fill_call = normalized.index("required_storage_fill || exit 1")
start_script_call = normalized.index("if [ -x /etc/storage/start_script.sh ] ; then")
assert storage_load_call < storage_fill_call < start_script_call, (
    "storage restore errors must block default generation and user startup scripts")

def mtd_shell_function(name):
    start = mtd_storage_script.index(name + "()")
    brace = mtd_storage_script.index("{", start)
    depth = 0
    for index in range(brace, len(mtd_storage_script)):
        if mtd_storage_script[index] == "{":
            depth += 1
        elif mtd_storage_script[index] == "}":
            depth -= 1
            if depth == 0:
                return mtd_storage_script[brace + 1:index]
    raise AssertionError("unterminated MTD shell function: " + name)

blank_storage = mtd_shell_function("func_mark_blank_storage")
assert blank_storage.index('rm -f "$tmp"') < blank_storage.index('rm -f "$hsh"') < blank_storage.index('rm -f "$slk"') < blank_storage.index("result=2")
mtd_load = mtd_shell_function("func_load")
assert mtd_load.count("func_mark_blank_storage") == 2
assert mtd_load.count("return 2") == 2
assert "func_mtd_partition_is_erased" in mtd_load
assert "return 1" in mtd_load
symlink_parent_policy = shell_function("required_symlink_parent_is_safe")
assert 'case "$symlink_target" in' in symlink_parent_policy
assert '[ -L "$symlink_current_parent" ]' in symlink_parent_policy
assert '[ ! -d "$symlink_current_parent" ]' in symlink_parent_policy
symlink_move_policy = shell_function("required_symlink_move")
assert 'command mv -fT "$1" "$2"' in symlink_move_policy
symlink_policy = shell_function("required_symlink")
for token in (
    'command mkdir "$symlink_candidate"',
    'command ln -s "$symlink_source" "$symlink_stage_link"',
    'required_symlink_move "$symlink_stage_link" "$symlink_target"',
    'command stat -c %i "$symlink_stage_link"',
    'command stat -c %i "$symlink_target"',
    '[ "$symlink_published_inode" != "$symlink_stage_inode" ]',
    '[ -d "$symlink_target" ] && [ ! -L "$symlink_target" ]',
    'command rmdir "$symlink_stage_dir"',
    'required symlink creation failed:',
):
    assert token in symlink_policy, token
assert "ln -sf" not in script, "PID 1 must not publish boot aliases with direct ln -sf"
for link_call in (
    "required_symlink /home/root /home/admin",
    "required_symlink /proc/mounts /etc/mtab",
    "required_symlink /etc_ro/ethertypes /etc/ethertypes",
    "required_symlink /etc_ro/protocols /etc/protocols",
    "required_symlink /etc_ro/services /etc/services",
    "required_symlink /etc_ro/shells /etc/shells",
    "required_symlink /etc_ro/profile /etc/profile",
    "required_symlink /etc_ro/e2fsck.conf /etc/e2fsck.conf",
    "required_symlink /etc_ro/ipkg.conf /etc/ipkg.conf",
):
    assert link_call in script, link_call
for case in (
    "hard-link alias changed during atomic symlink replacement",
    "atomic symlink replacement modified the previous symlink referent",
    "symlink parent validation followed a symlink directory",
    "failed symlink publication changed the existing target",
    "symlink publication accepted a destination-directory race",
):
    assert case in shell_test, case

lock_policy = shell_function("required_lock_file")
assert "( set -C; : > \"$lock_path\" )" in lock_policy
assert "umask 077" in lock_policy and "[ -L \"$lock_path\" ]" in lock_policy
assert "[ ! -f \"$lock_path\" ]" in lock_policy
lock_provision = normalized.index("required_lock_file /tmp/automount_mountpoint.lock || exit 1")
module_lock_provision = normalized.index("required_lock_file /tmp/automount_fs_module.lock || exit 1")
aliyundrive_lock_provision = normalized.index("required_lock_file /tmp/aliyundrive-webdav.lock || exit 1")
optware_lock_provision = normalized.index("required_lock_file /tmp/optware-lifecycle.lock || exit 1")
assert normalized.index("required_dir 1777 /tmp || exit 1") < lock_provision < module_lock_provision < normalized.index("mdev -s || exit 1")
assert module_lock_provision < aliyundrive_lock_provision < normalized.index("mdev -s || exit 1")
assert aliyundrive_lock_provision < optware_lock_provision < normalized.index("mdev -s || exit 1")
assert normalized.index("required_dir 1777 /tmp || exit 1") < lock_provision < normalized.index("mdev -s || exit 1")
assert "chmod 700 /tmp/rc_notification /tmp/rc_action_incomplete" not in script
mdev_config_link = normalized.index(
    "required_symlink /etc_ro/mdev.conf /etc/mdev.conf || exit 1")
mdev_scan = normalized.index("mdev -s || exit 1")
assert mdev_config_link < mdev_scan, (
    "the required mdev configuration link must be established before coldplug")
assert "mdev -s || exit 1" in normalized
assert script.rstrip().endswith("exit 0")
assert script.index("/etc/storage/start_script.sh") < script.rindex("exit 0")

fatal_shutdown = c_function(init, "handle_sig_fatal(int sig)")
assert "mtd_unlock_wait_status = system(\"/bin/mtd_write -r unlock mtd1\");" in fatal_shutdown
assert "if (mtd_unlock_status != 0)" in fatal_shutdown
mtd_helper_call = fatal_shutdown.index("mtd_unlock_wait_status = system(")
mtd_failure_log = fatal_shutdown.index("MTD unlock/reboot helper failed", mtd_helper_call)
mtd_reboot_fallback = fatal_shutdown.index("reboot(RB_AUTOBOOT);", mtd_failure_log)
assert mtd_helper_call < mtd_failure_log < mtd_reboot_fallback
assert fatal_shutdown.count("reboot(RB_AUTOBOOT);") == 2
assert re.search(r'(?m)^[ \t]*system\("/bin/mtd_write -r unlock mtd1"\);[ \t]*$', fatal_shutdown) is None

# Integer-returning PID 1 initialization helpers must never be used as
# statement-only calls: doing so silently drops a boot failure from the
# chronological status aggregation below.
for initializer in ("init_time", "init_nodes", "init_mdev", "init_sysctl"):
    assert not has_discarded_int_call(init, initializer), (
        "PID 1 initializer return value is discarded: " + initializer)

# Exercise both positive and negative shapes so a future scanner edit cannot
# turn this contract into a blanket search that rejects assigned results.
assert has_discarded_int_call("\n    init_time();\n", "init_time")
assert has_discarded_int_call("\n    if (ready) init_nodes(NULL);\n", "init_nodes")
assert not has_discarded_int_call("\n    status = init_mdev();\n", "init_mdev")
assert not has_discarded_int_call("\n    return init_sysctl();\n", "init_sysctl")
assert not has_discarded_int_call("/* init_time(); */\n", "init_time")
assert not has_discarded_int_call('const char *note = "init_nodes(NULL);";', "init_nodes")
assert has_discarded_int_call("if (ready) /* checked before boot */ init_nodes(NULL);", "init_nodes")
assert not has_discarded_int_call("if (init_nodes(NULL) == 0) ready = 1;", "init_nodes")

nodes = c_function(init, "init_nodes(int *optional_status)")
node_prepare = c_function(init, "init_optional_device_node(const char *path, dev_t device)")
node_recorder = c_function(init, "init_nodes_record_optional_status(int first_status, const char *path,")
loop = c_function(init, "init_main_loop(void)")
loop_compact = " ".join(loop.split())
loop_minified = "".join(loop.split())
clock_init = c_function(init, "init_time(void)")
sysctl = c_function(init, "init_sysctl(void)")
sysctl_recorder = c_function(init, "init_sysctl_record_status(")
router = c_function(rc, "init_router(void)")
restore_defaults = c_function(rc, "nvram_restore_defaults(int *optional_status)")
assert "if (!optional_status)" in restore_defaults
assert "*optional_status = 0;" in restore_defaults
assert "*optional_status = console_loglevel_status;" in restore_defaults
assert "nvram_restore_defaults(&nvram_restore_optional_status)" in router
assert "boot_services_status = nvram_restore_optional_status;" in router
restore_status_merge = router.index("boot_services_status = nvram_restore_optional_status;")
rwfs_status_merge = router.index("boot_services_status, rwfs_mount_status)", restore_status_merge)
module_status_merge = router.index("boot_services_status, boot_modules_status)", rwfs_status_merge)
assert restore_status_merge < rwfs_status_merge < module_status_merge
rtl_switch = (root / "trunk/user/rc/src/switch_rtl8367.c").read_text()
mtk_switch = (root / "trunk/user/rc/src/switch_mtk_esw.c").read_text()
switch_policy = (root / "trunk/user/rc/src/switch_device_node_policy.h").read_text()
switch_test = (root / "trunk/user/rc/src/tests/switch_device_node_policy.c").read_text()

smp = (root / "trunk/user/rc/src/smp.c").read_text()
smp_policy = (root / "trunk/user/rc/src/smp_affinity_policy.h").read_text()
smp_test = (root / "trunk/user/rc/src/tests/smp_affinity_policy.c").read_text()
net_ppp = (root / "trunk/user/rc/src/net_ppp.c").read_text()
rc_header = (root / "trunk/user/rc/src/rc.h").read_text()


router_mode_setup = c_function(rc, "nvram_convert_misc_values(void)")
assert '#include "router_mode_nvram_policy.h"' in rc
assert "rc_router_mode_nvram_configure" in router_mode_policy
assert "api_result = nvram_get_checked(\"sw_mode\", &sw_mode_value);" in router_mode_setup
assert "status = rc_router_mode_nvram_read_status(" in router_mode_setup
assert "rc_router_mode_parse(sw_mode_value)" in router_mode_setup
assert "rc_router_mode_parse" in router_mode_policy
assert "test_router_mode_parser_rejects_noncanonical_values" in router_mode_test
assert "test_router_mode_parser_rejects_noncanonical_values();" in router_mode_test
read_call = router_mode_setup.index("api_result = nvram_get_checked(")
read_status = router_mode_setup.index("status = rc_router_mode_nvram_read_status(", read_call)
read_error = router_mode_setup.index("if (status != 0)", read_status)
read_return = router_mode_setup.index("return status;", read_error)
mode_call = router_mode_setup.index("status = rc_router_mode_nvram_configure(")
assert read_call < read_status < read_error < read_return < mode_call
assert "test_checked_read_status_distinguishes_absence_from_backend_failure" in router_mode_test
assert "test_checked_read_status_distinguishes_absence_from_backend_failure();" in router_mode_test
mode_call = router_mode_setup.index("status = rc_router_mode_nvram_configure(")
mode_error = router_mode_setup.index("if (status != 0)", mode_call)
mode_return = router_mode_setup.index("return status;", mode_error)
mode_led = router_mode_setup.index("LED_CONTROL", mode_call)
assert mode_call < mode_error < mode_return < mode_led
assert "nvram_set_int(\"wan_nat_x\"" not in router_mode_setup
assert 'nvram_set("wan_route_x"' not in router_mode_setup
assert 'nvram_set_int("sw_mode"' not in router_mode_setup
for case in (
    "test_gateway_mode_publishes_nat_and_route",
    "test_router_mode_disables_nat_and_keeps_routed_path",
    "test_access_point_mode_only_publishes_bridged_route",
    "test_unknown_mode_is_published_as_gateway_before_dependent_values",
    "test_each_required_write_failure_aborts_the_sequence",
    "test_invalid_arguments_do_not_write_nvram",
):
    assert case in router_mode_test and case + "();" in router_mode_test
legacy_migration = c_function(rc, "nvram_convert_old_params(int *changed)")
assert '#include "rc_nvram_legacy_migration_policy.h"' in rc
assert "rc_nvram_legacy_publish_then_unset" in rc
assert "nvram_migrate_legacy_front_leds(changed)" in legacy_migration
for source_key, target_key in (("pppoe_dhcp_route", "wan_pppoe_man"), ("mr_ttl_fix", "wan_ttl_fix"), ("wan_heartbeat_x", "wan_ppp_peer"), ("wan_3g_pin", "modem_pin")):
    assert '"' + source_key + '"' in legacy_migration and '"' + target_key + '"' in legacy_migration
assert "test_first_write_failure_keeps_source" in legacy_migration_test
assert "test_later_write_failure_keeps_source" in legacy_migration_test
assert "test_unset_failure_is_reported" in legacy_migration_test
assert "status != 0" in legacy_migration_policy
legacy_cleanup = c_function(
    rc, "nvram_cleanup_obsolete_legacy_key(const char *name, int *changed)"
)
assert "rc_nvram_legacy_cleanup_obsolete" in legacy_cleanup
legacy_cleanup_reader = c_function(
    rc, "nvram_legacy_cleanup_read_presence(void *context, const char *name,"
)
assert "nvram_legacy_get_copy(name, &value)" in legacy_cleanup_reader
assert "if (found < 0)" in legacy_cleanup_reader
assert "return -found;" in legacy_cleanup_reader
legacy_migration_loop = legacy_migration.split(
    "int cleanup_status = 0;", 1
)[1].split("return 0;", 1)[0]
assert "key_status = nvram_cleanup_obsolete_legacy_key(" in legacy_migration_loop
assert "if (cleanup_status == 0)" in legacy_migration_loop
assert "goto failed;" in legacy_migration_loop
for case in (
    "test_obsolete_cleanup_absent_key_is_a_noop",
    "test_obsolete_cleanup_removes_only_a_confirmed_key",
    "test_obsolete_cleanup_read_error_preserves_key",
    "test_obsolete_cleanup_unset_error_is_propagated",
    "test_obsolete_cleanup_rejects_invalid_presence_and_arguments",
):
    assert case in legacy_migration_test and case + "() == 0" in legacy_migration_test
assert "struct rc_nvram_legacy_cleanup_ops" in legacy_migration_policy
assert "if (status != 0)" in legacy_migration_policy
migration_call = router.index("nvram_convert_old_params(&legacy_migration_changed)")
defaults_call = router.index("nvram_need_commit = nvram_restore_defaults(&nvram_restore_optional_status);")
assert migration_call < defaults_call
assert "legacy_migration_status != 0" in router[migration_call:defaults_call]
assert "INIT_ROUTER_RESULT_FATAL" in router[migration_call:defaults_call]
commit_flag = router.index("if (legacy_migration_changed)")
assert commit_flag < router.index("get_eeprom_params();")
assert "nvram_need_commit = 1;" in router[commit_flag:commit_flag + 100]

assert '#include "boot_device_node_policy.h"' in init
assert "mknod(path, S_IFCHR | RC_BOOT_DEVICE_NODE_MODE, device)" in node_prepare
assert "errno != EEXIST" in node_prepare
assert "lstat(path, &st)" in node_prepare
assert "rc_boot_device_node_is_secure(&st, device)" in node_prepare
assert "return -EPERM;" in node_prepare
assert "mknod(\"/dev/hwnat0\"" not in nodes and "mknod(\"/dev/crypto\"" not in nodes
assert "init_optional_device_node(\"/dev/hwnat0\"" in nodes
assert "init_optional_device_node(\"/dev/crypto\"" in nodes
assert "init_openvpn_tun_node()" in nodes
assert "init_nodes_record_optional_status" in nodes
assert "return nvram_result;" in nodes
assert "optional boot device" in node_recorder
assert "if (first_status == 0)" in node_recorder
assert 'nvram_node_result = init_nodes(&optional_node_status);' in loop
assert "init_router_result_first_error(early_boot_status, optional_node_status)" in " ".join(loop.split())
assert "init_router_result_first_error(early_boot_status, mdev_status)" in loop_compact
assert "init_router_result_first_error(early_boot_status, early_sysctl_status)" in loop_compact
assert "console_status = init_console(0);" in loop
assert "if (console_status != 0)" in loop
assert "init_router_result_first_error(early_boot_status, console_status)" in loop_compact
assert loop_compact.index("init_router_result_first_error(early_boot_status, optional_node_status)") < loop_compact.index("init_router_result_first_error(early_boot_status, mdev_status)") < loop_compact.index("init_router_result_first_error(early_boot_status, early_sysctl_status)") < loop_compact.index("console_status = init_console(0);") < loop_compact.index("init_router_result_first_error(early_boot_status, console_status)") < loop_compact.index("router_init_status = init_router();")
assert "rc_boot_device_node_is_secure" in boot_device_policy
for token in ("S_ISCHR", "st_rdev != expected_device", "st_nlink != 1",
              "(mode & 0600) != 0600", "(mode & 0111) != 0",
              "(mode & 07000) != 0"):
    assert token in boot_device_policy, "missing optional device-node policy: " + token
for token in ("rc_boot_device_node_is_secure(&st, expected)",
              "makedev(220, 0)", "makedev(220, 1)",
              "st.st_uid = 1000", "st.st_gid = 1000",
              "st.st_nlink = 2", "rc_boot_device_node_is_secure(NULL"):
    assert token in boot_device_test, "missing optional node policy regression: " + token
assert '#include "pid1_clock_policy.h"' in init
assert re.search(
    r"static\s+const\s+pid1_clock_ops_t\s+pid1_clock_ops\s*=\s*\{\s*time\s*,\s*localtime_r\s*,\s*mktime\s*,\s*stime\s*\}\s*;",
    clock_init,
)
assert "pid1_clock_initialize(&pid1_clock_ops, 1, SYS_START_YEAR)" in clock_init
assert "pid1_clock_initialize(&pid1_clock_ops, 0, SYS_START_YEAR)" in clock_init
assert "PID 1 system clock initialization failed" in clock_init
assert "return status;" in clock_init
assert "early_boot_status = init_time();" in loop
assert "early_sysctl_status = init_sysctl();" in loop
assert "init_router_result_first_error(early_boot_status, early_sysctl_status)" in loop_compact
assert "console_status = init_console(0);" in loop
assert "if (console_status != 0)" in loop
assert "init_router_result_first_error(early_boot_status, console_status)" in loop_compact
assert loop_compact.index("early_boot_status = init_time();") < loop_compact.index('dev_init_wait_status = system("/sbin/dev_init.sh')
assert loop_compact.index("early_boot_status = init_time();") < loop_compact.index('dev_init_wait_status = system("/sbin/dev_init.sh') < loop_compact.index("init_nodes(&optional_node_status)") < loop_compact.index("mdev_status = init_mdev();") < loop_compact.index("early_sysctl_status = init_sysctl();") < loop_compact.index("init_router_result_first_error(early_boot_status, optional_node_status)") < loop_compact.index("init_router_result_first_error(early_boot_status, mdev_status)") < loop_compact.index("init_router_result_first_error(early_boot_status, early_sysctl_status)") < loop_compact.index("router_init_status = init_router();")
for token in ("ops->read_time(NULL)", "ops->to_local_time(&current_time, &broken_down)",
              "ops->make_time(&broken_down)", "ops->set_system_time(&normalized_time)",
              "errno > 0 ? errno : EIO", "errno > 0 ? errno : EOVERFLOW",
              "rtc_hctosys && broken_down.tm_year >= minimum_year - 1900"):
    assert token in clock_policy, "PID 1 clock error contract missing: " + token
for case in ("test_normalizes_invalid_clock", "test_preserves_valid_rtc_clock",
             "test_time_read_failure_stops_before_conversion",
             "test_localtime_failure_stops_before_make_or_set",
             "test_mktime_failure_is_reported",
             "test_mktime_failure_without_errno_uses_overflow",
             "test_settime_failure_is_reported",
             "test_minus_one_time_value_with_clear_errno_is_valid",
             "test_invalid_operations_and_year_are_rejected"):
    assert case in clock_test and case + "();" in clock_test, (
        "PID 1 clock regression missing: " + case)

assert 'dev_init_wait_status = system("/sbin/dev_init.sh -l")' in loop
assert "if (dev_init_status != 0)" in loop
assert "router_ready = (dev_init_status == 0 && nvram_node_result == 0 && directory_status == 0 && session_status == 0 && environment_status == 0 && signal_status == 0 && init_router_status_is_ready(router_init_status))" in " ".join(loop.split())
signal_init = c_function(init, "init_signals(int *sigusr1_status, int *sigchld_handler_status,")
signal_init_compact = "".join(signal_init.split())
signal_installer = c_function(init, "init_signal_install_status(int first_status,")
signal_empty = c_function(init, "init_signal_set_empty(")
signal_add = c_function(init, "init_signal_set_add(")
signal_group = c_function(init, "init_signal_mask_add_group(")
assert "pid1_signal_install_action(sigaction, signal_number, action)" in signal_installer
assert "pid1_signal_status_merge(first_status, status)" in signal_installer
assert "pid1_signal_empty_set(sigemptyset, set)" in signal_empty
assert "pid1_signal_add_set(sigaddset, set, signal_number)" in signal_add
assert "init_signal_set_add(set, signals[i], operation)" in signal_group
assert "if(!sigusr1_status||!sigchld_handler_status||!optional_signal_status||!sigusr2_handler_status)" in signal_init_compact
assert "*sigchld_handler_status = EIO;" in signal_init
assert "*optional_signal_status = 0;" in signal_init
assert "*sigusr2_handler_status = EIO;" in signal_init
assert "signals_event[i] == SIGUSR2" in signal_init
assert "*sigusr2_handler_status = status" in signal_init
assert "*sigusr2_handler_status = mask_status" in signal_init
assert "*sigusr1_status = EIO" in signal_init
assert "signals_event[i] == SIGUSR1" in signal_init
assert "status = init_signal_install_status(0, signals_event[i], &sa)" in signal_init
assert "signals_event_required, ARRAY_SIZE(signals_event_required)" in signal_init
assert "pid1_signal_event_failure_is_optional(signals_event[i])" in signal_init
reserved_event = c_function(signal_policy, "pid1_signal_reserved_event_safety_status(int handler_status, int block_status)")
assert "handler_status == 0 || block_status == 0" in reserved_event
assert "return handler_status;" in reserved_event
assert "test_sigusr2_requires_handler_or_successful_block();" in signal_test
assert "*optional_signal_status = pid1_signal_status_merge( *optional_signal_status, status)" in " ".join(signal_init.split())
assert "test_optional_event_signal_failure_classification();" in signal_test
assert "*sigusr1_status = mask_status" in signal_init
for token in ("signals_fatal[i]", "signals_shutdown[i]", "SIGCHLD", "signals_event[i]"):
    assert token in signal_init, "PID 1 signal install group missing: " + token
for token in ("init_signal_set_empty", "init_signal_mask_add_group",
              "if (mask_status == 0)", "pid1_signal_status_merge(first_status, mask_status)"):
    assert token in signal_init, "PID 1 signal mask error propagation missing: " + token
assert "sigemptyset(&sa.sa_mask)" not in signal_init
assert "sigaddset(&sa.sa_mask" not in signal_init
assert "pid1_signal_empty_set" in signal_policy and "pid1_signal_add_set" in signal_policy
usr1_unblock_policy = c_function(signal_policy, "pid1_signal_usr1_unblock_allowed(")
console_shell_mode_policy = c_function(signal_policy, "pid1_signal_console_shell_async_allowed(")
assert "return sigchld_handler_status == 0 || reap_polling != 0;" in console_shell_mode_policy
console_shell_mask_policy = c_function(signal_policy, "pid1_signal_console_shell_sigchld_mask_required(")
assert "return sigchld_handler_status == 0;" in console_shell_mask_policy
assert "test_console_shell_sigchld_mask_is_required_only_with_handler();" in signal_test
assert "test_console_shell_async_mode_uses_handler_or_polling();" in signal_test
assert "test_sigchld_failure_requires_persistent_reap_polling();" in signal_test
poll_required_policy = c_function(signal_policy, "pid1_signal_reap_polling_required(")
assert "return sigchld_handler_status != 0;" in poll_required_policy
poll_resume_policy = c_function(signal_policy, "pid1_signal_reap_polling_can_resume(")
assert "sigchld_handler_status == 0 && mask_recovery_status == 0" in poll_resume_policy
assert "handler_status == 0 && block_status == 0" in usr1_unblock_policy
assert "pid1_signal_usr1_unblock_allowed(0, 0) == 1" in signal_test
assert "pid1_signal_usr1_unblock_allowed(EIO, 0) == 0" in signal_test
assert "pid1_signal_usr1_unblock_allowed(0, EACCES) == 0" in signal_test
signal_reaper = c_function(signal_policy, "pid1_signal_reap_available_children(")
signal_reaper_compact = " ".join(signal_reaper.split())
assert "PID1_SIGNAL_REAP_MAX_EINTR_RETRIES 8U" in signal_policy
assert "PID1_SIGNAL_REAP_MAX_CHILDREN 32U" in signal_policy
assert "interruptions >= PID1_SIGNAL_REAP_MAX_EINTR_RETRIES" in signal_reaper_compact
assert "child_pid < 0 && errno != ECHILD" in signal_reaper_compact
assert "state->reap_pending = 1;" in signal_reaper_compact[signal_reaper_compact.index("child_pid < 0 && errno != ECHILD"):]
assert "test_pid1_signal_reaper_retries_unexpected_wait_errors();" in signal_test
assert "reaped_children >= PID1_SIGNAL_REAP_MAX_CHILDREN" in signal_reaper_compact
assert "state->reap_pending = 1;" in signal_reaper
assert "test_pid1_signal_reaper_bounds_and_resumes();" in signal_test
assert "test_pid1_signal_reaper_bounds_child_storm_and_resumes();" in signal_test
assert "state.reap_pending == 1" in signal_test and "state.reap_pending == 0" in signal_test
child_shell = c_function(init, "run_shell(int timeout, int nowait, int sigchld_handler_status)")
child_shell_compact = "".join(child_shell.split())
assert "pid1_signal_record_console_shell(&signal_state,(sig_atomic_t)pid)" in child_shell_compact
assert "pid1_sync_child_wait_with(pid,&init_sync_recovery_shell_wait_ops,NULL)" in child_shell_compact
assert "waitpid(pid,NULL,WNOHANG)" not in child_shell_compact
sync_wait = c_function(sync_wait_policy, "pid1_sync_child_wait_with(")
sync_wait_compact = "".join(sync_wait.split())
assert "blocking_wait?0:WNOHANG" in sync_wait_compact
assert "backoff_status!=0" in sync_wait_compact
assert "blocking_wait=1;" in sync_wait_compact
assert "blocking_wait&&waited_pid<0&&wait_error==EINTR" in sync_wait_compact
assert "record_reap_pending_fn(context)" in sync_wait_compact
sync_backoff = c_function(init, "init_sync_recovery_shell_backoff(")
sync_reaped = c_function(init, "init_sync_recovery_shell_record_reaped(")
sync_reaped_compact = "".join(sync_reaped.split())
sync_pending = c_function(init, "init_sync_recovery_shell_record_reap_pending(")
sync_pending_compact = "".join(sync_pending.split())
assert "return init_sync_recovery_shell_wait_backoff();" in sync_backoff
assert "pid1_signal_record_child_reaped(&signal_state,(sig_atomic_t)pid);" in sync_reaped_compact
assert "signal_state.reap_pending=1;" in sync_pending_compact
for case in (
    "test_interrupted_backoff_switches_to_blocking_wait_for_same_child",
    "test_interrupted_wnohang_switches_to_blocking_wait",
    "test_blocking_wait_retries_eintr_without_returning_to_wnohang_polling",
    "test_shutdown_request_schedules_reap_and_returns",
    "test_blocking_wait_error_schedules_pid1_reap",
    "test_echild_is_recorded_as_already_reaped",
):
    assert case in sync_wait_test and case + "();" in sync_wait_test
child_mask_gate_at = child_shell_compact.index(
    "if(nowait&&pid1_signal_console_shell_sigchld_mask_required(sigchld_handler_status))")
child_mask_at = child_shell_compact.index(
    "pid1_signal_empty_set(sigemptyset,&child_mask)", child_mask_gate_at)
child_add_at = child_shell_compact.index(
    "pid1_signal_add_set(sigaddset,&child_mask,SIGCHLD)", child_mask_at)
child_block_at = child_shell_compact.index(
    "pid1_signal_update_mask(sigprocmask,SIG_BLOCK,&child_mask,&saved_mask)", child_add_at)
child_fork_at = child_shell_compact.index("fork()", child_mask_gate_at)
child_publish_at = child_shell_compact.index(
    "pid1_signal_record_console_shell(&signal_state,(sig_atomic_t)pid)", child_fork_at)
child_restore_at = child_shell_compact.index(
    "pid1_signal_restore_child_mask_with_ops(sigprocmask,&saved_mask,&child_mask,&restore_status,&unblock_status)",
    child_publish_at)
assert child_mask_gate_at < child_mask_at < child_add_at < child_block_at < child_fork_at < child_publish_at < child_restore_at
assert "nowait=0;" in child_shell_compact[child_mask_at:child_fork_at]
child_restore_failure_at = child_shell_compact.index("if(mask_status!=0){", child_restore_at)
child_restore_return_at = child_shell_compact.index("returnpid;", child_restore_failure_at)
child_restore_failure = child_shell_compact[child_restore_failure_at:child_restore_return_at]
assert "pid1_sigchld_reap_polling=1;" in child_restore_failure
assert "signal_state.reap_pending=1;" in child_restore_failure
assert "pid1_sync_child_wait_with(" not in child_restore_failure
assert "sigemptyset(&child_mask)" not in child_shell_compact
assert "sigaddset(&child_mask,SIGCHLD)" not in child_shell_compact
for token in ("fake_signal_empty", "fake_signal_add", "fake_empty_errno = 0",
              "fake_add_errno = 0", "!= EIO", "!= EACCES", "!= ERANGE"):
    assert token in signal_test, "PID 1 signal mask unit case missing: " + token
assert "return first_status;" in signal_init
assert "!signal_state.reap_pending" in loop
assert "if ((signal_state.reap_pending || pid1_sigchld_reap_polling) &&" in loop
assert "pid1_signal_reap_available_children(&signal_state, waitpid);" in loop
assert "pid1_signal_reap_polling_required(sigchld_handler_status)" in loop
assert "wait_mask_build_status != 0" in loop
poll_yield = c_function(signal_policy, "pid1_signal_reap_polling_should_yield(")
poll_yield_compact = "".join(poll_yield.split())
assert "returnreap_polling!=0&&(noconsole!=0||console_shell_pid>0);" in poll_yield_compact
poll_yield_at = loop.index("pid1_signal_reap_polling_should_yield(")
console_reaped_at = loop.index("pid1_signal_take_console_shell_reaped(")
assert poll_yield_at < console_reaped_at
assert "test_reap_polling_preserves_interactive_console_restart_path" in signal_test
assert "test_wait_mask_failure_keeps_interactive_console_recovery_available" in signal_test
recovery_start = c_function(
    signal_policy, "pid1_signal_console_shell_recovery_start_allowed(")
recovery_start_compact = "".join(recovery_start.split())
assert "returnwait_mask_build_status!=0&&!noconsole&&!shutdown_pending&&console_shell_pid<=0;" in recovery_start_compact
wait_mask_failure_at = loop.index("if (wait_mask_build_status != 0) {")
wait_mask_retry_at = loop.index(
    "mask_status = init_signal_mask_update(", wait_mask_failure_at)
wait_mask_failure_branch = loop[wait_mask_failure_at:wait_mask_retry_at]
assert "pid1_signal_console_shell_recovery_start_allowed(" in wait_mask_failure_branch
wait_mask_failure_compact = "".join(wait_mask_failure_branch.split())
assert "run_shell(0,pid1_signal_console_shell_async_allowed(sigchld_handler_status,pid1_sigchld_reap_polling),sigchld_handler_status)" in wait_mask_failure_compact
assert "if (pid1_sigchld_reap_polling && !signal_state.console_shell_pid)" in " ".join(loop.split())
assert "pid1_signal_reap_polling_can_resume(" in loop
assert loop.index("pid1_signal_reap_polling_can_resume(") < loop.index("pid1_sigchld_reap_polling = 0;")
assert "init_signal_mask_update( SIG_UNBLOCK, &child_reap_mask, NULL," in " ".join(loop.split())
assert "pid1_sigchld_reap_polling = 0;" in loop
restore_work_mask = c_function(
    signal_policy, "pid1_signal_alarm_fallback_wait_restore_mask(")
restore_work_mask_compact = "".join(restore_work_mask.split())
restore_saved_at = restore_work_mask_compact.index(
    "pid1_signal_update_mask(update,SIG_SETMASK,original_mask,NULL)")
restore_fallback_at = restore_work_mask_compact.index(
    "pid1_signal_update_mask(update,SIG_UNBLOCK,wait_mask,NULL)")
assert restore_saved_at < restore_fallback_at
assert "fallback_status_out" in restore_work_mask
assert "errno=restore_status;" in restore_work_mask_compact
restore_loop_helper = c_function(
    init, "init_main_loop_restore_work_mask(")
restore_loop_helper_compact = "".join(restore_loop_helper.split())
assert "pid1_signal_alarm_fallback_wait_restore_mask(" in restore_loop_helper
assert "*original_mask_ready=0;" in restore_loop_helper_compact
assert "*work_mask_recovery_pending=1;" in restore_loop_helper_compact
assert "pid1_sigchld_reap_polling=1;" in restore_loop_helper_compact
assert loop.count("init_main_loop_restore_work_mask(") == 3
assert "int work_mask_recovery_pending = 0;" in loop
assert "while (!work_mask_recovery_pending &&" in loop
assert "if (work_mask_recovery_pending)" in loop
recovery_block = loop[loop.index("if (work_mask_recovery_pending) {"):
                     loop.index("/* Wait until an event or a deferred shutdown request is pending. */")]
assert "SIG_UNBLOCK, &wait_mask, NULL" in recovery_block
assert "work_mask_recovery_pending = 0;" in recovery_block
assert "sleep(1U);" in recovery_block
assert "fake_alarm_fallback_mask.fail_call_2 = 6" in signal_test
assert "fallback_status == EBUSY" in signal_test
assert "fake_alarm_fallback_mask.how[5] == SIG_UNBLOCK" in signal_test
assert "queued-work signals were safely unblocked" in restore_loop_helper
assert "signal_status = pid1_signal_status_merge(" in loop
assert "init_signals(&usr1_handler_status,&sigchld_handler_status,&optional_signal_status,&sigusr2_handler_status)" in loop_minified
assert "run_shell(0, pid1_signal_console_shell_async_allowed( sigchld_handler_status, pid1_sigchld_reap_polling), sigchld_handler_status)" in " ".join(loop.split())
assert "usr1_block_status = control_signal(SIGUSR1, SIG_BLOCK)" in loop
assert loop_minified.index("usr1_block_status=control_signal(SIGUSR1,SIG_BLOCK)") < loop_minified.index("init_signals(&usr1_handler_status,&sigchld_handler_status,&optional_signal_status,&sigusr2_handler_status)")
assert "pid1_signal_usr1_unblock_allowed(usr1_handler_status, usr1_block_status)" in loop_compact
assert loop_compact.index("pid1_signal_usr1_unblock_allowed(usr1_handler_status, usr1_block_status)") < loop_compact.index("control_signal(SIGUSR1, SIG_UNBLOCK)")
assert "signal_status != 0" in loop and "PID 1 signal setup incomplete" in loop
sigusr2_block_at = loop_compact.index("mask_status = control_signal(SIGUSR2, SIG_BLOCK)")
router_init_at = loop_compact.index("router_init_status = init_router();")
sigusr2_block = loop_compact[sigusr2_block_at:router_init_at]
assert "optional_signal_status = pid1_signal_status_merge( optional_signal_status, mask_status)" in sigusr2_block
assert "sigusr2_safety_status = pid1_signal_reserved_event_safety_status( sigusr2_handler_status, mask_status)" in sigusr2_block
assert "signal_status = pid1_signal_status_merge(signal_status, sigusr2_safety_status)" in sigusr2_block
assert "PID 1 could not block reserved SIGUSR2" in loop
assert "PID 1 cannot safely handle reserved SIGUSR2" in loop
assert "signal_status = pid1_signal_status_merge(signal_status, mask_status)" not in sigusr2_block
optional_signal_merge = loop_compact.index(
    "init_router_result_merge_boot_status( router_init_status, optional_signal_status)")
assert router_init_at < optional_signal_merge < loop_compact.index("router_ready =")
assert "test_reserved_sigusr2_block_failure_degrades_without_gating_router();" in result_test
assert "signal_status == 0 && init_mdev_retry_state_is_pending" in loop
assert "router_init_status = INIT_ROUTER_RESULT_FATAL;" in loop
assert 'chdir_result = chdir("/")' in loop
assert "chdir_errno = errno" in loop
assert "directory_status = init_router_result_from_chdir(chdir_result, chdir_errno)" in loop_compact
assert "errno = 0" in loop
assert "if (directory_status != 0)" in loop
assert "PID 1 working-directory setup failed" in loop
assert "putenv_result = putenv((char *) *e)" in loop
assert "errno = 0; putenv_result = putenv((char *) *e); putenv_errno = errno;" in loop_compact
assert "if (environment_index < INIT_ROUTER_REQUIRED_ENVIRONMENT_COUNT)" in loop
assert "optional_environment_status = init_router_result_from_putenv( optional_environment_status, putenv_result, putenv_errno)" in loop_compact
assert "PID 1 required PATH setup failed" in loop
assert "PID 1 optional SHELL/USER/HOME setup incomplete" in loop
assert "INIT_ROUTER_REQUIRED_ENVIRONMENT_COUNT = 1" in result_policy
assert "init_router_result_merge_boot_status( router_init_status, optional_environment_status)" in loop_compact
environment_entries = init.split("static const char *const environment[] = {", 1)[1].split("};", 1)[0]
assert environment_entries.index('"PATH=" SYS_EXEC_PATH') < environment_entries.index('"SHELL=" SYS_SHELL')
assert environment_entries.index('"SHELL=" SYS_SHELL') < environment_entries.index('"USER=" SYS_USER_ROOT')
assert environment_entries.index('"USER=" SYS_USER_ROOT') < environment_entries.index('"HOME=" INIT_HOME_PATH')
assert "Optional SHELL/USER/HOME failures degrade but do not gate router setup" in result_test
assert "putenv_errno = errno" in loop
assert "environment_status = init_router_result_from_putenv( environment_status, putenv_result, putenv_errno)" in loop_compact
assert "if (environment_status != 0)" in loop
assert "optional_environment_status" not in loop_compact[loop_compact.index("if (dev_init_status == 0 && nvram_node_result == 0 && directory_status == 0 && session_status == 0 && environment_status == 0 && signal_status == 0)"):loop_compact.index("router_init_status = init_router();")]
assert "optional_environment_status" not in loop_compact[loop_compact.index("router_ready ="):loop_compact.index("if (!router_ready)")]
assert "PID 1 environment setup failed" not in loop
assert "init_router_result_from_putenv" in result_policy
assert "saved_errno > 0 ? saved_errno : ENOMEM" in result_policy
assert "init_router_result_from_putenv(0, -1, ENOMEM)" in result_test
assert "first_status = init_router_result_from_putenv(first_status, -1, ENOMEM)" in result_test
assert all(line.strip() != 'chdir("/");' for line in loop.splitlines()), "PID 1 must not use an unchecked standalone chdir call"
assert "init_router_result_from_chdir" in result_policy
assert "init_router_result_from_chdir(-1, ENOENT)" in result_test
assert "init_router_result_from_chdir(-1, 0)" in result_test
assert "if (dev_init_status == 0 && nvram_node_result == 0 && directory_status == 0 && session_status == 0 && environment_status == 0 && signal_status == 0)" in loop_compact
assert "router_init_status = init_router();" in loop
assert "early_sysctl_status = init_sysctl();" in loop
assert "init_router_result_merge_sysctl_status" in loop
assert "init_router_result_merge_boot_status" in loop
assert "init_router_result_first_error(early_boot_status, mdev_status)" in loop_compact
assert loop_compact.index("router_init_status = init_router();") < loop_compact.index("init_router_result_merge_sysctl_status")
assert loop_compact.index("init_router_result_merge_sysctl_status") < loop_compact.index("init_router_result_merge_boot_status")
assert loop_compact.index("init_router_result_merge_boot_status") < loop_compact.index("router_ready =")
assert "init_mdev_retry_state_is_pending(&mdev_retry_state)" in loop
assert "return first_status;" in sysctl
assert "early boot sysctl initialization failed" in sysctl_recorder
assert "if (first_status == 0)" in sysctl_recorder
for setting in (
    "/proc/sys/kernel/panic",
    "/proc/sys/net/core/rmem_max",
    "/proc/sys/net/core/wmem_max",
    "net.ipv4.conf.all.rp_filter",
    "/proc/sys/vm/min_free_kbytes",
    "/proc/sys/vm/overcommit_memory",
):
    assert setting in sysctl, "missing checked early sysctl: " + setting
assert "status = control_if_ipv6_all(0);" in sysctl
assert "status = set_tcp_tweaks();" in sysctl
assert 'init_sysctl_record_status(first_status, "TCP performance sysctls", status)' in sysctl
assert "int set_tcp_tweaks(void);" in rc_header
assert '#include "tcp_tweaks_policy.h"' in net
tcp_tweaks = c_function(net, "set_tcp_tweaks(void)")
assert "return rc_tcp_tweaks_apply(write_tcp_tweak, NULL);" in tcp_tweaks
for setting in ("tcp_fin_timeout", "tcp_keepalive_intvl", "tcp_keepalive_probes",
                "tcp_keepalive_time", "tcp_retries2", "tcp_syn_retries",
                "tcp_synack_retries", "tcp_tw_reuse", "tcp_rfc1337"):
    assert setting in tcp_policy
assert "test_failures_do_not_skip_later_tweaks_and_preserve_first_error" in tcp_test
assert "assert(writer.calls == RC_TCP_TWEAK_COUNT);" in tcp_test
assert "int set_libc_gai(int ipv4_first);" in rc_header
gai_writer = c_function(net, "write_libc_gai_precedence(void *context)")
gai_remover = c_function(net, "unlink_libc_gai_override(void *context)")
gai_function = c_function(net, "set_libc_gai(int ipv4_first)")
assert 'fput_string("/etc/gai.conf", "precedence ipv4\\n")' in gai_writer
assert 'unlink("/etc/gai.conf")' in gai_remover
assert "return rc_libc_gai_apply(ipv4_first" not in gai_function
assert "status = rc_libc_gai_apply(ipv4_first, write_libc_gai_precedence" in gai_function
assert "status = set_libc_gai(1);" in sysctl
assert 'init_sysctl_record_status(first_status, "/etc/gai.conf", status)' in sysctl
ipv6_init = c_function(net6, "init_ipv6_with_type_and_forwarding(int ipv6_type, int forwarding_enabled)")
ipv6_entry = c_function(net6, "init_ipv6(void)")
ipv6_restart = c_function(net6, "full_restart_ipv6_with_forwarding(int ipv6_type_old, int forwarding_enabled)")
ipv6_legacy_restart = c_function(net6, "full_restart_ipv6(int ipv6_type_old)")
assert "return full_restart_ipv6_with_forwarding(ipv6_type_old, 1);" in ipv6_legacy_restart
assert "gai_status = set_libc_gai(" in ipv6_init
assert "rc_first_service_start_status(conf_status, gai_status)" in ipv6_init
assert "return init_ipv6_with_type(ipv6_type);" in ipv6_entry
assert "operation_status = set_libc_gai(1);" in ipv6_restart
assert "operation_status = set_libc_gai(0);" in ipv6_restart
ipv6_restart_compact = "".join(ipv6_restart.split())
assert ipv6_restart_compact.count("rc_service_start_record_first_failure(&restart_status,&restart_errno,") >= 30
assert "if(restart_errno!=0)" in ipv6_restart_compact
assert "rc_service_lifecycle_restore_errno(restart_errno);" in ipv6_restart_compact
assert "restart_status=rc_first_service_start_status(" not in ipv6_restart_compact
assert "test_disable_treats_missing_override_as_success" in gai_test
assert "status == ENOENT ? 0 : status" in gai_policy
assert "init_router_result_merge_boot_status" in result_policy
assert "return init_router_result_merge_boot_status(router_status, sysctl_status);" in result_policy
assert "init_router_result_first_error" in result_policy
for token in ("init_router_result_first_error(0, ENOENT)",
              "init_router_result_first_error(EACCES, EIO)",
              "assert(first_status == ENOENT)"):
    assert token in result_test, "chronological boot first-error regression missing: " + token
assert "init_router_result_merge_sysctl_status" in result_policy
assert "init_router_result_require_firewall_containment(" in result_policy
assert "test_console_failure_degrades_without_blocking_router" in result_test
assert "test_console_failure_degrades_without_blocking_router();" in result_test
for required in (
    "init_router_result_merge_boot_status(INIT_ROUTER_RESULT_READY, EIO)",
    "init_router_result_merge_boot_status(INIT_ROUTER_RESULT_DEGRADED, 0)",
    "init_router_result_merge_boot_status(INIT_ROUTER_RESULT_FATAL, EIO)",
    "init_router_result_merge_boot_status(2, EIO)",
):
    assert required in result_test, "missing boot-result merge regression: " + required
result_test_compact = "".join(result_test.split())
for required in (
    "init_router_result_require_firewall_containment(INIT_ROUTER_RESULT_READY,EIO)",
    "init_router_result_require_firewall_containment(INIT_ROUTER_RESULT_DEGRADED,EACCES)",
    "init_router_result_require_firewall_containment(INIT_ROUTER_RESULT_FATAL,EIO)",
):
    assert required in result_test_compact, "missing firewall containment regression: " + required
assert "if (!router_ready)" in loop
assert "if (noconsole)" in loop
assert "Router startup failed; recovery shell unavailable" in loop
assert "Router startup failed; console recovery remains available" in loop
assert "else if (init_router_status_is_degraded(router_init_status))" in loop
assert loop_compact.index("if (!router_ready)") < loop_compact.index("if (noconsole)") < loop_compact.index("Router startup failed; recovery shell unavailable") < loop_compact.index("Router startup failed; console recovery remains available") < loop_compact.index("else if (init_router_status_is_degraded(router_init_status))")
assert "PID 1 event handling remains enabled" in loop
assert loop.count("router_init_status = init_router();") == 1
assert "if (router_ready)" in loop and "handle_notifications();" in loop
assert "if (router_ready)" in loop and "on_deferred_hotplug_dev();" in loop
assert '#include "init_router_result_policy.h"' in init
assert '#include "init_router_result_policy.h"' in rc
assert "return init_router_result_require_firewall_containment(" in router
# Additional fail-closed switch-node gates legitimately increase this count;
# their exact source integration is verified by the switch-device policy checks below.
assert router.count("return INIT_ROUTER_RESULT_FATAL;") >= 6
assert "nvram_setup_status = nvram_convert_misc_values();" in router
wan0_setup_gate = router.split(
    "if (nvram_setup_status != 0)", 1
)[1].split("init_gpio_leds_buttons();", 1)[0]
assert "WAN0 NVRAM setup failed" in wan0_setup_gate
assert "return INIT_ROUTER_RESULT_FATAL;" in wan0_setup_gate
assert "return -1;" not in router
router_compact = "".join(router.split())
assert "firewall_forwarding_disable_status=rc_first_service_start_status(firewall_forwarding_disable_status,ipv4_forward_disable_status);" in router_compact
assert "firewall_forwarding_disable_status=rc_first_service_start_status(firewall_forwarding_disable_status,ipv6_forward_disable_status);" in router_compact
assert "returninit_router_result_require_firewall_containment(init_router_result_from_boot_status(boot_services_status),firewall_forwarding_disable_status);" in router_compact
firewall_containment_guard = router_compact.index("if(firewall_forwarding_disable_status!=0){")
listener_policy_setup = router_compact.index("services_set_protected_listeners_boot_policy(")
assert firewall_containment_guard < listener_policy_setup
assert "returninit_router_result_require_firewall_containment(INIT_ROUTER_RESULT_READY,firewall_forwarding_disable_status);" in router_compact[firewall_containment_guard:listener_policy_setup]
assert "rc_service_lifecycle_restore_errno(firewall_forwarding_disable_status);" in router_compact[firewall_containment_guard:listener_policy_setup]
assert "firewall_forwarding_disable_status=0;" in router_compact
assert router_compact.index("firewall_forwarding_disable_status=rc_first_service_start_status(firewall_forwarding_disable_status,ipv4_forward_disable_status);") < router_compact.index("returninit_router_result_require_firewall_containment(")
for source, function_name in ((rtl_switch, "rtl8367_node_status(void)"),
                              (mtk_switch, "mtk_esw_node_status(void)")):
    node_status = c_function(source, function_name)
    assert "return rc_switch_device_node_ensure(" in node_status
assert "mknod(path, expected_mode, expected_device)" in switch_policy
assert "lstat(path, &st)" in switch_policy
assert "errno != EEXIST" in switch_policy
assert "st->st_uid != 0 || st->st_gid != 0 || st->st_nlink != 1" in switch_policy
assert "st->st_rdev != expected_device" in switch_policy
assert "test_accepts_expected_root_private_character_device" in switch_test
assert "test_rejects_wrong_type_and_device_number" in switch_test
assert "test_rejects_symlink_permissions_and_ownership" in switch_test
for probe in ("rtl8367_node_status", "mtk_esw_node_status"):
    probe_assignment = "status = " + probe + "();"
    probe_at = router.index(probe_assignment)
    status_declaration_at = router.rfind("int status;", 0, probe_at)
    errno_reset_at = router.rfind("errno = 0;", 0, probe_at)
    assert status_declaration_at >= 0
    assert status_declaration_at < errno_reset_at < probe_at
    assert not router[errno_reset_at + len("errno = 0;"):probe_at].strip()
    probe_return_at = router.index("return INIT_ROUTER_RESULT_FATAL;", probe_at)
    probe_failure = "".join(router[probe_at:probe_return_at].split())
    assert (
        "if(status!=0){intstatus_errno=rc_service_start_status_errno(status,errno);"
        "logmessage(LOGNAME," in probe_failure
        and "rc_service_lifecycle_restore_errno(status_errno);" in probe_failure
    )
assert "RTL8367 device node unavailable or unsafe" in router
assert "MediaTek switch device node unavailable or unsafe" in router
assert router.count("return INIT_ROUTER_RESULT_FATAL;") >= 2
assert "extern int rtl8367_node_status(void);" in rc
assert "extern int mtk_esw_node_status(void);" in rc

assert '#include "smp_affinity_policy.h"' in smp
irq_write = c_function(smp, "irq_affinity_set(int irq_num, int cpu)")
rps_write = c_function(smp, "rps_queue_set(const char *ifname, int cpu_mask)")
xps_write = c_function(smp, "xps_queue_set(const char *ifname, int cpu_mask)")
assert "return fput_int(proc_path, cpu);" in irq_write
assert "return fput_string(proc_path, cmx);" in rps_write
assert "return fput_string(proc_path, cmx);" in xps_write
assert "operation_status == ENOENT" in smp_policy
assert "first_status != 0 ? first_status : operation_status" in smp_policy
assert "test_optional_missing_nodes_do_not_degrade_startup" in smp_test
assert "test_real_write_errors_are_preserved" in smp_test
affinity = c_function(smp, "set_cpu_affinity(void)")
for call in ("irq_affinity_set(", "rps_queue_set(", "xps_queue_set("):
    assert call in affinity
# Interface discovery and queue writes all preserve the first non-optional error.
assert affinity.count("smp_affinity_record_status(status,") == 5
assert affinity.count("smp_affinity_probe_interface(") == 2
assert "if (probe_status != 0)" in affinity
assert "if (!interface_exists)" in affinity
assert "probe_errno == ENODEV || probe_errno == ENXIO" in smp_policy
assert "return probe_errno > 0 ? probe_errno : EIO;" in smp_policy
assert "test_interface_probe_distinguishes_absence_from_unknown" in smp_test
assert "test_interface_probe_distinguishes_absence_from_unknown();" in smp_test
assert "return status;" in affinity
pppoe_balancing = c_function(smp, "set_pppoe_balancing(void)")
assert pppoe_balancing.count("smp_affinity_record_status(status,") == 2
assert "return status;" in pppoe_balancing
assert "int affinity_status = set_cpu_affinity();" in router
assert "rc_first_service_start_status(boot_services_status,affinity_status)" in router_compact
assert "SMP CPU/IRQ/RPS/XPS affinity initialization incomplete" in router
ipup = c_function(net_ppp, "ipup_main(int argc, char **argv)")
assert "int rps_status = set_pppoe_balancing();" in ipup
assert "PPPoE RPS balancing initialization incomplete" in ipup
assert "return ppp_wan_ipup_finish_status(route_status, unlock_status);" in ipup
assert "int set_cpu_affinity(void);" in rc_header
assert "int set_pppoe_balancing(void);" in rc_header
assert "#define set_cpu_affinity() 0" in rc_header
assert "#define set_pppoe_balancing() 0" in rc_header
for case in ("test_optional_missing_nodes_do_not_degrade_startup",
             "test_real_write_errors_are_preserved"):
    assert case in smp_test and case + "();" in smp_test
assert "smp_affinity_policy.h" in workflow and "smp_affinity_policy.c" in workflow
assert "Compile and run SMP affinity status regression" in workflow
assert 'trunk/user/rc/src/smp.c' in workflow

# PID 1 captures the raw shell wait status separately from errno and normalizes
# it before aggregating the required startup result.
copyscripts_call = 'copyscripts_wait_status = system("/usr/bin/copyscripts.sh");'
copyscripts_call_at = router.index(copyscripts_call)
copyscripts_clear_at = router.rfind("errno = 0;", 0, copyscripts_call_at)
copyscripts_capture_at = router.index("copyscripts_errno = errno;", copyscripts_call_at)
copyscripts_normalize_at = router.index(
    "copyscripts_status = rc_service_system_command_status(",
    copyscripts_capture_at,
)
copyscripts_log_at = router.index(
    "startup script/CA trust-store preparation failed (status=%d, wait_status=%d, errno=%d)",
    copyscripts_normalize_at,
)
copyscripts_merge_at = router.index(
    "rc_first_service_start_status(",
    copyscripts_log_at,
)
assert "int copyscripts_status, copyscripts_errno;" in router
assert "int copyscripts_wait_status;" in router
assert (
    copyscripts_clear_at < copyscripts_call_at < copyscripts_capture_at
    < copyscripts_normalize_at < copyscripts_log_at < copyscripts_merge_at
)
assert "copyscripts_wait_status, copyscripts_errno);" in router[copyscripts_normalize_at:]
copyscripts_log_args = "".join(router[copyscripts_log_at:].split())
assert "copyscripts_status,copyscripts_wait_status,copyscripts_errno);" in copyscripts_log_args
assert "rc_first_service_start_status(boot_services_status,copyscripts_status)" in router_compact

# PID 1's own device/filesystem initialization and emergency MTD reboot helper
# must not leak a raw system() -1 when the shell cannot be launched or waited.
assert '#include "service_start_status.h"' in init
pid1_main_loop = c_function(init, "init_main_loop(void)")
dev_init_call = 'dev_init_wait_status = system("/sbin/dev_init.sh");'
dev_init_alt_call = 'dev_init_wait_status = system("/sbin/dev_init.sh -l");'
dev_init_call_at = pid1_main_loop.index(dev_init_call)
dev_init_alt_at = pid1_main_loop.index(dev_init_alt_call)
dev_init_clear_at = pid1_main_loop.rfind("errno = 0;", 0, dev_init_call_at)
dev_init_capture_at = pid1_main_loop.index("dev_init_errno = errno;", dev_init_alt_at)
dev_init_normalize_at = pid1_main_loop.index(
    "dev_init_status = rc_service_system_command_status(",
    dev_init_capture_at,
)
dev_init_log_at = pid1_main_loop.index(
    "required device/filesystem initialization failed (status=%d, errno=%d)",
    dev_init_normalize_at,
)
assert (
    dev_init_clear_at < dev_init_call_at < dev_init_alt_at
    < dev_init_capture_at < dev_init_normalize_at < dev_init_log_at
)
assert "dev_init_status, dev_init_errno);" in pid1_main_loop[dev_init_log_at:]
assert "dev_init_status == 0" in pid1_main_loop

fatal_handler = c_function(init, "handle_sig_fatal(int sig)")
mtd_call = 'mtd_unlock_wait_status = system("/bin/mtd_write -r unlock mtd1");'
mtd_call_at = fatal_handler.index(mtd_call)
mtd_clear_at = fatal_handler.rfind("errno = 0;", 0, mtd_call_at)
mtd_capture_at = fatal_handler.index("mtd_unlock_errno = errno;", mtd_call_at)
mtd_normalize_at = fatal_handler.index(
    "mtd_unlock_status = rc_service_system_command_status(",
    mtd_capture_at,
)
mtd_log_at = fatal_handler.index(
    "MTD unlock/reboot helper failed (status=%d, wait_status=%d, errno=%d)",
    mtd_normalize_at,
)
assert mtd_clear_at < mtd_call_at < mtd_capture_at < mtd_normalize_at < mtd_log_at
assert "mtd_unlock_status, mtd_unlock_wait_status, mtd_unlock_errno);" in fatal_handler[mtd_log_at:]
# The RWFS Optware worker has a -1/errno ABI; its PID 1 caller must not
# collapse that sentinel into the generic first-error accumulator.
optware_start_fn = c_function(common_ex, "int start_rwfs_optware(void)")
optware_worker_fn = c_function(
    common_ex, "static int\nrwfs_optware_start_worker(int revoke_mode)"
)
assert "start_status = rwfs_optware_start_worker(0);" in optware_start_fn
assert "return start_status;" in optware_start_fn
assert "saved_errno = errno > 0 ? errno : EIO;" in optware_worker_fn
assert "errno = saved_errno;" in optware_worker_fn
assert "return -1;" in optware_worker_fn
assert '#include "storage_optware_revoke_policy.h"' in common_ex
assert "rwfs_optware_revoke_worker_deadline" in optware_worker_fn
assert "revoke_started_at = uptime();" in optware_worker_fn
assert "STORAGE_OPTWARE_REVOKE_TIMEOUT_SECONDS" in optware_worker_fn
optware_retry_fn = c_function(common_ex, "int\nretry_rwfs_optware(void)")
result_read_at = optware_retry_fn.index("child_result = rwfs_optware_start_result_read();")
timeout_gate_at = optware_retry_fn.index("storage_optware_revoke_worker_timeout_required(")
timeout_failure_at = optware_retry_fn.index("STORAGE_OPTWARE_START_CHILD_FAILURE;", timeout_gate_at)
worker_retire_at = optware_retry_fn.index(
    "stop_status = stop_rwfs_optware();", timeout_failure_at
)
assert result_read_at < timeout_gate_at < timeout_failure_at < worker_retire_at
assert "rwfs_optware_revoke_worker_deadline = 0;" in optware_retry_fn
assert "test_mtd_revoke_worker_timeout_gate" in storage_optware_revoke_test
assert "test_mtd_revoke_worker_timeout_gate();" in storage_optware_revoke_test

# Keep the result-channel/child-reaper regression executable in the workflow;
# path-filtering the test file alone does not actually exercise its policy.
assert "test_result_pipe_read_errors_preserve_worker_ownership" in storage_optware_start_test
assert "test_sigchld_reaper_clears_killed_group_zombies" in storage_optware_start_test
assert "Compile and run Optware startup, result-channel and child-reaper regression" in workflow
optware_test_step = workflow.split(
    "- name: Compile and run Optware startup, result-channel and child-reaper regression",
    1,
)[1].split("\n      - name:", 1)[0]
assert "trunk/user/rc/src/tests/storage_optware_start_policy.c" in optware_test_step
assert '"$RUNNER_TEMP/storage-optware-start-policy"' in optware_test_step

# The dedicated errno-aware contract below binds both optional script callers.
assert "intled_notify_status,led_notify_errno,led_notify_error;" in router_compact
assert (
    "errno=0;led_notify_status=notify_leds_detect_link();"
    "led_notify_errno=errno;"
) in router_compact
led_notify_dispatch = router_compact.index(
    "led_notify_status=notify_leds_detect_link();"
)
led_notify_capture = router_compact.index(
    "led_notify_errno=errno;", led_notify_dispatch
)
led_notify_normalize = router_compact.index(
    "led_notify_error=rc_service_start_failure_errno("
    "led_notify_status,led_notify_errno);",
    led_notify_capture,
)
led_notify_log = router_compact.index(
    '"initialdetect_linkLEDrefreshnotificationfailed(status=%derrno=%d)"',
    led_notify_normalize,
)
led_notify_merge = router_compact.index(
    "rc_service_start_status_with_errno("
    "boot_services_status,led_notify_status,led_notify_errno)",
    led_notify_log,
)
optware_dispatch = router_compact.index(
    "optware_start_status=start_rwfs_optware();"
)
optware_capture = router_compact.index(
    "optware_start_errno=errno;", optware_dispatch
)
optware_log = router_compact.index(
    '"initialMTDOptwarestartupcouldnotbecompleted(status=%d,errno=%d)"',
    optware_capture,
)
optware_merge = router_compact.index(
    "rc_service_start_status_with_errno("
    "boot_services_status,optware_start_status,optware_start_errno)",
    optware_log,
)
assert (
    led_notify_dispatch < led_notify_capture < led_notify_normalize
    < led_notify_log < led_notify_merge < optware_dispatch
    < optware_capture < optware_log < optware_merge
), "PID1 must capture MTD Optware worker errno before logging and preserve it in boot status"
assert (
    "rc_first_service_start_status(boot_services_status,led_notify_status)"
    not in router_compact
)
assert (
    "rc_first_service_start_status(boot_services_status,optware_start_status)"
    not in router_compact
)
assert "test_pid1_optware_start_errno_reaches_boot_status" in service_start_status_test
assert (
    "intcrond_status,crond_errno,crond_error;" in router_compact
)
assert (
    "errno=0;crond_status=restart_crond();crond_errno=errno;"
    in router_compact
)
crond_dispatch = router_compact.index("crond_status=restart_crond();")
crond_capture = router_compact.index("crond_errno=errno;", crond_dispatch)
crond_normalize = router_compact.index(
    "crond_error=rc_service_start_failure_errno(crond_status,crond_errno);",
    crond_capture,
)
crond_log = router_compact.index(
    '"crondrestartafterinitialcrontabupdatefailed(status=%d,errno=%d)"',
    crond_normalize,
)
crond_merge = router_compact.index(
    "rc_service_start_status_with_errno("
    "boot_services_status,crond_status,crond_errno)",
    crond_log,
)
assert (
    crond_dispatch < crond_capture < crond_normalize < crond_log < crond_merge
), "initial crond restart must preserve errno across diagnostics and boot aggregation"
assert (
    "rc_first_service_start_status(boot_services_status,crond_status)"
    not in router_compact
)
assert "test_pid1_crond_restart_errno_reaches_boot_status" in service_start_status_test

wins_boot_block = router.split(
    "#if defined (APP_SMBD) || defined (APP_NMBD)", 1
)[1].split("#endif", 1)[0]
wins_boot_compact = "".join(wins_boot_block.split())
wins_start = c_function(services_ex, "int\nstart_wins(void)")
wins_call_at = wins_boot_compact.index("wins_start_status=start_wins();")
wins_errno_capture_at = wins_boot_compact.index(
    "wins_start_errno=errno;", wins_call_at
)
wins_status_merge_at = wins_boot_compact.index(
    "boot_services_status=rc_service_start_status_with_errno(boot_services_status,wins_start_status,wins_start_errno);",
    wins_errno_capture_at,
)
assert "int wins_start_status, wins_start_errno;" in wins_boot_block
assert "errno=0;wins_start_status=start_wins();wins_start_errno=errno;" in wins_boot_compact
assert wins_call_at < wins_errno_capture_at < wins_status_merge_at
assert "rc_first_service_start_status(boot_services_status,wins_start_status)" not in wins_boot_compact
assert "WINS boot startup failed (status=%d, errno=%d)" in wins_boot_block
assert "errno = final_errno;" in wins_start
assert "return result;" in wins_start
assert "test_wins_boot_start_errno_reaches_boot_status" in service_start_status_test
loopback_init_fn = c_function(net_lan, "init_loopback(void)")
loopback_call = loopback_init_fn.index('status = ifconfig("lo"')
loopback_capture = loopback_init_fn.index("operation_errno = errno;", loopback_call)
loopback_normalize = loopback_init_fn.index(
    "status = rc_service_start_failure_errno(status, operation_errno);",
    loopback_capture,
)
loopback_restore = loopback_init_fn.index("errno = status;", loopback_normalize)
loopback_log = loopback_init_fn.index("loopback interface setup failed", loopback_restore)
assert "int status, operation_errno;" in loopback_init_fn
assert "errno = 0;" in loopback_init_fn
assert loopback_call < loopback_capture < loopback_normalize < loopback_restore < loopback_log
assert "test_loopback_start_preserves_first_required_failure" in service_start_status_test
bridge_init_fn = c_function(net_lan, "init_bridge(int is_ap_mode, int *switch_wan_status)")
assert "operation_status = ifconfig(" not in bridge_init_fn
assert "operation_status = set_interface_hwaddr(" not in bridge_init_fn
assert "operation_status = br_add_del_if(" not in bridge_init_fn
assert "operation_status = br_set_stp(" not in bridge_init_fn
assert "operation_status = br_set_fd(" not in bridge_init_fn
assert bridge_init_fn.count("RC_BRIDGE_CAPTURE_STATUS(operation_status, ifconfig(") == 9
assert bridge_init_fn.count("RC_BRIDGE_CAPTURE_STATUS(operation_status, set_interface_hwaddr(") == 2
assert bridge_init_fn.count("RC_BRIDGE_CAPTURE_STATUS(operation_status, br_add_del_if(") == 5
assert bridge_init_fn.count("RC_BRIDGE_CAPTURE_STATUS(operation_status, br_set_stp(") == 1
assert bridge_init_fn.count("RC_BRIDGE_CAPTURE_STATUS(operation_status, br_set_fd(") == 1
bridge_init_compact = "".join(bridge_init_fn.split())
assert 'RC_BRIDGE_CAPTURE_STATUS(operation_status,nvram_set_int_temp("reload_svc_wl",0));' in bridge_init_compact
assert 'RC_BRIDGE_CAPTURE_STATUS(operation_status,nvram_set_int_temp("reload_svc_rt",0));' in bridge_init_compact
assert 'operation_status=nvram_set_int_temp("reload_svc_wl",0);' not in bridge_init_compact
assert 'operation_status=nvram_set_int_temp("reload_svc_rt",0);' not in bridge_init_compact
assert "test_reload_marker_write_failures_are_reported_and_aggregated" in bridge_policy_test
assert "assert(rc_bridge_init_result(&status) == ENOSPC);" in bridge_policy_test
assert "rc_bridge_init_operation_status(status, saved_errno)" in net_lan
assert "test_legacy_bridge_operation_errno_is_normalized_before_recording" in bridge_policy_test
assert "rc_bridge_init_operation_status(-1, ENETDOWN)" in bridge_policy_test
assert "rc_service_start_failure_errno(\n\t\tinterface_operation_status, interface_operation_errno)" in service_start_status_test

started_script_dispatch = 'start_detached_script("/etc/storage/started_script.sh", NULL)'
autostart_dispatch = 'start_detached_script("/usr/bin/autostart.sh", vpn_server_start_allowed ? "1" : "0")'
assert router.index('system("/usr/bin/copyscripts.sh")') < router.index(started_script_dispatch)
assert router.index(started_script_dispatch) < router.index(autostart_dispatch)
assert router.index(autostart_dispatch) < router.index("one or more boot service startup operations failed")
assert 'system("/etc/storage/started_script.sh &")' not in router
assert 'system("/usr/bin/autostart.sh &")' not in router
assert router.index("one or more boot service startup operations failed") < router.rindex("return init_router_result_require_firewall_containment(")
assert "copyscripts_ca_status=0" in copyscripts
assert "if ! install_ca_trust_store; then" in copyscripts
assert "copyscripts_ca_status=1" in copyscripts
assert "copyscripts_seed_status=0" in copyscripts
seed_body = copyscripts.split("seed_storage_file() {", 1)[1].split("\n}", 1)[0]
assert seed_body.count("return 1") == seed_body.count("copyscripts_seed_status=1")
frp_seed = copyscripts.split('frp_script_path=', 1)[1].split('seed_storage_file "/etc_ro/caddy_script.sh"', 1)[0]
assert 'seed_storage_file "/etc_ro/frp_script.sh" "$frp_script_path" 700 1' in frp_seed
assert 'cp -f /etc_ro/frp_script.sh "$frp_script_path"' not in frp_seed
assert 'copyscripts_enforce_existing_mode=${4:-0}' in seed_body
assert seed_body.count('if [ "$copyscripts_enforce_existing_mode" = "1" ]') >= 2
ddns_seed = copyscripts.split('ddns_script_path=', 1)[1].split('seed_storage_file "/etc_ro/adbyby_adblack.sh"', 1)[0]
assert 'seed_storage_file "/etc_ro/ddns_script.sh" "$ddns_script_path" 755' in ddns_seed
assert 'cp -f /etc_ro/ddns_script.sh "$ddns_script_path"' not in ddns_seed
assert 'if [ "$copyscripts_ca_status" -ne 0 ] || [ "$copyscripts_seed_status" -ne 0 ]; then' in copyscripts
assert "copyscripts_seed_status" in copyscripts.split("exit 0", 1)[0]
assert '[ "$copyscripts_seed_status" -eq 1 ]' in (Path("trunk/user/scripts/tests/copyscripts_ca_status.sh")).read_text()
assert "sed -n '/copyscripts_ca_status.*copyscripts_seed_status/,/^exit 0$/p'" in (Path("trunk/user/scripts/tests/copyscripts_ca_status.sh")).read_text()
assert "autostart_status" in router and "started_script_status" in router
assert "init_router_status_is_ready" in result_policy and "init_router_status_is_degraded" in result_policy
for token in ("init_router_result_from_boot_status(0)", "init_router_result_from_boot_status(EIO)", "init_router_result_from_boot_status(-EINTR)", "init_router_status_is_ready(INIT_ROUTER_RESULT_DEGRADED)", "!init_router_status_is_ready(INIT_ROUTER_RESULT_FATAL)", "init_router_status_is_degraded(INIT_ROUTER_RESULT_DEGRADED)", "init_router_result_merge_sysctl_status(INIT_ROUTER_RESULT_READY, EIO)", "init_router_result_merge_sysctl_status(INIT_ROUTER_RESULT_FATAL, EIO)"):
    assert token in result_test, "missing router result regression: " + token
# The required script lives at /sbin and runs before PID 1 publishes its own PATH.
# Never let system() resolve this boot-critical command through inherited PATH.
dev_init_commands = re.findall(
    r'dev_init_wait_status\s*=\s*system\("([^"]+)"\);', loop)
assert dev_init_commands == ["/sbin/dev_init.sh", "/sbin/dev_init.sh -l"], (
    "PID 1 device initialization must use the absolute /sbin script path"
)
assert loop_compact.index("dev_init_wait_status = system") < loop_compact.index("init_router()")
assert '#include "init_mdev_retry_policy.h"' in init
assert "pid1_signal_alarm_schedule_earliest" in signal_policy
assert "pid1_signal_alarm_schedule_earliest_with_ops" in signal_policy
assert "pid1_signal_itimer_deadline_is_earlier(&current_timer, delay)" in signal_policy
assert "test_pid1_alarm_schedule_uses_precise_deadlines" in signal_test
assert "init_schedule_alarm_earliest(unsigned int seconds)" in init
assert "mdev_status = init_mdev();" in loop
assert "init_mdev_retry_state_begin(&mdev_retry_state, dev_init_status" in loop
assert "init_mdev_retry_state_record_result(&mdev_retry_state" in loop
assert loop.count("init_schedule_alarm_earliest(INIT_MDEV_RETRY_DELAY_SECONDS)") == 2
assert loop_compact.index("usr1_block_status = control_signal(SIGUSR1, SIG_BLOCK)") < loop_compact.index("init_signals(&usr1_handler_status, &sigchld_handler_status, &optional_signal_status, &sigusr2_handler_status)")
assert loop_compact.index("init_signals(&usr1_handler_status, &sigchld_handler_status, &optional_signal_status, &sigusr2_handler_status)") < loop_compact.index("init_schedule_alarm_earliest(INIT_MDEV_RETRY_DELAY_SECONDS)")
alarm_block = loop_compact[loop_compact.index("if (signal_state.alarm_pending)"):]
assert alarm_block.index("init_mdev_retry_state_record_result") < alarm_block.index("on_deferred_hotplug_dev")
assert "dev_init.sh already completed mdev -s" in alarm_block
assert "dev_init_status == 0 && mdev_init_status != 0" in retry_policy
for token in ("-EIO", "-EAGAIN", "INIT_MDEV_RETRY_DELAY_SECONDS == 5",
              "PID 1 deferred mdev hotplug recovery policy: PASS"):
    assert token in retry_test
assert "init_mdev_retry_policy.h" in workflow
push_paths, pull_request_section = workflow.split("  pull_request:", 1)
pull_paths = pull_request_section.split("\njobs:", 1)[0]
for path in ("trunk/user/rc/src/boot_device_node_policy.h",
             "trunk/user/rc/src/tests/boot_device_node_policy.c"):
    assert push_paths.count(path) == 1 and pull_paths.count(path) == 1
push_paths, pull_request_section = workflow.split("  pull_request:", 1)
pull_paths = pull_request_section.split("\njobs:", 1)[0]
for path in ("trunk/user/rc/src/init_router_result_policy.h",
             "trunk/user/rc/src/tests/init_router_result_policy.c",
             "trunk/user/rc/src/tcp_tweaks_policy.h",
             "trunk/user/rc/src/tests/tcp_tweaks_policy.c",
             "trunk/user/rc/src/libc_gai_policy.h",
             "trunk/user/rc/src/tests/libc_gai_policy.c"):
    assert push_paths.count(path) == 1 and pull_paths.count(path) == 1, (
        "Process workflow must watch router result policy exactly once: " + path)
assert "init-router-result-policy" in workflow
assert "tcp-tweaks-policy" in workflow
assert "libc-gai-policy" in workflow
assert "trunk/user/rc/src/tests/init_mdev_retry_policy.c" in workflow
assert "mount_status=1" in shell_test and "chmod_status=1" in shell_test

console_setup = c_function(init, "setup_term(void)")
console_init = c_function(init, "init_console(int create_session)")
recovery_shell = c_function(init, "run_shell(int timeout, int nowait, int sigchld_handler_status)")
assert '#include "pid1_console_policy.h"' in init
assert "return pid1_console_configure(STDIN_FILENO, tcgetattr, tcsetattr);" in console_setup
assert "tcgetattr(" not in console_setup
assert "tcsetattr(" not in console_setup
assert "int console_available = 1;" in console_init
assert "console_available = 0;" in console_init
assert "if (console_available && attach_status == 0)" in console_init
assert "if (create_session)" in console_init
assert "if (setsid() < 0)" in console_init
assert "console_status = init_console(0);" in loop and "if (console_status != 0)" in loop
assert "console_status = init_console(1);" in recovery_shell
assert "pid1_console_attach(" in console_init
assert "console_available ? init_console_take_control : NULL" in console_init
assert "console_available ? tcsetpgrp : NULL" in console_init
assert "cannot attach recovery shell console" in console_init
assert "pid1_console_attach" in console_policy
for token in ("duplicate_fd(fd, descriptors[i])", "TIOCSCTTY",
              "set_foreground(STDIN_FILENO, foreground_group)",
              "errno > 0 ? errno : EIO"):
    assert token in console_policy
for token in ("test_attach_requires_complete_standard_io_and_terminal_setup",
              "duplicate_failure_target = STDOUT_FILENO", "claim_status = -1",
              "foreground_status = -1", "TIOCSCTTY", "STDERR_FILENO"):
    assert token in console_test, "missing PID 1 console attach regression: " + token
assert "terminal_status = setup_term();" in console_init
assert "if (ret == 0)" in console_init and "ret = terminal_status;" in console_init
assert 'console_status = init_console(1);' in recovery_shell
assert "recovery shell aborted: console setup failed" in recovery_shell
assert "_exit(125);" in recovery_shell
exec_failure = recovery_shell.split("execve(SYS_SHELL", 1)[1]
assert "_exit(exec_error);" in exec_failure
assert "exit(errno);" not in exec_failure
assert "int exec_error = errno > 0 ? errno : EIO;" in exec_failure
for token in ("fake_getattr", "fake_setattr", "getter_errno = 0",
              "setter_errno = 0", "setter_calls == 0", "== EIO",
              "CBAUD", "HUPCL", "TCSANOW"):
    assert token in console_test, "missing PID 1 console regression: " + token
assert "pid1_console_configure" in console_policy


mdev_init = c_function(init, "init_mdev(void)")
cleanup_blocks = re.findall(
    r"if \(init_mdev_config_remove_staged\(&staged\) != 0\) \{(.*?)\n\t\t\}",
    mdev_init, re.S)
assert len(cleanup_blocks) == 2, "both mdev configuration failure paths need final cleanup"
for cleanup in cleanup_blocks:
    assert "init_mdev_config_release_parent(&staged)" in cleanup
    assert "stage_name" in cleanup, "unlinked stage must remain diagnosable"
release_parent = c_function(
    mdev_config_policy, "init_mdev_config_release_parent(")
assert "stage->directory_fd = -1;" in release_parent
assert "close(directory_fd)" in release_parent
assert "stage->stage_name[0] = '\\0';" not in release_parent
for token in ("unlink_failures = 2",
              "init_mdev_config_release_parent(&stage)",
              "fcntl(parent_fd, F_GETFD)", "errno == EBADF"):
    assert token in mdev_config_test, "missing persistent mdev cleanup regression: " + token
assert mdev_config_test.count("unlink_failures = 2") >= 2
assert "trunk/user/rc/src/tests/init_mdev_config_file.c" in mdev_workflow
assert "Build and run mdev config publication regression" in mdev_workflow

print("PID 1 required boot environment gating integration: PASS")

nodes = c_function(init, "init_nodes(int *optional_status)")
node_prepare = c_function(init, "init_optional_device_node(const char *path, dev_t device)")
node_recorder = c_function(init, "init_nodes_record_optional_status(int first_status, const char *path,")
loop = c_function(init, "init_main_loop(void)")
loop_compact = " ".join(loop.split())
loop_minified = "".join(loop.split())
sysctl = c_function(init, "init_sysctl(void)")
sysctl_recorder = c_function(init, "init_sysctl_record_status(")
router = c_function(rc, "init_router(void)")

router_mode_setup = c_function(rc, "nvram_convert_misc_values(void)")
assert '#include "router_mode_nvram_policy.h"' in rc
assert "rc_router_mode_nvram_configure" in router_mode_policy
assert "api_result = nvram_get_checked(\"sw_mode\", &sw_mode_value);" in router_mode_setup
assert "status = rc_router_mode_nvram_read_status(" in router_mode_setup
assert "rc_router_mode_parse(sw_mode_value)" in router_mode_setup
assert "rc_router_mode_parse" in router_mode_policy
assert "test_router_mode_parser_rejects_noncanonical_values" in router_mode_test
assert "test_router_mode_parser_rejects_noncanonical_values();" in router_mode_test
read_call = router_mode_setup.index("api_result = nvram_get_checked(")
read_status = router_mode_setup.index("status = rc_router_mode_nvram_read_status(", read_call)
read_error = router_mode_setup.index("if (status != 0)", read_status)
read_return = router_mode_setup.index("return status;", read_error)
mode_call = router_mode_setup.index("status = rc_router_mode_nvram_configure(")
assert read_call < read_status < read_error < read_return < mode_call
assert "test_checked_read_status_distinguishes_absence_from_backend_failure" in router_mode_test
assert "test_checked_read_status_distinguishes_absence_from_backend_failure();" in router_mode_test
mode_call = router_mode_setup.index("status = rc_router_mode_nvram_configure(")
mode_error = router_mode_setup.index("if (status != 0)", mode_call)
mode_return = router_mode_setup.index("return status;", mode_error)
mode_led = router_mode_setup.index("LED_CONTROL", mode_call)
assert mode_call < mode_error < mode_return < mode_led
assert "nvram_set_int(\"wan_nat_x\"" not in router_mode_setup
assert 'nvram_set("wan_route_x"' not in router_mode_setup
assert 'nvram_set_int("sw_mode"' not in router_mode_setup
for case in (
    "test_gateway_mode_publishes_nat_and_route",
    "test_router_mode_disables_nat_and_keeps_routed_path",
    "test_access_point_mode_only_publishes_bridged_route",
    "test_unknown_mode_is_published_as_gateway_before_dependent_values",
    "test_each_required_write_failure_aborts_the_sequence",
    "test_invalid_arguments_do_not_write_nvram",
):
    assert case in router_mode_test and case + "();" in router_mode_test
legacy_migration = c_function(rc, "nvram_convert_old_params(int *changed)")
assert '#include "rc_nvram_legacy_migration_policy.h"' in rc
assert "rc_nvram_legacy_publish_then_unset" in rc
assert "nvram_migrate_legacy_front_leds(changed)" in legacy_migration
for source_key, target_key in (("pppoe_dhcp_route", "wan_pppoe_man"), ("mr_ttl_fix", "wan_ttl_fix"), ("wan_heartbeat_x", "wan_ppp_peer"), ("wan_3g_pin", "modem_pin")):
    assert '"' + source_key + '"' in legacy_migration and '"' + target_key + '"' in legacy_migration
assert "test_first_write_failure_keeps_source" in legacy_migration_test
assert "test_later_write_failure_keeps_source" in legacy_migration_test
assert "test_unset_failure_is_reported" in legacy_migration_test
assert "status != 0" in legacy_migration_policy
migration_call = router.index("nvram_convert_old_params(&legacy_migration_changed)")
defaults_call = router.index("nvram_need_commit = nvram_restore_defaults(&nvram_restore_optional_status);")
assert migration_call < defaults_call
assert "legacy_migration_status != 0" in router[migration_call:defaults_call]
assert "INIT_ROUTER_RESULT_FATAL" in router[migration_call:defaults_call]
commit_flag = router.index("if (legacy_migration_changed)")
assert commit_flag < router.index("get_eeprom_params();")
assert "nvram_need_commit = 1;" in router[commit_flag:commit_flag + 100]

assert '#include "boot_device_node_policy.h"' in init
assert "mknod(path, S_IFCHR | RC_BOOT_DEVICE_NODE_MODE, device)" in node_prepare
assert "errno != EEXIST" in node_prepare
assert "lstat(path, &st)" in node_prepare
assert "rc_boot_device_node_is_secure(&st, device)" in node_prepare
assert "return -EPERM;" in node_prepare
assert "mknod(\"/dev/hwnat0\"" not in nodes and "mknod(\"/dev/crypto\"" not in nodes
assert "init_optional_device_node(\"/dev/hwnat0\"" in nodes
assert "init_optional_device_node(\"/dev/crypto\"" in nodes
assert "init_openvpn_tun_node()" in nodes
assert "init_nodes_record_optional_status" in nodes
assert "return nvram_result;" in nodes
assert "optional boot device" in node_recorder
assert "if (first_status == 0)" in node_recorder
assert 'nvram_node_result = init_nodes(&optional_node_status);' in loop
assert "init_router_result_first_error(early_boot_status, optional_node_status)" in " ".join(loop.split())
assert "init_router_result_first_error(early_boot_status, mdev_status)" in loop_compact
assert "init_router_result_first_error(early_boot_status, early_sysctl_status)" in loop_compact
assert "console_status = init_console(0);" in loop
assert "if (console_status != 0)" in loop
assert "init_router_result_first_error(early_boot_status, console_status)" in loop_compact
assert loop_compact.index("init_router_result_first_error(early_boot_status, optional_node_status)") < loop_compact.index("init_router_result_first_error(early_boot_status, mdev_status)") < loop_compact.index("init_router_result_first_error(early_boot_status, early_sysctl_status)") < loop_compact.index("console_status = init_console(0);") < loop_compact.index("init_router_result_first_error(early_boot_status, console_status)") < loop_compact.index("router_init_status = init_router();")
assert "rc_boot_device_node_is_secure" in boot_device_policy
for token in ("S_ISCHR", "st_rdev != expected_device", "st_nlink != 1",
              "(mode & 0600) != 0600", "(mode & 0111) != 0",
              "(mode & 07000) != 0"):
    assert token in boot_device_policy, "missing optional device-node policy: " + token
for token in ("rc_boot_device_node_is_secure(&st, expected)",
              "makedev(220, 0)", "makedev(220, 1)",
              "st.st_uid = 1000", "st.st_gid = 1000",
              "st.st_nlink = 2", "rc_boot_device_node_is_secure(NULL"):
    assert token in boot_device_test, "missing optional node policy regression: " + token
assert 'dev_init_wait_status = system("/sbin/dev_init.sh -l")' in loop
assert "if (dev_init_status != 0)" in loop
assert "router_ready = (dev_init_status == 0 && nvram_node_result == 0 && directory_status == 0 && session_status == 0 && environment_status == 0 && signal_status == 0 && init_router_status_is_ready(router_init_status))" in " ".join(loop.split())
signal_init = c_function(init, "init_signals(int *sigusr1_status, int *sigchld_handler_status,")
signal_init_compact = "".join(signal_init.split())
signal_installer = c_function(init, "init_signal_install_status(int first_status,")
signal_empty = c_function(init, "init_signal_set_empty(")
signal_add = c_function(init, "init_signal_set_add(")
signal_group = c_function(init, "init_signal_mask_add_group(")
assert "pid1_signal_install_action(sigaction, signal_number, action)" in signal_installer
assert "pid1_signal_status_merge(first_status, status)" in signal_installer
assert "pid1_signal_empty_set(sigemptyset, set)" in signal_empty
assert "pid1_signal_add_set(sigaddset, set, signal_number)" in signal_add
assert "init_signal_set_add(set, signals[i], operation)" in signal_group
assert "if(!sigusr1_status||!sigchld_handler_status||!optional_signal_status||!sigusr2_handler_status)" in signal_init_compact
assert "*sigchld_handler_status = EIO;" in signal_init
assert "*optional_signal_status = 0;" in signal_init
assert "*sigusr2_handler_status = EIO;" in signal_init
assert "signals_event[i] == SIGUSR2" in signal_init
assert "*sigusr2_handler_status = status" in signal_init
assert "*sigusr2_handler_status = mask_status" in signal_init
assert "*sigusr1_status = EIO" in signal_init
assert "signals_event[i] == SIGUSR1" in signal_init
assert "status = init_signal_install_status(0, signals_event[i], &sa)" in signal_init
assert "signals_event_required, ARRAY_SIZE(signals_event_required)" in signal_init
assert "pid1_signal_event_failure_is_optional(signals_event[i])" in signal_init
reserved_event = c_function(signal_policy, "pid1_signal_reserved_event_safety_status(int handler_status, int block_status)")
assert "handler_status == 0 || block_status == 0" in reserved_event
assert "return handler_status;" in reserved_event
assert "test_sigusr2_requires_handler_or_successful_block();" in signal_test
assert "*optional_signal_status = pid1_signal_status_merge( *optional_signal_status, status)" in " ".join(signal_init.split())
assert "test_optional_event_signal_failure_classification();" in signal_test
assert "*sigusr1_status = mask_status" in signal_init
for token in ("signals_fatal[i]", "signals_shutdown[i]", "SIGCHLD", "signals_event[i]"):
    assert token in signal_init, "PID 1 signal install group missing: " + token
for token in ("init_signal_set_empty", "init_signal_mask_add_group",
              "if (mask_status == 0)", "pid1_signal_status_merge(first_status, mask_status)"):
    assert token in signal_init, "PID 1 signal mask error propagation missing: " + token
assert "sigemptyset(&sa.sa_mask)" not in signal_init
assert "sigaddset(&sa.sa_mask" not in signal_init
assert "pid1_signal_empty_set" in signal_policy and "pid1_signal_add_set" in signal_policy
usr1_unblock_policy = c_function(signal_policy, "pid1_signal_usr1_unblock_allowed(")
console_shell_mode_policy = c_function(signal_policy, "pid1_signal_console_shell_async_allowed(")
assert "return sigchld_handler_status == 0 || reap_polling != 0;" in console_shell_mode_policy
console_shell_mask_policy = c_function(signal_policy, "pid1_signal_console_shell_sigchld_mask_required(")
assert "return sigchld_handler_status == 0;" in console_shell_mask_policy
assert "test_console_shell_sigchld_mask_is_required_only_with_handler();" in signal_test
assert "test_console_shell_async_mode_uses_handler_or_polling();" in signal_test
assert "test_sigchld_failure_requires_persistent_reap_polling();" in signal_test
poll_required_policy = c_function(signal_policy, "pid1_signal_reap_polling_required(")
assert "return sigchld_handler_status != 0;" in poll_required_policy
poll_resume_policy = c_function(signal_policy, "pid1_signal_reap_polling_can_resume(")
assert "sigchld_handler_status == 0 && mask_recovery_status == 0" in poll_resume_policy
assert "handler_status == 0 && block_status == 0" in usr1_unblock_policy
assert "pid1_signal_usr1_unblock_allowed(0, 0) == 1" in signal_test
assert "pid1_signal_usr1_unblock_allowed(EIO, 0) == 0" in signal_test
assert "pid1_signal_usr1_unblock_allowed(0, EACCES) == 0" in signal_test
child_shell = c_function(init, "run_shell(int timeout, int nowait, int sigchld_handler_status)")
child_shell_compact = "".join(child_shell.split())
assert "pid1_signal_record_console_shell(&signal_state,(sig_atomic_t)pid)" in child_shell_compact
assert "pid1_sync_child_wait_with(pid,&init_sync_recovery_shell_wait_ops,NULL)" in child_shell_compact
child_mask_gate_at = child_shell_compact.index(
    "if(nowait&&pid1_signal_console_shell_sigchld_mask_required(sigchld_handler_status))")
child_mask_at = child_shell_compact.index(
    "pid1_signal_empty_set(sigemptyset,&child_mask)", child_mask_gate_at)
child_add_at = child_shell_compact.index(
    "pid1_signal_add_set(sigaddset,&child_mask,SIGCHLD)", child_mask_at)
child_block_at = child_shell_compact.index(
    "pid1_signal_update_mask(sigprocmask,SIG_BLOCK,&child_mask,&saved_mask)", child_add_at)
child_fork_at = child_shell_compact.index("fork()", child_mask_gate_at)
child_publish_at = child_shell_compact.index(
    "pid1_signal_record_console_shell(&signal_state,(sig_atomic_t)pid)", child_fork_at)
child_restore_at = child_shell_compact.index(
    "pid1_signal_restore_child_mask_with_ops(sigprocmask,&saved_mask,&child_mask,&restore_status,&unblock_status)",
    child_publish_at)
assert child_mask_gate_at < child_mask_at < child_add_at < child_block_at < child_fork_at < child_publish_at < child_restore_at
assert "nowait=0;" in child_shell_compact[child_mask_at:child_fork_at]
child_restore_failure_at = child_shell_compact.index("if(mask_status!=0){", child_restore_at)
child_restore_return_at = child_shell_compact.index("returnpid;", child_restore_failure_at)
child_restore_failure = child_shell_compact[child_restore_failure_at:child_restore_return_at]
assert "pid1_sigchld_reap_polling=1;" in child_restore_failure
assert "signal_state.reap_pending=1;" in child_restore_failure
assert "pid1_sync_child_wait_with(" not in child_restore_failure
assert "sigemptyset(&child_mask)" not in child_shell_compact
assert "sigaddset(&child_mask,SIGCHLD)" not in child_shell_compact
for token in ("fake_signal_empty", "fake_signal_add", "fake_empty_errno = 0",
              "fake_add_errno = 0", "!= EIO", "!= EACCES", "!= ERANGE"):
    assert token in signal_test, "PID 1 signal mask unit case missing: " + token
assert "return first_status;" in signal_init
assert "signal_status = pid1_signal_status_merge(" in loop
assert "init_signals(&usr1_handler_status,&sigchld_handler_status,&optional_signal_status,&sigusr2_handler_status)" in loop_minified
assert "run_shell(0, pid1_signal_console_shell_async_allowed( sigchld_handler_status, pid1_sigchld_reap_polling), sigchld_handler_status)" in " ".join(loop.split())
assert "usr1_block_status = control_signal(SIGUSR1, SIG_BLOCK)" in loop
assert loop_minified.index("usr1_block_status=control_signal(SIGUSR1,SIG_BLOCK)") < loop_minified.index("init_signals(&usr1_handler_status,&sigchld_handler_status,&optional_signal_status,&sigusr2_handler_status)")
assert "pid1_signal_usr1_unblock_allowed(usr1_handler_status, usr1_block_status)" in loop_compact
assert loop_compact.index("pid1_signal_usr1_unblock_allowed(usr1_handler_status, usr1_block_status)") < loop_compact.index("control_signal(SIGUSR1, SIG_UNBLOCK)")
assert "signal_status != 0" in loop and "PID 1 signal setup incomplete" in loop
assert "signal_status == 0 && init_mdev_retry_state_is_pending" in loop
assert "router_init_status = INIT_ROUTER_RESULT_FATAL;" in loop
assert "if (dev_init_status == 0 && nvram_node_result == 0 && directory_status == 0 && session_status == 0 && environment_status == 0 && signal_status == 0)" in loop_compact
assert "router_init_status = init_router();" in loop
assert "early_sysctl_status = init_sysctl();" in loop
assert "init_router_result_merge_sysctl_status" in loop
assert "init_router_result_merge_boot_status" in loop
assert "init_router_result_first_error(early_boot_status, mdev_status)" in loop_compact
assert loop_compact.index("router_init_status = init_router();") < loop_compact.index("init_router_result_merge_sysctl_status")
assert loop_compact.index("init_router_result_merge_sysctl_status") < loop_compact.index("init_router_result_merge_boot_status")
assert loop_compact.index("init_router_result_merge_boot_status") < loop_compact.index("router_ready =")
assert "init_mdev_retry_state_is_pending(&mdev_retry_state)" in loop
assert "return first_status;" in sysctl
assert "early boot sysctl initialization failed" in sysctl_recorder
assert "if (first_status == 0)" in sysctl_recorder
for setting in (
    "/proc/sys/kernel/panic",
    "/proc/sys/net/core/rmem_max",
    "/proc/sys/net/core/wmem_max",
    "net.ipv4.conf.all.rp_filter",
    "/proc/sys/vm/min_free_kbytes",
    "/proc/sys/vm/overcommit_memory",
):
    assert setting in sysctl, "missing checked early sysctl: " + setting
assert "status = control_if_ipv6_all(0);" in sysctl
assert "status = set_tcp_tweaks();" in sysctl
assert 'init_sysctl_record_status(first_status, "TCP performance sysctls", status)' in sysctl
assert "int set_tcp_tweaks(void);" in rc_header
assert '#include "tcp_tweaks_policy.h"' in net
tcp_tweaks = c_function(net, "set_tcp_tweaks(void)")
assert "return rc_tcp_tweaks_apply(write_tcp_tweak, NULL);" in tcp_tweaks
for setting in ("tcp_fin_timeout", "tcp_keepalive_intvl", "tcp_keepalive_probes",
                "tcp_keepalive_time", "tcp_retries2", "tcp_syn_retries",
                "tcp_synack_retries", "tcp_tw_reuse", "tcp_rfc1337"):
    assert setting in tcp_policy
assert "test_failures_do_not_skip_later_tweaks_and_preserve_first_error" in tcp_test
assert "assert(writer.calls == RC_TCP_TWEAK_COUNT);" in tcp_test
assert "int set_libc_gai(int ipv4_first);" in rc_header
gai_writer = c_function(net, "write_libc_gai_precedence(void *context)")
gai_remover = c_function(net, "unlink_libc_gai_override(void *context)")
gai_function = c_function(net, "set_libc_gai(int ipv4_first)")
assert 'fput_string("/etc/gai.conf", "precedence ipv4\\n")' in gai_writer
assert 'unlink("/etc/gai.conf")' in gai_remover
assert "return rc_libc_gai_apply(ipv4_first" not in gai_function
assert "status = rc_libc_gai_apply(ipv4_first, write_libc_gai_precedence" in gai_function
assert "status = set_libc_gai(1);" in sysctl
assert 'init_sysctl_record_status(first_status, "/etc/gai.conf", status)' in sysctl
ipv6_init = c_function(net6, "init_ipv6_with_type_and_forwarding(int ipv6_type, int forwarding_enabled)")
ipv6_entry = c_function(net6, "init_ipv6(void)")
ipv6_restart = c_function(net6, "full_restart_ipv6_with_forwarding(int ipv6_type_old, int forwarding_enabled)")
assert "gai_status = set_libc_gai(" in ipv6_init
assert "rc_first_service_start_status(conf_status, gai_status)" in ipv6_init
assert "return init_ipv6_with_type(ipv6_type);" in ipv6_entry
assert "operation_status = set_libc_gai(1);" in ipv6_restart
assert "operation_status = set_libc_gai(0);" in ipv6_restart
ipv6_restart_compact = "".join(ipv6_restart.split())
assert ipv6_restart_compact.count("rc_service_start_record_first_failure(&restart_status,&restart_errno,") >= 30
assert "if(restart_errno!=0)" in ipv6_restart_compact
assert "rc_service_lifecycle_restore_errno(restart_errno);" in ipv6_restart_compact
assert "restart_status=rc_first_service_start_status(" not in ipv6_restart_compact
assert "test_disable_treats_missing_override_as_success" in gai_test
assert "status == ENOENT ? 0 : status" in gai_policy
assert "init_router_result_merge_boot_status" in result_policy
assert "return init_router_result_merge_boot_status(router_status, sysctl_status);" in result_policy
assert "init_router_result_first_error" in result_policy
for token in ("init_router_result_first_error(0, ENOENT)",
              "init_router_result_first_error(EACCES, EIO)",
              "assert(first_status == ENOENT)"):
    assert token in result_test, "chronological boot first-error regression missing: " + token
assert "init_router_result_merge_sysctl_status" in result_policy
assert "test_console_failure_degrades_without_blocking_router" in result_test
assert "test_console_failure_degrades_without_blocking_router();" in result_test
for required in (
    "init_router_result_merge_boot_status(INIT_ROUTER_RESULT_READY, EIO)",
    "init_router_result_merge_boot_status(INIT_ROUTER_RESULT_DEGRADED, 0)",
    "init_router_result_merge_boot_status(INIT_ROUTER_RESULT_FATAL, EIO)",
    "init_router_result_merge_boot_status(2, EIO)",
):
    assert required in result_test, "missing boot-result merge regression: " + required
assert "if (!router_ready)" in loop
assert "if (noconsole)" in loop
assert "Router startup failed; recovery shell unavailable" in loop
assert "Router startup failed; console recovery remains available" in loop
assert "else if (init_router_status_is_degraded(router_init_status))" in loop
assert loop_compact.index("if (!router_ready)") < loop_compact.index("if (noconsole)") < loop_compact.index("Router startup failed; recovery shell unavailable") < loop_compact.index("Router startup failed; console recovery remains available") < loop_compact.index("else if (init_router_status_is_degraded(router_init_status))")
assert "PID 1 event handling remains enabled" in loop
assert loop.count("router_init_status = init_router();") == 1
assert "if (router_ready)" in loop and "handle_notifications();" in loop
assert "if (router_ready)" in loop and "on_deferred_hotplug_dev();" in loop
assert '#include "init_router_result_policy.h"' in init
assert '#include "init_router_result_policy.h"' in rc
assert "return init_router_result_require_firewall_containment(" in router
# Keep the baseline fatal gates without pinning a total: switch-node safety
# adds legitimate early FATAL returns, validated by the dedicated checks above.
assert router.count("return INIT_ROUTER_RESULT_FATAL;") >= 6
assert "nvram_setup_status = nvram_convert_misc_values();" in router
wan0_setup_gate = router.split(
    "if (nvram_setup_status != 0)", 1
)[1].split("init_gpio_leds_buttons();", 1)[0]
assert "WAN0 NVRAM setup failed" in wan0_setup_gate
assert "return INIT_ROUTER_RESULT_FATAL;" in wan0_setup_gate
assert "return -1;" not in router
router_compact = "".join(router.split())
assert "int copyscripts_status, copyscripts_errno;" in router
assert "rc_first_service_start_status(boot_services_status,copyscripts_status)" in router_compact
# The dedicated errno-aware contract below binds both optional script callers.
assert "intled_notify_status,led_notify_errno,led_notify_error;" in router_compact
assert (
    "errno=0;led_notify_status=notify_leds_detect_link();"
    "led_notify_errno=errno;"
) in router_compact
led_notify_dispatch = router_compact.index(
    "led_notify_status=notify_leds_detect_link();"
)
led_notify_capture = router_compact.index(
    "led_notify_errno=errno;", led_notify_dispatch
)
led_notify_normalize = router_compact.index(
    "led_notify_error=rc_service_start_failure_errno("
    "led_notify_status,led_notify_errno);",
    led_notify_capture,
)
led_notify_log = router_compact.index(
    '"initialdetect_linkLEDrefreshnotificationfailed(status=%derrno=%d)"',
    led_notify_normalize,
)
led_notify_merge = router_compact.index(
    "rc_service_start_status_with_errno("
    "boot_services_status,led_notify_status,led_notify_errno)",
    led_notify_log,
)
optware_dispatch = router_compact.index(
    "optware_start_status=start_rwfs_optware();"
)
optware_capture = router_compact.index(
    "optware_start_errno=errno;", optware_dispatch
)
optware_log = router_compact.index(
    '"initialMTDOptwarestartupcouldnotbecompleted(status=%d,errno=%d)"',
    optware_capture,
)
optware_merge = router_compact.index(
    "rc_service_start_status_with_errno("
    "boot_services_status,optware_start_status,optware_start_errno)",
    optware_log,
)
assert (
    led_notify_dispatch < led_notify_capture < led_notify_normalize
    < led_notify_log < led_notify_merge < optware_dispatch
    < optware_capture < optware_log < optware_merge
), "PID1 must capture MTD Optware worker errno before logging and preserve it in boot status"
assert (
    "rc_first_service_start_status(boot_services_status,led_notify_status)"
    not in router_compact
)
assert (
    "rc_first_service_start_status(boot_services_status,optware_start_status)"
    not in router_compact
)
assert "test_pid1_optware_start_errno_reaches_boot_status" in service_start_status_test
assert router.index('system("/usr/bin/copyscripts.sh")') < router.index(started_script_dispatch)
assert router.index(started_script_dispatch) < router.index(autostart_dispatch)
assert router.index(autostart_dispatch) < router.index("one or more boot service startup operations failed")
assert 'system("/etc/storage/started_script.sh &")' not in router
assert 'system("/usr/bin/autostart.sh &")' not in router
assert router.index("one or more boot service startup operations failed") < router.rindex("return init_router_result_require_firewall_containment(")
assert "copyscripts_ca_status=0" in copyscripts
assert "if ! install_ca_trust_store; then" in copyscripts
assert "copyscripts_ca_status=1" in copyscripts
assert "copyscripts_seed_status=0" in copyscripts
seed_body = copyscripts.split("seed_storage_file() {", 1)[1].split("\n}", 1)[0]
assert seed_body.count("return 1") == seed_body.count("copyscripts_seed_status=1")
frp_seed = copyscripts.split('frp_script_path=', 1)[1].split('seed_storage_file "/etc_ro/caddy_script.sh"', 1)[0]
assert 'seed_storage_file "/etc_ro/frp_script.sh" "$frp_script_path" 700 1' in frp_seed
assert 'cp -f /etc_ro/frp_script.sh "$frp_script_path"' not in frp_seed
assert 'copyscripts_enforce_existing_mode=${4:-0}' in seed_body
assert seed_body.count('if [ "$copyscripts_enforce_existing_mode" = "1" ]') >= 2
ddns_seed = copyscripts.split('ddns_script_path=', 1)[1].split('seed_storage_file "/etc_ro/adbyby_adblack.sh"', 1)[0]
assert 'seed_storage_file "/etc_ro/ddns_script.sh" "$ddns_script_path" 755' in ddns_seed
assert 'cp -f /etc_ro/ddns_script.sh "$ddns_script_path"' not in ddns_seed
assert 'if [ "$copyscripts_ca_status" -ne 0 ] || [ "$copyscripts_seed_status" -ne 0 ]; then' in copyscripts
assert "copyscripts_seed_status" in copyscripts.split("exit 0", 1)[0]
assert '[ "$copyscripts_seed_status" -eq 1 ]' in (Path("trunk/user/scripts/tests/copyscripts_ca_status.sh")).read_text()
assert "sed -n '/copyscripts_ca_status.*copyscripts_seed_status/,/^exit 0$/p'" in (Path("trunk/user/scripts/tests/copyscripts_ca_status.sh")).read_text()
assert "autostart_status" in router and "started_script_status" in router
assert "init_router_status_is_ready" in result_policy and "init_router_status_is_degraded" in result_policy
for token in ("init_router_result_from_boot_status(0)", "init_router_result_from_boot_status(EIO)", "init_router_result_from_boot_status(-EINTR)", "init_router_status_is_ready(INIT_ROUTER_RESULT_DEGRADED)", "!init_router_status_is_ready(INIT_ROUTER_RESULT_FATAL)", "init_router_status_is_degraded(INIT_ROUTER_RESULT_DEGRADED)", "init_router_result_merge_sysctl_status(INIT_ROUTER_RESULT_READY, EIO)", "init_router_result_merge_sysctl_status(INIT_ROUTER_RESULT_FATAL, EIO)"):
    assert token in result_test, "missing router result regression: " + token
# The required script lives at /sbin and runs before PID 1 publishes its own PATH.
# Never let system() resolve this boot-critical command through inherited PATH.
dev_init_commands = re.findall(
    r'dev_init_wait_status\s*=\s*system\("([^"]+)"\);', loop)
assert dev_init_commands == ["/sbin/dev_init.sh", "/sbin/dev_init.sh -l"], (
    "PID 1 device initialization must use the absolute /sbin script path"
)
assert loop_compact.index("dev_init_wait_status = system") < loop_compact.index("init_router()")
assert '#include "init_mdev_retry_policy.h"' in init
assert "pid1_signal_alarm_schedule_earliest" in signal_policy
assert "pid1_signal_alarm_schedule_earliest_with_ops" in signal_policy
assert "pid1_signal_itimer_deadline_is_earlier(&current_timer, delay)" in signal_policy
assert "test_pid1_alarm_schedule_uses_precise_deadlines" in signal_test
assert "init_schedule_alarm_earliest(unsigned int seconds)" in init
assert "mdev_status = init_mdev();" in loop
assert "init_mdev_retry_state_begin(&mdev_retry_state, dev_init_status" in loop
assert "init_mdev_retry_state_record_result(&mdev_retry_state" in loop
assert loop.count("init_schedule_alarm_earliest(INIT_MDEV_RETRY_DELAY_SECONDS)") == 2
assert loop_compact.index("usr1_block_status = control_signal(SIGUSR1, SIG_BLOCK)") < loop_compact.index("init_signals(&usr1_handler_status, &sigchld_handler_status, &optional_signal_status, &sigusr2_handler_status)")
assert loop_compact.index("init_signals(&usr1_handler_status, &sigchld_handler_status, &optional_signal_status, &sigusr2_handler_status)") < loop_compact.index("init_schedule_alarm_earliest(INIT_MDEV_RETRY_DELAY_SECONDS)")
alarm_block = loop_compact[loop_compact.index("if (signal_state.alarm_pending)"):]
assert alarm_block.index("init_mdev_retry_state_record_result") < alarm_block.index("on_deferred_hotplug_dev")
assert "dev_init.sh already completed mdev -s" in alarm_block
assert "dev_init_status == 0 && mdev_init_status != 0" in retry_policy
for token in ("-EIO", "-EAGAIN", "INIT_MDEV_RETRY_DELAY_SECONDS == 5",
              "PID 1 deferred mdev hotplug recovery policy: PASS"):
    assert token in retry_test
assert "init_mdev_retry_policy.h" in workflow
push_paths, pull_request_section = workflow.split("  pull_request:", 1)
pull_paths = pull_request_section.split("\njobs:", 1)[0]
for path in ("trunk/user/rc/src/boot_device_node_policy.h",
             "trunk/user/rc/src/tests/boot_device_node_policy.c"):
    assert push_paths.count(path) == 1 and pull_paths.count(path) == 1
push_paths, pull_request_section = workflow.split("  pull_request:", 1)
pull_paths = pull_request_section.split("\njobs:", 1)[0]
for path in ("trunk/user/rc/src/init_router_result_policy.h",
             "trunk/user/rc/src/tests/init_router_result_policy.c",
             "trunk/user/rc/src/tcp_tweaks_policy.h",
             "trunk/user/rc/src/tests/tcp_tweaks_policy.c",
             "trunk/user/rc/src/libc_gai_policy.h",
             "trunk/user/rc/src/tests/libc_gai_policy.c"):
    assert push_paths.count(path) == 1 and pull_paths.count(path) == 1, (
        "Process workflow must watch router result policy exactly once: " + path)
assert "init-router-result-policy" in workflow
assert "tcp-tweaks-policy" in workflow
assert "libc-gai-policy" in workflow
assert "trunk/user/rc/src/tests/init_mdev_retry_policy.c" in workflow
assert "mount_status=1" in shell_test and "chmod_status=1" in shell_test

console_setup = c_function(init, "setup_term(void)")
console_init = c_function(init, "init_console(int create_session)")
recovery_shell = c_function(init, "run_shell(int timeout, int nowait, int sigchld_handler_status)")
assert '#include "pid1_console_policy.h"' in init
assert "return pid1_console_configure(STDIN_FILENO, tcgetattr, tcsetattr);" in console_setup
assert "tcgetattr(" not in console_setup
assert "tcsetattr(" not in console_setup
assert "int console_available = 1;" in console_init
assert "console_available = 0;" in console_init
assert "if (console_available && attach_status == 0)" in console_init
assert "if (create_session)" in console_init
assert "if (setsid() < 0)" in console_init
assert "console_status = init_console(0);" in loop and "if (console_status != 0)" in loop
assert "console_status = init_console(1);" in recovery_shell
assert "pid1_console_attach(" in console_init
assert "console_available ? init_console_take_control : NULL" in console_init
assert "console_available ? tcsetpgrp : NULL" in console_init
assert "cannot attach recovery shell console" in console_init
assert "pid1_console_attach" in console_policy
for token in ("duplicate_fd(fd, descriptors[i])", "TIOCSCTTY",
              "set_foreground(STDIN_FILENO, foreground_group)",
              "errno > 0 ? errno : EIO"):
    assert token in console_policy
for token in ("test_attach_requires_complete_standard_io_and_terminal_setup",
              "duplicate_failure_target = STDOUT_FILENO", "claim_status = -1",
              "foreground_status = -1", "TIOCSCTTY", "STDERR_FILENO"):
    assert token in console_test, "missing PID 1 console attach regression: " + token
assert "terminal_status = setup_term();" in console_init
assert "if (ret == 0)" in console_init and "ret = terminal_status;" in console_init
assert 'console_status = init_console(1);' in recovery_shell
assert "recovery shell aborted: console setup failed" in recovery_shell
assert "_exit(125);" in recovery_shell
exec_failure = recovery_shell.split("execve(SYS_SHELL", 1)[1]
assert "_exit(exec_error);" in exec_failure
assert "exit(errno);" not in exec_failure
assert "int exec_error = errno > 0 ? errno : EIO;" in exec_failure
for token in ("fake_getattr", "fake_setattr", "getter_errno = 0",
              "setter_errno = 0", "setter_calls == 0", "== EIO",
              "CBAUD", "HUPCL", "TCSANOW"):
    assert token in console_test, "missing PID 1 console regression: " + token
assert "pid1_console_configure" in console_policy

print("PID 1 required boot environment gating integration: PASS")

storage_time_restore = c_function(rc, "storage_load_time(void)")
storage_time_signature_start = rc.index("storage_load_time(void)")
assert "static int" in rc[max(0, storage_time_signature_start - 24):storage_time_signature_start]
assert "rc_storage_time_restore_open_status(fd, errno)" in storage_time_restore
assert "rc_storage_time_restore_operation_status(-1, errno, EIO)" in storage_time_restore
assert "rc_storage_time_restore_first_error(" in storage_time_restore
assert "return status;" in storage_time_restore
assert "return 0;" in storage_time_restore
assert "int storage_time_status = storage_load_time();" in router
storage_time_merge = re.search(
    r"rc_first_service_start_status\s*\(\s*boot_services_status\s*,\s*storage_time_status\s*\)",
    router)
assert storage_time_merge, "persisted-time restore status is not merged into boot_services_status"
storage_time_call = router.index("int storage_time_status = storage_load_time();")
assert storage_time_call < storage_time_merge.start(), (
    "persisted-time restore must precede its first-error boot status merge")
storage_time_policy = (root / "trunk/user/rc/src/storage_time_file_policy.h").read_text()
storage_time_test = (root / "trunk/user/rc/src/tests/storage_time_file_policy.c").read_text()
for token in ("rc_storage_time_restore_open_status",
              "rc_storage_time_restore_operation_status",
              "rc_storage_time_restore_first_error"):
    assert token in storage_time_policy and token in storage_time_test
for case in ("test_missing_persisted_file_is_optional_but_other_open_errors_are_not",
             "test_restore_syscall_failures_are_normalized",
             "test_later_restore_failure_does_not_mask_first_error"):
    assert case in storage_time_test and case + "();" in storage_time_test
storage_time_save = c_function(rc, "storage_save_time(time_t delta)")
assert '#include "config_file_sync.h"' in rc
file_sync = storage_time_save.index("config_file_sync_fd(fileno(fp))")
rename_sync = storage_time_save.index('rename(temp_path, "/etc/storage/system_time")')
parent_sync = storage_time_save.index('config_file_sync_parent("/etc/storage/system_time")')
assert file_sync < rename_sync < parent_sync, (
    "system-time publication must fsync file data before rename and fsync the parent directory after rename")
assert "if (config_file_sync_parent(\"/etc/storage/system_time\") != 0)" in storage_time_save
assert "test_parent_directory_sync_failure_is_reported_and_retry_succeeds" in storage_time_test
assert "test_parent_directory_sync_failure_is_reported_and_retry_succeeds();" in storage_time_test
assert "test_file_sync_retries_eintr_and_caps_retries" in storage_time_test
assert "test_file_sync_retries_eintr_and_caps_retries();" in storage_time_test
assert "CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U" in storage_time_test
assert "storage_time_file_fsync_eintr_failures" in storage_time_test

file_presence = c_function(common_ex, "check_if_file_exist_status(const char *filepath, int *exists)")
file_presence_policy_body = c_function(file_presence_policy, "rc_regular_file_presence_status(int stat_result, int saved_errno,")
router_init_for_script = c_function(rc, "init_router(void)")
router_init_script_compact = "".join(router_init_for_script.split())
assert '#include "file_presence_policy.h"' in common_ex
assert "stat(filepath, &stat_buf)" in file_presence
assert "rc_regular_file_presence_status(" in file_presence
assert "errno = status;" in file_presence
assert "saved_errno == ENOENT || saved_errno == ENOTDIR" in file_presence_policy_body
assert "saved_errno > 0 ? saved_errno : EIO" in file_presence_policy_body
assert 'check_if_file_exist_status("/etc/storage/started_script.sh",&started_script_exists)' in router_init_script_compact
assert "if(started_script_check_status!=0)" in router_init_script_compact
assert "elseif(started_script_exists)" in router_init_script_compact
assert "rc_first_service_start_status(boot_services_status,started_script_check_status)" in router_init_script_compact
assert "persistent user startup script exec failed" in router_init_for_script
for case in ("test_regular_file_is_reported_present", "test_non_regular_path_retains_legacy_absence_semantics", "test_missing_path_and_parent_are_optional_absence", "test_unexpected_stat_failures_are_propagated", "test_invalid_inputs_and_results_fail_closed"):
    assert case + "();" in file_presence_test and case in file_presence_test
print("PID 1 persistent startup-script inspection status propagation: PASS")

flash_firmware_for_shutdown = c_function(rc, "flash_firmware(void)")
flash_firmware_script_compact = "".join(flash_firmware_for_shutdown.split())
shutdown_router_for_script = c_function(rc, "shutdown_router(int level)")
shutdown_router_script_compact = "".join(shutdown_router_for_script.split())
assert "check_if_file_exist_status(script_name,&script_exists)" in flash_firmware_script_compact
assert "if(script_check_status!=0)" in flash_firmware_script_compact
assert "firmware_update_restore_background_services(&background_services)" in flash_firmware_script_compact
assert "errno=saved_errno;" in flash_firmware_script_compact
assert "if(script_exists)" in flash_firmware_script_compact
assert "check_if_file_exist(script_name)" not in flash_firmware_for_shutdown
assert "check_if_file_exist_status(script_name,&script_exists)" in shutdown_router_script_compact
assert "if(script_check_status!=0)" in shutdown_router_script_compact
assert "shutdown_script_status=script_check_status>0?script_check_status:EIO;" in shutdown_router_script_compact
assert "shutdown_script_status==0" in shutdown_router_script_compact
assert "check_if_file_exist(script_name)" not in shutdown_router_for_script
print("PID 1 shutdown-script inspection status propagation: PASS")

print("PID 1 persisted system-time boot-status propagation contract: PASS")

switch_link = c_function(net_lan, "switch_config_link(void)")
link_snapshot = c_function(net_lan, "lan_switch_link_nvram_snapshot(")
link_option_reader = c_function(
    net_lan, "lan_nvram_snapshot_link_option_status("
)
link_snapshot_compact = "".join(link_snapshot.split())
switch_link_compact = "".join(switch_link.split())
assert "nvram_safe_get_int(" not in switch_link
assert "lan_switch_link_nvram_snapshot(link_modes,flow_modes)" in switch_link_compact
assert "lan_nvram_get_link_option_status(" not in switch_link
assert "nvram_get_checked(" not in link_option_reader
assert "rc_wan_nvram_copy_value(" in link_option_reader
assert "lan_dhcp_snapshot_get" in link_option_reader
assert "rc_wan_nvram_legacy_int_range_status(" in link_option_reader
assert "rc_wan_nvram_legacy_int_range_status" in wan_nvram_policy
assert "test_legacy_checked_integer_range_preserves_defaults_and_read_errors" in wan_nvram_test
assert "test_legacy_checked_integer_range_preserves_defaults_and_read_errors();" in wan_nvram_test
link_begin = link_snapshot_compact.index("lan_dhcp_snapshot_begin(&transaction)")
link_wan = link_snapshot_compact.index('"ether_link_wan"')
link_wan_flow = link_snapshot_compact.index('"ether_flow_wan"')
link_lan = link_snapshot_compact.index('"ether_link_lan%d"')
link_lan_flow = link_snapshot_compact.index('"ether_flow_lan%d"')
link_end = link_snapshot_compact.index("lan_dhcp_snapshot_end(&transaction)")
assert link_begin < link_wan < link_wan_flow < link_lan < link_lan_flow < link_end
link_wan_apply = switch_link_compact.index("phy_set_link_port(SWAPI_PORT_WAN")
link_lan_apply = switch_link_compact.index("phy_set_link_port(SWAPI_PORT_LAN1+")
link_snapshot_call = switch_link_compact.index("lan_switch_link_nvram_snapshot(link_modes,flow_modes)")
assert link_snapshot_call < link_wan_apply < link_lan_apply
assert 'rc_bridge_init_record(&link_status, "WAN link control", operation_status);' in switch_link
assert 'rc_bridge_init_record(&link_status, "LAN link control", operation_status);' in switch_link
assert "return read_status;" in switch_link

print("Switch link transactional NVRAM snapshot and all-port preflight contract: PASS")

base_snapshot = c_function(net_lan, "lan_switch_base_nvram_snapshot(")
base_snapshot_compact = "".join(base_snapshot.split())
base_function = c_function(net_lan, "switch_config_base(void)")
base_function_compact = "".join(base_function.split())
base_begin = base_snapshot_compact.index("lan_dhcp_snapshot_begin(&transaction)")
base_jumbo = base_snapshot_compact.index('"ether_jumbo"')
base_green = base_snapshot_compact.index('"ether_green"')
base_eee = base_snapshot_compact.index('"ether_eee"')
base_end = base_snapshot_compact.index("lan_dhcp_snapshot_end(&transaction)")
assert base_begin < base_jumbo < base_green < base_eee < base_end
assert "nvram_get_checked(" not in base_snapshot
base_call = base_function_compact.index("lan_switch_base_nvram_snapshot(")
base_phy = base_function_compact.index("phy_jumbo_frames(")
assert base_call < base_phy

storm_snapshot = c_function(net_lan, "lan_switch_storm_nvram_snapshot(")
storm_snapshot_compact = "".join(storm_snapshot.split())
storm_function = c_function(net_lan, "switch_config_storm(void)")
storm_function_compact = "".join(storm_function.split())
storm_begin = storm_snapshot_compact.index("lan_dhcp_snapshot_begin(&transaction)")
storm_unicast = storm_snapshot_compact.index('"controlrate_unknown_unicast"')
storm_unknown_multicast = storm_snapshot_compact.index('"controlrate_unknown_multicast"')
storm_multicast = storm_snapshot_compact.index('"controlrate_multicast"')
storm_broadcast = storm_snapshot_compact.index('"controlrate_broadcast"')
storm_end = storm_snapshot_compact.index("lan_dhcp_snapshot_end(&transaction)")
assert storm_begin < storm_unicast < storm_unknown_multicast < storm_multicast < storm_broadcast < storm_end
assert "nvram_get_checked(" not in storm_snapshot
storm_call = storm_function_compact.index("lan_switch_storm_nvram_snapshot(")
storm_phy = storm_function_compact.index("phy_storm_unicast_unknown(")
assert storm_call < storm_phy


assert "init_router_result_from_chdir" in result_policy
assert "init_router_result_from_chdir(-1, ENOENT)" in result_test
assert "init_router_result_from_chdir(-1, 0)" in result_test
assert "if (dev_init_status == 0 && nvram_node_result == 0 && directory_status == 0 && session_status == 0 && environment_status == 0 && signal_status == 0)" in loop_compact
assert "router_init_status = init_router();" in loop
assert "early_sysctl_status = init_sysctl();" in loop
assert "init_router_result_merge_sysctl_status" in loop
assert "init_router_result_merge_boot_status" in loop
assert "init_router_result_first_error(early_boot_status, mdev_status)" in loop_compact
assert loop_compact.index("router_init_status = init_router();") < loop_compact.index("init_router_result_merge_sysctl_status")
assert loop_compact.index("init_router_result_merge_sysctl_status") < loop_compact.index("init_router_result_merge_boot_status")
assert loop_compact.index("init_router_result_merge_boot_status") < loop_compact.index("router_ready =")
assert "init_mdev_retry_state_is_pending(&mdev_retry_state)" in loop
assert "return first_status;" in sysctl
assert "early boot sysctl initialization failed" in sysctl_recorder
assert "if (first_status == 0)" in sysctl_recorder
for setting in (
    "/proc/sys/kernel/panic",
    "/proc/sys/net/core/rmem_max",
    "/proc/sys/net/core/wmem_max",
    "net.ipv4.conf.all.rp_filter",
    "/proc/sys/vm/min_free_kbytes",
    "/proc/sys/vm/overcommit_memory",
):
    assert setting in sysctl, "missing checked early sysctl: " + setting
assert "status = control_if_ipv6_all(0);" in sysctl
assert "status = set_tcp_tweaks();" in sysctl
assert 'init_sysctl_record_status(first_status, "TCP performance sysctls", status)' in sysctl
assert "int set_tcp_tweaks(void);" in rc_header
assert '#include "tcp_tweaks_policy.h"' in net
tcp_tweaks = c_function(net, "set_tcp_tweaks(void)")
assert "return rc_tcp_tweaks_apply(write_tcp_tweak, NULL);" in tcp_tweaks
for setting in ("tcp_fin_timeout", "tcp_keepalive_intvl", "tcp_keepalive_probes",
                "tcp_keepalive_time", "tcp_retries2", "tcp_syn_retries",
                "tcp_synack_retries", "tcp_tw_reuse", "tcp_rfc1337"):
    assert setting in tcp_policy
assert "test_failures_do_not_skip_later_tweaks_and_preserve_first_error" in tcp_test
assert "assert(writer.calls == RC_TCP_TWEAK_COUNT);" in tcp_test
assert "int set_libc_gai(int ipv4_first);" in rc_header
gai_writer = c_function(net, "write_libc_gai_precedence(void *context)")
gai_remover = c_function(net, "unlink_libc_gai_override(void *context)")
gai_function = c_function(net, "set_libc_gai(int ipv4_first)")
assert 'fput_string("/etc/gai.conf", "precedence ipv4\\n")' in gai_writer
assert 'unlink("/etc/gai.conf")' in gai_remover
assert "return rc_libc_gai_apply(ipv4_first" not in gai_function
assert "status = rc_libc_gai_apply(ipv4_first, write_libc_gai_precedence" in gai_function
assert "status = set_libc_gai(1);" in sysctl
assert 'init_sysctl_record_status(first_status, "/etc/gai.conf", status)' in sysctl
ipv6_init = c_function(net6, "init_ipv6_with_type_and_forwarding(int ipv6_type, int forwarding_enabled)")
ipv6_entry = c_function(net6, "init_ipv6(void)")
ipv6_restart = c_function(net6, "full_restart_ipv6_with_forwarding(int ipv6_type_old, int forwarding_enabled)")
assert "gai_status = set_libc_gai(" in ipv6_init
assert "rc_first_service_start_status(conf_status, gai_status)" in ipv6_init
assert "return init_ipv6_with_type(ipv6_type);" in ipv6_entry
assert "operation_status = set_libc_gai(1);" in ipv6_restart
assert "operation_status = set_libc_gai(0);" in ipv6_restart
ipv6_restart_compact = "".join(ipv6_restart.split())
assert ipv6_restart_compact.count("rc_service_start_record_first_failure(&restart_status,&restart_errno,") >= 30
assert "if(restart_errno!=0)" in ipv6_restart_compact
assert "rc_service_lifecycle_restore_errno(restart_errno);" in ipv6_restart_compact
assert "restart_status=rc_first_service_start_status(" not in ipv6_restart_compact
assert "test_disable_treats_missing_override_as_success" in gai_test
assert "status == ENOENT ? 0 : status" in gai_policy
assert "init_router_result_merge_boot_status" in result_policy
assert "return init_router_result_merge_boot_status(router_status, sysctl_status);" in result_policy
assert "init_router_result_first_error" in result_policy
for token in ("init_router_result_first_error(0, ENOENT)",
              "init_router_result_first_error(EACCES, EIO)",
              "assert(first_status == ENOENT)"):
    assert token in result_test, "chronological boot first-error regression missing: " + token
assert "init_router_result_merge_sysctl_status" in result_policy
assert "test_console_failure_degrades_without_blocking_router" in result_test
assert "test_console_failure_degrades_without_blocking_router();" in result_test
for required in (
    "init_router_result_merge_boot_status(INIT_ROUTER_RESULT_READY, EIO)",
    "init_router_result_merge_boot_status(INIT_ROUTER_RESULT_DEGRADED, 0)",
    "init_router_result_merge_boot_status(INIT_ROUTER_RESULT_FATAL, EIO)",
    "init_router_result_merge_boot_status(2, EIO)",
):
    assert required in result_test, "missing boot-result merge regression: " + required
assert "if (!router_ready)" in loop
assert "if (noconsole)" in loop
assert "Router startup failed; recovery shell unavailable" in loop
assert "Router startup failed; console recovery remains available" in loop
assert "else if (init_router_status_is_degraded(router_init_status))" in loop
assert loop_compact.index("if (!router_ready)") < loop_compact.index("if (noconsole)") < loop_compact.index("Router startup failed; recovery shell unavailable") < loop_compact.index("Router startup failed; console recovery remains available") < loop_compact.index("else if (init_router_status_is_degraded(router_init_status))")
assert "PID 1 event handling remains enabled" in loop
assert loop.count("router_init_status = init_router();") == 1
assert "if (router_ready)" in loop and "handle_notifications();" in loop
assert "if (router_ready)" in loop and "on_deferred_hotplug_dev();" in loop
assert '#include "init_router_result_policy.h"' in init
assert '#include "init_router_result_policy.h"' in rc
assert "return init_router_result_require_firewall_containment(" in router
# Additional fail-closed switch-node gates legitimately increase this count;
# their exact source integration is verified by the switch-device policy checks below.
assert router.count("return INIT_ROUTER_RESULT_FATAL;") >= 6
assert "nvram_setup_status = nvram_convert_misc_values();" in router
wan0_setup_gate = router.split(
    "if (nvram_setup_status != 0)", 1
)[1].split("init_gpio_leds_buttons();", 1)[0]
assert "WAN0 NVRAM setup failed" in wan0_setup_gate
assert "return INIT_ROUTER_RESULT_FATAL;" in wan0_setup_gate
assert "return -1;" not in router
router_compact = "".join(router.split())
for source, function_name in ((rtl_switch, "rtl8367_node_status(void)"),
                              (mtk_switch, "mtk_esw_node_status(void)")):
    node_status = c_function(source, function_name)
    assert "return rc_switch_device_node_ensure(" in node_status
assert "mknod(path, expected_mode, expected_device)" in switch_policy
assert "lstat(path, &st)" in switch_policy
assert "errno != EEXIST" in switch_policy
assert "st->st_uid != 0 || st->st_gid != 0 || st->st_nlink != 1" in switch_policy
assert "st->st_rdev != expected_device" in switch_policy
assert "test_accepts_expected_root_private_character_device" in switch_test
assert "test_rejects_wrong_type_and_device_number" in switch_test
assert "test_rejects_symlink_permissions_and_ownership" in switch_test
for probe in ("rtl8367_node_status", "mtk_esw_node_status"):
    probe_assignment = "status = " + probe + "();"
    probe_at = router.index(probe_assignment)
    status_declaration_at = router.rfind("int status;", 0, probe_at)
    errno_reset_at = router.rfind("errno = 0;", 0, probe_at)
    assert status_declaration_at >= 0
    assert status_declaration_at < errno_reset_at < probe_at
    assert not router[errno_reset_at + len("errno = 0;"):probe_at].strip()
    probe_return_at = router.index("return INIT_ROUTER_RESULT_FATAL;", probe_at)
    probe_failure = "".join(router[probe_at:probe_return_at].split())
    assert (
        "if(status!=0){intstatus_errno=rc_service_start_status_errno(status,errno);"
        "logmessage(LOGNAME," in probe_failure
        and "rc_service_lifecycle_restore_errno(status_errno);" in probe_failure
    )
assert "RTL8367 device node unavailable or unsafe" in router
assert "MediaTek switch device node unavailable or unsafe" in router
assert router.count("return INIT_ROUTER_RESULT_FATAL;") >= 2
assert "extern int rtl8367_node_status(void);" in rc
assert "extern int mtk_esw_node_status(void);" in rc

assert '#include "smp_affinity_policy.h"' in smp
irq_write = c_function(smp, "irq_affinity_set(int irq_num, int cpu)")
rps_write = c_function(smp, "rps_queue_set(const char *ifname, int cpu_mask)")
xps_write = c_function(smp, "xps_queue_set(const char *ifname, int cpu_mask)")
assert "return fput_int(proc_path, cpu);" in irq_write
assert "return fput_string(proc_path, cmx);" in rps_write
assert "return fput_string(proc_path, cmx);" in xps_write
assert "operation_status == ENOENT" in smp_policy
assert "first_status != 0 ? first_status : operation_status" in smp_policy
assert "test_optional_missing_nodes_do_not_degrade_startup" in smp_test
assert "test_real_write_errors_are_preserved" in smp_test
affinity = c_function(smp, "set_cpu_affinity(void)")
for call in ("irq_affinity_set(", "rps_queue_set(", "xps_queue_set("):
    assert call in affinity
# Interface discovery and queue writes all preserve the first non-optional error.
assert affinity.count("smp_affinity_record_status(status,") == 5
assert affinity.count("smp_affinity_probe_interface(") == 2
assert "if (probe_status != 0)" in affinity
assert "if (!interface_exists)" in affinity
assert "probe_errno == ENODEV || probe_errno == ENXIO" in smp_policy
assert "return probe_errno > 0 ? probe_errno : EIO;" in smp_policy
assert "test_interface_probe_distinguishes_absence_from_unknown" in smp_test
assert "test_interface_probe_distinguishes_absence_from_unknown();" in smp_test
assert "return status;" in affinity
pppoe_balancing = c_function(smp, "set_pppoe_balancing(void)")
assert pppoe_balancing.count("smp_affinity_record_status(status,") == 2
assert "return status;" in pppoe_balancing
assert "int affinity_status = set_cpu_affinity();" in router
assert "rc_first_service_start_status(boot_services_status,affinity_status)" in router_compact
assert "SMP CPU/IRQ/RPS/XPS affinity initialization incomplete" in router
ipup = c_function(net_ppp, "ipup_main(int argc, char **argv)")
assert "int rps_status = set_pppoe_balancing();" in ipup
assert "PPPoE RPS balancing initialization incomplete" in ipup
assert "return ppp_wan_ipup_finish_status(route_status, unlock_status);" in ipup
assert "int set_cpu_affinity(void);" in rc_header
assert "int set_pppoe_balancing(void);" in rc_header
assert "#define set_cpu_affinity() 0" in rc_header
assert "#define set_pppoe_balancing() 0" in rc_header
for case in ("test_optional_missing_nodes_do_not_degrade_startup",
             "test_real_write_errors_are_preserved"):
    assert case in smp_test and case + "();" in smp_test
assert "smp_affinity_policy.h" in workflow and "smp_affinity_policy.c" in workflow
assert "Compile and run SMP affinity status regression" in workflow
assert 'trunk/user/rc/src/smp.c' in workflow

assert "int copyscripts_status, copyscripts_errno;" in router
assert "rc_first_service_start_status(boot_services_status,copyscripts_status)" in router_compact
# Optional launchers are covered by errno-aware contracts below.
assert "intled_notify_status,led_notify_errno,led_notify_error;" in router_compact
assert (
    "errno=0;led_notify_status=notify_leds_detect_link();"
    "led_notify_errno=errno;"
) in router_compact
led_notify_dispatch = router_compact.index(
    "led_notify_status=notify_leds_detect_link();"
)
led_notify_capture = router_compact.index(
    "led_notify_errno=errno;", led_notify_dispatch
)
led_notify_normalize = router_compact.index(
    "led_notify_error=rc_service_start_failure_errno("
    "led_notify_status,led_notify_errno);",
    led_notify_capture,
)
led_notify_log = router_compact.index(
    '"initialdetect_linkLEDrefreshnotificationfailed(status=%derrno=%d)"',
    led_notify_normalize,
)
led_notify_merge = router_compact.index(
    "rc_service_start_status_with_errno("
    "boot_services_status,led_notify_status,led_notify_errno)",
    led_notify_log,
)
optware_dispatch = router_compact.index(
    "optware_start_status=start_rwfs_optware();"
)
optware_capture = router_compact.index(
    "optware_start_errno=errno;", optware_dispatch
)
optware_log = router_compact.index(
    '"initialMTDOptwarestartupcouldnotbecompleted(status=%d,errno=%d)"',
    optware_capture,
)
optware_merge = router_compact.index(
    "rc_service_start_status_with_errno("
    "boot_services_status,optware_start_status,optware_start_errno)",
    optware_log,
)
assert (
    led_notify_dispatch < led_notify_capture < led_notify_normalize
    < led_notify_log < led_notify_merge < optware_dispatch
    < optware_capture < optware_log < optware_merge
), "PID1 must capture MTD Optware worker errno before logging and preserve it in boot status"
assert (
    "rc_first_service_start_status(boot_services_status,led_notify_status)"
    not in router_compact
)
assert (
    "rc_first_service_start_status(boot_services_status,optware_start_status)"
    not in router_compact
)
assert "test_pid1_optware_start_errno_reaches_boot_status" in service_start_status_test
started_script_dispatch = 'start_detached_script("/etc/storage/started_script.sh", NULL)'
autostart_dispatch = 'start_detached_script("/usr/bin/autostart.sh", vpn_server_start_allowed ? "1" : "0")'
assert router.index('system("/usr/bin/copyscripts.sh")') < router.index(started_script_dispatch)
assert router.index(started_script_dispatch) < router.index(autostart_dispatch)
assert router.index(autostart_dispatch) < router.index("one or more boot service startup operations failed")
assert 'system("/etc/storage/started_script.sh &")' not in router
assert 'system("/usr/bin/autostart.sh &")' not in router
assert router.index("one or more boot service startup operations failed") < router.rindex("return init_router_result_require_firewall_containment(")
assert "copyscripts_ca_status=0" in copyscripts
assert "if ! install_ca_trust_store; then" in copyscripts
assert "copyscripts_ca_status=1" in copyscripts
assert "copyscripts_seed_status=0" in copyscripts
seed_body = copyscripts.split("seed_storage_file() {", 1)[1].split("\n}", 1)[0]
assert seed_body.count("return 1") == seed_body.count("copyscripts_seed_status=1")
frp_seed = copyscripts.split('frp_script_path=', 1)[1].split('seed_storage_file "/etc_ro/caddy_script.sh"', 1)[0]
assert 'seed_storage_file "/etc_ro/frp_script.sh" "$frp_script_path" 700 1' in frp_seed
assert 'cp -f /etc_ro/frp_script.sh "$frp_script_path"' not in frp_seed
assert 'copyscripts_enforce_existing_mode=${4:-0}' in seed_body
assert seed_body.count('if [ "$copyscripts_enforce_existing_mode" = "1" ]') >= 2
ddns_seed = copyscripts.split('ddns_script_path=', 1)[1].split('seed_storage_file "/etc_ro/adbyby_adblack.sh"', 1)[0]
assert 'seed_storage_file "/etc_ro/ddns_script.sh" "$ddns_script_path" 755' in ddns_seed
assert 'cp -f /etc_ro/ddns_script.sh "$ddns_script_path"' not in ddns_seed
assert 'if [ "$copyscripts_ca_status" -ne 0 ] || [ "$copyscripts_seed_status" -ne 0 ]; then' in copyscripts
assert "copyscripts_seed_status" in copyscripts.split("exit 0", 1)[0]
assert '[ "$copyscripts_seed_status" -eq 1 ]' in (Path("trunk/user/scripts/tests/copyscripts_ca_status.sh")).read_text()
assert "sed -n '/copyscripts_ca_status.*copyscripts_seed_status/,/^exit 0$/p'" in (Path("trunk/user/scripts/tests/copyscripts_ca_status.sh")).read_text()
assert "autostart_status" in router and "started_script_status" in router
assert "init_router_status_is_ready" in result_policy and "init_router_status_is_degraded" in result_policy
for token in ("init_router_result_from_boot_status(0)", "init_router_result_from_boot_status(EIO)", "init_router_result_from_boot_status(-EINTR)", "init_router_status_is_ready(INIT_ROUTER_RESULT_DEGRADED)", "!init_router_status_is_ready(INIT_ROUTER_RESULT_FATAL)", "init_router_status_is_degraded(INIT_ROUTER_RESULT_DEGRADED)", "init_router_result_merge_sysctl_status(INIT_ROUTER_RESULT_READY, EIO)", "init_router_result_merge_sysctl_status(INIT_ROUTER_RESULT_FATAL, EIO)"):
    assert token in result_test, "missing router result regression: " + token
# The required script lives at /sbin and runs before PID 1 publishes its own PATH.
# Never let system() resolve this boot-critical command through inherited PATH.
dev_init_commands = re.findall(
    r'dev_init_wait_status\s*=\s*system\("([^"]+)"\);', loop)
assert dev_init_commands == ["/sbin/dev_init.sh", "/sbin/dev_init.sh -l"], (
    "PID 1 device initialization must use the absolute /sbin script path"
)
assert loop_compact.index("dev_init_wait_status = system") < loop_compact.index("init_router()")
assert '#include "init_mdev_retry_policy.h"' in init
assert "pid1_signal_alarm_schedule_earliest" in signal_policy
assert "pid1_signal_alarm_schedule_earliest_with_ops" in signal_policy
assert "pid1_signal_itimer_deadline_is_earlier(&current_timer, delay)" in signal_policy
assert "test_pid1_alarm_schedule_uses_precise_deadlines" in signal_test
assert "init_schedule_alarm_earliest(unsigned int seconds)" in init
assert "mdev_status = init_mdev();" in loop
assert "init_mdev_retry_state_begin(&mdev_retry_state, dev_init_status" in loop
assert "init_mdev_retry_state_record_result(&mdev_retry_state" in loop
assert loop.count("init_schedule_alarm_earliest(INIT_MDEV_RETRY_DELAY_SECONDS)") == 2
assert loop_compact.index("usr1_block_status = control_signal(SIGUSR1, SIG_BLOCK)") < loop_compact.index("init_signals(&usr1_handler_status, &sigchld_handler_status, &optional_signal_status, &sigusr2_handler_status)")
assert loop_compact.index("init_signals(&usr1_handler_status, &sigchld_handler_status, &optional_signal_status, &sigusr2_handler_status)") < loop_compact.index("init_schedule_alarm_earliest(INIT_MDEV_RETRY_DELAY_SECONDS)")
alarm_block = loop_compact[loop_compact.index("if (signal_state.alarm_pending)"):]
assert alarm_block.index("init_mdev_retry_state_record_result") < alarm_block.index("on_deferred_hotplug_dev")
assert "dev_init.sh already completed mdev -s" in alarm_block
assert "dev_init_status == 0 && mdev_init_status != 0" in retry_policy
for token in ("-EIO", "-EAGAIN", "INIT_MDEV_RETRY_DELAY_SECONDS == 5",
              "PID 1 deferred mdev hotplug recovery policy: PASS"):
    assert token in retry_test
assert "init_mdev_retry_policy.h" in workflow
push_paths, pull_request_section = workflow.split("  pull_request:", 1)
pull_paths = pull_request_section.split("\njobs:", 1)[0]
for path in ("trunk/user/rc/src/boot_device_node_policy.h",
             "trunk/user/rc/src/tests/boot_device_node_policy.c"):
    assert push_paths.count(path) == 1 and pull_paths.count(path) == 1
push_paths, pull_request_section = workflow.split("  pull_request:", 1)
pull_paths = pull_request_section.split("\njobs:", 1)[0]
for path in ("trunk/user/rc/src/init_router_result_policy.h",
             "trunk/user/rc/src/tests/init_router_result_policy.c",
             "trunk/user/rc/src/tcp_tweaks_policy.h",
             "trunk/user/rc/src/tests/tcp_tweaks_policy.c",
             "trunk/user/rc/src/libc_gai_policy.h",
             "trunk/user/rc/src/tests/libc_gai_policy.c"):
    assert push_paths.count(path) == 1 and pull_paths.count(path) == 1, (
        "Process workflow must watch router result policy exactly once: " + path)
assert "init-router-result-policy" in workflow
assert "tcp-tweaks-policy" in workflow
assert "libc-gai-policy" in workflow
assert "trunk/user/rc/src/tests/init_mdev_retry_policy.c" in workflow
assert "mount_status=1" in shell_test and "chmod_status=1" in shell_test

console_setup = c_function(init, "setup_term(void)")
console_init = c_function(init, "init_console(int create_session)")
recovery_shell = c_function(init, "run_shell(int timeout, int nowait, int sigchld_handler_status)")
assert '#include "pid1_console_policy.h"' in init
assert "return pid1_console_configure(STDIN_FILENO, tcgetattr, tcsetattr);" in console_setup
assert "tcgetattr(" not in console_setup
assert "tcsetattr(" not in console_setup
assert "int console_available = 1;" in console_init
assert "console_available = 0;" in console_init
assert "if (console_available && attach_status == 0)" in console_init
assert "if (create_session)" in console_init
assert "if (setsid() < 0)" in console_init
assert "console_status = init_console(0);" in loop and "if (console_status != 0)" in loop
assert "console_status = init_console(1);" in recovery_shell
assert "pid1_console_attach(" in console_init
assert "console_available ? init_console_take_control : NULL" in console_init
assert "console_available ? tcsetpgrp : NULL" in console_init
assert "cannot attach recovery shell console" in console_init
assert "pid1_console_attach" in console_policy
for token in ("duplicate_fd(fd, descriptors[i])", "TIOCSCTTY",
              "set_foreground(STDIN_FILENO, foreground_group)",
              "errno > 0 ? errno : EIO"):
    assert token in console_policy
for token in ("test_attach_requires_complete_standard_io_and_terminal_setup",
              "duplicate_failure_target = STDOUT_FILENO", "claim_status = -1",
              "foreground_status = -1", "TIOCSCTTY", "STDERR_FILENO"):
    assert token in console_test, "missing PID 1 console attach regression: " + token
assert "terminal_status = setup_term();" in console_init
assert "if (ret == 0)" in console_init and "ret = terminal_status;" in console_init
assert 'console_status = init_console(1);' in recovery_shell
assert "recovery shell aborted: console setup failed" in recovery_shell
assert "_exit(125);" in recovery_shell
exec_failure = recovery_shell.split("execve(SYS_SHELL", 1)[1]
assert "_exit(exec_error);" in exec_failure
assert "exit(errno);" not in exec_failure
assert "int exec_error = errno > 0 ? errno : EIO;" in exec_failure
for token in ("fake_getattr", "fake_setattr", "getter_errno = 0",
              "setter_errno = 0", "setter_calls == 0", "== EIO",
              "CBAUD", "HUPCL", "TCSANOW"):
    assert token in console_test, "missing PID 1 console regression: " + token
assert "pid1_console_configure" in console_policy


mdev_init = c_function(init, "init_mdev(void)")
cleanup_blocks = re.findall(
    r"if \(init_mdev_config_remove_staged\(&staged\) != 0\) \{(.*?)\n\t\t\}",
    mdev_init, re.S)
assert len(cleanup_blocks) == 2, "both mdev configuration failure paths need final cleanup"
for cleanup in cleanup_blocks:
    assert "init_mdev_config_release_parent(&staged)" in cleanup
    assert "stage_name" in cleanup, "unlinked stage must remain diagnosable"
release_parent = c_function(
    mdev_config_policy, "init_mdev_config_release_parent(")
assert "stage->directory_fd = -1;" in release_parent
assert "close(directory_fd)" in release_parent
assert "stage->stage_name[0] = '\\0';" not in release_parent
for token in ("unlink_failures = 2",
              "init_mdev_config_release_parent(&stage)",
              "fcntl(parent_fd, F_GETFD)", "errno == EBADF"):
    assert token in mdev_config_test, "missing persistent mdev cleanup regression: " + token
assert mdev_config_test.count("unlink_failures = 2") >= 2
assert "trunk/user/rc/src/tests/init_mdev_config_file.c" in mdev_workflow
assert "Build and run mdev config publication regression" in mdev_workflow

print("PID 1 required boot environment gating integration: PASS")

nodes = c_function(init, "init_nodes(int *optional_status)")
node_prepare = c_function(init, "init_optional_device_node(const char *path, dev_t device)")
node_recorder = c_function(init, "init_nodes_record_optional_status(int first_status, const char *path,")
loop = c_function(init, "init_main_loop(void)")
loop_compact = " ".join(loop.split())
loop_minified = "".join(loop.split())
sysctl = c_function(init, "init_sysctl(void)")
sysctl_recorder = c_function(init, "init_sysctl_record_status(")
router = c_function(rc, "init_router(void)")

router_mode_setup = c_function(rc, "nvram_convert_misc_values(void)")
assert '#include "router_mode_nvram_policy.h"' in rc
assert "rc_router_mode_nvram_configure" in router_mode_policy
assert "api_result = nvram_get_checked(\"sw_mode\", &sw_mode_value);" in router_mode_setup
assert "status = rc_router_mode_nvram_read_status(" in router_mode_setup
assert "rc_router_mode_parse(sw_mode_value)" in router_mode_setup
assert "rc_router_mode_parse" in router_mode_policy
assert "test_router_mode_parser_rejects_noncanonical_values" in router_mode_test
assert "test_router_mode_parser_rejects_noncanonical_values();" in router_mode_test
read_call = router_mode_setup.index("api_result = nvram_get_checked(")
read_status = router_mode_setup.index("status = rc_router_mode_nvram_read_status(", read_call)
read_error = router_mode_setup.index("if (status != 0)", read_status)
read_return = router_mode_setup.index("return status;", read_error)
mode_call = router_mode_setup.index("status = rc_router_mode_nvram_configure(")
assert read_call < read_status < read_error < read_return < mode_call
assert "test_checked_read_status_distinguishes_absence_from_backend_failure" in router_mode_test
assert "test_checked_read_status_distinguishes_absence_from_backend_failure();" in router_mode_test
mode_call = router_mode_setup.index("status = rc_router_mode_nvram_configure(")
mode_error = router_mode_setup.index("if (status != 0)", mode_call)
mode_return = router_mode_setup.index("return status;", mode_error)
mode_led = router_mode_setup.index("LED_CONTROL", mode_call)
assert mode_call < mode_error < mode_return < mode_led
assert "nvram_set_int(\"wan_nat_x\"" not in router_mode_setup
assert 'nvram_set("wan_route_x"' not in router_mode_setup
assert 'nvram_set_int("sw_mode"' not in router_mode_setup
for case in (
    "test_gateway_mode_publishes_nat_and_route",
    "test_router_mode_disables_nat_and_keeps_routed_path",
    "test_access_point_mode_only_publishes_bridged_route",
    "test_unknown_mode_is_published_as_gateway_before_dependent_values",
    "test_each_required_write_failure_aborts_the_sequence",
    "test_invalid_arguments_do_not_write_nvram",
):
    assert case in router_mode_test and case + "();" in router_mode_test
legacy_migration = c_function(rc, "nvram_convert_old_params(int *changed)")
assert '#include "rc_nvram_legacy_migration_policy.h"' in rc
assert "rc_nvram_legacy_publish_then_unset" in rc
assert "nvram_migrate_legacy_front_leds(changed)" in legacy_migration
for source_key, target_key in (("pppoe_dhcp_route", "wan_pppoe_man"), ("mr_ttl_fix", "wan_ttl_fix"), ("wan_heartbeat_x", "wan_ppp_peer"), ("wan_3g_pin", "modem_pin")):
    assert '"' + source_key + '"' in legacy_migration and '"' + target_key + '"' in legacy_migration
assert "test_first_write_failure_keeps_source" in legacy_migration_test
assert "test_later_write_failure_keeps_source" in legacy_migration_test
assert "test_unset_failure_is_reported" in legacy_migration_test
assert "status != 0" in legacy_migration_policy
migration_call = router.index("nvram_convert_old_params(&legacy_migration_changed)")
defaults_call = router.index("nvram_need_commit = nvram_restore_defaults(&nvram_restore_optional_status);")
assert migration_call < defaults_call
assert "legacy_migration_status != 0" in router[migration_call:defaults_call]
assert "INIT_ROUTER_RESULT_FATAL" in router[migration_call:defaults_call]
commit_flag = router.index("if (legacy_migration_changed)")
assert commit_flag < router.index("get_eeprom_params();")
assert "nvram_need_commit = 1;" in router[commit_flag:commit_flag + 100]

assert '#include "boot_device_node_policy.h"' in init
assert "mknod(path, S_IFCHR | RC_BOOT_DEVICE_NODE_MODE, device)" in node_prepare
assert "errno != EEXIST" in node_prepare
assert "lstat(path, &st)" in node_prepare
assert "rc_boot_device_node_is_secure(&st, device)" in node_prepare
assert "return -EPERM;" in node_prepare
assert "mknod(\"/dev/hwnat0\"" not in nodes and "mknod(\"/dev/crypto\"" not in nodes
assert "init_optional_device_node(\"/dev/hwnat0\"" in nodes
assert "init_optional_device_node(\"/dev/crypto\"" in nodes
assert "init_openvpn_tun_node()" in nodes
assert "init_nodes_record_optional_status" in nodes
assert "return nvram_result;" in nodes
assert "optional boot device" in node_recorder
assert "if (first_status == 0)" in node_recorder
assert 'nvram_node_result = init_nodes(&optional_node_status);' in loop
assert "init_router_result_first_error(early_boot_status, optional_node_status)" in " ".join(loop.split())
assert "init_router_result_first_error(early_boot_status, mdev_status)" in loop_compact
assert "init_router_result_first_error(early_boot_status, early_sysctl_status)" in loop_compact
assert "console_status = init_console(0);" in loop
assert "if (console_status != 0)" in loop
assert "init_router_result_first_error(early_boot_status, console_status)" in loop_compact
assert loop_compact.index("init_router_result_first_error(early_boot_status, optional_node_status)") < loop_compact.index("init_router_result_first_error(early_boot_status, mdev_status)") < loop_compact.index("init_router_result_first_error(early_boot_status, early_sysctl_status)") < loop_compact.index("console_status = init_console(0);") < loop_compact.index("init_router_result_first_error(early_boot_status, console_status)") < loop_compact.index("router_init_status = init_router();")
assert "rc_boot_device_node_is_secure" in boot_device_policy
for token in ("S_ISCHR", "st_rdev != expected_device", "st_nlink != 1",
              "(mode & 0600) != 0600", "(mode & 0111) != 0",
              "(mode & 07000) != 0"):
    assert token in boot_device_policy, "missing optional device-node policy: " + token
for token in ("rc_boot_device_node_is_secure(&st, expected)",
              "makedev(220, 0)", "makedev(220, 1)",
              "st.st_uid = 1000", "st.st_gid = 1000",
              "st.st_nlink = 2", "rc_boot_device_node_is_secure(NULL"):
    assert token in boot_device_test, "missing optional node policy regression: " + token
assert 'dev_init_wait_status = system("/sbin/dev_init.sh -l")' in loop
assert "if (dev_init_status != 0)" in loop
assert "router_ready = (dev_init_status == 0 && nvram_node_result == 0 && directory_status == 0 && session_status == 0 && environment_status == 0 && signal_status == 0 && init_router_status_is_ready(router_init_status))" in " ".join(loop.split())
signal_init = c_function(init, "init_signals(int *sigusr1_status, int *sigchld_handler_status,")
signal_init_compact = "".join(signal_init.split())
signal_installer = c_function(init, "init_signal_install_status(int first_status,")
signal_empty = c_function(init, "init_signal_set_empty(")
signal_add = c_function(init, "init_signal_set_add(")
signal_group = c_function(init, "init_signal_mask_add_group(")
assert "pid1_signal_install_action(sigaction, signal_number, action)" in signal_installer
assert "pid1_signal_status_merge(first_status, status)" in signal_installer
assert "pid1_signal_empty_set(sigemptyset, set)" in signal_empty
assert "pid1_signal_add_set(sigaddset, set, signal_number)" in signal_add
assert "init_signal_set_add(set, signals[i], operation)" in signal_group
assert "if(!sigusr1_status||!sigchld_handler_status||!optional_signal_status||!sigusr2_handler_status)" in signal_init_compact
assert "*sigchld_handler_status = EIO;" in signal_init
assert "*optional_signal_status = 0;" in signal_init
assert "*sigusr2_handler_status = EIO;" in signal_init
assert "signals_event[i] == SIGUSR2" in signal_init
assert "*sigusr2_handler_status = status" in signal_init
assert "*sigusr2_handler_status = mask_status" in signal_init
assert "*sigusr1_status = EIO" in signal_init
assert "signals_event[i] == SIGUSR1" in signal_init
assert "status = init_signal_install_status(0, signals_event[i], &sa)" in signal_init
assert "signals_event_required, ARRAY_SIZE(signals_event_required)" in signal_init
assert "pid1_signal_event_failure_is_optional(signals_event[i])" in signal_init
reserved_event = c_function(signal_policy, "pid1_signal_reserved_event_safety_status(int handler_status, int block_status)")
assert "handler_status == 0 || block_status == 0" in reserved_event
assert "return handler_status;" in reserved_event
assert "test_sigusr2_requires_handler_or_successful_block();" in signal_test
assert "*optional_signal_status = pid1_signal_status_merge( *optional_signal_status, status)" in " ".join(signal_init.split())
assert "test_optional_event_signal_failure_classification();" in signal_test
assert "*sigusr1_status = mask_status" in signal_init
for token in ("signals_fatal[i]", "signals_shutdown[i]", "SIGCHLD", "signals_event[i]"):
    assert token in signal_init, "PID 1 signal install group missing: " + token
for token in ("init_signal_set_empty", "init_signal_mask_add_group",
              "if (mask_status == 0)", "pid1_signal_status_merge(first_status, mask_status)"):
    assert token in signal_init, "PID 1 signal mask error propagation missing: " + token
assert "sigemptyset(&sa.sa_mask)" not in signal_init
assert "sigaddset(&sa.sa_mask" not in signal_init
assert "pid1_signal_empty_set" in signal_policy and "pid1_signal_add_set" in signal_policy
usr1_unblock_policy = c_function(signal_policy, "pid1_signal_usr1_unblock_allowed(")
console_shell_mode_policy = c_function(signal_policy, "pid1_signal_console_shell_async_allowed(")
assert "return sigchld_handler_status == 0 || reap_polling != 0;" in console_shell_mode_policy
console_shell_mask_policy = c_function(signal_policy, "pid1_signal_console_shell_sigchld_mask_required(")
assert "return sigchld_handler_status == 0;" in console_shell_mask_policy
assert "test_console_shell_sigchld_mask_is_required_only_with_handler();" in signal_test
assert "test_console_shell_async_mode_uses_handler_or_polling();" in signal_test
assert "test_sigchld_failure_requires_persistent_reap_polling();" in signal_test
poll_required_policy = c_function(signal_policy, "pid1_signal_reap_polling_required(")
assert "return sigchld_handler_status != 0;" in poll_required_policy
poll_resume_policy = c_function(signal_policy, "pid1_signal_reap_polling_can_resume(")
assert "sigchld_handler_status == 0 && mask_recovery_status == 0" in poll_resume_policy
assert "handler_status == 0 && block_status == 0" in usr1_unblock_policy
assert "pid1_signal_usr1_unblock_allowed(0, 0) == 1" in signal_test
assert "pid1_signal_usr1_unblock_allowed(EIO, 0) == 0" in signal_test
assert "pid1_signal_usr1_unblock_allowed(0, EACCES) == 0" in signal_test
child_shell = c_function(init, "run_shell(int timeout, int nowait, int sigchld_handler_status)")
child_shell_compact = "".join(child_shell.split())
assert "pid1_signal_record_console_shell(&signal_state,(sig_atomic_t)pid)" in child_shell_compact
assert "pid1_sync_child_wait_with(pid,&init_sync_recovery_shell_wait_ops,NULL)" in child_shell_compact
child_mask_gate_at = child_shell_compact.index(
    "if(nowait&&pid1_signal_console_shell_sigchld_mask_required(sigchld_handler_status))")
child_mask_at = child_shell_compact.index(
    "pid1_signal_empty_set(sigemptyset,&child_mask)", child_mask_gate_at)
child_add_at = child_shell_compact.index(
    "pid1_signal_add_set(sigaddset,&child_mask,SIGCHLD)", child_mask_at)
child_block_at = child_shell_compact.index(
    "pid1_signal_update_mask(sigprocmask,SIG_BLOCK,&child_mask,&saved_mask)", child_add_at)
child_fork_at = child_shell_compact.index("fork()", child_mask_gate_at)
child_publish_at = child_shell_compact.index(
    "pid1_signal_record_console_shell(&signal_state,(sig_atomic_t)pid)", child_fork_at)
child_restore_at = child_shell_compact.index(
    "pid1_signal_restore_child_mask_with_ops(sigprocmask,&saved_mask,&child_mask,&restore_status,&unblock_status)",
    child_publish_at)
assert child_mask_gate_at < child_mask_at < child_add_at < child_block_at < child_fork_at < child_publish_at < child_restore_at
assert "nowait=0;" in child_shell_compact[child_mask_at:child_fork_at]
child_restore_failure_at = child_shell_compact.index("if(mask_status!=0){", child_restore_at)
child_restore_return_at = child_shell_compact.index("returnpid;", child_restore_failure_at)
child_restore_failure = child_shell_compact[child_restore_failure_at:child_restore_return_at]
assert "pid1_sigchld_reap_polling=1;" in child_restore_failure
assert "signal_state.reap_pending=1;" in child_restore_failure
assert "pid1_sync_child_wait_with(" not in child_restore_failure
assert "sigemptyset(&child_mask)" not in child_shell_compact
assert "sigaddset(&child_mask,SIGCHLD)" not in child_shell_compact
for token in ("fake_signal_empty", "fake_signal_add", "fake_empty_errno = 0",
              "fake_add_errno = 0", "!= EIO", "!= EACCES", "!= ERANGE"):
    assert token in signal_test, "PID 1 signal mask unit case missing: " + token
assert "return first_status;" in signal_init
assert "signal_status = pid1_signal_status_merge(" in loop
assert "init_signals(&usr1_handler_status,&sigchld_handler_status,&optional_signal_status,&sigusr2_handler_status)" in loop_minified
assert "run_shell(0, pid1_signal_console_shell_async_allowed( sigchld_handler_status, pid1_sigchld_reap_polling), sigchld_handler_status)" in " ".join(loop.split())
assert "usr1_block_status = control_signal(SIGUSR1, SIG_BLOCK)" in loop
assert loop_minified.index("usr1_block_status=control_signal(SIGUSR1,SIG_BLOCK)") < loop_minified.index("init_signals(&usr1_handler_status,&sigchld_handler_status,&optional_signal_status,&sigusr2_handler_status)")
assert "pid1_signal_usr1_unblock_allowed(usr1_handler_status, usr1_block_status)" in loop_compact
assert loop_compact.index("pid1_signal_usr1_unblock_allowed(usr1_handler_status, usr1_block_status)") < loop_compact.index("control_signal(SIGUSR1, SIG_UNBLOCK)")
assert "signal_status != 0" in loop and "PID 1 signal setup incomplete" in loop
assert "signal_status == 0 && init_mdev_retry_state_is_pending" in loop
assert "router_init_status = INIT_ROUTER_RESULT_FATAL;" in loop
assert "if (dev_init_status == 0 && nvram_node_result == 0 && directory_status == 0 && session_status == 0 && environment_status == 0 && signal_status == 0)" in loop_compact
assert "router_init_status = init_router();" in loop
assert "early_sysctl_status = init_sysctl();" in loop
assert "init_router_result_merge_sysctl_status" in loop
assert "init_router_result_merge_boot_status" in loop
assert "init_router_result_first_error(early_boot_status, mdev_status)" in loop_compact
assert loop_compact.index("router_init_status = init_router();") < loop_compact.index("init_router_result_merge_sysctl_status")
assert loop_compact.index("init_router_result_merge_sysctl_status") < loop_compact.index("init_router_result_merge_boot_status")
assert loop_compact.index("init_router_result_merge_boot_status") < loop_compact.index("router_ready =")
assert "init_mdev_retry_state_is_pending(&mdev_retry_state)" in loop
assert "return first_status;" in sysctl
assert "early boot sysctl initialization failed" in sysctl_recorder
assert "if (first_status == 0)" in sysctl_recorder
for setting in (
    "/proc/sys/kernel/panic",
    "/proc/sys/net/core/rmem_max",
    "/proc/sys/net/core/wmem_max",
    "net.ipv4.conf.all.rp_filter",
    "/proc/sys/vm/min_free_kbytes",
    "/proc/sys/vm/overcommit_memory",
):
    assert setting in sysctl, "missing checked early sysctl: " + setting
assert "status = control_if_ipv6_all(0);" in sysctl
assert "status = set_tcp_tweaks();" in sysctl
assert 'init_sysctl_record_status(first_status, "TCP performance sysctls", status)' in sysctl
assert "int set_tcp_tweaks(void);" in rc_header
assert '#include "tcp_tweaks_policy.h"' in net
tcp_tweaks = c_function(net, "set_tcp_tweaks(void)")
assert "return rc_tcp_tweaks_apply(write_tcp_tweak, NULL);" in tcp_tweaks
for setting in ("tcp_fin_timeout", "tcp_keepalive_intvl", "tcp_keepalive_probes",
                "tcp_keepalive_time", "tcp_retries2", "tcp_syn_retries",
                "tcp_synack_retries", "tcp_tw_reuse", "tcp_rfc1337"):
    assert setting in tcp_policy
assert "test_failures_do_not_skip_later_tweaks_and_preserve_first_error" in tcp_test
assert "assert(writer.calls == RC_TCP_TWEAK_COUNT);" in tcp_test
assert "int set_libc_gai(int ipv4_first);" in rc_header
gai_writer = c_function(net, "write_libc_gai_precedence(void *context)")
gai_remover = c_function(net, "unlink_libc_gai_override(void *context)")
gai_function = c_function(net, "set_libc_gai(int ipv4_first)")
assert 'fput_string("/etc/gai.conf", "precedence ipv4\\n")' in gai_writer
assert 'unlink("/etc/gai.conf")' in gai_remover
assert "return rc_libc_gai_apply(ipv4_first" not in gai_function
assert "status = rc_libc_gai_apply(ipv4_first, write_libc_gai_precedence" in gai_function
assert "status = set_libc_gai(1);" in sysctl
assert 'init_sysctl_record_status(first_status, "/etc/gai.conf", status)' in sysctl
ipv6_init = c_function(net6, "init_ipv6_with_type_and_forwarding(int ipv6_type, int forwarding_enabled)")
ipv6_entry = c_function(net6, "init_ipv6(void)")
ipv6_restart = c_function(net6, "full_restart_ipv6_with_forwarding(int ipv6_type_old, int forwarding_enabled)")
assert "gai_status = set_libc_gai(" in ipv6_init
assert "rc_first_service_start_status(conf_status, gai_status)" in ipv6_init
assert "return init_ipv6_with_type(ipv6_type);" in ipv6_entry
assert "operation_status = set_libc_gai(1);" in ipv6_restart
assert "operation_status = set_libc_gai(0);" in ipv6_restart
ipv6_restart_compact = "".join(ipv6_restart.split())
assert ipv6_restart_compact.count("rc_service_start_record_first_failure(&restart_status,&restart_errno,") >= 30
assert "if(restart_errno!=0)" in ipv6_restart_compact
assert "rc_service_lifecycle_restore_errno(restart_errno);" in ipv6_restart_compact
assert "restart_status=rc_first_service_start_status(" not in ipv6_restart_compact
assert "test_disable_treats_missing_override_as_success" in gai_test
assert "status == ENOENT ? 0 : status" in gai_policy
assert "init_router_result_merge_boot_status" in result_policy
assert "return init_router_result_merge_boot_status(router_status, sysctl_status);" in result_policy
assert "init_router_result_first_error" in result_policy
for token in ("init_router_result_first_error(0, ENOENT)",
              "init_router_result_first_error(EACCES, EIO)",
              "assert(first_status == ENOENT)"):
    assert token in result_test, "chronological boot first-error regression missing: " + token
assert "init_router_result_merge_sysctl_status" in result_policy
assert "test_console_failure_degrades_without_blocking_router" in result_test
assert "test_console_failure_degrades_without_blocking_router();" in result_test
for required in (
    "init_router_result_merge_boot_status(INIT_ROUTER_RESULT_READY, EIO)",
    "init_router_result_merge_boot_status(INIT_ROUTER_RESULT_DEGRADED, 0)",
    "init_router_result_merge_boot_status(INIT_ROUTER_RESULT_FATAL, EIO)",
    "init_router_result_merge_boot_status(2, EIO)",
):
    assert required in result_test, "missing boot-result merge regression: " + required
assert "if (!router_ready)" in loop
assert "if (noconsole)" in loop
assert "Router startup failed; recovery shell unavailable" in loop
assert "Router startup failed; console recovery remains available" in loop
assert "else if (init_router_status_is_degraded(router_init_status))" in loop
assert loop_compact.index("if (!router_ready)") < loop_compact.index("if (noconsole)") < loop_compact.index("Router startup failed; recovery shell unavailable") < loop_compact.index("Router startup failed; console recovery remains available") < loop_compact.index("else if (init_router_status_is_degraded(router_init_status))")
assert "PID 1 event handling remains enabled" in loop
assert loop.count("router_init_status = init_router();") == 1
assert "if (router_ready)" in loop and "handle_notifications();" in loop
assert "if (router_ready)" in loop and "on_deferred_hotplug_dev();" in loop
assert '#include "init_router_result_policy.h"' in init
assert '#include "init_router_result_policy.h"' in rc
assert "return init_router_result_require_firewall_containment(" in router
# Keep the baseline fatal gates without pinning a total: switch-node safety
# adds legitimate early FATAL returns, validated by the dedicated checks above.
assert router.count("return INIT_ROUTER_RESULT_FATAL;") >= 6
assert "nvram_setup_status = nvram_convert_misc_values();" in router
wan0_setup_gate = router.split(
    "if (nvram_setup_status != 0)", 1
)[1].split("init_gpio_leds_buttons();", 1)[0]
assert "WAN0 NVRAM setup failed" in wan0_setup_gate
assert "return INIT_ROUTER_RESULT_FATAL;" in wan0_setup_gate
assert "return -1;" not in router
router_compact = "".join(router.split())
assert "int copyscripts_status, copyscripts_errno;" in router
assert "rc_first_service_start_status(boot_services_status,copyscripts_status)" in router_compact
# Optional launchers are covered by errno-aware contracts below.
assert "intled_notify_status,led_notify_errno,led_notify_error;" in router_compact
assert (
    "errno=0;led_notify_status=notify_leds_detect_link();"
    "led_notify_errno=errno;"
) in router_compact
led_notify_dispatch = router_compact.index(
    "led_notify_status=notify_leds_detect_link();"
)
led_notify_capture = router_compact.index(
    "led_notify_errno=errno;", led_notify_dispatch
)
led_notify_normalize = router_compact.index(
    "led_notify_error=rc_service_start_failure_errno("
    "led_notify_status,led_notify_errno);",
    led_notify_capture,
)
led_notify_log = router_compact.index(
    '"initialdetect_linkLEDrefreshnotificationfailed(status=%derrno=%d)"',
    led_notify_normalize,
)
led_notify_merge = router_compact.index(
    "rc_service_start_status_with_errno("
    "boot_services_status,led_notify_status,led_notify_errno)",
    led_notify_log,
)
optware_dispatch = router_compact.index(
    "optware_start_status=start_rwfs_optware();"
)
optware_capture = router_compact.index(
    "optware_start_errno=errno;", optware_dispatch
)
optware_log = router_compact.index(
    '"initialMTDOptwarestartupcouldnotbecompleted(status=%d,errno=%d)"',
    optware_capture,
)
optware_merge = router_compact.index(
    "rc_service_start_status_with_errno("
    "boot_services_status,optware_start_status,optware_start_errno)",
    optware_log,
)
assert (
    led_notify_dispatch < led_notify_capture < led_notify_normalize
    < led_notify_log < led_notify_merge < optware_dispatch
    < optware_capture < optware_log < optware_merge
), "PID1 must capture MTD Optware worker errno before logging and preserve it in boot status"
assert (
    "rc_first_service_start_status(boot_services_status,led_notify_status)"
    not in router_compact
)
assert (
    "rc_first_service_start_status(boot_services_status,optware_start_status)"
    not in router_compact
)
assert "test_pid1_optware_start_errno_reaches_boot_status" in service_start_status_test
assert router.index('system("/usr/bin/copyscripts.sh")') < router.index(started_script_dispatch)
assert router.index(started_script_dispatch) < router.index(autostart_dispatch)
assert router.index(autostart_dispatch) < router.index("one or more boot service startup operations failed")
assert 'system("/etc/storage/started_script.sh &")' not in router
assert 'system("/usr/bin/autostart.sh &")' not in router
assert router.index("one or more boot service startup operations failed") < router.rindex("return init_router_result_require_firewall_containment(")
assert "copyscripts_ca_status=0" in copyscripts
assert "if ! install_ca_trust_store; then" in copyscripts
assert "copyscripts_ca_status=1" in copyscripts
assert "copyscripts_seed_status=0" in copyscripts
seed_body = copyscripts.split("seed_storage_file() {", 1)[1].split("\n}", 1)[0]
assert seed_body.count("return 1") == seed_body.count("copyscripts_seed_status=1")
frp_seed = copyscripts.split('frp_script_path=', 1)[1].split('seed_storage_file "/etc_ro/caddy_script.sh"', 1)[0]
assert 'seed_storage_file "/etc_ro/frp_script.sh" "$frp_script_path" 700 1' in frp_seed
assert 'cp -f /etc_ro/frp_script.sh "$frp_script_path"' not in frp_seed
assert 'copyscripts_enforce_existing_mode=${4:-0}' in seed_body
assert seed_body.count('if [ "$copyscripts_enforce_existing_mode" = "1" ]') >= 2
ddns_seed = copyscripts.split('ddns_script_path=', 1)[1].split('seed_storage_file "/etc_ro/adbyby_adblack.sh"', 1)[0]
assert 'seed_storage_file "/etc_ro/ddns_script.sh" "$ddns_script_path" 755' in ddns_seed
assert 'cp -f /etc_ro/ddns_script.sh "$ddns_script_path"' not in ddns_seed
assert 'if [ "$copyscripts_ca_status" -ne 0 ] || [ "$copyscripts_seed_status" -ne 0 ]; then' in copyscripts
assert "copyscripts_seed_status" in copyscripts.split("exit 0", 1)[0]
assert '[ "$copyscripts_seed_status" -eq 1 ]' in (Path("trunk/user/scripts/tests/copyscripts_ca_status.sh")).read_text()
assert "sed -n '/copyscripts_ca_status.*copyscripts_seed_status/,/^exit 0$/p'" in (Path("trunk/user/scripts/tests/copyscripts_ca_status.sh")).read_text()
assert "autostart_status" in router and "started_script_status" in router
assert "init_router_status_is_ready" in result_policy and "init_router_status_is_degraded" in result_policy
for token in ("init_router_result_from_boot_status(0)", "init_router_result_from_boot_status(EIO)", "init_router_result_from_boot_status(-EINTR)", "init_router_status_is_ready(INIT_ROUTER_RESULT_DEGRADED)", "!init_router_status_is_ready(INIT_ROUTER_RESULT_FATAL)", "init_router_status_is_degraded(INIT_ROUTER_RESULT_DEGRADED)", "init_router_result_merge_sysctl_status(INIT_ROUTER_RESULT_READY, EIO)", "init_router_result_merge_sysctl_status(INIT_ROUTER_RESULT_FATAL, EIO)"):
    assert token in result_test, "missing router result regression: " + token
# The required script lives at /sbin and runs before PID 1 publishes its own PATH.
# Never let system() resolve this boot-critical command through inherited PATH.
dev_init_commands = re.findall(
    r'dev_init_wait_status\s*=\s*system\("([^"]+)"\);', loop)
assert dev_init_commands == ["/sbin/dev_init.sh", "/sbin/dev_init.sh -l"], (
    "PID 1 device initialization must use the absolute /sbin script path"
)
assert loop_compact.index("dev_init_wait_status = system") < loop_compact.index("init_router()")
assert '#include "init_mdev_retry_policy.h"' in init
assert "pid1_signal_alarm_schedule_earliest" in signal_policy
assert "pid1_signal_alarm_schedule_earliest_with_ops" in signal_policy
assert "pid1_signal_itimer_deadline_is_earlier(&current_timer, delay)" in signal_policy
assert "test_pid1_alarm_schedule_uses_precise_deadlines" in signal_test
assert "init_schedule_alarm_earliest(unsigned int seconds)" in init
assert "mdev_status = init_mdev();" in loop
assert "init_mdev_retry_state_begin(&mdev_retry_state, dev_init_status" in loop
assert "init_mdev_retry_state_record_result(&mdev_retry_state" in loop
assert loop.count("init_schedule_alarm_earliest(INIT_MDEV_RETRY_DELAY_SECONDS)") == 2
assert loop_compact.index("usr1_block_status = control_signal(SIGUSR1, SIG_BLOCK)") < loop_compact.index("init_signals(&usr1_handler_status, &sigchld_handler_status, &optional_signal_status, &sigusr2_handler_status)")
assert loop_compact.index("init_signals(&usr1_handler_status, &sigchld_handler_status, &optional_signal_status, &sigusr2_handler_status)") < loop_compact.index("init_schedule_alarm_earliest(INIT_MDEV_RETRY_DELAY_SECONDS)")
alarm_block = loop_compact[loop_compact.index("if (signal_state.alarm_pending)"):]
assert alarm_block.index("init_mdev_retry_state_record_result") < alarm_block.index("on_deferred_hotplug_dev")
assert "dev_init.sh already completed mdev -s" in alarm_block
assert "dev_init_status == 0 && mdev_init_status != 0" in retry_policy
for token in ("-EIO", "-EAGAIN", "INIT_MDEV_RETRY_DELAY_SECONDS == 5",
              "PID 1 deferred mdev hotplug recovery policy: PASS"):
    assert token in retry_test
assert "init_mdev_retry_policy.h" in workflow
push_paths, pull_request_section = workflow.split("  pull_request:", 1)
pull_paths = pull_request_section.split("\njobs:", 1)[0]
for path in ("trunk/user/rc/src/boot_device_node_policy.h",
             "trunk/user/rc/src/tests/boot_device_node_policy.c"):
    assert push_paths.count(path) == 1 and pull_paths.count(path) == 1
push_paths, pull_request_section = workflow.split("  pull_request:", 1)
pull_paths = pull_request_section.split("\njobs:", 1)[0]
for path in ("trunk/user/rc/src/init_router_result_policy.h",
             "trunk/user/rc/src/tests/init_router_result_policy.c",
             "trunk/user/rc/src/tcp_tweaks_policy.h",
             "trunk/user/rc/src/tests/tcp_tweaks_policy.c",
             "trunk/user/rc/src/libc_gai_policy.h",
             "trunk/user/rc/src/tests/libc_gai_policy.c"):
    assert push_paths.count(path) == 1 and pull_paths.count(path) == 1, (
        "Process workflow must watch router result policy exactly once: " + path)
assert "init-router-result-policy" in workflow
assert "tcp-tweaks-policy" in workflow
assert "libc-gai-policy" in workflow
assert "trunk/user/rc/src/tests/init_mdev_retry_policy.c" in workflow
assert "mount_status=1" in shell_test and "chmod_status=1" in shell_test

console_setup = c_function(init, "setup_term(void)")
console_init = c_function(init, "init_console(int create_session)")
recovery_shell = c_function(init, "run_shell(int timeout, int nowait, int sigchld_handler_status)")
assert '#include "pid1_console_policy.h"' in init
assert "return pid1_console_configure(STDIN_FILENO, tcgetattr, tcsetattr);" in console_setup
assert "tcgetattr(" not in console_setup
assert "tcsetattr(" not in console_setup
assert "int console_available = 1;" in console_init
assert "console_available = 0;" in console_init
assert "if (console_available && attach_status == 0)" in console_init
assert "if (create_session)" in console_init
assert "if (setsid() < 0)" in console_init
assert "console_status = init_console(0);" in loop and "if (console_status != 0)" in loop
assert "console_status = init_console(1);" in recovery_shell
assert "pid1_console_attach(" in console_init
assert "console_available ? init_console_take_control : NULL" in console_init
assert "console_available ? tcsetpgrp : NULL" in console_init
assert "cannot attach recovery shell console" in console_init
assert "pid1_console_attach" in console_policy
for token in ("duplicate_fd(fd, descriptors[i])", "TIOCSCTTY",
              "set_foreground(STDIN_FILENO, foreground_group)",
              "errno > 0 ? errno : EIO"):
    assert token in console_policy
for token in ("test_attach_requires_complete_standard_io_and_terminal_setup",
              "duplicate_failure_target = STDOUT_FILENO", "claim_status = -1",
              "foreground_status = -1", "TIOCSCTTY", "STDERR_FILENO"):
    assert token in console_test, "missing PID 1 console attach regression: " + token
assert "terminal_status = setup_term();" in console_init
assert "if (ret == 0)" in console_init and "ret = terminal_status;" in console_init
assert 'console_status = init_console(1);' in recovery_shell
assert "recovery shell aborted: console setup failed" in recovery_shell
assert "_exit(125);" in recovery_shell
exec_failure = recovery_shell.split("execve(SYS_SHELL", 1)[1]
assert "_exit(exec_error);" in exec_failure
assert "exit(errno);" not in exec_failure
assert "int exec_error = errno > 0 ? errno : EIO;" in exec_failure
for token in ("fake_getattr", "fake_setattr", "getter_errno = 0",
              "setter_errno = 0", "setter_calls == 0", "== EIO",
              "CBAUD", "HUPCL", "TCSANOW"):
    assert token in console_test, "missing PID 1 console regression: " + token
assert "pid1_console_configure" in console_policy

print("PID 1 required boot environment gating integration: PASS")

storage_time_restore = c_function(rc, "storage_load_time(void)")
storage_time_signature_start = rc.index("storage_load_time(void)")
assert "static int" in rc[max(0, storage_time_signature_start - 24):storage_time_signature_start]
assert "rc_storage_time_restore_open_status(fd, errno)" in storage_time_restore
assert "rc_storage_time_restore_operation_status(-1, errno, EIO)" in storage_time_restore
assert "rc_storage_time_restore_first_error(" in storage_time_restore
assert "return status;" in storage_time_restore
assert "return 0;" in storage_time_restore
assert "int storage_time_status = storage_load_time();" in router
storage_time_merge = re.search(
    r"rc_first_service_start_status\s*\(\s*boot_services_status\s*,\s*storage_time_status\s*\)",
    router)
assert storage_time_merge, "persisted-time restore status is not merged into boot_services_status"
storage_time_call = router.index("int storage_time_status = storage_load_time();")
assert storage_time_call < storage_time_merge.start(), (
    "persisted-time restore must precede its first-error boot status merge")
storage_time_policy = (root / "trunk/user/rc/src/storage_time_file_policy.h").read_text()
storage_time_test = (root / "trunk/user/rc/src/tests/storage_time_file_policy.c").read_text()
for token in ("rc_storage_time_restore_open_status",
              "rc_storage_time_restore_operation_status",
              "rc_storage_time_restore_first_error"):
    assert token in storage_time_policy and token in storage_time_test
for case in ("test_missing_persisted_file_is_optional_but_other_open_errors_are_not",
             "test_restore_syscall_failures_are_normalized",
             "test_later_restore_failure_does_not_mask_first_error"):
    assert case in storage_time_test and case + "();" in storage_time_test
storage_time_save = c_function(rc, "storage_save_time(time_t delta)")
assert '#include "config_file_sync.h"' in rc
file_sync = storage_time_save.index("config_file_sync_fd(fileno(fp))")
rename_sync = storage_time_save.index('rename(temp_path, "/etc/storage/system_time")')
parent_sync = storage_time_save.index('config_file_sync_parent("/etc/storage/system_time")')
assert file_sync < rename_sync < parent_sync, (
    "system-time publication must fsync file data before rename and fsync the parent directory after rename")
assert "if (config_file_sync_parent(\"/etc/storage/system_time\") != 0)" in storage_time_save
assert "test_parent_directory_sync_failure_is_reported_and_retry_succeeds" in storage_time_test
assert "test_parent_directory_sync_failure_is_reported_and_retry_succeeds();" in storage_time_test
assert "test_file_sync_retries_eintr_and_caps_retries" in storage_time_test
assert "test_file_sync_retries_eintr_and_caps_retries();" in storage_time_test
assert "CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U" in storage_time_test
assert "storage_time_file_fsync_eintr_failures" in storage_time_test

print("PID 1 persisted system-time boot-status propagation contract: PASS")

# Bridge multicast, router-selection and static-port keys must not be read
# across independent NVRAM generations before bridge programming.
bridge_snapshot = c_function(net_lan, "lan_bridge_multicast_nvram_snapshot(")
bridge_snapshot_compact = "".join(bridge_snapshot.split())
bridge_config = c_function(net_lan, "config_bridge(int is_ap_mode)")
bridge_config_compact = "".join(bridge_config.split())
bridge_begin = bridge_snapshot_compact.index("lan_dhcp_snapshot_begin(&transaction)")
bridge_igmp = bridge_snapshot_compact.index('"ether_igmp"')
bridge_m2u = bridge_snapshot_compact.index('"ether_m2u"')
bridge_mr = bridge_snapshot_compact.index('"mr_enable_x"')
bridge_uport = bridge_snapshot_compact.index('"ether_uport"')
bridge_end = bridge_snapshot_compact.index("lan_dhcp_snapshot_end(&transaction)")
assert bridge_begin < bridge_igmp < bridge_m2u < bridge_mr < bridge_uport < bridge_end
assert "lan_wan_bridge_mode_snapshot_status(&transaction,bridge_mode)" in bridge_snapshot_compact
assert "nvram_get_checked(" not in bridge_snapshot
assert "lan_nvram_get_int_status(" not in bridge_config
assert "lan_nvram_get_match_status(" not in bridge_config
assert "lan_wan_bridge_mode_status(" not in bridge_config
bridge_call = bridge_config_compact.index("lan_bridge_multicast_nvram_snapshot(")
bridge_apply = bridge_config_compact.index("rc_bridge_config_apply(")
assert bridge_call < bridge_apply
assert "if(status!=0)" in bridge_config_compact[bridge_call:bridge_apply]
assert "returnstatus;" in bridge_config_compact[bridge_call:bridge_apply]

# Ethernet LED policy reads every related setting from one NVRAM generation.
led_snapshot = c_function(net_lan, "lan_ether_led_nvram_snapshot(")
led_snapshot_compact = "".join(led_snapshot.split())
led_update = c_function(net_lan, "update_ether_leds(void)")
led_update_compact = "".join(led_update.split())
led_begin = led_snapshot_compact.index("lan_dhcp_snapshot_begin(&transaction)")
led0_pos = led_snapshot_compact.index('"ether_led0"')
led1_pos = led_snapshot_compact.index('"ether_led1"') if '"ether_led1"' in led_snapshot_compact else led0_pos
led_enabled_pos = led_snapshot_compact.index('"led_ether_t"')
led_end = led_snapshot_compact.index("lan_dhcp_snapshot_end(&transaction)")
assert led_begin < led0_pos <= led1_pos < led_enabled_pos < led_end
assert "if(status==0&&end_status!=0)" in led_snapshot_compact
assert "nvram_get_checked(" not in led_snapshot
assert "(void)led1;" in led_snapshot
assert "lan_nvram_get_int_status(" not in led_update
assert "lan_ether_led_nvram_snapshot(&led0,&led1,&led_enabled)" in led_update_compact
assert "lan_ether_led_nvram_snapshot(&led0,NULL,&led_enabled)" in led_update_compact
led_snapshot_calls = [
    led_update_compact.index("lan_ether_led_nvram_snapshot(&led0,&led1,&led_enabled)"),
    led_update_compact.index("lan_ether_led_nvram_snapshot(&led0,NULL,&led_enabled)"),
]
for snapshot_call in led_snapshot_calls:
    next_apply = min(
        pos for pos in (
            led_update_compact.find("phy_led_mode_green(", snapshot_call),
            led_update_compact.find("phy_led_mode_yellow(", snapshot_call),
        ) if pos >= 0
    )
    assert snapshot_call < next_apply

# Every direct header included by PID 1 init.c must trigger a firmware build.
xy_push_trigger = xy_workflow.split("  push:", 1)[1].split("\njobs:", 1)[0]
for included_header in re.findall(r'^#include\s+"([^"\n]+)"', init, re.MULTILINE):
    dependency = "trunk/user/rc/src/" + included_header
    assert '"' + dependency + '"' in xy_push_trigger, (
        "XY-C1 firmware validation does not watch a PID 1 init.c dependency: " + dependency
    )

# PID 1 must verify the setsid result before allowing the router to start.
loop = c_function(init, "init_main_loop(void)")
loop_compact = "".join(loop.split())
assert "setsid_result=setsid();" in loop_compact
assert "setsid_errno=errno;" in loop_compact
assert "pid1_session=getsid(0);" in loop_compact
assert "init_router_session_identity_matches(pid1_id,getpgrp(),pid1_session)" in loop_compact
assert "init_router_result_from_setsid(" in loop_compact
setsid_result_policy = result_policy.split(
    "init_router_result_from_setsid(", 1
)[1].split("\n}", 1)[0]
assert "saved_errno == EPERM && already_session_leader == 1" in setsid_result_policy
assert "init_router_result_from_setsid(-1, EPERM, 2) == EPERM" in result_test
assert "init_router_result_from_setsid(-1, EPERM, -1) == EPERM" in result_test
assert loop_compact.count("session_status==0") == 2
assert "PID 1 session setup failed (status=%d); router startup disabled" in loop
assert "setsid();" not in loop.replace("setsid_result = setsid();", "")
print("PID 1 session creation failure is verified before router startup: PASS")

# Optional user/storage startup scripts remain nonfatal to boot, but a failed
# detached launch must be visible and must retain its original errno.
detached_script = c_function(rc, "start_detached_script(const char *script_path, const char *script_argument)")
detached_script_compact = "".join(detached_script.split())
launch_call = detached_script_compact.index(
    "launch_status=rc_detached_exec_start_report_cleanup(argv,NULL,&cleanup_status);"
)
cleanup_gate = detached_script_compact.index("if(cleanup_status!=0)")
cleanup_diagnostic = detached_script_compact.index(
    "rollbackcleanuporSIGCHLDrecoveryincomplete(status=%d)"
)
failure_gate = detached_script_compact.index("if(launch_status!=0)")
errno_capture = detached_script_compact.index("saved_errno=errno;")
status_aggregate = detached_script_compact.index(
    "result_status=rc_first_service_start_status(launch_status,cleanup_status);"
)
diagnostic = detached_script_compact.index(
    "optionalstartupscript%scouldnotbelaunched(status=%d)"
)
result_gate = detached_script_compact.index("if(result_status!=0){")
errno_fallback = detached_script_compact.index(
    "saved_errno=result_status>0?result_status:EIO;"
)
errno_restores = [
    match.start() for match in re.finditer("errno=saved_errno;", detached_script_compact)
]
returned_status = detached_script_compact.index("returnresult_status;")
assert (
    launch_call < errno_capture < status_aggregate
    < cleanup_gate < cleanup_diagnostic < failure_gate
    < diagnostic < result_gate < errno_fallback
)
assert len(errno_restores) == 2
assert errno_fallback < errno_restores[0] < errno_restores[1] < returned_status
assert "int result_status;" in detached_script
assert "if (cleanup_status != 0)" in detached_script
assert "rollback cleanup or SIGCHLD recovery incomplete (status=%d)" in detached_script
assert "rc_first_service_start_status(launch_status,cleanup_status)" in detached_script_compact
assert "int cleanup_status = 0;" in detached_script
assert "(char *)script_argument" in detached_script
assert "optional startup script %s could not be launched (status=%d)" in detached_script
assert 'start_detached_script("/etc/storage/started_script.sh", NULL);' in router
assert 'start_detached_script("/usr/bin/autostart.sh", vpn_server_start_allowed ? "1" : "0");' in router
print("Optional detached startup script launch failures are logged without changing boot policy: PASS")


# Preserve exec/readiness errno from both required PID 1 monitor launches.
router_start = c_function(rc, "init_router(void)")
router_start_compact = "".join(router_start.split())
for service, launch_call, diagnostic in (
    ("detect_link", "start_detect_link()", "detect_linkbootlaunchfailed(status=%d,errno=%d)"),
    ("detect_internet", "start_detect_internet(0)", "detect_internetbootlaunchfailed(status=%d,errno=%d)"),
):
    status_var = service + "_start_status"
    errno_var = service + "_start_errno"
    launch = "int" + status_var + "=" + launch_call + ";"
    capture = "int" + errno_var + "=errno;"
    merge = "boot_services_status=rc_service_start_status_with_errno(boot_services_status," + status_var + "," + errno_var + ");"
    legacy = "boot_services_status=rc_first_service_start_status(boot_services_status," + status_var + ");"
    launch_at = router_start_compact.index(launch)
    capture_at = router_start_compact.index(capture, launch_at)
    diagnostic_compact = "".join(diagnostic.split())
    log_at = router_start_compact.index(diagnostic_compact, capture_at)
    merge_at = router_start_compact.index(merge, log_at)
    assert launch_at < capture_at < log_at < merge_at
    assert legacy not in router_start_compact

regression_case = "test_pid1_required_monitor_launch_errno_reaches_boot_status"
assert regression_case in service_start_status_test
assert regression_case + "();" in service_start_status_test
print("PID 1 detect_link/detect_internet launch errno reaches first boot status: PASS")


# Optional persistent-user and autostart scripts return a negative launch status
# with errno restored; their PID 1 callers must capture it before diagnostics.
router_start = c_function(rc, "init_router(void)")
router_start_compact = "".join(router_start.split())
for service, launch_call, diagnostic in (
    ("started_script", 'start_detached_script("/etc/storage/started_script.sh",NULL)',
     "persistentuserstartup scriptexecfailed(status=%d)"),
    ("autostart", 'start_detached_script("/usr/bin/autostart.sh",vpn_server_start_allowed?"1":"0")',
     "firmwareoptional-serviceautostart execfailed(status=%d)"),
):
    status_var = service + "_status"
    errno_var = service + "_errno"
    launch = "int" + status_var + "=" + launch_call + ";"
    capture = "int" + errno_var + "=errno;"
    merge = "boot_services_status=rc_service_start_status_with_errno(boot_services_status," + status_var + "," + errno_var + ");"
    legacy = "boot_services_status=rc_first_service_start_status(boot_services_status," + status_var + ");"
    launch_at = router_start_compact.index(launch)
    capture_at = router_start_compact.index(capture, launch_at)
    diagnostic_compact = "".join(diagnostic.split())
    log_at = router_start_compact.index(diagnostic_compact, capture_at)
    merge_at = router_start_compact.index(merge, log_at)
    assert launch_at < capture_at < log_at < merge_at
    assert legacy not in router_start_compact

regression_case = "test_optional_detached_script_errno_reaches_boot_status"
assert regression_case in service_start_status_test
assert regression_case + "();" in service_start_status_test
print("PID 1 optional detached script launch errno reaches first boot status: PASS")
