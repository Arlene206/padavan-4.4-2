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

storage_start = body(source, "int start_stor_apps(void)")
storage_compact = "".join(storage_start.split())
storage_nmbd_transition = storage_compact.index(
    "if(samba_nmbd_dhcp_refresh_required("
)
storage_wins_before = storage_compact.index(
    'samba_read_boolean_status("wins_enable",1,&wins_before_enabled)'
)
storage_run_samba = storage_compact.index("service_status=run_samba();")
storage_wins_after = storage_compact.index(
    'samba_read_boolean_status("wins_enable",1,&wins_after_enabled)',
    storage_nmbd_transition,
)
storage_refresh_decision = storage_compact.index(
    "samba_wins_dhcp_refresh_required_for_restart("
    "wins_before_enabled,wins_before_state_known,"
    "wins_after_enabled,wins_after_state_known,1)",
    storage_wins_after,
)
storage_refresh_queue = storage_compact.index(
    "wins_refresh_status=notify_rc_status(RCN_RESTART_DHCPD);",
    storage_refresh_decision,
)
assert storage_wins_before < storage_run_samba < storage_nmbd_transition
assert storage_nmbd_transition < storage_wins_after < storage_refresh_decision < storage_refresh_queue
assert "wins_before_state_known=(wins_before_read_status==0);" in storage_compact
assert "wins_after_state_known=(wins_after_read_status==0);" in storage_compact
assert "wins_state_known" not in storage_compact[storage_nmbd_transition:storage_refresh_queue]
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
