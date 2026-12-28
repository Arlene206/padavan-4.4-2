#!/usr/bin/env python3
"""Verify Wing changes DNSMasq config only through the locked RC lifecycle."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]


def function_body(source: str, signature: str) -> str:
    start = source.find(signature)
    assert start >= 0, "missing function: " + signature
    brace = source.find("{", start + len(signature))
    assert brace >= 0, "missing function body: " + signature
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


wing = (ROOT / "trunk/user/wing/wing").read_text()
busybox_config = (ROOT / "trunk/configs/boards/busybox.config").read_text()
test = (ROOT / "trunk/user/wing/tests/wing_dnsmasq_lifecycle.sh").read_text()
proxy = function_body(wing, "proxy()")
inject = function_body(wing, "inject()")
stop = function_body(wing, "stop()")
iptables_delete = function_body(wing, "wing_iptables_delete_all()")
redirect_remove = function_body(wing, "wing_remove_nat_redirects()")
redirect_add = function_body(wing, "wing_add_nat_redirects()")
read_stat = function_body(wing, "wing_ipt2socks_read_stat()")
read_identity = function_body(wing, "wing_ipt2socks_read_identity()")
capture_identity = function_body(wing, "wing_capture_ipt2socks_identity()")
identity_matches = function_body(wing, "wing_ipt2socks_identity_matches()")
terminate_ipt2socks = function_body(wing, "wing_terminate_ipt2socks()")
restart = function_body(wing, "wing_restart_dnsmasq_config()")

assert "_WING_RESTART_DHCPD=/sbin/restart_dhcpd" in wing
assert restart.strip() == '"$_WING_RESTART_DHCPD"'
assert 'grep -Fqx "$GFWLIST_LINE" "$_DNSMASQ_CONF"' in proxy
append = "printf '%s\\n' \"$GFWLIST_LINE\" >> \"$_DNSMASQ_CONF\""
append_at = proxy.index(append)
restart_at = proxy.index("if wing_restart_dnsmasq_config; then")
listener_launch_at = proxy.index("IPT2SOCKS_PID=$!")
assert append_at < restart_at < listener_launch_at
assert "if " + append in proxy
assert 'append_status=$?' in proxy
assert 'return "$append_status"' in proxy

assert '[ "$1" == "-R" ] && return' in stop
remove_at = stop.index("if ! wing_remove_dnsmasq_gfwlist_line; then")
stop_restart_at = stop.index("if ! wing_restart_dnsmasq_config; then")
assert stop.index('[ "$1" == "-R" ] && return') < remove_at < stop_restart_at
assert stop.index("return 1", remove_at) < stop_restart_at

dns_config_callers = proxy + stop
assert not re.search(r"^\s*killall\s+dnsmasq\b", dns_config_callers, re.M)
assert not re.search(r"^\s*(?:nohup\s+)?dnsmasq(?:\s|$)", dns_config_callers, re.M)

rc_makefile = (ROOT / "trunk/user/rc/Makefile").read_text()
rc = (ROOT / "trunk/user/rc/src/rc.c").read_text()
services = (ROOT / "trunk/user/rc/src/services_ex.c").read_text()
assert '$(LN) rc $(ROMFSDIR)/sbin/restart_dhcpd' in rc_makefile
assert 'else if (!strcmp(base, "restart_dhcpd"))' in rc
assert 'ret = notify_rc_status(RCN_RESTART_DHCPD);' in rc
assert "ret = restart_dhcpd();" not in rc
restart_dhcpd = function_body(services, "restart_dhcpd(void)")
assert "dnsmasq_lifecycle_lock_acquire()" in restart_dhcpd
assert "status = restart_dhcpd_locked();" in restart_dhcpd


remove_helper = function_body(wing, "wing_remove_dnsmasq_gfwlist_line()")
assert 'GFWLIST_LINE="gfwlist=$_GFWLIST_CONF"' in remove_helper
assert "_WING_GFWLIST_SED_LINE=" in remove_helper
assert "sed -i" in remove_helper and '"$_DNSMASQ_CONF"' in remove_helper
assert "wing_remove_dnsmasq_gfwlist_line" in proxy
assert 'while [ "$attempt" -lt 64 ]' in iptables_delete
assert 'iptables -t "$table" -C "$chain" "$@"' in iptables_delete
assert 'iptables -t "$table" -D "$chain" "$@"' in iptables_delete
assert 'if [ "$check_status" -eq 1 ]; then' in iptables_delete
assert 'return "$check_status"' in iptables_delete
assert redirect_remove.index("nat OUTPUT") < redirect_remove.index("nat PREROUTING")
assert "first_status=$?" in redirect_remove and 'return "$first_status"' in redirect_remove
assert 'wing_remove_nat_redirects' in inject
assert 'wing_add_nat_redirects' in inject
assert 'case "$1" in' in inject
assert 'IPT2SOCKS_CMD=""' in proxy and 'GFWLIST_ADDED=0' in proxy
assert proxy.index('if wing_restart_dnsmasq_config; then') < proxy.index('IPT2SOCKS_PID=$!') < proxy.index('if inject -A')
assert 'wing_terminate_ipt2socks "$IPT2SOCKS_PID"' in proxy
assert 'return "$inject_status"' in proxy
assert 'stat_fields' not in read_stat
assert 'stat_tail' in read_stat and '${20}' in read_stat
assert '"/proc/$pid/stat" 2>/dev/null' in read_stat
assert "CONFIG_STAT=y" in busybox_config and "CONFIG_FEATURE_STAT_FORMAT=y" in busybox_config
assert "CONFIG_READLINK=y" in busybox_config
assert read_identity.count('stat -L -c \'%d:%i\' "/proc/$pid/exe"') == 2
assert "readlink" not in read_identity
assert read_identity.index('wing_ipt2socks_read_stat "$pid"') < read_identity.index('stat -L -c') < read_identity.rindex('wing_ipt2socks_read_stat "$pid"')
assert 'READLINK_CALLS=0' in test and '[[ "$READLINK_CALLS" == 0 ]]' in test
assert 'return 2' in identity_matches
assert 'return 0' in identity_matches
assert 'wing_ipt2socks_identity_matches "$pid"' in terminate_ipt2socks
assert terminate_ipt2socks.index('wing_ipt2socks_identity_matches "$pid"') < terminate_ipt2socks.index('kill -TERM "$pid"')
sleep_at = terminate_ipt2socks.index('sleep 1')
kill_gate_at = terminate_ipt2socks.index('if wing_ipt2socks_identity_matches "$pid"', sleep_at)
kill_signal_at = terminate_ipt2socks.index('if kill -KILL "$pid"', sleep_at)
assert sleep_at < kill_gate_at < kill_signal_at
assert 'wing_capture_ipt2socks_identity "$IPT2SOCKS_PID"' in proxy
assert 'wing_terminate_ipt2socks "$IPT2SOCKS_PID" "$IPT2SOCKS_START_TIME"' in proxy
assert 'Wing ipt2socks cleanup refuses stale PID identities' in test
assert 'kill -0 "$foreign_pid"' in test
for helper in (
    "wing_ipt2socks_read_stat()",
    "wing_ipt2socks_read_identity()",
    "wing_capture_ipt2socks_identity()",
    "wing_ipt2socks_identity_matches()",
    "wing_terminate_ipt2socks()",
):
    assert f"'/^{helper}$/,/^}}/p'" in test
assert "if ! wing_restart_dnsmasq_config" not in proxy
assert "Wing rollback preserves pre-existing DNSMasq state" in test
assert 'Wing DNSMasq startup failure prevents ipt2socks launch' in test
assert 'Wing NAT startup failure reaps its owned listener' in test
assert 'Wing successful SOCKS setup retains listener' in test
assert 'output_missing=1' in redirect_add
assert redirect_add.index('iptables -t nat -A OUTPUT') < redirect_add.index('iptables -t nat -A PREROUTING')
assert 'wing_iptables_delete_all nat OUTPUT' in redirect_add
assert 'wing_iptables_delete_all nat PREROUTING' in redirect_add
assert 'return "$status"' in redirect_add
assert 'iptables -t nat -C PREROUTING' in redirect_add
assert 'if ! iptables -t nat -A' not in redirect_add
assert 'cleanup_status=$?' in redirect_add
assert 'Wing NAT redirect installation preserves first append failure status' in test
assert 'Wing NAT rollback errors are reported without masking the primary failure' in test
assert 'Wing NAT redirect installation rolls back partial append' in test
assert 'Wing NAT rollback preserves pre-existing redirect state' in test
assert 'if inject -D 2> /dev/null; then' in stop
stop_cleanup_failure = stop.index("wing_inject_status=$?")
stop_daemon_kill = stop.index("killall trojan")
assert stop.index("if inject -D 2> /dev/null; then") < stop_cleanup_failure < stop_daemon_kill
assert 'return "$wing_inject_status"' in stop[stop_cleanup_failure:stop_daemon_kill]
assert "leaving proxy processes running" in stop
assert "Wing NAT redirect cleanup preserves iptables backend failures" in test
assert "Wing stop leaves proxy daemons alive when NAT redirect cleanup fails" in test
restart_failure = proxy.index("if wing_restart_dnsmasq_config; then")
rollback_failure = proxy.index("if wing_remove_dnsmasq_gfwlist_line; then", restart_failure)
assert restart_failure < rollback_failure < proxy.index('return "$rollback_status"', rollback_failure)
assert 'rollback_status=$?' in proxy
assert 'if wing_restart_dnsmasq_config; then' in proxy
assert 'if wing_restart_dnsmasq_config; then' in proxy[rollback_failure:]

start = function_body(wing, "start()")
assert start.count('if proxy "$1" "$_PROTO" "$proxy_host" "$proxy_port"; then') == 1
assert 'proxy_status=$?' in start
assert 'return "$proxy_status"' in start
assert 'proxy_host="$_HOST"' in start
assert 'proxy_host=127.0.0.1' in start
assert 'return 0' in start
assert 'Wing start() preserves proxy errors and returns success for SOCKS5 mode' in test

wing_test = (ROOT / "trunk/user/wing/tests/wing_dnsmasq_lifecycle.sh").read_text()
assert wing_test.startswith("#!/bin/bash\n")

workflow = (ROOT / ".github/workflows/dnsmasq-lifecycle.yml").read_text()
assert "bash -n trunk/user/wing/tests/wing_dnsmasq_lifecycle.sh" in workflow
assert "bash trunk/user/wing/tests/wing_dnsmasq_lifecycle.sh" in workflow
filters = workflow.split("jobs:", 1)[0]
push_filters, pr_filters = filters.split("  pull_request:", 1)
for path in (
    "trunk/user/wing/wing",
    "trunk/user/wing/tests/wing_dnsmasq_lifecycle.sh",
    "scripts/check_wing_dnsmasq_lifecycle.py",
):
    entry = f'      - "{path}"'
    assert push_filters.count(entry) == 1, "push path missing/duplicated: " + path
    assert pr_filters.count(entry) == 1, "pull_request path missing/duplicated: " + path

xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
assert xy_workflow.count('      - "trunk/user/wing/wing"') == 1

print("Wing DNSMasq managed-lifecycle source and workflow contract: PASS")
