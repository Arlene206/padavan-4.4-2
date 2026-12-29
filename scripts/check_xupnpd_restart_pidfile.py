#!/usr/bin/env python3
from pathlib import Path


def body(source: str, signature: str) -> str:
    start = source.rindex(signature)
    opening = source.index("{", start)
    depth = 0
    for position in range(opening, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:position]
    raise AssertionError("unterminated function: " + signature)


source = Path("trunk/user/xupnpd/src/luaxcore.cpp").read_text()
policy = Path("trunk/user/xupnpd/src/restart_pidfile_policy.h").read_text()
tests = Path("trunk/user/xupnpd/src/tests/restart_pidfile_policy.cpp").read_text()

restart_caller = body(policy, "xupnpd_restart_caller_matches_pidfile(")
session_policy = body(policy, "xupnpd_session_group_shutdown_allowed(")
pid_parser = body(policy, "xupnpd_parse_pidfile_identity(")
stat_parser = body(policy, "xupnpd_parse_proc_stat_start_time(")
read_pidfile = body(source, "static int lua_core_readpidfile(")
read_stat = body(source, "static int lua_core_read_proc_start_time(")
generation = body(source, "static int lua_core_pid_generation_state(")
touchpid = body(source, "static int lua_core_touchpid(")
stale = body(source, "static void lua_core_restart_if_stale(")
restart = body(source, "static int lua_core_restart(")
restart_generation = body(source, "static int lua_core_restart_generation_state(")
signal_generation = body(source, "static int lua_core_restart_signal_generation(")
wait_generation = body(source, "static int lua_core_wait_for_generation_exit(")
mainloop = body(source, "static int lua_core_mainloop(lua_State* L)")
atexit_cleanup = body(source, "static void lua_core_run_atexit(lua_State* L)")

assert "return session_id > 0;" in session_policy
assert "test_session_shutdown_requires_isolated_session" in tests
session_setup = mainloop.index("session_status = setsid();")
session_guard = mainloop.index(
    "if (!xupnpd_session_group_shutdown_allowed(session_status))")
event_setup = mainloop.index("if(socketpair(PF_LOCAL,SOCK_STREAM,0,__sig_pipe))")
group_shutdown = mainloop.index("kill(0,SIGTERM)")
session_failure = mainloop[session_guard:event_setup]
assert session_setup < session_guard < event_setup < group_shutdown
assert "session_error = errno ? errno : EPERM;" in session_failure
assert "refusing group shutdown" in session_failure
assert "lua_core_run_atexit(L);" in session_failure
assert "ssdp_done();" in session_failure
assert "listener_clear();" in session_failure
assert "timer_clear();" in session_failure
assert "return 0;" in session_failure
assert "kill(0,SIGTERM)" not in session_failure
assert 'lua_getglobal(L,"atexit")' in atexit_cleanup
assert mainloop.count("lua_core_run_atexit(L);") == 2
assert "INT_MAX" in pid_parser and "contents[position] >= '0'" in pid_parser
assert "contents[position] == '\\n'" in pid_parser
assert "position != length" in pid_parser and "start_time == 0ULL" in pid_parser
assert "contents[position] == ')'" in stat_parser
assert "field <= 22" in stat_parser and "field == 22" in stat_parser
assert "start_time == 0ULL" in stat_parser
assert "legacy" in tests and "start_overflow" in tests
assert "Same numeric PID" in tests
assert "pid_value != (unsigned long)expected_pid" in stat_parser
assert "caller_pid <= 1" in restart_caller
assert "pidfile_pid <= 1" in restart_caller
assert "pidfile_pid == caller_pid" in restart_caller
assert "pidfile_pid == parent_pid" in restart_caller
assert "fread(contents,1,sizeof(contents),fp)" in read_pidfile
assert "fgetc(fp)" in read_pidfile and "ferror(fp)" in read_pidfile
assert "xupnpd_parse_pidfile_identity(contents,length,pid,start_time)" in read_pidfile
assert '"/proc/%ld/stat"' in read_stat
assert "xupnpd_parse_proc_stat_start_time(contents,used,pid,start_time)" in read_stat
assert "current_start_time == expected_start_time" in generation
assert "return 0;" in generation and "return 2;" in generation
assert "lua_core_read_proc_start_time(getpid(),&start_time)" in touchpid
assert "O_EXCL|O_NOFOLLOW|O_CLOEXEC" in touchpid
assert source.count("lua_core_readpidfile(") == 6
assert "contents_length = snprintf(contents,sizeof(contents),\"%ld %llu\\n\"" in touchpid
assert "if(saved_error)" in touchpid and "unlink(s);" in touchpid
assert "pidfile_start_time == expected_start_time" in policy
assert "generation_state != 0" in policy
assert "getpid()" in restart and "getppid()" in restart
assert "xupnpd_restart_caller_matches_pidfile(" in restart
assert "caller_parent_pid,file_pid" in restart
assert "file_start_time == main_start_time" in restart
assert "lua_core_read_proc_start_time(file_pid,&main_start_time)" in restart
assert "main_pid = file_pid;" in restart
assert "_exit(0);" in restart
assert "exit(0);" not in restart.replace("_exit(0);", "")
assert "lua_core_restart_signal_generation(" in restart
assert "SIGTERM" in restart and "SIGKILL" in restart
assert "kill(main_pid,SIGTERM)" not in restart
assert "xupnpd_restart_signal_allowed(" in restart_generation
assert "lua_core_readpidfile(" in restart_generation
assert "lua_core_pid_generation_state(" in restart_generation
assert "errno == ESRCH" in signal_generation
assert "kill(expected_pid,signal_number)" in signal_generation
assert "lua_core_restart_generation_state(" in signal_generation
assert "sleep(1)" in wait_generation
assert "lua_core_restart_generation_state(" in wait_generation
term_signal = restart.index("lua_core_restart_signal_generation(")
term_wait = restart.index("lua_core_wait_for_generation_exit(")
kill_signal = restart.index("SIGKILL)")
kill_wait = restart.rindex("lua_core_wait_for_generation_exit(")
assert term_signal < term_wait < kill_signal < kill_wait
assert "(void)system(cmd)" not in restart

assert "xupnpd_stale_restart_decide(" in stale
assert stale.count("lua_core_pid_generation_state(expected_pid,expected_start_time)") >= 3
assert stale.count("lua_core_readpidfile(") >= 3
assert "current_start_time != expected_start_time" in stale
assert "unlink(pidfile)" in stale and "system(cmd)" in stale
assert stale.index("lua_core_pid_generation_state(expected_pid,expected_start_time)") < stale.index("unlink(pidfile)")
assert stale.index("current_start_time != expected_start_time") < stale.index("unlink(pidfile)")
assert "test_pidfile_identity_parser" in tests
assert "test_proc_stat_start_time_parser" in tests
assert "test_stale_restart_decision_requires_exact_generation" in tests
assert "test_restart_caller_matches_pidfile" in tests
assert "test_restart_signal_requires_same_generation" in tests
assert "direct child forked by process_http()" in tests
assert "expected_start_time + 1ULL" in tests
assert "XUPNPD_STALE_RESTART_WITH_MISSING_PIDFILE" in tests

# wait3() releases the old PID before the Lua exit callback executes. Remove
# the old childs[pid] registration first, otherwise a callback that starts a
# new child can have its reused PID registration deleted by the old reap path.
reap = body(source, "void process_signals(lua_State* L)")
assert "int childs_table=lua_gettop(L);" in reap
event_read = reap.index('const char* event=lua_tostring(L,-1);')
registry_retire = reap.index("lua_rawset(L,childs_table);")
event_dispatch = reap.index("process_event(L,event,status);")
assert event_read < registry_retire < event_dispatch
assert "lua_pushnil(L);" in reap[registry_retire - 100:registry_retire]
assert "lua_pop(L,1);" in reap[event_dispatch:]
assert "int del=0;" not in reap
assert "if(del)" not in reap
print("xupnpd PID-file PID/start-time binding and stale cleanup policy: PASS")
print("xupnpd reaped-child registry is retired before callback dispatch: PASS")
