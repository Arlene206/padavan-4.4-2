#!/usr/bin/env python3
from pathlib import Path


def extract_function_body(source, signature):
    """Return one C function body, ignoring braces in comments and literals."""
    start = source.find(signature)
    if start < 0:
        raise AssertionError("function declaration not found: " + signature)

    opening = source.find("{", start + len(signature))
    if opening < 0:
        raise AssertionError("function body not found: " + signature)

    depth = 0
    state = "code"
    quote = None
    index = opening

    while index < len(source):
        char = source[index]
        following = source[index:index + 2]

        if state == "code":
            if following == "/*":
                state = "block_comment"
                index += 2
                continue
            if following == "//":
                state = "line_comment"
                index += 2
                continue
            if char in ("'", '"'):
                quote = char
                state = "quoted"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:index]
        elif state == "block_comment":
            if following == "*/":
                state = "code"
                index += 2
                continue
        elif state == "line_comment":
            if char == "\n":
                state = "code"
        elif state == "quoted":
            if char == "\\":
                index += 2
                continue
            if char == quote:
                state = "code"
                quote = None

        index += 1

    raise AssertionError("unterminated function body: " + signature)


# Keep the delimiter scanner honest about nested blocks, comments and literals.
_probe = '''static void probe(void) {
    if (ready) { call("}"); }
    /* A closing brace in a comment must be ignored: } */
}
'''
assert extract_function_body(_probe, "static void probe(void)") == (
    '\n    if (ready) { call("}"); }\n'
    '    /* A closing brace in a comment must be ignored: } */\n'
)


ROOT = Path(__file__).resolve().parents[1]
BUSYBOX = ROOT / "trunk/user/busybox/busybox-1.24.x"
SOURCE = (BUSYBOX / "networking/inetd.c").read_text()
HEADER = (BUSYBOX / "networking/inetd_sigchld_policy.h").read_text()
TEST = (BUSYBOX / "networking/tests/inetd_sigchld_policy.c").read_text()
KBUILD = (BUSYBOX / "networking/Kbuild.src").read_text()

handler = extract_function_body(
    SOURCE, "static void reap_child(int sig UNUSED_PARAM)"
)
event_loop = SOURCE.split("for (;;) {\n\t\tint ready_fd_cnt;", 1)[1]

assert '#include "inetd_sigchld_policy.h"' in SOURCE
assert "inetd_sigchld_flag got_sigchld;" in SOURCE
assert "inetd_sigchld_record(&G.got_sigchld);" in handler
assert "waitpid" not in handler
assert "bb_error_msg" not in handler
assert "inetd_sigchld_take(&G.got_sigchld)" in event_loop
assert "reap_children();" in event_loop
assert "select_timeout.tv_sec = INETD_SIGCHLD_SELECT_TIMEOUT_SECONDS;" in event_loop
assert "select_timeout.tv_usec = 0;" in event_loop
assert "select(maxsock + 1, &readable, NULL, NULL, &select_timeout)" in event_loop
assert "inetd_reap_children(waitpid, reap_child_status, NULL)" in SOURCE
assert "inetd_sigchld_record(&G.got_sigchld);" in extract_function_body(
    SOURCE, "static void reap_children(void)"
)
assert "typedef volatile sig_atomic_t inetd_sigchld_flag;" in HEADER
assert "#define INETD_MAX_WAITPID_EINTR_RETRIES 8" in HEADER
assert "if (interruptions >= INETD_MAX_WAITPID_EINTR_RETRIES)" in HEADER
assert "if (child == 0 || (child < 0 && errno == ECHILD))" in HEADER
assert "lib-$(CONFIG_INETD)" in KBUILD
for marker in (
    "test_sigchld_flag_coalesces_and_clears",
    "test_select_timeout_bounds_deferred_signal_wakeup",
    "test_child_reaper_retries_eintr_and_drains_children",
    "test_no_ready_child_does_not_dispatch_stale_status",
    "test_echild_means_reap_queue_is_empty",
    "test_unexpected_wait_error_is_propagated",
    "test_child_reaper_bounds_repeated_eintr",
    "test_invalid_callbacks_are_rejected",
):
    assert marker in TEST

print("BusyBox inetd SIGCHLD deferral and child reaping integration: PASS")
