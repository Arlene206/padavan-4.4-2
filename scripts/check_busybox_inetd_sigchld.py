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
    SOURCE, "static void record_managed_signal(int sig)"
)
event_loop = SOURCE.split("for (;;) {\n\t\tint ready_fd_cnt;", 1)[1]
mask_helper = extract_function_body(SOURCE, "static void block_managed_signals(")
restore_helper = extract_function_body(SOURCE, "static void restore_sigmask(")
block_policy = extract_function_body(HEADER, "inetd_signal_mask_block_with(")

assert '#include "inetd_sigchld_policy.h"' in SOURCE
assert "inetd_pending_signals pending_signals;" in SOURCE
assert "inetd_signal_record(&G.pending_signals, sig);" in handler
for forbidden in (
    "waitpid", "reap_children(", "reread_config_file(",
    "retry_network_setup(", "clean_up_and_exit(", "bb_error_msg",
    "close(", "unlink(",
):
    assert forbidden not in handler
assert "inetd_signal_take(&G.pending_signals)" in event_loop
assert "block_managed_signals(&omask);" in event_loop
for event in ("TERMINATE", "RELOAD", "RETRY", "CHILD"):
    assert f"pending_events & INETD_SIGNAL_{event}" in event_loop
assert "clean_up_and_exit(0);" in event_loop
assert "reread_config_file(SIGHUP);" in event_loop
assert "retry_network_setup(SIGALRM);" in event_loop
assert "reap_children();" in event_loop
assert "select_timeout.tv_sec = INETD_SIGNAL_SELECT_TIMEOUT_SECONDS;" in event_loop
assert "select_timeout.tv_usec = 0;" in event_loop
assert "select(maxsock + 1, &readable, NULL, NULL, &select_timeout)" in event_loop
assert "inetd_reap_children(waitpid, reap_child_status, NULL)" in SOURCE
assert "inetd_signal_record(&G.pending_signals, SIGCHLD);" in extract_function_body(
    SOURCE, "static void reap_children(void)"
)
assert "inetd_signal_mask_block(oldmask)" in mask_helper
assert "bb_perror_msg_and_die" in mask_helper
assert "inetd_signal_mask_restore(m)" in restore_helper
assert "bb_perror_msg_and_die" in restore_helper
for signo in ("SIGCHLD", "SIGHUP", "SIGALRM", "SIGTERM", "SIGINT"):
    assert f"sigaddset(&managed, {signo})" in block_policy
    assert f"sigaddset(&sa.sa_mask, {signo});" in SOURCE
    assert f"sigaction_set({signo}, &sa);" in SOURCE
assert SOURCE.count("sa.sa_handler = record_managed_signal;") == 1
for unsafe_handler in ("sa.sa_handler = reread_config_file",
                       "sa.sa_handler = retry_network_setup",
                       "sa.sa_handler = reap_child",
                       "sa.sa_handler = clean_up_and_exit"):
    assert unsafe_handler not in SOURCE
assert "INETD_SIGNAL_TERMINATE" in HEADER
assert "pending->terminate = 1;" in HEADER
assert "#define INETD_MAX_WAITPID_EINTR_RETRIES 8" in HEADER
assert "if (interruptions >= INETD_MAX_WAITPID_EINTR_RETRIES)" in HEADER
assert "if (child == 0 || (child < 0 && errno == ECHILD))" in HEADER
assert "lib-$(CONFIG_INETD)" in KBUILD
for marker in (
    "test_managed_mask_blocks_all_signal_handlers_and_restores_old_mask",
    "test_managed_mask_block_failure_is_propagated",
    "test_managed_mask_restore_failure_is_propagated",
    "test_mask_syscall_failure_without_errno_uses_eio",
    "test_signal_mask_helpers_reject_invalid_arguments",
    "test_managed_signal_events_coalesce_and_clear",
    "test_unknown_and_null_managed_signal_inputs_are_ignored",
    "test_select_timeout_bounds_deferred_signal_wakeup",
    "test_child_reaper_retries_eintr_and_drains_children",
    "test_no_ready_child_does_not_dispatch_stale_status",
    "test_echild_means_reap_queue_is_empty",
    "test_unexpected_wait_error_is_propagated",
    "test_child_reaper_bounds_repeated_eintr",
    "test_invalid_callbacks_are_rejected",
):
    assert marker in TEST

print("BusyBox inetd deferred managed signals and child reaping integration: PASS")
