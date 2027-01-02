#!/usr/bin/env python3
"""Source integration checks for fail-closed storage eject before persistence."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(path):
    return (ROOT / path).read_text(encoding="utf-8")


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def has_script_action_status(source, service_label, script_path, action_pattern):
    """Match a C script-action call without stripping whitespace in literals."""
    pattern = (
        r"\breturn\s+services_eval_script_action_status\s*\(\s*"
        + re.escape('"' + service_label + '"')
        + r"\s*,\s*"
        + re.escape('"' + script_path + '"')
        + r"\s*,\s*"
        + action_pattern
        + r"\s*\)\s*;"
    )
    return re.search(pattern, source) is not None


def body(source, signature):
    start = source.find(signature)
    while start >= 0:
        signature_end = start + len(signature)
        brace = source.find("{", signature_end)
        semicolon = source.find(";", signature_end)
        if brace >= 0 and (semicolon < 0 or brace < semicolon):
            break
        start = source.find(signature, semicolon + 1) if semicolon >= 0 else -1
    require(start >= 0, "missing function definition: " + signature)
    brace = source.find("{", start + len(signature))
    require(brace >= 0, "missing function body: " + signature)
    depth = 0
    state = "code"
    parameter_depth = 0
    index = brace
    while index < len(source):
        char = source[index]
        nxt = source[index + 1] if index + 1 < len(source) else ""
        if state == "code":
            if char == "/" and nxt == "*":
                state = "block"
                index += 1
            elif char == "/" and nxt == "/":
                state = "line"
                index += 1
            elif char == "$" and nxt == "{":
                # Shell parameter expansions can contain glob fragments such
                # as ${target%/*}; do not misread their slash-star as C comments.
                state = "parameter"
                parameter_depth = 1
                index += 1
            elif char == '"':
                state = "string"
            elif char == "'":
                state = "char"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[brace + 1:index]
        elif state in ("string", "char"):
            if char == "\\":
                index += 1
            elif (state == "string" and char == '"') or (state == "char" and char == "'"):
                state = "code"
        elif state == "parameter":
            if char == "$" and nxt == "{":
                parameter_depth += 1
                index += 1
            elif char == "}":
                parameter_depth -= 1
                if parameter_depth == 0:
                    state = "code"
        elif state == "block" and char == "*" and nxt == "/":
            state = "code"
            index += 1
        elif state == "line" and char == "\n":
            state = "code"
        index += 1
    raise AssertionError("unterminated function: " + signature)


# The media tmpfs is a privileged mountpoint namespace. Keep its root
# non-writable before mdev begins processing block-device events, so users
# cannot pre-create a mount directory that root later mounts over.
dev_init = read("trunk/user/scripts/files/sbin/dev_init.sh")
media_mount = dev_init.index(
    "required_mount -t tmpfs tmpfs /media -o size=8K,mode=0755 || exit 1")
media_dir_mode = dev_init.index("required_dir 755 /media", media_mount)
mdev_scan = dev_init.index("mdev -s || exit 1")
require(media_mount < media_dir_mode < mdev_scan,
        "/media must be root-only before the first mdev scan")

# A forward declaration must not bind the checker to the next function body.
_probe = "static int probe(void);\nstatic int probe(void) { return 1; }\n"
require("return 1;" in body(_probe, "probe(void)"),
        "function extractor must skip a forward declaration")
_shell_probe = 'func probe() { parent=${target%/*}; if [ -n "$parent" ]; then return 1; fi; }\\n'
require("return 1;" in body(_shell_probe, "func probe()"),
        "function extractor must ignore slash-star sequences inside shell parameter expansion")


libdisk = read("trunk/user/libdisk/src/disk_initial.c")
disk_policy = read("trunk/user/libdisk/src/disk_inventory_policy.h")
usb_info_source = read("trunk/user/libdisk/src/usb_info.c")
usb_inventory_policy = read("trunk/user/libdisk/src/usb_inventory_policy.h")
usb_inventory_test = read("trunk/user/libdisk/src/tests/usb_inventory_policy.c")
disk_policy_test = read("trunk/user/libdisk/src/tests/disk_inventory_policy.c")
swap_policy = read("trunk/user/libdisk/src/storage_swap_policy.h")
swap_policy_test = read("trunk/user/rc/src/tests/storage_swap_policy.c")
disk_header = read("trunk/user/libdisk/src/disk_initial.h")
storage = read("trunk/user/rc/src/services_stor.c")
tree_permissions = read("trunk/user/rc/src/storage_tree_permissions.h")
tree_permissions_test = read("trunk/user/rc/src/tests/storage_tree_permissions.c")
minidlna_config = read("trunk/user/rc/src/minidlna_config_file.h")
minidlna_config_test = read("trunk/user/rc/src/tests/minidlna_config_file.c")
storage_home_link_policy = read("trunk/user/rc/src/storage_home_link_policy.h")
home_link_test = read("trunk/user/rc/src/tests/storage_home_link_policy.c")
directory_presence_policy = read("trunk/user/rc/src/file_presence_policy.h")
directory_presence_test = read("trunk/user/rc/src/tests/file_presence_policy.c")
storage_daemon_support_policy = read("trunk/user/rc/src/storage_daemon_support_policy.h")
storage_daemon_support_test = read("trunk/user/rc/src/tests/storage_daemon_support_policy.c")
ejected_policy = read("trunk/user/rc/src/storage_ejected_inventory_policy.h")
ejected_policy_test = read("trunk/user/rc/src/tests/storage_ejected_inventory_policy.c")

# Disk inventory must not authorize safe removal from a partial /proc/swaps
# header or from malformed rows belonging to another device.
swapon_probe = body(libdisk, "static int\nis_device_swapon(")
swap_match = body(swap_policy, "storage_swap_line_matches_device(")
cleanup_swap_parser = body(swap_policy, "storage_inventory_parse_swap_line(")
require("storage_swap_header_valid(line)" in swapon_probe and
        "storage_swap_line_matches_device(line, dev_path)" in swapon_probe and
        "STORAGE_SWAP_UNKNOWN" in swapon_probe,
        "disk inventory must preserve UNKNOWN swap state for failed procfs reads")
require("storage_swap_parse_swap_line" in swap_match and
        "storage_swap_line_is_complete" in swap_policy and
        '"Filename", "Type", "Size", "Used", "Priority"' in swap_policy,
        "swap inventory must validate the complete header and every five-column row")
require('strcmp(type, "partition") != 0' in cleanup_swap_parser and
        'strcmp(type, "file") != 0' in cleanup_swap_parser and
        "storage_swap_decimal_field(size, 0)" in cleanup_swap_parser and
        "storage_swap_decimal_field(used, 0)" in cleanup_swap_parser and
        "storage_swap_decimal_field(priority, 1)" in cleanup_swap_parser,
        "global storage cleanup must validate swap type, size, used and priority before swapoff")

mount_link_policy = read("trunk/user/rc/src/storage_nfs_export_policy.h")
media_link_policy = read("trunk/user/rc/src/storage_media_link_policy.h")
media_link_policy_test = read("trunk/user/rc/src/tests/storage_media_link_policy.c")
mount_link_policy_test = read("trunk/user/rc/src/tests/storage_nfs_export_policy.c")
services = read("trunk/user/rc/src/services.c")
iperf3_script = read("trunk/user/iperf3/iperf3.sh")
zerotier_script = read("trunk/user/zerotier/zerotier.sh")
zerotier_test = read("trunk/user/zerotier/tests/zerotier_lifecycle.sh")
scutclient_script = read("trunk/user/scutclient/scripts/scutclient.sh")
mentohust_script = read("trunk/user/mentohust/scripts/mentohust.sh")
ttyd_script = read("trunk/user/ttyd/ttyd.sh")
msd_config = read("trunk/user/rc/src/msd_lite_config_file.h")
msd_test = read("trunk/user/rc/src/tests/msd_lite_config_file.c")
services_usb = read("trunk/user/rc/src/services_usb.c")
usb_child_reap_policy = read("trunk/user/rc/src/usb_printer_child_reap_policy.h")
usb_child_reap_test = read("trunk/user/rc/src/tests/usb_printer_child_reap_policy.c")
hotplug_usb = read("trunk/user/rc/src/hotplug_usb.c")
module_usage_policy = read("trunk/user/rc/src/usb_port_module_usage_policy.h")
module_usage_test = read("trunk/user/rc/src/tests/usb_port_module_usage_policy.c")
usb_name_policy = read("trunk/user/rc/src/storage_hotplug_name_policy.h")
usb_name_policy_test = read("trunk/user/rc/src/tests/storage_hotplug_name_policy.c")
hotplug_stor = read("trunk/user/rc/src/hotplug_stor.c")
notify_policy = read("trunk/user/rc/src/storage_hotplug_notify_policy.h")
notify_policy_test = read("trunk/user/rc/src/tests/storage_hotplug_notify_policy.c")
net = read("trunk/user/rc/src/net.c")
wan = read("trunk/user/rc/src/net_wan.c")
rc = read("trunk/user/rc/src/rc.c")
rc_header = read("trunk/user/rc/src/rc.h")
normalizer = read("trunk/user/rc/src/service_start_status.h")
common_ex_source = read("trunk/user/rc/src/common_ex.c")
rwfs_mount_policy = read("trunk/user/rc/src/storage_rwfs_mount_policy.h")
rwfs_mount_policy_test = read("trunk/user/rc/src/tests/storage_rwfs_mount_policy.c")
optware_policy = read("trunk/user/rc/src/storage_optware_start_policy.h")
optware_policy_test = read("trunk/user/rc/src/tests/storage_optware_start_policy.c")
policy = read("trunk/user/rc/src/storage_service_stop_policy.h")
storage_start_test = read("trunk/user/rc/src/tests/storage_service_stop_policy.c")
ftp_policy = read("trunk/user/rc/src/ftp_daemon_policy.h")
ftp_test = read("trunk/user/rc/src/tests/ftp_daemon_policy.c")
daemon_wait_policy = read("trunk/user/rc/src/service_daemon_wait_policy.h")
workflow = read(".github/workflows/storage-hotplug-stability.yml")
xy_workflow = read(".github/workflows/xy-c1-firmware-validation.yml")
fsck_automount = read("trunk/user/scripts/files/sbin/automount.sh")
spindown_source = read("trunk/user/scripts/files/sbin/spindown.sh")
spindown_test = read("trunk/user/scripts/tests/spindown_mount_guard.sh")
mount_owner_test = read("trunk/user/scripts/tests/storage_mountpoint_inventory.sh")
fsck_status_policy = read("trunk/user/scripts/files/sbin/storage_fsck_status.sh")
fsck_status_test = read("trunk/user/scripts/tests/storage_checker_status.sh")
push_at = workflow.index("  push:\n    paths:\n")
pr_at = workflow.index("  pull_request:\n    paths:\n")
jobs_at = workflow.index("\n\njobs:")
push_filters = workflow[push_at:pr_at]
pull_filters = workflow[pr_at:jobs_at]

require(push_filters.count("trunk/user/ttyd/ttyd.sh") == 1 and
        pull_filters.count("trunk/user/ttyd/ttyd.sh") == 1,
        "TTYD lifecycle script changes must trigger storage checks on push and pull_request")
msd_publish = body(msd_config, "msd_lite_config_publish(")
require("O_RDONLY | O_NONBLOCK | O_NOCTTY" in msd_publish and
        "fstat(source_fd, &source_stat)" in msd_publish and
        "S_ISREG(source_stat.st_mode)" in msd_publish and
        'fdopen(source_fd, "r")' in msd_publish,
        "MSD Lite config reader must validate a pinned regular file after nonblocking open")
require("if (source_fd >= 0)" in msd_publish and
        "close(source_fd)" in msd_publish,
        "MSD Lite config reader must close a source fd not transferred to stdio")
require("mkfifo(fifo_path, 0600)" in msd_test and
        "alarm(5)" in msd_test and "S_ISFIFO(st.st_mode)" in msd_test,
        "MSD Lite regression must prove FIFO source rejection is bounded")
for path in ("trunk/user/rc/src/msd_lite_config_file.h",
             "trunk/user/rc/src/tests/msd_lite_config_file.c"):
    require(push_filters.count(path) == 1 and pull_filters.count(path) == 1,
            "MSD Lite config source and regression must trigger push and PR checks")
require("Compile and run MSD Lite nonblocking config source regression" in workflow,
        "MSD Lite FIFO regression must compile and execute in the storage workflow")

mtd_storage = read("trunk/user/scripts/files/sbin/mtd_storage.sh")
reset_ss_source = read("trunk/user/scripts/files/sbin/reset_ss.sh")
reset_ss_test = read("trunk/user/scripts/tests/reset_ss_template.sh")
opt_umount = read("trunk/user/optware/opt-umount.sh")
opt_lock = read("trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh")
opt_teardown_test = read("trunk/user/scripts/tests/optware_lifecycle_teardown.sh")
httpd_header = read("trunk/user/httpd/src/httpd.h")
httpd_upload = read("trunk/user/httpd/src/upload.c")
httpd_web_ex = read("trunk/user/httpd/src/web_ex.c")
mtd_storage_lock_tests = tuple(
    read("trunk/user/scripts/tests/" + name)
    for name in (
        "mtd_storage_save_retry.sh",
        "mtd_storage_restore_transaction.sh",
        "mtd_storage_load_transaction.sh",
        "mtd_storage_erase_reset.sh",
        "mtd_storage_backup_failure.sh",
    )
)
persistence_policy = read("trunk/user/rc/src/storage_persistence_policy.h")
persistence_test = read("trunk/user/rc/src/tests/storage_persistence_policy.c")
require("storage_persistence_shutdown_services_verified" in persistence_policy and
        "shutdown_level != 0 && shutdown_level != 1" in persistence_policy and
        "storage_persistence_shutdown_services_verified(2, 0, 0, 0, 0)" in persistence_test and
        "storage_persistence_shutdown_services_verified(1, 0, 0, 0, 0)" in persistence_test,
        "power-off must not treat skipped service-stop phases as verified for MTD persistence")
mtd_storage_test = read("trunk/user/scripts/tests/mtd_storage_save_retry.sh")
mtd_storage_restore_test = read("trunk/user/scripts/tests/mtd_storage_restore_transaction.sh")
mtd_storage_load_test = read("trunk/user/scripts/tests/mtd_storage_load_transaction.sh")
mtd_storage_backup_test = read("trunk/user/scripts/tests/mtd_storage_backup_failure.sh")
mtd_storage_erase_reset_test = read("trunk/user/scripts/tests/mtd_storage_erase_reset.sh")
mtd_storage_fill_test = read("trunk/user/scripts/tests/mtd_storage_fill_safe_paths.sh")
mtd_mdir_start = mtd_storage.index("func_mdir()")
mtd_mdir_end = mtd_storage.index("\nfunc_rstats_presence()", mtd_mdir_start)
mtd_mdir = mtd_storage[mtd_mdir_start:mtd_mdir_end]
mtd_stage_dir = body(mtd_storage, "func_mk_private_stage_dir()")
mtd_stage_file = body(mtd_storage, "func_mk_private_stage_file()")
mtd_stage_cleanup = body(mtd_storage, "func_remove_private_stage_file()")
mtd_tarb_start = mtd_storage.index("func_tarb()")
mtd_tarb_end = mtd_storage.index("\nfunc_save()", mtd_tarb_start)
mtd_tarb = mtd_storage[mtd_tarb_start:mtd_tarb_end]
require('find . ! -name . -print0 > "$find_list"' in mtd_tarb and
        'xargs -0 touch -c -h -t 201001010000.00 < "$find_list"' in mtd_tarb and
        'tar -cf "$tmp" .' in mtd_tarb and
        "xargs -0 tar -cf" not in mtd_tarb and
        "find . ! -name . -print0 |" not in mtd_tarb,
        "MTD backup must check inventory status and let tar recurse once over the complete tree")
require("partial-failure" in mtd_storage_backup_test and
        "partial find inventory unexpectedly produced a successful backup" in mtd_storage_backup_test and
        "bulk_entries" in mtd_storage_backup_test and
        '"$bulk_entries" -eq 1200' in mtd_storage_backup_test,
        "MTD backup regression must cover partial find failure and xargs-sized trees")
require('[ -L "$dir_storage" ] || [ -f "$dir_storage" ]' in mtd_mdir,
        "MTD storage root guard must reject symlinks and regular files before fill")

fill_check_dir = body(mtd_storage, "func_fill_check_dir()")
fill_check_file = body(mtd_storage, "func_fill_check_file()")
fill_validate = body(mtd_storage, "func_fill_validate_paths()")
fill_mkdir = body(mtd_storage, "func_fill_mkdir()")
fill_set_mode = body(mtd_storage, "func_fill_set_mode()")
fill_body_start = mtd_storage.find("func_fill()")
fill_body_end = mtd_storage.find('\n}\n\ncase "$1" in', fill_body_start)
require(fill_body_start >= 0 and fill_body_end > fill_body_start,
        "MTD fill function must end before the command dispatcher")
fill_body = mtd_storage[fill_body_start:fill_body_end]
chnroute_start = fill_body.index("# create chnroute.txt")
chnroute_end = fill_body.index("# create gfwlist", chnroute_start)
chnroute_block = fill_body[chnroute_start:chnroute_end]
require('case "$target" in' in fill_check_dir and
        '"$dir_storage"/*)' in fill_check_dir and
        'remaining=${target#"$dir_storage"/}' in fill_check_dir and
        'component=${remaining%%/*}' in fill_check_dir and
        'remaining=${remaining#*/}' in fill_check_dir and
        '[ -L "$current" ]' in fill_check_dir and
        '[ ! -d "$current" ]' in fill_check_dir and
        'current="$current/$component"' in fill_check_dir,
        "MTD fill must reject symlink and non-directory components at every storage path level")
require('func_fill_check_dir "$parent"' in fill_check_file and
        'parent=${target%/*}' in fill_check_file and
        '[ -L "$target" ]' in fill_check_file and
        '[ ! -f "$target" ]' in fill_check_file,
        "MTD fill must reject symlink and non-regular leaf file targets")
require('func_fill_check_dir "$target"' in fill_mkdir and
        'mkdir -p -m "$mode" "$target"' in fill_mkdir and
        'Cannot create storage directory:' in fill_mkdir and
        'return 1' in fill_mkdir,
        "MTD fill must check and propagate each required default directory creation")
require('[ -L "$target" ] || [ ! -f "$target" ]' in fill_set_mode and
        'if ! chmod "$mode" "$target"; then' in fill_set_mode and
        'Cannot set default file mode:' in fill_set_mode,
        "MTD fill must verify each generated file and propagate chmod failure")
directory_move = body(mtd_storage, "func_move_directory_exact()")
require('mv -nT "$source_path" "$target_path"' in directory_move and
        '[ ! -e "$source_path" ] && [ ! -L "$source_path" ]' in directory_move,
        "MTD directory transactions must use no-clobber exact-target move and verify source removal")
fill_begin = body(mtd_storage, "func_fill_begin_file()")
fill_abort = body(mtd_storage, "func_fill_abort_file()")
fill_publish = body(mtd_storage, "func_fill_publish_file()")
fill_write = body(mtd_storage, "func_fill_write_file()")
require('func_fill_check_file "$target"' in fill_begin and
        'func_mk_private_stage_file "${target}.tmp"' in fill_begin,
        "MTD defaults must use a checked private sibling stage")
require('func_remove_private_stage_file "$stage"' in fill_abort and
        'CRITICAL: cannot remove incomplete default stage:' in fill_abort and
        fill_abort.index("return 1") < fill_abort.index("fill_stage=") and
        'if ! func_fill_abort_file; then' in fill_publish and
        'func_remove_private_stage_file "$fill_stage"' in fill_publish,
        "MTD fill must retain and retry failed staged cleanup before accepting a raced user file")
require('while [ "$attempt" -lt 16 ]; do' in mtd_stage_dir and
        'candidate="${prefix}.stage.$$.${attempt}"' in mtd_stage_dir and
        '(umask 077; mkdir "$candidate")' in mtd_stage_dir and
        '(umask 077; set -C; : > "$path")' in mtd_stage_file and
        'chmod 600 "$path"' in mtd_stage_file and
        'pid_suffix=".stage.$$."' in mtd_stage_cleanup and
        '*"$pid_suffix"[0-9] | *"$pid_suffix"1[0-5])' in mtd_stage_cleanup and
        'rmdir "$dir"' in mtd_stage_cleanup and
        "mktemp" not in mtd_storage,
        "MTD staging must be bounded, private, process-bound and independent of disabled CONFIG_MKTEMP")
require("mktemp" not in reset_ss_source and
        'while [ "$script_stage_attempt" -lt 16 ]; do' in reset_ss_source and
        '(umask 077; mkdir "$script_stage_candidate")' in reset_ss_source and
        '(umask 077; set -C; : > "$script_tmp")' in reset_ss_source and
        'chmod 600 "$script_tmp"' in reset_ss_source and
        'rmdir "$script_tmp_dir"' in reset_ss_source and
        'mktemp()' in reset_ss_test and
        'unexpected mktemp use in reset_ss regression' in reset_ss_test,
        "reset_ss must publish its template without disabled BusyBox CONFIG_MKTEMP")
for mtd_test in (mtd_storage_test, mtd_storage_restore_test, mtd_storage_load_test,
                 mtd_storage_backup_test, mtd_storage_fill_test, mtd_storage_erase_reset_test):
    require('mktemp()' in mtd_test and 'unexpected mktemp use in MTD storage regression' in mtd_test,
            "MTD regressions must disable unavailable BusyBox mktemp")
require('func_fill_set_mode "$fill_stage" "$mode"' in fill_publish and
        'mv -nT "$fill_stage" "$target"' in fill_publish and
        '[ -f "$target" ] && [ ! -L "$target" ]' in fill_publish and
        '[ -L "$target" ] || [ ! -f "$target" ]' in fill_publish,
        "MTD fill must validate staged mode and publish with a checked no-clobber rename")
require('if ! cat > "$fill_stage"; then' in fill_write and
        'func_fill_publish_file "$target" "$mode"' in fill_write and
        'func_fill_abort_file || true' in fill_write,
        "MTD fill must discard partial writes before publishing a complete default")
dns_conf_start = fill_body.index('if [ ! -f "$user_dnsmasq_conf" ] ; then')
dns_conf_end = fill_body.index("# create user dns servers", dns_conf_start)
dns_conf_block = fill_body[dns_conf_start:dns_conf_end]
require('func_fill_begin_file "$user_dnsmasq_conf"' in dns_conf_block and
        'cat > "$fill_stage" <<EOF' in dns_conf_block and
        dns_conf_block.count('cat >> "$fill_stage" <<EOF') == 3 and
        'func_fill_publish_file "$user_dnsmasq_conf" 644' in dns_conf_block,
        "MTD dnsmasq base and optional overlays must publish as a single complete file")
for target in ("$script_started", "$script_shutd", "$script_postf", "$script_postw",
               "$script_inets", "$script_vpnsc", "$script_vpncs", "$script_ezbtn",
               "$user_dnsmasq_servers", "$user_dhcp_conf", "$user_inadyn_conf",
               "$user_hosts", "$dir_wlan/AP.dat", "$dir_wlan/AP_5G.dat",
               "$user_ovpnsvr_conf", "$user_ovpncli_conf", "$user_sswan_conf",
               "$user_sswan_ipsec_conf", "$user_sswan_secrets"):
    require('func_fill_write_file "' + target + '" ' in fill_body,
            "MTD default file is not atomically published: " + target)
require('if [ "$?" -ne 0 ]; then' not in fill_body and
        'Cannot migrate legacy dnsmasq file:' in fill_body and
        'Cannot migrate legacy OpenVPN file:' in fill_body,
        "MTD fill must check write failures and legacy configuration migrations")
require('func_fill_mkdir "$dir_crond" 730' in fill_body and
        'func_fill_mkdir "$dir_httpssl" 700' in fill_body and
        'func_fill_mkdir "$dir_dnsmasq" 755' in fill_body and
        'func_fill_mkdir "$dir_inadyn" 755' in fill_body and
        'func_fill_mkdir "$dir_wlan" 755' in fill_body and
        'func_fill_mkdir "$dir_sswan_crt/private" 700' in fill_body and
        'mkdir -p -m 730 "$dir_crond"' not in fill_body,
        "MTD fill must not silently ignore default storage directory creation failures")
require('if ! func_fill_validate_paths; then' in fill_body and
        fill_body.index('if ! func_fill_validate_paths; then') <
        fill_body.index('func_fill_mkdir "$dir_crond" 730') and
        'if ! reset_ss.sh -a; then' in fill_body and
        'Cannot generate default start script:' in fill_body and
        '[ -L "$script_start" ]' in fill_body and
        '"$dir_storage/dnsmasq.conf"' in fill_validate and
        '"$dir_storage/authorized_keys"' in fill_validate and
        '"$script_start"' in fill_validate and
        '"$dir_sswan_crt/private"' in fill_validate,
        "MTD fill must validate all nested dirs and generated files before the first write")
require('if ! func_fill_mkdir "$dir_chnroute" 755; then' in chnroute_block and
        'if ! tar jxf "$chnroute_file" -C "$dir_chnroute"; then' in chnroute_block and
        'if ! rm -rf "$dir_chnroute"; then' in chnroute_block and
        'Cannot extract chnroute archive:' in chnroute_block and
        'return 1' in chnroute_block,
        "MTD fill must remove partial chnroute output and propagate extraction failure")
for item in ("dnsmasq directory symlink unexpectedly accepted",
             "cron parent symlink unexpectedly accepted",
             "dnsmasq config symlink unexpectedly accepted",
             "start script symlink unexpectedly accepted",
             "authorized_keys symlink unexpectedly accepted",
             "normal MTD storage fill unexpectedly failed",
             "Unsafe storage directory component:",
             "Unsafe storage file target:",
             "storage directory creation failure unexpectedly succeeded",
             "Cannot create storage directory:",
             "failed reset_ss start-script generation unexpectedly succeeded",
             "Cannot generate default start script:",
             "failed default file write unexpectedly succeeded",
             "Cannot write default storage file:",
             "failed default file mode change unexpectedly succeeded",
             "Cannot set default file mode:",
             "default file publication failure unexpectedly succeeded",
             "Cannot publish default storage file:",
             "partial chnroute extraction unexpectedly succeeded",
             "Cannot extract chnroute archive:"):
    require(item in mtd_storage_fill_test,
            "MTD fill symlink regression lacks case: " + item)
require(r's|chnroute_file=\"/etc_ro/chnroute.bz2\"|chnroute_file=\"$sandbox/chnroute.bz2\"|' in mtd_storage_fill_test,
        "MTD fill archive-failure fixture must redirect the indented production chnroute path")
require('sh trunk/user/scripts/tests/mtd_storage_fill_safe_paths.sh' in workflow and
        'BUSYBOX_BIN="$busybox_bin" sh trunk/user/scripts/tests/mtd_storage_fill_safe_paths.sh' in workflow,
        "MTD fill symlink fixture must run under host shell and BusyBox ash and be path-triggered")

checked = body(libdisk, "read_disk_data_checked(disk_info_t **disk_info_out)")
require("if (!disk_info_out)" in checked, "checked inventory must validate its output")
require("fopen(PROC_PARTITIONS_FILE" in checked and "ferror(fp)" in checked and "fclose(fp)" in checked,
        "checked inventory must detect open/read/close failures")
require("if (!create_disk(" in checked and "if (!create_partition(" in checked,
        "allocation/partition decode failures must not publish partial inventory")
require("*disk_info_out = disk_info_list;" in checked and "return 0;" in checked,
        "checked inventory must distinguish valid empty inventory from failure")
require("disk_inventory_parse_header_line(line)" in checked and
        "disk_inventory_line_is_blank(line)" in checked and
        "disk_inventory_parse_partition_line(" in checked,
        "checked inventory must reject malformed headers, rows and truncation")
require("disk_inventory_parse_decimal" in disk_policy and "UINT_MAX" in disk_policy and "ULLONG_MAX" in disk_policy,
        "procfs numeric fields must be strict decimal values with overflow checks")
require("1844674407370955161ULL" in disk_policy and "/ 10ULL" not in disk_policy and
        "/ 10UL" not in disk_policy,
        "strict disk parsing must avoid division so MIPS libdisk cannot import __udivdi3")
require(" -8 0 10 sda" in disk_policy_test and "18446744073709551616" in disk_policy_test and "ULLONG_MAX" in disk_policy_test,
        "parser tests must reject signed numbers and integer overflow")
legacy = body(libdisk, "read_disk_data(void)")
require("read_disk_data_checked(&disk_info_list)" in legacy and "return disk_info_list;" in legacy,
        "legacy read_disk_data API must remain a compatibility wrapper")
require("read_disk_data_checked" in disk_header and "read_disk_data(void)" in disk_header,
        "both checked and legacy inventory APIs must be exported")

# Mount data is part of a disk's safety inventory, not an optional UI hint.
# An unreadable or malformed /proc/mounts snapshot must never collapse to
# "partition is not mounted", especially for a whole-device filesystem.
mountpoint_lookup = body(libdisk, "has_dev_mountpoint(const char *mount_path)")
require("storage_inventory_parse_mount_line_full(" in mountpoint_lookup and
        "ret >= 0 && ferror(fp)" in mountpoint_lookup and "close_status = fclose(fp)" in mountpoint_lookup and
        "if (ret < 0)" in mountpoint_lookup and "return -1;" in mountpoint_lookup and
        mountpoint_lookup.count("break;") == 1 and
        "sscanf(" not in mountpoint_lookup,
        "pool mountpoint lookup must decode procfs paths and fail closed on read/parse/close errors")
mount_path_adapter = body(libdisk, "get_mount_path(")
require("mount_status = has_dev_mountpoint(tmppath);" in mount_path_adapter and
        "if (mount_status != 1)" in mount_path_adapter and
        "*mount_path = NULL;" in mount_path_adapter and
        "errno = ENOENT;" in mount_path_adapter,
        "mount path resolver must distinguish missing mountpoints from unknown inventory")

mount_reader = body(libdisk, "get_partition_mount_data(partition_info_t *part_info)")
require("storage_inventory_parse_mount_line_full(" in mount_reader and
        "ferror(fp)" in mount_reader and "close_status = fclose(fp)" in mount_reader and
        "if (ret < 0)" in mount_reader and
        "errno = saved_errno ? saved_errno : EIO;" in mount_reader,
        "partition mount inspection must validate the entire procfs snapshot and close result")
require("if (!fp)" in mount_reader and "return -1;" in mount_reader,
        "unreadable mount inventory must be UNKNOWN, never an empty mount list")
disk_creator = body(libdisk, "create_disk(const char *dev_name")
require("errno = 0;" in disk_creator and "if (!create_partition(" in disk_creator and
        "errno != 0" in disk_creator and "errno = saved_errno;" in disk_creator,
        "whole-device mount inventory failures must propagate without rejecting a genuinely unmounted disk")
require("storage_inventory_parse_mount_line_full" in swap_policy and
        "filesystem_size" in swap_policy and "options_size" in swap_policy,
        "mount parser must expose checked filesystem/options fields to metadata readers")
require("three-digit octal escapes" in swap_policy and
        "decoded > 255U" in swap_policy and "decoded == 0" in swap_policy,
        "procfs mount/swap paths must decode octal escapes and reject invalid path bytes")
require(r"/media/USB\\040Disk" in swap_policy_test and
        r"/media/USB\\011Disk" in swap_policy_test and
        r"/media/USB\\000Disk" in swap_policy_test and
        'strcmp(mountpoint, "/media/USB Disk")' in swap_policy_test and
        r'strcmp(mountpoint, "/media/USB\tDisk")' in swap_policy_test,
        "procfs path decoding regression must cover spaces, tabs, buffer bounds and NUL escapes")
require("rw,relatime" in swap_policy_test and '"ro"' in swap_policy_test and
        "storage_inventory_parse_mount_line_full" in swap_policy_test,
        "storage mount parser regressions must cover metadata, read-only and malformed records")

count = body(storage, "count_stor_mountpoint(void)")
require("storage_stage_unmount_mounts(&mounts)" in count and
        "free_storage_unmount_mounts(mounts)" in count,
        "final mount count must use the complete parsed mount inventory")

# A failed swapoff must keep all unmounts blocked and return its first errno.
unmount_range = body(storage, "umount_stor_path_range(")
swapoff_reset = unmount_range.index("errno = 0;", unmount_range.index("saved_errno = 0;"))
swapoff_call = unmount_range.index("swap_status = try_device_swapoff(")
swapoff_failure = unmount_range.index("if (swap_status != 0)", swapoff_call)
swapoff_accumulate = unmount_range.index(
    "saved_errno = storage_ejected_first_errno(saved_errno, errno);",
    swapoff_failure,
)
swapoff_gate = unmount_range.index("if (!storage_ejected_may_unmount_device(1, swapoff_status))")
swapoff_cleanup = unmount_range.index("free_storage_unmount_mounts(mounts);", swapoff_gate)
swapoff_restore_errno = unmount_range.index("errno = saved_errno;", swapoff_cleanup)
swapoff_return = unmount_range.index("return -1;", swapoff_restore_errno)
require(swapoff_reset < swapoff_call < swapoff_failure < swapoff_accumulate <
        swapoff_gate < swapoff_cleanup < swapoff_restore_errno < swapoff_return and
        "saved_errno = 0;" in unmount_range and
        "errno = saved_errno;" in unmount_range[swapoff_cleanup:swapoff_return],
        "safe-remove swapoff must preserve the first errno across logging/cleanup before refusing all unmounts")
require("storage_ejected_first_errno" in ejected_policy and
        "test_first_errno_preserves_chronological_failure" in ejected_policy_test and
        "test_first_errno_preserves_chronological_failure();" in ejected_policy_test,
        "safe-remove first-errno policy regression must cover first-error and errno-less failures")

post_hook_mount = body(storage, "storage_mountpoint_status_after_optware_hook(")
require("storage_ejected_parse_mount_line(" in post_hook_mount and
        "storage_ejected_inventory_complete(" in post_hook_mount and
        "ferror(procpt)" in post_hook_mount and
        "fclose(procpt)" in post_hook_mount and
        "strcmp(mpname, mountpoint) != 0" in post_hook_mount and
        "strcmp(devname, expected_device) == 0" in post_hook_mount and
        "foreign_present = 1;" in post_hook_mount and
        "storage_ejected_mountpoint_post_hook_status(expected_present," in post_hook_mount,
        "post-Optware unmount check must use a complete fresh mount inventory and reject foreign mount ownership")
require("storage_ejected_mountpoint_post_hook_status" in ejected_policy and
        "test_post_hook_mountpoint_ownership();" in ejected_policy_test,
        "post-hook mountpoint ownership policy must cover detached, retained, foreign and invalid states")

# Every per-disk Optware/unmount failure must return the earliest errno to the caller.
disk_unmount = body(storage, "storage_unmount_staged_disk_mounts(const char *disk,")
disk_hook_call = disk_unmount.index('hook_status = eval("/usr/bin/opt-umount.sh"')
disk_hook_reset = disk_unmount.rindex("errno = 0;", 0, disk_hook_call)
disk_hook_failure = disk_unmount.index("if (hook_status != 0)", disk_hook_call)
disk_hook_errno = disk_unmount.index(
    "saved_errno = storage_ejected_first_errno(saved_errno, errno);",
    disk_hook_failure,
)
disk_mount_check = disk_unmount.index(
    "mount_status = storage_mountpoint_status_after_optware_hook(",
    disk_hook_errno,
)
disk_mount_failure = disk_unmount.index("if (mount_status < 0)", disk_mount_check)
disk_already_detached = disk_unmount.index("if (mount_status == 0)", disk_mount_failure)
disk_umount_reset = disk_unmount.index("errno = 0;", disk_already_detached)
disk_umount_call = disk_unmount.index("if (umount(entry->mountpoint) != 0)", disk_umount_reset)
disk_umount_errno = disk_unmount.index(
    "saved_errno = storage_ejected_first_errno(saved_errno, errno);",
    disk_umount_call,
)
disk_result_errno = disk_unmount.index("errno = saved_errno > 0 ? saved_errno : EIO;")
disk_result_return = disk_unmount.index("return result;", disk_result_errno)
disk_skip_block = disk_unmount[disk_already_detached:disk_umount_reset]
require(disk_hook_reset < disk_hook_call < disk_hook_failure < disk_hook_errno <
        disk_mount_check < disk_mount_failure < disk_already_detached <
        disk_umount_reset < disk_umount_call < disk_umount_errno <
        disk_result_errno < disk_result_return and
        "continue;" in disk_skip_block and
        "(void)rmdir(entry->mountpoint);" in disk_skip_block and
        "errno = saved_errno;" not in disk_unmount,
        "per-disk safe removal must avoid duplicate unmount after Optware hook and preserve first errno")
disk_range = body(storage, "umount_stor_path_range(")
disk_range_call = disk_range.index("disk_status = storage_unmount_staged_disk_mounts(")
disk_range_capture = disk_range.index(
    "saved_errno = storage_ejected_first_errno(saved_errno, errno);",
    disk_range_call,
)
disk_range_free = disk_range.index("free_storage_unmount_mounts(mounts);", disk_range_call)
disk_range_errno = disk_range.index("errno = saved_errno > 0 ? saved_errno : EIO;", disk_range_free)
disk_range_return = disk_range.index("return result;", disk_range_errno)
require("saved_errno = storage_ejected_first_errno(saved_errno, EINVAL);" in disk_range and
        disk_range_call < disk_range_capture < disk_range_free < disk_range_errno < disk_range_return,
        "safe removal must preserve the first per-disk errno through later disks, spindown and cleanup")

# A malformed or unreadable mount inventory is UNKNOWN and must return a
# deterministic errno rather than leaking an unrelated previous syscall error.
mount_stage = body(storage, "storage_stage_unmount_mounts(")
mount_open = mount_stage.index("procpt = fopen(PROC_MOUNTS_FILE,")
mount_open_reset = mount_stage.rindex("errno = 0;", 0, mount_open)
mount_open_failure = mount_stage.index("if (!procpt)", mount_open)
mount_parse = mount_stage.index("storage_ejected_parse_mount_line(", mount_open_failure)
mount_parse_errno = mount_stage.index(
    "saved_errno = storage_ejected_first_errno(saved_errno, EINVAL);",
    mount_parse,
)
mount_alloc = mount_stage.index("malloc(sizeof(*entry))", mount_parse_errno)
mount_alloc_errno = mount_stage.index(
    "saved_errno = storage_ejected_first_errno(saved_errno, ENOMEM);",
    mount_alloc,
)
mount_read = mount_stage.index("mount_read_error = ferror(procpt);", mount_alloc_errno)
mount_read_errno = mount_stage.index(
    "saved_errno = storage_ejected_first_errno(saved_errno, errno);",
    mount_read,
)
mount_close_reset = mount_stage.index("errno = 0;", mount_read)
mount_close = mount_stage.index("mount_close_error = (fclose(procpt) != 0);", mount_close_reset)
mount_close_errno = mount_stage.index(
    "saved_errno = storage_ejected_first_errno(saved_errno, errno);",
    mount_close,
)
mount_incomplete = mount_stage.index("if (!storage_ejected_inventory_complete(", mount_close_errno)
mount_restore = mount_stage.index("errno = saved_errno;", mount_incomplete)
mount_return = mount_stage.index("return -1;", mount_restore)
require(mount_open_reset < mount_open < mount_open_failure < mount_parse < mount_parse_errno <
        mount_alloc < mount_alloc_errno < mount_read < mount_read_errno <
        mount_close_reset < mount_close < mount_close_errno < mount_incomplete <
        mount_restore < mount_return and "saved_errno = EIO;" in mount_stage[mount_incomplete:],
        "safe-removal mount inventory must normalize open, parse, allocation, read and close failures")
safe_range = body(storage, "umount_stor_path_range(")
require("errno = EINVAL;" in safe_range and
        "if (storage_stage_unmount_mounts(&mounts) != 0)\n\t\treturn -1;" in safe_range,
        "safe removal must reject missing topology and propagate a deterministic mount-inventory errno")

# Nested mounts must be released before their parent; a parent-first scan can
# leave the parent busy after the child is unmounted without retrying it.
mount_order_policy = body(
    ejected_policy, "storage_ejected_mountpoint_precedes_unmount("
)
require("storage_ejected_mountpoint_depth(" in mount_order_policy and
        "storage_ejected_mountpoint_depth(candidate) >" in mount_order_policy,
        "mount release ordering must compare path depth")
for collector in (
        body(storage, "storage_stage_unmount_mounts("),
        body(storage, "umount_ejected_locked("),
):
    require("insert_position = &head;" in collector and
            "storage_ejected_mountpoint_precedes_unmount(" in collector and
            "entry->next = *insert_position;" in collector and
            "*insert_position = entry;" in collector and
            "tail->next = entry" not in collector,
            "all staged storage mount inventories must be ordered deepest-first")
require("storage_ejected_mountpoint_precedes_unmount(" in ejected_policy_test and
        '"/media/usb/nested", "/media/usb"' in ejected_policy_test and
        '"/media/usb", "/media/usb/nested"' in ejected_policy_test,
        "GNU89 regression must cover child-before-parent mount ordering")

# Physical-eject mount, swap and partition snapshots must return deterministic
# errno values for open, parse, allocation, read and close failures.
for snapshot_name, proc_path, parser_name, complete_name in (
    ("storage_stage_ejected_swaps(", "PROC_SWAPS_FILE", "storage_ejected_parse_swap_line(", "storage_ejected_inventory_complete("),
    ("storage_stage_ejected_partitions(", "PROC_PARTITIONS_FILE", "storage_ejected_parse_partition_line(", "storage_ejected_partition_inventory_complete("),
    ("umount_ejected_locked(", "PROC_MOUNTS_FILE", "storage_ejected_parse_mount_line(", "storage_ejected_inventory_complete("),
):
    snapshot = body(storage, snapshot_name)
    open_call = snapshot.index("procpt = fopen(" + proc_path + ",")
    open_reset = snapshot.rindex("errno = 0;", 0, open_call)
    parse_call = snapshot.index(parser_name, open_call)
    parse_errno = snapshot.index("storage_ejected_first_errno(saved_errno, EINVAL);", parse_call)
    alloc_call = snapshot.index("malloc(sizeof(*entry))", parse_call)
    alloc_errno = snapshot.index("storage_ejected_first_errno(saved_errno, ENOMEM);", alloc_call)
    read_call = snapshot.index("ferror(procpt)", alloc_errno)
    read_errno = snapshot.index("storage_ejected_first_errno(saved_errno, errno);", read_call)
    close_reset = snapshot.index("errno = 0;", read_call)
    close_call = snapshot.index("fclose(procpt)", close_reset)
    close_errno = snapshot.index("storage_ejected_first_errno(saved_errno, errno);", close_call)
    incomplete = snapshot.index("if (!" + complete_name, close_call)
    restore = snapshot.index("errno = saved_errno;", incomplete)
    failure_return = snapshot.index("return -1;", restore)
    errno_fallback = snapshot[incomplete:restore]
    fallback_valid = "saved_errno = EIO;" in errno_fallback
    if snapshot_name == "storage_stage_ejected_partitions(":
        fallback_valid = fallback_valid or (
            "saved_errno = header_seen ? EIO : EINVAL;" in errno_fallback
        )
    require(open_reset < open_call < parse_call < parse_errno < alloc_call < alloc_errno <
            read_call < read_errno < close_reset < close_call < close_errno <
            incomplete < restore < failure_return and fallback_valid,
            snapshot_name + " must preserve normalized open/parse/allocation/read/close errno")

# A physical unplug notification is delivered after /proc/partitions no
# longer lists the device. Stop dependent daemons before unmounting stale
# paths, then restore them only when other storage mounts remain.
ejected_mount_parser = body(ejected_policy, "storage_ejected_parse_mount_line(")
ejected_swap_parser = body(ejected_policy, "storage_ejected_parse_swap_line(")
ejected_partition_parser = body(ejected_policy, "storage_ejected_parse_partition_line(")
ejected_partition_stage = body(storage, "storage_stage_ejected_partitions(")
require("? 2 : -1;" in ejected_partition_parser and
        "if (parse_status == 2)" in ejected_partition_stage and
        "if (!header_seen)" in ejected_partition_stage and
        "storage_ejected_partition_inventory_complete(" in ejected_partition_stage,
        "physical eject must reject missing, duplicate or out-of-order /proc/partitions headers")
require("storage_ejected_partition_inventory_complete" in ejected_policy and
        "storage_ejected_partition_inventory_complete(0, 0, 0, 1)" in ejected_policy_test and
        "storage_ejected_partition_inventory_complete(0, 0, 0, 0)" in ejected_policy_test,
        "partition inventory header-completeness regression missing")
ejected_swap_device_parser = body(ejected_policy, "storage_ejected_swap_device_name(")
ejected_disk_matcher = body(ejected_policy, "storage_ejected_disk_or_partition(")
require(
    '#include "storage_hotplug_name_policy.h"' in ejected_policy
    and "storage_hotplug_device_name_is_valid(device, is_mmc)" in ejected_swap_device_parser
    and "storage_hotplug_device_name_is_valid(candidate, is_mmc)" in ejected_disk_matcher
    and '"sda01"' in ejected_policy_test
    and '"mmcblk0p01"' in ejected_policy_test,
    "physical-eject swap and mount matching must reject noncanonical block-device aliases",
)
require("three-digit octal escapes" in ejected_policy and
        "decoded > 255U" in ejected_policy and "decoded == 0" in ejected_policy and
        "output_length + 1 >= token_size" in ejected_policy,
        "ejected-device mount and swap inventory must decode escaped paths with strict bounds")
require(r"/media/USB\\040Disk" in ejected_policy_test and
        r"/media/USB\\134Disk" in ejected_policy_test and
        r"/media/USB\\011Disk" in ejected_policy_test and
        r"/media/USB\\000Disk" in ejected_policy_test and
        'strcmp(mountpoint, "/media/USB Disk")' in ejected_policy_test and
        r'strcmp(mountpoint, "/media/USB\\Disk")' in ejected_policy_test and
        r'strcmp(mountpoint, "/media/USB\tDisk")' in ejected_policy_test,
        "ejected inventory tests must cover decoded space/backslash/tab and invalid escaped bytes")
require("storage_ejected_next_token" in ejected_mount_parser,
        "ejected mount parser must use the octal-decoding token reader")
require('strcmp(type, "partition") != 0' in ejected_swap_parser and
        'strcmp(type, "file") != 0' in ejected_swap_parser and
        "storage_ejected_decimal_token(size)" in ejected_swap_parser and
        "storage_ejected_decimal_token(used)" in ejected_swap_parser and
        "storage_ejected_signed_decimal_token(priority)" in ejected_swap_parser,
        "physical-eject swap inventory must validate type and all numeric fields before swapoff")

ejected = body(
    storage,
    "umount_ejected_locked(",
)
ejected_swap_stage = body(storage, "storage_stage_ejected_swaps(")
require(
    'char path[256];' in storage
    and 'strcpy(entry->path, swap_path);' in ejected_swap_stage
    and 'strncmp(swap_path, "/dev/", 5) == 0' in ejected_swap_stage
    and 'storage_ejected_swap_file_is_on_ejected_mount' in storage
    and 'storage_ejected_swap_path_is_on_mount(swap_path, mount->mountpoint)' in storage
    and "swapoff(swap_entry->path)" in storage,
    "physical eject must retain absolute swap-file paths and disable them when backed by an ejected mount",
)
require(
    'storage_ejected_swap_path_is_on_mount(\n\t\t"/media/usb/swapfile", "/media/usb")' in ejected_policy_test
    and '"/media/usb2/swapfile", "/media/usb"' in ejected_policy_test
    and '"/media/usb/../internal/swapfile", "/media/usb"' in ejected_policy_test,
    "swap-file path matching must enforce mount-component boundaries and reject traversal",
)
ejected_inventory = ejected.index("storage_stage_ejected_partitions(&partitions)")
ejected_scan = ejected.index("has_ejected_mounts = 1;")
ejected_stop = ejected.index("stop_stor_apps()")
ejected_hook = ejected.index('eval("/usr/bin/opt-umount.sh"')
require(
    ejected_inventory < ejected_scan < ejected_stop < ejected_hook,
    "physical eject must stage both inventories and stop storage daemons before Optware teardown/unmount",
)
ejected_rollback = ejected.index("storage_rollback_stor_apps_after_stop_failure(")
ejected_abort = ejected.index("return -1;", ejected_rollback)
require(
    ejected_rollback < ejected_abort < ejected_hook,
    "failed physical-eject service stop must roll back and leave mounts untouched",
)

# Preserve the earliest failure across swapoff, daemon stop and unmount work.
ejected_swap_loop = ejected[ejected.index("swapoff_status = 0;"):
                            ejected.index("if (has_ejected_mounts && !storage_apps_stopped)")]
ejected_swap_reset = ejected_swap_loop.index("errno = 0;")
ejected_swap_device = ejected_swap_loop.index("swap_status = try_device_swapoff(")
ejected_swap_file = ejected_swap_loop.index("swap_status = swapoff(")
ejected_swap_failure = ejected_swap_loop.index("if (swap_status != 0)")
ejected_swap_errno = ejected_swap_loop.index(
    "saved_errno = storage_ejected_first_errno(saved_errno, errno);",
    ejected_swap_failure,
)
require(ejected_swap_reset < ejected_swap_device < ejected_swap_file <
        ejected_swap_failure < ejected_swap_errno and
        "saved_errno = errno ? errno : EIO;" not in ejected_swap_loop,
        "physical-eject swapoff must reset errno per attempt and preserve the first failure")
ejected_stop_failure = ejected[ejected.index("if (stop_status != 0)"):
                               ejected.index("result = 0;", ejected.index("if (stop_status != 0)"))]
require("saved_errno = storage_ejected_first_errno(saved_errno, errno);" in ejected_stop_failure and
        "saved_errno = errno ? errno : EIO;" not in ejected_stop_failure,
        "physical-eject stop failure must not overwrite an earlier swapoff failure")
ejected_hook_call = ejected.index('hook_status = eval("/usr/bin/opt-umount.sh"')
ejected_hook_reset = ejected.rindex("errno = 0;", 0, ejected_hook_call)
ejected_hook_failure = ejected.index("if (hook_status != 0)", ejected_hook_call)
ejected_hook_errno = ejected.index(
    "saved_errno = storage_ejected_first_errno(saved_errno, errno);",
    ejected_hook_failure,
)
ejected_mount_check = ejected.index(
    "mount_status = storage_mountpoint_status_after_optware_hook(",
    ejected_hook_errno,
)
ejected_mount_failure = ejected.index("if (mount_status < 0)", ejected_mount_check)
ejected_already_detached = ejected.index("if (mount_status == 0)", ejected_mount_failure)
ejected_umount_reset = ejected.index("errno = 0;", ejected_already_detached)
ejected_umount_call = ejected.index("if (umount(entry->mountpoint) != 0)", ejected_umount_reset)
ejected_umount_errno = ejected.index(
    "saved_errno = storage_ejected_first_errno(saved_errno, errno);",
    ejected_umount_call,
)
ejected_skip_block = ejected[ejected_already_detached:ejected_umount_reset]
require(ejected_hook_reset < ejected_hook_call < ejected_hook_failure < ejected_hook_errno <
        ejected_mount_check < ejected_mount_failure < ejected_already_detached <
        ejected_umount_reset < ejected_umount_call < ejected_umount_errno and
        "continue;" in ejected_skip_block and
        "(void)rmdir(entry->mountpoint);" in ejected_skip_block and
        "saved_errno = errno;" not in ejected[ejected_hook_call:ejected.index(
            "free_storage_ejected_mounts(head);", ejected_hook_call)],
        "physical eject must skip duplicate unmount after Optware detached the path and preserve first errno")

require(
    "if (has_ejected_mounts && !storage_apps_stopped)" in ejected
    and "if (has_ejected_mounts && restart_storage_apps)" in ejected,
    "ejected cleanup must avoid double-stop/restart when called by the already-locked safe-remove path",
)
incomplete_cleanup_gate = ejected.index(
    "if (result != 0)",
    ejected.index("free_storage_ejected_partitions(partitions)"),
)
remaining = ejected.index("mount_count = count_stor_mountpoint()")
restart = ejected.index("start_status = start_stor_apps()", remaining)
require(
    incomplete_cleanup_gate < remaining < restart
    and "leaving storage applications stopped because physical eject cleanup was incomplete" in ejected[incomplete_cleanup_gate:remaining]
    and "usb_hotplug_ms" not in ejected[incomplete_cleanup_gate:remaining]
    and ejected.index("if (mount_count > 0)", remaining) < restart
    and "else if (mount_count == 0)" in ejected[remaining:]
    and "else {" in ejected[remaining:]
    and 'marker_status = nvram_set_int_temp("usb_hotplug_ms", 1);' in ejected[remaining:]
    and "if (marker_status != 0)" in ejected[remaining:]
    and 'rc_notify_schedule_deferred_hotplug_retry( "on_hotplug_mass_storage")' in " ".join(ejected[remaining:].split())
    and "storage_deferred_retry_queue_status(" in ejected[remaining:],
    "physical eject must keep apps stopped and retry incomplete stale unmounts, then restart only for remaining mounts",
)
retry_scheduler = body(storage, "storage_schedule_ejected_cleanup_retry(void)")
require(
    'nvram_set_int_temp("usb_unplug_ms", 1);' in retry_scheduler
    and "init_schedule_alarm_earliest(5U);" in retry_scheduler,
    "physical unplug cleanup must schedule a distinct unmount retry",
)
ejected_public = body(storage, "umount_ejected(void)")
ejected_operation = ejected_public.index("result = umount_ejected_locked(0, 1, &retry_storage_start);")
ejected_error_gate = ejected_public.index("if (result != 0)", ejected_operation)
ejected_error_snapshot = ejected_public.index(
    "saved_errno = storage_ejected_first_errno(0, errno);",
    ejected_error_gate,
)
ejected_unlock = ejected_public.index("file_unlock(storage_lock);", ejected_error_snapshot)
ejected_retry_gate = ejected_public.index("if (result != 0)", ejected_unlock)
ejected_retry = ejected_public.index(
    "storage_schedule_ejected_cleanup_retry();", ejected_retry_gate
)
ejected_restore_errno = ejected_public.index("errno = saved_errno;", ejected_retry)
ejected_return = ejected_public.index("return result;", ejected_restore_errno)
require(
    "umount_ejected_locked(0, 1, &retry_storage_start)" in ejected_public
    and ejected_public.count("storage_schedule_ejected_cleanup_retry();") == 2
    and ejected_public.index("storage_schedule_ejected_cleanup_retry();")
        < ejected_public.index("return -1;")
    and ejected_operation < ejected_error_gate < ejected_error_snapshot
    < ejected_unlock < ejected_retry_gate < ejected_retry
    < ejected_restore_errno < ejected_return
    and "storage_ejected_first_errno" in ejected_public,
    "physical unplug wrapper must snapshot the operation errno before unlock/retry and restore it after cleanup",
)
deferred_storage = body(storage, "on_deferred_hotplug_dev(void)")
deferred_storage_code = "".join(deferred_storage.split())
unplug_read = 'storage_unplug_read_status=storage_read_integer_status("usb_unplug_ms",0,&storage_unplug_value)'
hotplug_read = 'storage_hotplug_read_status=storage_service_enabled_status("usb_hotplug_ms","Storage",&storage_hotplug_enabled)'
optware_read = 'storage_optware_read_status=storage_service_enabled_status("usb_opt_start","Storage",&storage_optware_enabled)'
unplug_call = "storage_unplug_status=umount_ejected()"
unplug_action_gate = "storage_deferred_event_action_should_run(1,storage_unplug_action_done)"
unplug_ack_call = 'storage_ack_event_marker_status("usb_unplug_ms")'
unplug_ack_policy = "storage_deferred_event_ack_status("
storage_start = "storage_start_result=try_start_stor_apps()"
dispatch = "storage_dispatch_status=storage_deferred_start_dispatch_status("
unplug_retry_gate = "if(storage_unplug_read_status!=0)"
unplug_event_gate = "elseif(storage_unplug_value!=1)"
unplug_failure_gate = "if(storage_unplug_status!=0)"
require(
    unplug_read in deferred_storage_code
    and hotplug_read in deferred_storage_code
    and optware_read in deferred_storage_code
    and deferred_storage_code.index(unplug_read) < deferred_storage_code.index(unplug_retry_gate)
    < deferred_storage_code.index(unplug_event_gate) < deferred_storage_code.index(unplug_action_gate)
    < deferred_storage_code.index(unplug_call) < deferred_storage_code.index(unplug_ack_call)
    < deferred_storage_code.index(unplug_ack_policy) < deferred_storage_code.index(unplug_failure_gate)
    < deferred_storage_code.index(dispatch) < deferred_storage_code.index(storage_start),
    "deferred worker must retain unplug markers through cleanup/ack and gate app startup on checked state",
)
require(
    'nvram_set_int_temp("usb_unplug_ms",0)' not in deferred_storage_code
    and "storage_unplug_action_done=0;" in deferred_storage_code
    and "storage_unplug_pending=1;" in deferred_storage_code,
    "physical unplug must not clear its durable marker before successful cleanup and acknowledgement",
)
deferred_storage_policy = read("trunk/user/rc/src/storage_deferred_start_policy.h")
deferred_storage_test = read("trunk/user/rc/src/tests/storage_deferred_start_policy.c")
require("storage_start_apps_defer_to_pid1" in deferred_storage_policy and
        "test_external_app_start_defers_to_pid1();" in deferred_storage_test,
        "external-applet storage rollback must have PID 1 policy regression")
for token in ("storage_deferred_event_action_should_run",
              "storage_deferred_event_ack_status",
              "storage_deferred_retry_queue_status",
              "test_deferred_ack_failure_does_not_repeat_completed_cleanup();",
              "test_deferred_cleanup_failure_remains_retryable();",
              "test_retry_marker_failure_uses_successful_queue_fallback();",
              "test_retry_marker_and_queue_failures_preserve_marker_errno();"):
    require(token in deferred_storage_policy + deferred_storage_test,
            "deferred unplug action/ack regression missing " + token)
storage_use_start = deferred_storage.index("#if defined (USE_STORAGE)")
storage_use_else = deferred_storage.index("#else", storage_use_start)
storage_use_declarations = "".join(
    deferred_storage[storage_use_start:storage_use_else].split()
)
require(
    "storage_unplug_pending=1;" in deferred_storage_code
    and storage_use_declarations.count("storage_should_start=0;") == 1
    and deferred_storage_code.index("storage_should_start=0;") < deferred_storage_code.index(unplug_read)
    and "if(storage_dispatch_status!=0)" in deferred_storage_code
    and "init_schedule_alarm_earliest(5U);" in deferred_storage_code
    and "if(storage_should_start)" in deferred_storage_code,
    "deferred storage event read/cleanup errors must preserve pending state and schedule retry without starting apps",
)
require(
    "usb_hotplug_ms" not in ejected[incomplete_cleanup_gate:remaining]
    and 'marker_status = nvram_set_int_temp("usb_hotplug_ms", 1);' in ejected[remaining:]
    and "if (marker_status != 0)" in ejected[remaining:]
    and 'rc_notify_schedule_deferred_hotplug_retry( "on_hotplug_mass_storage")' in " ".join(ejected[remaining:].split())
    and "storage_deferred_retry_queue_status(" in ejected[remaining:],
    "only application startup failures may use the storage-start retry flag",
)
targeted_eject = body(storage, "safe_remove_stor_device(")
targeted_eject_main = body(rc, "int\nmain(int argc, char **argv)")
ata_eject_cli_policy = read("trunk/user/rc/src/storage_ata_eject_cli_policy.h")
ata_eject_cli_test = read("trunk/user/rc/src/tests/storage_ata_eject_cli_policy.c")
ejata_applet = targeted_eject_main.split('else if (!strcmp(base, "ejata"))', 1)[1].split(
    "#endif", 1
)[0]
ejata_validate = "ret = storage_ata_eject_cli_argument_status(argc);"
ejata_remove = "ret = safe_remove_stor_device(ATA_VIRT_PORT_ID, ATA_VIRT_PORT_ID, devn, 1);"
require(
    ejata_validate in ejata_applet
    and "if (ret == 0)" in ejata_applet
    and ejata_remove in ejata_applet
    and ejata_applet.index(ejata_validate) < ejata_applet.index("if (ret == 0)") < ejata_applet.index(ejata_remove)
    and "char *devn = (argc == 2) ? argv[1] : NULL;" in ejata_applet
    and "if (argc < 1 || argc > 2)" in ata_eject_cli_policy
    and "ATA eject CLI optional-device argument regression: PASS" in ata_eject_cli_test,
    "ATA eject must reject more than one optional device argument before unmount/eject side effects",
)
for path in ("trunk/user/rc/src/storage_ata_eject_cli_policy.h",
             "trunk/user/rc/src/tests/storage_ata_eject_cli_policy.c"):
    require(push_filters.count(path) == 1 and pull_filters.count(path) == 1,
            "ATA eject CLI helper and regression must trigger push and pull_request checks")

bulk_eject_cli_policy = read("trunk/user/rc/src/storage_bulk_eject_cli_policy.h")
bulk_eject_cli_test = read("trunk/user/rc/src/tests/storage_bulk_eject_cli_policy.c")
ejmmc_applet = targeted_eject_main.split('else if (!strcmp(base, "ejmmc"))', 1)[1].split(
    "#endif", 1
)[0]
ejall_applet = targeted_eject_main.split('else if (!strcmp(base, "ejall"))', 1)[1].split(
    'else if (!strcmp(base, "pids"))', 1
)[0]
bulk_eject_validate = "ret = storage_bulk_eject_cli_argument_status(argc);"
require(
    ejmmc_applet.count(bulk_eject_validate) == 1
    and "if (ret == 0)" in ejmmc_applet
    and "ret = safe_remove_stor_device(MMC_VIRT_PORT_ID, MMC_VIRT_PORT_ID, NULL, 0);" in ejmmc_applet
    and ejmmc_applet.index(bulk_eject_validate) < ejmmc_applet.index("if (ret == 0)") <
        ejmmc_applet.index("ret = safe_remove_stor_device("),
    "ejmmc must reject all operands before ejecting MMC storage",
)
require(
    ejall_applet.count(bulk_eject_validate) == 1
    and "if (ret == 0)" in ejall_applet
    and "ret = safe_remove_all_stor_devices(1);" in ejall_applet
    and ejall_applet.index(bulk_eject_validate) < ejall_applet.index("if (ret == 0)") <
        ejall_applet.index("ret = safe_remove_all_stor_devices(1);"),
    "ejall must reject all operands before ejecting all storage",
)
require(
    "return argc == 1 ? 0 : EINVAL;" in bulk_eject_cli_policy
    and "Bulk storage eject CLI argument regression: PASS" in bulk_eject_cli_test,
    "bulk eject helper must have GNU89 no-operand regression coverage",
)
for path in ("trunk/user/rc/src/storage_bulk_eject_cli_policy.h",
             "trunk/user/rc/src/tests/storage_bulk_eject_cli_policy.c"):
    require(push_filters.count(path) == 1 and pull_filters.count(path) == 1,
            "bulk eject helper and regression must trigger push and pull_request checks")
require(
    "Compile and run bulk storage eject CLI argument regression" in workflow,
    "bulk eject CLI argument regression must run in the storage workflow",
)

factory_reset_policy = read("trunk/user/rc/src/rc_factory_reset_cli_policy.h")
factory_reset_test = read("trunk/user/rc/src/tests/rc_factory_reset_cli_policy.c")
factory_reset_applet = targeted_eject_main.split(
    'if (!strcmp(base, "reset_to_defaults"))', 1
)[1].split('else if (!strcmp(base, "run_telnetd"))', 1)[0]
factory_reset_validate = "ret = rc_factory_reset_cli_argument_status(argc);"
require(
    factory_reset_applet.count(factory_reset_validate) == 1
    and "if (ret != 0)" in factory_reset_applet
    and "erase_nvram()" in factory_reset_applet
    and factory_reset_applet.index(factory_reset_validate) <
        factory_reset_applet.index("if (ret != 0)") <
        factory_reset_applet.index("erase_nvram()"),
    "factory reset must reject extra operands before erasing NVRAM",
)
require(
    "return argc == 1 ? 0 : EINVAL;" in factory_reset_policy
    and "Factory reset CLI argument regression: PASS" in factory_reset_test,
    "factory reset no-operand policy must have GNU89 regression coverage",
)
for path in ("trunk/user/rc/src/rc_factory_reset_cli_policy.h",
             "trunk/user/rc/src/tests/rc_factory_reset_cli_policy.c"):
    require(push_filters.count(path) == 1 and pull_filters.count(path) == 1,
            "factory reset helper and regression must trigger push and pull_request checks")
factory_reset_erase = body(rc, "erase_nvram(void)")
factory_reset_erase_compact = "".join(factory_reset_erase.split())
erase_call = factory_reset_erase_compact.index(
    "errno=0;status=rc_nvram_erase_and_commit(&rc_nvram_ops,NULL);"
)
erase_errno_capture = factory_reset_erase_compact.index(
    "operation_errno=errno;", erase_call
)
erase_failure_errno = factory_reset_erase_compact.index(
    "failure_errno=rc_factory_reset_failure_errno(status,operation_errno);",
    erase_errno_capture,
)
erase_diagnostic = factory_reset_erase_compact.index(
    'logmessage(LOGNAME,"NVRAMresetflagcouldnotbedurablycommitted(errno=%d)",failure_errno);',
    erase_failure_errno,
)
erase_errno_restore = factory_reset_erase_compact.index(
    "errno=failure_errno;", erase_diagnostic
)
erase_failure_return = factory_reset_erase_compact.index(
    "returnstatus;", erase_errno_restore
)
require(
    erase_call < erase_errno_capture < erase_failure_errno < erase_diagnostic
    < erase_errno_restore < erase_failure_return,
    "factory reset must preserve the original NVRAM set/commit errno across logging",
)
require(
    "rc_factory_reset_failure_errno(-1,ENOSPC)==ENOSPC" in
        "".join(factory_reset_test.split())
    and "rc_factory_reset_failure_errno(-1,0)==EIO" in
        "".join(factory_reset_test.split())
    and "rc_factory_reset_failure_errno" in factory_reset_policy,
    "factory reset NVRAM errno fallback must have regression coverage",
)
require(
    "Compile and run factory reset CLI argument regression" in workflow,
    "factory reset CLI regression must run in the storage workflow",
)
require(
    "Compile and run ATA eject CLI optional-device argument regression" in workflow,
    "ATA eject optional-argument regression must run in the storage workflow",
)
require(
    "int result = -1;" in targeted_eject
    and "read_disk_data_checked(&disks_info)" in targeted_eject
    and "has_requested_disk = (dev_name == NULL);" in targeted_eject
    and "storage_ejected_disk_matches_request(dev_name, follow_disk->device)" in targeted_eject
    and "saved_errno = ENODEV;" in targeted_eject
    and "storage_ejected_disk_matches_request" in ejected_policy
    and 'storage_ejected_disk_matches_request("sda", "sdb")' in ejected_policy_test
    and "storage_ejected_target_remove_complete" in targeted_eject
    and "errno = saved_errno;" in targeted_eject
    and "return -1;" in targeted_eject
    and "int safe_remove_stor_device(" in rc_header
    and "ret = safe_remove_stor_device(ATA_VIRT_PORT_ID" in targeted_eject_main
    and "ret = safe_remove_stor_device(MMC_VIRT_PORT_ID" in targeted_eject_main
    and "storage_ejected_target_remove_complete(0, 0, 3, 0)" in ejected_policy_test
    and "storage_ejected_target_remove_complete(0, 0, 3, -1)" in ejected_policy_test,
    "ATA/MMC safe-remove applets must return checked inventory, cleanup and restart outcomes",
)
require(
    "storage_ejected_target_remove_complete" in ejected_policy
    and "remaining_mounts >= 0" in ejected_policy
    and "(remaining_mounts == 0 || start_status == 0)" in ejected_policy,
    "targeted eject completion must require a known remaining-mount inventory and successful app restart",
)
usb_remove = body(services_usb, "int\nsafe_remove_usb_device(")
usb_main = body(rc, "int\nmain(int argc, char **argv)")
require(
    "storage_hotplug_parse_decimal_token(dev_name, 1, INT_MAX" in usb_remove
    and "return safe_remove_stor_device(port, port, dev_name, 1);" in usb_remove
    and "return safe_remove_stor_device(1, BOARD_NUM_USB_PORTS, dev_name, 1);" in usb_remove
    and "if (!has_modem_port)" in usb_remove
    and "modem_identity_status = get_usb_modem_dev_wan_status(" in usb_remove
    and "if (modem_identity_status != 0)" in usb_remove
    and "errno = modem_identity_status;" in usb_remove
    and "if (!is_selected_modem)" in usb_remove
    and "cannot verify selected USB modem identity before eject" in usb_remove
    and "int safe_remove_usb_device(int port, const char *dev_name);" in rc_header,
    "USB eject must distinguish physical absence, identity mismatch and checked NVRAM read errors before teardown",
)
usb_remove_contract = " ".join(usb_remove.split())
identity_read = usb_remove_contract.index("modem_identity_status = get_usb_modem_dev_wan_status(")
identity_error = usb_remove_contract.index("if (modem_identity_status != 0)", identity_read)
identity_mismatch = usb_remove_contract.index("if (!is_selected_modem)", identity_error)
modem_remove_call = usb_remove_contract.index("modem_remove_status = safe_remove_usb_modem();")
require(
    identity_read < identity_error < identity_mismatch < modem_remove_call,
    "USB modem teardown must not start before checked WAN identity verification completes",
)
reconnect_call = usb_remove_contract.index("wan_reconnect_status = try_wan_reconnect(0, 0);")
reconnect_gate = usb_remove_contract.index("if (wan_reconnect_status != 0)", reconnect_call)
reconnect_failure_return = usb_remove_contract.index("return -1;", reconnect_gate)
reconnect_success_return = usb_remove_contract.index("return 0;", reconnect_failure_return)
require(
    "errno = 0; wan_reconnect_status = try_wan_reconnect(0, 0);" in usb_remove_contract
    and "wan_reconnect_errno = wan_reconnect_status > 0 ? wan_reconnect_status : (errno > 0 ? errno : EIO);" in usb_remove_contract
    
    and reconnect_call < reconnect_gate < reconnect_failure_return < reconnect_success_return
    and "USB modem was removed but WAN reconnect failed" in usb_remove_contract,
    "USB modem removal must propagate WAN stop/start/reconnect failures instead of reporting success",
)
identity_log = usb_remove_contract.index(
    "cannot verify selected USB modem identity before eject (status=%d)"
)
identity_restore = usb_remove_contract.index(
    "rc_service_lifecycle_restore_errno(modem_identity_status);", identity_log
)
assert identity_restore < usb_remove_contract.index("return -1;", identity_restore)

modem_remove_log = usb_remove_contract.index(
    "skipping WAN reconnect after incomplete USB modem removal (status=%d, errno=%d)"
)
modem_remove_restore = usb_remove_contract.index(
    "rc_service_lifecycle_restore_errno(modem_remove_errno);", modem_remove_log
)
assert modem_remove_restore < usb_remove_contract.index("return -1;", modem_remove_restore)

wan_reconnect_log = usb_remove_contract.index(
    "USB modem was removed but WAN reconnect failed (status=%d, errno=%d)"
)
wan_reconnect_restore = usb_remove_contract.index(
    "rc_service_lifecycle_restore_errno(wan_reconnect_errno);", wan_reconnect_log
)
assert wan_reconnect_restore < usb_remove_contract.index("return -1;", wan_reconnect_restore)

require(
    "storage_hotplug_parse_decimal_token(" in usb_main
    and "0, BOARD_NUM_USB_PORTS," in usb_main
    and "ret = safe_remove_usb_device(port, devn);" in usb_main
    and "ret = (argc > 2) ? EINVAL : safe_remove_usb_device(1, devn);" in usb_main
    and "ret = (argc > 2) ? EINVAL : safe_remove_usb_device(2, devn);" in usb_main,
    "USB eject applets must validate complete port arguments and return safe-remove status",
)
require(
    "if (digit > maximum || value > (maximum - digit) / 10)" in usb_name_policy
    and "storage_hotplug_parse_decimal_token" in usb_name_policy_test
    and 'storage_hotplug_parse_decimal_token("1x", 0, 2, &value)' in usb_name_policy_test
    and 'storage_hotplug_parse_decimal_token("4294967296", 0, 4294967295U, &value)' in usb_name_policy_test,
    "USB eject numeric parser must reject suffixes and overflow without modifying the result",
)
require(
    "umount_ejected_locked(1, 0, &retry_storage_start)" in targeted_eject
    and "if (storage_ejected_may_restart_apps(unmount_status, ejected_status, mount_count))" in targeted_eject
    and "static int\nstorage_ejected_may_restart_apps" in ejected_policy
    and "storage_ejected_may_restart_apps(0, 0, 3)" in ejected_policy_test
    and "storage_ejected_may_restart_apps(-1, 0, 3)" in ejected_policy_test
    and "storage_ejected_may_restart_apps(0, -1, 3)" in ejected_policy_test
    and "storage_ejected_may_restart_apps(0, 0, -1)" in ejected_policy_test,
    "targeted safe-remove must not restart apps after either unmount stage fails or inventory is unknown",
)

eject = body(storage, "safe_remove_all_stor_devices_with_snapshot(int do_spindown, int *eject_complete,")
status_eject = body(storage, "safe_remove_all_stor_devices_with_status(int do_spindown, int *eject_complete)")
legacy_eject = body(storage, "safe_remove_all_stor_devices(int do_spindown)")
require("*eject_complete = 0;" in eject and
        "*snapshot_out = NULL;" in eject and
        "storage_safe_remove_eject_completed(" in eject and
        eject.index("storage_safe_remove_eject_completed(") < eject.index("restore_home_dir()"),
        "eject completion must be reported before independent home-link housekeeping")
require("safe_remove_all_stor_devices_with_snapshot(" in status_eject and "NULL" in status_eject,
        "checked-status API must delegate without taking snapshot ownership")
require("return safe_remove_all_stor_devices_with_status(do_spindown, NULL);" in legacy_eject,
        "legacy eject API must preserve shutdown and interactive callers")
require("storage_operation_lock_acquire(file_lock)" in eject and
        "read_disk_data_checked(&disks_info)" in eject and
        eject.index("storage_operation_lock_acquire(file_lock)") < eject.index("read_disk_data_checked(&disks_info)"),
        "firmware rollback snapshot must be captured after acquiring the shared storage operation lock")
require(eject.index("read_disk_data_checked(&disks_info)") < eject.index("stop_stor_apps()"),
        "obtain a complete inventory before stopping services")
snapshot_unmount = eject.index("umount_stor_path(disks_info, 0, NULL, do_spindown)")
services_stopped = eject.index("storage_apps_stopped = 1;")
eject_attempted = eject.index("storage_eject_attempted = 1;")
snapshot_transfer = eject.index("storage_safe_remove_snapshot_transfer_allowed(")
require(eject.index("storage_operation_lock_acquire(file_lock)") < eject.index("read_disk_data_checked(&disks_info)") < eject.index("stop_stor_apps()") < services_stopped < eject_attempted < snapshot_unmount < eject.index("umount_all_storage()") < eject.index("count_stor_mountpoint()") < eject.index("storage_safe_remove_eject_completed(") < snapshot_transfer < eject.index("*snapshot_out = disks_info;") < eject.index("free_disk_data(disks_info);") and
        re.search(r"\bint\s+storage_apps_stopped\s*=\s*0\s*,\s*storage_eject_attempted\s*=\s*0\s*;", eject) and
        re.search(r"if\s*\(\s*snapshot_out\s*&&\s*storage_safe_remove_snapshot_transfer_allowed\(", eject) and
        re.search(r"storage_safe_remove_snapshot_transfer_allowed\s*\(\s*storage_apps_stopped\s*,\s*storage_eject_attempted\s*\)", eject),
        "snapshot must transfer after service stop and any eject attempt, including partial unmount or postcondition failure")
require("safe_remove_all_stor_devices_with_snapshot" in rc_header and
        "struct disk_info_t **snapshot_out" in rc_header,
        "RC header must declare the snapshot-aware eject API")
require("path_status = disks_info ? umount_stor_path(disks_info, 0, NULL, do_spindown) : 0" in eject,
        "a valid empty inventory must still reach generic mount cleanup")
require("storage_operation_lock_acquire(file_lock)" in eject and "stop_stor_apps()" in eject,
        "eject must retain operation lock and storage-service stop preflight")
require("read_disk_data_checked(&disks_info)" in eject,
        "eject must refuse an unknown /proc/partitions snapshot")
require(eject.index("read_disk_data_checked(&disks_info)") < eject.index("umount_stor_path("),
        "eject must not unmount before the complete disk inventory")
require("umount_all_storage()" in eject and "count_stor_mountpoint()" in eject,
        "eject must verify fallback result and final mount inventory")
require("storage_safe_remove_complete(path_status, fallback_status, mount_count)" in eject,
        "eject must use the fail-closed postcondition")
require("return result;" in eject, "eject must return operation status")
rollback = body(storage, "storage_rollback_stor_apps_after_stop_failure(")
rollback_compact = "".join(rollback.split())
rollback_defer = rollback_compact.index("if(storage_start_apps_defer_to_pid1((int)getpid()))")
rollback_queue_flag = rollback_compact.index("*retry_storage_start=1;", rollback_defer)
rollback_defer_return = rollback_compact.index("returnstop_status;", rollback_queue_flag)
rollback_start = rollback_compact.index("start_status=start_stor_apps();")
rollback_sync_retry = rollback_compact.index(
    "*retry_storage_start=storage_stop_failure_rollback_retry_required(0,start_status);",
    rollback_start,
)
rollback_sync_failure = rollback_compact.index("if(start_status!=0)", rollback_sync_retry)
rollback_sync_log = rollback_compact.index("logmessage(", rollback_sync_failure)
require(rollback_start < rollback_sync_retry < rollback_sync_failure < rollback_sync_log and
        "storage_stop_failure_rollback_retry_required" in deferred_storage_policy and
        "test_failed_sync_rollback_start_queues_retry();" in deferred_storage_test,
        "a failed synchronous storage rollback must queue a PID 1 retry after lock release")

require("saved_errno=errno?errno:EIO;" in rollback_compact and
        rollback_defer < rollback_queue_flag < rollback_defer_return < rollback_start and
        "storage_service_stop_status_merge(stop_status,start_status)" in rollback_compact and
        "errno=saved_errno;" in rollback_compact,
        "failed stop rollback must defer external-applet starts to PID 1 and preserve the first error")
targeted_eject = body(storage, "safe_remove_stor_device(")
targeted_eject_contract = " ".join(targeted_eject.split())
targeted_rollback = targeted_eject.index("storage_rollback_stor_apps_after_stop_failure(")
targeted_unlock = targeted_eject.index("file_unlock(storage_lock);", targeted_rollback)
require('storage_rollback_stor_apps_after_stop_failure( "targeted safe removal", stop_status, &retry_storage_start)' in targeted_eject_contract and
        targeted_rollback < targeted_unlock,
        "targeted eject must retain the rollback request before releasing the operation lock")
eject_contract = " ".join(eject.split())
eject_rollback = eject.index("storage_rollback_stor_apps_after_stop_failure(")
eject_abort = eject.index("goto out;", eject_rollback)
require('storage_rollback_stor_apps_after_stop_failure( "eject-all", stop_status, &retry_storage_start)' in eject_contract and
        eject_rollback < eject_abort,
        "eject-all must retain the rollback request before aborting the operation")
targeted_restart_gate = targeted_eject.index("if (storage_ejected_may_restart_apps(unmount_status, ejected_status, mount_count))")
targeted_defer_gate = targeted_eject.index("if (storage_start_apps_defer_to_pid1((int)getpid()))", targeted_restart_gate)
targeted_defer_flag = targeted_eject.index("retry_storage_start = 1;", targeted_defer_gate)
targeted_start_call = targeted_eject.index("start_status = start_stor_apps();", targeted_defer_gate)
targeted_start_failure = targeted_eject.index("if (start_status != 0)", targeted_start_call)
require("storage_ejected_storage_start_retry_required( mount_count, start_status)" in targeted_eject_contract and
        targeted_restart_gate < targeted_defer_gate < targeted_defer_flag < targeted_start_call < targeted_start_failure and
        "storage services restart after safe removal deferred to PID 1" in targeted_eject[targeted_defer_gate:targeted_start_call] and
        "storage_ejected_storage_start_retry_required( mount_count, 0)" not in targeted_eject_contract,
        "targeted eject must defer external-applet app restarts to PID 1 while retaining PID 1 startup retry handling")
retry_schedule = targeted_eject.rsplit("if (retry_storage_start)", 1)[-1]
rollback_queue = body(storage, "storage_queue_rollback_start_retry(const char *operation, int *saved_errno)")
require('storage_queue_rollback_start_retry("safe removal", &saved_errno)' in retry_schedule and
        'rc_notify_schedule_deferred_hotplug_retry( "on_hotplug_mass_storage")' in
        " ".join(rollback_queue.split()) and
        "cannot queue storage application restart with PID 1" in rollback_queue and
        "if (saved_errno && *saved_errno == 0)" in rollback_queue,
        "targeted eject rollback must use the checked PID 1 retry queue and preserve its first errno")
require("nvram_set_int_temp(" not in retry_schedule and "alarm(5);" not in retry_schedule and
        targeted_eject.rfind("file_unlock(storage_lock);") <
        targeted_eject.rfind("storage_queue_rollback_start_retry(") and
        "result == 0" in retry_schedule and "result = -1;" in retry_schedule,
        "deferred storage retry must be queued only after releasing the storage operation lock and queue failure must fail safe removal")

eject_all_rollback = body(storage, "safe_remove_all_stor_devices_with_snapshot(int do_spindown, int *eject_complete,")
require('storage_rollback_stor_apps_after_stop_failure( "eject-all", stop_status, &retry_storage_start)' in
        " ".join(eject_all_rollback.split()) and
        'storage_queue_rollback_start_retry("eject-all", &saved_errno)' in eject_all_rollback and
        eject_all_rollback.index("file_unlock(storage_lock);") <
        eject_all_rollback.index("storage_queue_rollback_start_retry("),
        "eject-all rollback retry must be queued after releasing the storage operation lock")
ejected_wrapper = body(storage, "umount_ejected(void)")
require("umount_ejected_locked(0, 1, &retry_storage_start)" in ejected_wrapper and
        ejected_wrapper.index("file_unlock(storage_lock);") <
        ejected_wrapper.index("storage_queue_rollback_start_retry("),
        "physical hotplug rollback retry must be queued after releasing the storage operation lock")
locked_eject = body(storage, "umount_ejected_locked(")
require('storage_rollback_stor_apps_after_stop_failure( "physical hotplug eject", stop_status, retry_storage_start)' in
        " ".join(locked_eject.split()),
        "physical eject must propagate the retry request to its lock owner")

require("int safe_remove_all_stor_devices(int do_spindown);" in rc_header,
        "RC header must expose the checked eject result")
require('ret = safe_remove_all_stor_devices(1);' in rc,
        "ejall must propagate a failed eject status to its caller")
complete = body(policy, "storage_safe_remove_complete(")
require("path_status != 0" in complete and "fallback_status != 0" in complete and "remaining_mounts != 0" in complete,
        "safe eject must reject unmount failures and residual/unknown mounts")
eject_completion_policy = body(policy, "storage_safe_remove_eject_completed(")
require("storage_safe_remove_complete(" in eject_completion_policy,
        "eject completion reporting must be derived only from the physical unmount postcondition")
require("storage_safe_remove_eject_completed(0, 0, 0)" in storage_start_test and
        "storage_safe_remove_eject_completed(-1, 0, 0)" in storage_start_test and
        "storage_safe_remove_eject_completed(0, -1, 0)" in storage_start_test and
        "storage_safe_remove_eject_completed(0, 0, -1)" in storage_start_test,
        "eject completion policy must distinguish success from incomplete or unknown results")
require("storage_service_start_firewall_refresh_needed" in policy and
        "final_presence != PROCESS_PRESENCE_RUNNING" in policy,
        "unknown final daemon state must not authorize broad firewall reconciliation")
require("storage_service_start_firewall_refresh_needed" in storage,
        "storage start/restart firewall refresh must use evidence-gated tri-state policy")
presence = body(storage, "storage_daemon_presence(const char *daemon, int *scan_error)")
require("process_inventory_scan(daemon, &snapshot)" in presence and
        "process_snapshot_release(&snapshot);" in presence and
        "PROCESS_PRESENCE_UNKNOWN" in presence,
        "storage daemon query must preserve process-inventory UNKNOWN")
for daemon, signature in (
    ("vsftpd", "is_ftp_run(void)"),
    ("minidlnad", "int is_dms_run(void)"),
    ("mt-daapd", "int is_itunes_run(void)"),
):
    state_fn = body(storage, signature)
    if daemon == "mt-daapd":
        require("storage_firefly_daemon_presence(NULL)" in state_fn,
                "Firefly state query must use executable-bound process identity")
    else:
        require('storage_daemon_presence("' + daemon + '", NULL)' in state_fn,
                "storage daemon query must use tri-state inventory: " + daemon)

# Transmission's C adapter consumes the shell controller's strict identity.
torrent_state = body(storage, "int is_torrent_run(void)")
torrent_state_compact = "".join(torrent_state.split())
require('command_status=eval("/usr/bin/transmission.sh","status");' in torrent_state_compact and
        "switch(command_status)" in torrent_state_compact and
        "case0:" in torrent_state_compact and "case1:" in torrent_state_compact and
        "default:" in torrent_state_compact and
        "returnPROCESS_PRESENCE_RUNNING;" in torrent_state_compact and
        "returnPROCESS_PRESENCE_ABSENT;" in torrent_state_compact and
        "returnPROCESS_PRESENCE_UNKNOWN;" in torrent_state_compact and
        "command_errno>0?command_errno:EIO" in torrent_state_compact,
        "Transmission state must preserve the shell's strict RUNNING/ABSENT/UNKNOWN result")
# Aria2 delegates to its stricter shell executable/PID-generation/argv/
# pinned-config identity checker instead of the generic process-name scan.
aria_state = body(storage, "int is_aria_run(void)")
aria_state_compact = "".join(aria_state.split())
require('command_status=eval("/usr/bin/aria.sh","status");' in aria_state_compact and
        "switch(command_status)" in aria_state_compact and
        "case0:" in aria_state_compact and
        "case1:" in aria_state_compact and
        "default:" in aria_state_compact and
        "returnPROCESS_PRESENCE_RUNNING;" in aria_state_compact and
        "returnPROCESS_PRESENCE_ABSENT;" in aria_state_compact and
        "returnPROCESS_PRESENCE_UNKNOWN;" in aria_state_compact and
        "command_errno>0?command_errno:EIO" in aria_state_compact,
        "Aria status must preserve the shell's RUNNING/ABSENT/UNKNOWN identity result")
stop_body = body(storage, "stop_dms_locked(void)")
require("storage_service_stop_complete(" in stop_body,
        "stop_dms must verify daemon absence after stop")
stop_body = body(storage, "stop_itunes_locked(void)")
require("storage_service_stop_complete(" in stop_body,
        "stop_itunes must verify daemon absence after stop")
torrent_stop = body(storage, "stop_torrent_locked(void)")
torrent_stop_compact = "".join(torrent_stop.split())
torrent_command = 'command_status=eval("/usr/bin/transmission.sh","stop");'
torrent_command_errno = "command_errno=rc_service_stop_failure_errno(command_status,errno);"
torrent_final_state = "final_state=is_torrent_run();"
torrent_probe_errno = "probe_errno=errno;"
torrent_final_check = "storage_service_stop_complete(command_status,final_state)"
torrent_failure_errno = "storage_service_stop_failure_errno(command_status,command_errno,final_state,probe_errno)"
require("enum process_presence process_state;" in torrent_stop and
        "process_state = is_torrent_run();" in torrent_stop and
        "process_state == PROCESS_PRESENCE_ABSENT" in torrent_stop and
        "process_state != PROCESS_PRESENCE_RUNNING" in torrent_stop and
        "refusing stop because daemon identity is unknown" in torrent_stop,
        "Transmission stop must preserve strict tri-state identity preflight")
require(torrent_command in torrent_stop_compact and
        torrent_command_errno in torrent_stop_compact and
        torrent_final_state in torrent_stop_compact and
        torrent_probe_errno in torrent_stop_compact and
        torrent_final_check in torrent_stop_compact and
        torrent_failure_errno in torrent_stop_compact and
        "kill_services(" not in torrent_stop_compact,
        "Transmission stop must delegate to its strict identity-aware shell controller")
torrent_command_pos = torrent_stop_compact.index(torrent_command)
torrent_errno_pos = torrent_stop_compact.index(torrent_command_errno)
torrent_final_reset_pos = torrent_stop_compact.index("errno=0;", torrent_errno_pos)
torrent_final_pos = torrent_stop_compact.index(torrent_final_state)
torrent_probe_pos = torrent_stop_compact.index(torrent_probe_errno)
torrent_check_pos = torrent_stop_compact.index(torrent_final_check)
torrent_failure_pos = torrent_stop_compact.index(torrent_failure_errno)
require(torrent_stop_compact.index("errno=0;") < torrent_command_pos < torrent_errno_pos <
        torrent_final_reset_pos < torrent_final_pos < torrent_probe_pos <
        torrent_check_pos < torrent_failure_pos < torrent_stop_compact.rindex("return0;"),
        "Transmission stop must preserve command and final-probe errno in order")
stop_body = body(storage, "stop_torrent_locked(void)")
require("storage_service_stop_complete(" in stop_body,
        "stop_torrent must verify daemon absence after stop")
aria_stop = body(storage, "stop_aria_locked(void)")
aria_stop_compact = "".join(aria_stop.split())
require("storage_service_stop_complete(" in aria_stop_compact and
        "enumprocess_presenceprocess_state;" in aria_stop_compact and
        "process_state=is_aria_run();" in aria_stop_compact and
        "process_state==PROCESS_PRESENCE_ABSENT" in aria_stop_compact and
        "process_state!=PROCESS_PRESENCE_RUNNING" in aria_stop_compact and
        "refusingstopbecausedaemonidentityisunknown" in aria_stop_compact,
        "Aria stop must preserve tri-state preflight and refuse UNKNOWN identity")
aria_command = 'command_status=eval("/usr/bin/aria.sh","stop");'
aria_command_errno = "command_errno=rc_service_stop_failure_errno(command_status,errno);"
aria_final_state = "final_state=is_aria_run();"
aria_probe_errno = "probe_errno=errno;"
aria_final_check = "storage_service_stop_complete(command_status,final_state)"
aria_failure_errno = "storage_service_stop_failure_errno(command_status,command_errno,final_state,probe_errno)"
require(aria_command in aria_stop_compact and aria_command_errno in aria_stop_compact and
        aria_final_state in aria_stop_compact and aria_probe_errno in aria_stop_compact and
        aria_final_check in aria_stop_compact and aria_failure_errno in aria_stop_compact and
        "kill_services(" not in aria_stop_compact,
        "Aria stop must delegate to its strict identity-aware shell lifecycle")
aria_command_pos = aria_stop_compact.index(aria_command)
aria_errno_pos = aria_stop_compact.index(aria_command_errno)
aria_final_reset_pos = aria_stop_compact.index("errno=0;", aria_errno_pos)
aria_final_state_pos = aria_stop_compact.index(aria_final_state)
aria_probe_errno_pos = aria_stop_compact.index(aria_probe_errno)
aria_final_check_pos = aria_stop_compact.index(aria_final_check)
aria_failure_errno_pos = aria_stop_compact.index(aria_failure_errno)
require(aria_stop_compact.index("process_state=is_aria_run();") <
        aria_command_pos < aria_errno_pos < aria_final_reset_pos <
        aria_final_state_pos < aria_probe_errno_pos < aria_final_check_pos <
        aria_failure_errno_pos < aria_stop_compact.rindex("return0;"),
        "Aria stop must preserve command and final identity-probe errno in order")
ftp_stop = body(storage, "stop_ftp_locked(int *final_presence)")
ftp_stop_compact = "".join(ftp_stop.split())
require("final_state=is_ftp_run();" in ftp_stop_compact and
        "*final_presence=final_state;" in ftp_stop_compact and
        "result=ftp_stop_status_result(status,final_state);" in ftp_stop_compact and
        "stop_errno=rc_service_stop_failure_errno(status,errno);" in ftp_stop_compact and
        "probe_errno=errno;" in ftp_stop_compact and
        "storage_service_stop_failure_errno(status,stop_errno,final_state,probe_errno)" in ftp_stop_compact and
        "returnresult;" in ftp_stop_compact and
        "ftp_stop_status_result(int command_status, int final_presence)" in ftp_policy,
        "FTP stop must preserve the detailed command result and final tri-state presence")
ftp_command = ftp_stop_compact.index("status=kill_services(svcs,")
ftp_command_errno = ftp_stop_compact.index("stop_errno=rc_service_stop_failure_errno(status,errno);")
ftp_final_reset = ftp_stop_compact.index("errno=0;", ftp_command_errno)
ftp_final_state = ftp_stop_compact.index("final_state=is_ftp_run();")
ftp_probe_errno = ftp_stop_compact.index("probe_errno=errno;")
ftp_result = ftp_stop_compact.index("result=ftp_stop_status_result(status,final_state);")
ftp_failure_errno = ftp_stop_compact.index(
    "storage_service_stop_failure_errno(status,stop_errno,final_state,probe_errno)"
)
require(ftp_stop_compact.index("errno=0;") < ftp_command < ftp_command_errno <
        ftp_final_reset < ftp_final_state < ftp_probe_errno < ftp_result <
        ftp_failure_errno < ftp_stop_compact.rindex("returnresult;"),
        "FTP stop must preserve command and final-probe errno in order")
ftp_start = body(storage, "run_ftp_with_enable_state(int *started, int ftp_enabled)")
require("process_state = is_ftp_run();" in ftp_start and
        "if (process_state == PROCESS_PRESENCE_RUNNING)" in ftp_start and
        "if (process_state != PROCESS_PRESENCE_ABSENT)" in ftp_start and
        "startup skipped because daemon presence is unknown" in ftp_start and
        ftp_start.index("if (process_state != PROCESS_PRESENCE_ABSENT)") <
        ftp_start.index('command_status = eval("/sbin/vsftpd");'),
        "FTP start must refuse unknown daemon presence before launch")
ftp_enable_wrapper = body(storage, "run_ftp_with_start_state(int *started)")
require("ftp_read_enabled_status(&ftp_enabled)" in ftp_enable_wrapper and
        "return run_ftp_with_enable_state(started, ftp_enabled);" in ftp_enable_wrapper,
        "FTP checked wrapper must pass its validated enable snapshot to the runner")
ftp_wrapper = body(storage, "run_ftp(void)")
ftp_wrapper_compact = "".join(ftp_wrapper.split())
ftp_lock_at = ftp_wrapper_compact.index("storage_operation_lock_acquire(file_lock)")
ftp_helper_at = ftp_wrapper_compact.index("status=run_ftp_with_start_state(NULL);")
ftp_errno_at = ftp_wrapper_compact.index("status_errno=errno>0?errno:EIO;")
ftp_unlock_at = ftp_wrapper_compact.index("file_unlock(storage_lock);")
ftp_restore_at = ftp_wrapper_compact.index("rc_service_lifecycle_restore_errno(status_errno);")
require(ftp_lock_at < ftp_helper_at < ftp_errno_at < ftp_unlock_at < ftp_restore_at and
        "returnstatus;" in ftp_wrapper_compact,
        "public FTP start wrapper must serialize checked startup with storage eject and preserve errno")
for signature, daemon, stop_callback in (
        ("run_dms_with_enable_state(int force_rescan, int service_enabled)", "minidlnad", "stop_dms_locked"),
        ("run_itunes_with_enable_state(int service_enabled)", "mt-daapd", "stop_itunes_locked"),
        ("run_torrent_with_enable_state(int *started, int service_enabled)", "transmission-daemon", "stop_torrent_locked"),
        ("run_aria_with_enable_state(int *started, int service_enabled)", "aria2c", "stop_aria_locked"),
):
    run_body = body(storage, signature)
    require("process_state != PROCESS_PRESENCE_ABSENT" in run_body and
            "PROCESS_PRESENCE_RUNNING" in run_body,
            "storage daemon start must fail closed on unknown presence: " + signature)
    require("launch_errno = errno;" in run_body and
            "start_status = storage_log_daemon_start_result(" in run_body and
            "if (start_status != 0)" in run_body and
            "storage_rollback_failed_start(" in run_body and
            stop_callback in run_body,
            "fresh " + daemon + " start must roll back when launch/readiness postconditions fail")

for wrapper_signature, helper_name in (
        ("run_torrent(void)", "run_torrent_with_start_state"),
        ("run_aria(void)", "run_aria_with_start_state")):
    wrapper_body = body(storage, wrapper_signature)
    wrapper_compact = "".join(wrapper_body.split())
    lock_at = wrapper_compact.index("storage_operation_lock_acquire(file_lock)")
    helper_at = wrapper_compact.index("status=" + helper_name + "(NULL);")
    errno_at = wrapper_compact.index("status_errno=errno>0?errno:EIO;")
    unlock_at = wrapper_compact.index("file_unlock(storage_lock);")
    restore_at = wrapper_compact.index("rc_service_lifecycle_restore_errno(status_errno);")
    require(lock_at < helper_at < errno_at < unlock_at < restore_at and
            "returnstatus;" in wrapper_compact,
            "public " + wrapper_signature + " must serialize checked startup with storage eject and preserve errno")

rollback = body(storage, "static int\nstorage_rollback_failed_start(")
rollback_compact = "".join(rollback.split())
require("detached_daemon_start_rollback_with_grace_ops(" in rollback and
        "storage_rollback_stop" in rollback and
        "storage_rollback_scan" in rollback and
        "storage_rollback_wait" in rollback and
        "storage_rollback_stop,storage_rollback_scan,storage_rollback_wait,&rollback,1U,3U," in rollback_compact and
        "storage_service_failed_start_may_leave_daemon(presence)" in rollback and
        rollback.index("detached_daemon_start_rollback_with_grace_ops(") <
        rollback.index("storage_service_failed_start_may_leave_daemon(presence)") <
        rollback.index("errno = start_errno > 0 ? start_errno : EIO;") and
        "return start_status;" in rollback,
        "failed fresh-start rollback must use the bounded grace policy and preserve the original error")
rollback_stop = body(storage, "storage_rollback_stop(void *context)")
rollback_scan = body(storage, "storage_rollback_scan(void *context, int *scan_error)")
rollback_wait = body(storage, "storage_rollback_wait(void *context, unsigned int seconds)")
require("return rollback->stop_daemon();" in rollback_stop and
        "process_inventory_scan(rollback->daemon, &snapshot)" in rollback_scan and
        "process_snapshot_release(&snapshot);" in rollback_scan and
        "service_wait_seconds(seconds)" in rollback_wait,
        "storage rollback grace adapters must stop, release full inventory snapshots and wait")
require("PROCESS_PRESENCE_UNKNOWN" in daemon_wait_policy and
        "return -1;" in daemon_wait_policy and "EIO" in daemon_wait_policy,
        "generic detached-daemon wait must fail immediately on unknown process state")
require("PROCESS_PRESENCE_UNKNOWN" in ftp_test and "EACCES" in ftp_test,
        "FTP wait regression must cover process-inventory failures")

require("storage_service_start_firewall_refresh_needed" in policy and
        "final_presence != PROCESS_PRESENCE_RUNNING" in policy,
        "unknown final daemon state must not authorize broad firewall reconciliation")
require("storage_service_start_firewall_refresh_needed" in storage,
        "storage start/restart firewall refresh must use evidence-gated tri-state policy")
presence = body(storage, "storage_daemon_presence(const char *daemon, int *scan_error)")
require("process_inventory_scan(daemon, &snapshot)" in presence and
        "process_snapshot_release(&snapshot);" in presence and
        "PROCESS_PRESENCE_UNKNOWN" in presence,
        "storage daemon query must preserve process-inventory UNKNOWN")
for daemon, signature in (
    ("vsftpd", "is_ftp_run(void)"),
    ("minidlnad", "int is_dms_run(void)"),
    ("mt-daapd", "int is_itunes_run(void)"),
):
    state_fn = body(storage, signature)
    if daemon == "mt-daapd":
        require("storage_firefly_daemon_presence(NULL)" in state_fn,
                "Firefly state query must use executable-bound process identity")
    else:
        require('storage_daemon_presence("' + daemon + '", NULL)' in state_fn,
                "storage daemon query must use tri-state inventory: " + daemon)

# Transmission's C adapter consumes the shell controller's strict identity.
torrent_state = body(storage, "int is_torrent_run(void)")
torrent_state_compact = "".join(torrent_state.split())
require('command_status=eval("/usr/bin/transmission.sh","status");' in torrent_state_compact and
        "switch(command_status)" in torrent_state_compact and
        "case0:" in torrent_state_compact and "case1:" in torrent_state_compact and
        "default:" in torrent_state_compact and
        "returnPROCESS_PRESENCE_RUNNING;" in torrent_state_compact and
        "returnPROCESS_PRESENCE_ABSENT;" in torrent_state_compact and
        "returnPROCESS_PRESENCE_UNKNOWN;" in torrent_state_compact and
        "command_errno>0?command_errno:EIO" in torrent_state_compact,
        "Transmission state must preserve the shell's strict RUNNING/ABSENT/UNKNOWN result")
ftp_stop = body(storage, "stop_ftp_locked(int *final_presence)")
ftp_stop_compact = "".join(ftp_stop.split())
require("final_state=is_ftp_run();" in ftp_stop_compact and
        "*final_presence=final_state;" in ftp_stop_compact and
        "result=ftp_stop_status_result(status,final_state);" in ftp_stop_compact and
        "stop_errno=rc_service_stop_failure_errno(status,errno);" in ftp_stop_compact and
        "probe_errno=errno;" in ftp_stop_compact and
        "storage_service_stop_failure_errno(status,stop_errno,final_state,probe_errno)" in ftp_stop_compact and
        "returnresult;" in ftp_stop_compact and
        "ftp_stop_status_result(int command_status, int final_presence)" in ftp_policy,
        "FTP stop must preserve the detailed command result and final tri-state presence")
ftp_command = ftp_stop_compact.index("status=kill_services(svcs,")
ftp_command_errno = ftp_stop_compact.index("stop_errno=rc_service_stop_failure_errno(status,errno);")
ftp_final_reset = ftp_stop_compact.index("errno=0;", ftp_command_errno)
ftp_final_state = ftp_stop_compact.index("final_state=is_ftp_run();")
ftp_probe_errno = ftp_stop_compact.index("probe_errno=errno;")
ftp_result = ftp_stop_compact.index("result=ftp_stop_status_result(status,final_state);")
ftp_failure_errno = ftp_stop_compact.index(
    "storage_service_stop_failure_errno(status,stop_errno,final_state,probe_errno)"
)
require(ftp_stop_compact.index("errno=0;") < ftp_command < ftp_command_errno <
        ftp_final_reset < ftp_final_state < ftp_probe_errno < ftp_result <
        ftp_failure_errno < ftp_stop_compact.rindex("returnresult;") <
        ftp_stop_compact.rindex("return0;"),
        "FTP stop must preserve command and final-probe errno in order")
ftp_start = body(storage, "run_ftp_with_enable_state(int *started, int ftp_enabled)")
require("process_state = is_ftp_run();" in ftp_start and
        "if (process_state == PROCESS_PRESENCE_RUNNING)" in ftp_start and
        "if (process_state != PROCESS_PRESENCE_ABSENT)" in ftp_start and
        "startup skipped because daemon presence is unknown" in ftp_start and
        ftp_start.index("if (process_state != PROCESS_PRESENCE_ABSENT)") <
        ftp_start.index('command_status = eval("/sbin/vsftpd");'),
        "FTP start must refuse unknown daemon presence before launch")
ftp_enable_wrapper = body(storage, "run_ftp_with_start_state(int *started)")
require("ftp_read_enabled_status(&ftp_enabled)" in ftp_enable_wrapper and
        "return run_ftp_with_enable_state(started, ftp_enabled);" in ftp_enable_wrapper,
        "FTP checked wrapper must pass its validated enable snapshot to the runner")
ftp_wrapper = body(storage, "run_ftp(void)")
ftp_wrapper_compact = "".join(ftp_wrapper.split())
ftp_lock_at = ftp_wrapper_compact.index("storage_operation_lock_acquire(file_lock)")
ftp_helper_at = ftp_wrapper_compact.index("status=run_ftp_with_start_state(NULL);")
ftp_errno_at = ftp_wrapper_compact.index("status_errno=errno>0?errno:EIO;")
ftp_unlock_at = ftp_wrapper_compact.index("file_unlock(storage_lock);")
ftp_restore_at = ftp_wrapper_compact.index("rc_service_lifecycle_restore_errno(status_errno);")
require(ftp_lock_at < ftp_helper_at < ftp_errno_at < ftp_unlock_at < ftp_restore_at and
        "returnstatus;" in ftp_wrapper_compact,
        "public FTP start wrapper must serialize checked startup with storage eject and preserve errno")
for signature, daemon in (
        ("run_dms_with_enable_state(int force_rescan, int service_enabled)", "minidlnad"),
        ("run_itunes_with_enable_state(int service_enabled)", "mt-daapd"),
        ("run_torrent_with_enable_state(int *started, int service_enabled)", "transmission-daemon"),
        ("run_aria_with_enable_state(int *started, int service_enabled)", "aria2c"),
):
    run_body = body(storage, signature)
    require("process_state = is_" + ("dms_run" if daemon == "minidlnad" else
                                    "itunes_run" if daemon == "mt-daapd" else
                                    "torrent_run" if daemon == "transmission-daemon" else
                                    "aria_run") + "();" in run_body and
            "if (process_state == PROCESS_PRESENCE_RUNNING)" in run_body and
            "if (process_state != PROCESS_PRESENCE_ABSENT)" in run_body,
            "storage daemon start must fail closed on unknown presence: " + signature)

minidlna_writer = body(minidlna_config, "minidlna_config_write(")
require('minidlna_config_printf(stream, "user=%s\\n", "nobody")' in minidlna_writer and
        'minidlna_config_printf(stream, "wide_links=%s\\n", "no")' in minidlna_writer and
        'assert_contains(path, "user=nobody\\n")' in minidlna_config_test and
        'assert_contains(path, "wide_links=no\\n")' in minidlna_config_test and
        'assert_not_contains(path, "wide_links=yes\\n")' in minidlna_config_test and
        "fchmod(fd, 0644)" in minidlna_config and
        "assert((st.st_mode & 0777) == 0644)" in minidlna_config_test,
        "MiniDLNA must drop root to nobody and disallow links escaping configured media roots")

minidlna_start = body(storage, "run_dms_with_enable_state(")
minidlna_prepare = body(storage, "storage_minidlna_prepare_database_directory(")
require("storage_media_link_publish_with_target_fd" in minidlna_start and
        "storage_minidlna_prepare_database_directory" in minidlna_start and
        "storage_tree_permissions_validate" in minidlna_prepare and
        "storage_tree_permissions_apply" in minidlna_prepare and
        "storage_tree_permissions_validate_other_writable" in minidlna_prepare and
        "options.directory_mode = 0700" in minidlna_prepare and
        "options.file_mode = 0600" in minidlna_prepare and
        "options.set_directory_mode = 1" in minidlna_prepare and
        "options.set_file_mode = 1" in minidlna_prepare and
        '"/sbin/start-stop-daemon"' in minidlna_start and
        '"-c", "nobody"' in minidlna_start and
        '"/usr/bin/minidlnad"' in minidlna_start,
        "MiniDLNA must pin and prepare its media database before starting entirely as nobody")
require("storage_tree_permissions_validate_other_writable" in tree_permissions and
        "S_IWOTH | S_IXOTH" in tree_permissions and
        "storage_tree_permissions_validate_other_writable(writable_fd)" in tree_permissions_test and
        "check_mode(writable_root,0700)" in tree_permissions_test and
        "check_mode(writable_nested,0700)" in tree_permissions_test and
        "check_mode(writable_file,0600)" in tree_permissions_test,
        "MiniDLNA fixed-ownership filesystems need strict descriptor-safe write-access validation")

for daemon in ("torrent", "aria"):
    helper = body(storage, "run_{}_with_enable_state(int *started, int service_enabled)".format(daemon))
    enable_wrapper = body(storage, "run_{}_with_start_state(int *started)".format(daemon))
    wrapper = body(storage, "run_{}(void)".format(daemon))
    wrapper_compact = "".join(wrapper.split())
    helper_call = "status=run_{}_with_start_state(NULL);".format(daemon)
    lock_at = wrapper_compact.index("storage_operation_lock_acquire(file_lock)")
    helper_at = wrapper_compact.index(helper_call)
    unlock_at = wrapper_compact.index("file_unlock(storage_lock);")
    errno_restore_at = wrapper_compact.index("rc_service_lifecycle_restore_errno(status_errno);")
    require("*started = 0;" in helper and "*started = 1;" in helper and
            "storage_service_enabled_status(" in enable_wrapper and
            "return run_{}_with_enable_state(started, service_enabled);".format(daemon) in enable_wrapper and
            lock_at < helper_at < unlock_at < errno_restore_at and
            "returnstatus;" in wrapper_compact,
            "public run_{} API must preserve its checked enable snapshot and serialize startup with storage eject".format(daemon))

# Media/download helpers preserve launch/readiness failures and attempt a
# process-identity-checked rollback before returning a failed start.
for signature, public_signature, daemon, stopper in (
    ("run_dms_with_enable_state(int force_rescan, int service_enabled)", "int run_dms(int force_rescan)", "minidlnad", "stop_dms_locked"),
    ("run_itunes_with_enable_state(int service_enabled)", "int run_itunes(void)", "mt-daapd", "stop_itunes_locked"),
    ("run_torrent_with_enable_state(int *started, int service_enabled)", "int run_torrent(void)", "transmission-daemon", "stop_torrent_locked"),
    ("run_aria_with_enable_state(int *started, int service_enabled)", "int run_aria(void)", "aria2c", "stop_aria_locked"),
):
    run_body = body(storage, signature)
    require("start_status = storage_log_daemon_start_result(" in run_body and
            "if (start_status != 0)" in run_body and
            "start_errno = launch_status != 0 ?" in run_body and
            "return storage_rollback_failed_start(" in run_body and
            'apps_name, "' + daemon + '", start_status, start_errno,' in run_body and
            stopper in run_body and
            "return errno ? errno : EIO;" in run_body,
            "storage daemon must return launch/readiness failures with rollback: " + signature)
    require(public_signature + ";" in rc_header,
            "status-bearing daemon prototype missing: " + public_signature)

rollback_body = body(storage, "storage_rollback_failed_start(")
rollback_compact = "".join(rollback_body.split())
require("detached_daemon_start_rollback_with_grace_ops(" in rollback_body and
        "storage_rollback_stop,storage_rollback_scan,storage_rollback_wait,&rollback,1U,3U," in rollback_compact and
        "storage_service_failed_start_may_leave_daemon(presence)" in rollback_body and
        "return start_status;" in rollback_body and
        "errno = start_errno > 0 ? start_errno : EIO;" in rollback_body,
        "failed-start rollback must complete its grace window before preserving the primary error")

daemon_result = body(storage, "storage_log_daemon_start_result(")
require("status = rc_first_service_start_status(status, ENOENT);" in daemon_result and
        "status = rc_first_service_start_status(status, process_status);" in daemon_result and
        "return status;" in daemon_result,
        "daemon readiness helper must return absent and unknown process failures")

# Firewall refresh decisions must not depend on lossy NVRAM match helpers.
# The shared policy includes presence transitions plus confirmed final absence,
# so an explicit stop also clears stale mappings after an earlier daemon crash.
ftp_firewall = body(storage, "control_ftp_fw(void)")
ftp_start_reconcile = body(ftp_policy, "ftp_start_firewall_reconcile_needed(")
ftp_stop_firewall_policy = body(ftp_policy, "ftp_stop_firewall_state_status(")
require("errno = 0;" in ftp_firewall and
        "final_presence = is_ftp_run();" in ftp_firewall and
        "probe_errno = errno;" in ftp_firewall and
        "ftp_stop_should_reconcile_firewall(final_presence)" in ftp_firewall and
        "state_status = ftp_stop_firewall_state_status(final_presence, probe_errno);" in ftp_firewall and
        "errno = state_status;" in ftp_firewall and
        "return restart_firewall();" in ftp_firewall and
        "return -1;" in ftp_firewall and
        'nvram_match("' not in ftp_firewall,
        "FTP stop cleanup must refresh only after final absence and report RUNNING/UNKNOWN post-stop state")
require("if (final_presence == PROCESS_PRESENCE_ABSENT)" in ftp_stop_firewall_policy and
        "if (final_presence == PROCESS_PRESENCE_RUNNING)" in ftp_stop_firewall_policy and
        "if (final_presence == PROCESS_PRESENCE_UNKNOWN && probe_errno > 0)" in ftp_stop_firewall_policy and
        "return EBUSY;" in ftp_stop_firewall_policy and
        "return EIO;" in ftp_stop_firewall_policy,
        "FTP post-stop firewall state policy must distinguish ABSENT, RUNNING and UNKNOWN")
ftp_test_normalized = " ".join(ftp_test.split())
for marker in (
        "ftp_stop_firewall_state_status(PROCESS_PRESENCE_ABSENT, EACCES)",
        "ftp_stop_firewall_state_status(PROCESS_PRESENCE_RUNNING, EACCES)",
        "ftp_stop_firewall_state_status(PROCESS_PRESENCE_UNKNOWN, EACCES)",
        "ftp_stop_firewall_state_status(PROCESS_PRESENCE_UNKNOWN, 0)",
        "ftp_stop_firewall_state_status((enum process_presence)9, EACCES)",
):
    require(marker in ftp_test_normalized, "FTP post-stop state regression missing case: " + marker)
require("after == PROCESS_PRESENCE_ABSENT" in ftp_start_reconcile and
        "after != PROCESS_PRESENCE_RUNNING" in ftp_start_reconcile and
        "before == PROCESS_PRESENCE_ABSENT || daemon_started != 0" in ftp_start_reconcile and
        "ftp_start_firewall_reconcile_needed( PROCESS_PRESENCE_ABSENT" in ftp_test_normalized and
        "ftp_start_firewall_reconcile_needed( PROCESS_PRESENCE_UNKNOWN" in ftp_test_normalized,
        "FTP startup reconciliation must require confirmed absence, a known start transition, or a confirmed launch")
for signature, suffix, label in (
        ("restart_torrent(void)", "torrent", "Transmission"),
        ("restart_aria(void)", "aria", "Aria")):
    restart_body = body(storage, signature)
    restart_compact = "".join(restart_body.split())
    before_probe = "is_run_before=is_{}_run();".format(suffix)
    stop_call = "stop_status=stop_{}_locked();".format(suffix)
    launch = "restart_status=run_{}_with_enable_state(&daemon_started,service_enabled);".format(suffix)
    after_probe = "is_run_after=is_{}_run();".format(suffix)
    unknown_gate = "if(is_run_after!=PROCESS_PRESENCE_ABSENT&&is_run_after!=PROCESS_PRESENCE_RUNNING)"
    reconcile = "storage_service_start_firewall_refresh_needed(is_run_before,is_run_after,daemon_started)"
    firewall_call = "firewall_status=restart_firewall();"
    required_markers = {
        "process presence declaration": "enumprocess_presenceis_run_before,is_run_after,stop_presence;",
        "lock and launch state": "intstorage_lock,daemon_started=0;",
        "pre-restart process probe": before_probe,
        "stop helper": stop_call,
        "stop-state recheck": "stop_presence=is_{}_run();".format(suffix),
        "confirmed-absence compensation gate":
            "storage_service_restart_stop_compensated_by_absence(stop_status,stop_presence)",
        "snapshot-consuming launch helper": launch,
        "post-restart process probe": after_probe,
        "probe errno capture": "restart_probe_errno=errno;",
        "UNKNOWN presence gate": unknown_gate,
        "firewall transition policy": reconcile,
        "firewall refresh call": firewall_call,
    }
    missing_markers = [name for name, marker in required_markers.items()
                       if marker not in restart_compact]
    require(not missing_markers,
            label + " restart missing required source markers: " + ", ".join(missing_markers))
    positions = {name: restart_compact.index(marker)
                 for name, marker in required_markers.items()}
    require("cannot verify daemon after restart; skipping firewall/UPnP refresh" in restart_body,
            label + " restart must skip firewall refresh when daemon presence is UNKNOWN")
    require("if(stop_presence==PROCESS_PRESENCE_UNKNOWN)" in restart_compact and
            "if(stop_presence==PROCESS_PRESENCE_RUNNING)" in restart_compact,
            label + " restart must fail closed when the stopped daemon remains or its inventory is UNKNOWN")
    require(positions["pre-restart process probe"] < positions["stop helper"] <
            positions["stop-state recheck"] <
            positions["confirmed-absence compensation gate"] <
            positions["snapshot-consuming launch helper"] <
            positions["post-restart process probe"] <
            positions["UNKNOWN presence gate"] <
            positions["firewall transition policy"] <
            positions["firewall refresh call"],
            label + " restart must verify daemon state before firewall reconciliation")
    require('nvram_match("fw_enable_x"' not in restart_body,
            label + " restart must use checked firewall configuration rather than lossy NVRAM matching")

storage_stop = body(storage, "stop_stor_apps(void)")
storage_start = body(storage, "start_stor_apps(void)")
for function, label in ((storage_stop, "stop"), (storage_start, "start")):
    refresh_gate = ("if (need_restart_fw && !firewall_refresh_blocked)"
                    if label == "stop" else "if (need_restart_fw)")
    require('nvram_match("ftpd_wopen"' not in function and
            'nvram_match("fw_enable_x"' not in function and
            refresh_gate in function and
            "firewall_status = restart_firewall();" in function,
            "storage " + label + " must rebuild firewall from checked configuration")

require("firewall_refresh_blocked = 0;" in storage_stop and
        "storage_service_stop_firewall_refresh_allowed(ftp_final_presence)" in storage_stop and
        "if (need_restart_fw && !firewall_refresh_blocked)" in storage_stop,
        "storage stop firewall refresh must be blocked while any dynamic-mapping daemon remains active or unknown")
for daemon in ("torrent", "aria"):
    require("{}_initial_presence = is_{}_run();".format(daemon, daemon) in storage_stop and
            "{}_final_presence = is_{}_run();".format(daemon, daemon) in storage_stop and
            "storage_service_stop_firewall_refresh_allowed({}_final_presence)".format(daemon) in storage_stop,
            "storage stop must gate shared firewall refresh on final {} presence".format(daemon))
ftp_stop_reconcile = body(ftp_policy, "ftp_storage_stop_needs_firewall_refresh(")
require("ftp_stop_status = stop_ftp_locked(&ftp_final_presence);" in storage_stop and
        "stop_status = storage_service_stop_status_merge(stop_status, ftp_stop_status);" in storage_stop and
        re.search(
            r"ftp_storage_stop_needs_firewall_refresh\s*\(\s*ftp_final_presence\s*\)",
            storage_stop,
        ) is not None and
        "return ftp_stop_should_reconcile_firewall(final_presence);" in ftp_stop_reconcile and
        "ftp_storage_stop_needs_firewall_refresh(PROCESS_PRESENCE_ABSENT)" in ftp_test and
        "ftp_storage_stop_needs_firewall_refresh(PROCESS_PRESENCE_RUNNING)" in ftp_test and
        "ftp_storage_stop_needs_firewall_refresh(PROCESS_PRESENCE_UNKNOWN)" in ftp_test and
        "storage_service_stop_status_merge(-2, -3) == -2" in ftp_test,
        "storage FTP stop must preserve detailed failure and reconcile only after final confirmed absence")
require("ftp_run_before = is_ftp_run();" in storage_start and
        "ftp_run_after = is_ftp_run();" in storage_start and
        "ftp_run_started" in storage_start and
        "ftp_start_firewall_reconcile_needed(" in storage_start and
        storage_start.index("ftp_run_before = is_ftp_run();") <
        storage_start.index("service_status = run_ftp_with_start_state(&ftp_run_started);") <
        storage_start.index("ftp_run_after = is_ftp_run();") <
        storage_start.index("ftp_start_firewall_reconcile_needed("),
        "storage FTP startup must reconcile checked before/after inventory and confirmed launch state")

storage_start_compact = "".join(storage_start.split())
for daemon in ("torrent", "aria"):
    before = "{}_run_before=is_{}_run();".format(daemon, daemon)
    after = "{}_run_after=is_{}_run();".format(daemon, daemon)
    started = "{}_run_started".format(daemon)
    launch = "service_status=run_{}_with_start_state(&{});".format(daemon, started)
    refresh = "storage_service_start_firewall_refresh_needed({}_run_before,{}_run_after,{})".format(
        daemon, daemon, started)
    require(before in storage_start_compact and after in storage_start_compact and
            started in storage_start_compact and launch in storage_start_compact and
            refresh in storage_start_compact and
            storage_start_compact.index(before) < storage_start_compact.index(launch) <
            storage_start_compact.index(after) < storage_start_compact.index(refresh),
            "storage {} start must reconcile its own checked before/after inventory and launch state".format(daemon))
start_firewall_policy = body(policy, "storage_service_start_firewall_refresh_needed(")
start_firewall_test = " ".join(storage_start_test.split())
require("final_presence == PROCESS_PRESENCE_ABSENT" in start_firewall_policy and
        "daemon_started != 0 ||" in start_firewall_policy and
        "initial_presence == PROCESS_PRESENCE_RUNNING" in start_firewall_policy and
        "initial_presence == PROCESS_PRESENCE_UNKNOWN" in start_firewall_policy and
        "final_presence != PROCESS_PRESENCE_RUNNING" in start_firewall_policy and
        "initial_presence == PROCESS_PRESENCE_ABSENT || daemon_started != 0" in start_firewall_policy and
        "Repeated starts and restarts reconcile only from confirmed process state" in storage_start_test and
        "PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING, 0, 0" in start_firewall_test and
        "PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_UNKNOWN, 0, 0" in start_firewall_test and
        "PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT, 0, 0" in start_firewall_test and
        "PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT, 1, 1" in start_firewall_test,
        "Transmission/Aria startup firewall policy must suppress repeated RUNNING and UNKNOWN rebuilds")

storage_start = body(storage, "start_stor_apps(void)")
storage_start_compact = "".join(storage_start.split())
require(storage_start.count("rc_first_service_start_status(") == 9 and
        all(call in storage_start for call in (
            "service_status = run_ftp_with_start_state(&ftp_run_started);",
            "service_status = run_samba();",
            "service_status = run_nfsd_locked();",
            "service_status = run_dms(0);",
            "service_status = run_itunes_with_start_state();",
            "service_status = run_torrent_with_start_state(&torrent_run_started);",
            "service_status = run_aria_with_start_state(&aria_run_started);",
            "firewall_status = restart_firewall();",
            "start_status = rc_first_service_start_status(start_status, firewall_status);",
            "samba_nmbd_dhcp_refresh_required(",
            "notify_rc_status(RCN_RESTART_DHCPD)",
        )) and
        storage_start.index("firewall_status = restart_firewall();") <
        storage_start.index("return start_status;"),
        "all storage service statuses, WINS DHCP refresh and firewall refresh must be aggregated")
nmbd_before = storage_start_compact.index(
    'nmbd_before_presence=process_inventory_scan("nmbd"')
samba_start = storage_start_compact.index("service_status=run_samba();", nmbd_before)
nmbd_after = storage_start_compact.index(
    'nmbd_after_presence=process_inventory_scan("nmbd"', samba_start)
wins_change = storage_start_compact.index(
    "samba_nmbd_dhcp_refresh_required(", nmbd_after)
require("nmbd_before_presence,nmbd_after_presence,service_status)" in
        storage_start_compact[wins_change:],
        "failed-start WINS reconciliation must include the Samba launch status")
wins_refresh = storage_start_compact.index(
    "wins_refresh_status=notify_rc_status(RCN_RESTART_DHCPD);", wins_change)
wins_aggregate = storage_start_compact.index(
    "start_status=rc_first_service_start_status(", wins_refresh)
assert nmbd_before < samba_start < nmbd_after < wins_change < wins_refresh < wins_aggregate
assert "start_status,wins_refresh_status);" in storage_start_compact[wins_aggregate:]
assert "process_snapshot_release(&nmbd_before_snapshot);" in storage_start_compact
assert "process_snapshot_release(&nmbd_after_snapshot);" in storage_start_compact

require("PROCESS_PRESENCE_UNKNOWN" in daemon_wait_policy and
        "return -1;" in daemon_wait_policy and "EIO" in daemon_wait_policy,
        "generic detached-daemon wait must fail immediately on unknown process state")
require("PROCESS_PRESENCE_UNKNOWN" in ftp_test and "EACCES" in ftp_test,
        "FTP wait regression must cover process-inventory failures")


# A read failure from the close-on-exec pipe does not prove the forked
# child exited; kill and reap that exact child before daemon-name rollback.
usb_start = body(services_usb, "static int\nstart_usb_printer_daemon(")
read_error_start = usb_start.index("if (read_error != 0)")
read_error_end = usb_start.index("if (received == 0)", read_error_start)
read_error_branch = usb_start[read_error_start:read_error_end]
read_error_compact = "".join(read_error_branch.split())
terminate_call = "usb_printer_terminate_and_reap_child(child,&child_status,kill,waitpid)"
require(terminate_call in read_error_compact,
        "USB printer exec-pipe read failure must terminate and reap its direct child")
require(read_error_compact.index(terminate_call) <
        read_error_compact.index("usb_printer_daemon_start_failure_recover"),
        "USB printer daemon-name rollback must follow exact-child termination/reaping")
for token in ("signal_child(child,SIGKILL)",
              "if(signal_error==ESRCH)",
              "usb_printer_reap_failed_exec_child(",
              "if(reap_status==ECHILD)"):
    require(token in "".join(usb_child_reap_policy.split()),
            "USB printer child abort/reap policy missing " + token)
for case in ("test_terminate_and_reap_retries_kill_and_wait_interruptions",
             "test_terminate_and_reap_treats_esrch_and_echild_as_already_gone",
             "test_terminate_and_reap_does_not_block_after_kill_error",
             "test_terminate_and_reap_bounds_persistent_kill_eintr",
             "test_real_running_child_is_terminated_and_reaped"):
    require(case in usb_child_reap_test and case + "() == 0" in usb_child_reap_test,
            "USB printer child cleanup regression missing " + case)


# PID 1's SIGCHLD handler drains waitpid(-1), so the USB launcher must
# keep its direct child unreapable until exact-PID cleanup finishes.
usb_start_compact = "".join(usb_start.split())
mask_block = usb_start_compact.index("usb_printer_sigchld_block_with_ops(")
fork_call = usb_start_compact.index("child=fork();")
require(mask_block < fork_call,
        "USB printer launcher must block SIGCHLD before fork")
read_branch_start = usb_start_compact.index("if(read_error!=0)")
read_branch_end = usb_start_compact.index("if(received==0)", read_branch_start)
read_branch_compact = usb_start_compact[read_branch_start:read_branch_end]
require(read_branch_compact.index(terminate_call) <
        read_branch_compact.index("usb_printer_sigchld_restore_mask_with_ops(") <
        read_branch_compact.index("usb_printer_daemon_start_failure_recover("),
        "USB printer exact child must be reaped before SIGCHLD is unblocked and rollback begins")
success_branch_start = usb_start_compact.index("if(received==0)")
success_branch_end = usb_start_compact.index("if(received==sizeof(exec_error))", success_branch_start)
require("usb_printer_sigchld_restore_mask_with_ops(" in
        usb_start_compact[success_branch_start:success_branch_end],
        "USB printer successful exec must restore the caller's SIGCHLD mask before readiness wait")
fork_failure_start = usb_start_compact.index("if(child<0)")
fork_failure_end = usb_start_compact.index("if(child==0)", fork_failure_start)
require("usb_printer_sigchld_restore_mask_with_ops(" in
        usb_start_compact[fork_failure_start:fork_failure_end],
        "USB printer fork failure must restore the caller's SIGCHLD mask")
exec_failure_start = usb_start_compact.index("if(received==sizeof(exec_error))")
exec_failure_end = usb_start_compact.index("returnsaved_exec_error;", exec_failure_start)
exec_failure_branch = usb_start_compact[exec_failure_start:exec_failure_end]
require("usb_printer_sigchld_restore_mask_with_ops(" in exec_failure_branch,
        "USB printer exec failure must restore the caller's SIGCHLD mask after reaping")
partial_failure_start = exec_failure_end + len("return saved_exec_error;")
partial_failure_end = usb_start_compact.index("errno=EIO;", partial_failure_start)
partial_failure_branch = usb_start_compact[partial_failure_start:partial_failure_end]
require("usb_printer_sigchld_restore_mask_with_ops(" in partial_failure_branch,
        "USB printer partial exec-error frame must restore the caller's SIGCHLD mask")
for token in ("usb_printer_sigchld_block_with_ops",
              "usb_printer_sigchld_restore_mask_with_ops",
              "SIG_BLOCK", "SIG_SETMASK"):
    require(token in usb_child_reap_policy,
            "USB printer launcher SIGCHLD mask policy missing " + token)
for case in ("test_sigchld_mask_blocks_and_restores_exact_caller_state",
             "test_terminate_and_reap_requires_sigchld_blocked_by_caller"):
    require(case in usb_child_reap_test and case + "() == 0" in usb_child_reap_test,
            "USB printer SIGCHLD race regression missing " + case)


# Printer daemon stop results must reach the firmware flash gate.
for declaration in ("int stop_u2ec(void);", "int stop_lpd(void);",
                    "int stop_p910nd(void);", "int stop_usb_printer_spoolers(void);"):
    require(declaration in rc_header, "RC header must expose checked printer stop API: " + declaration)
for signature in ("int\nstop_u2ec(void)", "int\nstop_lpd(void)", "int\nstop_p910nd(void)"):
    stop_fn = body(services_usb, signature)
    require("return usb_printer_kill_services(" in stop_fn and
            "return kill_services(" not in stop_fn,
            "printer stop must use executable-bound lifecycle stop: " + signature)
printer_stop_unlocked = body(services_usb, "stop_usb_printer_spoolers_unlocked(void)")
printer_stop = body(services_usb, "int\nstop_usb_printer_spoolers(void)")
printer_transaction = body(services_usb, "usb_printer_spoolers_start_transaction(int call_fw)")
for daemon in ("u2ec", "lpd", "p910nd"):
    require('"' + daemon + '"' in printer_stop_unlocked,
            "printer stop aggregate must include " + daemon)
require("record_usb_printer_stop_status" in printer_stop_unlocked and
        "return stop_status;" in printer_stop_unlocked,
        "printer group must aggregate every stop result")
require("usb_printer_lifecycle_lock_acquire()" in printer_stop and
        "stop_usb_printer_spoolers_unlocked()" in printer_stop and
        "usb_printer_lifecycle_finish(" in printer_stop,
        "public printer stop must hold the lifecycle lock")
require("usb_printer_lifecycle_lock_acquire()" in printer_transaction and
        "services_protected_listener_start_status(" in printer_transaction and
        "usb_printer_stop_spoolers_with_rollback_unlocked()" in printer_transaction and
        "stop_usb_printer_spoolers_unlocked()" not in printer_transaction and
        "usb_printer_lifecycle_finish(" in printer_transaction,
        "printer start transaction must use locked group-stop rollback")
transaction_lock = printer_transaction.index("usb_printer_lifecycle_lock_acquire()")
transaction_authorization = printer_transaction.index(
    "services_protected_listener_start_status("
)
transaction_stop = printer_transaction.index(
    "usb_printer_stop_spoolers_with_rollback_unlocked()"
)
transaction_abort_gate = printer_transaction.index("if (stop_status != 0)", transaction_stop)
transaction_abort = printer_transaction.index(
    "return usb_printer_lifecycle_finish(lock_fd, stop_status);", transaction_abort_gate)
transaction_exec = printer_transaction.index("exec_printer_daemons(call_fw)", transaction_abort)
transaction_finish = printer_transaction.index(
    "return usb_printer_lifecycle_finish(lock_fd, stop_status);", transaction_exec)
require(transaction_lock < transaction_authorization < transaction_stop <
        transaction_abort_gate < transaction_abort < transaction_exec < transaction_finish,
        "printer start must keep authorization, rollback, failure handling and launch under one lock")
require("stop_usb_printer_spoolers()" not in printer_transaction,
        "printer start transaction must not recursively acquire the public stop lock")
for signature, call_fw in (("restart_usb_printer_spoolers(void)", "0"),
                           ("try_start_usb_printer_spoolers(void)", "1")):
    starter = body(services_usb, signature)
    require("return usb_printer_spoolers_start_transaction(" + call_fw + ");" in starter,
            "printer public entrypoint must use serialized transaction: " + signature)
stop_all = body(services, "stop_services_internal(int stopall, int stop_usb_printer)")
require("errno = stop_errno;" in stop_all,
        "stop_services must restore the first stop errno")
for daemon in ("p910nd", "lpd", "u2ec", "IPTV proxies",
               "scutclient", "mentohust", "vlmcsd", "iperf3",
               "AdGuardHome", "Shadowsocks", "Shadowsocks tunnel",
               "Adbyby", "DDNSTO", "SQM", "AliyunDrive WebDAV",
               "WireGuard", "SmartDNS", "ZeroTier", "AliDDNS", "ttyd", "FRP"):
    require('RECORD_SERVICE_STOP(&stop_status, &stop_errno, "' + daemon + '"' in stop_all,
            "stop_services must aggregate stop status: " + daemon)

optional_identity_processes = {
    "scutclient": "bin_scutclient",
    "mentohust": "bin_mentohust",
    "vlmcsd": "vlmcsd",
    "iperf3": "iperf3",
}
for name, script in (
    ("scutclient", "/usr/bin/scutclient.sh"),
    ("mentohust", "/usr/bin/mentohust.sh"),
    ("ttyd", "/usr/bin/ttyd.sh"),
    ("ss", "/usr/bin/shadowsocks.sh"),
    ("ss_tunnel", "/usr/bin/ss-tunnel.sh"),
    ("vlmcsd", "/usr/bin/vlmcsd.sh"),
    ("iperf3", "/usr/bin/iperf3.sh"),
    ("adguardhome", "/usr/bin/adguardhome.sh"),
    ("ddnsto", "/usr/bin/ddnsto.sh"),
    ("sqm", "/usr/lib/sqm/run.sh"),
    ("aldriver", "/usr/bin/aliyundrive-webdav.sh"),
    ("wireguard", "/usr/bin/wireguard.sh"),
    ("adbyby", "/usr/bin/adbyby.sh"),
    ("smartdns", "/usr/bin/smartdns.sh"),
    ("aliddns", "/usr/bin/aliddns.sh"),
):
    stop_body = body(services, "int stop_" + name + "(void)")
    if name in ("scutclient", "mentohust"):
        normalized = "".join(stop_body.split())
        service_name = "SCUTclient" if name == "scutclient" else "MentoHUST"
        expected_action = (
            'returnservices_eval_script_action_status("' + service_name + '","'
            + script + '","stop");'
        )
        require(expected_action in normalized,
                "RC stop must normalize the shell-owned lifecycle result: " + name)
        shell_source = scutclient_script if name == "scutclient" else mentohust_script
        executable = "$scutclient_exec" if name == "scutclient" else "$mentohust_process_name"
        stop_script = body(shell_source, "func_stop()")
        require(('pl_stop_named "' + executable + '" 3 2') in stop_script and
                'stop_status=$?' in stop_script and
                'return "$stop_status"' in stop_script,
                "locked shell stop must verify identity-bound process absence and preserve failure: " + name)
        require("pl_lifecycle_lock_acquire " + name in shell_source and
                "pl_lifecycle_lock_release" in shell_source and
                'exit "$action_status"' in shell_source,
                "shell lifecycle lock must cover and propagate stop action: " + name)
        dispatch = shell_source[shell_source.rfind('case "$1" in'):]
        stop_arm = dispatch.split("stop)", 1)[1].split("restart)", 1)[0]
        normalized_stop_arm = " ".join(stop_arm.split())
        require("func_stop" in normalized_stop_arm and "action_status=$?" in normalized_stop_arm,
                "shell stop dispatcher must preserve func_stop status: " + name)
    elif name in ("vlmcsd", "iperf3"):
        # These wrappers clear stale errno and keep launcher status separate
        # from the post-stop inventory check, so the stop command's errno is
        # captured before the identity-bound process scan.
        normalized = "".join(stop_body.split())
        launcher = 'command_status=eval("{0}","stop");'.format(script)
        postcondition = 'returnoptional_daemon_stop_status("{0}","{1}",command_status);'.format(
            name, optional_identity_processes[name])
        require("errno=0;" in normalized and
                normalized.index("errno=0;") < normalized.index(launcher) <
                normalized.index(postcondition),
                "identity-managed stop must clear stale errno, preserve launcher status, and verify daemon absence: " + name)
    elif name in optional_identity_processes:
        normalized = " ".join(stop_body.split())
        expected = ('return optional_daemon_stop_status("{0}", "{1}", '
                    'eval("{2}", "stop"));').format(
                        name, optional_identity_processes[name], script)
        require(expected in normalized,
                "identity-managed stop must preserve command status and verify daemon absence: " + name)
    elif name == "ss_tunnel":
        normalized_stop = " ".join(stop_body.split())
        require("ss_tunnel_script_status(&available)" in stop_body and
                "if (status != 0)" in stop_body and
                "rc_service_lifecycle_restore_errno(status)" in stop_body and
                "if (!available)" in stop_body and
                'optional_daemon_presence("ss-tunnel", &scan_error)' in stop_body and
                "ss_tunnel_missing_helper_stop_status(presence, scan_error)" in stop_body and
                "return 0;" in stop_body and
                ('return services_eval_script_action_status( "Shadowsocks tunnel", '
                 '"/usr/bin/ss-tunnel.sh", "stop");') in normalized_stop and
                "eval(" not in stop_body,
                "optional tunnel stop must fail closed without a helper and normalize installed-helper status")
    elif name in ("ttyd", "ss", "ddnsto", "aldriver", "smartdns"):
        service_name = {
            "ttyd": "ttyd",
            "ss": "Shadowsocks",
            "ddnsto": "DDNS.to",
            "aldriver": "AliyunDrive WebDAV",
            "smartdns": "SmartDNS",
        }[name]
        normalized = "".join(stop_body.split())
        expected_action = (
            'returnservices_eval_script_action_status("' + service_name.replace(" ", "") + '","'
            + script + '","stop");'
        )
        require(expected_action in normalized and "eval(" not in stop_body,
                "optional stop must use the normalized script-action adapter: " + name)
    elif name in ("adguardhome", "sqm", "wireguard", "adbyby", "aliddns"):
        normalized = "".join(stop_body.split())
        require(("return" + name + '_run_action("stop");') in normalized,
                "optional stop must use its normalized lifecycle helper: " + name)
    else:
        require('return eval("' + script + '","stop");' in stop_body,
                "optional service stop must propagate its shell status: " + name)
    require("int stop_" + name + "(void);" in rc_header,
            "RC header must expose checked stop status: " + name)

optional_policy = read("trunk/user/rc/src/optional_daemon_policy.h")
optional_presence = body(services, "optional_daemon_presence(const char *process_name, int *scan_error)")
require("process_inventory_scan(process_name, &snapshot)" in optional_presence and
        "process_snapshot_release(&snapshot)" in optional_presence and
        "PROCESS_PRESENCE_UNKNOWN" in optional_presence,
        "optional daemon inventory must preserve UNKNOWN and release its snapshot")
optional_stop = body(services, "optional_daemon_stop_status(const char *service_name, const char *process_name,")
require("optional_daemon_presence(process_name, &scan_error)" in optional_stop and
        "optional_daemon_stop_complete(command_status, presence)" in optional_stop,
        "optional daemon stop must verify tri-state process absence after the command")
stop_policy = body(optional_policy, "optional_daemon_stop_complete(int command_status, enum process_presence state)")
require("if (command_status != 0)" in stop_policy and
        "return command_status;" in stop_policy and
        "state == PROCESS_PRESENCE_ABSENT ? 0 : -1" in stop_policy,
        "optional daemon stop policy must preserve command errors and require confirmed ABSENT")

script_action_status = body(
    services, "services_eval_script_action_status(const char *service_name,"
)
require("launch_status = eval(script_path, action);" in script_action_status and
        "launch_errno = errno;" in script_action_status and
        re.search(
            r"rc_service_eval_failure_errno\s*\(\s*launch_status\s*,\s*launch_errno\s*\)",
            script_action_status
        ) is not None and
        "errno = failure_errno;" in script_action_status,
        "script service wrapper must normalize child wait status to errno-style failure")

zerotier_stop = body(services, "int stop_zerotier(void)")
require(re.search(
            r'\breturn\s+services_eval_script_action_status\s*\(\s*"ZeroTier"'
            r'\s*,\s*"/usr/bin/zerotier\.sh"\s*,\s*"stop"\s*\)\s*;',
            zerotier_stop) is not None and
        "int stop_zerotier(void);" in rc_header,
        "ZeroTier stop must propagate normalized launcher status")
zerotier_restart = body(services, "int restart_zerotier(void)")
require(re.search(
            r'\breturn\s+services_eval_script_action_status\s*\(\s*"ZeroTier"'
            r'\s*,\s*"/usr/bin/zerotier\.sh"\s*,\s*"restart"\s*\)\s*;',
            zerotier_restart) is not None and
        "stop_zerotier()" not in zerotier_restart and
        "start_zerotier()" not in zerotier_restart and
        "int restart_zerotier(void);" in rc_header,
        "ZeroTier C restart must delegate to the lock-scoped shell transaction")
zerotier_locked_action = body(zerotier_script, "zerotier_lifecycle_locked_action()")
zerotier_lock_run = body(zerotier_script, "zerotier_lifecycle_lock_run()")
zerotier_lock_execute = body(zerotier_script, "zerotier_lifecycle_lock_execute()")
zerotier_restart_action = zerotier_locked_action.split("restart)", 1)[1].split(";;", 1)[0]
restart_order = (
    zerotier_restart_action.index("zerotier_read_enable_state || return $?"),
    zerotier_restart_action.index('if [ "$zt_enable_value" = 1 ]; then'),
    zerotier_restart_action.index("if zerotier_prepare_start_config; then"),
    zerotier_restart_action.index("zt_restart_preflight_status=$?"),
    zerotier_restart_action.index('return "$zt_restart_preflight_status"'),
    zerotier_restart_action.index("if stop_zero; then :; else"),
    zerotier_restart_action.index("zt_restart_stop_status=$?"),
    zerotier_restart_action.index('return "$zt_restart_stop_status"'),
    zerotier_restart_action.index('[ "$zt_enable_value" = 1 ] || return 0'),
    zerotier_restart_action.index("zerotier_launch_prepared"),
)
require(restart_order == tuple(sorted(restart_order)) and
        zerotier_restart_action.count("zerotier_prepare_start_config") == 1 and
        zerotier_restart_action.count("zerotier_launch_prepared") == 1 and
        "start_zero" not in zerotier_restart_action and
        "zt_restart_preflight_status=$?" in zerotier_restart_action and
        'return "$zt_restart_preflight_status"' in zerotier_restart_action and
        "zt_restart_stop_status=$?" in zerotier_restart_action and
        'return "$zt_restart_stop_status"' in zerotier_restart_action,
        "ZeroTier restart must preflight replacement config before stop, preserve preflight/stop errors, and launch only after successful stop")
require('zerotier_lifecycle_lock_execute "$zt_lock_file" "$zt_wait_seconds" zerotier_lifecycle_locked_action "$zt_action"' in zerotier_lock_run and
        "zerotier_lifecycle_lock_prepare" in zerotier_lock_run and
        "flock -n 9" in zerotier_lock_execute and
        'if "$@"; then zt_action_status=0; else zt_action_status=$?; fi' in zerotier_lock_execute and
        "exec 9>&-" in zerotier_lock_execute,
        "ZeroTier lifecycle action must remain inside the bounded operation lock")
require("TEST_ZT_ENABLE_STATUS=19" in zerotier_test and
        "TEST_ZT_PREPARE_STATUS=29" in zerotier_test and
        "TEST_ZT_STOP_STATUS=17" in zerotier_test and
        "TEST_ZT_LAUNCH_STATUS=23" in zerotier_test and
        "ZeroTier restart selector, ordering or failure propagation regression" in zerotier_test,
        "ZeroTier restart regression must cover selector, preflight, stop and launch errors")
require('RECORD_SERVICE_STOP(&stop_status, &stop_errno, "ZeroTier", stop_zerotier())' in stop_all,
        "stop_services must aggregate ZeroTier stop status")

frp_stop = body(services, "int stop_frp(void)")
require("return status;" in frp_stop and 'eval("/usr/bin/frp.sh","stop")' in frp_stop,
        "FRP stop must propagate the launcher status")
require("int stop_frp(void);" in rc_header,
        "RC header must expose checked FRP stop status")
for name in ("scutclient", "mentohust", "ttyd", "ss", "ss_tunnel",
             "vlmcsd", "iperf3", "sqm", "aldriver", "wireguard"):
    restart_body = body(services, "int restart_" + name + "(void)")
    start_call = "start_" + name + "();"
    mode_wrappers = {
        "scutclient": ("SCUT client", "scutclient_enable", "enabled"),
        "mentohust": ("MentoHUST", "mentohust_enable", "enabled"),
        "ttyd": ("ttyd", "ttyd_enable", "ttyd_mode"),
        "ss": ("Shadowsocks", "ss_enable", "ss_enable"),
        "ss_tunnel": ("Shadowsocks tunnel", "ss-tunnel_enable", "ss_tunnel_mode"),
        "vlmcsd": ("vlmcsd", "vlmcsd_enable", "enabled"),
        "iperf3": ("iperf3", "iperf3_enable", "enabled"),
    }
    if name in ("scutclient", "mentohust", "ttyd"):
        # These daemons own the enabled restart transaction in their shell
        # scripts. C validates mode before dispatch; one shell action holds
        # the lifecycle lock across stop + optional start.
        display_name, option_name, mode_variable = mode_wrappers[name]
        script_path = "/usr/bin/" + name + ".sh"
        if name == "scutclient":
            shell_source = scutclient_script
        elif name == "mentohust":
            shell_source = mentohust_script
        else:
            shell_source = ttyd_script
        require(("int " + mode_variable + " = 0;") in restart_body and
                "int config_status;" in restart_body and
                "config_status = service_enabled_mode_status(" in restart_body and
                '"' + display_name + '", "' + option_name + '", &' + mode_variable in restart_body and
                "if (config_status != 0)" in restart_body and
                "return config_status;" in restart_body,
                "restart must validate " + name + " mode before any stop side effect")
        if name == "ttyd":
            enabled_restart = has_script_action_status(
                restart_body, display_name, script_path, r'"restart"'
            )
            require("if (ttyd_mode != 1)" in restart_body and
                    "return stop_ttyd();" in restart_body and
                    enabled_restart and
                    restart_body.index("if (ttyd_mode != 1)") <
                    restart_body.index("return stop_ttyd();") <
                    restart_body.index("services_eval_script_action_status"),
                    "ttyd must stop when disabled and delegate enabled restart through the normalized script action")
        else:
            require(has_script_action_status(
                        restart_body, display_name, script_path,
                        r'enabled\s*\?\s*"restart"\s*:\s*"stop"'
                    ) and
                    "stop_" + name + "();" not in restart_body and
                    "start_" + name + "_with_mode(" not in restart_body,
                    "restart must delegate one normalized serialized transaction to the " + name + " script")
        dispatch_at = shell_source.rfind('case "$1" in')
        dispatch = shell_source[dispatch_at:]
        restart_at = dispatch.index("restart)")
        restart_arm = dispatch[restart_at + len("restart)"):].split(";;", 1)[0]
        normalized_restart_arm = " ".join(restart_arm.split())
        if name == "ttyd":
            ttyd_restart = body(ttyd_script, "func_restart()")
            normalized_ttyd_restart = " ".join(ttyd_restart.split())
            require("func_restart action_status=$?" in normalized_restart_arm and
                    "if func_prepare_restart; then" in normalized_ttyd_restart and
                    "if func_stop; then func_start action_status=$? else action_status=$? fi" in normalized_ttyd_restart and
                    'return "$action_status"' in ttyd_restart,
                    "ttyd shell restart must preflight, preserve stop/start status and return the transaction result")
        else:
            require("if func_stop; then func_start action_status=$? else action_status=$? fi" in normalized_restart_arm,
                    "shell restart must stop first and preserve replacement-start/stop status: " + name)
        lock_acquire = shell_source.index("pl_lifecycle_lock_acquire " + name)
        lock_release = shell_source.index("pl_lifecycle_lock_release", dispatch_at)
        exit_status = shell_source.index('exit "$action_status"', lock_release)
        require(lock_acquire < dispatch_at < lock_release < exit_status,
                "one lifecycle lock must cover the full " + name + " restart transaction")
        if name == "ttyd":
            ttyd_start = body(ttyd_script, "func_start()")
            ttyd_stop = body(ttyd_script, "func_stop()")
            require('pl_wait_started "$ttyd_exec" 1 4 1' in ttyd_start and
                    'pl_stop_named "$ttyd_exec" 3 2' in ttyd_start and
                    'return "$launch_status"' in ttyd_start,
                    "ttyd start must confirm readiness and roll back failed detached launch")
            require('pl_stop_named "$ttyd_exec" 3 2' in ttyd_stop and
                    'stop_status=$?' in ttyd_stop and
                    'return "$stop_status"' in ttyd_stop,
                    "ttyd stop must preserve the process-stop result")
        continue
    if name == "wireguard":
        # WireGuard validates its enable selector and delegates the complete
        # enabled restart to the launcher's single locked stop/start action.
        compact_restart = "".join(restart_body.split())
        require("intwireguard_enable;" in compact_restart and
                'service_enabled_mode_status("WireGuard","wireguard_enable",&wireguard_enable);' in compact_restart and
                "if(config_status!=0)returnconfig_status;" in compact_restart and
                "if(wireguard_enable!=1)returnstop_wireguard();" in compact_restart and
                "config_status=wireguard_start_authorization_status();" in compact_restart and
                'returnwireguard_run_action("restart");' in compact_restart and
                "returnstart_wireguard();" not in compact_restart,
                "WireGuard must validate selector/listener authorization and delegate one locked restart")
        wireguard_action = body(services, "wireguard_run_action(const char *action)")
        compact_wireguard_action = "".join(wireguard_action.split())
        wireguard_order = (
            "errno=0;",
            'launch_status=eval("/usr/bin/wireguard.sh",action);',
            "launch_errno=errno;",
            "if(launch_status==0)return0;",
            "failure_errno=rc_service_eval_failure_errno(launch_status,launch_errno);",
            "errno=failure_errno;",
            "returnfailure_errno;",
        )
        require(all(token in compact_wireguard_action for token in wireguard_order) and
                all(compact_wireguard_action.index(wireguard_order[i]) <
                    compact_wireguard_action.index(wireguard_order[i + 1])
                    for i in range(len(wireguard_order) - 1)) and
                'returnwireguard_run_action("stop");' in
                "".join(body(services, "int stop_wireguard(void)").split()),
                "WireGuard launcher must normalize wait status into errno for stop/restart")
        continue
    if name == "sqm":
        # SQM validates its enable flag in C, then delegates the full
        # teardown/reapply to a helper that normalizes the child wait status.
        sqm_action = body(services, "sqm_run_action(const char *action)")
        compact_sqm_action = "".join(sqm_action.split())
        require('launch_status=eval("/usr/lib/sqm/run.sh",action);' in compact_sqm_action and
                "launch_errno=errno;" in compact_sqm_action and
                "if(launch_status==0)return0;" in compact_sqm_action and
                "failure_errno=rc_service_eval_failure_errno(launch_status,launch_errno);" in compact_sqm_action and
                "errno=failure_errno;" in compact_sqm_action and
                "returnfailure_errno;" in compact_sqm_action and
                compact_sqm_action.index("errno=0;") <
                compact_sqm_action.index('launch_status=eval("/usr/lib/sqm/run.sh",action);') <
                compact_sqm_action.index("launch_errno=errno;") <
                compact_sqm_action.index("if(launch_status==0)return0;") <
                compact_sqm_action.index("failure_errno=rc_service_eval_failure_errno(launch_status,launch_errno);") <
                compact_sqm_action.index("errno=failure_errno;") <
                compact_sqm_action.index("returnfailure_errno;"),
                "SQM launcher helper must normalize child wait status into errno in order")
        sqm_stop = body(services, "int stop_sqm(void)")
        sqm_start = body(services, "int start_sqm(void)")
        require('return sqm_run_action("stop");' in sqm_stop and
                'return sqm_run_action("start");' in sqm_start and
                'return sqm_run_action("restart");' in restart_body,
                "SQM start/stop/restart must share the errno-normalizing launcher")
        require("int sqm_mode;" in restart_body and
                "int config_status = service_enabled_mode_status(" in restart_body and
                '"SQM", "sqm_enable", &sqm_mode' in restart_body and
                "if (config_status != 0)" in restart_body and
                "return config_status;" in restart_body and
                "if (sqm_mode != 1)" in restart_body and
                "return stop_sqm();" in restart_body and
                "return start_sqm();" not in restart_body,
                "SQM must validate enable state and delegate one atomic shell restart")
        continue
    if name == "aldriver":
        # AliyunDrive validates the selector before any stop and delegates
        # stop/start to its launcher's one locked restart transaction.
        compact_restart = "".join(restart_body.split())
        require("intenabled=0;" in compact_restart and
                'service_enabled_mode_status("AliyunDriveWebDAV","aliyundrive_enable",&enabled);' in compact_restart and
                "if(config_status!=0)returnconfig_status;" in compact_restart and
                'if(enabled==1){config_status=services_protected_listener_start_status("AliyunDriveWebDAV");if(config_status!=0)returnconfig_status;}' in compact_restart and
                'returnservices_eval_script_action_status("AliyunDriveWebDAV","/usr/bin/aliyundrive-webdav.sh","restart");' in compact_restart and
                "stop_aldriver()" not in restart_body and
                "start_aldriver()" not in restart_body,
                "AliyunDrive must preflight selector/authorization and delegate the normalized locked restart transaction")
        continue
    if name == "ss":
        # Shadowsocks moved selector handling and the complete restart transaction
        # into its serialized shell launcher; its C wrapper has no mode helper.
        ss_stop = body(services, "int stop_ss(void)")
        ss_start = body(services, "int start_ss(void)")
        require(has_script_action_status(
                    ss_stop, "Shadowsocks", "/usr/bin/shadowsocks.sh", r'"stop"'
                ),
                "Shadowsocks stop must delegate to its normalized lifecycle launcher")
        require(has_script_action_status(
                    ss_start, "Shadowsocks", "/usr/bin/shadowsocks.sh", r'"start"'
                ),
                "Shadowsocks start must delegate selector handling to its normalized lifecycle launcher")
        require(has_script_action_status(
                    restart_body, "Shadowsocks", "/usr/bin/shadowsocks.sh", r'"restart"'
                ) and
                "stop_ss()" not in restart_body and
                "start_ss()" not in restart_body and
                "start_ss_with_mode(" not in restart_body,
                "Shadowsocks restart must delegate one normalized serialized launcher transaction")
        continue
    if name == "iperf3":
        # iperf3 uses the same architectural boundary: C validates enable/listener
        # policy, while the shell launcher serializes identity-safe stop, tri-state
        # absence recovery, and replacement startup under one lifecycle lock.
        compact_restart = "".join(restart_body.split())
        read_call = 'service_enabled_mode_status("iperf3","iperf3_enable",&enabled);'
        require(
            "intenabled=0;intconfig_status;" in compact_restart and
            read_call in compact_restart and
            compact_restart.index(read_call) < compact_restart.index("if(config_status!=0)") <
            compact_restart.index("if(enabled!=1)returnstop_iperf3();") <
            compact_restart.index('config_status=services_protected_listener_start_status("iperf3");') <
            compact_restart.index("if(config_status!=0)returnconfig_status;") <
            compact_restart.index('returnservices_eval_script_action_status("iperf3","/usr/bin/iperf3.sh","restart");') and
            "stop_iperf3();" in compact_restart,
            "iperf3 must preflight enable/listener policy before delegating its locked restart"
        )
        shell_restart = body(iperf3_script, "func_restart()")
        restart_order = (
            "if func_stop; then",
            "restart_stop_status=$?",
            "if iperf3_process_state; then",
            'case "$restart_process_state" in',
            "1)",
            "0)",
            "*)",
            "func_start",
        )
        running_case = shell_restart.split("0)", 1)[1].split("*)", 1)[0]
        unknown_case = shell_restart.split("*)", 1)[1].split("esac", 1)[0]
        require(all(token in shell_restart for token in restart_order) and
                [shell_restart.index(token) for token in restart_order] ==
                sorted(shell_restart.index(token) for token in restart_order) and
                'return "$restart_stop_status"' in running_case and
                'return "$restart_stop_status"' in unknown_case,
                "iperf3 restart may start after a failed stop only when process inventory confirms ABSENT")
        shell_locked = body(iperf3_script, "iperf3_run_locked()")
        lock_order = (
            "pl_lifecycle_lock_acquire iperf3",
            'case "$1" in',
            "restart)",
            "func_restart || action_status=$?",
            "pl_lifecycle_lock_release",
            'return "$action_status"',
        )
        require(all(token in shell_locked for token in lock_order) and
                [shell_locked.index(token) for token in lock_order] ==
                sorted(shell_locked.index(token) for token in lock_order) and
                '[ "$action_status" -ne 0 ] || action_status=$release_status' in shell_locked,
                "iperf3 lifecycle lock must cover the full restart and preserve action/release errors")
        entrypoint = iperf3_script.rfind('case "$1" in')
        require(entrypoint >= 0 and
                'iperf3_run_locked "$1"' in iperf3_script[entrypoint:],
                "iperf3 public actions must use the serialized lifecycle dispatcher")
        continue
    if name == "vlmcsd":
        # VLMCSD's shell launcher owns the serialized stop/absence-recovery/start
        # transaction. The C wrapper validates the selector and listener policy
        # before delegating one locked restart rather than duplicating that flow.
        compact_restart = "".join(restart_body.split())
        read_call = 'service_enabled_mode_status("vlmcsd","vlmcsd_enable",&enabled);'
        require(
            "intenabled=0;intconfig_status;" in compact_restart and
            read_call in compact_restart and
            compact_restart.index(read_call) < compact_restart.index("if(config_status!=0)") <
            compact_restart.index("if(enabled!=1)returnstop_vlmcsd();") <
            compact_restart.index('config_status=services_protected_listener_start_status("vlmcsd");') <
            compact_restart.index("if(config_status!=0)returnconfig_status;") <
            compact_restart.index('returnservices_eval_script_action_status("vlmcsd","/usr/bin/vlmcsd.sh","restart");') and
            "stop_vlmcsd();" in compact_restart,
            "VLMCSD restart must validate enable state/listener policy then delegate one locked launcher transaction"
        )
        continue
    if name == "ss_tunnel":
        # These optional daemons may recover from a failed stop command only
        # after a fresh, complete process inventory confirms ABSENT.
        display_name, option_name, mode_variable = mode_wrappers[name]
        daemon_name = "ss-tunnel" if name == "ss_tunnel" else name
        stop_call = "stop_status = stop_" + name + "();"
        presence_call = (
            'process_state = optional_daemon_presence("' + daemon_name +
            '", &scan_error);'
        )
        restart_gate = "optional_daemon_restart_can_start(stop_status, process_state)"
        failure_errno = "optional_daemon_stop_failure_errno(stop_status, stop_errno, process_state, scan_error)"
        disabled_gate = "if (" + mode_variable + " != 1)"
        start_call = "return start_" + name + "_with_mode(" + mode_variable + ");"
        compact_restart = "".join(restart_body.split())
        read_call = (
            'service_enabled_mode_status("' + display_name + '", "' +
            option_name + '", &' + mode_variable + ');'
        )
        require("intconfig_status,stop_status,stop_errno=0,scan_error=0;" in compact_restart and
                "enumprocess_presenceprocess_state;" in compact_restart and
                read_call.replace(" ", "") in compact_restart and
                compact_restart.index(read_call.replace(" ", "")) <
                compact_restart.index("if(config_status!=0)") <
                compact_restart.index(stop_call.replace(" ", "")),
                "optional daemon mode must be checked before stopping " + name)
        stop_at = compact_restart.index(stop_call.replace(" ", ""))
        presence_at = compact_restart.index(presence_call.replace(" ", ""), stop_at)
        gate_at = compact_restart.index(restart_gate.replace(" ", ""), presence_at)
        disabled_at = compact_restart.index(disabled_gate.replace(" ", ""), gate_at)
        start_at = compact_restart.index(start_call.replace(" ", ""), disabled_at)
        require(stop_at < presence_at < gate_at < disabled_at < start_at and
                failure_errno.replace(" ", "") in compact_restart and
                "if(!optional_daemon_restart_can_start(stop_status,process_state))" in compact_restart and
                compact_restart.index("returnstop_status;", gate_at) < disabled_at and
                compact_restart.index("returnstop_status;", disabled_at) < start_at and
                "complete process inventory confirms absence; continuing restart" in restart_body,
                "optional daemon restart must fail closed on RUNNING/UNKNOWN and compensate only after confirmed absence: " + name)
        continue
    if name in mode_wrappers:
        # Other wrappers retain a validated mode snapshot before their
        # explicit C-level stop/start sequence.
        display_name, option_name, mode_variable = mode_wrappers[name]
        start_call = "return start_" + name + "_with_mode(" + mode_variable + ");"
        config_read = "config_status = service_enabled_mode_status("
        require("int config_status, stop_status;" in restart_body and
                config_read in restart_body and
                '"' + display_name + '", "' + option_name + '", &' + mode_variable in restart_body and
                "if (config_status != 0)" in restart_body and
                "return config_status;" in restart_body and
                "stop_status = stop_" + name + "();" in restart_body and
                restart_body.index("return config_status;") < restart_body.index("stop_status = stop_" + name + "();"),
                "mode must be checked before stopping " + name)
    else:
        require("int stop_status = stop_" + name + "();" in restart_body,
                "manual stop/start wrapper must declare checked stop status: " + name)
    require("if (stop_status != 0)" in restart_body and
            "return stop_status;" in restart_body and start_call in restart_body and
            restart_body.index("return stop_status;") < restart_body.index(start_call),
            "manual stop/start wrapper must not launch after failed stop: " + name)

# SmartDNS holds one shell-level lock across its entire restart transaction;
# the C wrapper must not split that transaction into separate stop/start calls.
smartdns_restart = body(services, "int restart_smartdns(void)")
smartdns_restart_compact = "".join(smartdns_restart.split())
require('service_enabled_mode_status("SmartDNS","sdns_enable",&smartdns_mode);' in smartdns_restart_compact and
        "if(config_status!=0)returnconfig_status;" in smartdns_restart_compact and
        'if(smartdns_mode==1){listener_status=services_protected_listener_start_status("SmartDNS");if(listener_status!=0)returnlistener_status;}' in smartdns_restart_compact and
        'returnservices_eval_script_action_status("SmartDNS","/usr/bin/smartdns.sh","restart");' in smartdns_restart_compact and
        "stop_smartdns()" not in smartdns_restart and
        "return start_smartdns();" not in smartdns_restart,
        "SmartDNS restart must preflight selector/listener and delegate one normalized locked transaction")
require(stop_all.count('RECORD_SERVICE_STOP(&stop_status, &stop_errno, "WireGuard"') == 1,
        "stop_services must only stop WireGuard once")
igmp_stop = body(net, "static int\nstop_igmpproxy_with_viptv_locked(")
igmp_stop_wrapper = body(net, "static int\nstop_igmpproxy_locked(char *wan_ifname)")
require("return 0;" in igmp_stop and "return kill_services(" in igmp_stop,
        "snapshot-aware IPTV stop must report intentional no-op or delegate verified stop")
require("net_nvram_copy_setting_status(" in igmp_stop_wrapper and
        "if (nvram_status != 0)" in igmp_stop_wrapper and
        "return nvram_status;" in igmp_stop_wrapper and
        "stop_igmpproxy_with_viptv_locked(wan_ifname, viptv_iflast)" in igmp_stop_wrapper,
        "public IPTV stop must reject failed VLAN reads before side effects")

igmp_start = body(net, "static int\nstart_igmpproxy_with_settings_locked(")
igmp_start_wrapper = body(net, "static int\nstart_igmpproxy_locked(char *wan_ifname)")
require("return stop_status;" in igmp_start and
        igmp_start.index("return stop_status;") < igmp_start.index("start_udpxy_locked(wan_ifname)") and
        "rc_first_service_start_status(start_status, start_udpxy_locked(wan_ifname))" in igmp_start and
        "rc_first_service_start_status(start_status, start_xupnpd_locked(wan_ifname))" in igmp_start and
        "rc_first_service_start_status(start_status," in igmp_start and
        'eval("/bin/igmpproxy", igmpproxy_conf)' in igmp_start,
        "snapshot-aware IPTV start must propagate stop and enabled proxy launch status")
igmp_start_wrapper_compact = "".join(igmp_start_wrapper.split())
require("net_iptv_proxy_nvram_settings_read(&settings)" in igmp_start_wrapper and
        "bridge_readiness_status = iptv_proxy_bridge_preflight_status();" in igmp_start_wrapper and
        "start_igmpproxy_with_settings_locked(wan_ifname,&settings,bridge_readiness_status)" in igmp_start_wrapper_compact,
        "public IPTV start must validate one settings snapshot and bridge readiness before proxy launch")

iptv_restart = body(net, "static int\nrestart_iptv_locked(int is_ap_mode)")
iptv_settings_read = "operation_status = net_iptv_proxy_nvram_settings_read(&proxy_settings);"
iptv_vlan_probe = "operation_status = inspect_vlan_iface("
iptv_fallback_read = "operation_status = get_wan_unit_value_copy_status("
iptv_fallback_status = "fallback_wan_status = wan_ifname_snapshot_status("
iptv_bridge_call = "bridge_config_status = config_bridge(is_ap_mode);"
iptv_start_call = "operation_status = start_igmpproxy_with_settings_locked("
require("struct iptv_proxy_nvram_settings proxy_settings;" in iptv_restart and
        "if (!is_ap_mode)" in iptv_restart and
        iptv_settings_read in iptv_restart and
        iptv_restart.index(iptv_settings_read) < iptv_restart.index(iptv_bridge_call) and
        iptv_vlan_probe in iptv_restart and
        iptv_fallback_read in iptv_restart and
        '"ifname"' in iptv_restart and
        iptv_fallback_status in iptv_restart and
        iptv_restart.index(iptv_fallback_read) < iptv_restart.index(iptv_bridge_call) and
        iptv_restart.index(iptv_fallback_status) < iptv_restart.index(iptv_bridge_call) and
        "if (fallback_wan_status != 0 && !vlan_exists)" in iptv_restart and
        "wan_ifname = vlan_exists ? proxy_settings.viptv_ifname :" in iptv_restart and
        iptv_bridge_call in iptv_restart and
        "start_status = rc_first_service_start_status(start_status, operation_status);" in iptv_restart and
        "/* Bridge setup may bring up a previously absent IPTV VLAN. */" in iptv_restart and
        iptv_restart.index("/* Bridge setup may bring up a previously absent IPTV VLAN. */") < iptv_restart.index(iptv_start_call) and
        "if (!vlan_exists && fallback_wan_status != 0)" in iptv_restart and
        "start_igmpproxy(wan_ifname)" not in iptv_restart and
        "start_status = rc_first_service_start_status(start_status, start_udpxy_locked(IFNAME_BR));" in iptv_restart and
        "start_status = rc_first_service_start_status(start_status, start_xupnpd_locked(IFNAME_BR));" in iptv_restart and
        "stop_status = iptv_proxy_restart_stop_after_preflight(" in iptv_restart and
        iptv_restart.index("if (stop_status != 0)") < iptv_restart.index("start_udpxy_locked(IFNAME_BR)") and
        "return rc_first_service_start_status(start_status, stop_status);" in iptv_restart and
        "return start_status;" in iptv_restart and
        "get_man_ifname(0)" not in iptv_restart and
        "get_wan_ifname()" not in iptv_restart,
        "IPTV restart must use one checked VLAN/WAN snapshot, preserve a valid VLAN when fallback is unavailable, and aggregate bridge/proxy/stop/start results")
iptv_restart_compact = "".join(iptv_restart.split())
require("start_igmpproxy_with_settings_locked(wan_ifname,&proxy_settings,bridge_config_status)" in iptv_restart_compact,
        "router-mode restart must carry bridge configuration status into the bridge-bound proxy start")
ap_bridge_gate = iptv_restart_compact.index(
    "iptv_proxy_bridge_start_status(bridge_config_status,lan_interface_readiness_status())"
)
ap_stop_gate = iptv_restart_compact.index("iptv_proxy_restart_stop_after_preflight(", ap_bridge_gate)
ap_listener_start = iptv_restart_compact.index("start_udpxy_locked(IFNAME_BR)", ap_stop_gate)
require(ap_bridge_gate < ap_stop_gate < ap_listener_start,
        "AP restart must confirm bridge readiness before stopping old listeners or starting replacements")
igmp_start_compact = "".join(igmp_start.split())
igmp_bridge_gate = igmp_start_compact.index(
    "iptv_proxy_bridge_start_status(bridge_config_status,lan_interface_readiness_status())"
)
igmp_stop_gate = igmp_start_compact.index("iptv_proxy_restart_stop_after_preflight(", igmp_bridge_gate)
igmp_listener_start = igmp_start_compact.index("start_udpxy_locked(wan_ifname)")
iptv_stop_adapter = body(net, "static int\niptv_proxy_stop_request_run(void *context)")
require("stop_igmpproxy_with_viptv_locked(" in iptv_stop_adapter and
        igmp_bridge_gate < igmp_stop_gate < igmp_listener_start,
        "WAN IGMP restart must preserve old listeners unless bridge/config preflight passes")
require("int restart_iptv(int is_ap_mode);" in rc_header and
        "int start_igmpproxy(char *wan_ifname);" in rc_header,
        "IPTV start/restart declarations must return checked status")
iptv_dispatch = body(rc, 'else if (!strcmp(entry->d_name, RCN_RESTART_IPTV))')
iptv_dispatch_compact = "".join(iptv_dispatch.split())
require("rc_notify_merge_action_result(action_result,restart_iptv(is_ap_mode))" in
        iptv_dispatch_compact,
        "PID 1 IPTV notification must return restart status to queue")
require("int stop_igmpproxy(char *wan_ifname);" in rc_header,
        "RC header must export checked IPTV stop status")

stop_all = body(services, "int\nstop_services_internal(int stopall, int stop_usb_printer)")
require('RECORD_SERVICE_STOP(&stop_status, &stop_errno, "p910nd", stop_p910nd());' in stop_all and
        'RECORD_SERVICE_STOP(&stop_status, &stop_errno, "IPTV proxies", stop_igmpproxy(NULL));' in stop_all,
        "stop_services must aggregate printer and IPTV proxy stop failures")
flash = body(rc, "flash_firmware(void)")
require("service_stop_status = stop_services_without_usb_printer(0);" in flash and
        "vlmcsd_dns_stop_refresh_status = restart_dhcpd();" in flash and
        "if (upnp_stop_status != 0 || service_stop_status != 0 ||" in flash and
        "vlmcsd_dns_stop_refresh_status != 0)" in flash,
        "firmware write must be blocked by printer, IPTV proxy, or KMS DNS convergence failure")
flash_gate = flash.index("if (safe_remove_all_stor_devices_with_snapshot(0, &storage_eject_complete, &snapshot) != 0)")
system_time_save = body(rc, "storage_save_time(time_t delta)")
system_time_save_compact = "".join(system_time_save.split())
require('#include "config_file_sync.h"' in rc and
        "config_file_unlink_staged(temp_path)" in system_time_save and
        "unlink(temp_path)" not in system_time_save and
        "intsaved_errno,cleanup_errno,close_status;" in system_time_save_compact and
        "close_status=fclose(fp);" in system_time_save_compact and
        "close_status=close(fd);" in system_time_save_compact and
        "if(close_status!=0)" in system_time_save_compact and
        "rc_storage_time_restore_operation_status(close_status,errno,EIO)" in system_time_save_compact and
        "rc_storage_time_restore_operation_status(-1,errno,EIO)" in system_time_save_compact and
        system_time_save_compact.count("rc_storage_time_restore_first_error(saved_errno,cleanup_errno)") == 3 and
        "cannot close failed system-time stream" in system_time_save and
        "cannot close failed system-time descriptor" in system_time_save and
        "cannot remove failed system-time temporary file" in system_time_save and
        system_time_save_compact.index("saved_errno=errno>0?errno:EIO;") <
        system_time_save_compact.index("config_file_unlink_staged(temp_path)") <
        system_time_save_compact.rindex("rc_storage_time_restore_first_error(saved_errno,cleanup_errno)") <
        system_time_save_compact.index("errno=saved_errno;"),
        "system-time failed publication must check both close paths, retry staged-file removal, report cleanup errors, and preserve the primary errno")
require(flash_gate < flash.index("storage_save_time(") < flash.index("write_storage_to_mtd(") <
        flash.index('eval("/tmp/mtd_write"'),
        "firmware persistence and flash must follow successful storage eject")
shutdown = body(rc, "shutdown_router(int level)")
require("misc_stop_status = stop_misc();" in shutdown and
        "service_stop_status = stop_services(use_halt);" in shutdown and
        "printer_stop_status = stop_usb_printer_spoolers();" in shutdown and
        "wan_stop_status = stop_wan();" in shutdown and
        "lan_wan_stop_status = stop_services_lan_wan();" in shutdown,
        "shutdown must collect all checked service-stop results")
require("service shutdown incomplete; continuing system power-down" in shutdown and
        "LAN/WAN service shutdown incomplete; continuing power-down without storage persistence" in shutdown,
        "safe reboot/halt must proceed even when daemon stop fails")
shutdown_compact = "".join(shutdown.split())
shutdown_verified_token = (
    "shutdown_service_stops_verified=storage_persistence_shutdown_services_verified("
)
require(shutdown_verified_token in shutdown_compact and
        "shutdown_service_stops_verified" in shutdown_compact,
        "shutdown MTD persistence must require verified stop-phase execution")
shutdown_verified = shutdown_compact.index(shutdown_verified_token)
shutdown_gate = shutdown_compact.index("storage_remove_status=safe_remove_all_stor_devices(use_halt)")
persist_gate = shutdown_compact.index("if(ap_mode_status==0&&shutdown_service_stops_verified&&")
require(shutdown_compact.index("rwfs_unmount_status=umount_rwfs_partition();") <
        shutdown_verified < persist_gate,
        "shutdown stop-phase verification must follow teardown and precede MTD persistence")
persist_end = shutdown_compact.index("){", persist_gate)
persist_condition = shutdown_compact[persist_gate:persist_end + 2]
for status_marker in (
    "ap_mode_status==0",
    "storage_remove_status==0",
    "misc_stop_status==0",
    "shutdown_service_stops_verified",
    "service_stop_status==0",
    "printer_stop_status==0",
    "wan_stop_status==0",
    "lan_wan_stop_status==0",
    "auth_stop_status==0",
    "logger_stop_status==0",
    "wifi_wl_stop_status==0",
    "wifi_rt_stop_status==0",
    "lan_stop_status==0",
    "optware_stop_status==0",
    "rwfs_unmount_status==0",
    "shutdown_script_status==0",
):
    require(status_marker in persist_condition,
            "shutdown persistence gate is missing " + status_marker)
require(shutdown_gate < persist_gate < shutdown_compact.index("storage_save_time(") <
        shutdown_compact.index("write_storage_to_mtd("),
        "shutdown must power down but gate storage persistence on all service-stop/eject results")
rwfs_mount = body(common_ex_source, "int mount_rwfs_partition(void)")
require('nvram_get_checked("mtd_rwfs_mount"' in rwfs_mount and
        "storage_rwfs_mount_nvram_status(" in rwfs_mount and
        'nvram_get_int("mtd_rwfs_mount")' not in rwfs_mount,
        "RWFS mount selector must propagate NVRAM backend errors instead of treating them as disabled")
require("api_result < 0" in rwfs_mount_policy and
        "saved_errno > 0 ? saved_errno : EIO" in rwfs_mount_policy and
        "strtol(value, &end, 10)" in rwfs_mount_policy,
        "RWFS mount selector policy must distinguish absent, invalid and backend-error values")
require("test_nvram_mount_selector" in rwfs_mount_policy_test,
        "RWFS mount NVRAM selector must have missing/error/value regression coverage")
rwfs_unmount = body(common_ex_source, "int umount_rwfs_partition(void)")
require("int umount_rwfs_partition(void);" in rc_header,
        "RWFS unmount must expose a checked status")
require("opt-umount.sh" in rwfs_unmount and "return EIO;" in rwfs_unmount,
        "Optware stop-hook failure must propagate")
require("umount(mp_rwfs)" in rwfs_unmount and "return operation_status;" in rwfs_unmount,
        "RWFS filesystem unmount failure must propagate")
require("rwfs_ubi_attachment_presence(mtd_rwfs, &ubi_before)" in rwfs_unmount and
        "rwfs_ubi_attachment_presence(mtd_rwfs, &ubi_after)" in rwfs_unmount,
        "UBI attachment must be verified before and after detach")
require("storage_optware_ubi_detach_complete(ubi_before, ubi_after)" in rwfs_unmount,
        "UBI detach must require confirmed absence")
ubi_presence = body(common_ex_source, "rwfs_ubi_attachment_presence(int mtd_rwfs, int *presence)")
require('"/sys/class/ubi/ubi%d"' in ubi_presence and '"%s/mtd_num"' in ubi_presence and
        'mtd_num_scan_result = fscanf(fp, "%d", &attached_mtd)' in ubi_presence,
        "UBI identity must be read from its kernel mtd_num attribute")
scan_call = ubi_presence.index('mtd_num_scan_result = fscanf(fp, "%d", &attached_mtd)')
scan_errno_clear = ubi_presence.rfind("errno = 0;", 0, scan_call)
scan_errno_capture = ubi_presence.index("mtd_num_scan_errno = errno;", scan_call)
scan_status = ubi_presence.index("storage_rwfs_mtd_num_read_status(", scan_errno_capture)
require(ubi_presence.index('fp = fopen(mtd_path, "r")') < scan_errno_clear <
        scan_call < scan_errno_capture < scan_status and
        "errno = mtd_num_scan_status;" in ubi_presence[scan_status:],
        "UBI mtd_num parsing must clear and capture errno before closing the file")
require("test_mtd_num_read_status_preserves_operation_errno" in rwfs_mount_policy_test and
        "assert(storage_rwfs_mtd_num_read_status(EOF, 0) == EIO);" in rwfs_mount_policy_test,
        "UBI mtd_num scan errno normalization must have stale-errno and missing-errno regressions")
require("optware_lifecycle_mount_matches()" in opt_lock and
        "NF != 6" in opt_lock and "found > 1" in opt_lock and
        'print "unknown"' in opt_lock and 'print "different"' in opt_lock and
        "case $_mount_match_result in" in opt_lock,
        "Optware ownership check must validate one complete unique mount-table record and preserve tri-state results under BusyBox awk")
require('if optware_lifecycle_mount_matches "$1" "$2" /proc/mounts; then' in opt_umount and
        "grep ' /opt ' /proc/mounts" not in opt_umount and "grep $1" not in opt_umount and
        "mount_match_status" in opt_umount,
        "Optware teardown must not use unquoted substring matching for the source device")
require('expect_mount_status /dev/sda1 /opt 1' in opt_teardown_test and
        'expect_mount_status /dev/sda10 /opt 0' in opt_teardown_test and
        'expect_mount_status /dev/sda10 /opt 2' in opt_teardown_test,
        "Optware regression must cover device-prefix collision, exact ownership and UNKNOWN inventory")
require("storage_optware_ubi_detach_complete" in optware_policy and
        "STORAGE_OPTWARE_STOP_UNKNOWN" in optware_policy_test,
        "UBI detach policy must have regression coverage")
require("rwfs_unmount_status = umount_rwfs_partition();" in shutdown and
        "rwfs_unmount_status == 0" in shutdown,
        "shutdown must gate MTD persistence on RWFS teardown")
rwfs_call = shutdown_compact.index("rwfs_unmount_status=umount_rwfs_partition();")
require(rwfs_call < persist_gate < shutdown_compact.index("storage_save_time(") <
        shutdown_compact.index("write_storage_to_mtd("),
        "RWFS teardown must finish before MTD persistence")
require(shutdown.count("umount_rwfs_partition(") == 1,
        "shutdown must not unmount RWFS after MTD persistence")

for path in ("trunk/user/libdisk/src/disk_initial.c",
             "trunk/user/libdisk/src/disk_initial.h",
             "trunk/user/libdisk/src/disk_inventory_policy.h",
             "trunk/user/libdisk/src/storage_swap_policy.h",
             "trunk/user/libdisk/src/tests/disk_inventory_policy.c",
             "trunk/user/rc/src/tests/storage_swap_policy.c",
             "scripts/check_storage_safe_remove.py",
             "trunk/user/rc/src/optional_daemon_policy.h",
             "trunk/user/rc/src/service_daemon_wait_policy.h",
             "trunk/user/shared/src/process_inventory.h",
             "trunk/user/scripts/tests/mtd_storage_fill_safe_paths.sh"):
    require('"' + path + '"' in push_filters, "storage push filter missing " + path)
    require('"' + path + '"' in pull_filters, "storage pull_request filter missing " + path)
for path in ("trunk/user/libdisk/src/disk_initial.c",
             "trunk/user/libdisk/src/disk_initial.h",
             "trunk/user/libdisk/src/disk_inventory_policy.h",
             "trunk/user/libdisk/src/storage_swap_policy.h",
             "trunk/user/rc/src/storage_ejected_inventory_policy.h",
             "trunk/user/rc/src/tests/storage_ejected_inventory_policy.c",
             "trunk/user/rc/src/storage_hotplug_name_policy.h",
             "trunk/user/rc/src/tests/storage_hotplug_name_policy.c",
             "trunk/user/rc/src/storage_service_stop_policy.h",
             "trunk/user/rc/src/storage_optware_start_policy.h",
             "trunk/user/rc/src/optional_daemon_policy.h",
             "trunk/user/rc/src/service_daemon_wait_policy.h"):
    require('"' + path + '"' in xy_workflow, "XY-C1 target build does not watch " + path)


# A failed flash must not advance the MD5 checkpoint and suppress identical retries.
mtd_save_marker = "\nfunc_save()\n"
mtd_save_start = mtd_storage.index(mtd_save_marker) + 1
mtd_save_end = mtd_storage.index("\nfunc_backup()", mtd_save_start)
mtd_save = mtd_storage[mtd_save_start:mtd_save_end]
require('md5sum "$tmp" > "$hash_tmp"' in mtd_save and
        'mv -fT "$hash_tmp" "$hsh"' in mtd_save,
        "MTD save must stage its content hash")
require(mtd_save.index("if mtd_write write") <
        mtd_save.index('mv -fT "$hash_tmp" "$hsh"'),
        "MTD hash checkpoint must be published only after flash success")
require("MTD write succeeded but storage hash checkpoint failed" in mtd_save and
        'rm -f "$tmp" "$tbz" "$hash_tmp"' in mtd_save,
        "MTD save must surface checkpoint failures and clean scratch files")
require("MTD_WRITE_FAIL=1" in mtd_storage_test and
        "expected three MTD attempts" in mtd_storage_test and
        "unchanged save unexpectedly flashed again" in mtd_storage_test,
        "MTD retry test must cover write failure, identical retry and unchanged skip")

# Boot-time MTD load must reject incomplete archives before publishing.
mtd_load_start = mtd_storage.index("func_load()")
mtd_load_end = mtd_storage.index("\nfunc_tarb()", mtd_load_start)
mtd_load = mtd_storage[mtd_load_start:mtd_load_end]
for token in ('load_storage=$(func_mk_private_stage_dir "${storage_parent}/.${storage_name}.load")',
              'local load_max_blocks=16384',
              'if ! (ulimit -f "$load_max_blocks" && bzcat "$mtd_part_dev" > "$tmp") 2>/dev/null; then',
              'if [ -L "$load_storage/start_script.sh" ] || [ ! -f "$load_storage/start_script.sh" ]; then',
              'if ! (ulimit -f "$load_max_blocks" && tar xf "$tmp" -C "$load_storage" 2>/dev/null); then',
              'if ! md5sum "$tmp" > "$hash_tmp"; then',
              'func_move_directory_exact "$dir_storage" "$backup_storage"',
              'func_move_directory_exact "$load_storage" "$dir_storage"',
              'func_move_directory_exact "$backup_storage" "$dir_storage"',
              'if ! mv -fT "$hash_tmp" "$hsh"; then',
              'if ! rm -f "$slk"; then'):
    require(token in mtd_load, "MTD load misses " + token)
lock_cleanup_check = 'if ! rm -f "$slk"; then'
blank_helper_start = mtd_storage.index("func_mark_blank_storage()")
blank_helper_end = mtd_storage.index("\nfunc_load()", blank_helper_start)
blank_helper = mtd_storage[blank_helper_start:blank_helper_end]
require(blank_helper.count(lock_cleanup_check) == 1 and
        blank_helper.index('rm -f "$tmp"') < blank_helper.index('rm -f "$hsh"') <
        blank_helper.index(lock_cleanup_check) < blank_helper.index("result=2"),
        "erased-MTD status must require scratch, hash and save-lock cleanup")
require(mtd_load.count("func_mark_blank_storage") == 2 and
        mtd_load.count(lock_cleanup_check) == 1,
        "MTD load must classify both empty streams through the shared blank helper and retain checked successful-load cleanup")
require(mtd_load.index('if ! (ulimit -f "$load_max_blocks"') < mtd_load.index('if ! (ulimit -f "$load_max_blocks" && tar xf') <
        mtd_load.index('if [ -L "$load_storage/start_script.sh" ]') <
        mtd_load.index('if ! md5sum') < mtd_load.index('func_move_directory_exact "$dir_storage" "$backup_storage"') <
        mtd_load.index('func_move_directory_exact "$load_storage" "$dir_storage"') <
        mtd_load.index('if ! mv -fT "$hash_tmp" "$hsh"') <
        mtd_load.rindex('if ! rm -f "$slk"; then'),
        "MTD load must validate and stage the full tree before publication")
require('tar xf "$tmp" -C "$dir_storage"' not in mtd_load and
        'rm -rf "$dir_storage"' not in mtd_load,
        "MTD load must never extract over or delete live config")

# If both restore publication and rollback fail, keep rstats stopped unless
# a valid active storage tree is still present.
restore_start = mtd_storage.index("func_restore()")
restore_end = mtd_storage.index("\nfunc_erase()", restore_start)
restore_body = mtd_storage[restore_start:restore_end]
require('if ! func_create_storage_save_lock; then' in restore_body and
        restore_body.index('if ! func_create_storage_save_lock; then') < restore_body.index('stat -c %s "$rtbz"') <
        restore_body.index("func_stop_apps"),
        "restore must establish the save barrier before validating or replacing its archive")
require('rtbz="/tmp/.httpd-private/storage-restore.tar.bz2"' in mtd_storage and
        'stat -c %s "$rtbz"' in restore_body and
        'restore_max_bytes=8388608' in restore_body and
        'restore_max_blocks=16384' in restore_body and
        'func_mk_private_stage_file "${rtbz}.expanded"' in restore_body and
        'ulimit -f "$restore_max_blocks" && bzcat "$rtbz" > "$restore_archive"' in restore_body and
        'stat -c %s "$restore_archive"' in restore_body and
        '[ "$restore_archive_size" -gt "$restore_max_bytes" ]' in restore_body and
        'ulimit -f "$restore_max_blocks" && tar xf "$restore_archive" -C "$tmp_storage"' in restore_body and
        '"$tbz"' not in restore_body,
        "MTD restore must consume its dedicated upload and cap expanded data before extraction")
decompress_pos = restore_body.index('func_mk_private_stage_file "${rtbz}.expanded"')
bzcat_pos = restore_body.index('ulimit -f "$restore_max_blocks" && bzcat "$rtbz" > "$restore_archive"')
size_pos = restore_body.index('restore_archive_size=$(stat -c %s "$restore_archive"')
size_gate_pos = restore_body.index('[ "$restore_archive_size" -gt "$restore_max_bytes" ]')
extract_pos = restore_body.index('ulimit -f "$restore_max_blocks" && tar xf "$restore_archive" -C "$tmp_storage"')
stop_pos = restore_body.index("func_stop_apps")
require(decompress_pos < bzcat_pos < size_pos < size_gate_pos < extract_pos < stop_pos,
        "MTD restore must bound and verify decompressed archive before stopping rstats")
require('dd if=/dev/zero of="$sandbox/oversized/expanded.bin" bs=1048576 count=9' in mtd_storage_restore_test and
        '[ "$compressed_size" -lt 65536 ]' in mtd_storage_restore_test and
        "RESTORE_FAIL_BZCAT=1 run_restore" in mtd_storage_restore_test and
        "assert_restore_scratch_clean" in mtd_storage_restore_test,
        "MTD restore regression must cover a compressed expansion bomb, decompressor error and private-stage cleanup")
require('#define STORAGE_RESTORE_FIFO_FILENAME\t"/tmp/.httpd-private/storage-restore.tar.bz2"' in httpd_header and
        'const char *upload_file = STORAGE_RESTORE_FIFO_FILENAME;' in httpd_upload and
        'sizeof(STORAGE_RESTORE_FIFO_FILENAME)' in httpd_upload and
        'const char *upload_file = STORAGE_RESTORE_FIFO_FILENAME;' in httpd_web_ex,
        "HTTPD restore upload and CGI must use the dedicated restore archive")
backup_handler_start = httpd_web_ex.index("do_storage_file(const char *url, FILE *stream)")
backup_handler_end = httpd_web_ex.index(chr(10) + "static void" + chr(10) + "do_syslog_file", backup_handler_start)
backup_handler = httpd_web_ex[backup_handler_start:backup_handler_end]
require('char *storage_file = STORAGE_FIFO_FILENAME;' in backup_handler and
        'STORAGE_RESTORE_FIFO_FILENAME' not in backup_handler,
        "HTTPD backup download must retain its independent backup archive path")
require("existing backup archive" in mtd_storage_restore_test and
        "grep -Fqx" in mtd_storage_restore_test and
        "storage.tar.bz2" in mtd_storage_restore_test,
        "restore regression must preserve an independent existing backup archive")
require("RESTORE_FAIL_TOUCH_PATH" in mtd_storage_restore_test and
        "restore lock creation failure unexpectedly succeeded" in mtd_storage_restore_test,
        "restore transaction regression must reject save-lock creation failure without mutation")
require('test -f "$sandbox/private/storage_locked"' in mtd_storage_restore_test and
        'if sh "$sandbox/mtd_storage.sh" save; then' in mtd_storage_restore_test and
        "MTD save ignored the restore save barrier" in mtd_storage_restore_test,
        "restore transaction regression must prove that its barrier blocks MTD save after staging failure")
start_apps_start = mtd_storage.index("func_start_apps()")
start_apps_end = mtd_storage.index("\nfunc_load()", start_apps_start)
start_apps = mtd_storage[start_apps_start:start_apps_end]
require('/sbin/rstats 9>&-' in start_apps and
        'RSTAT_DAEMON_TEST=1' in mtd_storage_restore_test and
        'flock -n 8' in mtd_storage_restore_test and
        'rstats daemon inherited the MTD operation lock' in mtd_storage_restore_test,
        "rstats must not retain the MTD operation lock after restore restarts the daemon")
restore_start_guard = 'if [ -d "$dir_storage" ] && [ ! -L "$dir_storage" ] && [ -f "$dir_storage/start_script.sh" ]; then'
require(restore_body.count(restore_start_guard) == 2 and
        restore_body.count('rstats remains stopped because no storage tree is available') == 2,
        "restore failure paths must only restart rstats when an active storage tree is available")
require('RESTORE_FAIL_MV_AT="2,3" run_restore' in mtd_storage_restore_test and
        "double restore rename failure unexpectedly succeeded" in mtd_storage_restore_test and
        'test ! -s "$RSTAT_LOG"' in mtd_storage_restore_test and
        'grep -Fqx \'old=preserve-me\' "$1/original.conf"' in mtd_storage_restore_test,
        "restore transaction regression must preserve rollback data and keep rstats stopped after double rename failure")

# func_erase() creates the one-shot marker to stop runtime repopulating flash.
# A zero-byte decompression failure is not enough to establish an erase: only a
# complete byte-for-byte 0xff partition comparison may release the save barrier.
bzcat_failure = mtd_load.split('if ! (ulimit -f "$load_max_blocks" && bzcat "$mtd_part_dev" > "$tmp") 2>/dev/null; then', 1)[1].split(chr(10) + "\t\tfi", 1)[0]
blank_storage_start = mtd_storage.index("func_mark_blank_storage()")
blank_storage_end = mtd_storage.index("\nfunc_load()", blank_storage_start)
blank_storage = mtd_storage[blank_storage_start:blank_storage_end]
require('if [ "$fsz" = "0" ]; then' in bzcat_failure and
        'if func_mtd_partition_is_erased; then' in bzcat_failure and
        'if func_mark_blank_storage; then' in bzcat_failure and
        bzcat_failure.index('if func_mtd_partition_is_erased; then') <
        bzcat_failure.index('if func_mark_blank_storage; then') <
        bzcat_failure.index('return 2') and
        'full partition is not confirmed erased' in bzcat_failure,
        "zero-byte failed decompression must prove erased flash and complete shared cleanup before status 2")
empty_size_branch = mtd_load.split('if [ "$fsz" -le 0 ]; then', 1)[1].split(chr(10) + "\tfi", 1)[0]
require('if func_mtd_partition_is_erased; then' in empty_size_branch and
        'if func_mark_blank_storage; then' in empty_size_branch and
        empty_size_branch.index('if func_mtd_partition_is_erased; then') <
        empty_size_branch.index('if func_mark_blank_storage; then') <
        empty_size_branch.index('return 2') and
        'Empty decompression output does not prove the MTD partition is erased' in empty_size_branch,
        "successful empty decompression must prove erased flash and complete shared cleanup before status 2")
require(blank_storage.index('rm -f "$tmp"') < blank_storage.index('rm -f "$hsh"') <
        blank_storage.index('rm -f "$slk"') < blank_storage.index('result=2'),
        "blank MTD helper must release the save barrier only after all cleanup succeeds")
# Destructive erase/reset must preserve a save barrier across uncertain outcomes.
erase_start = mtd_storage.index("func_erase()")
erase_end = mtd_storage.index("\nfunc_reset()", erase_start)
erase_body = mtd_storage[erase_start:erase_end]
for token in ('if ! func_create_storage_save_lock; then',
              'if ! mtd_write erase "$mtd_part_name"; then',
              'if ! rm -f "$hsh"; then',
              'if ! rm -rf "$dir_storage"; then',
              'if ! mkdir -p -m 755 "$dir_storage"; then'):
    require(token in erase_body, "MTD erase postcondition check misses " + token)
require(erase_body.index('if ! func_create_storage_save_lock; then') <
        erase_body.index('if ! func_stop_apps; then') <
        erase_body.index('if ! mtd_write erase "$mtd_part_name"; then') <
        erase_body.index('if ! rm -f "$hsh"; then') <
        erase_body.index('if ! rm -rf "$dir_storage"; then') <
        erase_body.index('if ! mkdir -p -m 755 "$dir_storage"; then'),
        "MTD erase must lock before flash and check hash/directory cleanup in order")
require("MTD erase failed; storage save lock retained" in erase_body,
        "uncertain or partial MTD erase must retain the save lock")

save_lock_helper = body(mtd_storage, "func_create_storage_save_lock()")
require('[ -L "$slk" ] || { [ -e "$slk" ] && [ ! -f "$slk" ]; }' in save_lock_helper and
        'touch "$slk"' in save_lock_helper and
        mtd_storage.count('if ! func_create_storage_save_lock; then') == 4 and
        'if ! touch "$slk"; then' not in mtd_storage,
        "all save-barrier creation paths must reject symlink and non-regular markers before touch")
require("erase-save-lock-dangling-symlink" in mtd_storage_erase_reset_test and
        "reset-save-lock-dangling-symlink" in mtd_storage_erase_reset_test and
        "missing-save-lock-target" in mtd_storage_erase_reset_test and
        "restore followed a dangling save-lock symlink" in mtd_storage_restore_test and
        "missing-save-lock-target" in mtd_storage_restore_test,
        "erase/reset/restore tests must prove dangling marker links are rejected without creating their targets")

reset_start = mtd_storage.index("func_reset()")
reset_end = mtd_storage.index("\nfunc_fill()", reset_start)
reset_body = mtd_storage[reset_start:reset_end]
for token in ('if ! func_create_storage_save_lock; then',
              'if ! rm -f "$hsh"; then',
              'if ! rm -rf "$dir_storage"; then',
              'if ! mkdir -p -m 755 "$dir_storage"; then'):
    require(token in reset_body, "storage reset postcondition check misses " + token)
require(reset_body.index('if ! func_create_storage_save_lock; then') <
        reset_body.index('if ! rm -f "$hsh"; then') <
        reset_body.index('if ! rm -rf "$dir_storage"; then') <
        reset_body.index('if ! mkdir -p -m 755 "$dir_storage"; then'),
        "storage reset must retain the save barrier while replacing its directory")
reset_case_start = mtd_storage.index("\nreset)\n") + 1
reset_case_end = mtd_storage.index("\n\t;;", reset_case_start)
reset_dispatch = mtd_storage[reset_case_start:reset_case_end]
require("if func_reset && func_fill; then" in reset_dispatch and
        reset_dispatch.index("if ! func_start_apps; then") <
        reset_dispatch.index('elif ! rm -f "$slk"; then') and
        "Defaults prepared but storage applications failed to start; save lock retained" in reset_dispatch,
        "reset dispatch must confirm application startup before releasing the save barrier")
require("Reset preparation failed; storage save lock retained" in reset_dispatch,
        "failed reset preparation must not continue into default fill or app startup")

fill_case_start = mtd_storage.index("\nfill)\n") + 1
fill_case_end = mtd_storage.index("\n\t;;", fill_case_start)
fill_case = mtd_storage[fill_case_start:fill_case_end]
require("if ! func_fill; then" in fill_case and "result=1" in fill_case,
        "direct MTD fill command must propagate path and extraction failures to its exit status")
for item in ("MTD_WRITE_STATUS", "EVENT_LOG", "erase-stop-failure", "FAIL_TOUCH_PATH", "FAIL_RM_PATH",
             "FAIL_MKDIR_PATH", "FILL_FAIL", "reset-start-failure", "START_FAIL", "reset-lock-release-failure",
             "erase-directory-recreation-failure", "STOP_APPS_FAIL",
             "reset-stop-failure", 'grep -Fqx stop "$STOP_LOG"'):
    require(item in mtd_storage_erase_reset_test,
            "erase/reset fixture lacks injection case: " + item)
require('sh trunk/user/scripts/tests/mtd_storage_erase_reset.sh' in workflow and
        'BUSYBOX_BIN="$busybox_bin" sh trunk/user/scripts/tests/mtd_storage_erase_reset.sh' in workflow,
        "erase/reset fixture must run under host shell and firmware BusyBox ash")
require('"trunk/user/scripts/tests/mtd_storage_erase_reset.sh"' in push_filters and
        '"trunk/user/scripts/tests/mtd_storage_erase_reset.sh"' in pull_filters,
        "storage erase/reset test must be covered by push and pull_request path filters")

require("BZCAT_STATUS=2" in mtd_storage_load_test and
        "BZCAT_EMPTY=1" in mtd_storage_load_test and
        "expect_load_status 2" in mtd_storage_load_test and
        "expect_load_status 1" in mtd_storage_load_test and
        "A nominally successful empty stream is still not a valid storage archive" in mtd_storage_load_test and
        "A proven blank partition is still an error if its save barrier cannot be removed" in mtd_storage_load_test and
        'FAIL_RM_PATH="$sandbox/private/.storage_locked"' in mtd_storage_load_test and
        "FAIL_RM_PATH" in mtd_storage_load_test and "REAL_RM" in mtd_storage_load_test and
        "corrupt non-empty MTD unexpectedly loaded" in mtd_storage_load_test and
        "TAR_FAIL=1" in mtd_storage_load_test and
        "MV_FAIL_AT=2" in mtd_storage_load_test and
        "partial-extract.conf" in mtd_storage_load_test and
        'if [ -n "${BUSYBOX_BIN:-}" ]; then' in mtd_storage_load_test and
        '"$BUSYBOX_BIN" ash "$sandbox/mtd_storage.sh" load' in mtd_storage_load_test and
        'BUSYBOX_BIN="$busybox_bin" sh trunk/user/scripts/tests/mtd_storage_load_transaction.sh' in workflow,
        "MTD load fixture must cover erased MTD status 2, failure status 1, corruption, extraction rollback and BusyBox ash")

tar_builder_start = mtd_storage.index("func_tarb()")
tar_builder_end = mtd_storage.index(chr(10) + "func_save()", tar_builder_start)
tar_builder = mtd_storage[tar_builder_start:tar_builder_end]
require('find . ! -name . -print0' in tar_builder and
        'xargs -0 touch -c -h -t 201001010000.00 < "$find_list"' in tar_builder and
        'tar -cf "$tmp" .' in tar_builder and
        'xargs -0 tar -cf' not in tar_builder and
        'find *' not in tar_builder and
        'sort_list' not in tar_builder and
        'func_mk_private_stage_file "${tmp}.find"' in tar_builder and
        '! -type d' not in tar_builder,
        "storage backup must include hidden files and empty directories in the complete tree")
require('storage/.hidden.conf' in mtd_storage_backup_test and
        'storage/empty-dir' in mtd_storage_backup_test and
        '$0 == "./.hidden.conf"' in mtd_storage_backup_test and
        '$0 == "./empty-dir/"' in mtd_storage_backup_test and
        'index($0, "./bulk/") == 1 && $0 != "./bulk/"' in mtd_storage_backup_test and
        '"$bulk_entries" -eq 1200' in mtd_storage_backup_test,
        "backup regression must verify hidden files, empty directories and every large-tree payload")
backup_start = mtd_storage.index("func_backup()")
backup_end = mtd_storage.index(chr(10) + "func_restore()", backup_start)
backup = mtd_storage[backup_start:backup_end]
for token in ('if ! bzip2 -9 "$tmp" 2>/dev/null; then',
              'stat -c %s "$tbz"',
              'if ! bzcat "$tbz" > "$tmp" 2>/dev/null ||',
              'tar tf "$tmp" >/dev/null 2>&1',
              'rm -f "$tmp" "$tbz"'):
    require(token in backup, "MTD backup validation misses " + token)
backup_dispatch = mtd_storage[mtd_storage.index("backup)"):mtd_storage.index("restore)")]
require("func_get_mtd" in backup_dispatch and
        backup_dispatch.index("func_get_mtd") < backup_dispatch.index("func_tarb") < backup_dispatch.index("func_backup"),
        "MTD backup must read the actual target partition size before compression")
require("BZIP2_MODE=fail" in mtd_storage_backup_test and
        "BZIP2_MODE=oversized" in mtd_storage_backup_test and
        "BZCAT_MODE=fail" in mtd_storage_backup_test and
        "BZCAT_MODE=invalid" in mtd_storage_backup_test and
        "MTD storage backup failure and integrity regression" in mtd_storage_backup_test,
        "MTD backup fixture must cover compression, size, stream, tar and successful archive")

writer = body(rc, "write_storage_to_mtd(void)")
writer_compact = "".join(writer.split())
writer_contract = (
    "errno=0;",
    'wait_status=doSystem("/sbin/mtd_storage.sh%s","save");',
    "command_errno=errno;",
    "status=rc_service_system_command_status(wait_status,command_errno);",
    "if(status!=0)errno=status;",
    "returnstatus;",
)
writer_positions = [writer_compact.find(token) for token in writer_contract]
require(all(position >= 0 for position in writer_positions) and
        writer_positions == sorted(writer_positions) and
        "int write_storage_to_mtd(void);" in rc_header and
        '#include "service_start_status.h"' in rc and
        "static inline int\nrc_service_system_command_status(" in normalizer,
        "RC MTD writer must capture, normalize and propagate the storage command wait status")
time_save = body(rc, "storage_save_time(time_t delta)")
for operation in ("mkstemp(temp_path)", 'fdopen(fd, "w")',
                  "fchmod(fd, 0644)", "fflush(fp)",
                  "config_file_sync_fd(fileno(fp))", "fclose(fp)",
                  'rename(temp_path, "/etc/storage/system_time")',
                  'config_file_sync_parent("/etc/storage/system_time")'):
    require(operation in time_save, "timestamp save misses checked operation: " + operation)
require(time_save.index("fflush(fp)") <
        time_save.index("config_file_sync_fd(fileno(fp))") <
        time_save.index("if (fclose(fp) != 0)") <
        time_save.index('rename(temp_path, "/etc/storage/system_time")') <
        time_save.index('config_file_sync_parent("/etc/storage/system_time")'),
        "timestamp temp file must be flushed, synced, closed, renamed and parent-synced in order")
require("config_file_unlink_staged(temp_path)" in time_save and
        "cannot remove failed system-time temporary file" in time_save and
        "errno = saved_errno;" in time_save and
        time_save.index("config_file_unlink_staged(temp_path)") <
        time_save.rindex("errno = saved_errno;"),
        "timestamp save must retry/report staged-file cleanup and preserve its primary errno")

require("storage_persistence_mtd_may_run" in persistence_policy and
        "storage_persistence_complete" in persistence_policy and
        "storage_persistence_complete(-1, 0)" in persistence_test and
        "storage_persistence_complete(0, -1)" in persistence_test,
        "firmware persistence gate policy needs failure cases")
flash = body(rc, "flash_firmware(void)")
flash_time = flash.index("storage_time_status = storage_save_time(60)")
flash_mtd = flash.index("storage_mtd_status = storage_persistence_mtd_may_run(storage_time_status)")
flash_gate = flash.index("if (!storage_persistence_complete(storage_time_status, storage_mtd_status))")
flash_image = flash.index('eval("/tmp/mtd_write", "-r", "write", FW_IMG_NAME, FW_MTD_NAME)')
restore_misc = body(rc, "firmware_update_restore_misc_services(int restore_detect_wan)")
persistence_failure = body(flash, "if (!storage_persistence_complete(storage_time_status, storage_mtd_status))")
detect_wan_start = body(wan, "start_detect_wan_if_absent(void)")
require(flash_time < flash_mtd < flash_gate < flash_image and
        "firmware_update_restore_misc_services(restore_detect_wan);" in persistence_failure and
        "watchdog_status = start_watchdog();" in restore_misc and
        "button_status = start_gpio_btn();" in restore_misc and
        "if (restore_detect_wan)" in restore_misc and
        "start_detect_wan_if_absent();" in restore_misc and
        'process_inventory_scan("detect_wan", &snapshot)' in flash and
        "if (presence == PROCESS_PRESENCE_UNKNOWN)" in flash and
        "restore_detect_wan = (presence == PROCESS_PRESENCE_RUNNING);" in flash and
        "process_presence_start_action_for_state(presence)" in detect_wan_start and
        "start_detect_wan_with_readiness();" in detect_wan_start and
        "errno = saved_errno;" in restore_misc,
        "firmware abort must preserve storage gating and restore only a pre-existing, readiness-confirmed WAN gateway monitor")
startup = body(rc, "init_router(void)")
require("storage_save_status = write_storage_to_mtd();" in startup and
        "if (storage_save_status != 0)" in startup and
        startup.index("if (storage_save_status != 0)") < startup.index("restart_crond()"),
        "startup must report snapshot failure and still restart crond")
shutdown_writer = body(rc, "shutdown_router(int level)")
shutdown_time = shutdown_writer.index("storage_time_status = storage_save_time(10)")
shutdown_mtd = shutdown_writer.index("storage_mtd_status = storage_persistence_mtd_may_run(storage_time_status)")
shutdown_gate = shutdown_writer.index("if (!storage_persistence_complete(storage_time_status, storage_mtd_status))")
require(shutdown_time < shutdown_mtd < shutdown_gate and
        "continuing power-down" in shutdown_writer[shutdown_gate:],
        "shutdown must report persistence errors without aborting power-down")
require("int storage_save_time(time_t delta);" in rc_header,
        "RC header must expose timestamp status")

for path in ("trunk/user/scripts/files/sbin/mtd_storage.sh",
             "trunk/user/scripts/tests/mtd_storage_save_retry.sh",
             "trunk/user/scripts/tests/mtd_storage_restore_transaction.sh",
             "trunk/user/scripts/tests/mtd_storage_backup_failure.sh",
             "trunk/user/scripts/tests/mtd_storage_load_transaction.sh",
             "trunk/user/rc/src/storage_persistence_policy.h",
             "trunk/user/rc/src/tests/storage_persistence_policy.c"):
    require('"' + path + '"' in push_filters and '"' + path + '"' in pull_filters,
            "storage-hotplug must trigger for persistence file " + path)
for path in ("trunk/user/scripts/files/sbin/mtd_storage.sh",
             "trunk/user/rc/src/storage_persistence_policy.h"):
    require('"' + path + '"' in xy_workflow,
            "XY-C1 must trigger for product persistence dependency " + path)

# All MTD storage commands share an OS-backed lock. A marker file alone
# cannot stop an already-running save that passed its marker check earlier.
lock_start = mtd_storage.index('lock_dir="/tmp/.httpd-private"')
lock_end = mtd_storage.index("func_get_mtd()", lock_start)
lock_setup = mtd_storage[lock_start:lock_end]
require('if ! exec 9>>"$lock_file"; then' in lock_setup and
        "flock -n 9" in lock_setup and
        lock_setup.index("chmod 700") < lock_setup.index('exec 9>>"$lock_file"') <
        lock_setup.index("flock -n 9"),
        "MTD commands must acquire a nonblocking lock under the protected private directory")
for index, fixture in enumerate(mtd_storage_lock_tests):
    require(r'lock_dir=\"$sandbox/private\"' in fixture or
            r'lock_dir=\"$base/private\"' in fixture,
            "MTD fixture must isolate the operation lock: index {}".format(index))
save_fixture = mtd_storage_lock_tests[0]
require("flock -n 8" in save_fixture and
        "concurrent MTD save bypassed the operation lock" in save_fixture and
        'run_mtd save' in save_fixture and
        'ln -s "$BUSYBOX_BIN" "$sandbox/bin/flock"' in save_fixture and
        '"$BUSYBOX_BIN" ash "$sandbox/mtd_storage.sh" "$1"' in save_fixture and
        'BUSYBOX_BIN="$busybox_bin" sh trunk/user/scripts/tests/mtd_storage_save_retry.sh' in workflow,
        "MTD save regression must exercise real BusyBox ash/flock and exclude competing transactions")

identity_start = mtd_storage.index("func_rstats_identity()")
identity_end = mtd_storage.index("\nfunc_rstats_presence()", identity_start)
identity_helper = mtd_storage[identity_start:identity_end]
presence_start = mtd_storage.index("func_rstats_presence()")
presence_end = mtd_storage.index("\nfunc_stop_apps()", presence_start)
presence_helper = mtd_storage[presence_start:presence_end]
stop_start = mtd_storage.index("func_stop_apps()")
stop_end = mtd_storage.index("\nfunc_start_apps()", stop_start)
stop_helper = mtd_storage[stop_start:stop_end]
require('local proc_root="/proc"' in identity_helper and
        'stat_fields=${stat_line##*) }' in identity_helper and
        "set -- $stat_fields" in identity_helper and
        '[ "$#" -ge 20 ] || return 2' in identity_helper and
        'stat_start_time=${20}' in identity_helper and
        "R|S|D|T|t|Z|X|I|P" in identity_helper and
        '[ "$stat_comm" = "rstats" ] || return 1' in identity_helper and
        "readlink -f /sbin/rstats" in identity_helper and
        'readlink "$proc_entry/exe"' in identity_helper and
        '[ "$stat_start_time" != "$expected_start" ]' in identity_helper,
        "rstats identity must validate stat, executable path and PID start_time")
require('local proc_root="/proc"' in presence_helper and
        '"$proc_root"/[0-9]*' in presence_helper and
        'func_rstats_identity "$proc_pid" ""' in presence_helper and
        "RSTAT_PROCESS_MATCHES" in presence_helper and
        "return 2" in presence_helper and
        'if [ "$stat_comm" = "rstats" ]' not in presence_helper,
        "rstats inventory must use executable-bound identity and fail closed on incomplete procfs")
require("func_rstats_presence" in stop_helper and
        "while IFS=' ' read -r proc_pid proc_start_time" in stop_helper and
        'func_rstats_identity "$proc_pid" "$proc_start_time"' in stop_helper and
        'busybox kill -TERM "$proc_pid"' in stop_helper and
        stop_helper.index('func_rstats_identity "$proc_pid" "$proc_start_time"') <
        stop_helper.index('busybox kill -TERM "$proc_pid"') and
        "for attempts in 1 2 3 4 5" in stop_helper and
        "rstats did not stop within the bounded wait" in stop_helper and
        "killall -q rstats" not in stop_helper,
        "storage app stop must revalidate and signal only the exact rstats PID")
require('ln -sf "$RSTAT_OTHER_EXE" "$RSTAT_PROC_ROOT/322/exe"' in mtd_storage_restore_test and
        "grep -Fqx -- '-TERM 321' " in mtd_storage_restore_test and
        '"$RSTAT_KILL_LOG"' in mtd_storage_restore_test and
        "! grep -Fqx -- '-TERM 322' " in mtd_storage_restore_test and
        'test -f "$RSTAT_PROC_ROOT/322/stat"' in mtd_storage_restore_test and
        'cat > "$sandbox/bin/busybox"' in mtd_storage_restore_test,
        "MTD restore regression must prove same-comm executable impostors are not signalled")
restore_start = mtd_storage.index("func_restore()")
restore_end = mtd_storage.index("\nfunc_erase()", restore_start)
restore = mtd_storage[restore_start:restore_end]
require('func_mk_private_stage_dir "${dir_storage}.restore"' in restore and 'cp -a "$tmp_storage"/. "$stage_storage"/' in restore and
        'chmod 755 "$stage_storage"' in restore,
        "storage restore must prepare a complete same-filesystem staging tree")
require(restore.index("cp -a") < restore.index("func_stop_apps") <
        restore.index('func_move_directory_exact "$dir_storage" "$rollback_storage"') <
        restore.index('func_move_directory_exact "$stage_storage" "$dir_storage"'),
        "storage restore must stage before stopping apps and replacing live settings")
restore_stop = restore[restore.index("if ! func_stop_apps; then"):restore.index("\n\thad_storage=0")]
require('rm -rf "$stage_storage" "$tmp_storage"' in restore_stop and
        "return 1" in restore_stop,
        "storage restore must retain the live directory and abort when rstats stop is not confirmed")
reset_start = mtd_storage.index("\nreset)\n", mtd_storage.index('case "$1" in'))
reset_end = mtd_storage.index("\n\t;;", reset_start)
reset_case = mtd_storage[reset_start:reset_end]
require(reset_case.index('func_create_storage_save_lock') < reset_case.index("func_stop_apps") <
        reset_case.index("func_reset") < reset_case.index("func_fill") and
        "elif ! func_stop_apps; then" in reset_case,
        "storage reset must establish its save barrier and confirm rstats stop before deleting settings")
require('func_move_directory_exact "$rollback_storage" "$dir_storage"' in restore and
        "restore install and rollback both failed" in restore and
        "Cannot prepare complete storage restore tree" in restore,
        "storage restore must preserve and recover the previous directory on install failures")
require("RESTORE_FAIL_CP=1" in mtd_storage_restore_test and
        "RESTORE_FAIL_MV_AT=2" in mtd_storage_restore_test and
        "rollback" in mtd_storage_restore_test,
        "storage restore regression must inject copy and install-rename failures")
require("malformed stat record" in mtd_storage_restore_test and
        '"$RSTAT_PROC_ROOT/999"' in mtd_storage_restore_test and
        "incomplete procfs inventory unexpectedly authorized storage restore" in mtd_storage_restore_test and
        "RSTAT_STOP_FAIL=1 run_restore" in mtd_storage_restore_test,
        "storage restore regression must cover UNKNOWN procfs state and failed daemon stop")


# Transmission consumes the C-published removable-media symlink. It must accept
# only the fixed /media/<single-volume>/transmission target and pin its inode.
transmission_script = read("trunk/user/transmission/transmission.sh")
transmission_storage_test = read("trunk/user/transmission/tests/storage_path_symlink.sh")
require('transmission_storage_target=$(readlink "$transmission_storage_root")' in transmission_script and
        '"$transmission_media_root"/*/transmission' in transmission_script and
        'exec 8< .' in transmission_script and
        'DIR_LINK="/proc/self/fd/8/."' in transmission_script and
        "stat -L -c '%d:%i' /proc/self/fd/8" in transmission_script,
        "Transmission must accept only the managed removable-media link and pin its target directory")
require('transmission_require_storage_root "$MEDIA_ROOT"' in transmission_storage_test and
        '"$DIR_LINK" = "/proc/self/fd/8/."' in transmission_storage_test and
        'pinned-marker' in transmission_storage_test and
        'arbitrary storage symlink was accepted' in transmission_storage_test,
        "Transmission storage regression must cover managed-link acceptance, fd pinning and arbitrary-link rejection")


# Recursive removable-storage permissions must use inherited pinned directory FDs.
tree_permissions = read("trunk/user/rc/src/storage_tree_permissions.h")
tree_permissions_test = read("trunk/user/rc/src/tests/storage_tree_permissions.c")
tree_permissions_compact = "".join(tree_permissions.split())
require("fstatat(directory_fd, entry->d_name, &before" in tree_permissions and
        "AT_SYMLINK_NOFOLLOW" in tree_permissions and
        "openat(directory_fd, entry->d_name, flags)" in tree_permissions and
        "O_NOFOLLOW" in tree_permissions and
        "fstat(child_fd, &opened)" in tree_permissions and
        "opened.st_ino!=before.st_ino" in tree_permissions_compact and
        "opened.st_dev!=before.st_dev" in tree_permissions_compact and
        "S_ISLNK(before.st_mode)" in tree_permissions and
        "before.st_nlink > 1" in tree_permissions and
        "opened.st_nlink > 1" in tree_permissions and
        "STORAGE_TREE_PERMISSIONS_MAX_DEPTH" in tree_permissions and
        "fdopendir(scan_fd)" in tree_permissions,
        "recursive storage permissions must pin and verify each child without following symlinks")
require('renameat(parent_fd, "race"' in tree_permissions_test and
        'symlinkat(race_target' in tree_permissions_test and
        "hardlink_file" in tree_permissions_test and
        "symlink_file" in tree_permissions_test and
        "storage tree permissions descriptor regression: PASS" in tree_permissions_test,
        "recursive permission regression must cover symlink, hardlink and directory replacement races")

permission_rc = read("trunk/user/rc/src/rc.c")
permission_make = read("trunk/user/rc/Makefile")
permission_tx = read("trunk/user/transmission/transmission.sh")
permission_aria = read("trunk/user/aria2/aria.sh")
require('!strcmp(base, "storage_tree_permissions")' in permission_rc and
        "storage_tree_permissions_main(argc, argv)" in permission_rc and
        '$(LN) rc $(ROMFSDIR)/sbin/storage_tree_permissions' in permission_make,
        "storage permission command must be dispatched and installed in storage-enabled firmware")
for command in (
    "/sbin/storage_tree_permissions 5 nobody -",
    "/sbin/storage_tree_permissions 7 nobody -",
    "/sbin/storage_tree_permissions 6 - 777",
):
    require(command in permission_tx, "Transmission must use pinned fd permission command: " + command)
for command in (
    "/sbin/storage_tree_permissions 7 nobody -",
    "/sbin/storage_tree_permissions 9 - 777",
):
    require(command in permission_aria, "Aria must use pinned fd permission command: " + command)
require("chown -R" not in permission_tx and "chmod -R" not in permission_tx and
        "chown -R" not in permission_aria and "chmod -R" not in permission_aria,
        "removable-storage launchers must not use pathname-recursive permissions")

storage_workflow = read(".github/workflows/storage-hotplug-stability.yml")
for tracked in (
    "trunk/user/rc/src/minidlna_config_file.h",
    "trunk/user/rc/src/tests/minidlna_config_file.c",
):
    require(push_filters.count(tracked) == 1 and pull_filters.count(tracked) == 1,
            "MiniDLNA changes must trigger storage checks: " + tracked)
require("Compile and run MiniDLNA unprivileged-config regression" in storage_workflow,
        "storage workflow must compile and run the MiniDLNA privilege-boundary regression")
for tracked in (
    "trunk/user/rc/Makefile",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/src/storage_tree_permissions.h",
    "trunk/user/rc/src/tests/storage_tree_permissions.c",
):
    require('"' + tracked + '"' in storage_workflow,
            "storage workflow path filter is missing " + tracked)
require("Compile and run descriptor-safe recursive storage permissions regression" in storage_workflow,
        "storage workflow must compile and execute descriptor-safe recursive permissions regression")

# create_mp_link keeps its compatibility boolean API but every failure has a
# deterministic errno; the status adapter is visible before all media callers.
mount_link = body(storage, "static int\ncreate_mp_link_impl(")
require("errno = EINVAL;" in mount_link and "errno = 0;" in mount_link,
        "mount-link must reject invalid arguments and isolate stale errno")
require('fopen(PROC_MOUNTS_FILE, "r")' in mount_link and
        "storage_nfs_export_errno_or_eio(errno)" in mount_link,
        "mount inventory open failure must return its errno or EIO")
require("storage_nfs_export_parse_mount_line(" in mount_link and
        "storage_nfs_export_first_error(first_error, EINVAL)" in mount_link,
        "malformed mount rows must retain a deterministic parse error")
require("path_len >= (int)sizeof(target_path)" in mount_link and
        "ENAMETOOLONG" in mount_link,
        "overlong media database paths must produce ENAMETOOLONG")
require('open("/media",O_RDONLY|O_DIRECTORY|O_NOFOLLOW)' in "".join(mount_link.split()) and
        "openat(media_directory_fd, mount_name," in mount_link and
        "O_RDONLY | O_DIRECTORY | O_NOFOLLOW" in mount_link and
        "storage_media_link_open_target_directory_at(" in mount_link and
        "storage_media_link_target_directory_matches_at(" in mount_link and
        "target_stat.st_dev != mount_stat.st_dev" in mount_link and
        "force_first_valid," in mount_link and "&target_directory_fd" in mount_link,
        "media target selection must pin the mount and child directory with no-follow descriptors")
require("storage_media_link_open_target_directory_at(" in media_link_policy and
        "mkdirat(mount_directory_fd, target_name, 0777)" in media_link_policy and
        "create_if_missing != 0 && create_if_missing != 1" in media_link_policy and
        "storage_media_link_target_directory_matches_at(" in media_link_policy and
        "AT_SYMLINK_NOFOLLOW" in media_link_policy,
        "media target descriptor policy must preserve create semantics and detect name replacement")
require("test_media_target_directory_fd_survives_leaf_replacement" in media_link_policy_test and
        'mount_fd, "aria", 0, &target_fd' in media_link_policy_test and
        'mkdirat(target_fd, "marker", 0700)' in media_link_policy_test and
        "storage_media_link_target_directory_matches_at(" in media_link_policy_test,
        "media target regression must cover non-forced absence and prove replacement symlink cannot redirect a pinned fd")
require("ENOTDIR" in media_link_policy and "EEXIST" in media_link_policy and
        "if (is_symlink)" in media_link_policy,
        "media target policy must reject symlinks/non-directories and preserve collisions")
mount_link_compact = "".join(mount_link.split())
require("symlinkat(target_path,link_directory_fd,link_name)" in mount_link_compact and
        "symlink(target_path,link_path)" in mount_link_compact and
        "errno=0;" in mount_link_compact and
        "storage_nfs_export_errno_or_eio(errno)" in mount_link_compact,
        "both descriptor-relative and legacy mount-link creation paths must preserve normalized errno")
require("ferror(procpt)" in mount_link and "fclose(procpt)" in mount_link and
        "storage_nfs_export_inventory_complete(read_error, close_error," in mount_link,
        "mount inventory read/parse/close failures must invalidate the link")
mount_link_rollback_compact = "".join(mount_link.split())
require("config_file_unlink_staged_at(link_directory_fd,link_name)" in
        mount_link_rollback_compact and
        "config_file_unlink_staged(link_path)" in mount_link_rollback_compact and
        "unlinkat(link_directory_fd,link_name,0)" not in mount_link_rollback_compact and
        "unlink(link_path)" not in mount_link_rollback_compact and
        "errno = storage_nfs_export_errno_or_eio(first_error);" in mount_link,
        "incomplete inventory must use EINTR-safe rollback helpers and preserve its first error")
require("return 1;" in mount_link and "return 0;" in mount_link,
         "mount-link inventory implementation must retain its boolean result")

legacy_mount_wrapper = body(storage, "int\ncreate_mp_link(")
require("return create_mp_link_impl(search_dir, link_path, -1, NULL," in legacy_mount_wrapper,
        "legacy create_mp_link wrapper must preserve its boolean compatibility API")

mount_status_adapter = body(storage, "create_mp_link_status(")
require("errno = 0;" in mount_status_adapter and
        "create_mp_link(search_dir, link_path, force_first_valid)" in mount_status_adapter and
        "errno = status;" in mount_status_adapter,
        "status adapter must isolate errno and return the normalized error")
adapter_declaration = storage.index("static int create_mp_link_status(")
media_helper_signatures = (
    "run_dms_with_enable_state(int force_rescan, int service_enabled)",
    "run_itunes_with_enable_state(int service_enabled)",
    "run_torrent_with_enable_state(int *started, int service_enabled)",
    "run_aria_with_enable_state(int *started, int service_enabled)",
)
for signature in media_helper_signatures:
    require(adapter_declaration < storage.index(signature),
            "mount-link status adapter must be declared before " + signature)
    caller = body(storage, signature)
    require(("storage_media_link_publish_with_target_fd(" in caller
             if signature.startswith("run_dms_") else
             "storage_media_link_publish(" in caller) and
            "link_status" in caller and "return link_status;" in caller and
            "create_mp_link(" not in caller,
            "media helper must use a status-returning mount-link publisher: " + signature)
for signature in (
    "run_dms_with_enable_state(int force_rescan, int service_enabled)",
    "run_itunes_with_enable_state(int service_enabled)",
):
    caller = body(storage, signature)
    caller_compact = "".join(caller.split())
    if signature.startswith("run_dms_"):
        first_publish = "storage_media_link_publish_with_target_fd(dest_dir,link_path,0,&database_directory_fd)"
        fallback_publish = "storage_media_link_publish_with_target_fd(dest_dir,link_path,1,&database_directory_fd)"
    else:
        first_publish = "storage_media_link_publish(dest_dir,link_path,0)"
        fallback_publish = "storage_media_link_publish(dest_dir,link_path,1)"
    require(caller_compact.index(first_publish) < caller_compact.index(fallback_publish),
            "media database fallback selection changed: " + signature)
for signature in (
    "run_torrent_with_enable_state(int *started, int service_enabled)",
    "run_aria_with_enable_state(int *started, int service_enabled)",
):
    caller = body(storage, signature)
    require("storage_media_link_publish(dest_dir, link_path, 0)" in caller and
            "storage_media_link_publish(dest_dir, link_path, 1)" not in caller and
            "create_mp_link_status(dest_dir, link_path, 0)" not in caller and
            "unlink(link_path)" not in caller,
            "download daemon must publish a staged mount link without deleting the live path")

media_publish = body(storage, "storage_media_link_publish_internal(")
media_publish_compact = "".join(media_publish.split())
require("storage_media_link_pair_status(dest_dir,link_path)" in media_publish_compact and
        "force_first_valid!=0&&force_first_valid!=1" in media_publish_compact and
        "config_file_open_parent_dir(link_path,target_name,sizeof(target_name))" in media_publish_compact and
        "fstat(directory_fd,&parent_info)" in media_publish_compact and
        "storage_media_link_parent_status(" in media_publish and
        "storage_media_link_destination_at_status(directory_fd,target_name)" in media_publish_compact and
        "create_mp_link_at_with_target_fd(dest_dir,directory_fd,staged_name,force_first_valid," in media_publish_compact and
        "storage_media_link_publish_staged_at(directory_fd,staged_name,target_name,&staged_info)" in media_publish_compact and
        "config_file_sync_fd(directory_fd)" in media_publish_compact and
        media_publish_compact.index("storage_media_link_publish_staged_at(") <
        media_publish_compact.index("config_file_sync_fd(directory_fd)") and
        "storage_media_link_remove_staged_at(directory_fd,staged_name,&staged_info)" in media_publish_compact and
        "rename(staged_path,link_path)" not in media_publish_compact,
        "shared media-link publisher must pin its parent, constrain names, atomically publish and sync") 
require("storage_media_link_leaf_name_status(" in media_link_policy and
        "storage_media_link_destination_at_status(" in media_link_policy and
        "storage_media_link_publish_staged_at(" in media_link_policy and
        "storage_media_link_remove_staged_at(" in media_link_policy and
        "renameat(directory_fd,staged_name,directory_fd,link_name)" in "".join(media_link_policy.split()),
        "descriptor-relative media-link policy must validate and atomically publish the staged symlink")

require("storage_nfs_export_first_error" in mount_link_policy and
        "storage_nfs_export_errno_or_eio" in mount_link_policy_test and
        "storage_nfs_export_first_error(ENOENT, EACCES)" in mount_link_policy_test and
        "storage_nfs_export_errno_or_eio(0) == EIO" in mount_link_policy_test,
        "mount-link errno policy requires GNU89 regression cases")

nfs_exports_writer = body(storage, "static int\nwrite_nfsd_exports(void)")
require("storage_nfs_export_mount_access_mode(fsmode, &nfsmm)" in nfs_exports_writer and
        "strncmp(fsmode, \"ro\", 2)" not in nfs_exports_writer,
        "NFS exports must accept only an exact leading ro/rw mount access flag")
nfs_exports_writer_compact = "".join(nfs_exports_writer.split())
nfs_mount_access_call = "storage_nfs_export_mount_access_mode(fsmode,&nfsmm)"
nfs_mountpoint_format_call = (
    "storage_nfs_export_format_mountpoint(mpname,exports_mountpoint,"
    "sizeof(exports_mountpoint))"
)
nfs_mountpoint_write = 'fprintf(fp,"%s\\t",exports_mountpoint)'
nfs_raw_mountpoint_write = 'fprintf(fp,"%s\\t",mpname)'
require(nfs_mount_access_call in nfs_exports_writer_compact and
        "parse_error=1;" in nfs_exports_writer_compact,
        "NFS exports must reject unknown mount access flags before publication")
require(nfs_mountpoint_format_call in nfs_exports_writer_compact and
        nfs_mountpoint_write in nfs_exports_writer_compact and
        nfs_raw_mountpoint_write not in nfs_exports_writer_compact and
        "mountpoint_error=errno?errno:EINVAL;" in nfs_exports_writer_compact and
        nfs_exports_writer_compact.index(nfs_mount_access_call) <
        nfs_exports_writer_compact.index(nfs_mountpoint_format_call) <
        nfs_exports_writer_compact.index(nfs_mountpoint_write),
        "NFS exports must publish only validated, exports-syntax-escaped media mountpoints")
require("test_nfs_mount_access_mode_requires_exact_read_only_or_read_write_flag" in mount_link_policy_test and
        '"rotten", "rwx", "rwfoo", "rw,"' in mount_link_policy_test,
        "NFS mount access mode must have GNU89 exact-token regression cases")
require("Compile and run storage mount-link errno policy regression" in workflow,
        "storage workflow must compile and run errno policy regression")
for path in ("trunk/user/rc/src/storage_nfs_export_policy.h",
             "trunk/user/rc/src/tests/storage_nfs_export_policy.c"):
    require(workflow.count('"' + path + '"') >= 2,
            "storage push/PR filters must include " + path)


# SD/MMC hotplug handlers must not acknowledge work that PID 1 never queued.
# Short-lived mdev helpers get exactly one retry through the existing RC
# deferred-notification path because BusyBox mdev ignores helper exit status.
notify_once = body(hotplug_stor, "static int\nstorage_hotplug_notify_once(")
notify_retry = body(hotplug_stor, "static int\nstorage_hotplug_schedule_retry(")
notify_helper = body(hotplug_stor, "static int\nqueue_storage_hotplug_notification(")
require("notify_rc_status(event_name)" in notify_once and
        "errno = 0;" in notify_once and
        "rc_notify_schedule_deferred_hotplug_retry(event_name)" in notify_retry and
        "errno = 0;" in notify_retry,
        "mass-storage notifications must use checked initial and deferred retry callbacks")
require("storage_hotplug_notify_with_retry" in notify_helper and
        "result.retry_attempted" in notify_helper and
        "result.retry_status == 0" in notify_helper and
        "return status;" in notify_helper and
        "initial %s notification queue failed" in notify_helper and
        "cannot queue %s notification" in notify_helper and
        "errno = saved_errno;" in notify_helper,
        "mass-storage notification retry must be bounded and preserve persistent failure")
require("notify_rc(" not in hotplug_stor,
        "mass-storage handlers must not discard notification status through the legacy void API")
for signature, is_mmc in (
        ("mdev_sd_main(int argc, char **argv)", 0),
        ("mdev_mmc_main(int argc, char **argv)", 1),
):
    handler = body(hotplug_stor, signature)
    validation = "storage_hotplug_device_name_is_valid(device_name, %d)" % is_mmc
    require(validation in handler and
            handler.index(validation) < handler.index("file_lock(device_name)"),
            "block hotplug identity must be validated before deriving lock or swap paths: " + signature)
require(
    "storage_hotplug_device_name_is_valid" in usb_name_policy
    and "test_canonical_scsi_hotplug_device_names" in usb_name_policy_test
    and "test_canonical_mmc_hotplug_device_names" in usb_name_policy_test
    and 'storage_hotplug_device_name_is_valid("sda/../x", 0)' in usb_name_policy_test
    and 'storage_hotplug_device_name_is_valid("mmcblk0boot0", 1)' in usb_name_policy_test
    and 'storage_hotplug_device_name_is_valid("mmcblk0p0", 1)' in usb_name_policy_test,
    "block hotplug identity regression must reject traversal, auxiliary and zero partition aliases",
)
for path in (
        "trunk/user/rc/src/hotplug_stor.c",
        "trunk/user/rc/src/storage_hotplug_name_policy.h",
        "trunk/user/rc/src/tests/storage_hotplug_name_policy.c",
):
    require(workflow.count('"' + path + '"') >= 2,
            "storage push/PR filters must include block-name validation dependency " + path)
    require(path in xy_workflow,
            "XY-C1 validation must watch block-name validation dependency " + path)

for signature in ("mdev_sd_main(int argc, char **argv)",
                  "mdev_mmc_main(int argc, char **argv)"):
    handler = body(hotplug_stor, signature)
    require("int notification_status = 0;" in handler and
            "storage_hotplug_completion_status(" in handler,
            "mdev return status must include PID-1 notification failures: " + signature)
    require(handler.count("queue_storage_hotplug_notification(device_name,") == 2 and
            "notify_rc(" not in handler,
            "both add/remove transitions must use checked notification in " + signature)
    action_gate = handler.index("if (hotplug_action < 0)")
    remove_branch = handler.index("if (hotplug_action == HOTPLUG_ACTION_REMOVE)")
    require(action_gate < remove_branch,
            "invalid hotplug actions must be rejected before storage removal: " + signature)
    removal = handler[remove_branch:handler.index("goto out_unlock;", remove_branch)]
    require("report_device_swapoff(device_name)" in removal and
            removal.index("report_device_swapoff(device_name)") <
            removal.index('queue_storage_hotplug_notification(device_name, "on_unplug_mass_storage")'),
            "whole-device removal must attempt its PID-1 event after swapoff processing")
    mount_success = handler.split("if (mount_status == 0)", 1)[1].split("else", 1)[0]
    require('queue_storage_hotplug_notification(device_name, "on_hotplug_mass_storage")' in mount_success,
            "successful automount must queue the add event before returning success")
require("storage_hotplug_completion_status(0, -EIO) == 1" in notify_policy_test and
        "storage_hotplug_completion_status(0, -EACCES) == 1" in notify_policy_test and
        "storage_hotplug_completion_status(0, 0) == 0" in notify_policy_test,
        "GNU89 regression must cover queued success and notification failures")
require("static inline int\nstorage_hotplug_completion_status(" in notify_policy,
        "mdev notification completion policy is missing")
for path in ("trunk/user/rc/src/storage_hotplug_notify_policy.h",
             "trunk/user/rc/src/tests/storage_hotplug_notify_policy.c"):
    require(workflow.count('"' + path + '"') == 2,
            "storage push/PR filters must include " + path)
    require(path in xy_workflow,
            "XY-C1 firmware validation must watch notification dependency " + path)
require("Compile and run storage hotplug notification failure regression" in workflow and
        "storage_hotplug_notify_policy.c" in workflow,
        "storage workflow must execute the notification regression")

for path in ("trunk/user/optware/opt-umount.sh",
             "trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh",
             "trunk/user/scripts/tests/optware_lifecycle_teardown.sh"):
    require('"' + path + '"' in push_filters,
            "Optware storage workflow push filter must include " + path)
    require('"' + path + '"' in pull_filters,
            "Optware storage workflow pull_request filter must include " + path)


# NVRAM read failures must never collapse into the default-on auto-fsck path.
require("storage_fsck_read_achk_enable()" in fsck_status_policy and
        "nvram get_checked achk_enable" in fsck_status_policy and
        'return "$_storage_fsck_achk_status"' in fsck_status_policy,
        "filesystem checker setting must preserve checked NVRAM backend failures")
require('case "$_storage_fsck_achk_enable" in' in fsck_status_policy and
        "''|0|1)" in fsck_status_policy and "return 22" in fsck_status_policy and
        "invalid-leading-zero" in fsck_status_test,
        "filesystem checker selector must reject malformed and non-boolean values")
require("nvram get achk_enable" not in fsck_automount and
        "achk_enable=$(storage_fsck_read_achk_enable)" in fsck_automount,
        "automount must not use the unchecked filesystem-checker NVRAM getter")
mount_owner_start = fsck_automount.index("mount_from_device()")
mount_owner_end = fsck_automount.index("\n}\n", mount_owner_start)
mount_owner_reader = fsck_automount[mount_owner_start:mount_owner_end]
require('cat "$mounts_file" 2>/dev/null && printf' in mount_owner_reader and
        'mount_inventory=${mount_inventory%.}' in mount_owner_reader and
        "printf '%s' \"$mount_inventory\" | awk" in mount_owner_reader and
        "printf '%s\\n' \"$mount_inventory\" | awk" not in mount_owner_reader and
        "NF == 0 { invalid = 1; next }" in mount_owner_reader and
        "NF != 6 || $1 == \"\" || $2 == \"\" || $3 == \"\"" in mount_owner_reader and
        "$4 == \"\" || $5 !~ /^[0-9]+$/ || $6 !~ /^[0-9]+$/" in mount_owner_reader and
        "records == 0" in mount_owner_reader and
        "invalid 0" in mount_owner_test and "0 invalid" in mount_owner_test and
        "malformed, blank and unterminated rows: PASS" in mount_owner_test,
        "automount mount ownership must reject malformed six-column rows and incomplete procfs snapshots")

spindown_mount_reader = body(spindown_source, "spindown_mount_status()")
require("NF == 0 { invalid = 1; next }" in spindown_mount_reader and
        "NF != 6 || $1 == \"\" || $2 == \"\" || $3 == \"\"" in spindown_mount_reader and
        "$4 == \"\" || $5 !~ /^[0-9]+$/ || $6 !~ /^[0-9]+$/" in spindown_mount_reader and
        "invalid 0" in spindown_test and "0 invalid" in spindown_test and
        "blank row also makes the complete mount inventory UNKNOWN" in spindown_test,
        "spindown must reject malformed six-column and blank mount records before allowing hdparm")

spindown_swap_reader = body(spindown_source, "spindown_swap_status()")
require("NF == 0 { invalid = 1; next }" in spindown_swap_reader and
        "blank row after the required header" in spindown_test,
        "spindown must reject blank /proc/swaps records rather than treating them as an inactive-swap inventory")

automount_swap_reader = body(fsck_automount, "automount_swap_status()")
require("NF == 0 { invalid = 1; next }" in automount_swap_reader and
        "NF == 0 { next }" not in automount_swap_reader and
        "Automount swap inventory rejects blank rows: PASS" in mount_owner_test,
        "automount must reject blank /proc/swaps records instead of accepting a partial inventory as proof of absence")
require('trunk/user/scripts/tests/storage_mountpoint_inventory.sh' in workflow and
        workflow.count('"trunk/user/scripts/tests/storage_mountpoint_inventory.sh"') >= 2,
        "storage push/PR filters must run the mount-owner inventory regression")
achk_read_at = fsck_automount.index("achk_enable=$(storage_fsck_read_achk_enable)")
achk_gate_at = fsck_automount.index('if [ "$achk_enable" != "0" ]', achk_read_at)
achk_error_block = fsck_automount[achk_read_at:achk_gate_at]
require(achk_read_at < achk_gate_at and
        'if [ "$achk_enable_status" -ne 0 ]; then' in achk_error_block and
        'rmdir "$dev_mount"' in achk_error_block and
        'exec 8>&-' in achk_error_block and
        'exit 1' in achk_error_block,
        "automount must fail and release the mountpoint before evaluating auto-fsck on NVRAM error")
for checker_command in ("/sbin/fsck.fat -a", "/sbin/chkntfs -a", "/sbin/e2fsck -p"):
    require(achk_read_at < fsck_automount.index(checker_command),
            "filesystem checker command is reachable before achk_enable validation: " + checker_command)
require("Filesystem checker NVRAM read distinguishes missing, backend and invalid values: PASS" in fsck_status_test,
        "missing checked filesystem-checker NVRAM regression")
for path in ("trunk/user/scripts/files/sbin/storage_fsck_status.sh",
             "trunk/user/scripts/tests/storage_checker_status.sh"):
    require(workflow.count('"' + path + '"') >= 2,
            "storage workflow push/PR filters must include filesystem-check NVRAM dependency " + path)
    require(xy_workflow.count('"' + path + '"') >= 2,
            "XY-C1 push/PR filters must include filesystem-check NVRAM dependency " + path)
require("Verify filesystem-check NVRAM reads fail closed" in workflow and
        "sh trunk/user/scripts/tests/storage_checker_status.sh" in workflow,
        "storage workflow must execute filesystem-check NVRAM regression")

print("Storage eject inventory, mount-link errno, failure propagation and persistence gates: PASS")


# A successful detached Optware worker is complete even when its request marker
# clear fails. Keep a PID-1 completion latch to prevent duplicate execution.
optware_policy = read("trunk/user/rc/src/storage_optware_start_policy.h")
optware_test = read("trunk/user/rc/src/tests/storage_optware_start_policy.c")
ack_writer_start = storage.index("storage_ack_event_marker_status(const char *name)")
ack_writer_end = storage.index("\nstatic int\nstorage_read_nvram_string", ack_writer_start)
ack_writer = storage[ack_writer_start:ack_writer_end]
require("nvram_set_int_temp(name, 0)" in ack_writer and
        "if (write_status == 0)" in ack_writer and
        "saved_errno > 0" in ack_writer and
        "return write_status > 0 ? write_status : EIO;" in ack_writer,
        "deferred storage marker clear must propagate backend write errors")
ejected_retry_schedule = body(storage, "storage_schedule_ejected_cleanup_retry(void)")
ejected_restart_retry = ejected[ejected.index("if (mount_count > 0)"): ]
require("int start_errno = errno;" in ejected_restart_retry and
        "saved_errno = start_errno > 0 ? start_errno" in ejected_restart_retry and
        'marker_status = nvram_set_int_temp("usb_hotplug_ms", 1);' in ejected_restart_retry and
        "marker_errno = errno;" in ejected_restart_retry and
        'rc_notify_schedule_deferred_hotplug_retry(' in ejected_restart_retry and
        '"on_hotplug_mass_storage"' in ejected_restart_retry and
        "storage_deferred_retry_queue_status(" in ejected_restart_retry and
        "errno = 0;" in ejected_restart_retry and
        "if (retry_status != 0)" in ejected_restart_retry,
        "failed storage app restart must preserve its first errno and queue a PID 1 retry if its NVRAM marker write fails")
require('marker_status = nvram_set_int_temp("usb_unplug_ms", 1);' in ejected_retry_schedule and
        "if (marker_status != 0)" in ejected_retry_schedule and
        "rc_notify_schedule_deferred_hotplug_retry(" in ejected_retry_schedule and
        '"on_unplug_mass_storage"' in ejected_retry_schedule and
        "marker_errno" in ejected_retry_schedule and
        "errno = saved_errno;" in ejected_retry_schedule,
        "ejected cleanup must preserve errno and queue PID 1 retry if NVRAM retry marker cannot be written")
retry_scheduler = body(rc, "rc_notify_schedule_deferred_hotplug_retry(")
require("getpid() == 1" in retry_scheduler and
        "rc_deferred_hotplug_retry_mask = rc_notify_hotplug_retry_record(" in retry_scheduler and
        "notify_rc_status(event_name)" in retry_scheduler and
        "return saved_errno;" in retry_scheduler,
        "short-lived cleanup callers must enqueue PID 1 retry; PID 1 must use its timed retry mask")
try_start = body(storage, "try_start_stor_apps(void)")
require("storage_optware_start_ack_pending = 1" in try_start and
        "child_result == STORAGE_OPTWARE_START_CHILD_SUCCESS" in try_start,
        "successful Optware child result must establish an acknowledgement latch")
require("storage_optware_ack_state(need_optware" in try_start and
        "suppressing duplicate startup and retrying" in try_start,
        "failed Optware marker acknowledgement must retain the latch")
ack_retry_index = try_start.index("if (storage_optware_start_ack_pending)")
# The child failure is first latched from the result pipe above; check the
# later standalone branch that gates launching a replacement worker.
child_failure_index = try_start.rindex("if (child_result == STORAGE_OPTWARE_START_CHILD_FAILURE)")
new_worker_index = try_start.index("storage_optware_start_async()")
require(ack_retry_index < child_failure_index < new_worker_index,
        "acknowledgement retry must run before any new worker launch")
require('storage_ack_event_marker_status("usb_hotplug_ms")' in try_start and
        "cannot acknowledge USB storage startup event" in try_start,
        "integrated startup must propagate a failed hotplug marker clear")
require('storage_ack_event_marker_status("usb_opt_start")' in try_start and
        "cannot acknowledge stale Optware startup request" in try_start,
        "empty-inventory marker cleanup must check NVRAM writes")
for token in ("storage_optware_ack_state",
              "if (!marker_pending || clear_status == 0)",
              "*ack_pending = 1",
              "return clear_status > 0 ? clear_status : EIO"):
    require(token in optware_policy,
            "Optware acknowledgement policy missing " + token)
for token in ("storage_optware_ack_state(1, EACCES, &ack_pending) == EACCES",
              "storage_optware_ack_state(1, -1, &ack_pending) == EIO",
              "storage_optware_ack_state(0, EIO, &ack_pending) == 0",
              "storage_optware_ack_state(1, EIO, NULL) == EINVAL"):
    require(token in optware_test,
            "Optware acknowledgement regression missing " + token)


# USB printer/modem events must remain queued while their start/reconnect
# action fails; clearing before the action and trying to recreate the marker
# afterward can lose the only retry event if the recreate write also fails.
deferred_hotplug = body(storage, "on_deferred_hotplug_dev(void)")
printer_events = deferred_hotplug[deferred_hotplug.index("printer_unplug_status ="):]
printer_unplug = printer_events[printer_events.index("if (printer_unplug_pending)"):
                               printer_events.index("modem_unplug_marker_status =")]
printer_unplug_compact = "".join(printer_unplug.split())
require("printer_unplug_status=0;" in printer_unplug_compact and
        "printer_unplug_status=stop_usb_printer_spoolers();" in printer_unplug_compact and
        "if(printer_unplug_status==0)" in printer_unplug_compact and
        "usb_hotplug_event_ack_status(printer_unplug_pending,printer_unplug_status,printer_marker_status,&printer_unplug_action_done)" in printer_unplug_compact and
        printer_unplug_compact.index("printer_unplug_status=stop_usb_printer_spoolers();") <
        printer_unplug_compact.index("if(printer_unplug_status==0)") <
        printer_unplug_compact.index('storage_ack_event_marker_status("usb_unplug_lp")') <
        printer_unplug_compact.index("usb_hotplug_event_ack_status("),
        "printer unplug must propagate spooler stop failure and retain its marker for retry")
printer_unplug_retry = printer_unplug[printer_unplug.index("if (printer_unplug_status != 0)"): ]
require("keeping event queued for retry" in printer_unplug_retry and "init_schedule_alarm_earliest(5U);" in printer_unplug_retry,
        "failed printer spooler stop or unplug-marker acknowledgement must schedule retry")
printer_start = printer_unplug[printer_unplug.index("if (printer_hotplug_pending)"):]
require(printer_start.index("try_start_usb_printer_spoolers()") <
        printer_start.index('storage_ack_event_marker_status("usb_hotplug_lp")'),
        "printer start marker must be acknowledged only after a successful start")
require("if (printer_start_status == 0)" in printer_start and
        printer_start.index("try_start_usb_printer_spoolers()") <
        printer_start.index("if (printer_start_status == 0)") <
        printer_start.index('storage_ack_event_marker_status("usb_hotplug_lp")') <
        printer_start.index("if (printer_start_status != 0)"),
        "printer marker may be acknowledged only after successful spooler start")
printer_retry = printer_start[printer_start.index("if (printer_start_status != 0)"):]
require("keeping event queued for retry" in printer_retry and "init_schedule_alarm_earliest(5U);" in printer_retry,
        "failed printer startup or marker acknowledgement must retain and retry its event")
modem_unplug = deferred_hotplug[
    deferred_hotplug.index("if (modem_unplug_pending)"):
    deferred_hotplug.index("if (modem_hotplug_pending)", deferred_hotplug.index("if (modem_unplug_pending)"))
    if "if (modem_hotplug_pending)" in deferred_hotplug[deferred_hotplug.index("if (modem_unplug_pending)"):]
    else len(deferred_hotplug)
]
require(modem_unplug.index("try_wan_reconnect(1, 0)") <
        modem_unplug.index('storage_ack_event_marker_status("usb_unplug_md")'),
        "modem unplug marker must be acknowledged after reconnect")
modem_start = deferred_hotplug[deferred_hotplug.index("if (plug_modem &&"):]
require(modem_start.index("try_start_usb_modem_to_wan()") <
        modem_start.index('storage_ack_event_marker_status("usb_hotplug_md")'),
        "modem replug marker must be acknowledged after successful startup")
require("nvram_set_int_temp(\"usb_hotplug_md\", 1)" not in deferred_hotplug and
        "nvram_set_int_temp(\"usb_unplug_md\", 1)" not in deferred_hotplug and
        "nvram_set_int_temp(\"usb_hotplug_lp\", 1)" not in deferred_hotplug,
        "USB retries must preserve the original marker instead of relying on unchecked requeue writes")
require("usb_hotplug_event_ack_allowed" in read("trunk/user/rc/src/usb_hotplug_event_policy.h") and
        "usb_hotplug_event_ack_allowed(1, EIO)" in read("trunk/user/rc/src/tests/usb_hotplug_event_policy.c"),
        "USB event acknowledgement must have action-success regression coverage")


# A successful USB event action must not be replayed when only its marker
# acknowledgement failed. The process-local latch survives deferred alarms.
usb_event_policy = read("trunk/user/rc/src/usb_hotplug_event_policy.h")
usb_event_test = read("trunk/user/rc/src/tests/usb_hotplug_event_policy.c")
deferred_events = body(storage, "on_deferred_hotplug_dev(void)")
for token in ("usb_hotplug_event_action_should_run",
              "usb_hotplug_event_ack_status",
              "if (!event_pending)",
              "*action_ack_pending = 1"):
    require(token in usb_event_policy,
            "USB action acknowledgement policy missing " + token)
module_probe = body(hotplug_usb, "int\nusb_port_module_used(const char *mod_usb)")
require(
    '#include "usb_port_module_usage_policy.h"' in hotplug_usb
    and "usb_port_module_usage_status(" in module_probe
    and "errno = status;" in module_probe
    and module_probe.index("logmessage(") < module_probe.rindex("errno = status;")
        < module_probe.index("return -1;")
    and "return -1;" in module_probe,
    "USB module usage probe must expose UNKNOWN separately from an unused module",
)
deferred_events_code = "".join(deferred_events.split())
require(
    'printer_module_status=usb_port_module_used("usblp")' in deferred_events_code
    and "if(printer_module_status<0)" in deferred_events_code
    and "printer_unplug_status=printer_module_error;" in deferred_events_code
    and "elseif(printer_module_status==0)" in deferred_events_code
    and deferred_events_code.index("if(printer_module_status<0)")
        < deferred_events_code.index("stop_usb_printer_spoolers()"),
    "printer spoolers must remain running and the unplug event queued when sysfs binding inventory is unknown",
)
for token in ("scan_error == ENOENT", "scan_error != 0",
              "close_status != 0", "(size_t)path_length >= sizeof(path)",
              "usb_port_module_usage_name_valid", "usb_port_module_usage_port_matches"):
    require(token in module_usage_policy,
            "USB module usage policy failure handling missing " + token)
for case in ("test_matching_port_is_reported_after_complete_scan",
             "test_near_prefix_port_does_not_match_another_root_port",
             "test_complete_scan_without_matching_port_reports_unused",
             "test_absent_module_directory_is_unused",
             "test_permission_denied_does_not_mean_unused",
             "test_read_error_after_partial_scan_is_unknown",
             "test_close_error_does_not_publish_a_partial_result",
             "test_non_directory_open_failure_is_not_absence",
             "test_module_component_and_path_length_are_validated",
             "test_invalid_operations_and_prefixes_are_rejected"):
    require(case in module_usage_test and case + "();" in module_usage_test,
            "USB module usage regression missing " + case)

for token in ("test_ack_failure_does_not_replay_successful_action",
              "test_action_failure_remains_eligible_for_retry",
              "test_absent_event_releases_action_latch"):
    require(token + "();" in usb_event_test,
            "USB action acknowledgement regression missing " + token)
for token in ("printer_unplug_action_done", "printer_hotplug_action_done",
              "modem_unplug_action_done", "modem_hotplug_action_done"):
    require(token in deferred_events,
            "USB deferred action completion latch missing " + token)
for token in ("usb_hotplug_event_action_should_run(printer_unplug_pending",
              "usb_hotplug_event_action_should_run(printer_hotplug_pending",
              "usb_hotplug_event_action_should_run(modem_unplug_pending",
              "usb_hotplug_event_action_should_run(modem_hotplug_pending"):
    require(token in deferred_events,
            "USB side effect must be skipped while its acknowledgement is pending")


# safe_remove_stor_device can run outside PID 1. A local alarm is therefore
# not a valid way to wake the deferred storage callback; queue the PID-1 event
# after releasing storage_lock so the startup retry is not stranded.
safe_remove_start = storage.index(
    "safe_remove_stor_device(int port_b, int port_e, const char *dev_name, int do_spindown)"
)
safe_remove_end = storage.index("\n}\n", safe_remove_start)
safe_remove_body = storage[safe_remove_start:safe_remove_end]
safe_remove_retry = safe_remove_body[safe_remove_body.index("if (retry_storage_start)"): ]
safe_remove_queue = 'storage_queue_rollback_start_retry("safe removal", &saved_errno)'
require(safe_remove_queue in safe_remove_retry,
        "safe removal must queue storage restart through PID 1")
require(safe_remove_body.index("file_unlock(storage_lock);") <
        safe_remove_body.index(safe_remove_queue),
        "safe-removal retry queue must happen after releasing storage lock")
require('nvram_set_int_temp("usb_hotplug_ms", 1)' not in safe_remove_retry and
        "alarm(5)" not in safe_remove_retry,
        "safe-removal caller must not rely on a short-lived process alarm")
require("cannot queue storage application restart with PID 1" in rollback_queue,
        "safe-removal retry queue failure must be reported")

# USB topology enumeration is a single snapshot used by modem safe-eject and
# web USB-port reporting. Never publish a partial linked-list prefix.
usb_get_info = body(usb_info_source, "usb_info_t *get_usb_info(void)")
for token in (
    "usb_inventory_snapshot_is_complete(read_error, truncated_line",
    "if (ferror(fp))",
    "if (fclose(fp) != 0)",
    "allocation_error = 1;",
    "truncated_line = 1;",
    "free_usb_info(usb_info_list);",
):
    require(token in usb_get_info,
            "USB inventory snapshot failure handling missing " + token)
require("if (!strchr(line, '\\n') && !feof(fp))" in usb_get_info,
        "USB inventory must reject an overlong record instead of parsing its fragment")
failure_gate = usb_get_info.index("if (!usb_inventory_snapshot_is_complete(")
failure_free = usb_get_info.index("free_usb_info(usb_info_list);", failure_gate)
failure_return = usb_get_info.index("return NULL;", failure_free)
port_resolution = usb_get_info.index("for (new_dev = usb_info_list;", failure_return)
require(usb_get_info.index("if (ferror(fp))") < usb_get_info.index("if (fclose(fp) != 0)") <
        failure_gate < failure_free < failure_return < port_resolution,
        "incomplete USB inventory must be freed and rejected before publication")
for token in (
    "test_only_complete_inventory_snapshots_are_published",
    "usb_inventory_snapshot_is_complete(1, 0, 0, 0)",
    "usb_inventory_snapshot_is_complete(0, 1, 0, 0)",
    "usb_inventory_snapshot_is_complete(0, 0, 1, 0)",
    "usb_inventory_snapshot_is_complete(0, 0, 0, 1)",
):
    require(token in usb_inventory_test,
            "USB inventory completeness regression missing " + token)
require("usb_inventory_snapshot_is_complete" in usb_inventory_policy,
        "USB inventory policy helper missing")
storage_workflow = read(".github/workflows/storage-hotplug-stability.yml")
for path in (
    "trunk/user/libdisk/src/usb_info.c",
    "trunk/user/libdisk/src/usb_inventory_policy.h",
    "trunk/user/libdisk/src/tests/usb_inventory_policy.c",
):
    require(storage_workflow.count(path) >= 2,
            "storage workflow must watch USB inventory file in push and PR filters: " + path)
require("tests/usb_inventory_policy.c" in storage_workflow and
        "ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 /tmp/usb-inventory-policy" in storage_workflow,
        "storage workflow must execute the USB inventory sanitizer regression")

# General directory-presence callers must retain missing-vs-error semantics. /home/admin
# itself is classified with lstat so symlink targets cannot masquerade as real directories.
directory_helper = body(common_ex_source, "check_if_dir_exist_status(const char *dirpath, int *exists)")
home_restore = body(storage, "restore_home_dir(void)")
require("rc_directory_presence_status(" in directory_helper and
        "saved_errno = errno;" in directory_helper and
        "errno = status;" in directory_helper and
        "S_ISDIR(stat_buf.st_mode)" in directory_helper,
        "directory-presence helper must distinguish missing paths from stat errors")
require("int check_if_dir_exist_status(const char *dirpath, int *exists);" in rc_header and
        "rc_directory_presence_status" in directory_presence_policy,
        "checked directory-presence API must be exposed and backed by policy")
home_lstat = home_restore.index('lstat("/home/admin", &home_admin_stat)')
home_readlink = home_restore.index("readlink(", home_lstat)
home_target_argument = home_restore.index(
    '"/home/admin", home_admin_target, sizeof(home_admin_target)', home_readlink)
home_managed_compare = home_restore.index(
    'strcmp(home_admin_target, "/home/root") == 0', home_target_argument)
home_inspect_gate = home_restore.index(
    "storage_home_link_inspect_status(", home_managed_compare)
home_create = home_restore.index('symlink("/home/root", "/home/admin")', home_inspect_gate)
home_restore_compact = "".join(home_restore.split())
require("S_ISDIR(home_admin_stat.st_mode)" in home_restore and
        "S_ISLNK(home_admin_stat.st_mode)" in home_restore and
        "storage_home_link_inspect_status(" in home_restore and
        home_lstat < home_readlink < home_target_argument < home_managed_compare <
        home_inspect_gate < home_create and
        "check_if_dir_exist_status(" not in home_restore and
        "config_file_unlink_staged(" not in home_restore and
        'unlink("/home/admin")' not in home_restore and
        "refusing to replace unexpected /home/admin entry" in home_restore and
        "(size_t)home_admin_link_length>=sizeof(home_admin_target)" in home_restore_compact,
        "home link restore must use lstat, preserve real directories/exact managed links and reject unrelated symlinks")
require("storage_home_link_inspect_status" in storage_home_link_policy and
        "if (!is_managed_symlink)" in storage_home_link_policy and
        "lstat_error == ENOENT" in storage_home_link_policy and
        "storage_home_link_create_status" in storage_home_link_policy,
        "home link policy must reject unrelated symlinks and distinguish confirmed absence")
for marker in ("test_real_directory_is_preserved",
               "test_only_the_exact_managed_symlink_is_accepted",
               "test_unrelated_symlink_to_directory_is_not_mistaken_for_a_directory",
               "test_missing_path_is_distinct_from_inspection_errors",
               "test_non_directory_nodes_and_readlink_failures_are_rejected",
               "test_create_result_preserves_the_symlink_error",
               "test_inspection_rejects_invalid_inputs_and_results"):
    require(marker in home_link_test and marker + "();" in home_link_test,
            "home link inspection regression missing " + marker)
require("storage home-directory link restoration status: PASS" in home_link_test,
        "home link policy regression must expose its PASS marker")
for marker in ("test_existing_directory_is_reported_present", "test_non_directory_path_is_reported_absent", "test_missing_directory_paths_are_optional_absence", "test_unexpected_directory_stat_errors_are_propagated", "test_directory_presence_rejects_invalid_inputs_and_results"):
    require(marker in directory_presence_test and marker + "();" in directory_presence_test,
            "directory presence regression missing " + marker)
for path in ("trunk/user/rc/src/file_presence_policy.h", "trunk/user/rc/src/tests/file_presence_policy.c"):
    require(push_filters.count(path) == 1 and pull_filters.count(path) == 1,
            "storage workflow must watch directory presence policy/test on push and PR: " + path)
# RWFS teardown and Optware startup must not collapse mountpoint stat errors into absence.
rwfs_unmount = body(common_ex_source, "umount_rwfs_partition(void)")
rwfs_optware_start = body(common_ex_source, "int start_rwfs_optware(void)")
unmount_inspect = rwfs_unmount.index("check_if_dir_exist_status(")
unmount_error = rwfs_unmount.index("if (mountpoint_check_status != 0)", unmount_inspect)
unmount_return = rwfs_unmount.index("return mountpoint_check_status;", unmount_error)
unmount_stop = rwfs_unmount.index('doSystem("/usr/bin/opt-umount.sh %s %s"', unmount_return)
unmount_unmount = rwfs_unmount.index("umount(mp_rwfs)", unmount_stop)
unmount_detach = rwfs_unmount.index('doSystem("ubidetach -p /dev/mtd%d 2>/dev/null"', unmount_unmount)
require(unmount_inspect < unmount_error < unmount_return < unmount_stop < unmount_unmount < unmount_detach and
        "check_if_dir_exist(mp_rwfs)" not in rwfs_unmount and
        "refusing UBI detach" in rwfs_unmount,
        "RWFS teardown must stop before Optware/unmount/UBI detach when mountpoint inspection is unknown")
start_inspect = rwfs_optware_start.index("check_if_dir_exist_status(")
start_error = rwfs_optware_start.index("if (mountpoint_check_status != 0)", start_inspect)
start_return = rwfs_optware_start.index("return mountpoint_check_status;", start_error)
start_mtd = rwfs_optware_start.index("mtd_rwfs = mtd_dev_idx", start_return)
start_worker = rwfs_optware_start.index("rwfs_optware_start_worker(0)", start_mtd)
require(rwfs_optware_start.index("if (!rwfs_mount_ready || rwfs_optware_start_pending ||") < start_inspect and
        start_inspect < start_error < start_return < start_mtd < start_worker and
        "!check_if_dir_exist(MP_MTD_RWFS)" not in rwfs_optware_start and
        "refusing Optware startup" in rwfs_optware_start,
        "Optware start must propagate unknown mountpoint inspection before MTD lookup or worker launch")

# The result byte marks hook-start completion, not process-group completion.
# PID 1 may reap the worker via its generic SIGCHLD handler while daemonized
# hooks still run. The PGID must survive result consumption and failed retries.
rwfs_optware_result_read = body(common_ex_source, "rwfs_optware_start_result_read(void)")
rwfs_optware_worker_start = body(common_ex_source, "rwfs_optware_start_worker(int revoke_mode)")
rwfs_optware_retry = body(common_ex_source, "retry_rwfs_optware(void)")
rwfs_optware_stop = body(common_ex_source, "stop_rwfs_optware(void)")
require("rwfs_optware_worker_pid = -1;" not in rwfs_optware_result_read and
        "storage_optware_close_fd_once(" in rwfs_optware_result_read and
        "&rwfs_optware_result_fd" in rwfs_optware_result_read and
        "rwfs_optware_close_fd_adapter" in common_ex_source,
        "consuming the startup result must close its channel through the checked helper while retaining the worker PGID")
require("storage_optware_configure_control_pipe(control_pipe_fd[0]" in rwfs_optware_worker_start and
        "rwfs_optware_control_fd = control_pipe_fd[1];" in rwfs_optware_worker_start and
        "read(control_pipe_fd[0]" in rwfs_optware_worker_start and
        "close(control_pipe_fd[0]);" in rwfs_optware_worker_start,
        "the worker must hold its private PGID alive on a close-on-exec control pipe after publishing startup result")
worker_start_compact = "".join(rwfs_optware_worker_start.split())
worker_sigchld_block = worker_start_compact.index("sigprocmask(SIG_BLOCK,&child_mask,&old_mask)")
worker_fork = worker_start_compact.index("child=fork();")
worker_publish_pid = worker_start_compact.index("rwfs_optware_worker_pid=child;")
worker_sigchld_restore = worker_start_compact.index("sigprocmask(SIG_SETMASK,&old_mask,NULL)", worker_publish_pid)
require(worker_sigchld_block < worker_fork < worker_publish_pid < worker_sigchld_restore,
        "Optware startup must block SIGCHLD until the direct worker identity and pipes are published")
require(rwfs_optware_worker_start.count("goto child_publish_result;") == 2 and
        rwfs_optware_worker_start.count("child_result = 1;") == 2 and
        "child_wait_for_release:" in rwfs_optware_worker_start and
        "goto child_wait_for_release;" in rwfs_optware_worker_start,
        "both Optware setup-failure paths must publish failure and retain the direct child until the parent releases its control pipe")
require("test_sigchld_reaper_cannot_consume_worker_before_publication" in optware_policy_test and
        "test_sigchld_reaper_cannot_consume_worker_before_publication();" in optware_policy_test and
        "waitid(P_PID" in optware_policy_test and
        "pid1_signal_record_console_shell(&optware_reap_state" in optware_policy_test,
        "the runtime regression must prove a completed child remains unreaped until its PID is published")
worker_command = rwfs_optware_worker_start.index("command_status = system(command);")
worker_result_publish = rwfs_optware_worker_start.index("write(pipe_fd[1]", worker_command)
worker_control_wait = rwfs_optware_worker_start.index("read(control_pipe_fd[0]", worker_result_publish)
require(worker_result_publish < worker_control_wait,
        "the Optware worker must publish startup result before waiting for shutdown control")
require("rwfs_optware_control_fd >= 0" in rwfs_optware_worker_start and
        "rwfs_optware_control_fd = -1;" in rwfs_optware_stop and
        rwfs_optware_stop.index("rwfs_optware_control_fd = -1;") <
        rwfs_optware_stop.index("service_wait_seconds(1)"),
        "the stop path must close the control pipe after initial TERM and before escalation")
require("rwfs_optware_result_fd >= 0 || rwfs_optware_control_fd >= 0" in rwfs_optware_worker_start and
        "rwfs_optware_worker_pid > 0" in rwfs_optware_worker_start and
        "rwfs_optware_worker_pid > 0" in rwfs_optware_start,
        "a new Optware worker must not overwrite an unretired process-group identity")
retry_stop = rwfs_optware_retry.index("stop_status = stop_rwfs_optware();")
retry_relaunch = rwfs_optware_retry.index("rwfs_optware_start_worker(0)", retry_stop)
require("rwfs_optware_start_pending = 1;" in rwfs_optware_retry[retry_stop:retry_relaunch] and
        "if (stop_status != 0)" in rwfs_optware_retry[retry_stop:retry_relaunch] and
        retry_stop < retry_relaunch,
        "failed startup retry must retire the old hook group before replacing its identity")
# Normalize C whitespace before checking call ordering: the policy call's
# arguments intentionally span two source lines for the firmware's style.
rwfs_optware_stop_compact_code = "".join(rwfs_optware_stop.split())
stop_release = rwfs_optware_stop_compact_code.index("if(result==0)")
stop_pid_clear = rwfs_optware_stop_compact_code.index(
    "rwfs_optware_worker_pid=-1;", stop_release
)
require("rwfs_optware_group_presence(child,&group_presence)" in
        rwfs_optware_stop_compact_code[:stop_release] and
        "storage_optware_stop_policy_result(worker_presence,group_presence,stop_status)" in
        rwfs_optware_stop_compact_code[:stop_release] and
        stop_release < stop_pid_clear,
        "the worker PGID may be retired only after both worker and group absence are verified")


optware_close_once = body(optware_policy,
                          "storage_optware_close_fd_once(")
close_owned = optware_close_once.index("*owned_fd = -1;")
close_call = optware_close_once.index("close_fn(fd, context)")
require(close_owned < close_call and
        "return errno > 0 ? errno : EIO;" in optware_close_once and
        "storage_optware_close_fd_once(" in rwfs_optware_stop and
        "rwfs_optware_close_fd_adapter" in rwfs_optware_stop and
        "storage_optware_close_fd_once(" in rwfs_optware_result_read and
        "rwfs_optware_close_fd_adapter" in rwfs_optware_result_read and
        "close(rwfs_optware_result_fd)" not in rwfs_optware_result_read and
        "test_close_fd_is_invalidated_before_single_close_attempt" in optware_policy_test and
        "test_close_fd_is_invalidated_before_single_close_attempt();" in optware_policy_test,
        "Optware result FD ownership must be invalidated before its one Linux close attempt, including EINTR")


# A group can survive its leader's waitpid reaping, and a recycled numeric
# PGID must never authorize group-wide signals or group-wide child reaping.
rwfs_optware_stop_compact = re.sub(r"\s+", " ", rwfs_optware_stop)
group_signal_guard = "storage_optware_group_signal_allowed(worker_presence, group_presence)"
term_signal = rwfs_optware_stop.index("kill(-child, SIGTERM)")
kill_signal = rwfs_optware_stop.index("kill(-child, SIGKILL)")
require(rwfs_optware_stop_compact.count(group_signal_guard) == 2 and
        term_signal < kill_signal and
        "rwfs_optware_reap_group" not in common_ex_source,
        "both process-group signals must require the live direct-child identity; group-wide waitpid is forbidden")
worker_presence_checks = rwfs_optware_stop.count(
    "rwfs_optware_worker_presence(child, &worker_presence)"
)
require(worker_presence_checks == 2 and
        "rwfs_optware_worker_presence" not in rwfs_optware_stop[
            rwfs_optware_stop.index("kill(-child, SIGTERM)"):
            rwfs_optware_stop.index("kill(-child, SIGKILL)")],
        "the direct child must not be reaped between TERM and the final group signal")
reaper_unblock = rwfs_optware_stop.index("sigprocmask(SIG_UNBLOCK, &child_mask, NULL)")
reaper_trigger = rwfs_optware_stop.index("kill(getpid(), SIGCHLD)", reaper_unblock)
final_worker_probe = rwfs_optware_stop.index(
    "rwfs_optware_worker_presence(child, &worker_presence)", kill_signal
)
final_group_probe = rwfs_optware_stop.index(
    "rwfs_optware_group_presence(child, &group_presence)", final_worker_probe
)
require("getpid() == 1" in rwfs_optware_stop and
        kill_signal < reaper_unblock < reaper_trigger < final_worker_probe < final_group_probe and
        "SIGCHLD handler" in rwfs_optware_stop[reaper_unblock:final_worker_probe],
        "PID 1 must re-enable its central SIGCHLD reaper only after final group signalling, then verify absence without further group signals")
require("test_group_signal_requires_live_direct_worker" in optware_policy_test and
        "storage_optware_group_signal_allowed(" in optware_policy_test,
        "the storage policy regression must cover PGID signal ownership")
require("test_control_pipe_keeps_worker_group_alive_until_release" in optware_policy_test and
        "test_control_pipe_keeps_worker_group_alive_until_release();" in optware_policy_test,
        "the runtime regression must prove a live control-pipe worker pins its private PGID until teardown")
require("test_sigchld_reaper_clears_killed_group_zombies" in optware_policy_test and
        "test_sigchld_reaper_clears_killed_group_zombies();" in optware_policy_test and
        "pid1_signal_reap_available_children(&optware_reap_state, waitpid)" in optware_policy_test,
        "the runtime regression must prove PID 1's shared reaper clears killed adopted-hook zombies")
require("hook_pids[PID1_SIGNAL_REAP_MAX_CHILDREN + 1U]" in optware_policy_test and
        "WEXITED | WNOHANG | WNOWAIT" in optware_policy_test and
        "assert(optware_reap_state.reap_pending == 1);" in optware_policy_test and
        "assert(optware_reap_state.reap_pending == 0);" in optware_policy_test,
        "the runtime regression must prove all 33 adopted zombies exceed one drain budget and require two production reaper passes")


require("Compile and run checked file and directory presence policy regression" in storage_workflow and
        "ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 /tmp/file-presence-policy" in storage_workflow,
        "storage workflow must run the file/directory presence sanitizer regression")

# Optional storage-app executable inspection must preserve UNKNOWN and not gate live process inventory.
support_helper = body(storage, "storage_daemon_binary_support_status(const char *binary_path, int *supported)")
support_policy_body = body(storage_daemon_support_policy, "storage_daemon_support_policy(")
require("check_if_file_exist_status(binary_path, &available)" in re.sub(r"\s+", " ", support_helper) and
        "storage_daemon_support_policy(" in support_helper and
        "errno > 0 ? errno : EIO" in support_helper,
        "storage-app binary support must use checked file presence and normalize stat errors")
require("inspect_status != 0" in support_policy_body and
        "inspect_status > 0 ? inspect_status : EIO" in support_policy_body and
        "available != 0 && available != 1" in support_policy_body,
        "storage-app support policy must reject inspection errors and invalid presence values")
for daemon, suffix, binary_path in (
    ("minidlnad", "dms", "/usr/bin/minidlnad"),
    ("mt-daapd", "itunes", "/usr/bin/mt-daapd"),
    ("transmission-daemon", "torrent", "/usr/bin/transmission-daemon"),
):
    support = body(storage, "int is_{}_support(void)".format(suffix))
    state = body(storage, "int is_{}_run(void)".format(suffix))
    require("storage_daemon_binary_support_status(" in support and binary_path in support,
            "public {} support adapter must use checked executable inspection".format(daemon))
    if suffix == "torrent":
        torrent_state = "".join(state.split())
        require('command_status=eval("/usr/bin/transmission.sh","status");' in torrent_state and
                "returnPROCESS_PRESENCE_UNKNOWN;" in torrent_state,
                "Transmission process presence must use strict shell identity rather than generic inventory")
    else:
        if daemon == "mt-daapd":
            require("return storage_firefly_daemon_presence(NULL);" in state,
                    "Firefly process inventory must be bound to the installed executable")
        else:
            require('return storage_daemon_presence("' + daemon + '", NULL);' in state and
                    "is_{}_support()" .format(suffix) not in state,
                    "{} process inventory must not be masked by executable presence".format(daemon))
    run_signature = (
        "run_{}_with_enable_state(int *started, int service_enabled)".format(suffix)
        if suffix == "torrent" else
        "run_{}_with_enable_state(int force_rescan, int service_enabled)".format(suffix)
        if suffix == "dms" else
        "run_itunes_with_enable_state(int service_enabled)"
    )
    run = body(storage, run_signature)
    if suffix == "torrent":
        # Transmission's optional executable check deliberately precedes
        # the strict shell identity query. Do not search for the support
        # helper after the process-state branch.
        support_check = run.index("storage_daemon_binary_support_status(")
        support_error = run.index("if (support_status != 0)", support_check)
        support_return = run.index("return support_status;", support_error)
        absent_gate = run.index("if (!binary_supported)", support_return)
        process_scan = run.index("process_state = is_torrent_run();", absent_gate)
        running_gate = run.index("if (process_state == PROCESS_PRESENCE_RUNNING)", process_scan)
        unknown_gate = run.index("if (process_state != PROCESS_PRESENCE_ABSENT)", running_gate)
        launch = run.index("launch_status =", unknown_gate)
        require(support_check < support_error < support_return < absent_gate <
                process_scan < running_gate < unknown_gate < launch and
                "if (!is_{}_support())" .format(suffix) not in run,
                "Transmission startup must skip an absent optional binary before strict process inspection")
    else:
        process_scan = run.index("process_state = is_{}_run();".format(suffix))
        running_gate = run.index("if (process_state == PROCESS_PRESENCE_RUNNING)", process_scan)
        unknown_gate = run.index("if (process_state != PROCESS_PRESENCE_ABSENT)", running_gate)
        support_check = run.index("storage_daemon_binary_support_status(", unknown_gate)
        support_error = run.index("if (support_status != 0)", support_check)
        support_return = run.index("return support_status;", support_error)
        absent_gate = run.index("if (!binary_supported)", support_return)
        launch = run.index("launch_status =", absent_gate)
        require(process_scan < running_gate < unknown_gate < support_check < support_error <
                support_return < absent_gate < launch and
                "if (!is_{}_support())" .format(suffix) not in run,
                "{} startup must check process state, then propagate executable inspection errors before launch".format(daemon))
    stop = body(storage, "stop_{}_locked(void)".format(suffix))
    if suffix == "torrent":
        torrent_stop = "".join(stop.split())
        require('command_status=eval("/usr/bin/transmission.sh","stop");' in torrent_stop and
                "kill_services(" not in torrent_stop,
                "Transmission stop must use strict shell process identity")
    else:
        common_stop_contract = (
            "is_{}_support()" .format(suffix) not in stop and
            "process_state = is_{}_run();".format(suffix) in stop and
            "process_state == PROCESS_PRESENCE_ABSENT" in stop and
            "process_state != PROCESS_PRESENCE_RUNNING" in stop
        )
        if suffix == "itunes":
            firefly_stop = "".join(stop.split())
            require(common_stop_contract and
                    'command_status=eval("/usr/bin/mt-daapd","-k");' in firefly_stop and
                    "storage_wait_for_firefly_daemon_absence()" in firefly_stop and
                    "kill_services(" not in firefly_stop and
                    "kill(" not in firefly_stop,
                    "Firefly stop must use PID-file-authorized graceful shutdown and a bounded absence wait")
        else:
            require(common_stop_contract and "kill_services(svcs," in stop,
                    "{} stop must use process inventory rather than executable support presence".format(daemon))

# Aria2 intentionally does not use the generic process-name inventory or
# name-wide kill path. Its shell adapter checks executable inode, PID
# generation, argv and pinned config before status, stop or reload.
aria_support = body(storage, "int is_aria_support(void)")
require("storage_daemon_binary_support_status(" in aria_support and
        '"/usr/bin/aria2c"' in aria_support,
        "Aria public support adapter must use checked executable inspection")
aria_state = body(storage, "int is_aria_run(void)")
aria_state_compact = "".join(aria_state.split())
require('command_status=eval("/usr/bin/aria.sh","status");' in aria_state_compact and
        "switch(command_status)" in aria_state_compact and
        "case0:" in aria_state_compact and "case1:" in aria_state_compact and
        "default:" in aria_state_compact and
        "returnPROCESS_PRESENCE_RUNNING;" in aria_state_compact and
        "returnPROCESS_PRESENCE_ABSENT;" in aria_state_compact and
        "returnPROCESS_PRESENCE_UNKNOWN;" in aria_state_compact and
        "command_errno>0?command_errno:EIO" in aria_state_compact,
        "Aria process state must preserve the shell's RUNNING/ABSENT/UNKNOWN result")
aria_run = body(storage, "run_aria_with_enable_state(int *started, int service_enabled)")
aria_support_check = aria_run.index("storage_daemon_binary_support_status(")
aria_support_error = aria_run.index("if (support_status != 0)", aria_support_check)
aria_support_return = aria_run.index("return support_status;", aria_support_error)
aria_absent = aria_run.index("if (!binary_supported)", aria_support_return)
aria_scan = aria_run.index("process_state = is_aria_run();", aria_absent)
aria_running = aria_run.index("if (process_state == PROCESS_PRESENCE_RUNNING)", aria_scan)
aria_unknown = aria_run.index("if (process_state != PROCESS_PRESENCE_ABSENT)", aria_running)
aria_link = aria_run.index("storage_media_link_publish(", aria_unknown)
aria_launch = aria_run.index('launch_status = eval("/usr/bin/aria.sh", "start")', aria_link)
require(aria_support_check < aria_support_error < aria_support_return < aria_absent <
        aria_scan < aria_running < aria_unknown < aria_link < aria_launch and
        "if (!is_aria_support())" not in aria_run,
        "Aria startup must preflight optional binary before strict identity and launch")
aria_stop = body(storage, "stop_aria_locked(void)")
aria_stop_compact = "".join(aria_stop.split())
require("is_aria_support()" not in aria_stop_compact and
        "process_state=is_aria_run();" in aria_stop_compact and
        "process_state==PROCESS_PRESENCE_ABSENT" in aria_stop_compact and
        "process_state!=PROCESS_PRESENCE_RUNNING" in aria_stop_compact and
        'command_status=eval("/usr/bin/aria.sh","stop");' in aria_stop_compact and
        "storage_service_stop_complete(command_status,final_state)" in aria_stop_compact and
        "kill_services(" not in aria_stop_compact,
        "Aria stop must preserve tri-state preflight and delegate to its strict shell controller")

for marker in ("test_missing_executable_is_unsupported",
               "test_inspection_error_is_propagated",
               "test_errno_less_failure_becomes_eio",
               "test_invalid_availability_is_rejected"):
    require(marker in storage_daemon_support_test and marker + "();" in storage_daemon_support_test,
            "storage-daemon support regression missing " + marker)
require("storage_daemon_support_policy(" in storage_daemon_support_test and
        "test_present_executable_is_supported();" in storage_daemon_support_test,
        "storage-daemon support policy test must cover supported executables")
for path in ("trunk/user/rc/src/storage_daemon_support_policy.h",
             "trunk/user/rc/src/tests/storage_daemon_support_policy.c"):
    require(push_filters.count(path) == 1 and pull_filters.count(path) == 1,
            "storage workflow must watch checked storage-daemon policy/test on push and PR: " + path)
require("Compile and run checked storage-daemon binary support regression" in storage_workflow and
        "ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 /tmp/storage-daemon-support-policy" in storage_workflow,
        "storage workflow must compile and run checked storage-daemon support tests")

# Privileged config-file path walks must reject parent traversal components
# before calling openat(), while preserving safe "." normalization and
# O_NOFOLLOW rejection of symbolic-link parents.
config_sync_header = read("trunk/user/rc/src/config_file_sync.h")
config_sync_test = read("trunk/user/rc/src/tests/config_file_sync_parent_path.c")
parent_guard = config_sync_header.index('if (strcmp(component, "..") == 0)')
parent_openat = config_sync_header.index("next_fd = config_file_openat_with_retry(", parent_guard)
require(parent_guard < parent_openat,
        "config-file path walker must reject '..' before retrying openat()")
require("directory_fd = config_file_open_with_retry(" in config_sync_header and
        "next_fd = config_file_openat_with_retry(" in config_sync_header and
        "fd = config_file_openat_with_retry(" in config_sync_header and
        "CONFIG_FILE_SYNC_OPEN(path, flags)" in config_sync_header and
        "CONFIG_FILE_SYNC_OPENAT(directory_fd, path, flags, mode)" in config_sync_header,
        "config-file directory and staged-file opens must use bounded EINTR retry wrappers")
for marker in ("test_parent_directory_opens_retry_eintr",
               "test_parent_directory_open_retry_budget_is_bounded",
               "test_staged_openat_retries_eintr_with_private_mode",
               "CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U",
               "#define CONFIG_FILE_SYNC_OPENAT config_sync_test_openat"):
    require(marker in config_sync_test,
            "config-file EINTR retry regression missing " + marker)
for token in (
    "test_normalized_safe_parent_components",
    "test_intermediate_parent_components_are_rejected",
    "test_symlink_parents_remain_rejected",
    'expect_parent_traversal_rejected("../etc/exports")',
    "assert(errno == EINVAL)",
    "Config-file sync parent path safety regression: PASS",
):
    require(token in config_sync_test,
            "config-file parent path regression missing " + token)
for path in (
    "trunk/user/rc/src/config_file_sync.h",
    "trunk/user/rc/src/tests/config_file_sync_parent_path.c",
):
    require(storage_workflow.count(path) >= 2,
            "storage workflow must watch config-file path regression in push and PR filters: " + path)
require(
    "tests/config_file_sync_parent_path.c" in storage_workflow and
    "ASAN_OPTIONS=detect_leaks=1:abort_on_error=1" in storage_workflow and
    "/tmp/config-file-sync-parent-path" in storage_workflow,
    "storage workflow must execute config-file parent path sanitizer regression",
)



require("storage_safe_remove_snapshot_transfer_allowed(" in policy and
        "storage_safe_remove_snapshot_transfer_allowed(1, 1)" in storage_start_test,
        "partial storage eject snapshot-transfer phase must have a policy regression")

# Firmware-preparation storage rollback is reversible after both complete
# ejects and partial/unknown eject attempts. Restore only current storage nodes
# through their normal ADD handlers; avoid unrelated mdev coldplug actions.
storage_restore_policy = read("trunk/user/rc/src/storage_hotplug_restore_policy.h")
storage_restore_test = read("trunk/user/rc/src/tests/storage_hotplug_restore_policy.c")
storage_notify_policy = read("trunk/user/rc/src/storage_hotplug_notify_policy.h")
storage_notify_test = read("trunk/user/rc/src/tests/storage_hotplug_notify_policy.c")
restore_one_device = body(hotplug_stor, "storage_hotplug_restore_one_device(")
restore_one_compact = "".join(restore_one_device.split())
restore_inventory_disk = body(hotplug_stor, "storage_hotplug_restore_inventory_disk(")
restore_partition_present = body(hotplug_stor, "storage_hotplug_restore_partition_is_present(")
restore_current_active = body(hotplug_stor, "storage_hotplug_current_device_is_active(")
restore_inventory = body(hotplug_stor, "restore_storage_devices_after_firmware_update_abort(")
restore_wrapper = body(rc, "firmware_update_restore_storage_devices(void *storage_snapshot)")
flash_update = body(rc, "flash_firmware(void)")
restore_post_add_active = restore_one_device.rindex("storage_hotplug_current_device_is_active(")
restore_post_add_status = restore_one_device.index("storage_hotplug_restore_attempt_status(")
restore_mdev = max(restore_one_device.index("mdev_mmc_main(3, argv)"),
                   restore_one_device.index("mdev_sd_main(3, argv)"))
require("storage_hotplug_restore_attempt_status(" in restore_one_device and
        "storage_hotplug_snapshot_device_was_swap(" not in restore_one_device and
        "storage_hotplug_current_device_is_swapon(" not in hotplug_stor and
        "storage_hotplug_current_device_is_active(restore_context->snapshot_disk,device_name)" in restore_one_compact and
        "storage_hotplug_restore_target_needed(" in restore_one_device and
        restore_one_device.index("storage_hotplug_restore_target_needed(") <
            restore_one_device.index("mdev_mmc_main(3, argv)") and
        restore_one_device.index("storage_hotplug_restore_target_needed(") <
            restore_one_device.index("mdev_sd_main(3, argv)") and
        "if (errno == ENODEV)" in restore_one_device and
        restore_mdev < restore_post_add_active < restore_post_add_status and
        "storage_hotplug_partition_was_active(" in restore_current_active,
        "firmware restore must confirm target state after every ADD and preserve only real operation/inventory errors")

require(
    "storage_hotplug_restore_snapshot_partitions_present(" in restore_inventory_disk and
    "storage_hotplug_restore_snapshot_partitions_present(" in storage_restore_policy and
    "test_restore_requires_all_snapshot_active_partitions_in_current_inventory();" in storage_restore_test,
    "firmware rollback must reject a matched disk with missing snapshot-active child partitions",
)
require(
    "disk_found = 1;" in restore_current_active and
    "errno = disk_found ? EIO : ENODEV;" in restore_current_active,
    "a missing child on a still-present disk must not be mistaken for a physically removed disk",
)
require("storage_hotplug_restore_disk_devices(" in restore_inventory_disk and
        "snapshot_disk->partitions" in restore_inventory_disk and
        "disk->partitions" in restore_partition_present and
        "snapshot_disks" in restore_inventory_disk and
        "storage_hotplug_find_snapshot_disk(" in restore_inventory_disk and
        "snapshot_disk_identity_status(" in hotplug_stor and
        "snapshot_identity.vendor = snapshot_disk->vendor;" in hotplug_stor and
        "current_identity.model = current_disk->model;" in hotplug_stor and
        "storage_hotplug_partition_was_active(" in hotplug_stor and
        "partition->mount_point, partition->swapon" in hotplug_stor,
        "firmware rollback must restore only devices mounted or swapped before eject")
require(
    "storage_hotplug_snapshot_disk_identity_status(" in storage_restore_policy and
    "test_snapshot_disk_identity_requires_same_device_and_model();" in storage_restore_test and
    "test_snapshot_disk_identity_fails_closed_without_metadata();" in storage_restore_test,
    "firmware rollback must reject same-slot replacement disks and incomplete snapshot identity",
)

require(
    "char *identity;" in disk_header and
    "free(follow_disk->identity);" in libdisk and
    "get_disk_stable_identity(dev_name, dev_type," in libdisk and
    "get_usb_serial(usb_port, buf, (int)buf_size)" in libdisk and
    libdisk.index("for (; *attribute; ++attribute)") <
        libdisk.index("get_usb_port_by_device(dev_name, usb_port, sizeof(usb_port))") and
    'mmc_attributes[] = { "cid", "serial", "wwid", NULL }' in libdisk and
    "follow_disk_info->identity = strdup(identity_buf);" in libdisk and
    hotplug_stor.count("snapshot_identity.identity = snapshot_disk->identity;") == 2 and
    hotplug_stor.count("current_identity.identity = current_disk->identity;") == 2 and
    "test_snapshot_disk_identity_rejects_replacement_serial();" in storage_restore_test,
    "firmware rollback must compare USB serial/CID/WWID to reject identical replacement media",
)
require(
    "storage_hotplug_restore_target_needed(" in storage_restore_policy and
    "test_restore_target_needed_skips_targets_that_survived_partial_eject();" in storage_restore_test,
    "partial firmware rollback must skip targets which remain mounted/swapped",
)
require("storage_hotplug_restore_confirmed_add_status(" in storage_restore_policy and
        "test_successful_add_requires_current_active_target_confirmation();" in storage_restore_test and
        "test_partitioned_whole_disk_add_noop_fails_closed_after_partition_restore();" in storage_restore_test and
        "storage_hotplug_restore_confirmed_add_status(0)" in storage_restore_test,
        "whole-disk ADD no-op with child partitions must fail closed after still attempting every child restore")

require("read_disk_data_checked(&disks_info)" in restore_inventory and
        "storage_hotplug_restore_inventory_disk(disk, snapshot_disks)" in restore_inventory and
        "free_disk_data(disks_info)" in restore_inventory,
        "firmware rollback must use and release a complete checked storage inventory")
restore_notify = restore_inventory.index("storage_hotplug_notify_after_restore(")
restore_inventory_release = restore_inventory.index("free_disk_data(disks_info);", restore_inventory.index("for (disk = disks_info;"))
require(restore_inventory_release < restore_notify and
        '"on_hotplug_mass_storage"' in restore_inventory[restore_notify:] and
        "storage_hotplug_queue_restore_start" in restore_inventory[restore_notify:] and
        "if (result == 0 && status != 0)" in restore_inventory[restore_notify:],
        "successful firmware storage rollback must queue PID 1 app startup even when no mdev ADD was needed")
require("storage_hotplug_notify_after_restore(" in storage_notify_policy and
        "test_failed_restore_does_not_queue_storage_start_event();" in storage_notify_test and
        "test_successful_restore_queues_storage_start_event_without_add();" in storage_notify_test,
        "firmware rollback storage-start notification policy must cover success and failed-restore gating")
require('"add"' in restore_one_device and
        "mdev_sd_main(3, argv)" in restore_one_device and
        "mdev_mmc_main(3, argv)" in restore_one_device and
        '"-s"' not in restore_one_device,
        "firmware rollback must replay only storage ADD handlers, not a broad mdev coldplug scan")
require("storage_operation_lock_acquire(file_lock)" in body(hotplug_stor, "mdev_sd_main(int argc, char **argv)") and
        "storage_operation_lock_acquire(file_lock)" in body(hotplug_stor, "mdev_mmc_main(int argc, char **argv)"),
        "storage ADD replay must delegate mount serialization to normal per-device handlers")
require("restore_storage_devices_after_firmware_update_abort(" in restore_wrapper and
        "storage_snapshot" in restore_wrapper and
        "free_disk_data((disk_info_t *)storage_snapshot)" in restore_wrapper and
        "errno = saved_errno;" in restore_wrapper,
        "storage rollback must consume the pre-eject snapshot and preserve the original failure errno")
eject_start = flash_update.index("if (safe_remove_all_stor_devices_with_snapshot(0, &storage_eject_complete, &snapshot) != 0)")
require("read_disk_data_checked(&snapshot)" not in flash_update and
        "storage_snapshot = snapshot;" in flash_update and
        "int storage_eject_complete = 0;" in flash_update,
        "firmware preparation must obtain its pre-eject snapshot atomically inside the locked eject operation")
eject_failure_end = flash_update.index("#endif", eject_start)
post_eject_abort = flash_update[eject_failure_end + len("#endif"):]
eject_failure = flash_update[eject_start:eject_failure_end]
storage_eject = body(storage, "safe_remove_all_stor_devices_with_snapshot(int do_spindown, int *eject_complete,")
stop_failure = storage_eject.index("if (stop_status != 0)")
services_stopped = storage_eject.index("storage_apps_stopped = 1;")
eject_attempted = storage_eject.index("storage_eject_attempted = 1;")
per_disk_unmount = storage_eject.index("umount_stor_path(disks_info, 0, NULL, do_spindown)")
snapshot_transfer = storage_eject.index("storage_safe_remove_snapshot_transfer_allowed(")
require(re.search(r"\bint\s+storage_apps_stopped\s*=\s*0\s*,\s*storage_eject_attempted\s*=\s*0\s*;", storage_eject) and
        stop_failure < services_stopped < eject_attempted < per_disk_unmount < snapshot_transfer and
        "storage_safe_remove_snapshot_transfer_allowed(storage_apps_stopped,storage_eject_attempted)" in
            "".join(storage_eject.split()),
        "pre-eject inventory must be returned after any unmount attempt, including partial failure, but not before service stop")
require(eject_failure.count("firmware_update_restore_storage_devices(snapshot);") == 1 and
        "if (snapshot)" in eject_failure and
        "if (storage_eject_complete)" in eject_failure and
        "storage eject was partial/unknown; restoring previously active storage targets" in eject_failure and
        "snapshot = NULL;" in eject_failure,
        "firmware preparation must restore and consume the pre-eject snapshot after both complete and partial eject failures")
require(post_eject_abort.count("firmware_update_restore_storage_devices(storage_snapshot);") ==
        post_eject_abort.count("return -1;") and
        post_eject_abort.count("return -1;") == 5,
        "every post-eject firmware-update abort must replay storage ADD handlers exactly once")
for token in (
    "test_unpartitioned_disk_uses_whole_device_node",
    "test_previously_inactive_disk_is_not_mounted_on_abort",
    "test_partition_activity_requires_mount_or_swap_snapshot",
    "test_add_status_uses_confirmed_mount_or_swap_state",
    "test_partitioned_disk_restores_each_partition_only",
    "test_whole_device_and_partitions_are_restored_when_all_were_active",
    "test_all_restore_targets_are_attempted_and_first_error_is_preserved",
    "test_invalid_partition_is_rejected_without_skipping_later_devices",
    "test_invalid_arguments_fail_closed",
):
    require(token in storage_restore_test and token + "();" in storage_restore_test,
            "firmware-abort storage restore policy regression missing " + token)
for path in (
    "trunk/user/rc/src/storage_hotplug_restore_policy.h",
    "trunk/user/rc/src/tests/storage_hotplug_restore_policy.c",
):
    require(push_filters.count(path) == 1 and pull_filters.count(path) == 1,
            "storage workflow must watch firmware-abort restore policy/test on push and PR: " + path)
require("Compile and run storage hotplug firmware-abort restore policy regression" in storage_workflow and
        "ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 /tmp/storage-hotplug-restore-policy" in storage_workflow,
        "storage workflow must compile and run firmware-abort storage restore policy regression")
