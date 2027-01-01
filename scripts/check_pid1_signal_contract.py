#!/usr/bin/env python3
"""Source contract for PID 1 deferred signals and child reaping."""

from pathlib import Path
from fnmatch import fnmatchcase
def path_filter_match_count(filters, path):
    matches = 0
    for line in filters.splitlines():
        entry = line.strip()
        if not entry.startswith("- "):
            continue
        pattern = entry[2:].strip().strip('"').strip("'")
        if fnmatchcase(path, pattern):
            matches += 1
    return matches
def path_filter_covers(filters, path):
    return path_filter_match_count(filters, path) > 0

init = Path("trunk/user/rc/src/init.c").read_text()
policy = Path("trunk/user/rc/src/pid1_signal_policy.h").read_text()
pid1_test = Path("trunk/user/rc/src/tests/pid1_signal_policy.c").read_text()
sync_wait_policy = Path("trunk/user/rc/src/pid1_sync_child_wait_policy.h").read_text()
sync_wait_test = Path("trunk/user/rc/src/tests/pid1_sync_child_wait_policy.c").read_text()
workflow = Path(".github/workflows/httpd-security.yml").read_text()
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
def array_items(source, name):
    start = source.index("static const int " + name + "[]")
    end = source.index("};", start)
    return set(source[start:end].split("{", 1)[1].replace(",", " ").split())
event = body(init, "catch_sig_event(int sig)")
shutdown = body(init, "catch_sig_shutdown(int sig)")
reap = body(init, "catch_sig_reap(int sig)")
fatal = body(init, "handle_sig_fatal(int sig)")
main_loop = body(init, "init_main_loop(void)")
setup = body(init, "init_signals(int *sigusr1_status, int *sigchld_handler_status,")
assert "pid1_signal_record_event(&signal_state, sig);" in event
assert not any(token in event for token in ("printf(", "dprintf(", "strsignal(", "notify_shutdown", "shutdown_router("))
assert "pid1_signal_record_shutdown(&signal_state, sig);" in shutdown
assert not any(token in shutdown for token in ("printf(", "dprintf(", "strsignal(", "shutdown_router(", "system("))
assert "pid1_signal_reap_available_children(&signal_state, waitpid);" in reap
reaper_policy = body(policy, "pid1_signal_reap_available_children(")
assert "wait_child(-1, NULL, WNOHANG)" in reaper_policy
assert "int saved_errno = errno;" in reaper_policy
assert "errno = saved_errno;" in reaper_policy
assert "pid1_signal_record_child_reaped(" in reaper_policy
assert "errno == EINTR" in reaper_policy
assert "test_pid1_signal_reaper_preserves_errno" in pid1_test
assert not any(token in reap for token in ("printf(", "dprintf(", "perror(", "fprintf("))
assert array_items(init, "signals_fatal") == {
    "SIGILL", "SIGSEGV", "SIGABRT", "SIGFPE", "SIGBUS", "SIGSYS", "SIGTRAP"
}
assert array_items(init, "signals_shutdown") == {"SIGPWR", "SIGQUIT", "SIGTERM"}
assert "sa.sa_handler = catch_sig_shutdown;" in setup
setup_compact = "".join(setup.split())
for token in (
    "init_signal_install_status(first_status,signals_fatal[i],&sa)",
    "init_signal_install_status(first_status,signals_shutdown[i],&sa)",
    "*sigchld_handler_status=init_signal_install_status(0,SIGCHLD,&sa)",
    "status=init_signal_install_status(0,signals_event[i],&sa)",
):
    assert token in setup_compact, "missing checked PID 1 signal install: " + token
assert "pid1_signal_install_action(sigaction, signal_number, action)" in init
optional_event_policy = body(policy, "pid1_signal_event_failure_is_optional(int signal_number)")
assert "return signal_number == SIGHUP || signal_number == SIGUSR2;" in optional_event_policy
reserved_event = body(policy, "pid1_signal_reserved_event_safety_status(int handler_status, int block_status)")
assert "handler_status == 0 || block_status == 0" in reserved_event
assert "return handler_status;" in reserved_event
assert "test_optional_event_signal_failure_classification" in pid1_test
assert "test_sigusr2_requires_handler_or_successful_block" in pid1_test
assert "test_sigusr2_requires_handler_or_successful_block();" in pid1_test
assert "test_sighup_requires_handler_or_successful_block" in pid1_test
assert "test_sighup_requires_handler_or_successful_block();" in pid1_test
assert "if(!sigusr1_status||!sigchld_handler_status||!optional_signal_status||!sigusr2_handler_status||!sighup_handler_status)" in setup_compact
assert "*sigusr1_status=EIO" in setup_compact
assert "*sigchld_handler_status=EIO;" in setup_compact
assert "*optional_signal_status=0;" in setup_compact
assert "*sigusr2_handler_status=EIO;" in setup_compact
assert "*sighup_handler_status=EIO;" in setup_compact
assert "signals_event[i]==SIGUSR2" in setup_compact
assert "*sigusr2_handler_status=status" in setup_compact
assert "signals_event[i]==SIGHUP" in setup_compact
assert "*sighup_handler_status=status" in setup_compact
assert "*sigusr2_handler_status=mask_status" in setup_compact
assert "*sighup_handler_status=mask_status" in setup_compact
assert "first_status=pid1_signal_status_merge(first_status,*sigchld_handler_status)" not in setup_compact
assert "signals_event_required,ARRAY_SIZE(signals_event_required)" in setup_compact
assert "pid1_signal_event_failure_is_optional(signals_event[i])" in setup_compact
assert "*optional_signal_status=pid1_signal_status_merge(*optional_signal_status,status)" in setup_compact
assert "signals_event[i]==SIGUSR1" in setup_compact
assert "status=init_signal_install_status(0,signals_event[i],&sa)" in setup_compact
assert "*sigusr1_status=status" in setup_compact
assert "*sigusr1_status=mask_status" in setup_compact
event_handler_start = init.index("sa.sa_handler = catch_sig_event;")
event_handler_end = init.index("return first_status;", event_handler_start)
event_handler_setup = init[event_handler_start:event_handler_end]
assert "&sa.sa_mask, signals_event_required, ARRAY_SIZE(signals_event_required)" in event_handler_setup
assert "&sa.sa_mask, signals_shutdown, ARRAY_SIZE(signals_shutdown)" in event_handler_setup
assert "handle_sig_fatal((int)signal_state.shutdown_signal);" in main_loop
assert "signal_state.shutdown_pending && !shutdown_handled" in main_loop
assert "usr1_block_status = control_signal(SIGUSR1, SIG_BLOCK);" in main_loop
main_loop_compact = "".join(main_loop.split())
assert "init_signals(&usr1_handler_status,&sigchld_handler_status,&optional_signal_status,&sigusr2_handler_status,&sighup_handler_status)" in main_loop_compact
assert "pid1_signal_reserved_event_safety_status(sigusr2_handler_status,mask_status)" in main_loop_compact
assert "signal_status = pid1_signal_status_merge(signal_status, sigusr2_safety_status)" in main_loop
assert "PID 1 cannot safely handle reserved SIGUSR2" in main_loop
assert "pid1_signal_reserved_event_safety_status(sighup_handler_status,mask_status)" in main_loop_compact
assert "signal_status=pid1_signal_status_merge(signal_status,sighup_safety_status)" in main_loop_compact
assert "PID 1 cannot safely handle reserved SIGHUP" in main_loop
assert "mask_status=control_signal(SIGHUP,SIG_BLOCK);" in main_loop_compact
assert "pid1_signal_usr1_unblock_allowed(usr1_handler_status" in main_loop
console_mode = body(policy, "pid1_signal_console_shell_async_allowed(")
assert "return sigchld_handler_status == 0 || reap_polling != 0;" in console_mode
assert "test_console_shell_async_mode_uses_handler_or_polling" in pid1_test
poll_yield = body(policy, "pid1_signal_reap_polling_should_yield(")
poll_yield_compact = "".join(poll_yield.split())
assert "returnreap_polling!=0&&(noconsole!=0||console_shell_pid>0);" in poll_yield_compact
recovery_start = body(policy, "pid1_signal_console_shell_recovery_start_allowed(")
recovery_start_compact = "".join(recovery_start.split())
assert "returnwait_mask_build_status!=0&&!noconsole&&!shutdown_pending&&console_shell_pid<=0;" in recovery_start_compact
assert "test_reap_polling_preserves_interactive_console_restart_path" in pid1_test
assert "test_wait_mask_failure_keeps_interactive_console_recovery_available" in pid1_test
poll_required = body(policy, "pid1_signal_reap_polling_required(")
assert "return sigchld_handler_status != 0;" in poll_required
poll_resume = body(policy, "pid1_signal_reap_polling_can_resume(")
assert "sigchld_handler_status == 0 && mask_recovery_status == 0" in poll_resume
assert "test_sigchld_failure_requires_persistent_reap_polling" in pid1_test
main_loop_compact = "".join(main_loop.split())
poll_gate_at = main_loop_compact.index("if(pid1_signal_reap_polling_required(sigchld_handler_status))")
poll_enable_at = main_loop_compact.index("pid1_sigchld_reap_polling=1;", poll_gate_at)
router_gate_at = main_loop_compact.index("if(dev_init_status==0&&nvram_node_result==0")
router_call_at = main_loop_compact.index("router_init_status=init_router();", router_gate_at)
router_gate = main_loop_compact[router_gate_at:router_call_at]
assert poll_gate_at < poll_enable_at < router_gate_at
assert "signal_status==0" in router_gate
assert "sigchld_handler_status" not in router_gate
assert main_loop_compact.index("usr1_block_status=control_signal(SIGUSR1,SIG_BLOCK);") < main_loop_compact.index("init_signals(&usr1_handler_status,&sigchld_handler_status,&optional_signal_status,&sigusr2_handler_status)")
usr1_release_allowed_at = main_loop_compact.index(
    "pid1_signal_usr1_unblock_allowed(usr1_handler_status,usr1_block_status)"
)
usr1_release_call_at = main_loop_compact.index(
    "control_signal(SIGUSR1,SIG_UNBLOCK)"
)
usr1_release_status_at = main_loop_compact.index(
    "pid1_signal_usr1_unblock_status(usr1_handler_status,usr1_block_status,mask_status)"
)
usr1_release_gate_at = main_loop_compact.index(
    "if(dev_init_status==0&&nvram_node_result==0"
)
assert usr1_release_allowed_at < usr1_release_call_at < usr1_release_status_at < usr1_release_gate_at
assert "signal_status=pid1_signal_status_merge(signal_status,usr1_unblock_status)" in main_loop_compact
usr1_unblock_policy = body(policy, "pid1_signal_usr1_unblock_status(")
assert "if (handler_status != 0)" in usr1_unblock_policy
assert "if (block_status != 0)" in usr1_unblock_policy
assert "return unblock_status;" in usr1_unblock_policy
assert "test_usr1_unblock_failure_is_a_router_startup_error" in pid1_test
assert "test_usr1_unblock_failure_is_a_router_startup_error();" in pid1_test
signal_mask = body(policy, "pid1_signal_update_mask")
signal_mask_control = body(init, "control_signal(int sig, int how)")
signal_mask_setup = body(init, "init_signal_mask_update(int how,")
main_loop_compact = "".join(main_loop.split())
assert "init_signal_mask_update(how,&set,NULL," in "".join(signal_mask_control.split())
assert "pid1_signal_update_mask(sigprocmask,how,set,old_set)" in "".join(signal_mask_setup.split())
assert "errno = 0;" in signal_mask and "returnerrno>0?errno:EIO;" in "".join(signal_mask.split())
reset_body = body(init, "/* Reset signal handlers installed by PID 1 and release inherited masks. */")
reset_compact = "".join(reset_body.split())
for token in ("signals_event[i]", "signals_shutdown[i]", "signals_fatal[i]"):
    assert token in reset_body, "reset_signals omits installed PID 1 group: " + token
assert "pid1_signal_install_action(sigaction,signals_event[i],&sa)" in reset_compact
assert "pid1_signal_install_action(sigaction,signals_shutdown[i],&sa)" in reset_compact
assert "pid1_signal_install_action(sigaction,signals_fatal[i],&sa)" in reset_compact
assert "pid1_signal_update_mask(sigprocmask,SIG_UNBLOCK,&set,NULL)" in reset_compact
assert "if(sigemptyset(&sa.sa_mask)<0)" in reset_compact
assert "if(sigfillset(&set)<0)" in reset_compact
shell = body(init, "run_shell(int timeout, int nowait,")
shell_compact = "".join(shell.split())
fork_errno_policy = "".join(
    body(policy, "pid1_signal_console_shell_fork_failure_errno(").split()
)
assert "if(mask_status>0)returnmask_status;" in fork_errno_policy
assert "if(fork_error>0)returnfork_error;" in fork_errno_policy
assert "returnEIO;" in fork_errno_policy
fork_errno_select = shell_compact.index(
    "failure_errno=pid1_signal_console_shell_fork_failure_errno(fork_error,mask_status);"
)
fork_perror = shell_compact.index('perror("fork");', fork_errno_select)
fork_errno_restore = shell_compact.index(
    "rc_service_lifecycle_restore_errno(failure_errno);", fork_perror
)
fork_failure_return = shell_compact.index("return-1;", fork_errno_restore)
assert (
    fork_errno_select < fork_perror < fork_errno_restore < fork_failure_return
), "PID 1 must restore the selected fork/mask errno after perror()"
assert "test_console_shell_fork_failure_errno_survives_perror" in pid1_test
assert "test_console_shell_fork_failure_errno_survives_perror();" in pid1_test
assert "pid1_signal_record_console_shell(&signal_state,(sig_atomic_t)pid)" in shell_compact
assert "pid1_sync_child_wait_with(pid,&init_sync_recovery_shell_wait_ops,NULL)" in shell_compact
assert "waitpid(pid,NULL,WNOHANG)" not in shell_compact
assert "pid1_signal_record_console_shell(&signal_state,(sig_atomic_t)pid)" in shell_compact
assert "pid1_signal_restore_child_mask_with_ops(sigprocmask,&saved_mask,&child_mask,&restore_status,&unblock_status)" in shell_compact
assert "pid1_sigchld_reap_polling=1;" in shell_compact
assert "signal_state.reap_pending=1;" in shell_compact
default_parent = shell_compact.index("default:")
parent_mask_recovery = shell_compact.index(
    "pid1_signal_restore_child_mask_with_ops(", default_parent
)
parent_restore_failure_at = shell_compact.index(
    "if(mask_status!=0){", parent_mask_recovery
)
parent_restore_return_at = shell_compact.index(
    "returnpid;", parent_restore_failure_at
)
parent_restore_failure = shell_compact[
    parent_restore_failure_at:parent_restore_return_at
]
assert (
    default_parent < parent_mask_recovery
    < parent_restore_failure_at < parent_restore_return_at
)
assert "pid1_sigchld_reap_polling=1;" in parent_restore_failure
assert "signal_state.reap_pending=1;" in parent_restore_failure
assert "pid1_sync_child_wait_with(" not in parent_restore_failure
assert "errno=mask_status;" in parent_restore_failure
parent_sync_fallback = shell_compact.index(
    "returnpid1_sync_child_wait_with(pid,&init_sync_recovery_shell_wait_ops,NULL);",
    parent_restore_return_at
)
assert parent_restore_return_at < parent_sync_fallback
parent_mask_gate = shell_compact.index(
    "if(nowait&&pid1_signal_console_shell_sigchld_mask_required(sigchld_handler_status))"
)
parent_mask_failure_at = shell_compact.index("if(mask_error!=0){", parent_mask_gate)
parent_fork_at = shell_compact.index("switch((pid=fork()))", parent_mask_failure_at)
parent_mask_failure = shell_compact[parent_mask_failure_at:parent_fork_at]
assert "nowait=0;" in parent_mask_failure
assert "pid1_signal_reap_polling_required(sigchld_handler_status)" in main_loop
assert "pid1_sigchld_reap_polling=1;" in main_loop_compact
assert "if(pid1_signal_reap_polling_should_yield(pid1_sigchld_reap_polling,noconsole,signal_state.console_shell_pid))break;" in main_loop_compact
assert main_loop_compact.index(
    "if(pid1_signal_reap_polling_should_yield(pid1_sigchld_reap_polling,noconsole,signal_state.console_shell_pid))break;"
) < main_loop_compact.index("pid1_signal_take_console_shell_reaped(")
wait_mask_failure_at = main_loop_compact.index("if(wait_mask_build_status!=0){")
wait_mask_retry_at = main_loop_compact.index("mask_status=init_signal_mask_update(SIG_BLOCK,&wait_mask", wait_mask_failure_at)
wait_mask_failure_branch = main_loop_compact[wait_mask_failure_at:wait_mask_retry_at]
assert "pid1_signal_console_shell_recovery_start_allowed(wait_mask_build_status,noconsole,signal_state.shutdown_pending,signal_state.console_shell_pid)" in wait_mask_failure_branch
assert "run_shell(0,pid1_signal_console_shell_async_allowed(sigchld_handler_status,pid1_sigchld_reap_polling),sigchld_handler_status)" in wait_mask_failure_branch
reaper_yield = (
    "if(pid1_signal_reap_polling_after_shell_start_failure_should_yield("
    "pid1_sigchld_reap_polling,signal_state.console_shell_pid))break;"
)
assert reaper_yield in wait_mask_failure_branch
assert wait_mask_failure_branch.index("run_shell(") < wait_mask_failure_branch.index(reaper_yield)
assert wait_mask_failure_branch.index(reaper_yield) < wait_mask_failure_branch.index("continue;")
reaper_yield_policy = body(
    policy,
    "pid1_signal_reap_polling_after_shell_start_failure_should_yield("
)
assert "return reap_polling != 0 && console_shell_pid <= 0;" in reaper_yield_policy
assert "test_failed_recovery_shell_start_yields_to_child_reaper" in pid1_test
assert "test_failed_recovery_shell_start_yields_to_child_reaper();" in pid1_test
assert "if(pid1_sigchld_reap_polling)break;" in main_loop_compact
assert "failed shell start must not starve the periodic child drain" in main_loop
assert "pid1_signal_console_shell_async_allowed(sigchld_handler_status,pid1_sigchld_reap_polling)" in main_loop_compact
assert "signal_state.reap_pending=1;" in shell_compact
assert "test_pid1_child_mask_restore_falls_back_and_reports_persistent_failure" in pid1_test
restore_child_mask = body(policy, "pid1_signal_restore_child_mask_with_ops(")
restore_child_mask_compact = "".join(restore_child_mask.split())
assert "pid1_signal_update_mask(update,SIG_SETMASK,saved_mask,NULL)" in restore_child_mask_compact
assert "pid1_signal_update_mask(update,SIG_UNBLOCK,child_mask,NULL)" in restore_child_mask_compact
assert "if(restore_status==0||unblock_status==0)return0;" in restore_child_mask_compact
assert "returnrestore_status;" in restore_child_mask_compact
assert "pid1_signal_reap_polling_required(sigchld_handler_status)" in main_loop
assert "pid1_sigchld_reap_polling=1;" in main_loop_compact
assert "if(pid1_signal_reap_polling_should_yield(pid1_sigchld_reap_polling,noconsole,signal_state.console_shell_pid))break;" in main_loop_compact
assert main_loop_compact.index(
    "if(pid1_signal_reap_polling_should_yield(pid1_sigchld_reap_polling,noconsole,signal_state.console_shell_pid))break;"
) < main_loop_compact.index("pid1_signal_take_console_shell_reaped(")
wait_mask_failure_at = main_loop_compact.index("if(wait_mask_build_status!=0){")
wait_mask_retry_at = main_loop_compact.index("mask_status=init_signal_mask_update(SIG_BLOCK,&wait_mask", wait_mask_failure_at)
wait_mask_failure_branch = main_loop_compact[wait_mask_failure_at:wait_mask_retry_at]
assert "pid1_signal_console_shell_recovery_start_allowed(wait_mask_build_status,noconsole,signal_state.shutdown_pending,signal_state.console_shell_pid)" in wait_mask_failure_branch
assert "run_shell(0,pid1_signal_console_shell_async_allowed(sigchld_handler_status,pid1_sigchld_reap_polling),sigchld_handler_status)" in wait_mask_failure_branch
assert "if(pid1_sigchld_reap_polling)break;" in main_loop_compact
assert "failed shell start must not starve the periodic child drain" in main_loop
assert "pid1_signal_console_shell_async_allowed(sigchld_handler_status,pid1_sigchld_reap_polling)" in main_loop_compact
assert "signal_state.reap_pending||pid1_sigchld_reap_polling" in main_loop_compact
assert "pid1_signal_reap_available_children(&signal_state,waitpid);" in main_loop_compact
assert "init_signal_mask_update(SIG_UNBLOCK,&child_reap_mask,NULL," in main_loop_compact
resume_gate_at = main_loop_compact.index(
    "pid1_signal_reap_polling_can_resume(sigchld_handler_status,mask_recovery_status)"
)
poll_reset_at = main_loop_compact.index("pid1_sigchld_reap_polling=0;", resume_gate_at)
assert resume_gate_at < poll_reset_at
sync_wait = body(sync_wait_policy, "pid1_sync_child_wait_with(")
sync_wait_compact = "".join(sync_wait.split())
assert "blocking_wait?0:WNOHANG" in sync_wait_compact
assert "backoff_status!=0" in sync_wait_compact
assert "blocking_wait=1;" in sync_wait_compact
assert "blocking_wait&&waited_pid<0&&wait_error==EINTR" in sync_wait_compact
assert "record_reap_pending_fn(context)" in sync_wait_compact

assert "ops->queued_work_pending_fn(context)" in sync_wait_compact
queued_work = body(init, "init_sync_recovery_shell_queued_work_pending(")
for token in (
    "signal_state.usr1_pending",
    "signal_state.alarm_pending",
    "signal_state.reap_pending",
    "signal_state.console_shell_reaped",
):
    assert token in queued_work
assert "init_sync_recovery_shell_queued_work_pending" in init
assert "test_queued_work_during_interrupted_backoff_returns_to_pid1" in sync_wait_test
assert "test_queued_work_interrupting_blocking_wait_returns_to_pid1" in sync_wait_test
assert "return init_sync_recovery_shell_wait_backoff();" in body(init, "init_sync_recovery_shell_backoff(")
sync_reaped = "".join(body(init, "init_sync_recovery_shell_record_reaped(").split())
sync_pending = "".join(body(init, "init_sync_recovery_shell_record_reap_pending(").split())
assert "pid1_signal_record_child_reaped(&signal_state,(sig_atomic_t)pid);" in sync_reaped
assert "signal_state.reap_pending=1;" in sync_pending
for case in (
    "test_interrupted_backoff_switches_to_blocking_wait_for_same_child",
    "test_interrupted_wnohang_switches_to_blocking_wait",
    "test_blocking_wait_retries_eintr_without_returning_to_wnohang_polling",
    "test_shutdown_request_schedules_reap_and_returns",
    "test_blocking_wait_error_schedules_pid1_reap",
    "test_echild_is_recorded_as_already_reaped",
):
    assert case in sync_wait_test and case + "();" in sync_wait_test
assert "if(reset_status!=0)" in shell_compact and "_exit(126);" in shell_compact
fatal = body(init, "handle_sig_fatal(int sig)")
assert "reset_status = reset_signals();" in fatal
assert "wait_mask_build_status" in main_loop
assert "if(!wait_mask_ready&&!signal_state.shutdown_pending)" in main_loop_compact
assert "original_mask_ready?NULL:&original_mask" in main_loop_compact
mask_recovery = body(init, "init_main_loop_restore_work_mask(")
mask_recovery_compact = "".join(mask_recovery.split())
assert "pid1_signal_alarm_fallback_wait_restore_mask(" in mask_recovery
assert "*original_mask_ready=0;" in mask_recovery_compact
assert "*work_mask_recovery_pending=1;" in mask_recovery_compact
assert "init_main_loop_restore_work_mask(&original_mask_ready,&wait_mask_ready,&work_mask_recovery_pending,&original_mask,&wait_mask," in main_loop_compact
assert main_loop_compact.count("init_main_loop_restore_work_mask(") == 3
assert "if(work_mask_recovery_pending)" in main_loop_compact
assert "while(!work_mask_recovery_pending&&" in main_loop_compact
mask_retry_policy = body(
    policy, "pid1_signal_mask_recovery_retry_required(int recovery_pending,"
)
mask_retry_policy_compact = "".join(mask_retry_policy.split())
assert "recovery_pending!=0&&unblock_status!=0&&shutdown_pending==0" in mask_retry_policy_compact
mask_retry_gate = (
    "if(pid1_signal_mask_recovery_retry_required(work_mask_recovery_pending,"
    "mask_status,signal_state.shutdown_pending)){"
)
mask_retry_at = main_loop_compact.index(mask_retry_gate)
mask_retry_reap_at = main_loop_compact.index(
    "pid1_signal_reap_available_children(&signal_state,waitpid);", mask_retry_at
)
mask_retry_sleep_at = main_loop_compact.index("sleep(1U);", mask_retry_reap_at)
mask_retry_continue_at = main_loop_compact.index("continue;", mask_retry_sleep_at)
normal_wait_mask_at = main_loop_compact.index(
    "if(!wait_mask_ready&&!signal_state.shutdown_pending)"
)
assert mask_retry_at < mask_retry_reap_at < mask_retry_sleep_at < mask_retry_continue_at < normal_wait_mask_at
assert "test_pid1_mask_recovery_retries_before_normal_wait" in pid1_test
assert "test_pid1_mask_recovery_retries_before_normal_wait();" in pid1_test
assert "if(!wait_mask_ready&&!signal_state.shutdown_pending)" in main_loop_compact
assert "SIG_UNBLOCK,&wait_mask,NULL," in main_loop_compact
assert "init_signal_mask_update(SIG_BLOCK,&wait_mask,NULL," in main_loop_compact
assert "init_signal_mask_update(SIG_BLOCK,&wait_mask,NULL," in main_loop_compact
assert "if(sigsuspend(&original_mask)<0&&errno!=EINTR)" in main_loop_compact
assert "test_pid1_signal_mask_update_reports_failures" in pid1_test
assert "shutdown_router(0);" in fatal and "reboot(RB_AUTOBOOT);" in fatal
assert "static inline void" in policy
assert "volatile sig_atomic_t shutdown_pending;" in policy
assert "state->shutdown_pending" in policy
session_setup_at = main_loop_compact.index("setsid_result=setsid();")
session_identity_at = main_loop_compact.index(
    "init_router_session_identity_matches(pid1_id", session_setup_at
)
session_failure_gate_at = main_loop_compact.index(
    "if(session_status!=0){console_status=session_status;", session_identity_at
)
console_setup_at = main_loop_compact.index(
    "console_status=init_console(0);", session_failure_gate_at
)
assert session_setup_at < session_identity_at < session_failure_gate_at < console_setup_at
assert "PID 1 console setup skipped because session setup failed" in main_loop

triggers = (
    "trunk/user/rc/src/init.c",
    "trunk/user/rc/src/pid1_signal_policy.h",
    "trunk/user/rc/src/tests/pid1_signal_policy.c",
    "trunk/user/rc/src/pid1_sync_child_wait_policy.h",
    "trunk/user/rc/src/tests/pid1_sync_child_wait_policy.c",
    "scripts/check_pid1_signal_contract.py",
)
push = workflow.split("  pull_request:", 1)[0]
pr = workflow.split("  pull_request:", 1)[1].split("  workflow_dispatch:", 1)[0]
for path in triggers:
    assert path_filter_covers(push, path)
    assert path_filter_covers(pr, path)
print("PID 1 async signal deferral and SIGCHLD reaping contracts: OK")
