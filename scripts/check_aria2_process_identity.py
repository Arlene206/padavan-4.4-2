#!/usr/bin/env python3
"""Source-contract checks for the Aria2 process identity race regression."""

from pathlib import Path

root = Path(__file__).resolve().parents[1]
source = (root / "trunk/user/aria2/aria.sh").read_text(encoding="utf-8")
test = (root / "trunk/user/aria2/tests/aria2_process_identity.sh").read_text(
    encoding="utf-8"
)
workflow = (root / ".github/workflows/aria2-process-identity.yml").read_text(
    encoding="utf-8"
)

start = source.index("aria_process_identity_matches()")
end = source.index("\n}\n\naria_process_state_once", start)
identity = source[start:end]
first_stat = identity.index('aria_proc_stat "$aria_identity_pid"')
exe_stat = identity.index(
    'aria_actual_exe=$(stat -L -c \'%d:%i\' "$aria_identity_dir/exe"'
)
second_stat = identity.index('aria_proc_stat "$aria_identity_pid"', first_stat + 1)
start_match = identity.index(
    '[ "$aria_stat_start_time" = "$aria_identity_initial_start_time" ]'
)
required_match = identity.index(
    '[ "$aria_stat_start_time" != "$aria_identity_required_start" ]'
)
assert first_stat < exe_stat < second_stat < start_match < required_match
assert 'case "$aria_stat_comm" in' in identity
assert '[ "$aria_stat_comm" = "aria2c" ]' in identity
assert "command -v stat" not in source
assert "command() { return 127; }" in test
assert "process inventory required optional command builtin" in test
assert "TEST_EXE_REUSE_ON_STAT=1" in test
assert "aria_signal_identity HUP 123 9101" in test
assert "[ ! -s \"$EVENTS\" ]" in test
assert "revalidates start_time after executable lookup" in test

required_paths = (
    ".github/workflows/aria2-process-identity.yml",
    "scripts/check_aria2_process_identity.py",
    "trunk/user/aria2/aria.sh",
    "trunk/user/aria2/tests/aria2_process_identity.sh",
)
for path in required_paths:
    assert workflow.count(f'"{path}"') == 2, f"missing push/PR path filter: {path}"

print("Aria2 executable/PID-reuse source contract: PASS")
