#!/usr/bin/env python3
"""Source contract for BusyBox PID 1 deferred child reaping."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
INIT_DIR = ROOT / "trunk/user/busybox/busybox-1.24.x/init"
SOURCE = (INIT_DIR / "init.c").read_text()
SIGNALS = (ROOT / "trunk/user/busybox/busybox-1.24.x/libbb/signals.c").read_text()
QUEUE = (INIT_DIR / "init_reap_queue.h").read_text()
TEST = (INIT_DIR / "tests/init_reap_queue.c").read_text()
SIGNAL_PENDING = (INIT_DIR / "init_signal_pending.h").read_text()
SIGNAL_TEST = (INIT_DIR / "tests/init_signal_pending.c").read_text()
ASKFIRST_POLICY = (INIT_DIR / "init_askfirst_policy.h").read_text()
ASKFIRST_TEST = (INIT_DIR / "tests/init_askfirst_policy.c").read_text()
SPAWN_POLICY = (INIT_DIR / "init_spawn_policy.h").read_text()
SPAWN_TEST = (INIT_DIR / "tests/init_spawn_policy.c").read_text()
DELAYED_KILL_POLICY = (INIT_DIR / "init_delayed_kill_policy.h").read_text()
DELAYED_KILL_TEST = (INIT_DIR / "tests/init_delayed_kill_policy.c").read_text()
WORKFLOW = (ROOT / ".github/workflows/busybox-init-reap-queue.yml").read_text()


def section(text, start_marker, end_marker):
    start = text.index(start_marker)
    end = text.index(end_marker, start)
    return text[start:end]


stop_handler_fail = section(
    SOURCE,
    "static void stop_handler_fail(const char *text, size_t length)",
    "static void stop_handler(int sig UNUSED_PARAM)",
)
assert "write(STDERR_FILENO, cursor, length)" in stop_handler_fail
assert "pause_and_low_level_reboot(RB_HALT_SYSTEM)" in stop_handler_fail

stop_handler = section(
    SOURCE,
    "static void stop_handler(int sig UNUSED_PARAM)",
    "#if ENABLE_FEATURE_USE_INITTAB",
)
assert "wait_any_nohang(NULL)" in stop_handler
assert "init_reap_queue_has_capacity" in stop_handler
assert "if (wpid > 0" in stop_handler
assert "init_reap_queue_push(&pending_reaped_children, wpid) != 1" in stop_handler
assert 'stop_handler_fail("PID1: cannot queue a reaped child\\n"' in stop_handler
assert "wait_error = init_waitpid_unexpected_error(wpid, errno);" in stop_handler
assert 'stop_handler_fail("PID1: cannot inspect child status\\n"' in stop_handler
assert stop_handler.index("wait_any_nohang(NULL)") < stop_handler.index(
    "init_waitpid_unexpected_error(wpid, errno)"
)
assert "errno = 0;" in stop_handler
assert "init_reap_queue_push" in stop_handler
assert "if (signal(SIGCONT, record_signo) == SIG_ERR)" in stop_handler
assert stop_handler.count("stop_handler_fail(") >= 5
assert "sigemptyset" not in stop_handler
assert "sigaddset" not in stop_handler
assert "sigprocmask(SIG_UNBLOCK, &init_sigcont_unblock_set, NULL)" in stop_handler
assert "signal(SIGCONT, SIG_DFL) == SIG_ERR" in stop_handler
assert stop_handler.index("signal(SIGCONT, record_signo)") < stop_handler.index("sigprocmask(SIG_UNBLOCK, &init_sigcont_unblock_set, NULL)")
assert stop_handler.index("sigprocmask(SIG_UNBLOCK, &init_sigcont_unblock_set, NULL)") < stop_handler.index("while (1)")
assert stop_handler.index("while (1)") < stop_handler.index("signal(SIGCONT, SIG_DFL)")
assert 'stop_handler_fail("PID1: cannot unblock SIGCONT after handler installation\\n"' in stop_handler
stop_handler_code = re.sub(r"/\*.*?\*/|//[^\n]*", "", stop_handler, flags=re.DOTALL)
assert "mark_terminated(" not in stop_handler_code
assert "message(" not in stop_handler_code
assert "strerror(" not in stop_handler_code
assert "update_utmp_DEAD_PROCESS" not in stop_handler_code
assert stop_handler.index("init_reap_queue_has_capacity") < stop_handler.index(
    "wait_any_nohang(NULL)"
)

reaper = section(
    SOURCE,
    "static void flush_pending_reaped_children(void)\n{",
    "static void waitfor(pid_t pid)",
)
assert "sigprocmask(SIG_BLOCK" in reaper
assert "sigaddset(&tstp_set, SIGTSTP)" in reaper
assert "init_reap_queue_drain" in reaper
assert "mark_terminated(pending_pids[i])" in reaper

waitfor = section(SOURCE, "static void waitfor(pid_t pid)", "/* Run all commands")
assert "init_wait_for_child(pid, waitpid, &child_reaped)" in waitfor
assert "kill(pid, 0)" not in waitfor
assert "wait(NULL)" not in waitfor
assert "mark_terminated(pid)" in waitfor
assert "waitpid(-1, NULL, WNOHANG)" in waitfor
assert "wpid < 0 && errno == EINTR" in waitfor
assert "init_waitpid_unexpected_error(wpid, errno)" in waitfor
assert "cannot reap init child" in waitfor
assert "pause_and_low_level_reboot(RB_HALT_SYSTEM)" in waitfor
wait_failure = waitfor[waitfor.index("if (wait_status != 0)"):waitfor.index("if (child_reaped)")]
assert "pause_and_low_level_reboot(RB_HALT_SYSTEM)" in wait_failure
assert "flush_pending_reaped_children();" in waitfor
wait_loop = waitfor.index("for (;;)")
wait_eintr = waitfor.index("if (wait_status != EINTR)", wait_loop)
wait_service = waitfor.index("check_delayed_wait_signals();", wait_eintr)
wait_flush = waitfor.index("flush_pending_reaped_children();", wait_service)
wait_close = waitfor.index("\n\t}", wait_flush)
wait_final_service = waitfor.index("check_delayed_wait_signals();", wait_close)
wait_status_check = waitfor.index("if (wait_status != 0)", wait_final_service)
assert wait_loop < wait_eintr < wait_service < wait_flush < wait_close
assert wait_close < wait_final_service < wait_status_check
assert waitfor.count("init_wait_for_child(pid, waitpid, &child_reaped)") == 1
assert "return EINTR;" in QUEUE
assert "init_waitpid_unexpected_error(pid_t wait_result, int wait_error)" in QUEUE
assert "wait_error == EINTR || wait_error == ECHILD" in QUEUE
assert "wait_result >= 0" in QUEUE
assert "return wait_error > 0 ? wait_error : EIO;" in QUEUE
assert "continue;" not in section(
    QUEUE, "init_wait_for_child(pid_t target_pid", "static inline int\ninit_reap_queue_has_capacity"
)
for test_name in (
    "test_wait_for_exact_child_only",
    "test_wait_for_exact_child_reports_eintr_to_main_loop",
    "test_wait_for_exact_child_accepts_signal_handler_reap",
    "test_wait_for_exact_child_propagates_errors",
    "test_waitpid_unexpected_error_classification",
    "test_wait_for_exact_child_rejects_invalid_inputs",
    "test_wait_for_exact_child_does_not_reap_peer",
):
    assert f"static void {test_name}(void)" in TEST, test_name
    assert f"{test_name}();" in TEST, test_name

reload = section(SOURCE, "static void reload_inittab(void)", "static int check_delayed_sigs(void)")
reload_mask_setup = reload[:reload.index("if (sigprocmask(SIG_BLOCK")]
assert "if (sigemptyset(&tstp_set) != 0)" in reload_mask_setup
assert "else if (sigaddset(&tstp_set, SIGTSTP) != 0)" in reload_mask_setup
assert "cannot initialize SIGTSTP mask before reloading inittab" in reload_mask_setup
assert "pause_and_low_level_reboot(RB_HALT_SYSTEM)" in reload_mask_setup
assert reload.index("sigprocmask(SIG_BLOCK") < reload.index("parse_inittab();")
assert "init_reap_queue_drain(" in reload
assert "sigprocmask(SIG_SETMASK, &old_set, NULL)" in reload

main = SOURCE[SOURCE.index("int init_main("):]
assert main.index("run_actions(SYSINIT);") < main.index("flush_pending_reaped_children();")
wait_actions = main.index("run_actions(WAIT);")
assert wait_actions < main.index("flush_pending_reaped_children();", wait_actions)
assert "run_actions(RESPAWN | ASKFIRST);" in main
assert "init_waitpid_unexpected_error(wpid, errno)" in main
assert "cannot reap init child" in main
assert "pause_and_low_level_reboot(RB_HALT_SYSTEM)" in main
assert main.count("flush_pending_reaped_children();") >= 6

assert "#define INIT_REAP_QUEUE_CAPACITY 64" in QUEUE
assert "volatile sig_atomic_t count" in QUEUE
assert "volatile sig_atomic_t pids[INIT_REAP_QUEUE_CAPACITY]" in QUEUE
assert "queue->count = 0;" in QUEUE
drain_policy = section(
    QUEUE,
    "init_reap_queue_drain(struct init_reap_queue *queue",
    "#endif",
)
assert "stored_pid = queue->pids[i];" in drain_policy
assert "pid = (pid_t)stored_pid;" in drain_policy
assert "pid <= 0 || (sig_atomic_t)pid != stored_pid" in drain_policy
assert drain_policy.index("pid <= 0") < drain_policy.index("pids[i] =") < drain_policy.index("queue->count = 0;")

for test_name in (
    "test_empty_queue",
    "test_rejects_invalid_pids",
    "test_fifo_drain_and_reuse",
    "test_full_queue_and_short_destination",
    "test_rejects_corrupt_queue_count",
    "test_rejects_invalid_queued_pids_without_draining",
):
    assert f"static void {test_name}(void)" in TEST, test_name
    assert f"{test_name}();" in TEST, test_name


signal_handler = section(
    SOURCE,
    "static void record_init_delayed_signal(int signo)",
    "static int init_add_delayed_signal(sigset_t *set, int signo)",
)
assert "init_signal_pending_record(&pending_init_signals, signo)" in signal_handler
forward_declaration = SOURCE.index("static void check_delayed_wait_signals(void);")
waitfor_start = SOURCE.index("static void waitfor(pid_t pid)")
wait_signal_definition = SOURCE.index("static void check_delayed_wait_signals(void)\n{")
assert forward_declaration < waitfor_start < wait_signal_definition

urgent_wait = section(
    SOURCE,
    "static void check_delayed_wait_signals(void)\n{",
    "static int check_delayed_sigs(void)",
)
assert "init_signal_pending_take_urgent(&pending_init_signals" in urgent_wait
assert "sigprocmask(SIG_BLOCK, &pending_set, &old_set)" in urgent_wait
assert "init_signal_pending_restore(&pending_init_signals" in urgent_wait
assert "halt_reboot_pwoff(shutdown_signal)" in urgent_wait
assert "exec_restart_action()" in urgent_wait
assert "reload_inittab()" not in urgent_wait
assert "run_actions(CTRLALTDEL)" not in urgent_wait

main_signal_setup = section(
    SOURCE,
    "/* Set up signal handlers */",
    "/* Now run everything that needs to be run */",
)
assert "static sigset_t init_sigcont_unblock_set;" in SOURCE
assert "sigemptyset(&init_sigcont_unblock_set)" in main_signal_setup
assert "sigaddset(&init_sigcont_unblock_set, SIGCONT)" in main_signal_setup
assert main_signal_setup.index("sigemptyset(&init_sigcont_unblock_set)") < main_signal_setup.index("sigaddset(&init_sigcont_unblock_set, SIGCONT)")
assert main_signal_setup.index("sigaddset(&init_sigcont_unblock_set, SIGCONT)") < main_signal_setup.index("sigaction_set(SIGTSTP, &sa)")
stop_handler_setup = section(
    main_signal_setup,
    "/* Stop handler arms SIGCONT before explicitly unblocking it. */",
    "/* Does not work as intended",
)
assert "if (sigfillset(&sa.sa_mask) != 0)" in stop_handler_setup
assert "sigdelset(&sa.sa_mask, SIGCONT)" not in stop_handler_setup
assert "cannot initialize PID1 stop-handler signal mask" in stop_handler_setup
assert "pause_and_low_level_reboot(RB_HALT_SYSTEM)" in stop_handler_setup
assert "if (sigaction_set(SIGTSTP, &sa) != 0)" in stop_handler_setup
assert "cannot install PID1 SIGTSTP reaper handler" in stop_handler_setup
# SIGSTOP remains in the broader setup block: PID 1 treats it specially.
assert "sigaction_set(SIGSTOP, &sa)" in main_signal_setup

signal_install = section(
    SOURCE,
    "static int init_install_delayed_signal_handlers(void)",
    "static int check_delayed_sigs(void)",
)
assert "sigfillset(&sa.sa_mask)" in signal_install
assert "sa.sa_flags = 0" in signal_install
assert "bb_signals_recursive_norestart" not in signal_install
for signal_name in ("SIGINT", "SIGQUIT", "SIGUSR1", "SIGTERM", "SIGUSR2"):
    assert f"init_install_one_delayed_signal({signal_name}, &sa)" in signal_install
assert "#ifdef SIGPWR" in signal_install
assert "#if ENABLE_FEATURE_USE_INITTAB" in signal_install

delayed = section(
    SOURCE,
    "static int check_delayed_sigs(void)",
    "#if DEBUG_SEGV_HANDLER",
)
assert delayed.index("sigprocmask(SIG_BLOCK, &pending_set, &old_set)") < delayed.index(
    "init_signal_pending_take(&pending_init_signals"
)
assert delayed.index("init_signal_pending_take(&pending_init_signals") < delayed.index(
    "sigprocmask(SIG_SETMASK, &old_set, NULL)"
)
assert "init_signal_pending_restore(&pending_init_signals" in delayed

# A failed mask build or SIG_BLOCK would otherwise leave queued events
# undrained and allow init_main() to enter sleep()/waitpid().
build_failure_start = delayed.index("if (error) {")
block_start = delayed.index("if (sigprocmask(SIG_BLOCK, &pending_set, &old_set) != 0)")
build_failure = delayed[build_failure_start:block_start]
assert "cannot build delayed signal mask" in build_failure
assert "pause_and_low_level_reboot(RB_HALT_SYSTEM)" in build_failure
assert "return sigs_seen" not in build_failure

block_failure_end = delayed.index(
    "events = init_signal_pending_take(&pending_init_signals", block_start
)
block_failure = delayed[block_start:block_failure_end]
assert "cannot block delayed init signals" in block_failure
assert "pause_and_low_level_reboot(RB_HALT_SYSTEM)" in block_failure
assert "return sigs_seen" not in block_failure
restore_start = delayed.index("if (sigprocmask(SIG_SETMASK, &old_set, NULL) != 0)")
restore_end = delayed.index("\n\t\tif (events < 0)", restore_start)
assert restore_start >= 0 and restore_end > restore_start
restore_failure = delayed[restore_start:restore_end]
assert "init_signal_pending_restore(&pending_init_signals" in restore_failure
assert "pause_and_low_level_reboot(RB_HALT_SYSTEM)" in restore_failure
assert "return sigs_seen" not in restore_failure
invalid_state_start = delayed.index("if (events < 0)")
invalid_state_end = delayed.index("if (events == 0)", invalid_state_start)
invalid_state = delayed[invalid_state_start:invalid_state_end]
assert "invalid delayed init signal state" in invalid_state
assert "pause_and_low_level_reboot(RB_HALT_SYSTEM)" in invalid_state
assert "return sigs_seen" not in invalid_state
assert "static void pause_and_low_level_reboot(unsigned magic) NORETURN;" in SOURCE
assert "bb_got_signal" not in delayed
assert delayed.index("INIT_SIGNAL_PENDING_SHUTDOWN") < delayed.index(
    "INIT_SIGNAL_PENDING_QUIT"
)
assert delayed.index("INIT_SIGNAL_PENDING_QUIT") < delayed.index(
    "INIT_SIGNAL_PENDING_HUP"
)
assert delayed.index("INIT_SIGNAL_PENDING_HUP") < delayed.index(
    "INIT_SIGNAL_PENDING_INT"
)
assert "init_install_delayed_signal_handlers()" in SOURCE
assert "bb_signals_recursive_norestart(0" not in SOURCE
assert "signal(SIGCONT, record_signo)" in stop_handler
assert "volatile sig_atomic_t events" in SIGNAL_PENDING
assert "pending->events |= flag" in SIGNAL_PENDING
assert "pending->events = 0;" in SIGNAL_PENDING
assert "The main loop" in SIGNAL_PENDING

state_validation = section(
    SIGNAL_PENDING,
    "static inline int\ninit_signal_pending_state_is_valid",
    "/* Return 1 when recorded",
)
assert "events < 0" in state_validation
assert "(events & valid_events) != events" in state_validation
assert "INIT_SIGNAL_PENDING_SHUTDOWN" in state_validation
assert "init_signal_pending_shutdown_signal_valid" in state_validation
assert "SIGTERM" in SIGNAL_PENDING and "SIGUSR1" in SIGNAL_PENDING
for helper_start, helper_end in (
    ("init_signal_pending_record(struct init_signal_pending *pending", "/* Caller blocks"),
    ("init_signal_pending_take(struct init_signal_pending *pending", "/*\n * While waitfor()"),
    ("init_signal_pending_take_urgent(struct init_signal_pending *pending", "/* Requeue"),
):
    helper = section(SIGNAL_PENDING, helper_start, helper_end)
    assert "init_signal_pending_state_is_valid(pending)" in helper

for test_name in (
    "test_collects_distinct_delayed_events",
    "test_coalesces_repeated_events_without_losing_other_events",
    "test_retains_shutdown_mode_and_clears_each_batch",
    "test_restores_a_batch_without_overwriting_newer_shutdown",
    "test_ignores_unhandled_signals_and_rejects_invalid_state",
    "test_take_urgent_keeps_reload_and_ctrl_alt_del_pending",
    "test_take_urgent_handles_restart_without_clearing_deferred_events",
    "test_rejects_corrupt_pending_state",
    "test_pending_sigcont_during_handler_setup_is_delivered",
):
    assert f"static void {test_name}(void)" in SIGNAL_TEST, test_name
    assert f"{test_name}();" in SIGNAL_TEST, test_name
assert "init_signal_pending.h" in WORKFLOW
assert "tests/init_signal_pending.c" in WORKFLOW
assert "Compile and run delayed signal accumulator regression" in WORKFLOW
assert "static sigset_t pending_sigcont_unblock_set;" in SIGNAL_TEST
test_sigcont_handler = section(
    SIGNAL_TEST,
    "static void pending_sigcont_stop_test_handler(int signo)",
    "static void test_pending_sigcont_during_handler_setup_is_delivered(void)",
)
assert "sigprocmask(SIG_UNBLOCK, &pending_sigcont_unblock_set, NULL)" in test_sigcont_handler
assert "sigemptyset" not in test_sigcont_handler
assert "sigaddset" not in test_sigcont_handler

print("BusyBox PID1 deferred reap queue and signal-context contract: PASS")


# fork()/vfork() failures must never be stored as negative inittab PIDs.
spawn = section(SOURCE, "static pid_t run(const struct init_action *a)", "static struct init_action *mark_terminated(pid_t pid)")
assert "if (pid != 0)" in spawn
assert "if (pid < 0)" in spawn
assert spawn.index("if (pid < 0)") < spawn.index("sigprocmask_allsigs(SIG_UNBLOCK)")
assert "return init_spawn_action_pid(pid);" in spawn
assert "return pid;" not in spawn
assert "return fork_result > 0 ? fork_result : 0;" in SPAWN_POLICY
for test_name in (
    "test_successful_child_pid_is_preserved",
    "test_child_result_is_not_recorded_as_parent_pid",
    "test_fork_failure_is_normalized_to_no_child",
):
    assert f"static void {test_name}(void)" in SPAWN_TEST, test_name
    assert f"{test_name}();" in SPAWN_TEST, test_name
assert "init_spawn_policy.h" in WORKFLOW
assert "tests/init_spawn_policy.c" in WORKFLOW
assert "Compile and run fork failure PID normalization regression" in WORKFLOW
print("BusyBox init fork failure PID normalization source contract: PASS")


# The delayed KILL child must revalidate the exact process generation after sleeping.
action_struct = section(SOURCE, "struct init_action {", "};")
assert "unsigned long long pid_start_time;" in action_struct
assert "procps_read_pid_start_time((unsigned int)a->pid" in reload
assert "a->pid > 0" in reload
assert reload.index("procps_read_pid_start_time") < reload.index("kill(a->pid, SIGTERM)")
assert reload.index("init_delayed_kill_wait(CONFIG_FEATURE_KILL_DELAY)") < reload.index(
    "procps_pid_generation_is_current"
)
assert reload.index("procps_pid_generation_is_current") < reload.index(
    "init_delayed_kill_is_authorized"
) < reload.index("kill(a->pid, SIGKILL)")
assert "a->pid_start_time != 0" in reload
assert "return pid > 0 && expected_start_time != 0 && generation_status == 1;" in DELAYED_KILL_POLICY
assert "while (seconds != 0)" in DELAYED_KILL_POLICY
assert "seconds = sleep(seconds);" in DELAYED_KILL_POLICY
for test_name in (
    "test_interrupted_sleep_completes_the_remaining_delay",
    "test_zero_delay_does_not_sleep",
):
    assert f"static void {test_name}(void)" in DELAYED_KILL_TEST, test_name
    assert f"{test_name}();" in DELAYED_KILL_TEST, test_name
for test_name in (
    "test_same_positive_pid_generation_is_authorized",
    "test_invalid_pid_is_never_authorized",
    "test_missing_generation_snapshot_is_never_authorized",
    "test_vanished_reused_or_unreadable_generation_is_skipped",
):
    assert f"static void {test_name}(void)" in DELAYED_KILL_TEST, test_name
    assert f"{test_name}();" in DELAYED_KILL_TEST, test_name
assert "init_delayed_kill_policy.h" in WORKFLOW
assert "tests/init_delayed_kill_policy.c" in WORKFLOW
assert "Compile and run delayed init SIGKILL generation regression" in WORKFLOW
print("BusyBox init delayed SIGKILL generation source contract: PASS")


# A later inittab reload must drain signal-handler reaps before cancelling
# the tracked child, and must service urgent events during an EINTR wait.
assert "static pid_t delayed_kill_child_pid;" in SOURCE
cancel = section(
    SOURCE,
    "static void cancel_delayed_kill_child(void)",
    "static void reload_inittab(void)",
)
assert "kill(pid, SIGKILL)" in cancel
assert "init_delayed_kill_reap_child(pid, waitpid," in cancel
assert "check_delayed_wait_signals);" in cancel
assert "waitpid(pid, NULL, 0)" not in cancel
assert SOURCE.index("static void check_delayed_wait_signals(void);") < SOURCE.index(
    "static void cancel_delayed_kill_child(void)"
)
assert reload.index("sigprocmask(SIG_BLOCK") < reload.index("init_reap_queue_drain")
assert reload.index("init_reap_queue_drain") < reload.index(
    "mark_terminated(pending_pids[i])"
) < reload.index("cancel_delayed_kill_child();") < reload.index("parse_inittab();")
assert "cannot block SIGTSTP before reloading inittab" in reload
assert "cannot restore SIGTSTP mask after inittab reload" in reload
assert "pause_and_low_level_reboot(RB_HALT_SYSTEM)" in reload
assert "delayed_kill_child_pid =" in reload
assert "init_delayed_kill_track_child_pid(child_pid)" in reload
mark = section(
    SOURCE,
    "static struct init_action *mark_terminated(pid_t pid)",
    "static void flush_pending_reaped_children(void)",
)
assert "init_delayed_kill_after_reap" in mark
assert "return child_pid > 0 ? child_pid : (pid_t)0;" in DELAYED_KILL_POLICY
assert "timer_child_pid == reaped_pid" in DELAYED_KILL_POLICY
flush = section(
    SOURCE,
    "static void flush_pending_reaped_children(void)\n{",
    "static void check_delayed_wait_signals(void);",
)
assert SOURCE.index("static void pause_and_low_level_reboot(unsigned magic) NORETURN;") < SOURCE.index(
    "static void flush_pending_reaped_children(void)\n{"
)
assert "sigemptyset(&tstp_set) != 0" in flush
assert "sigaddset(&tstp_set, SIGTSTP) != 0" in flush
assert "if (sigprocmask(SIG_BLOCK, &tstp_set, &old_set) != 0)" in flush
drain = flush.index("init_reap_queue_drain(")
corrupt = flush.index("if (pending_count < 0)")
restore = flush.index("if (sigprocmask(SIG_SETMASK, &old_set, NULL) != 0)")
mark = flush.index("mark_terminated(pending_pids[i])")
assert drain < corrupt < restore < mark
assert flush.count("pause_and_low_level_reboot(RB_HALT_SYSTEM)") == 4
assert "return;" not in flush
assert "(void)sigprocmask(SIG_SETMASK" not in flush
assert "errno = saved_errno;" in flush
wait_policy = DELAYED_KILL_POLICY[
    DELAYED_KILL_POLICY.index("static inline int init_delayed_kill_reap_child"):
    DELAYED_KILL_POLICY.index("/*\n * A delayed SIGKILL is authorized")
]
assert "waited = wait_child(pid, NULL, 0);" in wait_policy
assert wait_policy.index("errno == EINTR") < wait_policy.index("service_signals();")
assert "errno == ECHILD" in wait_policy
assert "return EINVAL;" in wait_policy and "return EIO;" in wait_policy
for test_name in (
    "test_reap_services_urgent_events_after_each_eintr",
    "test_reap_accepts_already_reaped_child",
    "test_reap_rejects_unexpected_child",
    "test_reap_preserves_wait_errors",
    "test_reap_rejects_invalid_inputs",
    "test_timer_child_pid_tracking",
    "test_only_matching_timer_child_reap_clears_tracking",
):
    assert f"static void {test_name}(void)" in DELAYED_KILL_TEST, test_name
    assert f"{test_name}();" in DELAYED_KILL_TEST, test_name
print("BusyBox init delayed KILL cancellation and urgent-signal contract: PASS")


reset_signals = section(
    SOURCE,
    "static int reset_sighandlers_and_unblock_sigs(void)",
    "/* Wrapper around exec:",
)
assert "if (sigprocmask_allsigs(SIG_UNBLOCK) != 0)" in reset_signals
assert "return errno > 0 ? errno : EIO;" in reset_signals

mask_wrapper = section(
    SIGNALS,
    "int FAST_FUNC sigprocmask_allsigs(int how)",
    "void FAST_FUNC bb_signals(",
)
assert "if (sigfillset(&set) != 0)" in mask_wrapper
assert mask_wrapper.index("sigfillset(&set)") < mask_wrapper.index(
    "return sigprocmask(how, &set, NULL)"
)

shutdown_handler = section(
    SOURCE,
    "static void halt_reboot_pwoff(int sig) NORETURN;",
    "/* Handler for QUIT",
)
assert "signal_error = reset_sighandlers_and_unblock_sigs();" in shutdown_handler
assert "pause_and_low_level_reboot(RB_HALT_SYSTEM)" in shutdown_handler
restart_action = section(
    SOURCE,
    "static void exec_restart_action(void)",
    "static void record_init_delayed_signal(int signo)",
)
assert "signal_error = reset_sighandlers_and_unblock_sigs();" in restart_action
assert "pause_and_low_level_reboot(RB_HALT_SYSTEM)" in restart_action

spawn = section(SOURCE, "static pid_t run(const struct init_action *a)", "static struct init_action *mark_terminated(pid_t pid)")
assert "if (sigprocmask_allsigs(SIG_BLOCK) != 0)" in spawn
assert "if (sigprocmask_allsigs(SIG_UNBLOCK) != 0)" in spawn
assert "if (reset_sighandlers_and_unblock_sigs() != 0)" in spawn
assert spawn.count("sigprocmask_allsigs(") == 2
assert "reset_sighandlers_and_unblock_sigs();" not in [
    line.strip() for line in SOURCE.splitlines()
]

# console_init() opens the shared console with O_NONBLOCK for logging.
# Clearing it with F_SETFL after fork would also change PID1's descriptors.
askfirst = section(
    SOURCE,
    "if (BB_MMU && (a->action_type & ASKFIRST)) {",
    "/*\n\t * When a file named /.init_enable_core",
)
assert "open(s, O_RDWR | O_NONBLOCK | O_NOCTTY)" in SOURCE
assert "init_askfirst_wait_for_input(STDIN_FILENO)" in askfirst
assert "fcntl(STDIN_FILENO, F_SETFL" not in askfirst
assert askfirst.index("init_askfirst_wait_for_input(STDIN_FILENO)") < askfirst.index(
    "safe_read(STDIN_FILENO, &c, 1)"
)
assert "errno == EINTR || errno == EAGAIN" in askfirst
assert "cannot wait for askfirst console input" in askfirst
assert "cannot read askfirst console input" in askfirst
assert "_exit(EXIT_FAILURE)" in askfirst
askfirst_wait = section(
    ASKFIRST_POLICY,
    "static inline int\ninit_askfirst_wait_for_input",
    "\n#endif",
)
assert "poll(&pfd, 1, -1)" in askfirst_wait
assert askfirst_wait.index("POLLNVAL") < askfirst_wait.index("POLLERR")
assert "errno = EBADF;" in askfirst_wait
assert "errno = EIO;" in askfirst_wait
assert "POLLIN | POLLHUP" in askfirst_wait
assert "F_SETFL" in ASKFIRST_POLICY
assert "init_askfirst_wait_for_input" in ASKFIRST_TEST
for test_name in (
    "test_wait_for_input_does_not_change_shared_nonblocking_flags",
    "test_wait_for_input_returns_when_data_is_already_ready",
    "test_wait_for_input_rejects_poll_error",
    "test_wait_for_input_rejects_invalid_descriptor",
):
    assert f"{test_name}(void)" in ASKFIRST_TEST, test_name
    assert f"{test_name}();" in ASKFIRST_TEST, test_name

# A queued PID is no longer safe to match after PID1 can fork again. Drain
# deferred stop-handler reaps while all signals are blocked before fork(), and
# reconcile any child reaped during the subsequent signal-unblock window before
# run_actions advances to another spawn.
run = section(SOURCE, "static pid_t run(const struct init_action *a)", "static struct init_action *mark_terminated(pid_t pid)")
fork_call = run.find("pid = fork();")
vfork_call = run.find("pid = vfork();")
spawn_calls = [pos for pos in (fork_call, vfork_call) if pos >= 0]
assert spawn_calls
assert run.index("sigprocmask_allsigs(SIG_BLOCK)") < run.index("flush_pending_reaped_children();") < min(spawn_calls)
assert "if (pid <= 0) {\n\t\t/* run() may have been interrupted after reaping unrelated children. */\n\t\tflush_pending_reaped_children();\n\t\treturn;\n\t}" in waitfor
run_actions = section(SOURCE, "static void run_actions(int action_type)", "static void new_init_action(")
once_actions = section(run_actions, "if (a->action_type & (SYSINIT | WAIT | ONCE | CTRLALTDEL | SHUTDOWN))", "if (a->action_type & (RESPAWN | ASKFIRST))")
assert re.search(r"waitfor\(pid\);\s*\}\s*else\s*\{\s*/\* ONCE children.*?flush_pending_reaped_children\(\);", once_actions, re.DOTALL)
respawn_actions = run_actions[run_actions.index("if (a->action_type & (RESPAWN | ASKFIRST))"):]
assert re.search(r"if \(a->pid == 0\)\s*\{\s*a->pid = run\(a\);\s*/\* A stop handler.*?flush_pending_reaped_children\(\);", respawn_actions, re.DOTALL)
assert "test_drain_reaped_pid_before_reuse_by_next_action" in TEST
assert "test_drain_reaped_pid_before_reuse_by_next_action();" in TEST
print("BusyBox init deferred-reap PID reuse boundary contract: PASS")
