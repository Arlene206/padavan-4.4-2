#!/usr/bin/env python3
"""Verify optional daemon restart recovery requires a complete ABSENT inventory."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "trunk/user/rc/src"
services = (SRC / "services.c").read_text()
policy = (SRC / "optional_daemon_policy.h").read_text()
test = (SRC / "tests/optional_daemon_policy.c").read_text()
rstats_workflow = (ROOT / ".github/workflows/rstats-stability.yml").read_text()
lltd_workflow = (ROOT / ".github/workflows/lltd-lifecycle-stability.yml").read_text()


def body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


assert "optional_daemon_start_allowed(process_state)" in policy
assert "return optional_daemon_start_allowed(process_state);" in body(
    policy, "optional_daemon_restart_can_start("
)
for service, config, process, stop, start in (
    ("rstats", "rstats_enable", "rstats", "stop_rstats_unlocked()", "start_rstats_enabled_unlocked()"),
    ("lltd", "lltd_enable", "lld2d", "stop_lltd_unlocked()", "start_lltd_enabled_unlocked()"),
):
    restart = body(services, "restart_" + service + "_unlocked(void)")
    compact = "".join(restart.split())
    config_read = compact.index(
        f'service_nvram_match_status("{config}","1",0,&enabled)'
    )
    config_error = compact.index("if(config_status!=0)returnconfig_status;")
    stop_call = compact.index(f"stop_status={stop};")
    stop_errno = compact.index("stop_errno=errno;", stop_call)
    inventory = compact.index(
        f'process_state=process_inventory_scan("{process}",&snapshot);'
    )
    scan_error = compact.index("scan_error=snapshot.error;", inventory)
    gate = compact.index("optional_daemon_restart_can_start(stop_status,process_state)", scan_error)
    release = compact.index("process_snapshot_release(&snapshot);", gate)
    blocked_error = compact.index(
        "optional_daemon_stop_failure_errno(stop_status,stop_errno,process_state,scan_error)",
        gate,
    )
    launch = compact.index(f"return{start}();", blocked_error)
    assert config_read < config_error < stop_call < stop_errno < inventory < scan_error < gate < release < blocked_error < launch
    assert "process_inventory_presence_errno(" not in compact
    assert "completeprocessinventoryconfirmsabsence" in compact
    assert f"{process} stop command reported status=" in restart
    assert f"if(stop_status!=0)returnstop_status;" not in compact
    assert f"if(!enabled){{" in compact

for name, workflow in (("RStats", rstats_workflow), ("LLTD", lltd_workflow)):
    assert "python3 scripts/check_optional_daemon_restart_recovery.py" in workflow, name
    filters = workflow.split("jobs:", 1)[0]
    push, pull_request = filters.split("  pull_request:", 1)
    for path in (
        "trunk/user/rc/src/services.c",
        "trunk/user/rc/src/optional_daemon_policy.h",
        "trunk/user/rc/src/tests/optional_daemon_policy.c",
        "scripts/check_optional_daemon_restart_recovery.py",
    ):
        entry = f'"{path}"'
        assert push.count(entry) == 1, (name, "push", path)
        assert pull_request.count(entry) == 1, (name, "pull_request", path)

for marker in (
    "test_restart_after_stop_error_requires_confirmed_absence",
    "optional_daemon_restart_can_start(-1, PROCESS_PRESENCE_ABSENT)",
    "optional_daemon_restart_can_start(EPERM, PROCESS_PRESENCE_ABSENT)",
    "optional_daemon_restart_can_start(-1, PROCESS_PRESENCE_RUNNING)",
    "optional_daemon_restart_can_start(EPERM, PROCESS_PRESENCE_UNKNOWN)",
):
    assert marker in test, marker

print("optional daemon restart recovery after confirmed absence: PASS")
