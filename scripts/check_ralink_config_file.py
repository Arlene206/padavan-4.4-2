#!/usr/bin/env python3
"""Source-contract checks for atomic Ralink wireless configuration publication."""
from fnmatch import fnmatchcase
from pathlib import Path


def c_function(text, signature):
    start = text.index(signature)
    brace = text.index("{", start)
    depth = 0
    quote = None
    escaped = False
    line_comment = False
    block_comment = False
    pos = brace
    while pos < len(text):
        char = text[pos]
        nxt = text[pos + 1] if pos + 1 < len(text) else ""
        if line_comment:
            if char == "\n":
                line_comment = False
        elif block_comment:
            if char == "*" and nxt == "/":
                block_comment = False
                pos += 1
        elif quote:
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == quote:
                quote = None
        elif char == "/" and nxt == "/":
            line_comment = True
            pos += 1
        elif char == "/" and nxt == "*":
            block_comment = True
            pos += 1
        elif char in ('"', "'"):
            quote = char
        elif char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:pos]
        pos += 1
    raise AssertionError("unterminated C function: " + signature)


def path_filter_covers(filters, path):
    for line in filters.splitlines():
        entry = line.strip()
        if entry.startswith("- "):
            pattern = entry[2:].strip().strip('"').strip("'")
            if fnmatchcase(path, pattern):
                return True
    return False


root = Path("trunk/user/rc/src")
helper = (root / "ralink_config_file.h").read_text()
regression = (root / "tests/ralink_config_file.c").read_text()
ralink = (root / "ralink.c").read_text()
wifi = (root / "net_wifi.c").read_text()
rc = (root / "rc.c").read_text()
rc_header = (root / "rc.h").read_text()
workflow = Path(".github/workflows/httpd-security.yml").read_text()

assert '#include "ralink_config_file.h"' in ralink
assert "ralink_config_open_atomic(dat_file, temp_path" in ralink
assert "ralink_config_publish_atomic(&fp, temp_path, dat_file)" in ralink
assert 'fopen(dat_file, "w+")' not in ralink
assert "fflush(stream)" in helper and "ferror(stream)" in helper
sync_helper = (root / "config_file_sync.h").read_text()
assert "config_file_sync_fd(fd)" in helper and "fclose(stream)" in helper
assert "fsync(fd)" not in helper
assert "CONFIG_FILE_SYNC_MAX_EINTR_RETRIES 8U" in sync_helper
assert "test_fsync_persistent_eintr_is_bounded" in regression
assert "CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1" in regression
assert "mkstemp(temp_path)" in helper and "rename(temp_path, path)" in helper
assert "unlink(temp_path)" in helper
assert "mode_t mode = 0600" in helper
for case in (
    "test_atomic_replace_and_mode",
    "test_new_file_is_owner_only",
    "test_discard_preserves_old_file",
    "test_rename_failure_cleans_temp",
    "test_delayed_write_error",
    'fopen("/dev/full", "w")',
):
    assert case in regression

startup = c_function(rc, "init_router(void)")
for generator, band in (
    ("gen_ralink_config_2g", "2.4GHz"),
    ("gen_ralink_config_5g", "5GHz"),
):
    call = "wireless_config_status = " + generator + "(0);"
    call_pos = startup.index(call)
    block_start = startup.rfind("{", 0, call_pos)
    assert block_start >= 0
    assert startup.rfind("int wireless_config_status;", block_start, call_pos) >= block_start
    assert startup.rfind("errno = 0;", block_start, call_pos) >= block_start
    failure_pos = startup.index("if (wireless_config_status < 0) {", call_pos)
    errno_pos = startup.index(
        "int wireless_config_errno = rc_service_start_status_errno(",
        failure_pos,
    )
    errno_end = startup.index("wireless_config_status, errno);", errno_pos)
    message = "Router initialization stopped: failed to generate " + band + " wireless configuration"
    message_pos = startup.index(message, errno_pos)
    assert errno_pos < errno_end < message_pos
    restore_pos = startup.index(
        "rc_service_lifecycle_restore_errno(wireless_config_errno);", message_pos
    )
    fatal_pos = startup.index("return INIT_ROUTER_RESULT_FATAL;", restore_pos)
    module_pos = startup.index("load_wireless_modules();", fatal_pos)
    assert call_pos < failure_pos < errno_pos < message_pos < restore_pos < fatal_pos < module_pos

assert "int restart_wifi_wl(int radio_on, int need_reload_conf);" in rc_header
assert "int restart_wifi_rt(int radio_on, int need_reload_conf);" in rc_header
wl_restart = c_function(wifi, "restart_wifi_wl(int radio_on, int need_reload_conf)")
rt_restart = c_function(wifi, "restart_wifi_rt(int radio_on, int need_reload_conf)")
for restart, generator, authenticator_stop in (
    (wl_restart, "gen_ralink_config_5g", "stop_8021x_wl"),
    (rt_restart, "gen_ralink_config_2g", "stop_8021x_rt"),
):
    compact = "".join(restart.split())
    preflight = "preflight_status=wireless_restart_preflight(need_reload_conf," + generator + ");"
    failure_gate = "if(preflight_status<0){"
    assert preflight in compact
    assert failure_gate in compact
    preflight_pos = compact.index(preflight)
    failure_pos = compact.index(failure_gate, preflight_pos)
    return_pos = compact.index("returnpreflight_status;", failure_pos)
    stop_pos = compact.index(authenticator_stop + "();", return_pos)
    assert preflight_pos < failure_pos < return_pos < stop_pos
    assert "return-1;" not in compact[failure_pos:stop_pos]
assert all("returnresult_status;" in "".join(restart.split()) for restart in (wl_restart, rt_restart))

handler = c_function(rc, "handle_notifications(void)")
assert "int action_result = 0;" in handler
for event_name, restart_call in (
    ("RCN_RESTART_WIFI5", "restart_wifi_wl(0, 1)"),
    ("RCN_RESTART_WIFI2", "restart_wifi_rt(0, 1)"),
):
    branch_start = handler.index(
        "else if (!strcmp(entry->d_name, " + event_name + "))"
    )
    branch_end = handler.index("\n\t\telse if", branch_start + 1)
    branch_compact = "".join(handler[branch_start:branch_end].split())
    expected_dispatch = (
        "action_result=rc_notify_merge_action_result(action_result," +
        restart_call.replace(" ", "") + ");"
    )
    assert expected_dispatch in branch_compact
    assert "<0" not in branch_compact
assert "if (gen_ralink_config_2g(0) < 0)" in handler
assert "if (gen_ralink_config_5g(0) < 0)" in handler
assert "if (action_result < 0)" in handler
failure_start = handler.index("if (action_result < 0)")
failure_end = handler.index("} else {", failure_start)
failure_branch = handler[failure_start:failure_end]
assert "completion marker retained" in failure_branch
assert "unlinkat(incomplete_dir_fd" not in failure_branch
assert "ret = restart_wifi_rt(radio_on, 1);" not in rc
assert "ret = restart_wifi_wl(radio_on, 1);" not in rc
assert "ret = notify_rc_status(RCN_RESTART_WIFI2);" in rc
assert "ret = notify_rc_status(RCN_RESTART_WIFI5);" in rc

push = workflow.split("  push:", 1)[1].split("  pull_request:", 1)[0]
pull = workflow.split("  pull_request:", 1)[1].split("  workflow_dispatch:", 1)[0]
for path in (
    "trunk/user/rc/src/ralink_config_file.h",
    "trunk/user/rc/src/tests/ralink_config_file.c",
    "trunk/user/rc/src/ralink.c",
    "trunk/user/rc/src/net_wifi.c",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/src/rc.h",
    "scripts/check_ralink_config_file.py",
):
    assert path_filter_covers(push, path), "push filter missing " + path
    assert path_filter_covers(pull, path), "PR filter missing " + path

print("Ralink atomic wireless config, startup/restart failure gates and notification completion contracts: OK")
