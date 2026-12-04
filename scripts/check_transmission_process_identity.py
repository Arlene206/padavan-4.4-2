#!/usr/bin/env python3
"""Source-contract checks for Transmission's PID reuse race guard."""

from pathlib import Path

root = Path(__file__).resolve().parents[1]
source = (root / "trunk/user/transmission/transmission.sh").read_text(encoding="utf-8")
test = (root / "trunk/user/transmission/tests/stop_pid_snapshot.sh").read_text(
    encoding="utf-8"
)
workflow = (root / ".github/workflows/transmission-process-identity.yml").read_text(
    encoding="utf-8"
)

start = source.index("transmission_process_identity_matches()")
end = source.index("\n}\n\ntransmission_process_state_once", start)
identity = source[start:end]
first_stat = identity.index('transmission_proc_stat "$transmission_identity_pid"')
exe_stat = identity.index(
    'transmission_actual_exe=$(stat -L -c \'%d:%i\' "$transmission_identity_dir/exe"'
)
second_stat = identity.index(
    'transmission_proc_stat "$transmission_identity_pid"', first_stat + 1
)
start_match = identity.index(
    '[ "$transmission_stat_start_time" = "$transmission_identity_initial_start_time" ]'
)
required_match = identity.index(
    '[ "$transmission_stat_start_time" != "$transmission_identity_required_start" ]'
)
assert first_stat < exe_stat < second_stat < start_match < required_match
assert 'case "$transmission_stat_comm" in' in identity
assert "transmission-da|transmission-daemon" in identity
assert "command -v stat" not in source
assert "command() { return 127; }" in test
assert "process inventory required optional command builtin" in test
assert "TEST_EXE_REUSE_ON_STAT=1" in test
assert "transmission_signal_identity HUP 123 7101" in test
assert "replacement Transmission process received a signal" in test

for path in (
    ".github/workflows/transmission-process-identity.yml",
    "scripts/check_transmission_process_identity.py",
    "trunk/user/transmission/transmission.sh",
    "trunk/user/transmission/tests/stop_pid_snapshot.sh",
):
    assert workflow.count(f'"{path}"') == 2, f"missing push/PR path filter: {path}"

print("Transmission executable/PID-reuse source contract: PASS")
