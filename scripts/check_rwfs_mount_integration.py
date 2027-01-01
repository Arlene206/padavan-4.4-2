#!/usr/bin/env python3
"""Verify RWFS mount status, UBI postconditions, and Optware readiness wiring."""
from pathlib import Path
import re
ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
common = (RC / "common_ex.c").read_text()
init = (RC / "init.c").read_text()
router = (RC / "rc.c").read_text()
header = (RC / "rc.h").read_text()
policy = (RC / "storage_rwfs_mount_policy.h").read_text()
test = (RC / "tests/storage_rwfs_mount_policy.c").read_text()
presence_policy = (RC / "file_presence_policy.h").read_text()
presence_test = (RC / "tests/file_presence_policy.c").read_text()
start_policy = (RC / "storage_optware_start_policy.h").read_text()
revoke_test = (RC / "tests/storage_optware_revoke_policy.c").read_text()
process_workflow = (ROOT / ".github/workflows/process-lifecycle-regression.yml").read_text()
xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
def body(source, signature):
    start=source.index(signature); opening=source.index("{",start); depth=0
    for pos in range(opening,len(source)):
        if source[pos]=="{": depth+=1
        elif source[pos]=="}":
            depth-=1
            if depth==0: return source[opening+1:pos]
    raise AssertionError("unterminated function: "+signature)
def block(source, marker):
    start=source.index(marker); opening=source.index("{",start); depth=0
    for pos in range(opening,len(source)):
        if source[pos]=="{": depth+=1
        elif source[pos]=="}":
            depth-=1
            if depth==0: return source[opening+1:pos]
    raise AssertionError("unterminated block: "+marker)
mount=body(common,"int mount_rwfs_partition(void)")
start=body(common,"int start_rwfs_optware(void)")
retry=body(common,"int\nretry_rwfs_optware(void)")
unmount=body(common,"umount_rwfs_partition(void)")
prepare=body(common,"rwfs_mount_prepare_mountpoint(")
mount_ubifs=body(common,"rwfs_mount_ubifs(")
attach=body(common,"rwfs_mount_attach_ubi(")
module_probe=body(common,"rwfs_mount_ubi_module_status(")
attachment_probe=body(common,"rwfs_mount_ubi_attachment_status(")
attachment_presence=body(common,"rwfs_ubi_attachment_presence(int mtd_rwfs, int *presence)\n{")
router_init=body(router,"init_router(void)")
router_compact=re.sub(r"\s+"," ",router_init)
# The asynchronous RWFS retry worker is a normal C function definition.
assert re.search(r"(?m)^int\s+retry_rwfs_optware\s*\(", common)
assert not re.search(r"(?m)^int\s+int\s+retry_rwfs_optware\s*\(", common)
assert "mtd_rwfs = mtd_dev_idx(MTD_PART_NAME_RWFS);" in mount
assert "if (mtd_lookup_status != 0)" in mount and "return mtd_lookup_status;" in mount
assert "rc_rwfs_mount_execute(" in mount and "rwfs_mount_ready = 1;" in mount
assert "rwfs_mountpoint_created && rmdir(mp_rwfs) != 0" in mount
assert "errno != ENOENT" in mount
assert 'is_module_loaded_status("ubi")' in module_probe
assert "rwfs_ubi_attachment_presence(mtd_rwfs, presence)" in attachment_probe
assert 'stat("/sys/class/ubi", &st)' in attachment_presence
class_probe = attachment_presence.index('stat("/sys/class/ubi", &st)')
class_status = attachment_presence.index("storage_rwfs_ubi_sysfs_class_status(", class_probe)
device_probe = attachment_presence.index("stat(ubi_path, &st)", class_status)
assert class_probe < class_status < device_probe
assert 'stat("/sys/class", &st)' not in attachment_presence
assert "test_ubi_sysfs_class_status_fails_closed" in test
assert "storage_rwfs_mtd_lookup_status" in policy
assert "test_mtd_lookup_status_preserves_cause" in test

# Both mount and unmount callers must capture errno before logging/cleanup,
# normalize only the expected missing-partition case, and return the cause.
for function, message in (
    (mount, "cannot identify configured RWFS MTD partition"),
    (unmount, "cannot identify RWFS MTD partition; refusing storage persistence"),
):
    lookup = function.index("mtd_rwfs = mtd_dev_idx(MTD_PART_NAME_RWFS);")
    reset = function.rfind("errno = 0;", 0, lookup)
    capture = function.index("mtd_lookup_errno = errno;", lookup)
    status = function.index("storage_rwfs_mtd_lookup_status(", capture)
    status_args = function.index("mtd_rwfs, mtd_lookup_errno", status)
    gate = function.index("if (mtd_lookup_status != 0)", status_args)
    restore_errno = function.index("errno = mtd_lookup_status;", gate)
    log = function.index(message, restore_errno)
    return_status = function.index("return mtd_lookup_status;", log)
    assert 0 <= reset < lookup < capture < status < gate < restore_errno < log < return_status

assert "ubiattach -p /dev/mtd%d -d %d" in attach
assert "lstat(mountpoint, &st)" in prepare and "S_ISLNK(st.st_mode)" in prepare
assert "S_ISDIR(st.st_mode)" in prepare
assert 'mount(device, mountpoint, "ubifs", 0, NULL)' in mount_ubifs
assert "!rwfs_mount_ready" in start
# Normal startup must launch the mount worker, not the revoke-hook worker.
assert "rwfs_optware_start_worker(int revoke_mode)" in common
assert "start_status = rwfs_optware_start_worker(0);" in start
assert "rwfs_optware_start_worker(1)" not in start
assert "if (start_status != 0)" in start
assert "return start_status;" in start

# A failed MTD lookup is an error; only a valid unsupported index is optional.
assert "storage_optware_mtd_start_status" in start_policy
assert "storage_optware_mtd_start_status" in start
assert "test_mtd_lookup_errors_are_not_optional_absence" in revoke_test
assert "storage_optware_mtd_start_status(-1, ENOENT, &start_allowed) == ENOENT" in revoke_test
assert "storage_optware_mtd_start_status(-2, EIO, &start_allowed) == EIO" in revoke_test
assert '"trunk/user/rc/src/storage_optware_start_policy.h"' in process_workflow
assert '"trunk/user/rc/src/tests/storage_optware_revoke_policy.c"' in process_workflow
assert "storage-optware-revoke-policy" in process_workflow
mtd_lookup_reset = start.index("errno = 0;", start.index("mtd_rwfs = mtd_dev_idx") - 80)
mtd_lookup = start.index("mtd_rwfs = mtd_dev_idx(MTD_PART_NAME_RWFS);")
mtd_errno_capture = start.index("mtd_lookup_errno = errno;", mtd_lookup)
mtd_policy = start.index("storage_optware_mtd_start_status(", mtd_errno_capture)
mtd_error = start.index("if (start_status != 0)", mtd_policy)
mtd_log = start.index("cannot identify RWFS MTD partition", mtd_error)
mtd_errno_restore = start.index("errno = start_status;", mtd_log)
mtd_optional = start.index("if (!mtd_start_allowed)", mtd_errno_restore)
mtd_worker = start.index("rwfs_optware_start_worker(0)", mtd_optional)
assert "mtd_rwfs, mtd_lookup_errno, &mtd_start_allowed" in start
assert mtd_lookup_reset < mtd_lookup < mtd_errno_capture < mtd_policy < mtd_error < mtd_log < mtd_errno_restore < mtd_optional < mtd_worker
assert "if (mtd_rwfs < 3)" not in start

# Unexpected mountpoint stat failures must never be collapsed into absence.
start_inspect = start.index("check_if_dir_exist_status(")
start_error = start.index("if (mountpoint_check_status != 0)", start_inspect)
start_mount_log = start.index("cannot inspect RWFS mountpoint", start_error)
start_mount_errno = start.index("errno = mountpoint_check_status;", start_mount_log)
start_return = start.index("return mountpoint_check_status;", start_mount_errno)
start_mtd = start.index("mtd_rwfs = mtd_dev_idx", start_return)
assert start_inspect < start_error < start_mount_log < start_mount_errno < start_return < start_mtd
start_worker = start.index("rwfs_optware_start_worker(0)", start_mtd)
assert start_inspect < start_error < start_return < start_mtd < start_worker
assert "check_if_dir_exist(MP_MTD_RWFS)" not in start
unmount_inspect = unmount.index("check_if_dir_exist_status(")
unmount_error = unmount.index("if (mountpoint_check_status != 0)", unmount_inspect)
unmount_return = unmount.index("return mountpoint_check_status;", unmount_error)
unmount_stop = unmount.index('doSystem("/usr/bin/opt-umount.sh %s %s"', unmount_return)
unmount_call = unmount.index("umount(mp_rwfs)", unmount_stop)
unmount_detach = unmount.index('doSystem("ubidetach -p /dev/mtd%d 2>/dev/null"', unmount_call)
assert unmount_inspect < unmount_error < unmount_return < unmount_stop < unmount_call < unmount_detach
assert "check_if_dir_exist(mp_rwfs)" not in unmount
assert "refusing UBI detach" in unmount
assert "rc_directory_presence_status" in presence_policy
assert "test_unexpected_directory_stat_errors_are_propagated" in presence_test
assert "test_missing_directory_paths_are_optional_absence" in presence_test
assert "int start_rwfs_optware(void);" in header
assert "inline int start_rwfs_optware(void) { return 0; }" in common
assert "inline int mount_rwfs_partition(void) { return 0; }" in common
assert "module_status < 0" in policy
assert "module_status == 0" in policy and "module_status != 1" in policy
attach_pos=policy.index("ops->attach_ubi(context, mtd_index)")
assert attach_pos < policy.index("ops->ubi_attachment_status(context, mtd_index, &presence);",attach_pos)
assert policy.index("ops->prepare_mountpoint(context, mountpoint)") < policy.index("ops->mount_ubifs(context, mtd_index, mountpoint)")
for name in ("test_worker_result_decoder","test_module_states","test_unknown_attachment","test_attach_requires_postcondition","test_no_mount_on_failed_attach","test_mount_errors"): assert name in test
for workflow in (process_workflow,xy_workflow):
    assert '"trunk/user/rc/src/storage_rwfs_mount_policy.h"' in workflow
    assert '"trunk/user/rc/src/tests/storage_rwfs_mount_policy.c"' in workflow
    assert '"scripts/check_rwfs_mount_integration.py"' in workflow
    assert "Compile and run RWFS UBI attach and mount fail-closed policy regression" in workflow
assert "int rwfs_mount_status;" in router_init
assert "rwfs_mount_status = mount_rwfs_partition();" in router_init
assert "boot_services_status = nvram_restore_optional_status;" in router_init
assert "boot_services_status = rc_first_service_start_status(" in router_init
assert "boot_services_status, rwfs_mount_status" in router_compact
assert "boot_services_status, boot_modules_status" in router_compact
restore_merge = router_compact.index("boot_services_status = nvram_restore_optional_status;")
rwfs_merge = router_compact.index("boot_services_status, rwfs_mount_status", restore_merge)
modules_merge = router_compact.index("boot_services_status, boot_modules_status", rwfs_merge)
assert restore_merge < rwfs_merge < modules_merge
router_init_compact = "".join(router_init.split())
assert "intoptware_start_status,optware_start_errno;" in router_init_compact
optware_dispatch = router_init_compact.index("optware_start_status=start_rwfs_optware();")
optware_capture = router_init_compact.index("optware_start_errno=errno;", optware_dispatch)
optware_log = router_init_compact.index(
    '"initialMTDOptwarestartupcouldnotbecompleted(status=%d,errno=%d)"',
    optware_capture,
)
optware_merge = router_init_compact.index(
    "boot_services_status=rc_service_start_status_with_errno(boot_services_status,optware_start_status,optware_start_errno);",
    optware_log,
)
assert (
    "errno=0;optware_start_status=start_rwfs_optware();optware_start_errno=errno;"
    in router_init_compact
)
assert optware_dispatch < optware_capture < optware_log < optware_merge
assert "initial MTD Optware startup could not be completed" in router_init

# Normal startup result handling must keep its independent five-second poll
# armed on every deferred outcome. The worker SIGALRM is only a fast-path hint;
# a missing notification must not strand a pending worker or its retry state.
normal_retry=retry[retry.index("if (!rwfs_optware_start_pending)"):]
def require_poll_before_deferred_return(section, label):
    poll=section.index("rwfs_optware_schedule_result_poll();")
    deferred_return=section.index("return 1;")
    assert poll < deferred_return, label + " must rearm the result poll before returning"
running=block(normal_retry,
    "if (child_result == STORAGE_OPTWARE_START_CHILD_RUNNING)")
unknown=block(normal_retry,
    "if (child_result == STORAGE_OPTWARE_START_CHILD_UNKNOWN)")
backoff=block(normal_retry,
    "if (uptime() < rwfs_optware_retry_at)")
worker_stop=block(normal_retry,"if (stop_status != 0)")
listener_gate=block(normal_retry,"if (start_status != 0)")
for section,label in (
    (running,"running startup worker"),
    (unknown,"unreadable startup result"),
    (backoff,"exponential retry backoff"),
    (worker_stop,"unretired worker group"),
    (listener_gate,"unverified protected-listener authorization"),
):
    require_poll_before_deferred_return(section,label)
worker_launch=normal_retry.index("if (rwfs_optware_start_worker(0) != 0)")
worker_poll=normal_retry.index("rwfs_optware_schedule_result_poll();",worker_launch)
worker_return=normal_retry.index("return 1;",worker_launch)
assert worker_launch < worker_poll < worker_return
assert normal_retry.count("rwfs_optware_schedule_result_poll();") >= 6
result_poll = body(common, "static void\nrwfs_optware_schedule_result_poll(void)")
pid1_alarm_schedule = body(init, "init_schedule_alarm_earliest(unsigned int seconds)")
assert "init_schedule_alarm_earliest(5U);" in result_poll
assert "alarm(" not in result_poll
assert "pid1_signal_alarm_schedule_earliest_with_fallback(" in pid1_alarm_schedule
assert "void init_schedule_alarm_earliest(unsigned int seconds);" in header
print("RWFS Optware result polling uses PID 1's precise earliest-deadline scheduler: PASS")
print("RWFS mount, Optware readiness and every deferred retry poll: PASS")
