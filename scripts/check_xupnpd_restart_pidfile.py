#!/usr/bin/env python3
from pathlib import Path


def body(source: str, signature: str) -> str:
    start = source.index(signature)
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

pid_parser = body(policy, "xupnpd_parse_pidfile(")
stat_parser = body(policy, "xupnpd_parse_proc_stat_start_time(")
read_pidfile = body(source, "static pid_t lua_core_readpidfile(")
read_stat = body(source, "static int lua_core_read_proc_start_time(")
generation = body(source, "static int lua_core_pid_generation_state(")
stale = body(source, "static void lua_core_restart_if_stale(")
restart = body(source, "static int lua_core_restart(")

assert "INT_MAX" in pid_parser and "contents[position] >= '0'" in pid_parser
assert "contents[position] == '\\n'" in pid_parser
assert "position != length" in pid_parser and "value == 0" in pid_parser
assert "contents[position] == ')'" in stat_parser
assert "field <= 22" in stat_parser and "field == 22" in stat_parser
assert "start_time == 0ULL" in stat_parser
assert "zero_start_time" in tests and "assert(errno == EINVAL);" in tests
assert "pid_value != (unsigned long)expected_pid" in stat_parser
assert "fread(contents,1,sizeof(contents),fp)" in read_pidfile
assert "fgetc(fp)" in read_pidfile and "ferror(fp)" in read_pidfile
assert "xupnpd_parse_pidfile(contents,length,&pid)" in read_pidfile
assert '"/proc/%ld/stat"' in read_stat
assert "xupnpd_parse_proc_stat_start_time(contents,used,pid,start_time)" in read_stat
assert "current_start_time == expected_start_time" in generation
assert "return 0;" in generation and "return 2;" in generation
assert "getpid()" in restart and "lua_core_readpidfile(pidfile) == main_pid" in restart
assert "lua_core_read_proc_start_time(main_pid,&main_start_time)" in restart
assert "lua_core_pid_generation_state(" in restart
assert "if(identity_status != 1)" in restart
assert "kill(main_pid,SIGTERM)" in restart
assert "lua_core_restart_if_stale(" in restart
assert restart.count("lua_core_restart_if_stale(pidfile,main_pid,main_start_time,cmd)") == 2
assert "lua_core_restart_if_stale(\n                        pidfile,main_pid,main_start_time,cmd)" in restart
assert "(void)system(cmd)" not in restart
assert "xupnpd_stale_restart_decide(" in policy
assert "generation_state != 0" in policy
assert "pidfile_missing && pidfile_pid < 0" in policy
assert "xupnpd_stale_restart_decide(" in stale
assert stale.count("lua_core_pid_generation_state(expected_pid,expected_start_time)") >= 3
assert stale.count("lua_core_readpidfile(pidfile)") >= 3
assert "current_pid != expected_pid" in stale
assert "unlink(pidfile)" in stale and "system(cmd)" in stale
assert stale.index("lua_core_pid_generation_state(expected_pid,expected_start_time)") < stale.index("unlink(pidfile)")
assert stale.index("current_pid = lua_core_readpidfile(pidfile);", stale.index("unlink(pidfile)")) < stale.rindex("system(cmd)")
assert stale.rindex("lua_core_pid_generation_state(expected_pid,expected_start_time)") < stale.rindex("system(cmd)")
assert "test_pidfile_parser" in tests
assert "test_proc_stat_start_time_parser" in tests
assert "test_stale_restart_decision" in tests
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
print("xupnpd reaped-child registry is retired before callback dispatch: PASS")
print("xupnpd stale restart revalidates PID generation before cleanup and launch: PASS")
