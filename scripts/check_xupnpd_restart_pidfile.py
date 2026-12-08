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
assert "lua_core_restart_if_stale(pidfile,main_pid,cmd)" in restart
assert "unlink(pidfile)" in stale and "system(cmd)" in stale
assert "test_pidfile_parser" in tests and "test_proc_stat_start_time_parser" in tests
print("xupnpd restart binds PID-file target to the requesting process generation: PASS")
