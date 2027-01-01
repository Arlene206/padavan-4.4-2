#!/usr/bin/env python3
"""Check the daemon child reports complete setup before parent success."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MGR = ROOT / "trunk/user/skipdbv2/skipdbv2/mgr"
daemon = (MGR / "daemonize.c").read_text(encoding="utf-8")
main = (MGR / "skipd.c").read_text(encoding="utf-8")
policy = (MGR / "daemonize_ready_policy.h").read_text(encoding="utf-8")
test = (ROOT / "trunk/user/skipdbv2/skipdbv2/tests/daemonize_ready_policy.c").read_text(encoding="utf-8")
test_runtime = (ROOT / "trunk/user/skipdbv2/skipdbv2/tests/daemonize_runtime.c").read_text(encoding="utf-8")
cmake = (ROOT / "trunk/user/skipdbv2/skipdbv2/CMakeLists.txt").read_text(encoding="utf-8")
services = (ROOT / "trunk/user/rc/src/services.c").read_text(encoding="utf-8")
services_compact = "".join(services.split())
skipdb_start = services.split("int\nstart_skipdbv2(void)", 1)[1].split("\n}", 1)[0]
services_start = services.split(
    "start_services_once(int is_ap_mode, int *fatal_rollback_status,", 1
)[1].split("\nint\nstop_services(int stopall)", 1)[0]
skipdb_boot = services_start.split("#if defined(APP_SKIPDBV2)", 1)[1].split("#endif", 1)[0]
skipdb_boot_compact = "".join(skipdb_boot.split())
skipdb_boot_contract = (
    "errno=0;skipdb_start_status=start_skipdbv2();skipdb_start_errno=errno;"
    "if(skipdb_start_status!=0)"
    'logmessage(LOGNAME,"SkipDBv2bootstartupfailed(status=%d)",skipdb_start_status);'
    "start_status=rc_service_start_status_with_errno("
    "start_status,skipdb_start_status,skipdb_start_errno);"
)
assert skipdb_boot_contract in skipdb_boot_compact
assert '"SkipDBv2 boot startup failed (status=%d)"' in skipdb_boot
assert "rc_first_service_start_status(start_status,skipdb_start_status)" not in services_compact

assert "socketpair(AF_UNIX, SOCK_STREAM, 0, handshake)" in daemon
assert "skipd_daemon_receive_message(handshake[0]" in daemon
assert "skipd_write_pidfile(path, child, &pidfile_identity)" in daemon
assert daemon.index("skipd_daemon_receive_message(handshake[0]") < daemon.index("skipd_write_pidfile(path, child, &pidfile_identity)")
assert daemon.index("skipd_daemon_send_message(handshake[0], 0, 0, send)") < daemon.index("exit(EXIT_SUCCESS)")
assert "skipd_wait_for_child(child)" in daemon
assert "skipd_kill_and_reap_child(child)" in daemon
kill_reap = daemon.split(
    "skipd_kill_and_reap_child(pid_t child)", 1
)[1].split("static int\nskipd_set_cloexec", 1)[0]
assert "kill_result = kill(child, SIGKILL);" in kill_reap
assert "errno == EINTR" in kill_reap
assert "skipd_remove_pidfile_if_same(path, &pidfile_identity)" in daemon
assert "setsid()" in daemon and 'chdir("/")' in daemon
assert 'freopen("/dev/null", "r", stdin)' in daemon
assert 'freopen("/dev/null", "w", stdout)' in daemon
assert 'freopen("/dev/null", "w", stderr)' in daemon
assert "skipd_daemon_child_fail" in daemon
assert '#include "skipd_pidfile_policy.h"' in daemon
assert "int\nskipd_daemonize_ready(const char *path)" in daemon
ready_function = daemon.split("int\nskipd_daemonize_ready(const char *path)", 1)[1]
assert ready_function.count(
    "skipd_pidfile_remove_if_owned(path, getpid())"
) == 1
send_failure = ready_function.split(
    "if (skipd_daemon_send_message(fd, 0, 0, send) != 0)", 1
)[1].split("if (skipd_daemon_receive_message(fd, &message_status,", 1)[0]
assert "skipd_pidfile_remove_if_owned(path, getpid())" not in send_failure
receive_failure = ready_function.split(
    "if (skipd_daemon_receive_message(fd, &message_status,", 1
)[1].split("if (message_status != 0)", 1)[0]
explicit_rejection = ready_function.split(
    "if (message_status != 0)", 1
)[1].split("close(fd);", 1)[0]
assert "skipd_pidfile_remove_if_owned(path, getpid())" in receive_failure
assert "skipd_pidfile_remove_if_owned(path, getpid())" not in explicit_rejection
assert "skipd_daemonize_ready(server->pid_path)" in main
assert "process_presence_start_retryable_unknown(process_state, launch_errno)" in skipdb_start
assert "PROCESS_PRESENCE_START_PROBE_ATTEMPTS" in skipdb_start
child_fail = daemon.split(
    "skipd_daemon_child_fail(int fd,", 1
)[1].split("static int\nskipd_same_pidfile", 1)[0]
assert "skipd_daemon_send_message(fd, -1, error_number, send)" in child_fail
assert "close(fd);" in child_fail and "_exit(EXIT_FAILURE);" in child_fail
assert "ev_loop_fork(EV_A);" in main
assert main.index("ev_loop_fork(EV_A);") < main.index("skipd_daemonize_ready(server->pid_path)")
assert "if (skipd_daemonize_ready(server->pid_path) != 0)" in main
assert "goto daemon_startup_failed" in main
assert "unix_socket_release_instance_lock();" in main.split("daemon_startup_failed:", 1)[1]
assert "skipd_daemon_message_valid" in policy
assert "count == 0" in policy and "errno == EINTR" in policy
for marker in (
    "test_short_io_and_eintr_round_trip",
    "test_child_setup_error_is_preserved",
    "test_eof_and_partial_eof_fail_closed",
    "test_invalid_wire_message_is_rejected",
    "test_send_failure_is_reported",
    "test_invalid_arguments_fail_closed",
):
    assert marker in test
assert "skipd_daemonize_ready_policy_test" in cmake
assert "skipd_daemonize_runtime_test" in cmake
assert "tests/daemonize_runtime.c" in cmake
assert "--wrap=setsid -Wl,--wrap=chdir -Wl,--wrap=kill" in cmake
for marker in (
    "run_child_setup_failure(1)",
    "run_child_setup_failure(2)",
    "run_pidfile_publication_failure()",
    "skipd_daemonize(path)",
    "skipd_daemonize_ready(path)",
    "inject_kill_eintr_once = stage == 1",
    "reported_kill_calls >= 2U",
):
    assert marker in test_runtime
cmake_lower = cmake.lower()
ready_test_option = cmake_lower.find(
    'option(skipdb_build_tests "build skipdb regression tests" off)'
)
ready_test_target = cmake_lower.find(
    "add_executable(skipd_daemonize_ready_policy_test"
)
ready_test_end = cmake_lower.find("\nendif()", ready_test_target)
assert ready_test_option >= 0 and ready_test_target >= 0 and ready_test_end >= 0
assert ready_test_option < ready_test_target < ready_test_end
assert "include(CTest)" not in cmake
print("skipd daemon startup readiness source contract: PASS")
