#!/usr/bin/env python3
from pathlib import Path

common = Path("trunk/user/rc/src/common_ex.c").read_text()
policy = Path("trunk/user/rc/src/router_mode_nvram_policy.h").read_text()
regression = Path("trunk/user/rc/src/tests/router_mode_nvram_policy.c").read_text()
header = Path("trunk/user/rc/src/rc.h").read_text()
wan = Path("trunk/user/rc/src/net_wan.c").read_text()
rc = Path("trunk/user/rc/src/rc.c").read_text()
httpd = Path("trunk/user/httpd/src/web_ex.c").read_text()
wan_nat_policy = Path("trunk/user/httpd/src/httpd_wan_nat_value_policy.h").read_text()
wan_nat_regression = Path("trunk/user/httpd/src/tests/httpd_wan_nat_value_policy.c").read_text()
workflow = Path(".github/workflows/router-mode-update.yml").read_text()


def body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for position in range(brace, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:position]
    raise AssertionError("unterminated function: " + signature)


update = body(common, "update_router_mode(void)")
update_compact = " ".join(update.split())
assert "nvram_transaction_begin(&transaction)" in update
assert 'nvram_transaction_get(&transaction, "sw_mode"' in update
assert "rc_router_mode_update_needed(api_result, saved_errno" in update
assert update.index('nvram_transaction_get(&transaction, "sw_mode"') < update.index('nvram_transaction_get(&transaction, "wan_nat_x"')
assert "rc_router_mode_update_target(api_result, saved_errno" in update
assert update.index('nvram_transaction_get(&transaction, "wan_nat_x"') < update.index("rc_router_mode_update_target(api_result, saved_errno")
assert 'nvram_transaction_set(&transaction, "sw_mode"' in update
assert update.index('nvram_transaction_set(&transaction, "sw_mode"') < update.index("nvram_transaction_end(&transaction)")
assert "nvram_transaction_end(&transaction)" in update
assert "rc_router_mode_nvram_write_status(api_result, saved_errno)" in update_compact
assert 'nvram_get_int("sw_mode")' not in update
assert 'nvram_get_int("wan_nat_x")' not in update
assert 'nvram_set_int("sw_mode"' not in update
assert "if (status == 0 && update_needed)" in update
assert "status = rc_router_mode_nvram_write_status(end_result, end_errno)" in update

needed = body(policy, "rc_router_mode_update_needed(")
target = body(policy, "rc_router_mode_update_target(")
assert "rc_router_mode_nvram_read_status" in needed
assert "rc_router_mode_parse_integer" in needed
assert "mode != 3" in needed
assert "rc_router_mode_nvram_read_status" in target
assert "rc_router_mode_parse_integer" in target
assert "nat_enabled == 0 ? 4 : 1" in target

for marker in (
    "test_router_mode_update_detection_preserves_ap_mode",
    "test_router_mode_update_target_preserves_nat_mapping",
    "test_router_mode_update_write_status",
    "rc_router_mode_update_needed(-1, EACCES, NULL",
    'rc_router_mode_update_target(1, 0, "1junk"',
):
    assert marker in regression, marker
assert "int update_router_mode(void);" in header

wan_nat_parse = body(wan_nat_policy, "httpd_wan_nat_value_parse(")
assert "if (!enabled)" in wan_nat_parse
assert 'strcmp(text, "0") == 0' in wan_nat_parse
assert 'strcmp(text, "1") == 0' in wan_nat_parse
assert "return EINVAL;" in wan_nat_parse
assert "test_accepts_canonical_boolean_values" in wan_nat_regression
assert "test_rejects_noncanonical_values" in wan_nat_regression
assert "test_rejects_null_arguments" in wan_nat_regression

apply = body(httpd, "validate_asp_apply(webs_t wp, int sid)")
parse_input = apply.index("httpd_wan_nat_value_parse(value, &wan_nat_value)")
unchanged_check = apply.index("httpd_nvram_value_matches(name, value")
raw_write = apply.index("httpd_nvram_set_status(v->name, value)")
mode_write = apply.index('httpd_nvram_set_int_status("sw_mode"')
assert parse_input < unchanged_check < raw_write < mode_write
assert "(wan_nat_value) ? 1 : 4" in apply
assert "int wan_nat_x = atoi(value)" not in apply

sysctl = body(common, "restart_all_sysctl(void)")
sysctl_compact = " ".join(sysctl.split())
mode_read = sysctl.index("ap_mode_status = get_ap_mode_status(&is_ap_mode)")
mode_error = sysctl.index("if (ap_mode_status != 0)", mode_read)
router_gate = sysctl.index("else if (!is_ap_mode)", mode_error)
first_router_operation = sysctl.index("set_nf_conntrack()", router_gate)
assert mode_read < mode_error < router_gate < first_router_operation
assert "restart_status = ap_mode_status;" in sysctl
assert "refusing router-specific sysctl refresh" in sysctl
assert "get_ap_mode()" not in sysctl
assert "return restart_status;" in sysctl

full_wan = body(wan, "full_restart_wan_with_start_status(int *remote_service_status_out)")
assert "if (remote_service_status_out)" in full_wan
assert "*remote_service_status_out = wan_remote_service_status;" in full_wan
mode_read = full_wan.index("ap_mode_status = get_ap_mode_status(&is_ap_mode)")
mode_error = full_wan.index("if (ap_mode_status != 0)", mode_read)
mode_noop = full_wan.index("if (is_ap_mode)", mode_error)
router_mode_update = full_wan.index("update_router_mode()")
assert mode_read < mode_error < mode_noop < router_mode_update
assert "services_refresh_protected_listeners_runtime_policy(" in full_wan[mode_noop:router_mode_update]
assert "return listener_policy_status;" in full_wan[mode_noop:router_mode_update]
mode_error_block = full_wan[mode_error:mode_noop]
mode_error_compact = " ".join(mode_error_block.split())
mode_error_refresh = mode_error_compact.index(
    "services_refresh_protected_listeners_runtime_policy("
)
mode_error_return = mode_error_compact.index(
    "return rc_first_service_start_status("
)
assert mode_error_refresh < mode_error_return
assert "ap_mode_status, is_ap_mode, EIO" in mode_error_block
assert "ap_mode_status, listener_policy_status" in mode_error_block
assert router_mode_update < full_wan.index("stop_wan()")
assert full_wan.count("update_router_mode()") == 1

branch_start = rc.index("else if (strcmp(entry->d_name, RCN_RESTART_NETFILTER) == 0)")
branch_end = rc.index("else if (strcmp(entry->d_name, RCN_RESTART_FIREWALL) == 0)", branch_start)
branch = rc[branch_start:branch_end]
assert "router_mode_status = update_router_mode()" in branch
assert branch.index("if (router_mode_status == 0)") < branch.index("reload_nat_modules()")
router_gate = branch.index("if (router_mode_status == 0)")
firewall_apply = branch.index(
    "firewall_status = restart_firewall_with_upnp_lifecycle_lock_status("
)
assert router_gate < branch.index("reload_nat_modules()") < firewall_apply
assert "int firewall_rules_status = 0;" in branch
assert "&firewall_rules_status" in branch
assert "nat_module_status, firewall_rules_status" in branch
assert "rc_notify_merge_action_result(action_result, router_mode_status)" in branch
assert "rc_conntrack_flush_should_run(router_mode_status," in branch
assert branch.index("rc_conntrack_flush_should_run(") < branch.index("flush_conntrack_table(NULL)")

paths = (
    ".github/workflows/router-mode-update.yml",
    "scripts/check_router_mode_update.py",
    "trunk/user/rc/src/common_ex.c",
    "trunk/user/rc/src/router_mode_nvram_policy.h",
    "trunk/user/rc/src/tests/router_mode_nvram_policy.c",
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/src/net_wan.c",
)
push = workflow.split("  pull_request:", 1)[0]
pr = workflow.split("  workflow_dispatch:", 1)[0].split("  pull_request:", 1)[1]
for path in paths:
    assert push.count('"' + path + '"') == 1, path
    assert pr.count('"' + path + '"') == 1, path


# WLAN checked-read helpers preserve the primary failure over diagnostics.
wlan_read = body(rc, "rc_nvram_wlan_read_checked(int is_aband, const char *param,")
wlan_read_diag = wlan_read.index("cannot read %s_%s")
wlan_read_log = wlan_read.rfind("logmessage(", 0, wlan_read_diag)
wlan_read_errno_before = wlan_read.rfind("errno = status;", 0, wlan_read_log)
wlan_read_errno_after = wlan_read.index("errno = status;", wlan_read_diag)
wlan_read_return = wlan_read.index("return status;", wlan_read_errno_after)
assert wlan_read_errno_before >= 0
assert wlan_read_log < wlan_read_diag < wlan_read_errno_after < wlan_read_return

wlan_read_int = body(rc, "rc_nvram_wlan_read_int_checked(int is_aband, const char *param,")
wlan_int_diag = wlan_read_int.index("invalid integer value for %s_%s")
wlan_int_log = wlan_read_int.rfind("logmessage(", 0, wlan_int_diag)
wlan_int_errno_before = wlan_read_int.rfind("errno = status;", 0, wlan_int_log)
wlan_int_errno_after = wlan_read_int.index("errno = status;", wlan_int_diag)
wlan_int_return = wlan_read_int.index("return status;", wlan_int_errno_after)
assert wlan_int_errno_before >= 0
assert wlan_int_log < wlan_int_diag < wlan_int_errno_after < wlan_int_return

print("Router-mode NVRAM update failure gate: PASS")
