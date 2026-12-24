#!/usr/bin/env python3
"""Check Firefly's pidfile-to-signal path is bounded and identity checked."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/firefly/mt-daapd-svn/src/os-unix.c").read_text()
MAIN = (ROOT / "trunk/user/firefly/mt-daapd-svn/src/main.c").read_text()
POLICY = (ROOT / "trunk/user/firefly/mt-daapd-svn/src/firefly_pidfile_policy.h").read_text()
TEST = (ROOT / "trunk/user/firefly/mt-daapd-svn/src/tests/firefly_pidfile_policy.c").read_text()
SIGNAL_POLICY = (ROOT / "trunk/user/firefly/mt-daapd-svn/src/firefly_signal_policy.h").read_text()
SIGNAL_TEST = (ROOT / "trunk/user/firefly/mt-daapd-svn/src/tests/firefly_signal_policy.c").read_text()
SERVICES_STOR = (ROOT / "trunk/user/rc/src/services_stor.c").read_text()
RC_IDENTITY_POLICY = (ROOT / "trunk/user/rc/src/firefly_process_identity_policy.h").read_text()
RC_IDENTITY_TEST = (ROOT / "trunk/user/rc/src/tests/firefly_process_identity_policy.c").read_text()


def body(text: str, signature: str) -> str:
    start = text.index(signature)
    opening = text.index("{", start + len(signature))
    depth = 0
    for pos in range(opening, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[opening + 1:pos]
    raise AssertionError(f"unterminated function: {signature}")


signal = body(SOURCE, "int os_signal_server(int what)")
assert '#include "firefly_pidfile_policy.h"' in SOURCE
assert "case S_SCAN:" in signal and "signal_number = SIGUSR1;" in signal
assert "case S_FULL:" in signal and "signal_number = SIGUSR2;" in signal
assert "case S_STOP:" in signal and "signal_number = SIGTERM;" in signal
assert signal.index("switch (what)") < signal.index("open(_os_pidfile")
assert "O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC" in signal
assert "firefly_pidfile_fd_is_safe_with_stat(" in signal
assert "pid_fd, geteuid(), &pidfile_stat" in signal
assert "realpath(_os_pidfile, pidfile_path)" in signal
assert "firefly_pidfile_read_record(pid_fd, pidbuf, sizeof(pidbuf), &used)" in signal
assert "while (used < sizeof(pidbuf) - 1)" not in signal
assert "errno == EINTR" not in signal
assert "FIREFLY_PIDFILE_READ_MAX_INTERRUPTS 8U" in POLICY
assert "firefly_pidfile_read_record_with(" in POLICY
assert "consecutive_interrupts = 0" in POLICY
assert "count = read(pid_fd" not in signal
assert "firefly_pidfile_parse_record(pidbuf, used, &pid," in signal
assert 'firefly_pidfile_owner_matches(pid, getpid(), "/proc")' in signal
assert signal.count("process_pidfile_record_read_start_time(pid, &current_start_time)") == 2
assert signal.count("firefly_pidfile_start_time_matches(recorded_start_time") == 2
assert signal.count("firefly_pidfile_path_is_same(pidfile_path, &pidfile_stat)") == 1
assert "char pidbuf[64]" in signal
assert signal.index("firefly_pidfile_parse_record(") < signal.index("firefly_pidfile_owner_matches(") < signal.index("if (recorded_start_time != 0 &&") < signal.rindex("process_pidfile_record_read_start_time(pid, &current_start_time)") < signal.rindex("firefly_pidfile_start_time_matches(recorded_start_time") < signal.index("firefly_pidfile_path_is_same(") < signal.index("kill(pid, signal_number)")
assert "if (saved_errno == ENOENT)" in signal
assert signal.count("kill(pid, signal_number)") == 1
assert "kill(pid,SIGTERM)" not in signal
assert "fscanf(" not in signal
assert "return FALSE;" in signal and "return TRUE;" in signal

assert "firefly_pidfile_parse_pid(" in POLICY
assert "firefly_pidfile_parse_record(" in POLICY
assert "firefly_pidfile_start_time_matches(" in POLICY
assert '#include "../../../shared/src/process_pidfile_record.h"' in POLICY
assert "firefly_pidfile_fd_is_safe(" in POLICY
assert "firefly_pidfile_fd_is_safe_with_stat(" in POLICY
assert "firefly_pidfile_path_is_same(" in POLICY
assert "firefly_pidfile_unlink_if_same(" in POLICY
assert "path_status.st_dev != opened_status->st_dev" in POLICY
assert "path_status.st_ino != opened_status->st_ino" in POLICY
assert "path_status.st_uid != opened_status->st_uid" in POLICY
assert "path_status.st_nlink != opened_status->st_nlink" in POLICY
assert "firefly_pidfile_process_executable_matches(" in POLICY
assert "self_status.st_dev == process_status.st_dev" in POLICY
assert "self_status.st_ino == process_status.st_ino" in POLICY

for test_name in ("test_bounded_pidfile_read_eintr", "test_bounded_pidfile_write_eintr",
                  "test_pidfile_symlink_open_refusal", "test_pid_parser",
                  "test_pid_record_format_and_parse", "test_pidfile_start_time_identity",
                  "test_pidfile_descriptor_policy", "test_live_owner_executable_identity"):
    assert test_name in TEST
assert "firefly_pidfile_parse_pid(embedded_newline" in TEST
assert "firefly_pidfile_fd_is_safe(linked_fd, geteuid()) == -1" in TEST
assert "firefly_pidfile_owner_matches(4242, getpid(), proc_root) == 1" in TEST
assert "test_pidfile_path_cleanup" in TEST
assert "test_pidfile_signal_authority_rejects_replaced_path" in TEST
assert "assert(final_generation_matches == 1);" in TEST
assert "firefly_pidfile_path_is_same(original_path, &original_status) != 1" in TEST
assert "firefly_pidfile_path_is_same(remove_path, &original_status) == 1" in TEST
assert "firefly_pidfile_parse_pid(pidbuf, pid_length, &parsed_pid)" in TEST
assert "assert(parsed_pid == 4242);" in TEST
assert "firefly_pidfile_path_is_same(original_path, &original_status) == 0" in TEST

rollback = body(SOURCE, "static void _os_rollback_pidfile(")
assert "firefly_pidfile_unlink_if_same(path, opened_status)" in rollback
assert rollback.index("firefly_pidfile_unlink_if_same") < rollback.index("errno = saved_errno ?")
assert "strerror(cleanup_errno)" in rollback

mask_source = SOURCE[SOURCE.rindex("int _os_start_signal_handler(void)"):]
mask_setup = body(mask_source, "int _os_start_signal_handler(void)")
assert "firefly_signal_mask_block_with(&set, pthread_sigmask)" in mask_setup
assert "pthread_sigmask(SIG_BLOCK, &set, NULL) == -1" not in mask_setup
assert mask_setup.index("sigemptyset(&set)") < mask_setup.index("firefly_signal_mask_block_with(")
assert "errno = saved_errno;" in mask_setup
assert "status > 0 ? status : EIO" in SIGNAL_POLICY
assert "mask_fn(SIG_BLOCK, signal_set, NULL)" in SIGNAL_POLICY
for marker in ("test_signal_mask_success_preserves_errno",
               "test_signal_mask_uses_returned_error_number",
               "test_signal_mask_negative_status_fails_closed",
               "test_signal_mask_rejects_invalid_arguments"):
    assert marker in SIGNAL_TEST

init = body(SOURCE, "int os_init(int foreground, char *runas)")
assert "FILE *pid_fp" not in init
assert "O_WRONLY | O_CREAT | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC" in init
assert "O_TRUNC" not in init
assert "firefly_pidfile_fd_is_safe_with_stat(" in init
assert "realpath(_os_pidfile, pidfile_cleanup_path)" in init
assert init.count("firefly_pidfile_path_is_same(pidfile_cleanup_path,") == 3
assert "pidfile_identity_valid = 1;" in init
assert init.index("firefly_pidfile_fd_is_safe_with_stat(") < init.index("realpath(_os_pidfile") < init.index("_os_daemon_start()") < init.index("ftruncate(pid_fd, 0)")
write_pos = init.index("firefly_pidfile_write_record(")
pre_close_path_check = init.index("firefly_pidfile_path_is_same(pidfile_cleanup_path,", write_pos)
close_pos = init.index("if (close(pid_fd) != 0)", pre_close_path_check)
post_close_path_check = init.index("firefly_pidfile_path_is_same(pidfile_cleanup_path,", close_pos)
drop_privs_pos = init.index("if(os_drop_privs(runas))")
assert write_pos < pre_close_path_check < close_pos < post_close_path_check < drop_privs_pos
post_close_check = init[post_close_path_check:drop_privs_pos]
assert "_os_rollback_pidfile(pidfile_cleanup_path, &pidfile_stat" in post_close_check
assert "errno = saved_errno" in post_close_check
assert "if (_os_daemon_start() != 0)" in init
init_compact = "".join(init.split())
assert "process_pidfile_record_read_start_time(getpid(),&pid_start_time)" in init_compact
assert "process_pidfile_record_format(" in init
assert "firefly_pidfile_write_record(pid_fd, pidbuf, (size_t)pid_length)" in init
assert "write(pid_fd, pidbuf" not in init
assert "errno == EINTR" not in init
assert "FIREFLY_PIDFILE_WRITE_MAX_INTERRUPTS 8U" in POLICY
assert "firefly_pidfile_write_record_with(" in POLICY
assert "fprintf(pid_fp" not in init and "fdopen(pid_fd" not in init
assert "if(os_drop_privs(runas))" in init and init.count("return FALSE;") >= 5
# Seven fail-closed exits own rollback after the pidfile descriptor is opened.
assert init.count("_os_rollback_pidfile(pidfile_cleanup_path, &pidfile_stat,") == 7
drop_start = init.index("if(os_drop_privs(runas))")
assert init.index("if (pidfile_identity_valid)", drop_start) < init.index("_os_rollback_pidfile(", drop_start) < init.index("return FALSE;", drop_start)

stop_start = MAIN.index("if(kill_server)")
stop_end = MAIN.index("io_init();", stop_start)
stop_block = MAIN[stop_start:stop_end]
assert "exit(os_signal_server(S_STOP) ? EXIT_SUCCESS : EXIT_FAILURE);" in stop_block
assert "exit(0)" not in stop_block
print("Firefly PID-file read/write, startup and stop CLI status contracts: PASS")

# Bind Firefly's RC process observation to the installed executable inode.
firefly_presence = body(SERVICES_STOR, "storage_firefly_daemon_presence(")
assert 'process_inventory_scan("mt-daapd", &snapshot)' in firefly_presence
assert 'stat(daemon_path, &daemon_status)' in firefly_presence
assert '"/usr/bin/mt-daapd"' in firefly_presence
assert '"/proc/%ld/exe"' in firefly_presence
assert firefly_presence.count('process_identity_validate("mt-daapd", &snapshot.items[i])') >= 3
assert firefly_presence.count("firefly_process_executable_identity_matches(") >= 2
assert "PROCESS_PRESENCE_UNKNOWN" in firefly_presence
assert "process_snapshot_release(&snapshot)" in firefly_presence
assert '#include "firefly_process_identity_policy.h"' in SERVICES_STOR
assert "firefly_process_executable_identity_matches(" in RC_IDENTITY_POLICY
assert "Firefly executable inode identity policy regression: PASS" in RC_IDENTITY_TEST
wait_presence = body(SERVICES_STOR, "storage_daemon_wait_is_running(")
assert 'strcmp(daemon, "mt-daapd")' in wait_presence
assert "storage_firefly_daemon_presence(NULL)" in wait_presence
itunes_presence = body(SERVICES_STOR, "int is_itunes_run(void)")
assert "storage_firefly_daemon_presence(NULL)" in itunes_presence
firefly_stop = body(SERVICES_STOR, "stop_itunes_locked(")
assert 'eval("/usr/bin/mt-daapd", "-k")' in firefly_stop
assert "storage_wait_for_firefly_daemon_absence()" in firefly_stop
assert "kill_services(" not in firefly_stop
assert "kill(" not in firefly_stop
absence_wait = body(SERVICES_STOR, "storage_wait_for_firefly_daemon_absence(")
assert "attempt < 50U" in absence_wait
assert "service_wait_microseconds(100000U)" in absence_wait
assert "ETIMEDOUT" in absence_wait
assert "mt-daapd -k" in firefly_stop
assert "exit(os_signal_server(S_STOP) ? EXIT_SUCCESS : EXIT_FAILURE);" in stop_block
print("Firefly RC executable-bound presence and pidfile-authorized graceful stop contract: PASS")
