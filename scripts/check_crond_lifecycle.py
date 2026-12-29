#!/usr/bin/env python3
"""Source and call-path contract for BusyBox crond startup and restart safety."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(relative):
    return (ROOT / relative).read_text()


def function_body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    pos = brace
    state = "code"
    while pos < len(source):
        ch = source[pos]
        next_ch = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "code":
            if ch == '"':
                state = "string"
            elif ch == "'":
                state = "char"
            elif ch == "/" and next_ch == "*":
                state = "block_comment"
                pos += 1
            elif ch == "/" and next_ch == "/":
                state = "line_comment"
                pos += 1
            elif ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return source[brace + 1:pos]
        elif state in ("string", "char"):
            if ch == "\\":
                pos += 1
            elif state == "string" and ch == '"':
                state = "code"
            elif state == "char" and ch == "'":
                state = "code"
        elif state == "block_comment":
            if ch == "*" and next_ch == "/":
                state = "code"
                pos += 1
        elif state == "line_comment" and ch == "\n":
            state = "code"
        pos += 1
    raise AssertionError("unterminated function: " + signature)


services = read("trunk/user/rc/src/services.c")
lock = read("trunk/user/rc/src/crond_lifecycle_lock.h")
service_status = read("trunk/user/rc/src/service_start_status.h")
lock_test = read("trunk/user/rc/src/tests/crond_lifecycle_lock.c")
policy = read("trunk/user/rc/src/crond_daemon_policy.h")
test = read("trunk/user/rc/src/tests/crond_daemon_policy.c")
wait_policy = read("trunk/user/rc/src/service_wait_policy.h")
wait_test = read("trunk/user/rc/src/tests/service_wait_policy.c")
header = read("trunk/user/rc/src/rc.h")
dispatcher = read("trunk/user/rc/src/rc.c")
common = read("trunk/user/rc/src/common_ex.c")
lifecycle = read("trunk/user/rc/src/service_lifecycle_policy.h")
inventory = read("trunk/user/shared/src/process_inventory.c")
inventory_header = read("trunk/user/shared/src/process_inventory.h")
pids = read("trunk/user/shared/src/pids.c")
crond = read("trunk/user/busybox/busybox-1.24.x/miscutils/crond.c")
crond_wait_policy = read("trunk/user/busybox/busybox-1.24.x/miscutils/crond_child_wait_policy.h")
crond_wait_test = read("trunk/user/busybox/busybox-1.24.x/miscutils/tests/crond_child_wait_policy.c")
daemonizer = read("trunk/user/busybox/busybox-1.24.x/libbb/vfork_daemon_rexec.c")
workflow = read(".github/workflows/crond-lifecycle-stability.yml")

assert '#include "crond_daemon_policy.h"' in services
assert "#define CROND_START_INITIAL_WAIT_SECONDS 1" in policy
assert "#define CROND_START_RETRY_WAIT_SECONDS 1" in policy
assert "#define CROND_START_PROBE_ATTEMPTS 4" in policy
assert '#include <process_inventory.h>' in policy
assert "if (process_presence == PROCESS_PRESENCE_RUNNING)" in policy
assert "return -1;" in policy
assert "return process_state == PROCESS_PRESENCE_ABSENT;" in policy

stop = function_body(services, "stop_crond_unlocked(void)")
assert "return kill_services(svcs, 3, 1);" in stop

lock_finish = function_body(
    services, "crond_lifecycle_lock_finish(int lock_fd, int status, const char *operation)"
)
assert "crond_lifecycle_lock_release(lock_fd)" in lock_finish
assert "cannot release lifecycle lock" in lock_finish
assert lock_finish.index("logmessage(") < lock_finish.index("rc_service_lifecycle_restore_errno(release_errno)") < lock_finish.index("return -1;")
stop_finish = function_body(
    services, "crond_stop_lifecycle_lock_finish(int lock_fd, int status, int operation_errno)"
)
assert "rc_service_stop_failure_errno(status, operation_errno)" in stop_finish
assert "crond_lifecycle_lock_release(lock_fd)" in stop_finish
assert "rc_service_lifecycle_restore_errno(saved_errno)" in stop_finish
assert "if (status == 0)" in stop_finish
for public_name, internal_name in (
    ("start_crond(void)", "start_crond_unlocked()"),
    ("restart_crond(void)", "restart_crond_unlocked()"),
):
    public = function_body(services, public_name)
    assert "crond_lifecycle_lock_acquire()" in public
    restore = "rc_service_lifecycle_restore_errno(lock_status)"
    assert restore in public
    assert public.index("logmessage(") < public.index(restore) < public.index("return -1;")
    assert internal_name in public
    assert "crond_lifecycle_lock_finish(" in public

stop_public = function_body(services, "stop_crond(void)")
stop_compact = "".join(stop_public.split())
assert "errno=0;" in stop_compact
assert "status=stop_crond_unlocked();" in stop_compact
assert "stop_errno=errno;" in stop_compact
assert "crond_stop_lifecycle_lock_finish(lock_fd,status,stop_errno)" in stop_compact
assert stop_compact.index("errno=0;") < stop_compact.index("status=stop_crond_unlocked();")
assert stop_compact.index("status=stop_crond_unlocked();") < stop_compact.index("stop_errno=errno;")
assert stop_compact.index("stop_errno=errno;") < stop_compact.index("crond_stop_lifecycle_lock_finish(")

assert "crond_lifecycle_lock_acquire()" in services
assert "saved_errno > 0 ? saved_errno : EIO" in service_status
assert "rc_service_lifecycle_restore_errno(saved_errno)" in lock_test
assert "errno == EBUSY" in lock_test and "errno == EIO" in lock_test
assert "rc_service_lifecycle_restore_errno(lock_status)" in services
assert "rc_service_lifecycle_restore_errno(release_errno)" in services
assert "CROND_LIFECYCLE_LOCK_FILE \"/tmp/.crond.lifecycle.lock\"" in lock
assert "O_NOFOLLOW | O_CLOEXEC" in lock
assert "st.st_nlink != 1" in lock
assert "fchmod(fd, S_IRUSR | S_IWUSR)" in lock
for marker in (
    "test_rejects_symlink",
    "test_rejects_hard_link",
    "test_serializes_processes_and_reports_timeout",
    "test_lock_failure_restores_errno",
    "simulate_errno_clobbering_log",
    "crond lifecycle lock regression: PASS",
):
    assert marker in lock_test

wait_helper = function_body(
    services, "service_start_probe_wait(const char *service_name, unsigned int seconds)"
)
assert "service_wait_failure_status(status)" in wait_helper
assert "errno = status;" not in wait_helper
assert "return status;" not in wait_helper

start = function_body(services, "start_crond_enabled_unlocked(int timezone_prepared)")
start_wrapper = function_body(services, "start_crond_unlocked(void)")
timezone_prepare = function_body(services, "crond_prepare_timezone_unlocked(void)")
enable_read = start_wrapper.index('"crond_enable", "1", 0, &enabled')
config_failure = start_wrapper.index("if (config_status != 0)", enable_read)
disabled = start_wrapper.index("if (!enabled)", config_failure)
disabled_section = start_wrapper[disabled:]
assert "return config_status;" in start_wrapper[config_failure:disabled]
assert "return 0;" in disabled_section
assert "return start_crond_enabled_unlocked(0);" in start_wrapper
assert "return 1;" not in disabled_section
assert 'nvram_invmatch("crond_enable", "1")' not in start_wrapper
timezone_setup = timezone_prepare.index("crond_timezone_setup_status(setenv_tz())")
timezone_gate = timezone_prepare.index("if (status != 0)", timezone_setup)
timezone_return = timezone_prepare.index("return status;", timezone_gate)
launch_eval = start.index("launch_status = _eval(crond_argv")
assert timezone_setup < timezone_gate < timezone_return
assert "errno = status;" in timezone_prepare[timezone_gate:timezone_return]
timezone_log = timezone_prepare.index("logmessage(", timezone_gate)
timezone_restore = timezone_prepare.index(
    "rc_service_lifecycle_restore_errno(status);", timezone_log
)
assert timezone_log < timezone_restore < timezone_return
assert "if (!timezone_prepared)" in start
assert "crond_prepare_timezone_unlocked()" in start
assert "timezone configuration failed" in timezone_prepare[timezone_gate:timezone_return]
launch_failure = function_body(start, "if (launch_status != 0)")
assert 'optional_daemon_rollback_failed_start("crond", -1, launch_errno)' in launch_failure
assert "launch_errno = rc_service_start_failure_errno(launch_status, errno);" in launch_failure
assert "rc_service_start_failure_errno(int status, int operation_errno)" in service_status
initial_wait = start.index(
    'service_start_probe_wait("crond", CROND_START_INITIAL_WAIT_SECONDS)'
)
initial_wait_failure = start.index("if (status != 0)", initial_wait)
initial_wait_return = start.index('return optional_daemon_rollback_failed_start("crond", status, launch_errno);', initial_wait_failure)
assert start.index("launch_status = _eval(crond_argv") < initial_wait < initial_wait_failure < initial_wait_return < start.index("crond_process_presence(&scan_error)")
assert "attempt < CROND_START_PROBE_ATTEMPTS" in start
assert "attempt + 1 < CROND_START_PROBE_ATTEMPTS" in start
assert "int launch_status, attempt, status, scan_error, preflight_status, launch_errno;" in start
assert "status = crond_prepare_timezone_unlocked();" in start
retry_wait = start.index(
    'service_start_probe_wait("crond", CROND_START_RETRY_WAIT_SECONDS)'
)
retry_wait_failure = start.index("if (status != 0)", retry_wait)
assert retry_wait_failure < start.index('return optional_daemon_rollback_failed_start("crond", status, launch_errno);', retry_wait_failure)
presence_helper = function_body(services, "crond_process_presence(int *scan_error)")
assert 'process_inventory_scan("crond", &snapshot)' in presence_helper
assert "*scan_error = snapshot.error;" in presence_helper
assert presence_helper.index("*scan_error = snapshot.error;") < presence_helper.index(
    "process_snapshot_release(&snapshot)"
)
assert "PROCESS_PRESENCE_UNKNOWN" in inventory_header
assert "PROCESS_PRESENCE_UNKNOWN" in inventory
assert "presence = crond_process_presence(&scan_error);" in start
assert "crond_start_probe_decide(" in start
assert "probe_decision == CROND_START_PROBE_READY" in start
assert "probe_decision == CROND_START_PROBE_ABORT" in start
assert "probe_decision == CROND_START_PROBE_RETRY" in start
probe_decide = function_body(policy, "crond_start_probe_decide(")
assert "crond_start_postcondition(launcher_status, state)" in probe_decide
assert "state == PROCESS_PRESENCE_ABSENT" in probe_decide
assert "state == PROCESS_PRESENCE_UNKNOWN && scan_error == EAGAIN" in probe_decide
assert "errno = state == PROCESS_PRESENCE_UNKNOWN && scan_error > 0 ?" in probe_decide
assert 'pids("crond")' not in start
assert "crond daemon did not remain running after launch" in start
assert 'errno = ETIMEDOUT;' in start
assert 'return optional_daemon_rollback_failed_start("crond", -1, ETIMEDOUT);' in start

restart = function_body(services, "restart_crond_unlocked(void)")
restart_enable_read = restart.index('"crond_enable", "1", 0, &enabled')
restart_action = restart.index("crond_restart_action_for_configuration(config_status, enabled)")
restart_timezone = restart.index("crond_prepare_timezone_unlocked()")
stop_clear_errno = restart.index("errno = 0;")
stop_call = restart.index("stop_status = stop_crond_unlocked();")
stop_errno_capture = restart.index(
    "stop_errno = rc_service_stop_failure_errno(stop_status, errno);", stop_call
)
presence_scan = restart.index('process_state = crond_process_presence(&scan_error);')
gate = restart.index("crond_restart_can_start(stop_status, process_state)")
unconfirmed = restart.index("refusing crond restart: previous daemon absence is unconfirmed")
stop_return = restart.index("return stop_status;", unconfirmed)
unknown_errno = restart.index("errno = scan_error > 0 ? scan_error : EIO;", stop_return)
snapshot_busy = restart.index("errno = EBUSY;", unknown_errno)
stop_diagnostic = restart.index("complete process inventory confirms absence", snapshot_busy)
stop_only = restart.index("if (action == CROND_RESTART_STOP_ONLY)", stop_diagnostic)
disabled_return = restart.index("return stop_status;", stop_only)
launch = restart.index("return start_crond_enabled_unlocked(1);", disabled_return)
assert restart_enable_read < restart_action < restart_timezone < stop_clear_errno < stop_call < stop_errno_capture < presence_scan < gate < unconfirmed < stop_return < unknown_errno < snapshot_busy < stop_diagnostic < stop_only < disabled_return < launch
assert "CROND_RESTART_ABORT" in restart and "CROND_RESTART_STOP_ONLY" in restart
assert "crond_process_presence(&scan_error)" in restart
assert "return process_state == PROCESS_PRESENCE_ABSENT;" in policy
assert "assert(!crond_restart_can_start(0, PROCESS_PRESENCE_RUNNING));" in (
    ROOT / "trunk/user/rc/src/tests/crond_daemon_policy.c"
).read_text()
assert "assert(!crond_restart_can_start(0, PROCESS_PRESENCE_UNKNOWN));" in (
    ROOT / "trunk/user/rc/src/tests/crond_daemon_policy.c"
).read_text()
assert "complete process inventory confirms absence" in restart
assert "stop_errno > 0" in restart
assert "return stop_status;" in restart
assert "test_restart_configuration_is_preflighted" in (ROOT / "trunk/user/rc/src/tests/crond_daemon_policy.c").read_text()
restart_public = function_body(services, "restart_crond(void)")
assert "crond_lifecycle_lock_acquire()" in restart_public
assert "restart_crond_unlocked()" in restart_public

boot = function_body(services, "start_services_once(int is_ap_mode, int *fatal_rollback_status)")
boot_compact = "".join(boot.split())
assert "errno=0;crond_start_status=start_crond();crond_start_errno=errno;" in boot_compact
assert "start_status=rc_service_start_status_with_errno(start_status,crond_start_status,crond_start_errno);" in boot_compact
assert "rc_first_service_start_status(start_status,start_crond())" not in boot_compact
assert "int start_crond(void);" in header
assert "int stop_crond(void);" in header
assert "int restart_crond(void);" in header
assert "stop_crond_unlocked();" in services

# kill_services forwards the bounded TERM/KILL lifecycle result.
kill = function_body(
    common, "kill_services(char* svc_name[], int wtimeout, int forcekill)"
)
assert "service_lifecycle_stop(svc_name, wtimeout, forcekill, &ops, NULL)" in kill
assert "return result;" in kill
assert "service_lifecycle_wait_for_exit" in lifecycle
assert "if (!forcekill || result != SERVICE_LIFECYCLE_TIMEOUT)" in lifecycle

# BusyBox's parent exits after forking, before the child can fail during
# chdir, crontab scanning or pidfile publication.
crond_main = function_body(
    crond, "int crond_main(int argc UNUSED_PARAM, char **argv)"
)
daemon_call = crond_main.index("bb_daemonize_or_rexec(DAEMON_CLOSE_EXTRA_FDS, argv);")
chdir = crond_main.index("xchdir(G.crontab_dir_name)")
rescan = crond_main.index("rescan_crontab_dir();")
pidfile = crond_main.index('write_pidfile(CONFIG_PID_FILE_PATH "/crond.pid");')
assert daemon_call < chdir < rescan < pidfile

# Retired crontab snapshots are freed only after the last tracked child exits.
free_line = function_body(crond, "static void free_cron_line(CronLine *line)")
free_file = function_body(crond, "static void free_cron_file(CronFile *file)")
delete_file = function_body(crond, "static void delete_cronfile(const char *userName)")
completions = function_body(crond, "static int check_completions(void)")
assert "free(line->cl_cmd)" in free_line
assert "free(line->cl_shell)" in free_line
assert "#if ENABLE_FEATURE_CROND_CALL_SENDMAIL" in free_line
assert "free(line->cl_mailto)" in free_line
assert "free_cron_line(line)" in free_file
assert "free(file->cf_username)" in free_file
assert "free_cron_line(line)" in delete_file
assert "free_cron_file(file)" in delete_file
assert "CronFile **pfile = &G.cron_files;" in completions
assert "crond_cronfile_should_reclaim(file->cf_deleted" in completions
assert completions.index("*pfile = file->cf_next") < completions.index("free_cron_file(file)")
assert "pfile = &file->cf_next;" in completions
assert "return deleted != 0 && has_running == 0;" in crond_wait_policy
assert "test_deleted_cronfile_reclamation_waits_for_last_child" in crond_wait_test
for marker in ("crond_cronfile_should_reclaim(0, 0) == 0",
               "crond_cronfile_should_reclaim(0, 1) == 0",
               "crond_cronfile_should_reclaim(1, 1) == 0",
               "crond_cronfile_should_reclaim(1, 0) == 1"):
    assert marker in crond_wait_test

# A running entry from a replaced crontab blocks only an identical job for
# the same user, shell and parsed schedule; changed entries stay eligible.
retired_match = function_body(crond, "static int cron_job_has_running_retired_copy(")
flag_jobs = function_body(crond, "static void flag_starting_jobs(time_t t1, time_t t2)")
assert "crond_retired_job_blocks_restart(" in retired_match
assert "file->cf_deleted" in retired_match
assert "line->cl_pid <= 0" in retired_match
assert "strcmp(file->cf_username" in retired_match
assert "strcmp(line->cl_cmd, candidate_line->cl_cmd)" in retired_match
assert "strcmp(running_shell, candidate_shell)" in retired_match
assert retired_match.count("memcmp(") == 5
assert "cron_job_has_running_retired_copy(file, line)" in flag_jobs
assert flag_jobs.index("cron_job_has_running_retired_copy(file, line)") < flag_jobs.index("line->cl_pid = -1")
assert "test_retired_matching_job_blocks_duplicate_restart" in crond_wait_test
for marker in ("(1, (pid_t)4321, 1, 1, 1, 1)",
               "(0, (pid_t)4321, 1, 1, 1, 1)",
               "(1, (pid_t)4321, 0, 1, 1, 1)",
               "(1, (pid_t)4321, 1, 0, 1, 1)",
               "(1, (pid_t)4321, 1, 1, 0, 1)",
               "(1, (pid_t)4321, 1, 1, 1, 0)"):
    assert marker in crond_wait_test

daemon_body = function_body(
    daemonizer, "void FAST_FUNC bb_daemonize_or_rexec(int flags, char **argv)"
)
parent_fork = daemon_body.index("if (fork_or_rexec(argv))")
parent_exit = daemon_body.index("exit(EXIT_SUCCESS); /* parent */", parent_fork)
child_setup = daemon_body.index("setsid();", parent_exit)
assert parent_fork < parent_exit < child_setup

# The shared PID-list wrapper delegates to the generation-validated inventory.
# The dedicated shared-procps checker covers scan failure/cleanup details; here,
# retain the consumer-facing comm/argv matching and zombie exclusions.
shared_find_pid = function_body(pids, "pid_t* find_pid_by_name(")
identity_reader = function_body(inventory, "proc_read_identity(")
assert "process_inventory_scan(procName, &snapshot)" in shared_find_pid
assert "presence != PROCESS_PRESENCE_RUNNING" in shared_find_pid
assert "presence != PROCESS_PRESENCE_ABSENT" in shared_find_pid
assert "process_snapshot_release(&snapshot)" in shared_find_pid
assert "snapshot.items[i].pid" in shared_find_pid
assert "scan_error > 0 ? scan_error : EIO" in shared_find_pid
assert "proc_basename(argv0)" in identity_reader
assert "identity->comm" in identity_reader
assert "state == 'Z' || state == 'X' || state == 'x'" in identity_reader

init_router = function_body(dispatcher, "init_router(void)")
assert "int crontab_status = init_crontab();" in init_router
assert "if (init_crontab())" not in init_router
crontab_persist = function_body(
    init_router, "if (rc_crontab_update_requires_persistence(crontab_status))"
)
assert "storage_save_status = write_storage_to_mtd();" in crontab_persist
assert "boot_services_status = rc_first_service_start_status(" in crontab_persist
assert "crond_status = restart_crond();" in crontab_persist
assert "if (crond_status != 0)" in crontab_persist
assert "initial crontab changed but MTD storage persistence failed (status=%d)" in crontab_persist
assert "crond restart after initial crontab update failed (status=%d, errno=%d)" in crontab_persist
assert "int crond_status, crond_errno, crond_error;" in crontab_persist
assert "errno = 0;" in crontab_persist
assert "crond_errno = errno;" in crontab_persist
crontab_persist_compact = "".join(crontab_persist.split())
assert "crond_error = rc_service_start_failure_errno(" in crontab_persist
assert "crond_status, crond_errno);" in crontab_persist
assert "rc_service_start_status_with_errno(" in crontab_persist
assert crontab_persist_compact.index("storage_save_status=write_storage_to_mtd();") < crontab_persist_compact.index(
    "boot_services_status=rc_first_service_start_status("
) < crontab_persist_compact.index("crond_status=restart_crond();") < crontab_persist_compact.index(
    "crond_errno=errno;"
) < crontab_persist_compact.index("crond_error=rc_service_start_failure_errno(") < crontab_persist_compact.index(
    "crondrestartafterinitialcrontabupdatefailed(status=%d,errno=%d)"
) < crontab_persist_compact.index("rc_service_start_status_with_errno(")
crontab_error = function_body(init_router, "else if (crontab_status != 0)")
assert "boot_services_status = rc_first_service_start_status(" in crontab_error
assert "initial crontab update failed (status=%d)" in crontab_error
assert init_router.index("int crontab_status = init_crontab();") < init_router.index(
    'one or more boot service startup operations failed'
)

crond_notify = dispatcher.split(
    "else if (strcmp(entry->d_name, RCN_RESTART_CROND) == 0)", 1
)[1].split("else if", 1)[0]
assert "action_result = rc_notify_merge_action_result(" in crond_notify
assert "action_result, restart_crond()" in crond_notify

time_notify = dispatcher.split(
    "else if (strcmp(entry->d_name, RCN_RESTART_TIME) == 0)", 1
)[1].split("else if", 1)[0]
assert "crond_status = restart_crond();" in time_notify
assert "if (crond_status != 0)" in time_notify
assert "action_result, crond_status" in time_notify
assert "if (restart_crond() < 0)" not in dispatcher
assert "if (action_result < 0)" in dispatcher
assert "completion marker retained" in dispatcher

for marker in (
    "test_timezone_setup_failure_blocks_startup",
    "crond_timezone_setup_status(EACCES)",
    "test_launcher_failure_is_not_hidden",
    "test_detached_child_must_be_present",
    "test_start_probe_retries_transient_proc_identity_races",
    "test_restart_requires_confirmed_absence",
    "test_stop_failure_errno_is_normalized",
    "rc_service_stop_failure_errno(-1, 0) == EIO",
    "rc_service_stop_failure_errno(256, 0) == EIO",
    "crond daemon startup, stop errno and restart policy: PASS",
):
    assert marker in test, marker

assert "service_wait_failure_status" in wait_policy
assert "service_wait_failure_status(EACCES)" in wait_test
assert "service_wait_failure_status(0)" in wait_test
assert "service_wait_failure_status(-1)" in wait_test

paths = (
    ".github/workflows/crond-lifecycle-stability.yml",
    "trunk/user/rc/src/services.c",
    "trunk/user/rc/src/crond_lifecycle_lock.h",
    "trunk/user/rc/src/tests/crond_lifecycle_lock.c",
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/src/crond_daemon_policy.h",
    "trunk/user/rc/src/tests/crond_daemon_policy.c",
    "trunk/user/rc/src/common_ex.c",
    "trunk/user/rc/src/service_lifecycle_policy.h",
    "trunk/user/shared/src/process_inventory.c",
    "trunk/user/shared/src/process_inventory.h",
    "trunk/user/shared/src/pids.c",
    "trunk/user/busybox/busybox-1.24.x/miscutils/crond.c",
    "trunk/user/busybox/busybox-1.24.x/miscutils/crond_child_wait_policy.h",
    "trunk/user/busybox/busybox-1.24.x/miscutils/tests/crond_child_wait_policy.c",
    "trunk/user/busybox/busybox-1.24.x/libbb/vfork_daemon_rexec.c",
    "scripts/check_crond_lifecycle.py",
)
filters = workflow.split("jobs:", 1)[0]
push_filters, pr_filters = filters.split("  pull_request:", 1)
for path in paths:
    quoted = '"' + path + '"'
    assert push_filters.count(quoted) == 1, "push path count: " + path
    assert pr_filters.count(quoted) == 1, "pull_request path count: " + path

print("crond daemon startup, stop-before-start and RC call-path contracts: PASS")
