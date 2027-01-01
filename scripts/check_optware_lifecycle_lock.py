#!/usr/bin/env python3
"""Source contracts for the pre-provisioned Optware lifecycle lock."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC_COMMON = ROOT / "trunk/user/rc/src/common_ex.c"
RC_STORAGE = ROOT / "trunk/user/rc/src/services_stor.c"
REVOKE_POLICY = ROOT / "trunk/user/rc/src/storage_optware_revoke_policy.h"
REVOKE_TEST = ROOT / "trunk/user/rc/src/tests/storage_optware_revoke_policy.c"
REVOKE_CALLER = ROOT / "trunk/user/optware/opt-revoke.sh"
OPTWARE_MAKEFILE = ROOT / "trunk/user/optware/Makefile"
RC_SERVICES = ROOT / "trunk/user/rc/src/services.c"
RC_HEADER = ROOT / "trunk/user/rc/src/rc.h"
OPTWARE_POLICY = ROOT / "trunk/user/rc/src/storage_optware_start_policy.h"
OPTWARE_POLICY_TEST = ROOT / "trunk/user/rc/src/tests/storage_optware_start_policy.c"
HELPER = ROOT / "trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh"
BUSYBOX_CONFIG = ROOT / "trunk/configs/boards/busybox.config"
DEV_INIT = ROOT / "trunk/user/scripts/files/sbin/dev_init.sh"
DEV_INIT_CHECK = ROOT / "scripts/check_dev_init_boot.py"
LOCK_TEST = ROOT / "trunk/user/scripts/tests/optware_lifecycle_lock.sh"
CONTROLLER_TEST = ROOT / "trunk/user/scripts/tests/optware_daemon_controller_lock.sh"
START_TEST = ROOT / "trunk/user/scripts/tests/optware_lifecycle_startup.sh"
STOP_TEST = ROOT / "trunk/user/scripts/tests/optware_lifecycle_teardown.sh"
START_CALLER = ROOT / "trunk/user/optware/opt-start.sh"
MOUNT_CALLER = ROOT / "trunk/user/optware/opt-mount.sh"
STOP_CALLER = ROOT / "trunk/user/optware/opt-umount.sh"
PROCESS_LIB = ROOT / "trunk/user/shared/scripts/process_lifecycle.sh"
PROCESS_TEST = ROOT / "trunk/user/shared/tests/process_lifecycle.sh"
WORKFLOW = ROOT / ".github/workflows/process-lifecycle-regression.yml"


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(message)


helper = HELPER.read_text()
busybox_config = BUSYBOX_CONFIG.read_text()
rc_common = RC_COMMON.read_text()
rc_storage = RC_STORAGE.read_text()
rc_services = RC_SERVICES.read_text()
rc_header = RC_HEADER.read_text()
optware_policy = OPTWARE_POLICY.read_text()
optware_policy_test = OPTWARE_POLICY_TEST.read_text()
dev_init = DEV_INIT.read_text()
dev_check = DEV_INIT_CHECK.read_text()
lock_test = LOCK_TEST.read_text()
controller_test = CONTROLLER_TEST.read_text()
start_test = START_TEST.read_text()
stop_test = STOP_TEST.read_text()
start_caller = START_CALLER.read_text()
mount_caller = MOUNT_CALLER.read_text()
stop_caller = STOP_CALLER.read_text()
start_mount_state_probe = start_caller.index(
    'if optware_mount_state=$(optware_lifecycle_mount_state "/opt" "/proc/mounts"); then'
)
start_mount_state_case = start_caller.index('case "$optware_mount_state" in')
start_mounted_gate = start_caller.index("mounted)", start_mount_state_case)
start_absent_gate = start_caller.index("absent)", start_mount_state_case)
start_unknown_gate = start_caller.index("*)", start_mount_state_case)
start_mount_state_error = start_caller.index(
    'cannot read a complete /proc/mounts inventory (status=$mount_state_status); refusing startup'
)
require("mountpoint -q /opt" not in start_caller and
        start_mount_state_probe < start_mount_state_case < start_mounted_gate <
        start_absent_gate < start_unknown_gate and
        start_mount_state_error < start_caller.index('logger -t "${self_name}" "call /opt/etc/init.d"') and
        'mount_state_status=$?' in start_caller and
        'exit 1' in start_caller[start_mount_state_error:start_caller.index('logger -t "${self_name}" "call /opt/etc/init.d"')],
        "Optware startup must run hooks only for a verified mounted /opt and reject UNKNOWN inventory")

bind_mount_state_probe = mount_caller.index(
    'if optware_mount_state=$(optware_lifecycle_mount_state "/opt" "/proc/mounts"); then'
)
bind_mount_state_case = mount_caller.index('case "$optware_mount_state" in')
bind_mounted_gate = mount_caller.index("mounted)", bind_mount_state_case)
bind_absent_gate = mount_caller.index("absent)", bind_mount_state_case)
bind_unknown_gate = mount_caller.index("*)", bind_mount_state_case)
bind_mount_state_error = mount_caller.index(
    'cannot read a complete /proc/mounts inventory (status=$mount_state_status); refusing bind mount'
)
bind_mount_call = mount_caller.index('mount -o bind "$2/opt" /opt')
require("mountpoint -q /opt" not in mount_caller and
        bind_mount_state_probe < bind_mount_state_case < bind_mounted_gate <
        bind_absent_gate < bind_unknown_gate < bind_mount_call and
        bind_mount_state_error < bind_mount_call and
        'mount_state_status=$?' in mount_caller and
        'exit 1' in mount_caller[bind_mount_state_error:bind_mount_call],
        "Optware bind startup must treat UNKNOWN mount inventory as fatal and bind only after explicit absence")

mount_state_probe = stop_caller.index(
    'if optware_mount_state=$(optware_lifecycle_mount_state /opt /proc/mounts); then'
)
mount_state_error = stop_caller.index(
    'cannot read a complete /proc/mounts inventory (status=$mount_state_status); refusing teardown'
)
mount_state_case = stop_caller.index('case "$optware_mount_state" in')
mount_state_absent = stop_caller.index("absent)", mount_state_case)
mount_state_mounted = stop_caller.index("mounted)", mount_state_case)
mount_state_unexpected = stop_caller.index("*)", mount_state_case)
require("mountpoint -q /opt" not in stop_caller and
        mount_state_probe < mount_state_error < mount_state_case <
        mount_state_absent < mount_state_mounted < mount_state_unexpected and
        'mount_state_status=$?' in stop_caller and
        "optware_lifecycle_lock_release" in stop_caller[mount_state_error:mount_state_case] and
        'exit 1' in stop_caller[mount_state_error:mount_state_case],
        "Optware teardown must reject UNKNOWN mount inventories instead of treating mountpoint command errors as an absent /opt")
checked_runner_start = helper.index("optware_lifecycle_run_services_checked()")
checked_runner_end = helper.index(chr(10) + "}", checked_runner_start)
checked_runner = helper[checked_runner_start:checked_runner_end]
require("if [ -d /opt/etc/init.d ]" not in stop_caller and
        "if [ -d /opt/etc/init.d ] ; then" not in stop_caller and
        "if ! optware_lifecycle_run_services_checked /opt /opt/etc/init.d stop; then" in stop_caller and
        "optware_lifecycle_validate_opt_path" in checked_runner and
        '[ ! -d "$_optware_checked_path" ]' in checked_runner and
        '[ ! -r "$_optware_checked_path" ]' in checked_runner and
        '[ ! -x "$_optware_checked_path" ]' in checked_runner,
        "Optware teardown must revalidate and require an accessible init.d directory before stop hooks")

resolver_start = helper.index("optware_lifecycle_resolve_service_hook()")
resolver_end = helper.index(chr(10) + "}", resolver_start)
resolver_body = helper[resolver_start:resolver_end]
run_service_start = helper.index("optware_lifecycle_run_service()")
run_service_end = helper.index(chr(10) + "}", run_service_start)
run_service_body = helper[run_service_start:run_service_end]
start_services_start = helper.index("optware_lifecycle_start_services()")
start_services_end = helper.index(chr(10) + "}", start_services_start)
start_services_body = helper[start_services_start:start_services_end]
stop_services_start = helper.index("optware_lifecycle_stop_services()")
stop_services_end = helper.index(chr(10) + "}", stop_services_start)
stop_services_body = helper[stop_services_start:stop_services_end]
require("readlink -f -n" in resolver_body and
        'case "$_optware_hook_resolved" in' in resolver_body and
        '"$_optware_hook_root"/*)' in resolver_body and
        'optware_lifecycle_resolved_service_hook=$_optware_hook_resolved' in resolver_body and
        'optware_lifecycle_resolve_service_hook "$_optware_service_root" "$1"' in run_service_body and
        '"$_optware_service_exec" "$2"' in run_service_body and
        'optware_lifecycle_run_service "$_optware_service" start "$_optware_service_root"' in start_services_body and
        'optware_lifecycle_run_service "$_optware_rollback_service" stop "$_optware_service_root"' in start_services_body and
        'optware_lifecycle_run_service "$_optware_service" stop "$_optware_service_root"' in stop_services_body and
        'start) optware_lifecycle_start_services "$_optware_checked_path" "$_optware_checked_root" ;;' in checked_runner and
        'stop) optware_lifecycle_stop_services "$_optware_checked_path" "$_optware_checked_root" ;;' in checked_runner and
        "CONFIG_FEATURE_READLINK_FOLLOW=y" in busybox_config and
        "Optware service hooks accept in-tree symlinks and reject external targets: PASS" in start_test,
        "Optware service hooks must resolve symlinks inside the mounted tree and reject external targets")

resolver_signature = "optware_lifecycle_resolve_service_hook()" + chr(10) + "{"
runner_signature = "optware_lifecycle_run_service()" + chr(10) + "{"
require(helper.count(resolver_signature) == 1 and
        helper.count(runner_signature) == 1 and
        helper.index(resolver_signature) < helper.index(runner_signature),
        "Optware hook resolver must be a standalone function declared before the runner")
aria2_service = (ROOT / "trunk/user/optware/K95aria2").read_text()
transmission_service = (ROOT / "trunk/user/optware/K95transmission").read_text()
aria_controller = (ROOT / "trunk/user/aria2/aria.sh").read_text()
transmission_controller = (ROOT / "trunk/user/transmission/transmission.sh").read_text()
daemon_stop_test = (ROOT / "trunk/user/optware/tests/daemon_stop_status.sh").read_text()
process_lib = PROCESS_LIB.read_text()
process_test = PROCESS_TEST.read_text()
workflow = WORKFLOW.read_text()

for service_source, process_name, term_wait in (
    (aria2_service, "aria2c", "10"),
    (transmission_service, "transmission-daemon", "20"),
):
    stop_start = service_source.index("func_stop()")
    stop_end = service_source.index(chr(10) + "}", stop_start)
    stop_body = service_source[stop_start:stop_end]
    require(". /usr/lib/process_lifecycle.sh; then" in stop_body,
            "Optware daemon stop must load the shared identity-bound lifecycle helper")
    require('pl_stop_named ' + process_name + ' ' + term_wait + ' 2' in stop_body,
            "Optware daemon stop must target its complete process name with bounded waits")
    for forbidden in ("killall", "kill -9", "pidof "):
        require(forbidden not in stop_body,
                "Optware daemon stop must not use unchecked name-wide/quoted-PID signaling: " + forbidden)
    require('return "$pl_stop_status"' in stop_body and "pl_stop_status=$?" in stop_body,
            "Optware daemon stop must preserve ABSENT/UNKNOWN helper results")

    reload_start = service_source.index("func_reload()")
    reload_end = service_source.index(chr(10) + "}", reload_start)
    reload_body = service_source[reload_start:reload_end]
    require(". /usr/lib/process_lifecycle.sh; then" in reload_body,
            "Optware daemon reload must load the shared identity-bound lifecycle helper")
    require("pl_reload_named " + process_name in reload_body,
            "Optware daemon reload must use the exact executable process identity")
    for forbidden in ("kill -1", "pidof ", "killall"):
        require(forbidden not in reload_body,
                "Optware daemon reload must not use unchecked name-wide signaling: " + forbidden)
    require("pl_reload_status=$?" in reload_body and
            'return "$pl_reload_status"' in reload_body,
            "Optware daemon reload must preserve ABSENT/UNKNOWN helper results")
    start_start = service_source.index("func_start()")
    start_end = service_source.index(chr(10) + "}", start_start)
    start_body = service_source[start_start:start_end]
    require(". /usr/lib/process_lifecycle.sh; then" in start_body and
            "pl_process_state " + process_name in start_body,
            "Optware daemon start must use the shared tri-state process inventory")
    require("pidof " not in start_body,
            "Optware daemon start must not conflate pidof scan failure with absence")
    require("pl_start_state=$?" in start_body and
            'return "$pl_start_state"' in start_body,
            "Optware daemon start must preserve UNKNOWN process-inventory status")
    require(start_body.index("pl_process_state " + process_name) <
            start_body.index("# first, try to find download directory"),
            "Optware daemon must establish process absence before storage side effects")
    require('if [ -z "${DIR_DL}" ] && [ -n "${DIR_OK}" ]; then' in start_body,
            "Optware daemon must never fall back to a root-filesystem download path without a mounted disk")
    require('awk -v mountpoint="${disk_path}"' in start_body and
            '$2 == mountpoint { found = 1; exit } END { exit !found }' in start_body and
            'grep -q ${disk_path} /proc/mounts' not in start_body,
            "Optware daemon must match the exact /proc/mounts mountpoint field")
    require('pl_wait_started "$SVC_PROCESS" 1 5 1' in start_body,
            "Optware daemon start must require bounded post-launch process readiness")
    require('pl_lifecycle_lock_acquire "optware-$SVC_PROCESS"' in service_source and
            'pl_lifecycle_lock_release' in service_source,
            "Optware daemon dispatcher must serialize every lifecycle action with a per-daemon lock")
    dispatcher_start = service_source.index('case "$1" in')
    dispatcher_body = service_source[dispatcher_start:]
    for action in ("start", "stop", "reload", "restart"):
        require("run_with_lifecycle_lock " + action in dispatcher_body,
                "Optware daemon " + action + " must enter the shared lifecycle lock")
    require("8>&-" in start_body,
            "Optware daemon launcher must not inherit the lifecycle lock descriptor")
require('"$pl_identity_dir/cmdline"' in process_lib and
        "hexdump -v -e" in process_lib and
        'pl_identity_argv0_hex=${pl_identity_cmdline_hex%%00*}' in process_lib and
        'pl_identity_argv0_basename_hex' in process_lib and
        'pl_identity_argv0_basename_hex" != "$pl_identity_name_hex"' in process_lib and
        'pl_identity_argv1_hex=${pl_identity_after_argv0%%00*}' in process_lib and
        'pl_identity_argv1_basename_hex' in process_lib and
        'pl_identity_argv1_basename_hex" = "$pl_identity_name_hex"' in process_lib and
        'case "$pl_identity_cmdline_hex" in\n                *00) ;;' in process_lib and
        'length(expected_name) > 15' in process_lib and
        'comm == substr(expected_name, 1, 15)' in process_lib and
        "sed -n" not in process_lib and
        'match_mode = "argv0"' in process_lib and
'pl_identity_verified_start=$(pl_process_stat_identity' in process_lib and
'"$pl_identity_verified_start" = "$pl_identity_start"' in process_lib and
'pl_identity_verified_cmdline_hex=$(hexdump -v -e' in process_lib and
'pl_identity_verified_cmdline_hex" = "$pl_identity_cmdline_hex"' in process_lib and
'pl_identity_verified_start_after_cmdline=$(pl_process_stat_identity' in process_lib and
'pl_identity_verified_start_after_cmdline" = "$pl_identity_start"' in process_lib,
        "shared process lifecycle helper must verify exact NUL-delimited argv[0]/argv[1] bytes for truncated comm names")
require('newline-suffixed argv[0] was accepted as the daemon' in process_test and
        'long executable names require exact NUL-delimited argv[0] identity: PASS' in process_test and
        'long script argv[1] identity remains fenced by truncated comm: PASS' in process_test and
'PID reuse during cmdline sampling remains UNKNOWN and cannot signal: PASS' in process_test and
        'execve during cmdline sampling remains UNKNOWN and cannot signal: PASS' in process_test,
        "shared process lifecycle regression must reject argv[0] spoofing and verify exact argv[1] script identity")
require("transmission-daemon" in daemon_stop_test and
        'for expected_status in 1 2' in daemon_stop_test and
        '"$actual_status" -eq "$expected_status"' in daemon_stop_test,
        "Optware daemon stop regression must preserve both nonzero helper statuses")
require('PL_TEST_MOUNT_ENTRY="$tmp/media/AiDisk_a10"' in daemon_stop_test and
        'accepted a longer AiDisk mountpoint prefix' in daemon_stop_test,
        "Optware daemon storage regression must reject mountpoint prefix matches after fixture path rewriting")

daemon_reload_test = (ROOT / "trunk/user/optware/tests/daemon_reload_status.sh").read_text()
require("identity-bound reload counts accepted HUP delivery: PASS" in process_test and
        "multi-instance reload requires at least one accepted original PID: PASS" in process_test and
        "PL_HUP_BEHAVIOR=fail-live" in process_test and
        "PL_HUP_BEHAVIOR=gone" in process_test and
        "PL_HUP_BEHAVIOR=reused" in process_test,
        "shared lifecycle regression must cover accepted, vanished, reused and UNKNOWN HUP results")
require("pl_reload_named" in process_lib and
        'case "$1" in TERM|KILL|HUP)' in process_lib and
        "pl_signal_delivered=$((pl_signal_delivered + 1))" in process_lib,
        "shared lifecycle helper must whitelist HUP and count accepted PID-scoped deliveries")
require("pl_reload_named" in daemon_reload_test and
        '"0:0" "1:1" "2:2"' in daemon_reload_test and
        "Optware daemon reload hooks propagate identity-bound HUP delivery results: PASS" in daemon_reload_test,
        "Optware reload hook regression must assert success, ABSENT and UNKNOWN propagation")

validation_start = helper.index("_optware_lifecycle_lock_validate()")
validation_end = helper.index("\n}\n\n_optware_lifecycle_lock_open()", validation_start)
validation_policy = helper[validation_start:validation_end]
open_start = helper.index("_optware_lifecycle_lock_open()")
open_end = helper.index("\n}\n\noptware_lifecycle_lock_acquire()", open_start)
open_policy = helper[open_start:open_end]

require("optware_lock_file=" + chr(36) + "{1:-/tmp/optware-lifecycle.lock}" in validation_policy,
        "Optware default lock must live in sticky /tmp")
require('case "$optware_lock_file" in\n\t/*)' in validation_policy,
        "Optware lock path must be absolute")
for token in (
    '[ -L "$optware_lock_dir" ]',
    '[ ! -d "$optware_lock_dir" ]',
    '[ -L "$optware_lock_file" ]',
    '[ ! -f "$optware_lock_file" ]',
    'id -u',
    'stat -c %u "$optware_lock_dir"',
    'stat -c %a "$optware_lock_dir"',
    'optware_lock_dir_mode_value & 0022',
    'optware_lock_dir_mode_value & 01000',
    'stat -c %u "$optware_lock_file"',
    'stat -c %h "$optware_lock_file"',
    'stat -c %a "$optware_lock_file"',
    '[ "$optware_lock_links" != 1 ]',
    '[ "$optware_lock_mode" != 600 ]',
):
    require(token in validation_policy, "missing Optware lock safety check: " + token)
require('exec 9>>"$optware_lock_file"' in open_policy,
        "Optware lock opener must open the validated pre-provisioned inode")
lock_open_policy = validation_policy + "\n" + open_policy
require(': >> "$optware_lock_file"' not in lock_open_policy and
        ': > "$optware_lock_file"' not in lock_open_policy and
        'chmod "$optware_lock_file"' not in lock_open_policy and
        'chown "$optware_lock_file"' not in lock_open_policy,
        "Optware lock validation/open helpers must not create or mutate the shared lock")
require('_optware_lifecycle_lock_open "$1"' in helper and
        'flock 9' in helper and 'flock -n 9' in helper,
        "blocking start and nonblocking teardown must share one checked lock opener")

tmp_setup = dev_init.index("required_dir 1777 /tmp || exit 1")
optware_setup = dev_init.index(
    "required_lock_file /tmp/optware-lifecycle.lock || exit 1")
mdev_scan = dev_init.index("mdev -s || exit 1")
require(tmp_setup < optware_setup < mdev_scan,
        "dev_init must pre-create Optware's private lock in sticky /tmp before mdev")

for label, content in (
    ("lock", lock_test),
    ("startup", start_test),
    ("teardown", stop_test),
):
    require('umask 077; : > "$' in content,
            label + " test must provision an owner-only lock fixture")
require('optware_lifecycle_lock_acquire "$lock_file"' in lock_test,
        "lock regression must exercise blocking acquisition")
for marker in (
    "Optware lifecycle lock followed a symbolic link",
    "Optware lifecycle lock accepted a multiply-linked inode",
    "Optware lifecycle lock accepted a non-private file mode",
    "Optware lifecycle lock implicitly created a missing file",
    "Optware lifecycle lock accepted a writable non-sticky directory",
):
    require(marker in lock_test, "missing Optware lock regression: " + marker)

require('. /sbin/optware_lifecycle_lock.sh || exit 1' in start_caller and
        'optware_lifecycle_lock_acquire' in start_caller,
        "Optware boot startup must use the checked blocking lock")
require('optware_lifecycle_read_enable_mode()' in helper and
        'nvram get_checked optw_enable' in helper and
        'return "$_optware_enable_status"' in helper,
        "Optware selector reads must distinguish missing keys from backend failures")
require(start_caller.count('optware_lifecycle_read_enable_mode') == 2 and
        'nvram get optw_enable' not in start_caller,
        "both Optware startup selector reads must use checked NVRAM access")
require('Optware startup distinguishes missing selector from NVRAM backend failure: PASS' in start_test,
        "missing checked Optware selector regression")
mount_start_helper = helper[helper.index('optware_lifecycle_request_mount_start()'):helper.index('optware_lifecycle_read_enable_mode()')]
require('nvram settmp usb_opt_start=1' in mount_start_helper and
        'return 0' not in mount_start_helper,
        "Optware mount-start notification helper must preserve the NVRAM setter result")
require('optware_lifecycle_request_mount_start' in mount_caller and
        'nvram settmp usb_opt_start=1' not in mount_caller,
        "removable-storage mount must fail when startup notification cannot be persisted")
require('optware_lifecycle_check_opt_source()' in helper and
        '[ ! -L "$1" ] || return 3' in helper,
        "Optware bind source helper must reject final-component symlinks")
localtime_helper_start = helper.index("optware_lifecycle_localtime_source_state()")
localtime_save_start = helper.index("optware_lifecycle_save_host_localtime()")
localtime_restore_start = helper.index("optware_lifecycle_restore_host_localtime()")
localtime_helper_end = helper.index("# Distinguish a missing optional /opt directory", localtime_helper_start)
localtime_policy = helper[localtime_helper_start:localtime_helper_end]
localtime_save_helper = helper[localtime_save_start:localtime_restore_start]
localtime_restore_helper = helper[localtime_restore_start:localtime_helper_end]
require('mv -fT "$optware_localtime_path" "$optware_localtime_backup"' in localtime_save_helper and
        '(set -C; : > "$optware_localtime_absent")' in localtime_save_helper and
        'mv -fT "$optware_localtime_backup" "$optware_localtime_path"' in localtime_restore_helper and
        'rm -f "$optware_localtime_absent"' in localtime_restore_helper,
        "Optware localtime backup must preserve existing files/symlinks and prior absence across mount/unmount")
require('[ ! -L "$2" ] || return 2' in localtime_policy and
        'optware_lifecycle_validate_opt_path "$1" "$2" file' in localtime_policy,
        "Optware localtime symlinks must be distinguished from unsafe non-symlink leaves")
localtime_publish_helper_start = helper.index("optware_lifecycle_publish_host_link()")
localtime_publish_helper_end = helper.index(
    "# Return 0 when a regular/legacy-missing localtime leaf may be linked to",
    localtime_publish_helper_start)
localtime_publish_helper = helper[localtime_publish_helper_start:localtime_publish_helper_end]
require('local optware_host_link_stage="${optware_host_link_dest}.optware-link.$$"' in
        localtime_publish_helper and
        'ln -sT "$optware_host_link_target" "$optware_host_link_stage"' in
        localtime_publish_helper and
        'mv -fT "$optware_host_link_stage" "$optware_host_link_dest"' in
        localtime_publish_helper and
        'rm -f "$optware_host_link_stage"' in localtime_publish_helper,
        "Optware host localtime publication must stage beside the destination and rename without following directories")
localtime_recover = mount_caller.index("optware_lifecycle_restore_host_localtime /etc/localtime")
localtime_call = mount_caller.index(
    "if optware_lifecycle_localtime_source_state /opt /opt/etc/localtime; then")
localtime_publish = mount_caller.index(
    "optware_lifecycle_publish_host_link /opt/etc/localtime /etc/localtime",
    localtime_call)
localtime_else = mount_caller.index("\nelse\n", localtime_call)
localtime_end = mount_caller.index("# prepare ssh authorized_keys", localtime_call)
localtime_block = mount_caller[localtime_recover:localtime_end]
localtime_save = mount_caller.index("optware_lifecycle_save_host_localtime /etc/localtime", localtime_call)
require(localtime_recover < localtime_call < localtime_save < localtime_publish < localtime_else < localtime_end and
        "localtime_source_status=$?" in localtime_block and
        '[ "$localtime_source_status" -eq 2 ]' in localtime_block and
        "keeping host localtime unchanged for Optware-managed symlink" in localtime_block and
        "optware_abort_failed_setup" in localtime_block and
        "Optware localtime source preserves managed symlinks and rejects non-regular leaves: PASS" in start_test and
        "Optware host-link publication is atomic and rejects directory races: PASS" in start_test and
        "Optware host-link staging is PID-scoped and ignores stale shared names: PASS" in start_test and
        "Optware host-link publisher rejects a raced staging directory: PASS" in start_test,
        "opt-mount must leave managed timezone symlinks alone and reject unsafe leaves before host publication")
home_publish_start = mount_caller.index("# expand home to opt")
home_publish_end = mount_caller.index("# Entware may intentionally", home_publish_start)
home_publish_block = mount_caller[home_publish_start:home_publish_end]
home_publish_call = "optware_lifecycle_publish_host_link /opt/home/admin /home/admin"
require(home_publish_call in home_publish_block and
        "rm -f /home/admin" not in home_publish_block and
        "ln -sf /opt/home/admin /home/admin" not in home_publish_block and
        home_publish_block.index(home_publish_call) < home_publish_block.index("optware_home_link_changed=1"),
        "Optware home startup must atomically publish before marking the host link changed")
abort_start = mount_caller.index("optware_abort_mount()")
abort_end = mount_caller.index("optware_abort_failed_setup()", abort_start)
abort_block = mount_caller[abort_start:abort_end]
require('optware_lifecycle_publish_host_link "$home_target" "$home_link"' in abort_block and
        'optware_lifecycle_restore_host_localtime "$localtime_link"' in abort_block and
        'rm -f "$localtime_link"' not in abort_block and
        'rm -f "$home_link"' not in abort_block and
        'ln -sf "$home_target" "$home_link"' not in abort_block and
        "Optware home-link rollback preserves the live link when atomic restore fails: PASS" in start_test and
        "Optware /home/admin publication uses the atomic host-link helper: PASS" in start_test,
        "Optware home startup and rollback must preserve last-good host links through atomic replacement")

opt_source_guard = mount_caller.index('optware_lifecycle_check_opt_source "$2/opt"')
opt_source_status = mount_caller.index('opt_source_status=$?', opt_source_guard)
opt_bind = mount_caller.index('mount -o bind "$2/opt" /opt')
require(opt_source_guard < opt_source_status < opt_bind and
        'refusing unsafe or symbolic-link Optware source directory' in mount_caller,
        "opt-mount must reject symlinked removable /opt sources before binding")

mount_setup_start = mount_caller.index("# The filesystem under /opt belongs")
mount_services_start = mount_caller.index("if ! optware_lifecycle_run_services_checked /opt /opt/etc/init.d start; then")
pre_service_setup = mount_caller[mount_setup_start:mount_services_start]
require("optware_mount_owned=1" in mount_caller and
        mount_caller.index("optware_mount_owned=1") > opt_bind and
        "optware_abort_mount()" in mount_caller and
        "optware_lifecycle_swapoff_file /opt/.swap" in mount_caller and
        "optware_lifecycle_umount_opt" in mount_caller,
        "failed Optware setup must track and safely release its owned bind mount")
require("optware_abort_failed_setup" in pre_service_setup and
        "optware_release_lifecycle_lock" not in pre_service_setup,
        "every post-bind pre-service setup failure must use the verified rollback path")
require("Optware failed-setup rollback preserves swap, mount and host-link invariants: PASS" in start_test,
        "missing Optware bind-mount rollback regression")
require("retaining /opt because hook rollback may be incomplete" in mount_caller,
        "failed service-hook rollback must retain /opt for safe recovery")
require(helper.count("optware_lifecycle_create_default_file()") == 1 and
        helper.count("optware_lifecycle_ensure_service_link()") == 1,
        "Optware helper must define each generated-hook publisher exactly once")
for token in (
    'ln -T "$_optware_default_stage_file" "$_optware_default_target"',
    'chmod "$_optware_default_mode" "$_optware_default_stage_file"',
    'ln -sT "$_optware_link_target" "$_optware_link_path"',
):
    require(token in helper, "missing atomic Optware hook publication primitive: " + token)
require(mount_caller.count("optware_lifecycle_create_default_file /opt") == 6 and
        'optware_lifecycle_ensure_service_link /opt "$iptables_init_d" "$iptables_script"' in mount_caller,
        "opt-mount must publish all generated defaults through checked lifecycle helpers")
for generated_path in ("system_init_d", "iptables_script", "wps_script", "lph_script"):
    require('optware_lifecycle_create_default_file /opt "$' + generated_path + '" 755 <<EOF' in mount_caller,
            "Optware default hook must use checked publisher: " + generated_path)
require('optware-default.$$.${_optware_default_stage_attempt}' in helper and
        'while [ "$_optware_default_stage_attempt" -lt 16 ]; do' in helper,
        "Optware generated-hook staging must be PID-scoped and bounded")
require('stale_stage="${stale_target}.optware-default.$$.0"' in start_test and
        'assert_no_default_stage "$stale_target"' in start_test,
        "missing stale-stage collision/recovery regression")
require('Optware mount-start NVRAM marker propagates set errors: PASS' in start_test,
        "missing Optware mount-start NVRAM write regression")
require('optware_lifecycle_run_package_updater()' in helper and
        '"$1" 9>&-' in helper and 'return "$_optware_updater_status"' in helper,
        "Optware package updater must not inherit the lifecycle fd and must preserve its result")
require(start_caller.count('optware_lifecycle_run_package_updater /usr/bin/opt-ipkg-upd.sh') == 1 and
        start_caller.count('optware_lifecycle_run_package_updater /usr/bin/opt-opkg-upd.sh') == 1,
        "both Optware and Entware bootstrappers must use the checked updater adapter")
entware_branch = start_caller.index('elif [ "$optw_enable" == "2" ]')
entware_conflict = start_caller.index('if [ -f /opt/bin/ipkg ]', entware_branch)
entware_updater = start_caller.index('optware_lifecycle_run_package_updater /usr/bin/opt-opkg-upd.sh', entware_branch)
entware_block = start_caller[entware_branch:]
require('if [ ! -f /opt/bin/opkg ]' not in entware_block and
        entware_conflict < entware_updater and
        'The updater validates an already-installed opkg/configuration' in entware_block,
        "Entware startup must validate even an existing opkg/configuration instead of bypassing its updater")
entware_error = start_caller.index('Entware package bootstrap/update failed', entware_updater)
entware_release = start_caller.index('optware_lifecycle_lock_release', entware_error)
entware_exit = start_caller.index('exit 1', entware_release)
require(entware_updater < entware_error < entware_release < entware_exit,
        "Entware bootstrap failure must be logged, release the lifecycle lock and fail startup")
require('Optware package updater preserves failure status and closes lifecycle fd: PASS' in start_test,
        "missing updater failure/descriptor-inheritance regression")
require('. /sbin/optware_lifecycle_lock.sh || exit 1' in mount_caller and
        'optware_lifecycle_lock_acquire' in mount_caller,
        "Optware mount must serialize with service startup")
require('optware_lifecycle_read_enable_mode' in mount_caller and
        'nvram get optw_enable' not in mount_caller,
        "removable Optware mount must fail closed when the NVRAM selector read fails")
mount_selector_source = mount_caller.index('. /sbin/optware_lifecycle_lock.sh || exit 1')
mount_selector_read = mount_caller.index('optware_lifecycle_read_enable_mode')
mount_selector_gate = mount_caller.index('[ "$optw_enable" != "1"')
require(mount_selector_source < mount_selector_read < mount_selector_gate,
        "removable Optware mount must load checked NVRAM policy before gating on its selector")
require('. /sbin/optware_lifecycle_lock.sh || exit 1' in stop_caller and
        'optware_lifecycle_lock_try_acquire' in stop_caller,
        "Optware teardown must retain the nonblocking lock-order policy")

require("optware_lock_provision" in dev_check and
        "required_lock_file /tmp/optware-lifecycle.lock || exit 1" in dev_check,
        "dev_init source checker must pin Optware lock provisioning order")
for path in (
    "scripts/check_optware_lifecycle_lock.py",
    "trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh",
    "trunk/user/optware/opt-mount.sh",
    "trunk/user/optware/K95aria2",
    "trunk/user/optware/K95transmission",
    "trunk/user/optware/tests/daemon_stop_status.sh",
    "trunk/user/optware/tests/daemon_reload_status.sh",
    "trunk/user/scripts/tests/optware_lifecycle_lock.sh",
    "trunk/user/scripts/tests/optware_lifecycle_startup.sh",
    "trunk/user/scripts/tests/optware_lifecycle_teardown.sh",
):
    require(workflow.count('      - "' + path + '"') == 2,
            "both Process workflow events must watch " + path)
require("sh trunk/user/scripts/tests/optware_lifecycle_lock.sh" in workflow and
        "sh trunk/user/scripts/tests/optware_lifecycle_startup.sh" in workflow and
        "sh trunk/user/scripts/tests/optware_lifecycle_teardown.sh" in workflow and
        "sh trunk/user/optware/tests/daemon_stop_status.sh" in workflow and
        "sh trunk/user/optware/tests/daemon_reload_status.sh" in workflow,
        "Process workflow must run the Optware lifecycle, daemon-stop and reload regressions")

# The direct K95 entrypoint and the orchestration hook must share fd 9 without
# reacquiring the same flock description recursively.
validation_start = helper.index("_optware_lifecycle_lock_validate()")
validation_end = helper.index("\n}\n\n_optware_lifecycle_lock_open()", validation_start)
validation_policy = helper[validation_start:validation_end]
open_start = helper.index("_optware_lifecycle_lock_open()")
open_end = helper.index("\n}\n\n# Managed Optware service hooks", open_start)
open_policy = helper[open_start:open_end]
inherited_start = helper.index("optware_lifecycle_lock_is_inherited()")
inherited_end = helper.index("\n}\n\noptware_lifecycle_lock_acquire()", inherited_start)
inherited_policy = helper[inherited_start:inherited_end]
require("optware_lock_file=" + chr(36) + "{1:-/tmp/optware-lifecycle.lock}" in validation_policy,
        "Optware inherited lock validation must use the canonical lock path")
for token in (
    '[ -L "$optware_lock_dir" ]',
    '[ ! -d "$optware_lock_dir" ]',
    '[ -L "$optware_lock_file" ]',
    '[ ! -f "$optware_lock_file" ]',
    'stat -c %u "$optware_lock_dir"',
    'stat -c %a "$optware_lock_dir"',
    'optware_lock_dir_mode_value & 0022',
    'optware_lock_dir_mode_value & 01000',
    'stat -c %u "$optware_lock_file"',
    'stat -c %h "$optware_lock_file"',
    'stat -c %a "$optware_lock_file"',
    '[ "$optware_lock_links" != 1 ]',
    '[ "$optware_lock_mode" != 600 ]',
    "stat -c '%d:%i' " + '"$optware_lock_file"',
):
    require(token in validation_policy, "missing Optware lock validation: " + token)
require('exec 9>>"$optware_lock_file"' in open_policy and
        'stat -L -c' in open_policy and
        '"/proc/self/fd/9"' in open_policy and
        'optware_lock_fd_identity" != "$optware_lock_path_identity"' in open_policy,
        "opening fd 9 must verify it is still the validated lock inode")
require('_optware_lifecycle_lock_validate "$1"' in inherited_policy and
        'stat -L -c' in inherited_policy and
        '"/proc/self/fd/9"' in inherited_policy and
        '[ "$optware_lock_fd_identity" = "$optware_lock_path_identity" ]' in inherited_policy,
        "inherited fd 9 must match the validated Optware lock inode")
for token in (
    "sed -n '2p' \"$_optware_service_exec\"",
    '# OPTWARE_LIFECYCLE_LOCK_FD=9',
    '"$_optware_service_exec" "$2" 9>&-',
):
    require(token in run_service_body,
            "missing resolved-path service fd-handoff rule: " + token)
require(run_service_body.index("optware_lifecycle_resolve_service_hook") <
        run_service_body.index("sed -n '2p'"),
        "service-hook symlinks must be resolved before marker inspection")
daemon_entry_start = helper.index("optware_lifecycle_lock_enter_daemon_service()")
daemon_entry_end = helper.index("\n}", daemon_entry_start)
daemon_entry = helper[daemon_entry_start:daemon_entry_end]
require('optware_lifecycle_lock_enter_service "$1"' in daemon_entry and
        "exec 0>&9" in daemon_entry and "exec 9>&-" in daemon_entry and
        "optware_lifecycle_service_lock_owned=0" in daemon_entry,
        "router daemon lock entry must move the validated fd 9 lock to fd 0")
daemon_leave_start = helper.index("optware_lifecycle_lock_leave_daemon_service()")
daemon_leave_end = helper.index("\n}", daemon_leave_start)
daemon_leave = helper[daemon_leave_start:daemon_leave_end]
require("exec 0>&-" in daemon_leave and
        "optware_lifecycle_daemon_service_lock_active" in daemon_leave,
        "router daemon lock leave must close only its fd 0 reference")
require('optware_lifecycle_run_service "$_optware_service" start' in helper and
        'optware_lifecycle_run_service "$_optware_rollback_service" stop' in helper and
        'optware_lifecycle_run_service "$_optware_service" stop' in helper,
        "start, rollback and teardown must use the same fd-aware service adapter")
run_service_start = helper.index("optware_lifecycle_run_service()")
run_service_end = helper.index("\n}", run_service_start)
run_service_policy = helper[run_service_start:run_service_end]
require("S??aria2|S??transmission|K95aria2|K95transmission" in run_service_policy,
        "managed S/K daemon hooks must inherit the verified global lock")
require('"/proc/$/fd/9"' not in lock_test and '"/proc/$$/fd/9"' not in lock_test,
        "lock descriptor fixture must inspect the current process fd table")
for controller_source, launch_anchor in (
    (aria_controller, '-- start-stop-daemon "$@"'),
    (transmission_controller, "start-stop-daemon -S"),
):
    require("optware_lifecycle_lock_enter_daemon_service" in controller_source and
            "optware_lifecycle_lock_leave_daemon_service" in controller_source,
            "router daemon controller must use the scoped fd-0 lifecycle API")
    launch_at = controller_source.index(launch_anchor)
    launch_end = controller_source.index("; then", launch_at)
    launch = controller_source[launch_at:launch_end]
    require("0<&-" in launch and "9>&-" not in launch,
            "daemon launch must close lock fd 0 but preserve the fd 9 storage pin")

require('Optware daemon fd 0 handoff preserves fd 9 storage paths: PASS' in lock_test and
        'optware_lifecycle_lock_enter_daemon_service "$lock_file"' in lock_test and
        'optware_lifecycle_lock_leave_daemon_service' in lock_test and
        '"/proc/self/fd/0"' in lock_test and
        'daemon child unexpectedly released the inherited parent lock' in lock_test,
        "missing daemon fd-0 handoff and inherited-parent ownership regression")
require("func_restart()" in controller_test and
        "func_stop || return $?" in controller_test and
        "func_start" in controller_test,
        "Optware controller fixture must model restart as stop-then-start and preserve stop errors")
require('Optware service entry, inherited lock, S/K daemon forwarding and ordinary-hook isolation: PASS' in lock_test and
        'optware_lifecycle_lock_is_inherited "$lock_file"' in lock_test,
        "missing inherited-lock identity and service fd inheritance regression")
for service_source, process_name in (
    (aria2_service, "aria2c"),
    (transmission_service, "transmission-daemon"),
):
    require(service_source.splitlines()[1] == "# OPTWARE_LIFECYCLE_LOCK_FD=9",
            "managed K95 hooks must opt in to the inherited global lock")
    dispatcher_start = service_source.index("run_with_lifecycle_lock()")
    dispatcher_end = service_source.index(chr(10) + "}", dispatcher_start)
    dispatcher = service_source[dispatcher_start:dispatcher_end]
    require('. /sbin/optware_lifecycle_lock.sh' in dispatcher and
            'optware_lifecycle_lock_is_inherited' in dispatcher and
            'optware_lifecycle_lock_try_acquire' in dispatcher,
            "K95 direct entry must join the global Optware lifecycle lock")
    require(dispatcher.index('optware_lifecycle_lock_is_inherited') <
            dispatcher.index('optware_lifecycle_lock_try_acquire') <
            dispatcher.index('pl_lifecycle_lock_acquire "optware-$SVC_PROCESS"'),
            "K95 must take global fd 9 before its per-daemon fd 8 lock")
    require('mountpoint -q /opt' in dispatcher and
            'Cannot run $locked_action because /opt is not mounted' in dispatcher,
            "a delayed K95 direct call must fail closed after /opt is detached")
    require('8>&- 9>&-' in service_source,
            "daemon launch must close both lifecycle descriptors")

print("Optware pre-provisioned private lifecycle lock source contract: PASS")

require('. /usr/lib/process_lifecycle.sh || {' in stop_caller,
        "Optware teardown must load the shared process inventory")
for token in (
    "pl_process_pattern_state()",
    "pl_process_pattern_procfs_state()",
    'pgrep -f "$pl_pattern"',
    "pl_pattern_status",
    "PL_PROC_ROOT",
    'grep -E -q -- "$pl_pattern_scan_pattern"',
):
    require(token in process_lib, "missing full-command-line inventory primitive: " + token)
require(process_lib.count('awk -v self_pid="$$"') == 2,
        "both pgrep result paths must exclude the caller PID")
for token in (
    "/usr/bin/ipkg[.]sh",
    "/usr/bin/opkg[.]sh",
    "/usr/bin/opt-ipkg-upd[.]sh",
    "/usr/bin/opt-opkg-upd[.]sh",
    'pl_stop_named "$package_binary" 5 2',
):
    require(token in stop_caller, "Optware teardown misses a package client: " + token)
package_check_first = stop_caller.index("if ! optware_lifecycle_check_package_clients; then")
package_check_second = stop_caller.index("if ! optware_lifecycle_check_package_clients; then", package_check_first + 1)
package_check_third = stop_caller.index("if ! optware_lifecycle_check_package_clients; then", package_check_second + 1)
require(stop_caller.count("if ! optware_lifecycle_check_package_clients; then") == 3,
        "package client inventory must be checked before services, after services and before unmount")
service_stop = stop_caller.index("if ! optware_lifecycle_run_services_checked /opt /opt/etc/init.d stop; then")
swap_stop = stop_caller.index("optware_lifecycle_swapoff_file /opt/.swap")
unmount = stop_caller.index("if ! optware_lifecycle_umount_opt; then")
require(package_check_first < service_stop < package_check_second < swap_stop <
        package_check_third < unmount,
        "package clients must be rechecked after service stop and swap release")

restore_function_start = stop_caller.index("optware_restore_host_links()")
restore_function_end = stop_caller.index(chr(10) + "}", restore_function_start)
restore_call = stop_caller.index("if ! optware_restore_host_links; then")
require(unmount < restore_call < stop_caller.rindex("optware_lifecycle_lock_release") and
        "rm -f /home/admin" not in stop_caller[:restore_call] and
        "rm -f /etc/localtime" not in stop_caller[:restore_call],
        "home and localtime links must remain unchanged until /opt unmount succeeds")
restore_function = stop_caller[restore_function_start:restore_function_end]
for token in ('local home_link_tmp="${home_link}.optware-restore.$$"',
              'ln -s "$home_target" "$home_link_tmp"',
              'mv -fT "$home_link_tmp" "$home_link"',
              'rm -f "$home_link_tmp"', 'optware_lifecycle_restore_host_localtime "$localtime_link"', 'return 1'):
    require(token in restore_function,
            "Optware host-link restoration must preserve atomic replacement: " + token)
require('rm -f "$home_link"' not in restore_function and
        'ln -sf "$home_target" "$home_link"' not in restore_function,
        "Optware home-link replacement must not unlink the live link before rename")
require('Optware localtime original host entry is restored on teardown: PASS' in stop_test and
        'Optware localtime absence is restored on teardown: PASS' in stop_test and
        'Optware teardown leaves unmanaged localtime entries untouched: PASS' in stop_test and
        'Optware localtime restoration remains retryable after /opt is unmounted: PASS' in stop_test,
        "Optware teardown must restore the exact pre-mount timezone entry or prior absence without deleting unmanaged host state")
require('Optware host links are restored only after a confirmed /opt unmount: PASS' in stop_test,
        "missing Optware host-link teardown ordering regression")
require('Optware host-link replacement remains atomic on rename failure: PASS' in stop_test,
        "missing Optware atomic host-link replacement regression")
require('home_link_tmp="${home_link}.optware-restore.$$"' in stop_test,
        "teardown regression must model the PID-scoped staging pathname")
require("killall -q ipkg" not in stop_caller and "killall -q opkg" not in stop_caller,
        "do not use killall executable names for shell-script package managers")
for token in (
    'expect_pattern_state "$PL_TEST_PATTERN" 0',
    'expect_pattern_state "$PL_TEST_PATTERN" 1',
    'expect_pattern_state "$PL_TEST_PATTERN" 2',
    'pgrep false-negative is caught by complete procfs command-line scan: PASS',
    'package client appearing during absence scan is caught by recheck: PASS',
    'incomplete procfs command-line inventory remains UNKNOWN: PASS',
    'echo malformed > "$PL_PATTERN_STATE_FILE"',
    'echo pid1 > "$PL_PATTERN_STATE_FILE"',
    'echo self > "$PL_PATTERN_STATE_FILE"',
    'process lifecycle final pgrep recheck rejects caller PID: PASS',
):
    require(token in process_test, "missing pgrep inventory regression: " + token)
for path in (
    "trunk/user/optware/opt-umount.sh",
    "trunk/user/shared/scripts/process_lifecycle.sh",
    "trunk/user/shared/tests/process_lifecycle.sh",
):
    require(workflow.count('      - "' + path + '"') == 2,
            "both Process workflow events must watch " + path)
require('Optware mount-start NVRAM marker propagates set errors: PASS' in start_test,
        "missing Optware mount-start NVRAM write regression")
require('optware_lifecycle_run_package_updater()' in helper and
        '"$1" 9>&-' in helper and 'return "$_optware_updater_status"' in helper,
        "Optware package updater must not inherit the lifecycle fd and must preserve its result")
require(start_caller.count('optware_lifecycle_run_package_updater /usr/bin/opt-ipkg-upd.sh') == 1 and
        start_caller.count('optware_lifecycle_run_package_updater /usr/bin/opt-opkg-upd.sh') == 1,
        "both Optware and Entware bootstrappers must use the checked updater adapter")
entware_branch = start_caller.index('elif [ "$optw_enable" == "2" ]')
entware_conflict = start_caller.index('if [ -f /opt/bin/ipkg ]', entware_branch)
entware_updater = start_caller.index('optware_lifecycle_run_package_updater /usr/bin/opt-opkg-upd.sh', entware_branch)
entware_block = start_caller[entware_branch:]
require('if [ ! -f /opt/bin/opkg ]' not in entware_block and
        entware_conflict < entware_updater and
        'The updater validates an already-installed opkg/configuration' in entware_block,
        "Entware startup must validate even an existing opkg/configuration instead of bypassing its updater")
entware_error = start_caller.index('Entware package bootstrap/update failed', entware_updater)
entware_release = start_caller.index('optware_lifecycle_lock_release', entware_error)
entware_exit = start_caller.index('exit 1', entware_release)
require(entware_updater < entware_error < entware_release < entware_exit,
        "Entware bootstrap failure must be logged, release the lifecycle lock and fail startup")
require('Optware package updater preserves failure status and closes lifecycle fd: PASS' in start_test,
        "missing updater failure/descriptor-inheritance regression")
require('. /sbin/optware_lifecycle_lock.sh || exit 1' in mount_caller and
        'optware_lifecycle_lock_acquire' in mount_caller,
        "Optware mount must serialize with service startup")
require('optware_lifecycle_read_enable_mode' in mount_caller and
        'nvram get optw_enable' not in mount_caller,
        "removable Optware mount must fail closed when the NVRAM selector read fails")
mount_selector_source = mount_caller.index('. /sbin/optware_lifecycle_lock.sh || exit 1')
mount_selector_read = mount_caller.index('optware_lifecycle_read_enable_mode')
mount_selector_gate = mount_caller.index('[ "$optw_enable" != "1"')
require(mount_selector_source < mount_selector_read < mount_selector_gate,
        "removable Optware mount must load checked NVRAM policy before gating on its selector")
require('. /sbin/optware_lifecycle_lock.sh || exit 1' in stop_caller and
        'optware_lifecycle_lock_try_acquire' in stop_caller,
        "Optware teardown must retain the nonblocking lock-order policy")

require("optware_lock_provision" in dev_check and
        "required_lock_file /tmp/optware-lifecycle.lock || exit 1" in dev_check,
        "dev_init source checker must pin Optware lock provisioning order")
for path in (
    "scripts/check_optware_lifecycle_lock.py",
    "trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh",
    "trunk/user/scripts/tests/optware_lifecycle_lock.sh",
    "trunk/user/scripts/tests/optware_lifecycle_startup.sh",
    "trunk/user/scripts/tests/optware_lifecycle_teardown.sh",
):
    require(workflow.count('      - "' + path + '"') == 2,
            "both Process workflow events must watch " + path)
require("sh trunk/user/scripts/tests/optware_lifecycle_lock.sh" in workflow and
        "sh trunk/user/scripts/tests/optware_lifecycle_startup.sh" in workflow and
        "sh trunk/user/scripts/tests/optware_lifecycle_teardown.sh" in workflow and
        "sh trunk/user/optware/tests/daemon_stop_status.sh" in workflow,
        "Process workflow must run the Optware lifecycle and daemon-stop regressions")

print("Optware pre-provisioned private lifecycle lock source contract: PASS")

require('. /usr/lib/process_lifecycle.sh || {' in stop_caller,
        "Optware teardown must load the shared process inventory")
for token in (
    "pl_process_pattern_state()",
    "pl_process_pattern_procfs_state()",
    'pgrep -f "$pl_pattern"',
    "pl_pattern_status",
    "PL_PROC_ROOT",
    'grep -E -q -- "$pl_pattern_scan_pattern"',
):
    require(token in process_lib, "missing full-command-line inventory primitive: " + token)
require(process_lib.count('awk -v self_pid="$$"') == 2,
        "both pgrep result paths must exclude the caller PID")
for token in (
    "/usr/bin/ipkg[.]sh",
    "/usr/bin/opkg[.]sh",
    "/usr/bin/opt-ipkg-upd[.]sh",
    "/usr/bin/opt-opkg-upd[.]sh",
    'pl_stop_named "$package_binary" 5 2',
):
    require(token in stop_caller, "Optware teardown misses a package client: " + token)
package_check_first = stop_caller.index("if ! optware_lifecycle_check_package_clients; then")
package_check_second = stop_caller.index("if ! optware_lifecycle_check_package_clients; then", package_check_first + 1)
package_check_third = stop_caller.index("if ! optware_lifecycle_check_package_clients; then", package_check_second + 1)
require(stop_caller.count("if ! optware_lifecycle_check_package_clients; then") == 3,
        "package client inventory must be checked before services, after services and before unmount")
service_stop = stop_caller.index("if ! optware_lifecycle_run_services_checked /opt /opt/etc/init.d stop; then")
swap_stop = stop_caller.index("optware_lifecycle_swapoff_file /opt/.swap")
unmount = stop_caller.index("if ! optware_lifecycle_umount_opt; then")
require(package_check_first < service_stop < package_check_second < swap_stop <
        package_check_third < unmount,
        "package clients must be rechecked after service stop and swap release")

restore_function_start = stop_caller.index("optware_restore_host_links()")
restore_function_end = stop_caller.index(chr(10) + "}", restore_function_start)
restore_call = stop_caller.index("if ! optware_restore_host_links; then")
require(unmount < restore_call < stop_caller.rindex("optware_lifecycle_lock_release") and
        "rm -f /home/admin" not in stop_caller[:restore_call] and
        "rm -f /etc/localtime" not in stop_caller[:restore_call],
        "home and localtime links must remain unchanged until /opt unmount succeeds")
restore_function = stop_caller[restore_function_start:restore_function_end]
for token in ('local home_link_tmp="${home_link}.optware-restore.$$"',
              'ln -s "$home_target" "$home_link_tmp"',
              'mv -fT "$home_link_tmp" "$home_link"',
              'rm -f "$home_link_tmp"', 'optware_lifecycle_restore_host_localtime "$localtime_link"', 'return 1'):
    require(token in restore_function,
            "Optware host-link restoration must preserve atomic replacement: " + token)
require('rm -f "$home_link"' not in restore_function and
        'ln -sf "$home_target" "$home_link"' not in restore_function,
        "Optware home-link replacement must not unlink the live link before rename")
require('Optware host links are restored only after a confirmed /opt unmount: PASS' in stop_test,
        "missing Optware host-link teardown ordering regression")
require('Optware host-link replacement remains atomic on rename failure: PASS' in stop_test,
        "missing Optware atomic host-link replacement regression")
require('home_link_tmp="${home_link}.optware-restore.$$"' in stop_test,
        "teardown regression must model the PID-scoped staging pathname")
require("killall -q ipkg" not in stop_caller and "killall -q opkg" not in stop_caller,
        "do not use killall executable names for shell-script package managers")
for token in (
    'expect_pattern_state "$PL_TEST_PATTERN" 0',
    'expect_pattern_state "$PL_TEST_PATTERN" 1',
    'expect_pattern_state "$PL_TEST_PATTERN" 2',
    'pgrep false-negative is caught by complete procfs command-line scan: PASS',
    'package client appearing during absence scan is caught by recheck: PASS',
    'incomplete procfs command-line inventory remains UNKNOWN: PASS',
    'echo malformed > "$PL_PATTERN_STATE_FILE"',
    'echo pid1 > "$PL_PATTERN_STATE_FILE"',
    'echo self > "$PL_PATTERN_STATE_FILE"',
    'process lifecycle final pgrep recheck rejects caller PID: PASS',
):
    require(token in process_test, "missing pgrep inventory regression: " + token)
for path in (
    "trunk/user/optware/opt-umount.sh",
    "trunk/user/shared/scripts/process_lifecycle.sh",
    "trunk/user/shared/tests/process_lifecycle.sh",
):
    require(workflow.count('      - "' + path + '"') == 2,
            "both Process workflow events must watch " + path)
require('ln -sf "$iptables_script" "$iptables_init_d"' not in mount_caller,
        "Optware S10iptables link must not overwrite an existing user hook")
for marker in (
    "Optware generated hooks publish atomically and preserve user-owned files: PASS",
    "Optware service links preserve custom hooks and reject directory races: PASS",
):
    require(marker in start_test, "missing generated Optware hook regression: " + marker)
require('Optware mount rejects symlinked /opt sources: PASS' in start_test,
        "missing removable /opt source symlink regression")
require('Optware mount-start NVRAM marker propagates set errors: PASS' in start_test,
        "missing Optware mount-start NVRAM write regression")
require('optware_lifecycle_run_package_updater()' in helper and
        '"$1" 9>&-' in helper and 'return "$_optware_updater_status"' in helper,
        "Optware package updater must not inherit the lifecycle fd and must preserve its result")
require(start_caller.count('optware_lifecycle_run_package_updater /usr/bin/opt-ipkg-upd.sh') == 1 and
        start_caller.count('optware_lifecycle_run_package_updater /usr/bin/opt-opkg-upd.sh') == 1,
        "both Optware and Entware bootstrappers must use the checked updater adapter")
entware_branch = start_caller.index('elif [ "$optw_enable" == "2" ]')
entware_conflict = start_caller.index('if [ -f /opt/bin/ipkg ]', entware_branch)
entware_updater = start_caller.index('optware_lifecycle_run_package_updater /usr/bin/opt-opkg-upd.sh', entware_branch)
entware_block = start_caller[entware_branch:]
require('if [ ! -f /opt/bin/opkg ]' not in entware_block and
        entware_conflict < entware_updater and
        'The updater validates an already-installed opkg/configuration' in entware_block,
        "Entware startup must validate even an existing opkg/configuration instead of bypassing its updater")
entware_error = start_caller.index('Entware package bootstrap/update failed', entware_updater)
entware_release = start_caller.index('optware_lifecycle_lock_release', entware_error)
entware_exit = start_caller.index('exit 1', entware_release)
require(entware_updater < entware_error < entware_release < entware_exit,
        "Entware bootstrap failure must be logged, release the lifecycle lock and fail startup")
require('Optware package updater preserves failure status and closes lifecycle fd: PASS' in start_test,
        "missing updater failure/descriptor-inheritance regression")
require('. /sbin/optware_lifecycle_lock.sh || exit 1' in mount_caller and
        'optware_lifecycle_lock_acquire' in mount_caller,
        "Optware mount must serialize with service startup")
require('optware_lifecycle_read_enable_mode' in mount_caller and
        'nvram get optw_enable' not in mount_caller,
        "removable Optware mount must fail closed when the NVRAM selector read fails")
mount_selector_source = mount_caller.index('. /sbin/optware_lifecycle_lock.sh || exit 1')
mount_selector_read = mount_caller.index('optware_lifecycle_read_enable_mode')
mount_selector_gate = mount_caller.index('[ "$optw_enable" != "1"')
require(mount_selector_source < mount_selector_read < mount_selector_gate,
        "removable Optware mount must load checked NVRAM policy before gating on its selector")
require('. /sbin/optware_lifecycle_lock.sh || exit 1' in stop_caller and
        'optware_lifecycle_lock_try_acquire' in stop_caller,
        "Optware teardown must retain the nonblocking lock-order policy")

require("optware_lock_provision" in dev_check and
        "required_lock_file /tmp/optware-lifecycle.lock || exit 1" in dev_check,
        "dev_init source checker must pin Optware lock provisioning order")
for path in (
    "scripts/check_optware_lifecycle_lock.py",
    "trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh",
    "trunk/user/scripts/tests/optware_lifecycle_lock.sh",
    "trunk/user/scripts/tests/optware_lifecycle_startup.sh",
    "trunk/user/scripts/tests/optware_lifecycle_teardown.sh",
):
    require(workflow.count('      - "' + path + '"') == 2,
            "both Process workflow events must watch " + path)
require("sh trunk/user/scripts/tests/optware_lifecycle_lock.sh" in workflow and
        "sh trunk/user/scripts/tests/optware_lifecycle_startup.sh" in workflow and
        "sh trunk/user/scripts/tests/optware_lifecycle_teardown.sh" in workflow and
        "sh trunk/user/optware/tests/daemon_stop_status.sh" in workflow,
        "Process workflow must run the Optware lifecycle and daemon-stop regressions")

print("Optware pre-provisioned private lifecycle lock source contract: PASS")

require('. /usr/lib/process_lifecycle.sh || {' in stop_caller,
        "Optware teardown must load the shared process inventory")
for token in (
    "pl_process_pattern_state()",
    "pl_process_pattern_procfs_state()",
    'pgrep -f "$pl_pattern"',
    "pl_pattern_status",
    "PL_PROC_ROOT",
    'grep -E -q -- "$pl_pattern_scan_pattern"',
):
    require(token in process_lib, "missing full-command-line inventory primitive: " + token)
require(process_lib.count('awk -v self_pid="$$"') == 2,
        "both pgrep result paths must exclude the caller PID")
for token in (
    "/usr/bin/ipkg[.]sh",
    "/usr/bin/opkg[.]sh",
    "/usr/bin/opt-ipkg-upd[.]sh",
    "/usr/bin/opt-opkg-upd[.]sh",
    'pl_stop_named "$package_binary" 5 2',
):
    require(token in stop_caller, "Optware teardown misses a package client: " + token)
package_check_first = stop_caller.index("if ! optware_lifecycle_check_package_clients; then")
package_check_second = stop_caller.index("if ! optware_lifecycle_check_package_clients; then", package_check_first + 1)
package_check_third = stop_caller.index("if ! optware_lifecycle_check_package_clients; then", package_check_second + 1)
require(stop_caller.count("if ! optware_lifecycle_check_package_clients; then") == 3,
        "package client inventory must be checked before services, after services and before unmount")
service_stop = stop_caller.index("if ! optware_lifecycle_run_services_checked /opt /opt/etc/init.d stop; then")
swap_stop = stop_caller.index("optware_lifecycle_swapoff_file /opt/.swap")
unmount = stop_caller.index("if ! optware_lifecycle_umount_opt; then")
require(package_check_first < service_stop < package_check_second < swap_stop <
        package_check_third < unmount,
        "package clients must be rechecked after service stop and swap release")

restore_function_start = stop_caller.index("optware_restore_host_links()")
restore_function_end = stop_caller.index(chr(10) + "}", restore_function_start)
restore_call = stop_caller.index("if ! optware_restore_host_links; then")
require(unmount < restore_call < stop_caller.rindex("optware_lifecycle_lock_release") and
        "rm -f /home/admin" not in stop_caller[:restore_call] and
        "rm -f /etc/localtime" not in stop_caller[:restore_call],
        "home and localtime links must remain unchanged until /opt unmount succeeds")
restore_function = stop_caller[restore_function_start:restore_function_end]
for token in ('local home_link_tmp="${home_link}.optware-restore.$$"',
              'ln -s "$home_target" "$home_link_tmp"',
              'mv -fT "$home_link_tmp" "$home_link"',
              'rm -f "$home_link_tmp"', 'optware_lifecycle_restore_host_localtime "$localtime_link"', 'return 1'):
    require(token in restore_function,
            "Optware host-link restoration must preserve atomic replacement: " + token)
require('rm -f "$home_link"' not in restore_function and
        'ln -sf "$home_target" "$home_link"' not in restore_function,
        "Optware home-link replacement must not unlink the live link before rename")
require('Optware host links are restored only after a confirmed /opt unmount: PASS' in stop_test,
        "missing Optware host-link teardown ordering regression")
require('Optware host-link replacement remains atomic on rename failure: PASS' in stop_test,
        "missing Optware atomic host-link replacement regression")
require('home_link_tmp="${home_link}.optware-restore.$$"' in stop_test,
        "teardown regression must model the PID-scoped staging pathname")
require("killall -q ipkg" not in stop_caller and "killall -q opkg" not in stop_caller,
        "do not use killall executable names for shell-script package managers")
for token in (
    'expect_pattern_state "$PL_TEST_PATTERN" 0',
    'expect_pattern_state "$PL_TEST_PATTERN" 1',
    'expect_pattern_state "$PL_TEST_PATTERN" 2',
    'pgrep false-negative is caught by complete procfs command-line scan: PASS',
    'package client appearing during absence scan is caught by recheck: PASS',
    'incomplete procfs command-line inventory remains UNKNOWN: PASS',
    'echo malformed > "$PL_PATTERN_STATE_FILE"',
    'echo pid1 > "$PL_PATTERN_STATE_FILE"',
    'echo self > "$PL_PATTERN_STATE_FILE"',
    'process lifecycle final pgrep recheck rejects caller PID: PASS',
):
    require(token in process_test, "missing pgrep inventory regression: " + token)
for path in (
    "trunk/user/optware/opt-umount.sh",
    "trunk/user/shared/scripts/process_lifecycle.sh",
    "trunk/user/shared/tests/process_lifecycle.sh",
):
    require(workflow.count('      - "' + path + '"') == 2,
            "both Process workflow events must watch " + path)

# Router-provided Optware init.d hooks are user-controlled and may create
# wildcard listeners. They must obey the same firewall/mode authorization
# gate as built-in protected listeners at every startup entrypoint.
def c_function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("unterminated C function: " + signature)


mtd_start = c_function_body(rc_common, "int start_rwfs_optware(void)")
mtd_auth = mtd_start.index(
    'services_protected_listener_start_status("MTD Optware services")'
)
mtd_worker = mtd_start.index("rwfs_optware_start_worker(0)")
require(mtd_auth < mtd_worker and
        "rwfs_optware_start_pending = 1;" in mtd_start[mtd_auth:mtd_worker] and
        "rwfs_optware_schedule_retry();" in mtd_start[mtd_auth:mtd_worker] and
        "rwfs_optware_schedule_result_poll();" in mtd_start[mtd_auth:mtd_worker] and
        "return 0;" in mtd_start[mtd_auth:mtd_worker],
        "unauthorized MTD Optware startup must remain pending and retry without failing boot")

result_poll_declaration = rc_common.index(
    "static void rwfs_optware_schedule_result_poll(void);"
)
result_poll_definition = rc_common.index(
    "static void\nrwfs_optware_schedule_result_poll(void)"
)
result_poll_first_call = rc_common.index("rwfs_optware_schedule_result_poll();")
retry_entry = rc_common.index("retry_rwfs_optware(void)")
require(result_poll_declaration < retry_entry < result_poll_first_call < result_poll_definition,
        "Optware result poll must have a static prototype before its first GNU89 call")
require(rc_common.count("static void rwfs_optware_schedule_result_poll(void);") == 1 and
        rc_common.count("rwfs_optware_schedule_result_poll(void)") == 2,
        "Optware result poll must have exactly one prototype and one definition")

mtd_stop = c_function_body(rc_common, "stop_rwfs_optware(void)")
restore_mask_at = mtd_stop.index(
    "if (sigprocmask(SIG_SETMASK, &old_mask, NULL) != 0)"
)
restore_errno_at = mtd_stop.index(
    "restore_status = errno > 0 ? errno : EIO;", restore_mask_at
)
restore_how_at = mtd_stop.index(
    "storage_optware_sigchld_restore_how(", restore_errno_at
)
restore_membership_at = mtd_stop.index(
    "sigismember(&old_mask, SIGCHLD)", restore_how_at
)
restore_fallback_at = mtd_stop.index(
    "sigprocmask(restore_how, &child_mask, NULL)", restore_membership_at
)
require(restore_mask_at < restore_errno_at < restore_how_at <
        restore_membership_at < restore_fallback_at and
        "if (restore_how < 0)" in mtd_stop[restore_how_at:restore_fallback_at] and
        "else if (sigprocmask(restore_how, &child_mask, NULL) != 0)" in mtd_stop and
        "storage_optware_sigchld_restore_how" in optware_policy and
        "return SIG_UNBLOCK;" in optware_policy and "return SIG_BLOCK;" in optware_policy and
        "storage_optware_sigchld_restore_how(0) == SIG_UNBLOCK" in optware_policy_test and
        "storage_optware_sigchld_restore_how(1) == SIG_BLOCK" in optware_policy_test and
        "storage_optware_sigchld_restore_how(-1) == -1" in optware_policy_test,
        "Optware stop must restore the caller's prior SIGCHLD state if full-mask restoration fails")

mtd_retry = c_function_body(rc_common, "retry_rwfs_optware(void)")
mtd_retry_auth = mtd_retry.index(
    'services_protected_listener_start_status("MTD Optware services")'
)
mtd_retry_worker = mtd_retry.index("rwfs_optware_start_worker(0)")
require(mtd_retry_auth < mtd_retry_worker and
        "rwfs_optware_schedule_retry();" in mtd_retry[mtd_retry_auth:mtd_retry_worker] and
        "return 1;" in mtd_retry[mtd_retry_auth:mtd_retry_worker],
        "MTD Optware retries must recheck authorization before relaunch")

storage_optware_start = c_function_body(
    rc_storage, "storage_optware_start_async(void)"
)
storage_auth = storage_optware_start.index(
    'services_protected_listener_start_status("removable-storage Optware services")'
)
storage_pipe = storage_optware_start.index("pipe(pipe_fd)")
storage_fork = storage_optware_start.index("fork()")
require(storage_auth < storage_pipe < storage_fork and
        "return -1;" in storage_optware_start[storage_auth:storage_pipe] and
        "usb_opt_start pending" in storage_optware_start,
        "removable-storage Optware hooks must be authorization-gated before worker creation")

stor_retry = c_function_body(rc_storage, "try_start_stor_apps(void)")
require("storage_optware_start_async() != 0" in stor_retry and
        "need_optware ? -1 : 0" in stor_retry,
        "blocked removable Optware startup must retain its pending marker for deferred retry")
revoke_mask_restore = c_function_body(
    rc_storage, "static int storage_optware_revoke_restore_sigchld_mask("
)
require("sigprocmask(SIG_SETMASK,old_mask,NULL)" in revoke_mask_restore and
        "sigismember(old_mask,SIGCHLD)" in revoke_mask_restore and
        "storage_optware_sigchld_restore_how(membership)" in revoke_mask_restore and
        "sigprocmask(restore_how,child_mask,NULL)" in revoke_mask_restore and
        "errno=restore_status;" in revoke_mask_restore,
        "removable Optware mask restoration must preserve the caller's SIGCHLD state and primary error")
revoke_launch_worker = c_function_body(
    rc_storage, "static int storage_optware_revoke_start_worker(void)"
)
require(revoke_launch_worker.count("storage_optware_revoke_restore_sigchld_mask(&old_mask,&mask)") == 2 and
        revoke_launch_worker.index("storage_optware_revoke_pid=child;") <
        revoke_launch_worker.index("storage_optware_revoke_restore_sigchld_mask(&old_mask,&mask)") and
        "failed_cleanup:" in revoke_launch_worker,
        "removable Optware worker launch and rollback must both restore SIGCHLD through the fallback")
revoke_finish_worker = c_function_body(
    rc_storage, "static int storage_optware_revoke_finish(int result_status)"
)
require(revoke_finish_worker.count("storage_optware_revoke_restore_sigchld_mask(&old_mask,&mask)") == 2,
        "both terminal and retrying process-group cleanup paths must restore SIGCHLD through the fallback")

revoke_policy = REVOKE_POLICY.read_text()
revoke_policy_test = REVOKE_TEST.read_text()
revoke_retry = c_function_body(rc_storage, "static void storage_optware_revoke_retry(void)")
revoke_retry_compact = "".join(revoke_retry.split())
revoke_resume_gate = revoke_retry_compact.index("if(storage_optware_revoke_resume_allowed(")
revoke_resume_now = revoke_retry_compact.index("now=uptime();", revoke_resume_gate)
revoke_resume_wait = revoke_retry_compact.index(
    "storage_optware_revoke_retry_wait_required(now,storage_optware_revoke_retry_at)",
    revoke_resume_now,
)
revoke_resume_publish = revoke_retry_compact.index(
    "(void)storage_optware_revoke_publish_restart();", revoke_resume_wait
)
require(revoke_resume_gate < revoke_resume_now < revoke_resume_wait < revoke_resume_publish and
        "init_schedule_alarm_earliest(delay);" in revoke_retry_compact[revoke_resume_wait:revoke_resume_publish] and
        "returnretry_at>0&&(now<0||now<retry_at);" in "".join(revoke_policy.split()) and
        "storage_optware_revoke_retry_wait_required(104, 105)" in revoke_policy_test and
        "storage_optware_revoke_retry_wait_required(-1, 105)" in revoke_policy_test,
        "removable Optware restart-marker publication must respect its retry deadline after stop completion")

# Runtime revocation of MTD Optware must be deferred and must not execute
# arbitrary init.d stop hooks in the synchronous firewall callback.
revoke_request = c_function_body(
    rc_common, "request_rwfs_optware_firewall_revoke(void)"
)
require("rwfs_optware_revoke_pending = 1;" in revoke_request and
        "rwfs_optware_revoke_restart_pending =" in revoke_request and
        "rwfs_optware_schedule_retry();" in revoke_request and
        "rwfs_optware_schedule_result_poll();" in revoke_request and
        "stop_rwfs_optware()" not in revoke_request and
        "optware_lifecycle_stop_services" not in revoke_request,
        "firewall callback must only queue MTD Optware revocation work")

mtd_worker = c_function_body(rc_common, "rwfs_optware_start_worker(int revoke_mode)")
require('"/usr/bin/opt-revoke.sh"' in mtd_worker and
        "if (revoke_mode)" in mtd_worker and
        "rwfs_optware_revoke_worker_active = 1;" in mtd_worker,
        "MTD revoke hooks must run through a distinct private Optware worker")
mtd_retry_revoke = c_function_body(rc_common, "retry_rwfs_optware(void)")
revoke_branch = mtd_retry_revoke.index("if (rwfs_optware_revoke_pending)")
revoke_startup_stop = mtd_retry_revoke.index("stop_status = stop_rwfs_optware();", revoke_branch)
revoke_launch = mtd_retry_revoke.index("rwfs_optware_start_worker(1)", revoke_branch)
revoke_result_read = mtd_retry_revoke.index("rwfs_optware_start_result_read()", revoke_launch)
revoke_worker_stop = mtd_retry_revoke.index("stop_status = stop_rwfs_optware();", revoke_result_read)
revoke_hooks_complete = mtd_retry_revoke.index("storage_optware_revoke_hooks_complete(", revoke_worker_stop)
revoke_pending_clear = mtd_retry_revoke.index("rwfs_optware_revoke_pending = 0;", revoke_hooks_complete)
revoke_resume = mtd_retry_revoke.index("storage_optware_mtd_revoke_resume_allowed(", revoke_pending_clear)
ordinary_pending = mtd_retry_revoke.index("if (!rwfs_optware_start_pending)")
require(revoke_branch < revoke_startup_stop < revoke_launch < revoke_result_read <
        revoke_worker_stop < revoke_hooks_complete < revoke_pending_clear < revoke_resume < ordinary_pending and
        "rwfs_optware_revoke_worker_result" in mtd_retry_revoke[revoke_hooks_complete:revoke_pending_clear] and
        "rwfs_optware_revoke_retry_backoff = 1;" in mtd_retry_revoke[revoke_hooks_complete:revoke_pending_clear] and
        "optware_lifecycle_stop_services" not in mtd_retry_revoke,
        "MTD revoke must stop old worker, run hooks in a private worker, confirm the result and group, then resume")
require("storage_optware_revoke_hooks_complete" in optware_policy and
        "hook_result == STORAGE_OPTWARE_START_CHILD_SUCCESS" in optware_policy and
        "worker_stop_status == 0" in optware_policy,
        "MTD revoke completion policy must fail closed on hook or worker errors")

protected_stop_array_start = rc_services.index(
    "services_protected_listener_boot_stop_functions[] = {"
)
protected_stop_array_end = rc_services.index("};", protected_stop_array_start)
protected_listener_stops = rc_services[protected_stop_array_start:protected_stop_array_end]
require("#if defined(USE_NAND_FLASH)\n\trequest_rwfs_optware_firewall_revoke,\n#endif" in
        protected_listener_stops,
        "protected-listener stop registry must queue the NAND Optware worker stop")
require("int request_rwfs_optware_firewall_revoke(void);" in rc_header,
        "rc.h must expose the deferred firewall-revocation request")
require("storage_optware_mtd_revoke_resume_allowed" in optware_policy and
        "storage_optware_revoke_resume_allowed" not in optware_policy and
        "restart_pending != 0 && stop_status == 0" in optware_policy and
        "storage_optware_mtd_revoke_resume_allowed(1, EBUSY) == 0" in optware_policy_test and
        "storage_optware_mtd_revoke_resume_allowed(1, -1) == 0" in optware_policy_test,
        "Optware revoke resume policy must fail closed on every stop error")

for path in (
    "trunk/user/rc/src/storage_optware_start_policy.h",
    "trunk/user/rc/src/tests/storage_optware_start_policy.c",
):
    require(workflow.count('      - "' + path + '"') == 2,
            "both Process workflow events must watch " + path)


# Removable Optware revocation runs stop hooks in a bounded private worker.
rc_services = RC_SERVICES.read_text()
revoke_policy = REVOKE_POLICY.read_text()
revoke_test = REVOKE_TEST.read_text()
revoke_caller = REVOKE_CALLER.read_text()
optware_makefile = OPTWARE_MAKEFILE.read_text()
revoke_request = c_function_body(rc_storage, "int request_storage_optware_firewall_revoke(void)")
revoke_start = c_function_body(rc_storage, "static int storage_optware_revoke_start_worker(void)")
revoke_finish = c_function_body(rc_storage, "static int storage_optware_revoke_finish(int result_status)")
revoke_retry = c_function_body(rc_storage, "static void storage_optware_revoke_retry(void)")
protected_stop_array_start = rc_services.index(
    "services_protected_listener_boot_stop_functions[] = {"
)
protected_stop_array_end = rc_services.index("};", protected_stop_array_start)
protected_listener_stops = rc_services[protected_stop_array_start:protected_stop_array_end]
require("storage_optware_revoke_pending=1;" in "".join(revoke_request.split()) and
        "init_schedule_alarm_earliest(1U);" in "".join(revoke_request.split()) and
        "system(" not in revoke_request and "optware_lifecycle_stop_services" not in revoke_request,
        "firewall callback must only queue removable Optware revocation")
require("#if defined(USE_STORAGE)\n\trequest_storage_optware_firewall_revoke,\n#endif" in
        protected_listener_stops,
        "protected-listener stop registry must queue removable Optware teardown")
require(revoke_start.index("fork()") < revoke_start.index("setpgid(child,child)") < revoke_start.index("write(control_pipe[1]") and
        'system("/usr/bin/opt-revoke.sh")' in revoke_start,
        "stop hooks must run only after the private process group is installed")
require("rc_child_signal_reset_status()" in revoke_start and
        "storage_optware_configure_result_pipe(" in revoke_start and
        "storage_optware_configure_control_pipe(" in revoke_start,
        "revoke worker must reset signals and protect result/control descriptors")
require("waitpid(child,&wait_status,WNOHANG)" in "".join(revoke_finish.split()) and
        "storage_optware_revoke_group_signal_allowed(" in revoke_finish and
        "kill(-child,SIGKILL)" in "".join(revoke_finish.split()) and
        revoke_finish.index("waitpid(") < revoke_finish.index("kill(-child,SIGKILL)"),
        "group signal must follow a live direct-child ownership check")
require("storage_optware_start_result_read()" in revoke_retry and
        "storage_optware_revoke_timed_out(" in revoke_retry and
        "services_protected_listener_start_status(" in revoke_retry,
        "runtime revoke must serialize startup, enforce a deadline and recheck authorization")
require("storage_optware_revoke_retry_allowed(storage_optware_revoke_pending,storage_optware_revoke_attempts)" in "".join(revoke_retry.split()) and
        "storage_optware_revoke_start_allowed(storage_optware_revoke_pending," in revoke_retry,
        "removable Optware stop retries must use pending revocation state, including after reauthorization")

require("storage_optware_revoke_resume_allowed(" in revoke_retry and
        "storage_optware_revoke_authorization_poll_required(" in revoke_retry and
        "storage_optware_revoke_complete" in revoke_retry and
        "stop_complete" in revoke_policy and
        "start_result=storage_optware_revoke_start_worker();" in "".join(revoke_retry.split()) and
        "storage_optware_revoke_retry_at=uptime()+STORAGE_OPTWARE_REVOKE_RETRY_SECONDS;" in "".join(revoke_retry.split()) and
        "init_schedule_alarm_earliest(STORAGE_OPTWARE_REVOKE_RETRY_SECONDS);" in revoke_retry,
        "removable Optware revoke must keep authorization polling alive after completion, launch errors and retry exhaustion")
require("init_schedule_alarm_earliest(STORAGE_OPTWARE_REVOKE_RETRY_SECONDS);" in revoke_finish,
        "terminal Optware revoke results must schedule an authorization recheck")

require('nvram_set_int_temp("usb_opt_start",1)' in "".join(c_function_body(rc_storage, "static int storage_optware_revoke_publish_restart(void)").split()),
        "reauthorization must restore the pending removable Optware start marker")
require("optware_lifecycle_lock_try_acquire" in revoke_caller and
        "optware_lifecycle_run_services_checked /opt /opt/etc/init.d stop" in revoke_caller and
        "/proc/mounts" in revoke_caller,
        "revoke script must hold the shared lifecycle lock and use reverse-order stop hooks")
require("cannot release Optware lifecycle lock" in revoke_caller and
        revoke_caller.count("optware_revoke_release_lock") >= 5,
        "runtime revoke must fail closed when lifecycle lock release fails")
require('optware_lifecycle_mount_state "/opt" "/proc/mounts"' in revoke_caller and
        "cannot read a complete /proc/mounts inventory" in revoke_caller and
        "optware_lifecycle_mount_state()" in helper and
        "read_status < 0" in helper and "close_status != 0" in helper and
        "records == 0 || invalid || found > 1" in helper and
        "optware_lifecycle_mount_state /opt \"$mounts_file\"" in lock_test and
        '"$mount_state_status" -eq 2' in lock_test,
        "Optware revoke must use a tested tri-state mount inventory and fail closed on UNKNOWN")


mount_state_start = helper.index("optware_lifecycle_mount_state()")
mount_state_end = helper.index("optware_lifecycle_mount_matches()", mount_state_start)
mount_state_helper = helper[mount_state_start:mount_state_end]
require("next" not in mount_state_helper and
        "NF != 6 || $1 == \"\" || $2 == \"\" || $3 == \"\"" in mount_state_helper and
        "$4 == \"\" || $5 !~ /^[0-9]+$/ || $6 !~ /^[0-9]+$/" in mount_state_helper and
        "else if ($2 == wanted_mountpoint)" in mount_state_helper and
        'for invalid_mounts in empty malformed duplicate bad-dump bad-pass' in lock_test,
        "mount-state awk scanner must validate all six proc-mount fields and reject malformed numeric columns")

for forbidden in ("umount ","ubidetach","swapoff","optware_lifecycle_umount_opt"):
    require(forbidden not in revoke_caller,
            "firewall revocation must not unmount/remount/detach removable storage")
require("$(ROMFSINST) -p +x /usr/bin/opt-revoke.sh" in optware_makefile,
        "firmware must install the removable Optware revoke worker")
revoke_test_compact = "".join(revoke_test.split())
require('#include "storage_optware_start_policy.h"' in revoke_test,
        "MTD revoke regression must include the worker lifecycle policy")
for marker in ("test_revoke_start_gate","test_deadline_and_process_group_ownership",
               "test_retry_and_resume_gates","test_mtd_revoke_worker_completion"):
    require(marker+"();" in revoke_test_compact,
            "revoke policy regression does not execute "+marker)
for marker in ("storage_optware_revoke_hooks_complete(STORAGE_OPTWARE_START_CHILD_SUCCESS,0)",
               "storage_optware_revoke_hooks_complete(STORAGE_OPTWARE_START_CHILD_FAILURE,0)",
               "storage_optware_revoke_hooks_complete(STORAGE_OPTWARE_START_CHILD_SUCCESS,EIO)"):
    require(marker in revoke_test_compact,
            "MTD revoke hook-completion regression missing "+marker)
for marker in ("storage_optware_revoke_authorization_poll_required(1,1,-1)",
               "storage_optware_revoke_authorization_poll_required(1,1,0)",
               "storage_optware_revoke_authorization_poll_required(0,1,1)"):
    require(marker in revoke_test_compact,
            "revoke authorization-poll regression missing "+marker)
for marker in ("STORAGE_OPTWARE_REVOKE_TIMEOUT_SECONDS 30U","STORAGE_OPTWARE_REVOKE_MAX_ATTEMPTS 3U","storage_optware_revoke_group_signal_allowed"):
    require(marker in revoke_policy,"revoke policy is missing "+marker)
for path in ("trunk/user/optware/opt-revoke.sh","trunk/user/rc/src/storage_optware_revoke_policy.h","trunk/user/rc/src/tests/storage_optware_revoke_policy.c"):
    require(workflow.count('      - "'+path+'"')==2,"both Process workflow events must watch "+path)
require("sh -n trunk/user/optware/opt-revoke.sh" in workflow and
        "storage_optware_revoke_policy.c" in workflow,
        "Process workflow must syntax-check and compile/run the revoke policy test")
print("Removable Optware runtime-revocation contracts: PASS")
