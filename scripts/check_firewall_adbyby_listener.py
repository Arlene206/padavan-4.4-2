#!/usr/bin/env python3
"""Source contract for Adbyby's protected transparent-proxy lifecycle."""

from pathlib import Path

root = Path("trunk/user/rc/src")
services = (root / "services.c").read_text()
router = (root / "rc.c").read_text()
header = (root / "rc.h").read_text()


def body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1 : pos]
    raise AssertionError("unterminated function: " + signature)


start = body(services, "start_adbyby(void)")
start_compact = "".join(start.split())
enable_check = start_compact.index(
    'service_enabled_mode_status("Adbyby","adbyby_enable",&adbyby_mode);'
)
disabled_return = start_compact.index("if(adbyby_mode!=1)return0;")
authorization = start_compact.index(
    'adbyby_start_authorization_status();'
)
launch = start_compact.index('adbyby_run_action("start");')
assert enable_check < disabled_return < authorization < launch
assert "int start_adbyby(void);" in header
assert "void start_adbyby(void);" not in header

authorize = body(services, "adbyby_start_authorization_status(void)")
authorize_compact = "".join(authorize.split())
gate = authorize_compact.index(
    'services_protected_listener_start_status("Adbyby");'
)
deny_cleanup = authorize_compact.index("stop_status=stop_adbyby();")
errno_restore = authorize_compact.index("errno=status_errno;")
assert gate < deny_cleanup < errno_restore

action_runner = body(services, "adbyby_run_action(const char *action)")
action_runner_compact = "".join(action_runner.split())
assert 'eval("/usr/bin/adbyby.sh",action)' in action_runner_compact
assert "rc_service_eval_failure_errno(" in action_runner_compact

for signature, action in (
    ("restart_adbyby(void)", "restart"),
    ("update_adb(void)", "updateadb"),
):
    operation = body(services, signature)
    compact = "".join(operation.split())
    dispatch = 'adbyby_run_action("' + action + '");'
    assert "adbyby_start_authorization_status();" in compact
    assert dispatch in compact
    assert compact.index("adbyby_start_authorization_status();") < compact.index(dispatch)

stop_array = services.split(
    "services_protected_listener_boot_stop_functions[]", 1
)[1].split("};", 1)[0]
adbyby_stop = stop_array.split("#if defined(APP_ADBYBY)", 1)[1].split(
    "#endif", 1
)[0]
assert "stop_adbyby" in adbyby_stop

restore = body(router, "firmware_update_start_adbyby(void)")
assert "#if defined(APP_ADBYBY)" in restore
assert "return start_adbyby();" in restore
assert "/usr/bin/adbyby.sh" not in restore

push = Path(".github/workflows/firewall-startup-stability.yml").read_text()
push_paths = push.split("  pull_request:", 1)[0]
pr_paths = push.split("  workflow_dispatch:", 1)[0].split(
    "  pull_request:", 1
)[1]
target = '"scripts/check_firewall_adbyby_listener.py"'
assert push_paths.count(target) == 1
assert pr_paths.count(target) == 1

print("Adbyby protected-listener startup and revocation contract: PASS")
