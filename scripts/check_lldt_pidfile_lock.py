#!/usr/bin/env python3
"""Verify LLDT pidfile locking spans the entire existing check-and-publish path."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "trunk/user/lldt/src/osl-linux.c").read_text(encoding="utf-8")
policy = (ROOT / "trunk/user/lldt/src/lldt_pidfile_policy.h").read_text(encoding="utf-8")
test = (ROOT / "trunk/user/lldt/src/tests/lldt_pidfile_policy.c").read_text(encoding="utf-8")
init_script = (ROOT / "trunk/user/lldt/src/S75lld2").read_text(encoding="utf-8")
main_source = (ROOT / "trunk/user/lldt/src/main.c").read_text(encoding="utf-8")
workflow = (ROOT / ".github/workflows/lldt-pidfile-lock.yml").read_text(encoding="utf-8")

signature = "osl_write_pidfile(osl_t *osl)"
start = source.index(signature)
opening = source.index("{", start + len(signature))
depth = 0
state = "code"
end = None
pos = opening
while pos < len(source):
    char = source[pos]
    nxt = source[pos + 1] if pos + 1 < len(source) else ""
    if state == "code":
        if char == '"':
            state = "string"
        elif char == "'":
            state = "char"
        elif char == "/" and nxt == "*":
            state = "block"
            pos += 1
        elif char == "/" and nxt == "/":
            state = "line"
            pos += 1
        elif char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                end = pos
                break
    elif state in ("string", "char"):
        if char == "\\\\":
            pos += 1
        elif state == "string" and char == '"':
            state = "code"
        elif state == "char" and char == "'":
            state = "code"
    elif state == "block" and char == "*" and nxt == "/":
        state = "code"
        pos += 1
    elif state == "line" and char == "\\n":
        state = "code"
    pos += 1
assert end is not None, "unterminated osl_write_pidfile()"
writer = source[opening + 1:end]
lock_open = writer.index("osl_open_pidfile_lock(pidfile)")
pid_open = writer.index("open(pidfile")
pid_read = writer.index("read(fd, pidbuf + pidbuf_length")
identity_read = writer.index('process_pidfile_read_identity(\n                pidfile, "lld2d", &identity)')
publish = writer.index('process_pidfile_write(pidfile, "lld2d")')
lock_close = writer.index("close(pidfile_lock_fd)")
assert lock_open < pid_open < pid_read < identity_read < publish < lock_close
assert writer.count("open(pidfile") == 1
assert "process_inventory_scan(\"lld2d\", &snapshot)" in writer
assert "ftruncate(fd, 0)" not in writer
assert "O_NOFOLLOW" in source and "O_NONBLOCK" in source
assert "st_uid != expected_uid" in policy
assert "st_nlink != 1" in policy
assert "lldt_pidfile_validate_regular_file(&lock_stat, geteuid())" in source
assert "lldt_pidfile_validate_regular_file(&st, geteuid())" in writer
assert "S_ISREG(st->st_mode)" in policy

shared_pidfile = (ROOT / "trunk/user/shared/src/process_pidfile.c").read_text(encoding="utf-8")
shared_start = shared_pidfile.index("\nprocess_pidfile_write(")
shared_end = shared_pidfile.index("\nint\nprocess_pidfile_signal", shared_start)
shared_writer = shared_pidfile[shared_start:shared_end]
temp_create = shared_writer.index("mkstemp(temp_path)")
temp_mode = shared_writer.index("fchmod(fd, 0644)", temp_create)
temp_write = shared_writer.index("process_pidfile_write_all(fd, record, (size_t)length)", temp_mode)
temp_close = shared_writer.index("if (close(fd) < 0)", temp_write)
temp_publish = shared_writer.index("rename(temp_path, path)", temp_close)
assert temp_create < temp_mode < temp_write < temp_close < temp_publish
assert "unlink(temp_path)" in shared_writer
assert "lldt_pidfile_validate_regular_file" in policy
assert "st_uid != expected_uid" in policy
assert "st_nlink != 1" in policy
assert "(st->st_mode & (S_IWGRP | S_IWOTH))" in policy
assert "test_pidfile_descriptor_validation" in test
assert "LLDT_INTERFACE_NAME_MAX 15U" in policy
assert "lldt_validate_interface_name" in policy
assert "lldt_pidfile_format_path" in policy
assert '"/tmp/%s-%s.pid"' in policy
assert '"/var/run/%s-%s.pid"' not in policy
assert '"/var/run/%s-%.10s.pid"' not in source
assert "lldt_validate_interface_name(interface)" in source
assert "test_interface_name_and_pidfile_path_identity" in test
assert "same_prefix_a" in test and "same_prefix_b" in test
assert "LLTD full interface-name/PID-path identity regression: PASS" in test
assert "LLTD PID-file descriptor ownership/mode/hard-link regression: PASS" in test
assert "S_ISREG(st->st_mode)" in policy
assert "flock(fd, LOCK_EX | LOCK_NB)" in policy
assert "test_pidfile_lock_serializes_competing_open" in test

# Startup must preserve the PID file so a repeated invocation cannot bypass
# the live-process check performed while the sidecar lock is held.
assert "/sbin/lld2d br0 eth1" in init_script.splitlines()
assert not any(
    line.lstrip().startswith(("rm ", "/bin/rm ")) and ".pid" in line
    for line in init_script.splitlines()
), "LLDT startup wrapper must not remove an existing PID record"
# The daemon must not publish its identity while its last fallible
# capability setup is still pending. RC treats the PID identity as ready.
main_call_order = [
    main_source.index("osl_interface_open(g_osl, g_interface, NULL);"),
    main_source.index("osl_get_hwaddr(g_osl, &g_hwaddr);"),
    main_source.index("osl_drop_privs(g_osl);"),
    main_source.index("osl_write_pidfile(g_osl);"),
    main_source.index("event_mainloop();"),
]
assert main_call_order == sorted(main_call_order)
assert main_source.index("osl_drop_privs(g_osl);") < main_source.index("osl_write_pidfile(g_osl);")

assert workflow.count('      - "trunk/user/lldt/src/S75lld2"') == 2
assert workflow.count('      - "trunk/user/lldt/src/main.c"') == 2
print("LLDT pidfile concurrency and startup-wrapper contract: PASS")
