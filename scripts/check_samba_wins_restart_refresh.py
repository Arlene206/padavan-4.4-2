#!/usr/bin/env python3
"""Pin WINS DHCP refresh to both sides of the Samba restart selector snapshot."""

from pathlib import Path


def body(source: str, marker: str) -> str:
    start = source.find(marker)
    if start < 0:
        raise AssertionError("missing function: " + marker)
    brace = source.find("{", start)
    if brace < 0:
        raise AssertionError("missing function body: " + marker)
    depth = 0
    for position in range(brace, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:position]
    raise AssertionError("unterminated function: " + marker)


source = Path("trunk/user/rc/src/services_stor.c").read_text()
policy = Path("trunk/user/rc/src/samba_process_policy.h").read_text()
test = Path("trunk/user/rc/src/tests/samba_process_policy.c").read_text()

restart = body(source, "int restart_smbd(void)")
compact = "".join(restart.split())
unlock = compact.index("file_unlock(storage_lock);")
after_read = compact.index(
    'samba_read_boolean_status("wins_enable",1,&wins_after_enabled)', unlock
)
decision = compact.index(
    "samba_wins_dhcp_refresh_required_for_restart("
    "wins_enabled,wins_state_known,wins_after_enabled,"
    "wins_after_state_known,restart_attempted)"
)
refresh = compact.index("refresh_status=restart_dhcpd();", decision)
assert compact.index(
    'samba_read_boolean_status("wins_enable",1,&wins_enabled)'
) < compact.index("restart_attempted=1;") < unlock
assert "if(restart_attempted)" in compact[unlock:after_read]
assert unlock < after_read < decision < refresh
assert "wins_after_state_known=1;" in compact[after_read:decision]
assert "wins_after_read_errno=errno>0?errno:EIO;" in compact[after_read:decision]
assert "wins_after_read_errno" in compact[after_read:decision]
assert "wins_enabled_before" in policy and "wins_enabled_after" in policy
assert "wins_before_known!=1||wins_after_known!=1" in "".join(policy.split())
assert "wins_enabled_before==1||wins_enabled_after==1" in "".join(policy.split())
for case in (
    "samba_wins_dhcp_refresh_required_for_restart(0,1,1,1,1)==1",
    "samba_wins_dhcp_refresh_required_for_restart(1,1,1,1,1)==1",
    "samba_wins_dhcp_refresh_required_for_restart(1,1,0,1,1)==1",
    "samba_wins_dhcp_refresh_required_for_restart(0,1,0,1,1)==0",
    "samba_wins_dhcp_refresh_required_for_restart(0,1,0,0,1)==1",
    "samba_wins_dhcp_refresh_required_for_restart(0,0,0,1,1)==1",
    "samba_wins_dhcp_refresh_required_for_restart(2,1,0,1,1)==1",
    "samba_wins_dhcp_refresh_required_for_restart(0,1,2,1,1)==1",
    "samba_wins_dhcp_refresh_required_for_restart(1,1,1,1,0)==0",
):
    assert case in "".join(test.split()), case
print("Samba restart WINS selector-generation and DHCP refresh contract: PASS")
