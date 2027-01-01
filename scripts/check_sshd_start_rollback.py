#!/usr/bin/env python3
"""Source contract for SSH detached-daemon readiness failure rollback."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(relative):
    return (ROOT / relative).read_text(encoding="utf-8")


def body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start + len(signature))
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


services = read("trunk/user/rc/src/services.c")
workflow = read(".github/workflows/sshd-start-rollback.yml")
test = read("trunk/user/rc/src/tests/sshd_daemon_policy.c")
lock = read("trunk/user/rc/src/sshd_lifecycle_lock.h")
lock_test = read("trunk/user/rc/src/tests/sshd_lifecycle_lock.c")
policy = read("trunk/user/rc/src/sshd_daemon_policy.h")
sshd_script = read("trunk/user/openssh/sshd.sh")

start = body(services, "start_sshd_with_mode(int sshd_mode, int binary_preflight_done)")
binary_preflight = body(services, "sshd_start_binary_preflight(int sshd_mode)")
assert '"/usr/sbin/dropbear"' in binary_preflight
assert '"/usr/sbin/sshd"' in binary_preflight
assert "stat(binary_path, &binary_stat)" in binary_preflight
assert "S_ISREG(binary_stat.st_mode)" in binary_preflight
assert "access(binary_path, X_OK)" in binary_preflight
assert "sshd_binary_preflight_status(sshd_mode, stat_error" in binary_preflight
recover = body(services, "sshd_start_failure_recover(int failure_status, const char *phase,")
timeout_log = start.index("SSH daemon did not remain running after launch")
timeout_restore = start.index("rc_service_lifecycle_restore_errno(ETIMEDOUT);", timeout_log)
timeout_recovery = start.index(
    'return sshd_start_failure_recover(-1, "readiness timeout", NULL, NULL);', timeout_restore
)
assert timeout_log < timeout_restore < timeout_recovery
assert "PROCESS_PRESENCE_ABSENT);" not in start[timeout_recovery:]

start_inventory = start.index("if (state == PROCESS_PRESENCE_UNKNOWN)")
start_inventory_log = start.index("SSH start aborted: process inventory unknown", start_inventory)
start_inventory_restore = start.index("rc_service_lifecycle_restore_errno(inventory_errno);", start_inventory_log)
start_inventory_return = start.index("return -1;", start_inventory_restore)
assert start_inventory_log < start_inventory_restore < start_inventory_return

mode_gate = start.index("if (!sshd_start_after_stop_allowed(stop_status, state))")
mode_log = start.index("SSH mode switch aborted: previous backend absence is unconfirmed", mode_gate)
mode_restore = start.index("rc_service_lifecycle_restore_errno(failure_errno);", mode_log)
mode_return = start.index("return stop_status != 0 ? stop_status : -1;", mode_restore)
assert mode_gate < mode_log < mode_restore < mode_return

startup_inventory_log = start.index("cannot verify SSH startup (errno=%d)")
startup_inventory_restore = start.index("rc_service_lifecycle_restore_errno(start_errno);", startup_inventory_log)
startup_inventory_recover = start.index(
    'sshd_start_failure_recover(-1, "process inventory", NULL, NULL);',
    startup_inventory_restore
)
assert startup_inventory_log < startup_inventory_restore < startup_inventory_recover

restart = body(services, "restart_sshd_unlocked(void)")
restart_inventory_log = restart.index("SSH restart aborted: initial process inventory unknown")
restart_inventory_restore = restart.index("rc_service_lifecycle_restore_errno(inventory_errno);", restart_inventory_log)
restart_inventory_return = restart.index("return -1;", restart_inventory_restore)
assert restart_inventory_log < restart_inventory_restore < restart_inventory_return

restart_stop_log = restart.index("SSH restart aborted: previous daemon absence is unconfirmed")
restart_stop_restore = restart.index("rc_service_lifecycle_restore_errno(failure_errno);", restart_stop_log)
restart_stop_return = restart.index("return stop_status != 0 ? stop_status : -1;", restart_stop_restore)
assert restart_stop_log < restart_stop_restore < restart_stop_return

restart_final_log = restart.index("SSH startup state is unknown (scan_error=%d)")
restart_final_restore = restart.index("rc_service_lifecycle_restore_errno(inventory_errno);", restart_final_log)
restart_final_return = restart.index("return -1;", restart_final_restore)
assert restart_final_log < restart_final_restore < restart_final_return
assert 'sshd_start_failure_recover(start_errno, "launcher", NULL, NULL)' in start
assert 'sshd_start_failure_recover(start_status, "initial startup", NULL, NULL)' in start
assert 'sshd_start_failure_recover(-1, "process inventory", NULL, NULL)' in start
assert 'sshd_start_failure_recover(start_status, "retry", NULL, NULL)' in start

# Dropbear is always installed; OpenSSH can also be installed. Inventory and
# stop both backends so a mode switch cannot mistake the alternate daemon for
# absence, while startup must leave exactly the configured backend running.
states = body(services, "sshd_process_states_read(int *scan_error,")
presence_for_name = body(services, "sshd_process_presence_for_name(const char *process_name, int *scan_error)")
stop = body(services, "stop_sshd_unlocked(void)")
start_mode = body(services, "start_sshd_with_mode(int sshd_mode, int binary_preflight_done)")
assert 'process_inventory_scan(process_name, &snapshot)' in presence_for_name
assert '"dropbear"' in states and '"sshd"' in states
assert "sshd_process_presence_merge" in states
assert "sshd_process_inventory_error" in states
assert "static inline int\nsshd_process_inventory_error(" in policy
assert "test_process_inventory_error_preserves_nonretryable_backend_failure" in test
assert "test_process_inventory_merges_both_backends_fail_closed" in test
assert "sshd_process_name_for_mode" in policy
assert 'service_names[0] = "dropbear"' in stop
assert 'service_names[1] = "sshd"' in stop
assert "sshd_process_states_read" in start_mode
assert "sshd_start_already_satisfied" in start_mode
assert "process_presence_start_retryable_unknown(state, start_errno)" in start_mode
assert "other_state == PROCESS_PRESENCE_ABSENT" in start_mode
assert "test_process_name_selection_follows_enabled_mode" in test
assert "test_start_is_idempotent_only_for_selected_backend" in test

# Both SSH backends are stopped and re-scanned under the existing public
# lifecycle lock. A bounded grace window catches detached children that
# become visible after the first ABSENT snapshot.
rollback_stop = body(services, "sshd_start_rollback_stop(void *context)")
rollback_scan = body(services, "sshd_start_rollback_scan(void *context, int *scan_error)")
rollback_wait = body(services, "sshd_start_rollback_wait(void *context, unsigned int seconds)")
assert "detached_daemon_start_rollback_with_grace_ops(" in recover
assert "sshd_start_rollback_stop" in recover
assert "sshd_start_rollback_scan" in recover
assert "sshd_start_rollback_wait" in recover
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in recover
assert "3U" in recover
assert "detached_daemon_start_rollback_with_ops(" not in recover
assert "stop_sshd_unlocked()" not in recover
assert "stop_sshd_unlocked()" in rollback_stop
assert "sshd_process_presence(scan_error)" in rollback_scan
assert "return service_wait_seconds(seconds);" in rollback_wait
assert "sshd_failed_start_preserve_running_state(after_stop)" in recover
assert "*final_state_out = after_stop;" in recover
assert "*final_scan_error_out = scan_error;" in recover
assert "errno = failure_errno;" in recover
assert "test_failed_start_rollback_reports_unconfirmed_absence" in test
assert "sshd_start_postcondition" in policy
assert "test_detached_start_requires_running_child" in test
assert "test_failed_start_rollback_reports_unconfirmed_absence" in test


assert '#include "sshd_lifecycle_lock.h"' in services
assert 'SSHD_LIFECYCLE_LOCK_FILE "/tmp/.sshd.lifecycle.lock"' in lock
assert "O_NOFOLLOW | O_CLOEXEC" in lock
assert "st.st_nlink != 1" in lock
assert "fchmod(fd, S_IRUSR | S_IWUSR)" in lock
finish = body(services, "sshd_lifecycle_lock_finish(int lock_fd, int status, const char *operation)")
assert "sshd_lifecycle_lock_release(lock_fd)" in finish
assert "cannot release lifecycle lock" in finish
assert finish.index("logmessage(") < finish.index("rc_service_lifecycle_restore_errno(release_errno)") < finish.index("return -1;")
stop_finish = body(
    services, "sshd_stop_lifecycle_lock_finish(int lock_fd, int status, int operation_errno)"
)
assert "rc_service_stop_failure_errno(status, operation_errno)" in stop_finish
assert "sshd_lifecycle_lock_release(lock_fd)" in stop_finish
assert "rc_service_lifecycle_restore_errno(saved_errno)" in stop_finish

# A checked sshd_enable read returns a positive errno. Do not collapse that
# first-service status to -1: later service starts may overwrite errno before
# init_router() reports the aggregate boot result.
config_start = body(services, "start_sshd_unlocked(void)")
config_reader = body(services, "sshd_enabled_mode_read(int *sshd_mode)")
config_start_compact = "".join(config_start.split())
config_reader_compact = "".join(config_reader.split())
finish_compact = "".join(finish.split())
assert "config_status=sshd_enabled_mode_read(&sshd_mode);" in config_start_compact
assert "if(config_status!=0)returnconfig_status;" in config_start_compact
assert "return-1;" not in config_start_compact
assert "errno=status;" in config_reader_compact
assert "returnstatus;" in config_reader_compact
assert "intsaved_errno=status>0?status:errno;" in finish_compact
assert "errno=saved_errno;" in finish_compact
assert "returnstatus;" in finish_compact

restart = body(services, "restart_sshd_unlocked(void)")
# Restart must verify the previous daemon is stopped before it launches the
# configured backend, then verify the selected backend and reconcile firewall.
assert "enum process_presence before_state;" in restart
assert "enum process_presence stopped_state;" in restart
assert "stop_status = stop_sshd_unlocked();" in restart
assert "stop_errno = errno;" in restart
assert "stopped_state = sshd_process_presence(&scan_error);" in restart
assert "sshd_start_after_stop_allowed(stop_status, stopped_state)" in restart
assert restart.count("stop_sshd_unlocked()") == 1
stop_call = restart.index("stop_status = stop_sshd_unlocked();")
stop_inventory = restart.index("stopped_state = sshd_process_presence(&scan_error);", stop_call)
stop_gate = restart.index("sshd_start_after_stop_allowed(stop_status, stopped_state)", stop_inventory)
launch = restart.index("start_status = start_sshd_with_mode(sshd_mode, 1);")
assert stop_call < stop_inventory < stop_gate < launch
assert "both daemon inventories confirm absence; continuing restart" in restart
assert "if (stop_status != 0) {\n\t\t\tlogmessage" not in restart
assert "start_status = start_sshd_with_mode(sshd_mode, 1);" in restart
assert "sshd_process_states_read(&scan_error, &dropbear_state," in restart
assert "final_postcondition_satisfied =" in restart
assert "sshd_restart_mode_postcondition(" in restart
assert "sshd_restart_final_state_requires_stop(" in restart
assert 'start_status = sshd_start_failure_recover(\n\t\t\t\tstart_status, "final postcondition"' in restart
assert "firewall_refresh_needed = 1;" in restart
assert "firewall_refresh_needed = firewall_refresh_needed ||" in restart
assert restart.index("sshd_restart_final_state_requires_stop") < restart.index("firewall_refresh_needed = firewall_refresh_needed ||")
assert "firewall_status = restart_firewall();" in restart
assert "sshd_firewall_failure_requires_stop(firewall_status, after_state)" in restart
assert 'firewall_status = sshd_start_failure_recover(\n\t\t\tfirewall_status, "firewall refresh"' in restart
assert "errno = start_errno > 0 ? start_errno : EIO;" in restart
assert "errno = firewall_errno > 0 ? firewall_errno : EIO;" in restart
assert "final_stop_status" not in restart
assert "firewall_stop_status" not in restart
assert "firewall_stop_scan_error" not in restart
assert "firewall_stop_state" not in restart
assert "sshd_restart_mode_postcondition" in policy
assert "sshd_restart_final_state_requires_stop" in policy
for public, internal in (("start_sshd(void)", "start_sshd_unlocked()"), ("restart_sshd(void)", "restart_sshd_unlocked()")):
    public_body = body(services, public)
    assert "sshd_lifecycle_lock_acquire()" in public_body
    assert internal in public_body
    assert "sshd_lifecycle_lock_finish(" in public_body
    lock_fail = public_body.index("if (lock_fd < 0)")
    lock_log = public_body.index("logmessage(", lock_fail)
    lock_restore = public_body.index("rc_service_lifecycle_restore_errno(lock_status)", lock_log)
    lock_return = public_body.index("return -1;", lock_restore)
    assert lock_log < lock_restore < lock_return

stop_public = body(services, "stop_sshd(void)")
stop_compact = "".join(stop_public.split())
assert "errno=0;" in stop_compact
assert "status=stop_sshd_unlocked();" in stop_compact
assert "stop_errno=errno;" in stop_compact
assert "sshd_stop_lifecycle_lock_finish(lock_fd,status,stop_errno)" in stop_compact
assert stop_compact.index("errno=0;") < stop_compact.index("status=stop_sshd_unlocked();")
assert stop_compact.index("status=stop_sshd_unlocked();") < stop_compact.index("stop_errno=errno;")
assert stop_compact.index("stop_errno=errno;") < stop_compact.index("sshd_stop_lifecycle_lock_finish(")
assert "rc_service_stop_failure_errno(-1, 0) == EIO" in test

for marker in ("test_rejects_symlink", "test_rejects_hard_link", "test_serializes_processes_and_reports_timeout", "sshd lifecycle lock regression: PASS"):
    assert marker in lock_test

# Reload must bind the PID file to the configured OpenSSH executable, not
# merely to a root-owned process which can spoof its comm string.
identity = body(sshd_script, "sshd_process_start_time()")
assert 'readlink -f "$sshd_bin"' in identity
assert 'readlink "$process_dir/exe"' in identity
assert '[ "$actual_executable" = "$expected_executable" ]' in identity
assert 'case "$start_time" in *[1-9]*) ;; *) return 1 ;; esac' in identity
identity_test = read("trunk/user/scripts/tests/sshd_pid_executable_identity.sh")
assert "test_rejects_same_comm_wrong_executable" in identity_test
assert "test_rejects_zero_start_time: PASS" in identity_test

# OpenSSH 9.7p1 ssh-keygen -A no longer generates DSA keys. Require only
# key types the bundled generator creates, and retain legacy migration.
host_key_validation = body(sshd_script, "func_validate_host_keys()")
host_key_start = body(sshd_script, "func_start()")
host_key_config = body(sshd_script, "func_create_config()")
host_key_test = read("trunk/user/scripts/tests/sshd_host_key_persistence.sh")
assert '[ ! -f "$sshd_bin" ] || [ ! -x "$sshd_bin" ]' in host_key_start
assert host_key_start.index('[ ! -f "$sshd_bin" ]') < host_key_start.index("func_config_path_check")
assert host_key_start.index('[ ! -f "$sshd_bin" ]') < host_key_start.index("func_storage_dir_prepare")
assert host_key_start.index('[ ! -f "$sshd_bin" ]') < host_key_start.index('rm -f "${old_path}/sshd_config"')
assert "OpenSSH missing/non-executable daemon preflight preserves legacy config, keys and storage: PASS" in host_key_test
assert 'func_validate_host_key "$rsa_key" "$key_requirement"' in host_key_validation
assert 'func_validate_host_key "$ed25519_key" "$key_requirement"' in host_key_validation
assert "dsa_key" not in host_key_validation
assert 'HostKey ${rsa_key}' in host_key_config
assert 'HostKey ${ed25519_key}' in host_key_config
assert 'HostKey ${dsa_key}' not in host_key_config
assert '[ ! -f "$rsa_key" ] || [ ! -f "$ed25519_key" ]' in host_key_start
assert '"$ssh_keygen_bin" -A -f "$dir_storage/ssh_host"' in host_key_start
assert '[ ! -f "$dsa_key" ]' not in host_key_start
assert "for i in ssh_host_rsa_key ssh_host_dsa_key" in host_key_start
assert "OpenSSH 9.7 host-key generation without DSA requirement" in host_key_test
assert "SSHD_TEST_KEYGEN_LOG" in host_key_test
assert "SSHD_TEST_DEFAULT_KEYGEN_PREFIX" in host_key_test
assert 'grep -F -- "-A -f $storage/ssh_host"' in host_key_test
assert "Verify OpenSSH 9.7 host-key generation does not require DSA" in workflow

for path in (
    ".github/workflows/sshd-start-rollback.yml",
    "trunk/user/openssh/sshd.sh",
    "trunk/user/scripts/tests/sshd_pid_executable_identity.sh",
    "trunk/user/scripts/tests/sshd_host_key_persistence.sh",
    "trunk/user/rc/src/services.c",
    "trunk/user/rc/src/sshd_lifecycle_lock.h",
    "trunk/user/rc/src/tests/sshd_lifecycle_lock.c",
    "trunk/user/rc/src/sshd_daemon_policy.h",
    "trunk/user/rc/src/tests/sshd_daemon_policy.c",
    "trunk/user/rc/src/detached_daemon_start_policy.h",
    "trunk/user/rc/src/tests/detached_daemon_start_policy.c",
    "scripts/check_sshd_start_rollback.py",
):
    assert workflow.count('"' + path + '"') >= 2, path
assert "Compile and run SSH daemon policy regression" in workflow
assert "Compile and run shared detached-daemon rollback grace regression" in workflow
assert "detached_daemon_start_policy.c" in workflow
assert "Verify OpenSSH 9.7 host-key generation does not require DSA" in workflow
assert "Compile and run SSH lifecycle lock regression" in workflow
assert "sshd_lifecycle_lock.c" in workflow
assert "python3 scripts/check_sshd_start_rollback.py" in workflow

# Direct mode-switch starts must treat the complete post-stop inventory as
# authoritative just like explicit restarts. A compensated stop error may
# proceed only after both SSH backend inventories confirm ABSENT.
mode_switch = body(services, "start_sshd_with_mode(int sshd_mode, int binary_preflight_done)")
mode_stop = mode_switch.index("stop_status = stop_sshd_unlocked();")
mode_scan = mode_switch.index("state = sshd_process_presence(&scan_error);", mode_stop)
mode_gate = mode_switch.index(
    "sshd_start_after_stop_allowed(stop_status, state)", mode_scan
)
mode_launch = mode_switch.index('start_status = eval("/usr/bin/sshd.sh", "start", "-s")')
assert mode_stop < mode_scan < mode_gate < mode_launch
assert "both daemon inventories confirm absence; continuing mode switch" in mode_switch
assert "return stop_status != 0 ? stop_status : -1;" in mode_switch
assert "return stop_status;" not in mode_switch[mode_stop:mode_scan]
assert "test_mode_switch_start_requires_confirmed_absence_after_stop" in test
assert "test_mode_switch_start_requires_confirmed_absence_after_stop();" in test

# A selected binary is checked after the idempotent case but before mode-switch
# teardown, and restart performs the same check before any stop attempt.
preflight_gate = start.index("sshd_start_binary_preflight(sshd_mode)")
assert start.index("sshd_start_already_satisfied") < preflight_gate
assert preflight_gate < start.index("stop_status = stop_sshd_unlocked()")
restart = body(services, "restart_sshd_unlocked(void)")
restart_preflight = restart.index("sshd_start_binary_preflight(sshd_mode)")
restart_inventory = restart.index("before_state = sshd_process_presence(&scan_error);")
restart_stop = restart.index("stop_status = stop_sshd_unlocked();")
assert restart_preflight < restart_inventory < restart_stop
assert "start_sshd_with_mode(sshd_mode, 0)" in body(services, "start_sshd_unlocked(void)")
assert "start_sshd_with_mode(sshd_mode, 1)" in restart
assert "test_selected_ssh_binary_preflight_is_required_before_restart" in test

print("SSHD lifecycle operations are cross-process serialized: PASS")
print("SSHD detached startup timeout performs targeted rollback and rescan: PASS")
