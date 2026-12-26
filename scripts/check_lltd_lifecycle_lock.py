#!/usr/bin/env python3
"""Verify the RC-wide LLTD transaction lock and existing readiness contract."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "trunk/user/rc/src"
services = (SRC / "services.c").read_text()
lock = (SRC / "lltd_lifecycle_lock.h").read_text()
test = (SRC / "tests/lltd_lifecycle_lock.c").read_text()
process_checker = (ROOT / "scripts/check_process_lifecycle_integration.py").read_text()
optional_checker = (ROOT / "scripts/check_optional_app_start_status.py").read_text()
rc = (SRC / "rc.c").read_text()


def body(source, signature):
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
    raise AssertionError("unterminated function: " + signature)


assert '#include "lltd_lifecycle_lock.h"' in services
assert '#define LLTD_LIFECYCLE_LOCK_FILE "/tmp/.lltd.lifecycle.lock"' in lock
assert "#define LLTD_LIFECYCLE_LOCK_WAIT_SECONDS 10" in lock
for marker in (
    "open(path, O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC",
    "fstat(fd, &st)", "!S_ISREG(st.st_mode)", "st.st_uid != geteuid()",
    "st.st_nlink != 1", "(st.st_mode & 077) != 0",
    "fchmod(fd, S_IRUSR | S_IWUSR)", "lock.l_type = F_WRLCK",
    "fcntl(fd, F_SETLK, &lock)", "errno = EBUSY", "lock.l_type = F_UNLCK",
    "rc_lifecycle_lock_retry_interrupted(&interruptions)",
    "service_wait_seconds(1)", "Keep this inode stable",
):
    assert marker in lock, marker

start = body(services, "start_lltd_unlocked(void)")
compact = "".join(start.split())
for marker in (
    'service_nvram_match_status("lltd_enable","1",0,&enabled);',
    "if(config_status!=0)returnconfig_status;",
    "if(!enabled)return0;",
    "returnstart_lltd_enabled_unlocked();",
):
    assert marker in compact, marker
assert "optional_daemon_start_status(" not in compact

start_impl = body(services, "start_lltd_enabled_unlocked(void)")
compact_impl = "".join(start_impl.split())
for marker in (
    'optional_daemon_start_status("lld2d","lld2d")',
    'eval("/bin/lld2d",IFNAME_BR)',
    'snprintf(pidfile_path,sizeof(pidfile_path),"/var/run/lld2d-%s.pid",IFNAME_BR)',
    'process_pidfile_read_identity(pidfile_path,"lld2d",&identity)',
    "process_presence_start_postcondition(start_status,process_state)",
    "PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS",
    "PROCESS_PRESENCE_START_PROBE_ATTEMPTS",
    "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS",
    'optional_daemon_rollback_failed_start("lld2d",-1,ETIMEDOUT)',
):
    assert marker in compact_impl, marker
positions = [
    compact_impl.index('optional_daemon_start_status("lld2d","lld2d")'),
    compact_impl.index("if(!already_running)"),
    compact_impl.index('eval("/bin/lld2d",IFNAME_BR)'),
    compact_impl.index('service_start_probe_wait("LLTD",PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS)'),
    compact_impl.index("for(attempt=0;attempt<PROCESS_PRESENCE_START_PROBE_ATTEMPTS;attempt++)"),
    compact_impl.index('process_pidfile_read_identity(pidfile_path,"lld2d",&identity)'),
    compact_impl.index("process_presence_start_postcondition(start_status,process_state)"),
]
assert positions == sorted(positions)

stop = body(services, "stop_lltd_unlocked(void)")
compact_stop = "".join(stop.split())
assert 'snprintf(pidfile_path,sizeof(pidfile_path),"/var/run/lld2d-%s.pid",IFNAME_BR)' in compact_stop
assert "if(pidfile_status<0)" in compact_stop
assert "if((size_t)pidfile_status>=sizeof(pidfile_path))" in compact_stop
assert "pidfiles[0]=pidfile_path;" in compact_stop
assert "pidfiles[1]=NULL;" in compact_stop
assert 'kill_services_with_pidfiles(NULL,pidfiles,"lld2d",0,2,1)' in compact_stop
assert 'process_inventory_scan("lld2d",&snapshot)' in compact_stop
assert "optional_daemon_stop_complete(command_status,process_state)" in compact_stop
assert compact_stop.index('kill_services_with_pidfiles(NULL,pidfiles,"lld2d",0,2,1)') < compact_stop.index('process_inventory_scan("lld2d",&snapshot)') < compact_stop.index("optional_daemon_stop_complete(command_status,process_state)")
assert "process_snapshot_release(&snapshot)" in compact_stop
assert "optional_daemon_stop_failure_errno(" in compact_stop
assert "returnresult;" in compact_stop
assert "kill_services(" not in compact_stop
restart = body(services, "restart_lltd_unlocked(void)")
compact_restart = "".join(restart.split())
config_read = compact_restart.index('service_nvram_match_status("lltd_enable","1",0,&enabled);')
config_error = compact_restart.index("if(config_status!=0)returnconfig_status;")
stop_call = compact_restart.index("stop_lltd_unlocked()")
stop_errno = compact_restart.index("stop_errno=errno;", stop_call)
inventory = compact_restart.index('process_state=process_inventory_scan("lld2d",&snapshot);', stop_errno)
scan_error = compact_restart.index("scan_error=snapshot.error;", inventory)
gate = compact_restart.index("optional_daemon_restart_can_start(stop_status,process_state)", scan_error)
release = compact_restart.index("process_snapshot_release(&snapshot);", gate)
stop_diagnostic = compact_restart.index("if(stop_status!=0)logmessage(", release)
disabled = compact_restart.index("if(!enabled){", stop_diagnostic)
start_call = compact_restart.index("returnstart_lltd_enabled_unlocked();", disabled)
assert config_read < config_error < stop_call < stop_errno < inventory < scan_error < gate < release < stop_diagnostic < disabled < start_call
assert "if(stop_status!=0)returnstop_status;" not in compact_restart
assert "start_lltd_unlocked()" not in compact_restart
assert "stop_lltd()" not in compact_restart

finish = body(services, "lltd_lifecycle_lock_finish(")
finish_compact = "".join(finish.split())
assert "lltd_lifecycle_lock_release(lock_fd)" in finish
assert "if (status == 0)" in finish and "errno = release_errno;" in finish
release_error = finish_compact.index("release_errno=errno>0?errno:EIO;")
release_log = finish_compact.index(
    'logmessage(LOGNAME,"LLTD %s failed: cannot release lifecycle lock (status=%d)",operation,release_errno);'
)
release_restore = finish_compact.index("rc_service_lifecycle_restore_errno(release_errno);")
release_return = finish_compact.index("return-1;")
assert release_error < release_log < release_restore < release_return
assert "errno = saved_errno;" in finish
for public, private in (
    ("start_lltd", "start_lltd_unlocked"),
    ("stop_lltd", "stop_lltd_unlocked"),
    ("restart_lltd", "restart_lltd_unlocked"),
):
    wrapper = body(services, public + "(void)")
    assert "lltd_lifecycle_lock_acquire()" in wrapper
    assert "status = " + private + "();" in wrapper
    assert "lltd_lifecycle_lock_finish(" in wrapper

boot = body(services, "start_services_once(int is_ap_mode, int *fatal_rollback_status)")
boot_compact = "".join(boot.split())
assert "errno=0;lltd_start_status=start_lltd();lltd_start_errno=errno;" in boot_compact
assert "start_status=rc_service_start_status_with_errno(start_status,lltd_start_status,lltd_start_errno);" in boot_compact
assert "rc_first_service_start_status(start_status,start_lltd())" not in boot_compact
assert "stop_lltd()" in services
assert "restart_lltd()" in rc
assert '("start_lltd_unlocked(void)", "lltd_enable")' in process_checker
assert '("start_lltd_unlocked(void)", "lltd_enable")' in optional_checker
for marker in ("test_rejects_symlink", "test_rejects_hard_link",
               "test_serializes_processes_and_preserves_inode",
               "lltd_lifecycle_lock_acquire_path(NULL, 0)",
               "lltd_lifecycle_lock_release(-1)"):
    assert marker in test, marker

print("LLTD RC lifecycle transaction lock and cross-process regression: PASS")
