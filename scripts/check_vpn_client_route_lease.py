#!/usr/bin/env python3
"""Source contract for fail-closed VPN client remote-route selection."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(path):
    return (ROOT / path).read_text(encoding="utf-8")


def body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
    raise AssertionError("unterminated function: " + signature)


policy = read("trunk/user/rc/src/vpn_client_route_lease_policy.h")
test = read("trunk/user/rc/src/tests/vpn_client_route_lease_policy.c")
vpn = read("trunk/user/rc/src/vpn_client.c")
workflow = read(".github/workflows/vpn-server-stability.yml")
ui = read("trunk/user/www/n56u_ribbon_fixed/vpncli.asp")
ui_form = body(ui, "function validForm()")
ui_subnet = body(ui, "function valid_rlan_subnet(")
assert "document.form.vpnc_rnet.value.length > 0 ||" in ui_form
assert "document.form.vpnc_rmsk.value.length > 0)" in ui_form
assert "return valid_rlan_subnet(document.form.vpnc_rnet, document.form.vpnc_rmsk)" in ui_form
assert "if (ip4rm == null || isMask(om.value) <= 0)" in ui_subnet

default_route = body(policy, "vpn_client_route_lease_default_route_config_status(")
assert "vpn_client_nvram_read_bool_status(1, 0, value, 0, enabled)" in default_route
assert "if (!value || !enabled)" in default_route
assert "test_default_route_configuration_requires_a_boolean_selector" in test
assert 'default_route_config_status("2", &enabled) == EINVAL' in test
assert 'default_route_config_status("-1", &enabled) == EINVAL' in test

selector = body(policy, "vpn_client_route_lease_remote_config_status(")
assert "if (!network[0] && !netmask[0])" in selector
assert "vpn_client_route_lease_ipv4_valid(network)" in selector
assert "vpn_client_route_lease_ipv4_netmask_valid(netmask)" in selector
netmask = body(policy, "vpn_client_route_lease_ipv4_netmask_valid(")
assert "mask = ntohl(address.s_addr);" in netmask
assert "(mask | (mask - 1U)) == 0xffffffffU" in netmask
has_routes = body(policy, "vpn_client_route_lease_has_routes(")
assert "return record &&" in has_routes
assert "record->default_route != 0U || record->remote_route != 0U" in has_routes
assert "test_route_lease_has_routes_handles_empty_and_partial_intents" in test
assert "assert(!vpn_client_route_lease_has_routes(NULL));" in test
assert "assert(!vpn_client_route_lease_has_routes(&record));" in test
assert "assert(vpn_client_route_lease_has_routes(&record));" in test
assert "test_route_lease_supports_route_less_sessions" in test
assert "assert(vpn_client_route_lease_record_valid(&record));" in test
assert "assert(vpn_client_route_lease_apply(&parsed, 0," in test
assert "assert(mock.calls == 0);" in test

record_validator = body(policy, "vpn_client_route_lease_record_valid(")
assert "(!record->default_route && !record->remote_route)" not in record_validator
assert "vpn_client_route_lease_ipv4_netmask_valid(record->remote_netmask)" in record_validator
assert "vpn_client_route_lease_ipv4_valid(record->remote_netmask)" not in record_validator
assert "errno = EINVAL;" in selector

builder = body(vpn, "vpn_client_route_lease_build_record(")
default_read = builder.index('"vpnc_dgw"')
network_read = builder.index('"vpnc_rnet"')
mask_read = builder.index('"vpnc_rmsk"')
local_read = builder.index('"lan_ipaddr"')
local_mask_read = builder.index('"lan_netmask"')
snapshot = builder.index("vpn_client_nvram_copy_snapshot(")
default_validation = builder.index("vpn_client_route_lease_default_route_config_status(")
default_assignment = builder.index("record->default_route = default_route ? 1U : 0U;")
validation = builder.index("vpn_client_route_lease_remote_config_status(")
local_validation = builder.index("vpn_client_route_lease_lan_config_status(")
overlap = builder.index("is_same_subnet2(")
assert default_read < network_read < mask_read < local_read < local_mask_read
assert local_mask_read < snapshot < default_validation < default_assignment < validation < local_validation < overlap
default_validation_tail = builder[default_validation:default_assignment]
assert "default_gateway, &default_route" in default_validation_tail
assert "if (status != 0)" in default_validation_tail
assert "errno = status;" in default_validation_tail
assert "return status;" in default_validation_tail

validation_tail = builder[validation:local_validation]
assert "if (status != 0)" in validation_tail
assert "errno = status;" in validation_tail
assert "return status;" in validation_tail
assert "if (!remote_configured)" in validation_tail
assert "vpn_client_read_string_setting_checked" not in vpn
assert "vpn_client_read_match_setting_checked" not in vpn
assert "nvram_get_checked(" not in builder

route_nvram_begin = body(vpn, "vpn_client_route_nvram_begin(")
route_nvram_get = body(vpn, "vpn_client_route_nvram_get(")
route_nvram_end = body(vpn, "vpn_client_route_nvram_end(")
assert "nvram_transaction_begin(" in route_nvram_begin
assert "nvram_transaction_get(" in route_nvram_get
assert "nvram_transaction_end(" in route_nvram_end
assert (
    "vpn_client_route_lease_ipv4_netmask_valid(netmask)" in
    body(policy, "vpn_client_route_lease_lan_config_status(")
)
assert "test_lan_route_snapshot_requires_a_contiguous_local_netmask" in test
assert (
    "vpn_client_nvram_copy_snapshot" in
    read("trunk/user/rc/src/vpn_client_nvram_policy.h")
)
assert (
    "test_snapshot_copies_one_locked_generation_before_cache_reuse" in
    read("trunk/user/rc/src/tests/vpn_client_nvram_policy.c")
)
assert (
    "test_snapshot_read_failure_closes_and_invalidates_complete_tuple" in
    read("trunk/user/rc/src/tests/vpn_client_nvram_policy.c")
)


for marker in (
    "test_remote_route_configuration_requires_a_valid_pair",
    "invalid_remote_netmask",
    '"", "", &configured) == 0',
    '"10.20.0.0", "255.255.255.0", &configured) == 0',
    '"", "255.255.255.0", &configured) == EINVAL',
    '"10.20.0.0", "", &configured) == EINVAL',
    '"10.20.0.999", "255.255.255.0", &configured) == EINVAL',
    '"10.20.0.0", "255.0.255.0", &configured) == EINVAL',
):
    assert marker in test, "missing remote-route regression: " + marker

push, pull = workflow.split("  pull_request:", 1)
path = "scripts/check_vpn_client_route_lease.py"
assert push.count("      - '" + path + "'") == 1
assert pull.count("      - '" + path + "'") == 1
assert "Verify VPN client remote-route selector validation" in workflow

config_file = read("trunk/user/rc/src/openvpn_config_file.h")
config_test = read("trunk/user/rc/src/tests/openvpn_config_file.c")
route_file = read("trunk/user/rc/src/vpn_client_route_lease_file.h")
route_file_test = read("trunk/user/rc/src/tests/vpn_client_route_lease_file.c")

config_publish = body(config_file, "openvpn_config_file_publish_ex(")
rename_position = config_publish.index("renameat(")
published_position = config_publish.index("*published = 1;", rename_position)
directory_sync_position = config_publish.index(
    "config_file_sync_fd(*directory_fd)", published_position
)
assert rename_position < published_position < directory_sync_position
assert "*published = 0;" in config_publish
assert "visible-after-sync-failure" in config_test
assert "assert(published == 1);" in config_test
assert "assert(published == 0);" in config_test

route_publish = body(route_file, "vpn_client_route_lease_file_publish_ex(")
assert "if (published)" in route_publish
assert "openvpn_config_file_publish_ex(" in route_publish
assert "test_publish_reports_post_rename_directory_sync_failure" in route_file_test
assert "test_route_less_session_marker_round_trips_and_removes" in route_file_test
assert "route_lease_file_publish_ex(" in route_file_test

publish_record = body(vpn, "vpn_client_route_lease_publish_record_ex(")
assert "vpn_client_route_lease_file_publish_ex(" in publish_record
assert "if (!record->default_route && !record->remote_route)" not in publish_record
apply_record = body(vpn, "vpn_client_route_lease_apply_record(")
assert "return vpn_client_route_lease_apply(" in apply_record
assert "vpn_client_route_lease_system_operation" in apply_record
assert "vpn_client_route_lease_has_routes(record)" not in apply_record

up = body(vpn, "ipup_vpnc_main(")
up_publish = up.index("vpn_client_route_lease_publish_record_ex(")
up_published_gate = up.index("if (!route_lease_published)", up_publish)
up_apply = up.index("vpn_client_route_lease_apply_record(&route_lease, 1)", up_publish)
assert up_publish < up_published_gate < up_apply
assert up.count("vpn_client_route_lease_publish_record_ex(") == 1
assert up.count("vpn_client_route_lease_apply_record(&route_lease, 1)") == 1

callback_runner = body(vpn, "vpn_client_callback_script_status(")
assert "wait_status = doSystem(\"%s %s\", script_name, action);" in callback_runner
assert "command_errno = errno;" in callback_runner
assert "status = rc_service_system_command_status(wait_status, command_errno);" in callback_runner
assert "if (status != 0)" in callback_runner
assert "errno = status;" in callback_runner
assert "return status;" in callback_runner
callback_test = read("trunk/user/rc/src/tests/vpn_client_callback_policy.c")
service_status = read("trunk/user/rc/src/service_start_status.h")
assert "test_callback_script_wait_status_is_normalized" in callback_test
assert "system_status == 0" in service_status
assert "system_status == -1 && system_errno > 0" in service_status
assert "return EIO;" in service_status

up = body(vpn, "ipup_vpnc_main(")
up_hook = 'vpn_client_callback_script_status(script_name, "up")'
up_hook_at = up.index(up_hook)
up_hook_aggregate = up.index("route_status_accumulate(status, route_status)", up_hook_at)
assert up_hook_at < up_hook_aggregate

down = body(vpn, "ipdown_vpnc_main(")
down_hook = 'vpn_client_callback_script_status(script_name, "down")'
down_hook_at = down.index(down_hook)
down_hook_aggregate = down.index("route_status_accumulate(status, route_status)", down_hook_at)
assert down_hook_at < down_hook_aggregate

down = body(vpn, "ipdown_vpnc_main(")
down_build = down.index("vpn_client_route_lease_build_record(")
down_publish = down.index("vpn_client_route_lease_publish_record_ex(", down_build)
down_published_gate = down.index(
    "route_lease_publish_status != 0 && !route_lease_published", down_publish
)
down_mark_present = down.index("route_lease_present = 1;", down_published_gate)
down_apply_gate = down.index(
    "if (route_cleanup_status == 0 && route_lease_present)", down_mark_present
)
down_apply = down.index("vpn_client_route_lease_apply_record(", down_apply_gate)
assert down_build < down_publish < down_published_gate < down_mark_present < down_apply_gate < down_apply
assert "&route_lease, 0" in down[down_apply:down_apply + 160]
assert "route_status_accumulate(" in down
assert "route_lease_publish_status" in down
assert "continuing down cleanup" in down

print("VPN client route-less sessions retain an explicit empty journal marker and skip only route operations: PASS")
