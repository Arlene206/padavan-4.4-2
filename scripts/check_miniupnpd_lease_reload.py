#!/usr/bin/env python3
"""Ensure failed lease replay never discards the last complete lease snapshot."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/upnpredirect.c").read_text()
POLICY = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_lease_file_policy.h").read_text()
TEST = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/tests/miniupnpd_lease_file_policy_test.c").read_text()


def function_body(source, signature):
    position = source.index(signature)
    brace = source.index("{", position)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[position:index + 1]
    raise AssertionError("unterminated function: " + signature)


assert "/* int\nreload_from_lease_file()" not in SOURCE
assert "\nint\nreload_from_lease_file()" in SOURCE
replay = function_body(SOURCE, "reload_from_lease_file()")
add = function_body(SOURCE, "lease_file_add(unsigned short eport,")
read_at = replay.index("miniupnpd_text_read_bounded_line(")
error_branch = replay.split(
    "if (line_status == MINIUPNPD_TEXT_LINE_ERROR)", 1
)[1].split("\n\t\t}", 1)[0]
append_at = replay.index("lease_file_add(eport, iaddr, iport, proto_atoi(proto)")

backend_failure_at = replay.index(
    "if (miniupnpd_lease_replay_should_abort(r))"
)
backend_failure = replay[backend_failure_at:replay.index("} else if(r == -2)", backend_failure_at)]
assert "saved_errno = errno ? errno : EIO;" in backend_failure
assert "goto replay_failed;" in backend_failure
assert backend_failure_at < replay.index("miniupnpd_lease_replay_stage_publish(")
assert "return redirect_result == -1;" in " ".join(POLICY.split())

append_error = replay[append_at:replay.index("\n\t\t}", append_at)]
publish_at = replay.index("miniupnpd_lease_replay_stage_publish(")
return_at = replay.index("return 0;", publish_at)
failure_at = replay.index("replay_failed:")

assert "unlink(lease_file)" not in replay
assert "miniupnpd_lease_replay_stage_create(\n\t\tlease_file" in replay
assert "lease_file_append_target = staging_path;" in replay
assert "lease_file_append_target = previous_append_target;" in replay
assert "miniupnpd_lease_replay_stage_discard(staging_path, staged_fd)" in replay
assert "goto replay_failed;" in error_branch
assert "goto replay_failed;" in append_error
assert "miniupnpd_lease_active_path(lease_file, lease_file_append_target)" in add
assert "open(append_path, O_WRONLY | O_APPEND | O_CREAT" in add
assert read_at < append_at < publish_at < return_at < failure_at
for marker in (
    "miniupnpd_lease_replay_stage_create",
    "miniupnpd_lease_replay_stage_publish",
    "miniupnpd_lease_replay_stage_discard",
    "open(staging_path, O_WRONLY)",
    "fsync(publish_fd)",
    "rename(staging_path, lease_path)",
):
    assert marker in POLICY, marker
for marker in (
    "test_lease_replay_stage_abort_preserves_original",
    "test_lease_replay_publish_syncs_rewritten_stage_path",
    "test_lease_replay_stage_rejects_invalid_paths",
):
    assert marker in TEST, marker

print("MiniUPnP lease replay staged publication and failure preservation: PASS")
