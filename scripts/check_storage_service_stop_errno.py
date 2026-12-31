#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "trunk/user/rc/src/services_stor.c").read_text()
policy = (ROOT / "trunk/user/rc/src/storage_service_stop_policy.h").read_text()
optware_policy = (ROOT / "trunk/user/rc/src/storage_optware_start_policy.h").read_text()
test = (ROOT / "trunk/user/rc/src/tests/storage_service_stop_policy.c").read_text()
optware_test = (ROOT / "trunk/user/rc/src/tests/storage_optware_start_policy.c").read_text()
status_policy = (ROOT / "trunk/user/rc/src/service_start_status.h").read_text()
common_source = (ROOT / "trunk/user/rc/src/common_ex.c").read_text()


def body(signature):
    start = source.rindex(signature)
    brace = source.index("{", start)
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


def common_body(signature):
    start = common_source.rindex(signature)
    brace = common_source.index("{", start)
    depth = 0
    for pos in range(brace, len(common_source)):
        if common_source[pos] == "{":
            depth += 1
        elif common_source[pos] == "}":
            depth -= 1
            if depth == 0:
                return common_source[brace + 1:pos]
    raise AssertionError("unterminated common function: " + signature)


# Eject-all enters after a successful inventory read, which may leave errno
# from internal probes. Give the stop preflight a clean errno baseline.
eject_all = "".join(body("int\nsafe_remove_all_stor_devices_with_snapshot(").split())
eject_stop = eject_all.index("stop_status=stop_stor_apps();")
eject_stop_reset = eject_all.rfind("errno=0;", 0, eject_stop)
eject_stop_capture = eject_all.index("saved_errno=errno?errno:EIO;", eject_stop)
eject_rollback = eject_all.index("storage_rollback_stor_apps_after_stop_failure(", eject_stop_capture)
assert eject_stop_reset < eject_stop < eject_stop_capture < eject_rollback

# Firewall refresh is a separate stop stage. Do not report errno left by a
# successfully stopped daemon when restart_firewall() fails without errno.
stop_apps = "".join(body("int\nstop_stor_apps(void)").split())
stop_firewall = stop_apps.index("firewall_status=restart_firewall();")
stop_firewall_reset = stop_apps.rfind("errno=0;", 0, stop_firewall)
stop_firewall_capture = stop_apps.index(
    "first_error_errno=errno>0?errno:EIO;", stop_firewall
)
stop_firewall_log = stop_apps.index(
    'logmessage("Storage","firewall/UPnPrefreshfailedafterstoragestop(status=%d)",',
    stop_firewall_capture,
)
assert stop_firewall_reset < stop_firewall < stop_firewall_capture < stop_firewall_log

nfs = "".join(body("stop_nfsd_locked(void)").split())
assert nfs.index("errno=0;") < nfs.index('status=eval("/usr/bin/nfsd.sh","stop");') < nfs.index(
    "errno=rc_service_stop_failure_errno(status,errno);"
)
assert nfs.endswith("returnstatus;")

# Storage lock failures must be captured before logmessage()/syslog and
# restored afterward. NFS/FTP/Samba wrappers return -1; the media-server
# restart APIs return the normalized positive errno as their status.
for signature, diagnostic, return_token in (
    ("restart_ftpd(void)", 'logmessage("FTPserver","cannotacquirestorageoperationlock;refusingFTPrestart")', "return-1;"),
    ("restart_smbd(void)", 'logmessage("SambaServer","cannotacquirestorageoperationlock;refusingSambarestart")', "return-1;"),
    ("stop_nfsd(void)", 'logmessage("Storage","cannotacquirestorageoperationlock;refusingNFSstop")', "return-1;"),
    ("run_nfsd(void)", 'logmessage("Storage","cannotacquirestorageoperationlock;refusingNFSstart")', "return-1;"),
    ("reload_nfsd(void)", 'logmessage("Storage","cannotacquirestorageoperationlock;refusingNFSreload")', "return-1;"),
    ("restart_nfsd(void)", 'logmessage("Storage","cannotacquirestorageoperationlock;refusingNFSrestart")', "return-1;"),
    ("restart_dms(int force_rescan)", 'logmessage("MiniDLNA","cannotacquirestorageoperationlock;refusingrestart")', "returnlock_errno;"),
    ("restart_itunes(void)", 'logmessage("Firefly","cannotacquirestorageoperationlock;refusingrestart")', "returnlock_errno;"),
    ("restart_torrent(void)", 'logmessage("Transmission","cannotacquirestorageoperationlock;refusingrestart")', "returnlock_errno;"),
    ("restart_aria(void)", 'logmessage("Aria","cannotacquirestorageoperationlock;refusingrestart")', "returnlock_errno;"),
):
    public_operation = "".join(body(signature).split())
    lock_capture = public_operation.index("intlock_errno=errno>0?errno:EIO;")
    lock_log = public_operation.index(diagnostic)
    lock_restore = public_operation.index(
        "rc_service_lifecycle_restore_errno(lock_errno);", lock_log
    )
    lock_return = public_operation.index(return_token, lock_restore)
    assert lock_capture < lock_log < lock_restore < lock_return

# FTP restart must keep the first failed stage's errno across diagnostics and
# the storage-lock release; compensated stop errors do not fail the restart.
ftp_restart = "".join(body("restart_ftpd(void)").split())
ftp_enable = ftp_restart.index("if(ftp_read_enabled_status(&ftp_enabled)!=0)")
ftp_enable_capture = ftp_restart.index("restart_errno=errno>0?errno:EIO;", ftp_enable)
ftp_enable_log = ftp_restart.index('logmessage("FTPserver",', ftp_enable_capture)
ftp_preflight = ftp_restart.index("restart_errno=preflight_status>0?preflight_status:EIO;")
ftp_stop = ftp_restart.index("stop_status=stop_ftp_locked(&final_presence);")
ftp_stop_error = ftp_restart.index("restart_errno=errno>0?errno:EIO;", ftp_stop)
ftp_stop_log = ftp_restart.index('logmessage("FTPserver",', ftp_stop_error)
ftp_start = ftp_restart.index("start_status=run_ftp_with_enable_state(NULL,ftp_enabled);")
ftp_start_errno = ftp_restart.index("start_errno=rc_service_start_failure_errno(start_status,errno);", ftp_start)
ftp_start_log = ftp_restart.index('logmessage("FTPserver",', ftp_start_errno)
ftp_probe = ftp_restart.index("restart_presence=is_ftp_run();")
ftp_fw = ftp_restart.index("firewall_status=restart_firewall();", ftp_probe)
ftp_fw_errno = ftp_restart.index("firewall_errno=rc_service_start_failure_errno(firewall_status,errno);", ftp_fw)
ftp_unknown = ftp_restart.index("restart_errno=probe_status;", ftp_fw_errno)
ftp_out_capture = ftp_restart.index("if(restart_status!=0&&restart_errno==0)restart_errno=errno>0?errno:EIO;")
ftp_unlock = ftp_restart.index("file_unlock(storage_lock);", ftp_out_capture)
ftp_restore = ftp_restart.index("rc_service_lifecycle_restore_errno(restart_errno);", ftp_unlock)
ftp_return = ftp_restart.index("returnrestart_status;", ftp_restore)
assert ftp_enable < ftp_enable_capture < ftp_enable_log < ftp_preflight < ftp_stop
assert ftp_stop < ftp_stop_error < ftp_stop_log
assert ftp_start < ftp_start_errno < ftp_start_log
assert ftp_probe < ftp_fw < ftp_fw_errno < ftp_unknown
assert ftp_out_capture < ftp_unlock < ftp_restore < ftp_return

ftp = "".join(body("stop_ftp_locked(int *final_presence)").split())
assert ftp.index("errno=0;status=kill_services(") < ftp.index(
    "stop_errno=rc_service_stop_failure_errno(status,errno);"
)
assert "failure_errno=storage_service_stop_failure_errno(status,stop_errno,final_state,probe_errno);" in ftp
ftp_log = ftp.index('logmessage("FTPserver",')
ftp_restore = ftp.index("rc_service_lifecycle_restore_errno(failure_errno);", ftp_log)
ftp_return = ftp.index("returnresult;", ftp_restore)
assert ftp_log < ftp_restore < ftp_return

samba = "".join(body("stop_samba_locked(int force_stop)").split())
assert samba.index("errno=0;stop_status=kill_services(") < samba.index(
    "stop_errno=rc_service_stop_failure_errno(stop_status,errno);"
)
stop_log = samba.index('logmessage("SambaServer","oneormorerequestedSambadaemonsdidnotstop")')
stop_restore = samba.index("rc_service_lifecycle_restore_errno(stop_errno);", stop_log)
stop_return = samba.index("returnstop_status;", stop_restore)
assert stop_log < stop_restore < stop_return

# A failed Samba absence inventory must survive snapshot release and logging.
samba_absence = "".join(body("samba_require_daemon_absent(const char *daemon, const char *stage)").split())
absence_status = samba_absence.index("status=samba_process_require_absent(state,scan_error);")
absence_capture = samba_absence.index("failure_errno=errno>0?errno:EIO;", absence_status)
absence_release = samba_absence.index("process_snapshot_release(&snapshot);", absence_capture)
absence_log = samba_absence.index('logmessage("SambaServer",', absence_release)
absence_restore = samba_absence.index("rc_service_lifecycle_restore_errno(failure_errno);", absence_log)
absence_return = samba_absence.index("returnstatus;", absence_restore)
assert absence_status < absence_capture < absence_release < absence_log < absence_restore < absence_return
assert "daemon,stage?stage:\"\",failure_errno);" in samba_absence

# Samba and MiniDLNA restart failures must retain their primary errno across
# diagnostics and storage-lock release, just like the standalone stop APIs.
samba_restart = "".join(body("int restart_smbd(void)").split())
samba_out_capture = samba_restart.index("if(restart_status!=0&&restart_errno==0)restart_errno=errno>0?errno:EIO;")
samba_out_unlock = samba_restart.index("file_unlock(storage_lock);", samba_out_capture)
samba_out_restore = samba_restart.index("rc_service_lifecycle_restore_errno(restart_errno);", samba_out_unlock)
samba_out_return = samba_restart.index("returnrestart_status;", samba_out_restore)
assert samba_out_capture < samba_out_unlock < samba_out_restore < samba_out_return
assert "restart_errno=rc_service_start_failure_errno(samba_status,errno);" in samba_restart
assert 'restart_errno=errno>0?errno:EIO;' in samba_restart
assert samba_restart.index("restart_errno=errno>0?errno:EIO;", samba_restart.index('samba_require_daemon_absent("smbd"')) < samba_restart.index("gotoout;", samba_restart.index('samba_require_daemon_absent("smbd"'))

dms_restart = "".join(body("int restart_dms(int force_rescan)").split())
dms_out_capture = dms_restart.index("if(restart_status!=0&&restart_errno==0)restart_errno=errno>0?errno:EIO;")
dms_out_unlock = dms_restart.index("file_unlock(storage_lock);", dms_out_capture)
dms_out_restore = dms_restart.index("rc_service_lifecycle_restore_errno(restart_errno);", dms_out_unlock)
dms_out_return = dms_restart.index("returnrestart_status;", dms_out_restore)
assert dms_out_capture < dms_out_unlock < dms_out_restore < dms_out_return
assert "restart_errno=stop_probe_errno>0?stop_probe_errno:EIO;" in dms_restart
assert "restart_errno=EBUSY;" in dms_restart
assert "restart_errno=rc_service_start_failure_errno(restart_status,errno);" in dms_restart

stopped = "".join(body("stop_dms_locked(void)").split())
assert stopped.index("errno=0;command_status=kill_services(") < stopped.index(
    "command_errno=rc_service_stop_failure_errno(command_status,errno);"
)
assert "final_state=is_dms_run();" in stopped
assert "probe_errno=errno;" in stopped
assert "errno=storage_service_stop_failure_errno(command_status,command_errno,final_state,probe_errno);" in stopped

# Firefly owns an executable- and start-time-validated PID-file stop command.
# The RC caller must not regress to name-wide kill_services() signaling.
stopped = "".join(body("stop_itunes_locked(void)").split())
assert 'errno=0;command_status=eval("/usr/bin/mt-daapd","-k");' in stopped
assert stopped.index('errno=0;command_status=eval("/usr/bin/mt-daapd","-k");') < stopped.index(
    "command_errno=errno;"
)
assert "storage_wait_for_firefly_daemon_absence()" in stopped
assert "final_state=is_itunes_run();" in stopped
assert "probe_errno=errno;" in stopped
assert "errno=storage_service_stop_failure_errno(command_status,command_errno,final_state,probe_errno);" in stopped
assert "kill_services(" not in stopped

# Transmission and Aria2 both delegate stop to strict shell identity controllers.
transmission_probe = "".join(body("is_torrent_run(void)").split())
assert 'command_status=eval("/usr/bin/transmission.sh","status");' in transmission_probe
assert "returnPROCESS_PRESENCE_RUNNING;" in transmission_probe
assert "returnPROCESS_PRESENCE_ABSENT;" in transmission_probe
assert "returnPROCESS_PRESENCE_UNKNOWN;" in transmission_probe
transmission_stopped = "".join(body("stop_torrent_locked(void)").split())
assert 'errno=0;command_status=eval("/usr/bin/transmission.sh","stop");' in transmission_stopped
assert transmission_stopped.index('errno=0;command_status=eval("/usr/bin/transmission.sh","stop");') < transmission_stopped.index(
    "command_errno=rc_service_stop_failure_errno(command_status,errno);"
)
assert "final_state=is_torrent_run();" in transmission_stopped
assert "probe_errno=errno;" in transmission_stopped
assert "errno=storage_service_stop_failure_errno(command_status,command_errno,final_state,probe_errno);" in transmission_stopped
assert "kill_services(" not in transmission_stopped

# Aria2 deliberately uses its stricter executable/config/argv identity gate.
aria_probe = "".join(body("is_aria_run(void)").split())
assert 'command_status=eval("/usr/bin/aria.sh","status");' in aria_probe
aria_stopped = "".join(body("stop_aria_locked(void)").split())
assert 'errno=0;command_status=eval("/usr/bin/aria.sh","stop");' in aria_stopped
assert aria_stopped.index('errno=0;command_status=eval("/usr/bin/aria.sh","stop");') < aria_stopped.index(
    "command_errno=rc_service_stop_failure_errno(command_status,errno);"
)
assert "final_state=is_aria_run();" in aria_stopped
assert "probe_errno=errno;" in aria_stopped
assert "errno=storage_service_stop_failure_errno(command_status,command_errno,final_state,probe_errno);" in aria_stopped
assert "kill_services(" not in aria_stopped

# Legacy stop APIs return -1 and use errno as the authoritative reason.
# Keep process-inventory and final-stop errors stable across diagnostics.
for signature, unknown_text, stop_text in (
    ("stop_dms_locked(void)",
     "refusingname-widestopbecausedaemonpresenceisunknown(errno=%d)",
     "daemondidnotstopcleanlyorprocessstateisunknown(errno=%d)"),
    ("stop_itunes_locked(void)",
     "refusingPID-filestopbecausedaemonexecutableidentityisunknown(errno=%d)",
     "daemondidnotstopcleanlyorprocessstateisunknown(errno=%d)"),
    ("stop_torrent_locked(void)",
     "refusingstopbecausedaemonidentityisunknown(errno=%d)",
     "daemondidnotstopcleanlyorprocessidentityisunknown(errno=%d)"),
    ("stop_aria_locked(void)",
     "refusingstopbecausedaemonidentityisunknown(errno=%d)",
     "daemondidnotstopcleanlyorprocessstateisunknown(errno=%d)"),
):
    stop_body = "".join(body(signature).split())
    for diagnostic in (unknown_text, stop_text):
        log_at = stop_body.index(diagnostic)
        restore_at = stop_body.index(
            "rc_service_lifecycle_restore_errno(failure_errno);", log_at
        )
        return_at = stop_body.index("return-1;", restore_at)
        assert log_at < restore_at < return_at
    assert "failure_errno=storage_service_stop_failure_errno(command_status,command_errno,final_state,probe_errno);" in stop_body

# The public MiniDLNA wrapper must preserve helper errno across storage-lock release.
dms_public_stop = "".join(body("stop_dms(void)").split())
dms_lock_failure = dms_public_stop.index("lock_errno=errno>0?errno:EIO;")
dms_lock_log = dms_public_stop.index(
    'logmessage("MiniDLNA","cannotacquirestorageoperationlock;refusingstandalonestop")'
)
dms_lock_restore = dms_public_stop.index(
    "rc_service_lifecycle_restore_errno(lock_errno);", dms_lock_log
)
assert dms_lock_failure < dms_lock_log < dms_lock_restore < dms_public_stop.index("return-1;", dms_lock_restore)
dms_stop_call = dms_public_stop.index("status=stop_dms_locked();")
dms_capture = dms_public_stop.index("status_errno=errno>0?errno:EIO;", dms_stop_call)
dms_unlock = dms_public_stop.index("file_unlock(storage_lock);", dms_capture)
dms_restore = dms_public_stop.index("rc_service_lifecycle_restore_errno(status_errno);", dms_unlock)
assert dms_stop_call < dms_capture < dms_unlock < dms_restore < dms_public_stop.index("returnstatus;", dms_restore)

# Firefly, Transmission and Aria2 must preserve locked-helper errno through
# storage-lock release, and retain lock-acquisition errno across diagnostics.
for public_signature, locked_call, daemon, diagnostic in (
    ("stop_itunes(void)", "stop_itunes_locked();", "Firefly",
     'logmessage("Firefly","cannotacquirestorageoperationlock;refusingstandalonestop")'),
    ("stop_torrent(void)", "stop_torrent_locked();", "Transmission",
     'logmessage("Transmission","cannotacquirestorageoperationlock;refusingstandalonestop")'),
    ("stop_aria(void)", "stop_aria_locked();", "Aria",
     'logmessage("Aria","cannotacquirestorageoperationlock;refusingstandalonestop")'),
):
    public_stop = "".join(body(public_signature).split())
    lock_capture = public_stop.index("lock_errno=errno>0?errno:EIO;")
    lock_log = public_stop.index(diagnostic)
    lock_restore = public_stop.index("rc_service_lifecycle_restore_errno(lock_errno);", lock_log)
    assert lock_capture < lock_log < lock_restore < public_stop.index("return-1;", lock_restore)
    stop_call = public_stop.index("status=" + locked_call)
    stop_capture = public_stop.index("status_errno=errno>0?errno:EIO;", stop_call)
    unlock = public_stop.index("file_unlock(storage_lock);", stop_capture)
    restore = public_stop.index("rc_service_lifecycle_restore_errno(status_errno);", unlock)
    assert stop_call < stop_capture < unlock < restore < public_stop.index("returnstatus;", restore)

# Firefly, Transmission and Aria2 restart failures must preserve the first
# preflight/stop/start/probe/firewall errno across diagnostics and file_unlock().
for signature, stop_call, probe_call, start_call in (
    ("restart_itunes(void)", "stop_itunes_locked();", "stop_presence=is_itunes_run();",
     "restart_status=run_itunes_with_enable_state(service_enabled);"),
    ("restart_torrent(void)", "stop_torrent_locked();", "stop_presence=is_torrent_run();",
     "restart_status=run_torrent_with_enable_state(&daemon_started,service_enabled);"),
    ("restart_aria(void)", "stop_aria_locked();", "stop_presence=is_aria_run();",
     "restart_status=run_aria_with_enable_state(&daemon_started,service_enabled);"),
):
    operation = "".join(body(signature).split())
    preflight = operation.index("restart_errno=preflight_status>0?preflight_status:EIO;")
    preflight_log = operation.index("logmessage(", preflight)
    stop = operation.index("stop_status=" + stop_call)
    stop_errno = operation.index("stop_errno=errno;", stop)
    probe = operation.index(probe_call, stop_errno)
    probe_errno = operation.index("stop_probe_errno=errno;", probe)
    stop_unknown_errno = operation.index(
        "restart_errno=stop_probe_errno>0?stop_probe_errno:EIO;", probe_errno
    )
    stop_running_errno = operation.index("restart_errno=EBUSY;", stop_unknown_errno)
    stop_command_errno = operation.index(
        "restart_errno=stop_errno>0?stop_errno:EIO;", stop_running_errno
    )
    stop_log = operation.index("logmessage(", stop_command_errno)
    start = operation.index(start_call)
    start_errno = operation.index(
        "restart_errno=rc_service_start_failure_errno(restart_status,errno);",
        start,
    )
    out_capture = operation.index(
        "if(restart_status!=0&&restart_errno==0)restart_errno=rc_service_start_failure_errno(restart_status,errno);"
    )
    unlock = operation.index("file_unlock(storage_lock);", out_capture)
    restore = operation.index("rc_service_lifecycle_restore_errno(restart_errno);", unlock)
    ret = operation.index("returnrestart_status;", restore)
    assert preflight < preflight_log < stop < stop_errno < probe < probe_errno
    assert probe_errno < stop_unknown_errno < stop_running_errno < stop_command_errno < stop_log
    assert start < start_errno < out_capture < unlock < restore < ret
    assert "restart_status=preflight_status;" in operation
    assert "restart_status=stop_status;" in operation

for signature, daemon in (
    ("restart_torrent(void)", "Transmission"),
    ("restart_aria(void)", "Aria"),
):
    operation = "".join(body(signature).split())
    after_probe = operation.index(
        "is_run_after=is_" + ("torrent" if daemon == "Transmission" else "aria") + "_run();"
    )
    probe_errno = operation.index("restart_probe_errno=errno;", after_probe)
    unknown = operation.index("restart_errno=probe_status;", probe_errno)
    firewall = operation.index("firewall_status=restart_firewall();", probe_errno)
    firewall_errno = operation.index(
        "firewall_errno=rc_service_start_failure_errno(firewall_status,errno);",
        firewall,
    )
    firewall_log = operation.index("logmessage(", firewall_errno)
    assert after_probe < probe_errno < unknown
    assert firewall < firewall_errno < firewall_log
    assert operation.index("if(restart_errno==0)restart_errno=firewall_errno;", firewall_errno) < firewall_log

firefly_restart = "".join(body("restart_itunes(void)").split())
assert "rc_service_start_failure_errno(restart_status,errno);" in firefly_restart
assert "rc_service_lifecycle_restore_errno(restart_errno);" in firefly_restart
assert "file_unlock(storage_lock);" in firefly_restart

samba_start = "".join(body("samba_ensure_daemon(const char *daemon,").split())
for diagnostic in (
    "%sprocessstateUNKNOWN;refusingstart/reload(errno=%d)",
    "%sinventoryUNKNOWNbeforelaunch(errno=%d)",
    "%sappearedbeforelaunch;refusingduplicate(errno=%d)",
):
    log_at = samba_start.index(diagnostic)
    restore_at = samba_start.index(
        "rc_service_lifecycle_restore_errno(failure_errno);", log_at
    )
    return_at = samba_start.index("return-1;", restore_at)
    assert log_at < restore_at < return_at

safe_unmount = "".join(body("umount_stor_path_range(disk_info_t *disks_info,").split())
safe_invalid_log = safe_unmount.index(
    "cannotinspectstoragetopologybeforesaferemoval"
)
safe_invalid_restore = safe_unmount.index(
    "rc_service_lifecycle_restore_errno(EINVAL);", safe_invalid_log
)
assert safe_invalid_restore < safe_unmount.index("return-1;", safe_invalid_restore)

optware_async = "".join(body("storage_optware_start_async(void)").split())
for diagnostic in (
    "deferringremovable-storageOptwarestartupuntilrouterfirewallauthorizationisverified(status=%d)",
    "cannotcreatedeferredOptwarestartupresultpipe(errno%d)",
    "cannotlaunchdeferredOptwarestartupworker(errno%d)",
):
    log_at = optware_async.index(diagnostic)
    restore_at = optware_async.index(
        "rc_service_lifecycle_restore_errno(failure_errno);", log_at
    )
    return_at = optware_async.index("return-1;", restore_at)
    assert log_at < restore_at < return_at
assert "failure_errno=errno>0?errno:EIO;" in optware_async
assert "close(pipe_fd[0]);close(pipe_fd[1]);rc_service_lifecycle_restore_errno(failure_errno);return-1;" in optware_async

compact_policy = "".join(policy.split())
assert "command_errno>0?command_errno:EIO" in compact_policy
assert "switch(final_presence)" in compact_policy
assert "casePROCESS_PRESENCE_RUNNING:returnEBUSY;" in compact_policy
assert "casePROCESS_PRESENCE_UNKNOWN:returnfinal_errno>0?final_errno:EIO;" in compact_policy
assert "rc_service_stop_failure_errno" in status_policy
for marker in (
    "stop command errno wins over later probe",
    "errno-less shell stop failure becomes EIO",
    "successful command with daemon still running",
    "unknown final inventory preserves probe errno",
    "invalid final inventory fails closed",
):
    assert marker in test


# start_stor_apps() continues attempting later independent daemons after a
# failure, so it must retain the first failure's errno across logging/probes.
start_apps = "".join(body("int\nstart_stor_apps(void)").split())
assert "intfirst_error_errno=0;" in start_apps
start_operations = (
    "service_status=run_ftp_with_start_state(&ftp_run_started);",
    "service_status=run_samba();",
    "service_status=run_nfsd_locked();",
    "service_status=run_dms(0);",
    "service_status=run_itunes_with_start_state();",
    "service_status=run_torrent_with_start_state(&torrent_run_started);",
    "service_status=run_aria_with_start_state(&aria_run_started);",
)
for operation in start_operations:
    operation_pos = start_apps.index(operation)
    reset_pos = start_apps.rfind("errno=0;", 0, operation_pos)
    capture_pos = start_apps.index(
        "first_error_errno=rc_first_service_start_errno(first_error_errno,service_status,errno);",
        operation_pos,
    )
    assert reset_pos < operation_pos < capture_pos
    next_merge = start_apps.index(
        "start_status=rc_first_service_start_status(start_status,service_status);",
        capture_pos,
    )
    assert capture_pos < next_merge
    diagnostic = start_apps.find("logmessage(", operation_pos, next_merge)
    if diagnostic >= 0:
        assert capture_pos < diagnostic

firewall_start = start_apps.index("firewall_status=restart_firewall();")
firewall_reset = start_apps.rfind("errno=0;", 0, firewall_start)
firewall_capture = start_apps.index(
    "first_error_errno=rc_first_service_start_errno(first_error_errno,firewall_status,errno);",
    firewall_start,
)
firewall_merge = start_apps.index(
    "start_status=rc_first_service_start_status(start_status,firewall_status);",
    firewall_capture,
)
assert firewall_reset < firewall_start < firewall_capture < firewall_merge
assert "if(start_status!=0)rc_service_lifecycle_restore_errno(first_error_errno);" in start_apps
assert start_apps.index("rc_service_lifecycle_restore_errno(first_error_errno);") < start_apps.index("returnstart_status;")
assert "staticinlineintrc_first_service_start_errno(intfirst_errno,intnext_status,intnext_errno)" in "".join(status_policy.split())
for marker in (
    "Capture the first storage start errno",
    "later service failure must not replace",
    "Positive status-returning services own their status",
    "errno-less negative launch status is normalized",
):
    assert marker in test


# MTD Optware stop APIs return errno-style statuses. Preserve operation errno
# across both SIGCHLD-mask diagnostics and the final worker/group summary.
optware_stop = "".join(common_body("int\nstop_rwfs_optware(void)").split())
sigblock = optware_stop.index("if(sigprocmask(SIG_BLOCK,&child_mask,&old_mask)!=0){")
sigblock_capture = optware_stop.index("stop_status=errno>0?errno:EIO;", sigblock)
sigblock_log = optware_stop.index(
    "".join('logmessage(LOGNAME,"cannot block SIGCHLD while stopping MTD Optware startup (errno %d)",stop_status);'.split()),
    sigblock_capture,
)
sigblock_restore = optware_stop.index(
    "rc_service_lifecycle_restore_errno(stop_status);", sigblock_log
)
sigblock_return = optware_stop.index("returnstop_status;", sigblock_restore)
assert sigblock < sigblock_capture < sigblock_log < sigblock_restore < sigblock_return

final_result = optware_stop.rindex(
    "result=storage_optware_stop_policy_result(worker_presence,group_presence,stop_status);"
)
result_errno = optware_stop.index(
    "saved_errno=storage_optware_stop_result_errno(result);", final_result
)
final_log = optware_stop.index(
    "".join('logmessage(LOGNAME,"MTD Optware startup worker stop incomplete'.split()),
    result_errno,
)
final_restore = optware_stop.index(
    "rc_service_lifecycle_restore_errno(saved_errno);", final_log
)
final_return = optware_stop.index("returnresult;", final_restore)
assert final_result < result_errno < final_log < final_restore < final_return
assert "storage_optware_stop_result_errno(intresult)" in "".join(optware_policy.split())
# Worker launch preflight errors must be explicit errno-style failures too.
start_worker = "".join(
    common_body("rwfs_optware_start_worker(int revoke_mode)").split()
)
busy_guard = start_worker.index(
    "if(rwfs_optware_result_fd>=0||rwfs_optware_control_fd>=0||rwfs_optware_worker_pid>0){"
)
busy_errno = start_worker.index("errno=EBUSY;", busy_guard)
busy_return = start_worker.index("return-1;", busy_errno)
assert busy_guard < busy_errno < busy_return

command_errno_reset = start_worker.index("errno=0;")
command_format = start_worker.index("command_len=snprintf(", command_errno_reset)
command_errno_map = start_worker.index(
    "saved_errno=storage_optware_start_command_errno(command_len,(int)sizeof(command),errno);",
    command_format,
)
command_failure = start_worker.index("if(saved_errno!=0){", command_errno_map)
format_diagnostic = start_worker.index(
    "".join('logmessage(LOGNAME,"cannot format MTD Optware startup command (errno %d)"'.split()),
    command_failure,
)
length_diagnostic = start_worker.index(
    "".join('logmessage(LOGNAME,"MTD Optware startup command is too long (errno %d)"'.split()),
    format_diagnostic,
)
command_errno_restore = start_worker.index(
    "rc_service_lifecycle_restore_errno(saved_errno);", length_diagnostic
)
command_failure_return = start_worker.index("return-1;", command_errno_restore)
assert (
    command_errno_reset < command_format < command_errno_map < command_failure
    < format_diagnostic < length_diagnostic < command_errno_restore
    < command_failure_return
)
assert "storage_optware_start_command_errno(intcommand_len,intcommand_capacity,intformat_errno)" in "".join(optware_policy.split())
for marker in (
    "storage_optware_start_command_errno(0, 128, 0) == 0",
    "storage_optware_start_command_errno(127, 128, 0) == 0",
    "storage_optware_start_command_errno(128, 128, 0) == E2BIG",
    "storage_optware_start_command_errno(-1, 128, EILSEQ) == EILSEQ",
    "storage_optware_start_command_errno(-1, 128, 0) == EIO",
    "storage_optware_start_command_errno(0, 0, 0) == EINVAL",
):
    assert marker in optware_test

for marker in (
    "storage_optware_stop_result_errno(0) == 0",
    "storage_optware_stop_result_errno(EBUSY) == EBUSY",
    "storage_optware_stop_result_errno(ETIMEDOUT) == ETIMEDOUT",
    "storage_optware_stop_result_errno(-1) == EIO",
):
    assert marker in optware_test

# Deferred storage startup must preserve the first lock/inventory errno across
# logging and storage-lock release. Both failures return -1, so errno is the
# only way the PID 1 deferred retry path can retain the actual cause.
mount_inventory = "".join(
    body("storage_has_mounted_devices(const char *operation)").split()
)
mount_inventory_reset = mount_inventory.index("errno=0;mount_count=count_stor_mountpoint();")
mount_inventory_failure = mount_inventory.index(
    "if(!storage_mount_inventory_is_complete(mount_count)){"
)
mount_inventory_errno = mount_inventory.index(
    "mount_errno=errno>0?errno:EIO;", mount_inventory_failure
)
mount_inventory_log = mount_inventory.index(
    'logmessage("Storage",', mount_inventory_errno
)
mount_inventory_restore = mount_inventory.index(
    "rc_service_lifecycle_restore_errno(mount_errno);", mount_inventory_log
)
mount_inventory_return = mount_inventory.index("return-1;", mount_inventory_restore)
assert (
    mount_inventory_reset < mount_inventory_failure < mount_inventory_errno
    < mount_inventory_log < mount_inventory_restore < mount_inventory_return
)

deferred_start = "".join(body("try_start_stor_apps(void)").split())
storage_lock = deferred_start.index(
    "storage_lock=storage_operation_lock_acquire(file_lock);"
)
lock_failure = deferred_start.index("if(storage_lock==-1){", storage_lock)
lock_errno = deferred_start.index("storage_errno=errno>0?errno:EIO;", lock_failure)
lock_log = deferred_start.index('logmessage("Storage",', lock_errno)
lock_restore = deferred_start.index(
    "rc_service_lifecycle_restore_errno(storage_errno);", lock_log
)
lock_return = deferred_start.index("return-1;", lock_restore)
mount_call = deferred_start.index(
    'mounted_devices=storage_has_mounted_devices("startingstorageapplications");'
)
mount_failure = deferred_start.index("if(mounted_devices<0){", mount_call)
mount_errno = deferred_start.index(
    "storage_errno=errno>0?errno:EIO;", mount_failure
)
mount_unlock = deferred_start.index("file_unlock(storage_lock);", mount_errno)
mount_restore = deferred_start.index(
    "rc_service_lifecycle_restore_errno(storage_errno);", mount_unlock
)
mount_return = deferred_start.index("return-1;", mount_restore)
assert (
    storage_lock < lock_failure < lock_errno < lock_log < lock_restore
    < lock_return < mount_call < mount_failure < mount_errno
    < mount_unlock < mount_restore < mount_return
)

# The integrated hotplug starter can fail with status -1 and a useful errno.
# Its diagnostic and later storage unlock must not replace that primary cause.
integrated_start = "".join(body("try_start_stor_apps(void)").split())
integrated_call = integrated_start.index(
    "errno=0;integrated_start_status=start_stor_apps();"
)
integrated_marker_errno = integrated_start.index(
    "integrated_start_errno=marker_status>0?marker_status:EIO;",
    integrated_call,
)
integrated_failure_errno = integrated_start.index(
    "integrated_start_errno=rc_service_start_failure_errno(integrated_start_status,errno);",
    integrated_marker_errno,
)
integrated_failure_log = integrated_start.index(
    'logmessage("Storage","integratedstorageapplicationstartupfailed;',
    integrated_failure_errno,
)
integrated_unlock = integrated_start.index("file_unlock(storage_lock);", integrated_failure_log)
integrated_unlock_restore = integrated_start.index(
    "rc_service_lifecycle_restore_errno(integrated_start_errno);", integrated_unlock
)
ack_result = integrated_start.index(
    "result_status=rc_first_service_start_status(integrated_start_status,ack_status);",
    integrated_unlock_restore,
)
ack_restore = integrated_start.index(
    "rc_service_lifecycle_restore_errno(integrated_start_errno);", ack_result
)
ack_return = integrated_start.index("returnresult_status;", ack_restore)
child_result = integrated_start.index(
    "result_status=rc_first_service_start_status(integrated_start_status,need_optware?-1:0);",
    ack_return,
)
child_restore = integrated_start.index(
    "rc_service_lifecycle_restore_errno(integrated_start_errno);", child_result
)
child_return = integrated_start.index("returnresult_status;", child_restore)
no_optware = integrated_start.index("if(!need_optware){", child_return)
no_optware_restore = integrated_start.index(
    "rc_service_lifecycle_restore_errno(integrated_start_errno);", no_optware
)
no_optware_return = integrated_start.index(
    "returnintegrated_start_status;", no_optware_restore
)
async_failure = integrated_start.index(
    "if(storage_optware_start_async()!=0){", no_optware_return
)
async_restore = integrated_start.index(
    "rc_service_lifecycle_restore_errno(integrated_start_errno);", async_failure
)
async_return = integrated_start.index("returnresult_status;", async_restore)
final_result = integrated_start.rindex(
    "result_status=rc_first_service_start_status(integrated_start_status,1);"
)
final_restore = integrated_start.index(
    "rc_service_lifecycle_restore_errno(integrated_start_errno);", final_result
)
final_return = integrated_start.index("returnresult_status;", final_restore)
assert (
    integrated_call < integrated_failure_errno < integrated_failure_log
    < integrated_unlock < integrated_unlock_restore < ack_result
    < ack_restore < ack_return < child_result < child_restore < child_return
    < no_optware < no_optware_restore < no_optware_return < async_failure
    < async_restore < async_return < final_result < final_restore < final_return
)

print("Storage daemon start/stop errno provenance and final-state regression: PASS")

# A failed NFS exports rename may require staged-file cleanup before logging.
# The original rename errno must survive both cleanup and the diagnostic.
nfs_exports = "".join(body("write_nfsd_exports(void)").split())
nfs_rename_failure = nfs_exports.index(
    "if(rename(staged_path,exports_file)!=0){"
)
nfs_rename_errno = nfs_exports.index(
    "saved_errno=errno?errno:EIO;", nfs_rename_failure
)
nfs_rename_cleanup = nfs_exports.index(
    "config_file_unlink_staged(staged_path);", nfs_rename_errno
)
nfs_rename_log = nfs_exports.index(
    'logmessage("Storage","cannotpublishcustomNFSexportslink(errno%d)",saved_errno);',
    nfs_rename_cleanup,
)
nfs_rename_restore = nfs_exports.index(
    "rc_service_lifecycle_restore_errno(saved_errno);", nfs_rename_log
)
nfs_rename_return = nfs_exports.index("return-1;", nfs_rename_restore)
assert (
    nfs_rename_failure < nfs_rename_errno < nfs_rename_cleanup
    < nfs_rename_log < nfs_rename_restore < nfs_rename_return
), "NFS exports publication must preserve the rename errno after staging cleanup and logging"


# A failed private-passdb cleanup is often the secondary failure that replaces
# the original provisioning error. Preserve the unlink errno across logging so
# callers can distinguish an actual cleanup failure from logger side effects.
samba_passdb_cleanup = "".join(
    body("samba_remove_private_passdb(const char *staged_path)").split()
)
samba_cleanup_call = samba_passdb_cleanup.index(
    "if(config_file_unlink_staged(staged_path)==0)return0;"
)
samba_cleanup_errno = samba_passdb_cleanup.index(
    "saved_errno=errno>0?errno:EIO;", samba_cleanup_call
)
samba_cleanup_log = samba_passdb_cleanup.index(
    'logmessage("SambaServer","unabletoremoveprivatepassdbstagingfile%s(errno%d)",staged_path?staged_path:"(null)",saved_errno);',
    samba_cleanup_errno,
)
samba_cleanup_restore = samba_passdb_cleanup.index(
    "rc_service_lifecycle_restore_errno(saved_errno);", samba_cleanup_log
)
samba_cleanup_return = samba_passdb_cleanup.index("return-1;", samba_cleanup_restore)
assert (
    samba_cleanup_call < samba_cleanup_errno < samba_cleanup_log
    < samba_cleanup_restore < samba_cleanup_return
), "Samba private passdb cleanup must preserve unlink errno after diagnostics"

