#!/usr/bin/env python3
"""Source contracts for Shadowsocks process shutdown and adblock publication."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]


def read(path: str) -> str:
    return (ROOT / path).read_text(encoding="utf-8")


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def shell_function(source: str, name: str) -> str:
    start = source.index(f"{name}() {{")
    end = source.index("\n}\n", start) + 2
    return source[start:end]
def ordered(source: str, tokens: tuple[str, ...], label: str) -> None:
    position = -1
    for token in tokens:
        found = source.find(token, position + 1)
        require(found >= 0, f"{label}: missing or out-of-order {token!r}")
        position = found

def c_function(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[start:pos + 1]
    raise AssertionError("unterminated C function: " + signature)


script = read("trunk/user/shadowsocks/scripts/shadowsocks.sh")
services_source = read("trunk/user/rc/src/services.c")
rc_source = read("trunk/user/rc/src/rc.c")
monitor = read("trunk/user/shadowsocks/scripts/ss-monitor")
helper = read("trunk/user/shadowsocks/scripts/shadowsocks_process_lifecycle.sh")
makefile = read("trunk/user/shadowsocks/Makefile")
test = read("trunk/user/shadowsocks/tests/process_lifecycle.sh")
start_status_test = read("trunk/user/shadowsocks/tests/start_status.sh")
lock_helper = read("trunk/user/shadowsocks/scripts/shadowsocks_lifecycle_lock.sh")
lock_test = read("trunk/user/shadowsocks/tests/lifecycle_lock.sh")
adblock_test = read("trunk/user/shadowsocks/tests/adblock_config.sh")
dnsmasq_cleanup = read("trunk/user/shadowsocks/scripts/dnsmasq_config_lifecycle.sh")
dnsmasq_cleanup_test = read("trunk/user/shadowsocks/tests/dnsmasq_config_cleanup.sh")
rules_script = read("trunk/user/shadowsocks/scripts/ss-rules")
start_status_test = read("trunk/user/shadowsocks/tests/start_status.sh")
workflow = read(".github/workflows/shadowsocks-lifecycle.yml")
busybox_config = read("trunk/user/busybox/busybox-1.24.x/procps/Config.src")
busybox_board_config = read("trunk/configs/boards/busybox.config")
busybox_util_config = read("trunk/user/busybox/busybox-1.24.x/util-linux/Config.src")
busybox_pgrep = read("trunk/user/busybox/busybox-1.24.x/procps/pgrep.c")

require("config FLOCK" in busybox_util_config and "CONFIG_FLOCK=y" in busybox_board_config,
        "target BusyBox must provide the fd-based flock applet required for serialized Shadowsocks transitions")
require("CONFIG_WC=y" in busybox_board_config and "CONFIG_TR=y" in busybox_board_config,
        "target BusyBox must provide wc and tr for unambiguous procfs argv parsing")
require("# CONFIG_MKTEMP is not set" in busybox_board_config,
        "target BusyBox deliberately omits mktemp; Shadowsocks must not depend on this applet")
for production_source, label in ((script, "shadowsocks.sh"),
                                 (dnsmasq_cleanup, "dnsmasq_config_lifecycle.sh")):
    require(not any("mktemp" in line and not line.lstrip().startswith("#")
                    for line in production_source.splitlines()),
            f"{label} must not invoke the disabled BusyBox mktemp applet")
require(". /usr/bin/dnsmasq_config_lifecycle.sh || exit 1" in script and
        ". /usr/bin/dnsmasq_config_lifecycle.sh || exit 1" in rules_script and
        "line == expected" in dnsmasq_cleanup and "line != expected" in dnsmasq_cleanup and
        "ss_dnsmasq_match=$(awk" in dnsmasq_cleanup and
        'END { print found ? 1 : 0 }' in dnsmasq_cleanup and
        'END { exit(found ? 0 : 1) }' not in dnsmasq_cleanup and
        "cmp -s" in dnsmasq_cleanup and
        'mv -f "$ss_dnsmasq_tmp_file" "$ss_dnsmasq_config_file"' in dnsmasq_cleanup and
        '[ ! -L "$ss_dnsmasq_config_file" ]' in dnsmasq_cleanup,
        "DNSMasq helper must propagate AWK scan failures and atomically remove only exact regular-file directives")
stage_allocator = shell_function(dnsmasq_cleanup, "ss_create_private_stage_dir")
stage_cleanup = shell_function(dnsmasq_cleanup, "ss_cleanup_private_stage_dir")
require("IFS=' ' read -r ss_stage_pid ss_stage_rest < /proc/self/stat" in stage_allocator and
        "umask 077" in stage_allocator and
        'while [ "$ss_stage_attempt" -lt 32 ]; do' in stage_allocator and
        'mkdir "$ss_stage_candidate"' in stage_allocator and
        'SS_PRIVATE_STAGE_DIR="$ss_stage_candidate"' in stage_allocator and
        'umask "$ss_stage_saved_umask"' in stage_allocator and
        "mktemp" not in stage_allocator,
        "shared stage allocator must use caller PID, private umask and bounded exclusive mkdir")
require("rm -rf" not in stage_cleanup and 'rmdir "$ss_cleanup_stage_dir"' in stage_cleanup and
        'case "$ss_cleanup_name" in' in stage_cleanup and
        'rm -f "$ss_cleanup_path"' in stage_cleanup,
        "stage cleanup must remove only named children and rmdir the private stage")
require('ss_create_private_stage_dir "$ss_dnsmasq_config_dir" shadowsocks-dnsmasq-edit' in dnsmasq_cleanup and
        'ss_dnsmasq_tmp_file="$ss_dnsmasq_stage_dir/config.rewrite"' in dnsmasq_cleanup and
        'mv -f "$ss_dnsmasq_tmp_file" "$ss_dnsmasq_config_file"' in dnsmasq_cleanup and
        "mktemp" not in dnsmasq_cleanup,
        "DNSMasq directive cleanup must use same-filesystem private atomic staging")
require("disabled BusyBox mktemp applet must not be called" in dnsmasq_cleanup_test and
        "private stage allocator did not skip a symlink collision" in dnsmasq_cleanup_test and
        "private stage directory mode was not 0700" in dnsmasq_cleanup_test and
        "allocator exceeded 32-candidate bound" in dnsmasq_cleanup_test and
        "rollback did not retry restart" in dnsmasq_cleanup_test,
        "DNSMasq regression must cover applet absence, allocator bounds and last-good rollback")
require("awk read failure status was not preserved" in dnsmasq_cleanup_test and
        "exit 37" in dnsmasq_cleanup_test and
        'cmp -s "$CONFIG" "$TMP_DIR/awk-failure.expected"' in dnsmasq_cleanup_test,
        "DNSMasq regression must preserve AWK scan failure semantics")
oversea_start = script.index("\n\toversea)")
oversea_end = script.index("\n\t*)", oversea_start)
oversea = script[oversea_start:oversea_end]
close_start = script.index("ssp_close() {")
close_end = script.index("\n\n\nclear_iptable() {", close_start)
close = script[close_start:close_end]
require('ss_publish_and_restart_dnsmasq "/etc/storage/dnsmasq/dnsmasq.conf" "/user/sbin/dnsmasq" 2' in oversea and
        'dnsmasq_restart_done=1' in oversea and
        'cat >> /etc/storage/dnsmasq/dnsmasq.conf' not in oversea,
        "oversea mode must use atomic DNSMasq config publication and one RC-serialized restart")
require('if kill_process; then' in close and
        'command_status=$?' in close and
        'return "$command_status"' in close and
        'Proxy process stop incomplete (status=$command_status)' in close,
        "shutdown must preserve and log the process stop status while keeping shared state intact")
cdn_cleanup_start = close.index("if rm -rf /tmp/cdn; then")
cdn_cleanup_failure = close.index("close_status=$command_status", cdn_cleanup_start)
cdn_cleanup_log = close.index(
    'Temporary CDN directory cleanup failed (status=$command_status)',
    cdn_cleanup_start,
)
firewall_cleanup_start = close.index('if "$SS_RULES" -f; then')
require(cdn_cleanup_start < cdn_cleanup_failure < cdn_cleanup_log < firewall_cleanup_start,
        "temporary CDN removal must preserve its failure before continuing later shutdown stages")
firewall_error_capture = close.index("command_status=$?", firewall_cleanup_start)
firewall_first_error_guard = close.index('if [ "$close_status" -eq 0 ]; then', firewall_error_capture)
firewall_error_assignment = close.index("close_status=$command_status", firewall_first_error_guard)
require(firewall_cleanup_start < firewall_error_capture < firewall_first_error_guard < firewall_error_assignment,
        "firewall cleanup must not overwrite an earlier CDN cleanup failure")
require("Shadowsocks shutdown preserves temporary CDN cleanup errors: PASS" in start_status_test and
        "FAIL_CDN_REMOVE=75" in start_status_test and
        'called restart_dhcpd' in start_status_test,
        "shutdown regression must inject CDN removal failure and prove later independent stages still run")
production_kill_extract = start_status_test.index("-e '/^kill_process() {/,/^}/p'")
shutdown_fixture_start = start_status_test.index(
    "# Failed temporary CDN cleanup must remain visible while independent shutdown"
)
shutdown_monitor_mock = start_status_test.index(
    "ss_stop_process_pattern() { record stop_monitor; return 0; }",
    shutdown_fixture_start,
)
shutdown_named_mock = start_status_test.index(
    'ss_stop_named_processes() { record "stop_named:$*"; return 0; }',
    shutdown_monitor_mock,
)
kill_process_regression = start_status_test.index(
    "# kill_process must retain the first helper failure", shutdown_named_mock,
)
require(production_kill_extract < shutdown_fixture_start < shutdown_monitor_mock <
        shutdown_named_mock < kill_process_regression and
        "kill_process() { record kill_process; return 0; }" not in start_status_test and
        'FAIL_MONITOR_STOP=2' in start_status_test and
        'FAIL_NAMED_STOP=73' in start_status_test and
        'FAIL_NAMED_STOP=74' in start_status_test,
        "shutdown fixture must keep the extracted production kill_process and mock only its dependencies")

clear_iptable_fn = shell_function(script, "clear_iptable")
remove_input_rules = shell_function(script, "ss_remove_socks5_input_rules")
require('if s5_port=$(nvram get socks5_port); then' in clear_iptable_fn and
        'case "$s5_port" in' in clear_iptable_fn and
        'while [ "${s5_port#0}" != "$s5_port" ]; do' in clear_iptable_fn and
        'ss_remove_socks5_input_rules iptables "$s5_port"' in clear_iptable_fn and
        'command -v ip6tables' in clear_iptable_fn and
        'return "$ss_close_status"' in clear_iptable_fn,
        "SOCKS5 cleanup must validate the NVRAM port and preserve both firewall-family statuses")
firewall_rules = shell_function(rules_script, "fw_rule")
require(all(command in firewall_rules for command in (
    "$ipt_n -N SS_SPEC_WAN_FW || return $?",
    "$ipt_n -A SS_SPEC_WAN_FW -d 0.0.0.0/8 -j RETURN || return $?",
    "$ipt_n -A SS_SPEC_WAN_FW -d 10.0.0.0/8 -j RETURN || return $?",
    "$ipt_n -A SS_SPEC_WAN_FW -d 127.0.0.0/8 -j RETURN || return $?",
    "$ipt_n -A SS_SPEC_WAN_FW -d 169.254.0.0/16 -j RETURN || return $?",
    "$ipt_n -A SS_SPEC_WAN_FW -d 172.16.0.0/12 -j RETURN || return $?",
    "$ipt_n -A SS_SPEC_WAN_FW -d 192.168.0.0/16 -j RETURN || return $?",
    "$ipt_n -A SS_SPEC_WAN_FW -d 224.0.0.0/4 -j RETURN || return $?",
    "$ipt_n -A SS_SPEC_WAN_FW -d 240.0.0.0/4 -j RETURN || return $?",
    'return "$status"'
)) and "Shadowsocks firewall bypass and redirect rule status propagation regression: PASS" in start_status_test,
        "every bypass/redirect iptables operation must fail closed and preserve its exit status")
flush_rules = shell_function(rules_script, "flush_r")
flush_iptables = flush_rules[flush_rules.index("flush_iptables() {"):flush_rules.index("\n\t}\n") + 3]
require('if ss_flush_data=$(iptables-save -t "$1"); then :; else' in flush_iptables and
        'if ss_flush_rules=$(printf' in flush_iptables and
        '[ "$ss_flush_status" -eq 1 ]' in flush_iptables and
        'if ss_flush_chains=$(printf' in flush_iptables and
        'while IFS= read -r ss_flush_chain' in flush_iptables and
        'for chain in $(echo "$DAT" | awk' not in flush_iptables and
        'MOCK_FLUSH_GREP_FAIL_STATUS=67' in start_status_test and
        'MOCK_FLUSH_AWK_FAIL_STATUS=68' in start_status_test and
        flush_iptables.index("if ss_flush_chains=$(printf") < flush_iptables.index('if [ -n "$ss_flush_commands" ]') and
        'flush_iptables nat || return $?' in flush_rules and
        'flush_iptables mangle || return $?' in flush_rules and
        'ss_publish_empty_firewall_include || return $?' in flush_rules and
        "Shadowsocks firewall cleanup backend error propagation and atomic include regression: PASS" in start_status_test,
        "firewall cleanup must preserve save, rule-delete, chain-flush/delete and include-write errors")
empty_firewall_include = shell_function(rules_script, "ss_publish_empty_firewall_include")
require('ss_include_target_dir=${FWI%/*}' in empty_firewall_include and
        'ss_include_target_name=${FWI##*/}' in empty_firewall_include,
        "firewall include destination directory and basename must be parsed with complete shell parameter expansions")
require('ss_create_private_stage_dir "$ss_include_target_dir" shadowsocks-iptables-clear' in empty_firewall_include and
        'printf \'#!/bin/sh\\n\' > "$ss_include_stage_dir/output"' in empty_firewall_include and
        'if mv -f "$ss_include_stage_dir/output" "$FWI"; then' in empty_firewall_include and
        'ss_cleanup_private_stage_dir "$ss_include_stage_dir" output' in empty_firewall_include and
        "keep-last-good-after-rename-failure" in start_status_test,
        "firewall include reset must use a private same-directory stage and preserve last-good contents on rename failure")
ipset_rules = shell_function(rules_script, "ipset_r")
gfwcreate_source = (Path(__file__).resolve().parents[1] / "trunk/user/shadowsocks/ss/gfwcreate.lua").read_text(encoding="utf-8")
require('os.getenv("GFWLIST_OUTPUT") or "/tmp/dnsmasq.dom/gfwlist_list.conf"' in gfwcreate_source and
        '"/sbin/dnsmasq_dom_dir.sh " .. output_parent' in gfwcreate_source and
        '"/sbin/dnsmasq_dom_dir.sh --stage " .. output_parent' in gfwcreate_source and
        'os.rename(stage_file, output_path)' in gfwcreate_source and
        'for path_part in string.gmatch(output_path, "[^/]+") do' in gfwcreate_source,
        "GFWList Lua generator must validate, stage and atomically publish to its configured sibling output path")
gfw_prepare = shell_function(rules_script, "ss_prepare_gfwlist_config")
require('ss_create_private_stage_dir "$ss_gfw_persistent_dir" shadowsocks-gfwlist-config || return $?' in gfw_prepare and
        'if cp -rf /etc_ro/gfwlist_list.conf "$ss_gfw_stage_dir/gfwlist_list.conf"; then' in gfw_prepare and
        'mv -f "$ss_gfw_stage_dir/gfwlist_list.conf" "$ss_gfw_persistent_list"' in gfw_prepare and
        'if ss_cleanup_private_stage_dir "$ss_gfw_stage_dir"; then :; else' in gfw_prepare and
        'if [ ! -f "$ss_gfw_runtime_list" ]; then' in gfw_prepare and
        'ss_cleanup_private_stage_dir "$ss_gfw_stage_dir" gfwlist_list.conf || :' in gfw_prepare and
        'if lua /etc_ro/ss/gfwcreate.lua; then' in gfw_prepare and
        "MOCK_GFW_SOURCE=\"$TMP_DIR/gfwlist_default.conf\"" in start_status_test and
        "partial-gfwlist-copy" in start_status_test and
        ipset_rules.count("ss_prepare_gfwlist_config || return $?") == 2 and
        "Shadowsocks GFWList setup status propagation regression: PASS" in start_status_test,
        "Shadowsocks GFWList successful staged publication regression: PASS" in start_status_test and
        "Shadowsocks GFWList atomic rename failure regression: PASS" in start_status_test and
        "both router and GFW modes must preserve mkdir, copy and Lua generator errors")
domain_config_builder = shell_function(rules_script, "ss_build_domain_config")
domain_config_publisher = shell_function(rules_script, "ss_publish_domain_configs")
require('if awk ' in domain_config_builder and
        'if [ ! -e "$ss_domain_source" ] && [ ! -L "$ss_domain_source" ]; then' in domain_config_builder and
        'ss_create_private_stage_dir /tmp/dnsmasq.dom shadowsocks-domain-config || return $?' in domain_config_publisher and
        'ss_build_domain_config /etc/storage/ss_dom.sh' in domain_config_publisher and
        'ss_build_domain_config /etc/storage/uss_dom.sh' in domain_config_publisher and
        'ss_publish_domain_configs || return $?' in ipset_rules and
        "Shadowsocks DNSMasq domain config failure propagation regression: PASS" in start_status_test,
        "DNSMasq domain lists must use checked private staging and retain both last-good outputs on transform failure")
router_ipset_batch = shell_function(rules_script, "ss_restore_router_ipset_batch")
require('gen_iplist > "$ss_ipset_stage_dir/iplist"' in router_ipset_batch and
        'sed -e "s/^/add ss_spec_wan_ac /" "$ss_ipset_stage_dir/iplist"' in router_ipset_batch and
        'ipset -! -R < "$ss_ipset_stage_dir/batch"' in router_ipset_batch and
        'ss_restore_router_ipset_batch || return $?' in ipset_rules and
        '$(gen_iplist | sed' not in ipset_rules and
        "Shadowsocks router ipset batch producer failure propagation regression: PASS" in start_status_test,
        "router ipset restore must be built completely in a private stage and propagate generator/filter failures before ipset execution")
require('ipset -! -R < "$ss_ipset_stage_dir/batch"' in router_ipset_batch and
        "Shadowsocks ipset restore batch status propagation regression: PASS" in start_status_test and
        'MOCK_IPSET_RESTORE_STATUS=61' in start_status_test,
        "router ipset batch restore must preserve the backend status from a failed ipset restore")
ipset_rule_commands = [
    line.strip() for line in ipset_rules.splitlines()
    if line.strip().startswith("$ipt_n ")
]
require(ipset_rule_commands and all("|| return $?" in command.split(" #", 1)[0]
                                   for command in ipset_rule_commands) and
        "Shadowsocks ipset stage nat rule status propagation regression: PASS" in start_status_test,
        "every ipset_r nat rule must preserve the first iptables failure status")
require('for ip in $LAN_GM_IP; do ipset -! add gmlan "$ip" || return $?; done' in ipset_rules and
        'for ip in $WAN_BP_IP; do ipset -! add whitelist "$ip" || return $?; done' in ipset_rules and
        'for ip in $WAN_FW_IP; do ipset -! add blacklist "$ip" || return $?; done' in ipset_rules and
        "Shadowsocks ipset address insertion status propagation regression: PASS" in start_status_test,
        "ipset_r must stop on real member insertion failures without masking the failing ipset status")
gen_include_cleanup = shell_function(rules_script, "ss_gen_include_cleanup")
gen_include = shell_function(rules_script, "gen_include")
require('ss_cleanup_private_stage_dir "$1" all.save selected.save' in gen_include_cleanup and
        'mangle.rules output' in gen_include_cleanup,
        "gen_include must explicitly clean only its private snapshot and output files")
require('ss_create_private_stage_dir "$ss_gen_target_dir" shadowsocks-iptables-save' in gen_include and
        'iptables-save > "$ss_gen_stage_dir/all.save"' in gen_include and
        'iptables-save -t "$ss_gen_table" > "$ss_gen_source"' in gen_include and
        'table != "nat" && table != "mangle"' in gen_include and
        'keep_table' in gen_include and
        'awk ' in gen_include and
        'grep -F "SS_SPEC_" "$ss_gen_source"' in gen_include,
        "gen_include must snapshot each iptables-save invocation before filtering so backend errors are observable")
require('if [ "$ss_gen_status" -ne 1 ]' in gen_include and
        'ss_gen_include_cleanup "$ss_gen_stage_dir" || :' in gen_include and
        'return "$ss_gen_status"' in gen_include,
        "gen_include must allow grep no-match but propagate real filtering/snapshot failures")
require('if mv -f "$ss_gen_stage_dir/output" "$FWI"; then' in gen_include and
        gen_include.index('if extract_rules nat;') < gen_include.index('if extract_rules mangle;') <
        gen_include.index('if mv -f "$ss_gen_stage_dir/output" "$FWI";'),
        "gen_include must publish only a complete full/nat/mangle snapshot using same-directory rename")
require('ss_nat_prerouting_insert_position=0' in gen_include and
        'iptables -t nat -L PREROUTING -n --line-number' in gen_include and
        'ss_nat_prerouting_insert_position=$ss_nat_rule_number' in gen_include and
        'ss_nat_prerouting_insert_position = ss_nat_prerouting_insert_position + 1' in gen_include and
        'ss_mangle_prerouting_insert_position = ss_mangle_prerouting_insert_position + 1' in gen_include and
        "Shadowsocks generated nat PREROUTING order and ADByBy priority regression: PASS" in start_status_test and
        "Shadowsocks generated nat PREROUTING lookup failure propagation regression: PASS" in start_status_test,
        "generated NAT hooks must retain ADByBy priority and their saved rule order")
require('iptables-save -c > "$ss_restore_stage_dir/all.save"' in gen_include and
        'grep -v "SS_SPEC" "$ss_restore_stage_dir/all.save" > "$ss_restore_stage_dir/non-shadowsocks.save"' in gen_include and
        'iptables-restore -c < "$ss_restore_stage_dir/non-shadowsocks.save"' in gen_include and
        "trap 'ss_restore_cleanup' 0" in gen_include and
        'exit "$ss_restore_status"' in gen_include and
        'iptables-restore -n <<-EOT' in gen_include and
        "Shadowsocks generated firewall include runtime pipeline status regression: PASS" in start_status_test and
        "Shadowsocks generated firewall include atomic publication regression: PASS" in start_status_test and
        "Shadowsocks generated firewall include failure and empty-table regressions: PASS" in start_status_test and
        "for failed_save_call in 1 2 3" in start_status_test and
        "for failed_grep_call in 1 2" in start_status_test and
        "for failed_sed_call in 1 2 3" in start_status_test and
        "last-good-awk" in start_status_test and
        "SS_SPEC_NAT_TABLE_ONLY" in start_status_test and
        "SS_SPEC_MANGLE_TABLE_ONLY" in start_status_test and
        "SS_SPEC_NAT_FULL_ONLY" in start_status_test and
        "SS_SPEC_MANGLE_FULL_ONLY" in start_status_test and
        "last-good-rename" in start_status_test,
        "gen_include regression must inject each snapshot/filter/rename failure and preserve the last-good publication")

fw_rules_for_ipset = shell_function(rules_script, "fw_rule")
require(fw_rules_for_ipset.count('for ip in $LAN_FP_IP; do ipset -! add fplan "$ip" || return $?; done') == 2 and
        '$ipt_n -I SS_SPEC_WAN_FW -m set --match-set fplan src -j RETURN || return $?' in fw_rules_for_ipset and
        "Shadowsocks fplan address insertion status propagation regression: PASS" in start_status_test and
        "Shadowsocks fplan firewall rule status propagation regression: PASS" in start_status_test and
        'MOCK_FAIL_CALL=10 MOCK_FAIL_STATUS=47 MOCK_LANCON=all' in start_status_test,
        "both fplan member loops and the LANCON=all iptables bypass insertion must preserve failures")
tproxy_rules = shell_function(rules_script, "tp_rule").replace("\\\n", " ")
tproxy_commands = [
    line.strip() for line in tproxy_rules.splitlines()
    if line.strip().startswith(("ip rule add ", "ip route add ", "$ipt_m ", "$ipt_n "))
]
require(tproxy_commands and all("|| return $?" in command for command in tproxy_commands) and
        "Shadowsocks TPROXY route and rule status propagation regression: PASS" in start_status_test,
        "every TPROXY route/iptables command in each RUNMODE must preserve its failing status")
adbyby_position = shell_function(rules_script, "ss_get_adbyby_insert_position")
require('if ss_rules=$(iptables -t nat -L PREROUTING -n --line-number); then' in adbyby_position and
        'ss_line + 1' in adbyby_position and
        'SSNU=$(ss_get_adbyby_insert_position)' in rules_script and
        'cut -c1-1' not in rules_script and
        "Shadowsocks ADByBy insertion position and backend status regression: PASS" in start_status_test,
        "ADByBy insertion must parse full rule numbers and propagate iptables listing failures")
access_control_rules = shell_function(rules_script, "ac_rule")
require(all(command in access_control_rules for command in (
    "$ipt_n -N SS_SPEC_WAN_DG || return $?",
    "$ipt_n -A SS_SPEC_WAN_DG -p tcp -j $OUTPUT || return $?",
    '$ipt_n -I OUTPUT 1 -p tcp -m comment --comment "$TAG" -j SS_SPEC_WAN_DG || return $?',
    '$ipt_n -I PREROUTING $(($SSNU+1)) -m comment --comment "$TAG" -j SS_SPEC_WAN_DG || return $?'
)) and "Shadowsocks access-control rule creation status propagation regression: PASS" in start_status_test,
        "each OUTPUT/PREROUTING rule creation must fail closed and preserve the first iptables error")
require(' -C INPUT -p tcp --dport "$ss_iptables_port" -j ACCEPT' in remove_input_rules and
        ' -D INPUT -p tcp --dport "$ss_iptables_port" -j ACCEPT' in remove_input_rules and
        'while [ "$ss_iptables_attempt" -lt 32 ]; do' in remove_input_rules and
        '[ "$ss_iptables_status" -eq 1 ] && return 0' in remove_input_rules and
        'return "$ss_iptables_status"' in remove_input_rules,
        "SOCKS5 cleanup must distinguish absent rules from backend failures and bound duplicate deletion")
require("Shadowsocks INPUT rule cleanup regression: PASS" in start_status_test and
        "argument-injected SOCKS5 port rejection" in start_status_test and
        "SOCKS5 port NVRAM read failure" in start_status_test and
        "bounded duplicate cleanup" in start_status_test and
        "SOCKS5 INPUT firewall cleanup failure propagation" in start_status_test,
        "Shadowsocks INPUT cleanup regression must cover validation, duplicate rules and shutdown error propagation")
require("ss_dnsmasq_remove_exact_directive" in close and "conf-dir=/tmp/dnsmasq.dom/" in close and
        "conf-dir=/tmp/cdn" in close and "conf-dir=/etc/storage/dnsmasq.oversea" in close and "sed -i" not in close,
        "shutdown must use exact DNSMasq directives rather than substring deletion")
require(rules_script.count("ss_dnsmasq_remove_exact_directive /etc/storage/dnsmasq/dnsmasq.conf 'conf-dir=/tmp/dnsmasq.dom/'") == 2 and
        "sed -i '/dnsmasq.dom/d'" not in rules_script,
        "ss-rules flush/build paths must use exact directive removal")
require("unrelated directive/comment was removed" in dnsmasq_cleanup_test and
        "DNSMasq exact directive cleanup regression: PASS" in dnsmasq_cleanup_test and
        "conf-dir=/etc/storage/dnsmasq.oversea-custom" in dnsmasq_cleanup_test and
        "symlink config was modified" in dnsmasq_cleanup_test,
        "DNSMasq cleanup test must cover hostile near-matches")
require(". /usr/bin/shadowsocks_process_lifecycle.sh || exit 1" in monitor and
        "ss_stop_named_processes ssr-server" in monitor and
        'ss_stop_named_processes "$bin"' in monitor and
        "ss_stop_named_processes chinadns-ng" in monitor and
        "ss_stop_named_processes dns2tcp dnsproxy" in monitor and
        "killall -q -9 ssr-server" not in monitor and
        "killall -q -9 $bin" not in monitor and
        "kill -9 chinadns-ng" not in monitor,
        "watchcat restarts must use the shared tri-state lifecycle helper")
monitor_dns_start = shell_function(monitor, "start_dns_proxy")
monitor_chinadns_start = shell_function(monitor, "ss_monitor_start_chinadns")
require("if ss_stop_named_processes ssr-server; then" in monitor and
        monitor.index("if ss_stop_named_processes ssr-server; then") < monitor.index("run_bin /usr/bin/ssr-server") and
        'if ss_stop_named_processes "$bin"; then' in monitor and
        monitor.index('if ss_stop_named_processes "$bin"; then') < monitor.index('run_bin "/usr/bin/$bin"') and
        "if ! ss_stop_named_processes chinadns-ng; then" in monitor and
        "run_bin dnsproxy -d -p 5353 -R \"$remote_ip\"" in monitor_dns_start and
        "run_bin dns2tcp -L\"127.0.0.1#5353\" -R\"$remote_ip\"" in monitor_dns_start and
        'run_bin "$chinadns_bin" -b 0.0.0.0 -l 65353 -c "$china_dns"' in monitor_chinadns_start and
        "ss_wait_named_process_count" in shell_function(monitor, "run_bin") and
        not any(line.startswith(("dnsproxy -d -p 5353", "dns2tcp -L",
                                  "chinadns-ng -b 0.0.0.0"))
                for line in (item.strip() for item in monitor.splitlines())) and
        "if ! stop_dns_proxy; then" in monitor and
        "if ss_monitor_start_chinadns /usr/bin/chinadns-ng" in monitor,
        "watchcat DNS and ChinaDNS-ng replacements must use cgroup-aware readiness-checked run_bin")
require(". /usr/bin/shadowsocks_process_lifecycle.sh || exit 1" in script,
        "runtime script must load the installed lifecycle helper")
require("$(ROMFSINST) $(THISDIR)/scripts/ /usr/bin/" in makefile,
        "ROMFS must install the lifecycle helper beside shadowsocks.sh")
kill_process = shell_function(script, "kill_process")
require("ss_stop_named_processes" in kill_process and
        "ss_stop_process_pattern '/usr/bin/ss-monitor'" in kill_process,
        "kill_process must stop all proxy and monitor process groups")
require('local first_status=0' in kill_process and
        'stop_status=$?' in kill_process and
        'first_status=$stop_status' in kill_process and
        'return "$first_status"' in kill_process and
        '|| status=1' not in kill_process,
        "kill_process must attempt both process groups while preserving the first tri-state/error status")

locked_action = shell_function(script, "ss_lifecycle_locked_action")
stop_action_start = locked_action.index("\n\t\tstop)")
restart_action_start = locked_action.index("\n\t\trestart)", stop_action_start)
reserver_action_start = locked_action.index("\n\t\treserver)", restart_action_start)
default_action_start = locked_action.index("\n\t\t*)", reserver_action_start)
stop_action = locked_action[stop_action_start:restart_action_start]
restart_action = locked_action[restart_action_start:reserver_action_start]
reserver_action = locked_action[reserver_action_start:default_action_start]
ordered(stop_action, ("ssp_close || return $?", "ss_drop_caches"),
        "locked Shadowsocks stop must preserve exact shutdown status")
ordered(restart_action, ("ssp_close || return $?", 'if [ "$ss_enable" = "1" ]; then ssp_start || return $?; fi',
                         "ss_drop_caches"),
        "locked Shadowsocks restart must stop before conditionally starting")
ordered(reserver_action, ("ss_read_backup_server", "ssp_close || return $?",
                          'ressp "$backup_server" || return $?', "ss_drop_caches"),
        "locked Shadowsocks reserver must preflight the replacement selector before stopping the primary proxy")
require('ss_lifecycle_lock_run "$1"' in script and
        "case $1 in" in script and
        "if ! ssp_close" not in script,
        "CLI dispatch must delegate mutations to the serialized lifecycle wrapper")

for name in ("v2ray", "xray", "ss-redir", "ssr-redir", "ss-local",
             "trojan", "ipt2socks", "srelay", "ssr-server",
             "chinadns-ng", "dns2tcp", "dnsproxy", "microsocks"):
    require(name in script, f"process inventory lost {name}")

require("kill -9" not in script and "pidof v2ray" not in script and
        "pidof ss-redir" not in script and "grep ss-monitor" not in script,
        "service shutdown must not signal stale PID snapshots")
procfs_scan = shell_function(helper, "ss_procfs_process_count")
pid_state = shell_function(helper, "ss_process_pid_state")
pid_count = shell_function(helper, "ss_process_pid_count")
pattern_state = shell_function(helper, "ss_process_pattern_state")
pattern_count = shell_function(helper, "ss_process_pattern_count")
require("ss_process_pid_state()" in helper and
        'ss_pid_output=$(pidof "$ss_process_name" 2>/dev/null)' in helper and
        'ss_validate_pid_list "$ss_pid_output" || return 2' in helper,
        "pidof must distinguish confirmed absence from lookup errors and malformed output")
require('ss_procfs_process_count name "$ss_process_name" >/dev/null' in pid_state and
        'ss_procfs_process_count name "$ss_count_process_name"' in pid_count and
        'ss_procfs_process_count pattern "$ss_process_pattern" >/dev/null' in pattern_state and
        'ss_procfs_process_count pattern "$ss_count_pattern"' in pattern_count,
        "status-1 process lookups must be confirmed by procfs inventory")
require('ss_proc_root=${SS_PROC_ROOT:-/proc}' in procfs_scan and
        'cat "$ss_proc_dir/stat"' in procfs_scan and
        r"tr '\000' '\n'" in procfs_scan and
        'grep -E -q -- "$ss_proc_query"' in procfs_scan and
        'ss_validate_pid_list "$ss_proc_post_output"' in procfs_scan,
        "procfs fallback must validate task records and recheck for newly started tasks")
require("ss_process_pattern_state()" in helper and
        'ss_pid_output=$(pgrep -f "$ss_process_pattern" 2>/dev/null)' in helper and
        "ss_named_processes_state()" in helper,
        "pgrep and aggregate process inventories must retain tri-state status")
cmdline_validator = shell_function(helper, "ss_cmdline_has_no_embedded_newline")
script_argv_match = shell_function(helper, "ss_script_argv_matches")
argv_match = shell_function(helper, "ss_process_argv_has_exact")
require('wc -l < "$ss_cmdline_file"' in cmdline_validator and
        '[ -s "$ss_cmdline_file" ]' in cmdline_validator and
        'NR == 1 { first_nonempty = (length($0) > 0) }' in cmdline_validator and
        r"if LC_ALL=C tr '\000' '\n'" in cmdline_validator and
        'case "$ss_cmdline_lf_count" in' in cmdline_validator and
        'return 1' in cmdline_validator and 'return 2' in cmdline_validator and
        'ss_cmdline_has_no_embedded_newline "$ss_script_dir/cmdline"' in script_argv_match and
        script_argv_match.index("ss_cmdline_has_no_embedded_newline") <
        script_argv_match.index("tr '\\000' '\\n'") and
        'ss_cmdline_has_no_embedded_newline "$ss_argv_dir/cmdline"' in argv_match and
        argv_match.index("ss_cmdline_has_no_embedded_newline") <
        argv_match.index("tr '\\000' '\\n'") and
        'grep -F -x -q -- "$ss_argv_token"' in argv_match,
        "exact script and role argv matching must reject embedded-LF ambiguity before NUL conversion")
require("Shadowsocks newline-containing argv cannot spoof monitor script identity: PASS" in test and
        "Shadowsocks newline-containing argv cannot spoof exact role argument: PASS" in test and
        "empty and all-NUL process cmdline remain UNKNOWN: PASS" in test,
        "regression suite must cover LF spoofing of exact script and role argv")
identity_count = shell_function(helper, "ss_process_identity_count")
identity_snapshot = shell_function(helper, "ss_process_identity_snapshot")
identity_matches = shell_function(helper, "ss_process_identity_matches")
require(identity_snapshot.count('ss_read_proc_identity "$ss_snapshot_pid"') >= 2 and
        identity_snapshot.index('ss_read_proc_identity "$ss_snapshot_pid"') <
        identity_snapshot.rindex('readlink "$ss_snapshot_dir/exe"') <
        identity_snapshot.rindex('ss_read_proc_identity "$ss_snapshot_pid"') and
        '[ "$SS_PROC_START_TIME" = "$ss_snapshot_start_before" ] || return 2' in identity_snapshot,
        "process snapshots must fence final executable/argv reads with matching start_time")
revalidate_call = 'ss_process_identity_matches "$ss_snapshot_mode" "$ss_snapshot_target" "$ss_snapshot_recheck_pid" "$ss_snapshot_recheck_start"'
require('ss_snapshot_candidates=' in identity_snapshot and
        'ss_snapshot_candidates="$ss_snapshot_candidates$ss_snapshot_pid $SS_PROC_START_TIME' in identity_snapshot and
        revalidate_call in identity_snapshot and
        identity_snapshot.index('done <<EOF_PROC_IDENTITY') <
        identity_snapshot.index(revalidate_call) <
        identity_snapshot.index('printf \'%s\' "$ss_snapshot_output"') and
        'UNKNOWN, never a successful partial snapshot' in identity_snapshot and
        "Shadowsocks full-scan snapshot rejects late PID reuse: PASS" in test,
        "process snapshots must revalidate every original PID generation before publishing")
require(identity_matches.count('ss_read_proc_identity "$ss_identity_pid"') == 2 and
        identity_matches.index('ss_read_proc_identity "$ss_identity_pid"') <
        identity_matches.index('readlink "$ss_identity_dir/exe"') <
        identity_matches.rindex('ss_read_proc_identity "$ss_identity_pid"') and
        '[ "$SS_PROC_START_TIME" = "$ss_identity_start_before" ] || return 2' in identity_matches,
        "stop-time identity must revalidate start_time after executable/argv reads")
require('ss_process_identity_snapshot named "$ss_count_target" "$ss_count_argument"' in identity_count and
        'case "$ss_count_status" in' in identity_count and
        "printf '0\\n'" in identity_count and
        '*) return 2 ;;' in identity_count,
        "watchdog counts must distinguish confirmed absence from UNKNOWN and support role-specific argv")
target_resolver = shell_function(monitor, "ss_monitor_process_target")
for token in ("/tmp/shadowsocksr.json", "/tmp/shadowsocksr_u.json",
              "/tmp/shadowsocksr_s.json", "/tmp/v2-redir.json",
              "/tmp/v2-ssr-reudp.json", "/tmp/v2-ssr-local.json",
              "/tmp/tj-redir.json", "/tmp/trojan-ssr-reudp.json",
              "/tmp/trojan-ssr-local.json", "ssr-local"):
    require(token in target_resolver, f"watchdog role target missing {token}")
monitor_count = shell_function(monitor, "ss_monitor_process_count")
require('ss_process_identity_count "$1" "$2"' in monitor_count and
        'Cannot verify $1 process inventory' in monitor_count and
        'automatic recovery skipped' in monitor_count,
        "watchdog must skip recovery when executable identity inventory is UNKNOWN")
require("ps -w | grep" not in monitor,
        "watchdog must not infer service health from ps command output")
for daemon in ("ssr-server", "dnsproxy", "dns2tcp", "chinadns-ng"):
    require(f"ss_monitor_process_count {daemon}" in monitor,
            f"watchdog executable-identity count missing for {daemon}")
for role in ("tcp", "udp", "main", "local"):
    require(f"ss_monitor_process_target {role}" in monitor,
            f"watchdog must resolve executable identity for {role}")
require("another service using the same executable" in test and
        "foreign same-comm process" in test and
        "malformed executable identity" in test and
        "Watchdog role process identity regression: PASS" in test,
        "watchdog regression must cover command-line decoys and UNKNOWN inventories")
stop_identity = shell_function(helper, "ss_stop_process_identity")
require(r"\$" + "{" not in helper,
        "new process identity helpers must retain live shell parameter expansion")
require("ss_process_identity_snapshot" in helper and
        "ss_process_identity_matches" in helper and
        "ss_read_proc_identity" in helper and
        "ss_named_executable_matches" in helper and
        "SS_PROC_START_TIME" in helper and
        'readlink "$ss_identity_dir/exe"' in helper and
        "killall -q" not in helper and "pkill -TERM -f" not in helper,
        "shutdown must bind signals to a verified executable and PID start_time, never process-name rematching")
ordered(stop_identity, [
    'ss_process_identity_snapshot "$ss_stop_mode" "$ss_stop_target"',
    'ss_process_identity_matches "$ss_stop_mode" "$ss_stop_target" "$ss_stop_pid" "$ss_stop_start"',
    'kill -TERM "$ss_stop_pid"',
    'ss_wait_identity_absent "$ss_stop_mode" "$ss_stop_target" 3',
    'ss_process_identity_matches "$ss_stop_mode" "$ss_stop_target" "$ss_stop_pid" "$ss_stop_start"',
    'kill -KILL "$ss_stop_pid"',
    'ss_wait_identity_absent "$ss_stop_mode" "$ss_stop_target" 1',
], "captured identity/TERM/wait/fresh identity/KILL/postcondition")
require('ss_stop_process_identity script "$1"' in shell_function(helper, "ss_stop_process_pattern") and
        '[ "$1" = /usr/bin/ss-monitor ] || return 2' in helper and
        'ss_script_argv1' in helper and 'ss_shell_executable_matches' in helper,
        "monitor teardown must verify the interpreter and exact script argv rather than a broad regex")
require("killall" not in test and "pkill" not in test,
        "process lifecycle regression must not retain unsafe name-wide signal mocks")
require('add_stop_proc_fixture 5116 dnsproxy /usr/bin/dnsproxy /usr/bin/dnsproxy exit_on_term 4000' in test and
        'add_stop_proc_fixture 5117 dns2tcp /usr/bin/dns2tcp /usr/bin/dns2tcp exit_on_term 4000' in test,
        "DNS proxy teardown tests must provide exact procfs executable identities for both backends")
require("unknown after TERM blocks KILL" in test and
        "incomplete executable identity blocks named stop" in test and
        "same-comm foreign executable blocks stop" in test and
        "deleted executable path blocks named stop" in test and
        "reuse_as_foreign" in test and
        "same-executable PID reuse remains an incomplete stop" in test and
        "unknown after monitor TERM blocks KILL" in test and
        "monitor path in argv[2] is ignored" in test,
        "regression must prove executable/PID identity, impostor rejection, PID-reuse safety and UNKNOWN fail-closed behavior")
require(helper.count('ss_wait_limit=$1') == 2 and
        helper.count('[ "$ss_wait_count" -lt "$ss_wait_limit" ]') == 3 and
        helper.count('sleep 1 || return 2') == 5 and
        'ss_wait_named_processes() {' in helper and
        'ss_named_processes_state "$@"' in helper and
        'ss_wait_process_pattern() {' in helper and
        'ss_process_pattern_state "$ss_process_pattern"' in helper and
        '[ "$ss_start_wait_count" -lt "$ss_start_wait_limit" ]' in helper and
        '[ "$ss_pattern_wait_count" -lt "$ss_pattern_wait_limit" ]' in helper and
        'ss_start_wait_limit' in helper and 'ss_pattern_wait_limit' in helper,
        "named, pattern and executable-identity waits must remain bounded and fail closed on sleep errors")
require("ss_process_pid_count()" in helper and
        "ss_wait_named_process_count()" in helper and
        "awk '{ count += NF } END { print count + 0 }'" in helper,
        "startup readiness must count validated PIDs and preserve UNKNOWN")

cgroup_setup = shell_function(script, "cgroups_init")
cgroup_attach = shell_function(script, "ss_cgroup_attach_worker")
require("SS_CGROUPS_ENABLED=unknown" in script and
        "SS_CGROUPS_READY=0" in script and
        'if ss_cgroups_enabled=$(nvram get ss_cgroups); then' in cgroup_setup and
        "SS_CGROUPS_ENABLED=1" in cgroup_setup and
        "SS_CGROUPS_READY=1" in cgroup_setup,
        "cgroup selection and setup completion must be checked and snapshotted before worker launch")
require('case "${SS_CGROUPS_ENABLED:-unknown}:${SS_CGROUPS_READY:-0}" in' in cgroup_attach and
        '0:*) return 0 ;;' in cgroup_attach and
        '1:1) ;;' in cgroup_attach and
        'ss_cgroup_write_value 0 "/sys/fs/cgroup/cpu/$NAME/tasks"' in cgroup_attach and
        'ss_cgroup_write_value 0 "/sys/fs/cgroup/memory/$NAME/tasks"' in cgroup_attach and
        'return "$status"' in cgroup_attach,
        "enabled cgroups must reject UNKNOWN/incomplete setup and propagate both task-file attachment errors")
require("CPU cgroup attachment failure blocks worker launch" in test and
        "memory cgroup attachment failure blocks worker launch" in test and
        "unknown cgroup enable state blocks worker launch" in test and
        "incomplete cgroup setup blocks worker launch" in test and
        "configured cgroup worker launch" in test and
        "main successful launch omitted CPU attachment" in test and
        "main successful launch omitted memory attachment" in test,
        "detached worker regression must cover cgroup failures and successful constrained launch")

main_run_start = script.index("run_bin() {")
main_run_end = script.index("\n\n# Keep filesystem operations", main_run_start)
main_run = script[main_run_start:main_run_end]
require('if [ "$1" = "--wait-for" ]' in main_run and
        'process_name="$2"' in main_run and
        'process_name="${1##*/}"' in main_run and
        'expected_count=$((process_count + 1))' in main_run and
        'ss_wait_named_process_count "$process_name" "$expected_count" 5' in main_run and
        'ss_cgroup_attach_worker' in main_run and
        main_run.index('ss_cgroup_attach_worker') < main_run.index('exec "$@"') and
        'nvram get ss_cgroups' not in main_run and
        'exec "$@"' in main_run,
        "main launcher must attach a worker to configured cgroups before exec and verify its process")

for label, start_token, end_token in (
    ("TCP", "start_redir_tcp() {", "\n\nstart_redir_udp() {"),
    ("UDP", "start_redir_udp() {", "\n\nstop_dns_proxy() {"),
    ("local SOCKS5", "start_local() {", "\n\nrules() {"),
):
    begin = script.index(start_token)
    section = script[begin:script.index(end_token, begin)]
    launch_lines = [line.strip() for line in section.splitlines()
                    if line.strip().startswith("run_bin ")]
    require(launch_lines and all("|| return $?" in line for line in launch_lines),
            f"{label} startup must propagate every readiness failure")

require('run_bin --wait-for ipt2socks lua /etc_ro/ss/gensocks.lua' in script,
        "Lua generator must be checked against its ipt2socks child")

monitor_cgroup_attach = shell_function(monitor, "ss_monitor_cgroup_attach_worker")
monitor_cgroup_run = shell_function(monitor, "run_bin")
require('if cgroups_enabled=$(nvram get ss_cgroups); then' in monitor_cgroup_run and
        'if ss_monitor_cgroup_attach_worker "$cgroups_enabled"; then' in monitor_cgroup_run and
        monitor_cgroup_run.index('if ss_monitor_cgroup_attach_worker "$cgroups_enabled"; then') <
        monitor_cgroup_run.index('exec "$@"') and
        'nvram get ss_cgroups' in monitor_cgroup_run,
        "watchcat replacement must check and snapshot its cgroup selector before forking the worker")
require('ss_monitor_cgroup_write_value 0 "/sys/fs/cgroup/cpu/$NAME/tasks"' in monitor_cgroup_attach and
        'ss_monitor_cgroup_write_value 0 "/sys/fs/cgroup/memory/$NAME/tasks"' in monitor_cgroup_attach and
        'ss_monitor_cgroup_read_value "$memory_limit_file"' in monitor_cgroup_attach and
        '[ -n "$limit_bytes" ]' in monitor_cgroup_attach and
        'export GOMEMLIMIT="$limit_bytes"' in monitor_cgroup_attach and
        'return "$status"' in monitor_cgroup_attach,
        "watchcat worker must fail closed on either cgroup assignment and memory limit readback error")
require("watchcat replacement refuses unreadable cgroup selector" in test and
        "watchcat CPU cgroup attachment failure blocks worker launch" in test and
        "watchcat memory cgroup attachment failure blocks worker launch" in test and
        "watchcat memory-limit read failure blocks worker launch" in test and
        "watchcat empty memory limit blocks worker launch" in test,
        "watchcat cgroup regression must cover selector, task writes and memory-limit failures")

monitor_run_start = monitor.index("run_bin() {")
monitor_run_end = monitor.index("\n\nstop_dns_proxy() {", monitor_run_start)
monitor_run = monitor[monitor_run_start:monitor_run_end]
require('ss_process_pid_count "$process_name"' in monitor_run and
        'ss_wait_named_process_count "$process_name" "$expected_count" 5' in monitor_run and
        'ss_monitor_cgroup_attach_worker "$cgroups_enabled"' in monitor_run and
        'exec "$@"' in monitor_run and
        'if run_bin /usr/bin/ssr-server' in monitor and
        'if run_bin "/usr/bin/$bin"' in monitor,
        "watchcat replacement launches must verify new child readiness")

require("run_bin child exits before readiness" in test and
        "run_bin unknown process inventory" in test and
        "pre-existing sibling" in test and
        "gensocks.lua starts ipt2socks" in test and
        "Shadowsocks watchcat restart cgroup regression: PASS" in test and
        "watchcat DNS proxy CPU cgroup failure blocks launch" in test and
        "watchcat ChinaDNS-ng memory cgroup failure blocks launch" in test,
        "readiness regression must cover immediate exit, UNKNOWN, siblings, Lua child and watchdog restarts")

require('ss_find_executable() {/,/^}/p' in start_status_test and
        "command -v" not in helper and
        'command() { return 127; }' in test and
        "procfs fallback without command builtin" in test and
        "process identity snapshot required command builtin" in test and
        "dnsproxy config preflight required command builtin" in test and
        "ChinaDNS-ng launch required optional command builtin" in test,
        "procfs scans and DNS resolver launch paths must work without ash CONFIG_ASH_CMDCMD")
require("ss_process_pattern_count()" in helper and
        "ss_wait_process_pattern_count()" in helper and
        'pgrep -f "$ss_count_pattern"' in helper,
        "generic pattern startup readiness must validate and count pgrep PIDs")
require("ss_process_script_count()" in helper and
        'ss_process_identity_snapshot script "$ss_script_count_target"' in helper and
        'ss_process_script_count "$ss_process_pattern"' in helper,
        "ss-monitor startup and presence must use exact shell-script identity")

china_launch_start = script.index("ss_start_chinadns_daemon() {")
china_launch_end = script.index("\n\nstart_dns() {", china_launch_start)
china_launch = script[china_launch_start:china_launch_end]
require('ss_process_identity_count chinadns-ng' in china_launch and
        'ss_find_executable chinadns-ng' in china_launch and
        'command -v chinadns-ng' not in china_launch and
        'run_bin "$chinadns_bin" -b 0.0.0.0 -l 65353 -c "$china_dns"' in china_launch and
        'if [ -n "$local_chnlist_file" ]; then' in china_launch,
        "ChinaDNS-ng must validate config and process inventory before detached launch")
start_dns_start = script.index("start_dns() {")
china_fn_start = script.index("start_chinadns() {", start_dns_start)
china_fn_end = script.index('\n\tcase "$run_mode" in', china_fn_start)
china_fn = script[china_fn_start:china_fn_end]
ordered(china_fn, ['ss_chdns=$(nvram get ss_chdns)',
                   'ss_start_chinadns_daemon "$china_dns" "$local_chnlist_file"',
                   'ss_publish_and_restart_dnsmasq "/etc/storage/dnsmasq/dnsmasq.conf" "/user/sbin/dnsmasq" "$use_chinadns"',
                   'chinadnsng_enable_flag=1'],
        "publish ChinaDNS active state only after dnsmasq config and daemon readiness")
require(script.count('chinadnsng_enable_flag=1') == 1,
        "ChinaDNS active flag must only be set after the transaction succeeds")
require(script.count('if start_chinadns; then') == 2,
        "router and GFW start_dns branches must propagate ChinaDNS startup errors")

start_dns_end = script.index("\n}\n\n# Publish either a dnsmasq address configuration", start_dns_start) + 2
start_dns = script[start_dns_start:start_dns_end]
require('local dnsmasq_restart_done=0' in start_dns and
        'dnsmasq_restart_done=1' in china_fn and
        'if [ "$dnsmasq_restart_done" -eq 1 ]; then' in start_dns and
        start_dns.count('/sbin/restart_dhcpd') == 1,
        "router/GFW DNSMasq publication must not immediately restart the service twice")
require('[ -f "$PROCESS_STATE_DIR/chinadns-ng" ] || fail "ChinaDNS-ng child was not observed"' in test and
        '[ "$(wc -l < "$PROCESS_STATE_DIR/chinadns_launches")" -eq 1 ] || fail "ChinaDNS-ng was not launched exactly once"' in test and
        "ChinaDNS-ng immediate child exit" in test and
        "ChinaDNS-ng UNKNOWN startup inventory" in test and
        "ChinaDNS-ng duplicate startup is idempotent" in test and
        "ChinaDNS-ng rejects empty upstream" in test,
        "ChinaDNS-ng tests must cover observed detached readiness, duplicate, child-exit and fail-closed errors")

dnsmasq_tx_start = script.index("ss_publish_and_restart_dnsmasq() {")
dnsmasq_tx_end = script.index("\n\nstart_dns() {", dnsmasq_tx_start)
dnsmasq_tx = script[dnsmasq_tx_start:dnsmasq_tx_end]
restart_helper_start = script.index("ss_restart_dhcpd() {")
restart_helper_end = script.index("\n}", restart_helper_start) + 2
restart_helper = script[restart_helper_start:restart_helper_end]
require("ss_restart_dhcpd() {" in restart_helper and
        "/sbin/restart_dhcpd 9>&-" in restart_helper and
        restart_helper.count("/sbin/restart_dhcpd") == 1 and
        "ss_restart_dhcpd" in dnsmasq_tx and
        "ss_stop_named_processes dnsmasq" not in dnsmasq_tx and
        "ss_start_dnsmasq_daemon" not in script and
        "run_bin" not in dnsmasq_tx and "cgroup" not in dnsmasq_tx,
        "DNSMasq lifecycle must be delegated to the RC service entry point without leaking the Shadowsocks lock FD")
ordered(dnsmasq_tx, [
    'cp -p "$config_file" "$tmp_file"',
    '"$dnsmasq_bin" --test -C "$tmp_file"',
    'mv -f "$tmp_file" "$config_file"',
    'ss_restart_dhcpd',
    'mv -f "$backup_file" "$config_file"',
    'ss_restart_dhcpd',
], "dnsmasq staging, validation, publication, RC lifecycle restart and rollback")
require('case "$dnsmasq_profile" in 0|1|2)' in dnsmasq_tx and
        'elif [ "$dnsmasq_profile" = "2" ]; then' in dnsmasq_tx and
        'ss_dnsmasq_remove_exact_directive "$tmp_file" \'conf-dir=/etc/storage/dnsmasq-ss.d\'' in dnsmasq_tx and
        'ss_dnsmasq_remove_exact_directive "$tmp_file" \'conf-dir=/etc/storage/dnsmasq.oversea/\'' in dnsmasq_tx and
        'if [ "$dnsmasq_profile" != "2" ]; then' in dnsmasq_tx and
        'ss_dnsmasq_remove_exact_directive "$tmp_file" \'no-resolv\'' in dnsmasq_tx and
        'ss_dnsmasq_remove_exact_directive "$tmp_file" \'server=127.0.0.1\'' in dnsmasq_tx and
        'ss_dnsmasq_remove_exact_directive "$tmp_file" \'server=127.0.0.1#65353\'' in dnsmasq_tx and
        "'/no-resolv/d'" not in dnsmasq_tx and
        "'/server=127.0.0.1/d'" not in dnsmasq_tx and
        "'/min-cache-ttl/d'" not in dnsmasq_tx and
        "'/dns-forward-max/d'" not in dnsmasq_tx and
        "'/^[[:space:]]*min-cache-ttl=.*$/d'" in dnsmasq_tx and
        "'/^[[:space:]]*dns-forward-max=.*$/d'" in dnsmasq_tx,
        "ChinaDNS/cache staging must remove only exact owned directives and exact option keys")
require("SmartDNS loopback port 5353" in test and
        "SmartDNS loopback port 6053" in test and
        "domain-scoped server rule" in test and
        "similarly named cache option" in test and
        "similarly named forward option" in test,
        "ChinaDNS staging regression must preserve SmartDNS and unrelated near-match configuration")
require('ss_publish_and_restart_dnsmasq "/etc/storage/dnsmasq/dnsmasq.conf" "/user/sbin/dnsmasq" "$use_chinadns"' in script and
        'return "$dns_status"' in script,
        "ChinaDNS setup must propagate dnsmasq configuration/restart errors")
require("dnsmasq atomic config and restart" in test and
        "invalid dnsmasq staged config rejected" in test and
        "dnsmasq stop failure preserves live config" in test and
        "dnsmasq restart failure preserves original status" in test and
        "dnsmasq rollback did not restart old service" in test and
        "DNSMASQ_RESTART_CALLS" in test and
        "Shadowsocks DNSMasq profile-2 atomic publication regression: PASS" in start_status_test,
        "dnsmasq regression must cover RC service restart, validation failure and rollback")


require('if ss_pid_output=$(pidof "$ss_process_name" 2>/dev/null); then' in helper and
        'if ss_count_pid_output=$(pidof "$ss_count_process_name" 2>/dev/null); then' in helper and
        'if ss_pid_output=$(pgrep -f "$ss_process_pattern" 2>/dev/null); then' in helper and
        'if ss_pattern_pid_output=$(pgrep -f "$ss_count_pattern" 2>/dev/null); then' in helper,
        "pidof/pgrep exit statuses must be captured conditionally under caller errexit")
require("ABSENT pidof count was" in test and "ABSENT pgrep count was" in test and
        "pidof procfs fallback without command builtin" in test and
        "procfs pidof fallback count was" in test and
        "pgrep procfs fallback without command builtin" in test and
        "procfs pgrep fallback count was" in test and
        "pidof incomplete scan with malformed procfs is UNKNOWN" in test and
        "pgrep incomplete scan with malformed procfs is UNKNOWN" in test and
        "Lua-generated ipt2socks readiness" in test,
        "host regression must cover absent, incomplete-inventory fallback and detached-child startup")


watch_start = script[script.index("start_watchcat() {"):script.index("\n\nauto_update() {")]
require('ss_process_pattern_count "/usr/bin/ss-monitor"' in watch_start and
        'ss_launch_watchcat "$server_count"' in watch_start and
        'ss_wait_process_pattern_count "/usr/bin/ss-monitor" "$watchcat_expected_count" 5' in watch_start and
        'return "$watchcat_status"' in watch_start,
        "watchcat startup must fail closed and verify detached monitor readiness")

require("watchcat readiness timeout" in test and
        "watchcat scheduling failure" in test and
        "watchcat UNKNOWN preflight" in test and
        "already-running monitor" in test,
        "watchcat host regression must cover readiness, failure, UNKNOWN and duplicate cases")

require("config PGREP\n\tbool \"pgrep\"\n\tdefault y" in busybox_config and
        "config PKILL\n\tbool \"pkill\"\n\tdefault y" in busybox_config and
        busybox_pgrep.count("Match against entire command line") >= 2,
        "target BusyBox must include full-command-line pgrep/pkill")

close = script[script.index("ssp_close() {"):script.index("\n\n\nclear_iptable() {")]
ordered(close, ["if kill_process; then", "command_status=$?",
                 'return "$command_status"', "rm -rf /tmp/cdn",
                 'if "$SS_RULES" -f; then', "if cgroups_cleanup; then",
                 'log "Shadowsocks cgroup cleanup failed',
                 "if clear_iptable; then",
                 'log "Shadowsocks INPUT firewall cleanup failed',
                 "if ss_restart_dhcpd; then", 'return "$close_status"'],
        "preserve firewall/cgroup state until processes stop and propagate cgroup/firewall/DNSMasq cleanup errors")
restart_dhcpd = shell_function(script, "ss_restart_dhcpd")
run_detect = shell_function(script, "ss_run_detect")
require('/sbin/restart_dhcpd 9>&-' in restart_dhcpd and
        '/usr/bin/detect.sh' in run_detect and
        'DNSMasq service restart after Shadowsocks shutdown failed' in close and
        'PPPoE-MWAN reconciliation after Shadowsocks shutdown failed' in close,
        "shutdown must propagate DNSMasq and PPPoE-MWAN failures and close inherited lock FDs for the daemon restart")
require("Run exact DNSMasq directive cleanup regression" in workflow, "workflow must run exact directive regression")
require("exit_on_term" in test and "exit_on_kill" in test and
        "never_exit" in test and "Shadowsocks process lifecycle regression: PASS" in test,
        "host regression must cover graceful, forced and failed shutdown")
for path in ("trunk/user/shadowsocks/scripts/shadowsocks.sh",
             "trunk/user/shadowsocks/scripts/ss-monitor",
             "trunk/user/shadowsocks/scripts/shadowsocks_process_lifecycle.sh",
             "trunk/user/shadowsocks/tests/process_lifecycle.sh",
             "trunk/user/shadowsocks/tests/start_status.sh",
             "trunk/user/shadowsocks/scripts/ss-rules",
             "trunk/user/shadowsocks/scripts/dnsmasq_config_lifecycle.sh",
             "trunk/user/shadowsocks/tests/dnsmasq_config_cleanup.sh",
             "trunk/user/shadowsocks/Makefile",
             "trunk/user/busybox/busybox-1.24.x/procps/Config.src",
             "trunk/user/busybox/busybox-1.24.x/procps/pgrep.c",
             "scripts/check_shadowsocks_lifecycle.py",
             ".github/workflows/shadowsocks-lifecycle.yml"):
    require(path in workflow, f"workflow path filter missing {path}")


rules_start = script.index("rules() {")
rules_end = script.index("\n\ncase $1 in", rules_start)
rules = script[rules_start:rules_end]
require(
    'if start_rules; then' in rules and 'status=$?' in rules
    and 'return "$status"' in rules,
    "rules() must preserve the original ss-rules exit status",
)

rules_script = read("trunk/user/shadowsocks/scripts/ss-rules")
flush_case_start = rules_script.index("\n\t\tf)\n")
flush_case_end = rules_script.index("\n\t\t\t;;", flush_case_start)
flush_case = rules_script[flush_case_start:flush_case_end]
require(
    "if flush_r; then" in flush_case and 'status=$?' in flush_case
    and 'exit "$status"' in flush_case,
    "ss-rules -f must preserve the exact flush_r failure status",
)
firewall_pipeline = rules_script[rules_script.index(
    "if flush_r && fw_rule && ipset_r && ac_rule && tp_rule && gen_include; then"
):]
require(
    'status=$?' in firewall_pipeline and 'exit "$status"' in firewall_pipeline
    and 'loger 3 "Start failed!"' in firewall_pipeline,
    "ss-rules startup pipeline must preserve the original failed stage status",
)
require(
    "Flush failed!" in start_status_test and
    "Shadowsocks firewall and cleanup status propagation regression: PASS" in start_status_test and
    "MOCK_FAIL_STAGE" in start_status_test,
    "host regression must cover exact -f and every firewall pipeline failure",
)

startup = script[script.index("ssp_record_start_failure() {"):script.index("ssp_close() {")]
startup_test = read("trunk/user/shadowsocks/tests/start_status.sh")
require("ss_dnsmasq_remove_exact_directive()" in startup_test and "FAIL_DNSMASQ_CLEANUP" in startup_test and
        "dnsmasq_remove:no-resolv" in startup_test, "shutdown test must cover DNSMasq cleanup failure propagation")
ordered(startup, [
    'SS_START_STATUS=0',
    'if rules; then',
    'if cgroups_init; then',
    'if start_redir_tcp; then',
    'if start_redir_udp; then',
    'if start_dns; then',
    'nvram get socks5_enable',
    'if start_local; then',
    'if start_watchcat; then',
    'if ENABLE_SERVER=$(nvram get global_server); then',
    'nvram set check_mode=0',
    'if ssp_run_pppoe_detect; then',
], "required startup-stage status aggregation")
require('if [ "$SS_START_STATUS" -eq 0 ]; then' in startup and
        'SS_START_STATUS="$status"' in startup and
        'Optional Shadowsocks update scheduling failed' in startup,
        "startup must preserve the first required error and keep cron scheduling best-effort")
require('[ -n "$local_server" ] && [ "$local_server" != "nil" ]' in startup and
        'if [ "$GLOBAL_SERVER" != "nil" ]; then' in startup,
        "disabled local-only/global server paths must not become false startup-stage failures")
local_cgroup_fallback = startup.index('if [ "$cgroups_init_attempted" -eq 0 ]; then')
local_start = startup.index("if start_local; then")
require(local_cgroup_fallback < local_start and
        startup.rfind("if cgroups_init; then", 0, local_start) > local_cgroup_fallback and
        "local-only rollback start" in startup_test and
        "called cgroups_enabled_probe" in startup_test[startup_test.index("healthy local-only rollback start"):startup_test.index("local-only rollback preserves required-stage failure")],
        "local-only startup must initialize cgroups before launching its local SOCKS worker")
backup_start = script[script.index("ressp() {"):script.index("\n\ncase $1 in", script.index("ressp() {"))]
backup_local_cgroup_fallback = backup_start.index('if [ "$cgroups_init_attempted" -eq 0 ]; then')
backup_local_start = backup_start.index("if start_local; then")
require(backup_local_cgroup_fallback < backup_local_start and
        backup_start.rfind("if cgroups_init; then", 0, backup_local_start) > backup_local_cgroup_fallback and
        "backup global failure still prepares local cgroups" in startup_test and
        "backup_cgroup_line" in startup_test,
        "backup local SOCKS startup must initialize cgroups when the global firewall stage failed")
require(startup.rfind('[ "$SS_START_STATUS" -ne 0 ] && return "$SS_START_STATUS"') >
        startup.index('if ssp_run_pppoe_detect; then'),
        "return the first required failure after WAN reconciliation")
require(locked_action.count("ssp_start || return $?") == 2,
        "serialized start/restart actions must preserve ssp_start status before cache dropping")
require("FAIL_TCP=31" in startup_test and "FAIL_UDP=32" in startup_test and
        "FAIL_CGROUP_MKDIR=30" in startup_test and
        "FAIL_CGROUP_CPU_WRITE=38" in startup_test and
        "FAIL_CGROUP_MEM_WRITE=39" in startup_test and
        "FAIL_CGROUP_READ=40" in startup_test and "FAIL_DNS=35" in startup_test and
        "FAIL_LOCAL=36" in startup_test and "FAIL_WATCHCAT=37" in startup_test and
        "FAIL_RULES=12" in startup_test and "FAIL_NVRAM_SET=41" in startup_test and
        "FAIL_DETECT=42" in startup_test and "FAIL_AUTO_UPDATE=55" in startup_test and
        "Shadowsocks startup/shutdown status regression: PASS" in startup_test,
        "startup status regression must cover required failures and disabled semantics")
backup_selector = shell_function(script, "ss_read_backup_server")
require('nvram get_checked backup_server' in backup_selector and
        'case "$ss_backup_server" in' in backup_selector and
        "Backup server is not configured; refusing backup start" in backup_selector and
        'BACKUP_SERVER=$1' in backup_start and
        'BACKUP_SERVER=$(ss_read_backup_server)' in backup_start and
        'GLOBAL_SERVER=$BACKUP_SERVER' in backup_start and
        'if rules; then' in backup_start and
        'if start_redir_tcp; then' in backup_start and
        'if start_redir_udp; then' in backup_start and
        'if start_dns; then' in backup_start and
        'nvram get socks5_enable' in backup_start and
        'if start_watchcat; then' in backup_start and
        'Optional backup Shadowsocks update scheduling failed' in backup_start and
        '备用服务器启动成功！' in backup_start and
        '[ "$SS_START_STATUS" -ne 0 ] && return "$SS_START_STATUS"' in backup_start and
        'start_redir $BACKUP_SERVER' not in backup_start and
        'start_rules $BACKUP_SERVER' not in backup_start,
        "backup startup must use the selected node, real proxy stages and checked failure status")
require('ss_read_backup_server' in locked_action and
        'ressp "$backup_server" || return $?' in locked_action and
        'Backup server is not configured; refusing backup start' in backup_selector and
        'FAIL_BACKUP_READ=74' in startup_test and
        'backup TCP start failure' in startup_test and
        'backup UDP start failure' in startup_test and
        'rules_for:backup-node:backup-node' in startup_test,
        "backup regression must cover invalid config, error propagation, dependency gates and node identity")

print("Shadowsocks backup-server startup status source contract: PASS")
print("Shadowsocks required-stage startup status source contract: PASS")


dns_stop_start = script.index("stop_dns_proxy() {")
dns_start_start = script.index("start_dns_proxy() {", dns_stop_start)
dns_start_end = script.index("\n\nstart_dns() {", dns_start_start)
dns_stop = script[dns_stop_start:dns_start_start]
dns_start = script[dns_start_start:dns_start_end]
require("ss_stop_named_processes dns2tcp dnsproxy" in dns_stop,
        "DNS proxy teardown must use fail-closed process inventory")
ordered(dns_start, [
    'if [ "$dns_process" = "dns2tcp" ]; then',
    'run_bin "$dns_process_executable" -L"127.0.0.1#5353" -R"$dns_upstream"',
    'else',
    'run_bin "$dns_process_executable" -d -p 5353 -R "$dns_upstream"',
    'ss_stop_named_processes "$dns_process"',
    'return "$launch_status"',
], "DNS proxy cgroup-aware startup readiness and rollback")
require('run_bin "$dns_process_executable" -L"127.0.0.1#5353" -R"$dns_upstream"' in dns_start and
        'run_bin "$dns_process_executable" -d -p 5353 -R "$dns_upstream"' in dns_start and
        'ss_cgroup_attach_worker' in shell_function(script, "run_bin"),
        "DNS proxy workers must use the shared cgroup-enforcing launcher")

require('if stop_dns_proxy; then' in script and
        'if start_dns_proxy; then' in script,
        "router/GFW DNS startup must propagate cleanup and launch failures")
named_wait_start = helper.index("ss_wait_named_process_started() {")
named_wait_end = helper.index("\n\nss_process_pattern_state()", named_wait_start)
named_wait = helper[named_wait_start:named_wait_end]
pid_count_start = helper.index("ss_process_pid_count() {")
pid_count_end = helper.index("\n\n# Wait for a newly launched process instance", pid_count_start)
pid_count = helper[pid_count_start:pid_count_end]
require('ss_wait_named_process_count "$1" 1 "$2"' in named_wait and
        'if ss_count_pid_output=$(pidof "$ss_count_process_name"' in pid_count and
        'case "$ss_count_pid_status" in' in pid_count and
        '[ -z "$ss_count_pid_output" ] || return 2' in pid_count and
        '*) return 2 ;;' in pid_count,
        "DNS readiness must delegate to bounded count wait and distinguish ABSENT from UNKNOWN")
require("DNS proxy child launch failure" in read("trunk/user/shadowsocks/tests/process_lifecycle.sh") and
        "DNS proxy unknown startup inventory" in read("trunk/user/shadowsocks/tests/process_lifecycle.sh"),
        "DNS readiness regression must cover child exit and unknown inventory")
print("Shadowsocks DNS proxy readiness source contract: PASS")
print("Shadowsocks process lifecycle source contract: PASS")


adblock_start = script.index("ss_publish_adblock_config() {")
adblock_end = script.index("\nstart_AD() {", adblock_start)
adblock_helper = script[adblock_start:adblock_end]
dnsmasq_publisher = shell_function(script, "ss_publish_and_restart_dnsmasq")
adblock_action_start = script.index("start_AD() {", adblock_end)
adblock_action_end = script.index("\n\n# ========== 启动 Socks5 代理", adblock_action_start)
adblock_action = script[adblock_action_start:adblock_action_end]
require('ss_create_private_stage_dir "$config_dir" shadowsocks-dnsmasq-publish' in dnsmasq_publisher and
        'tmp_file="$stage_dir/config.new"' in dnsmasq_publisher and
        'backup_file="$stage_dir/config.previous"' in dnsmasq_publisher and
        "ss_cleanup_private_stage_dir" in dnsmasq_publisher,
        "DNSMasq publisher must stage new and rollback files in one private sibling directory")
require('ss_create_private_stage_dir "$ss_adblock_output_dir" shadowsocks-adblock' in adblock_helper and
        "chmod 644" in adblock_helper and
        'mv -f "$ss_adblock_tmp" "$ss_adblock_output"' in adblock_helper and
        "mktemp" not in adblock_helper,
        "Adblock publication must use private same-directory atomic replacement")
require("'^[[:space:]]*address='" in adblock_helper and
        "'^[|][|][A-Za-z0-9][A-Za-z0-9.-]*\\^$'" in adblock_helper,
        "adblock parser must distinguish dnsmasq configs from simple domain rules")
require("check =" not in adblock_action and "grep -wq" not in adblock_action,
        "adblock detection must not use a command as a shell assignment")
ordered(adblock_action, ["ss_create_private_stage_dir /tmp shadowsocks-adblock-download",
                         "curl -fsS", "ss_publish_adblock_config",
                         "ss_cleanup_private_stage_dir", "去广告文件下载并发布成功"],
        "private Adblock download order")
require("address=/ads.example.com/0.0.0.0" in adblock_test and
        "unsupported-only Adblock input" in adblock_test and
        "last known-good" in adblock_test and
        "disabled BusyBox mktemp applet must not be called" in adblock_test and
        "private adblock staging directory leaked" in adblock_test,
        "Adblock regression must cover conversion, applet absence, cleanup and last-good preservation")
print("Shadowsocks adblock configuration source contract: PASS")


require("'^[[:space:]]*(#|address=|$)'" in adblock_helper,
        "downloaded dnsmasq configs must whitelist comments and address rules")
require("dhcp-script=/tmp/attacker.sh" in adblock_test and
        "conf-file=/tmp/attacker.conf" in adblock_test,
        "adblock regression must reject arbitrary dnsmasq directive injection")
print("Downloaded dnsmasq directive whitelist contract: PASS")

startup_services = c_function(services_source, "start_services_once(int is_ap_mode, int *fatal_rollback_status,")
ss_start_guard = startup_services.index("#if defined(APP_SHADOWSOCKS)")
ss_start_end = startup_services.index("#endif", ss_start_guard)
ss_start_block = startup_services[ss_start_guard:ss_start_end]
ss_start_block_compact = " ".join(ss_start_block.split())
ss_start_block_compact = "".join(ss_start_block.split())
require("int shadowsocks_start_status, shadowsocks_start_errno;" in ss_start_block and
        "if (protected_listeners_boot_start_allowed)" in ss_start_block and
        "shadowsocks_start_status = start_ss_for_firmware_restore();" in ss_start_block and
        "shadowsocks_start_status = stop_ss();" not in ss_start_block and
        "Shadowsocks startup skipped: pre-service firewall listener containment completed" in ss_start_block and
        "Shadowsocks boot startup/containment failed (status=%d)" in ss_start_block and
        "errno=0;shadowsocks_start_status=start_ss_for_firmware_restore();shadowsocks_start_errno=errno;" in ss_start_block_compact and
        "shadowsocks_start_status=0;shadowsocks_start_errno=0;" in ss_start_block_compact and
        "start_status=rc_service_start_status_with_errno(start_status,shadowsocks_start_status,shadowsocks_start_errno);" in ss_start_block_compact and
        "rc_first_service_start_status(start_status,shadowsocks_start_status)" not in ss_start_block_compact and
        startup_services.count("start_ss_for_firmware_restore()") == 1,
        "Shadowsocks startup must rely on pre-service containment and preserve its errno-aware start result")

protected_stop_start = services_source.index("services_protected_listener_boot_stop_functions[] = {")
protected_stop_end = services_source.index("\n};", protected_stop_start)
protected_stop_group = services_source[protected_stop_start:protected_stop_end]
boot_preflight = c_function(services_source, "services_prepare_boot_listener_policy(")
router_definition = rc_source[rc_source.rindex("init_router(void)"):]
init_router = c_function(router_definition, "init_router(void)")
preflight_call = init_router.index("services_prepare_boot_listener_policy(")
preflight_errno = init_router.index("boot_listener_containment_errno = errno;", preflight_call)
preflight_fatal = init_router.index("if (boot_listener_containment_status != 0)", preflight_call)
preflight_return = init_router.index("return INIT_ROUTER_RESULT_FATAL;", preflight_fatal)
service_start = init_router.index("start_services_once(", preflight_call)
require("#if defined(APP_SHADOWSOCKS)" in protected_stop_group and
        "stop_ss," in protected_stop_group and
        "services_protected_listener_boot_stop_functions" in boot_preflight and
        "firewall_startup_policy_stop_boot_listener_groups_if_denied(" in boot_preflight and
        preflight_call < preflight_errno < preflight_fatal < preflight_return < service_start,
        "Shadowsocks listener stop must be verified in the fatal pre-service firewall gate before startup")
print("Shadowsocks pre-service listener containment contract: PASS")

ss_tunnel_probe = c_function(services_source, "ss_tunnel_script_status(int *available)")
ss_tunnel_stop = c_function(services_source, "stop_ss_tunnel(void)")
ss_tunnel_start = c_function(services_source, "start_ss_tunnel_with_mode(int ss_tunnel_mode)")
ss_tunnel_restart = c_function(services_source, "restart_ss_tunnel(void)")
require('access("/usr/bin/ss-tunnel.sh", X_OK)' in ss_tunnel_probe and
        "errno == ENOENT" in ss_tunnel_probe and
        "errno = 0;" in ss_tunnel_probe and
        "return errno > 0 ? errno : EIO;" in ss_tunnel_probe,
        "legacy tunnel helper lookup must clear expected ENOENT while rejecting other inspection failures")
require("ss_tunnel_script_status(&available)" in ss_tunnel_stop and
        "if (!available)" in ss_tunnel_stop and
        'optional_daemon_presence("ss-tunnel", &scan_error)' in ss_tunnel_stop and
        "ss_tunnel_missing_helper_stop_status(presence, scan_error)" in ss_tunnel_stop and
        "legacy daemon cannot be stopped safely" in ss_tunnel_stop and
        "no legacy daemon is running" in ss_tunnel_stop and
        re.search(r'return\s+services_eval_script_action_status\(\s*"Shadowsocks tunnel"\s*,\s*"/usr/bin/ss-tunnel[.]sh"\s*,\s*"stop"\s*\)\s*;', ss_tunnel_stop) is not None,
        "missing legacy helper must not hide a running or unobservable ss-tunnel process")

ss_start_log = ss_tunnel_start.index("logmessage(")
ss_start_restore = ss_tunnel_start.index(
    "rc_service_lifecycle_restore_errno(status);", ss_start_log
)
ss_start_return = ss_tunnel_start.index("return status;", ss_start_restore)
require(ss_start_log < ss_start_restore < ss_start_return,
        "ss-tunnel start helper lookup errno must survive logging")

ss_stop_lookup_log = ss_tunnel_stop.index("logmessage(")
ss_stop_lookup_restore = ss_tunnel_stop.index(
    "rc_service_lifecycle_restore_errno(status);", ss_stop_lookup_log
)
ss_stop_lookup_return = ss_tunnel_stop.index(
    "return status;", ss_stop_lookup_restore
)
require(ss_stop_lookup_log < ss_stop_lookup_restore < ss_stop_lookup_return,
        "ss-tunnel stop helper lookup errno must survive logging")
ss_stop_missing_log = ss_tunnel_stop.index(
    "legacy daemon cannot be stopped safely"
)
ss_stop_missing_restore = ss_tunnel_stop.index(
    "rc_service_lifecycle_restore_errno(status);", ss_stop_missing_log
)
ss_stop_missing_return = ss_tunnel_stop.index(
    "return status;", ss_stop_missing_restore
)
require(ss_stop_missing_log < ss_stop_missing_restore < ss_stop_missing_return,
        "missing-helper unsafe-stop errno must survive logging")
require("if (ss_tunnel_mode != 1)" in ss_tunnel_start and
        "ss_tunnel_script_status(&available)" in ss_tunnel_start and
        "if (!available)" in ss_tunnel_start and
        re.search(r'return\s+services_eval_script_action_status\(\s*"Shadowsocks tunnel"\s*,\s*"/usr/bin/ss-tunnel[.]sh"\s*,\s*"start"\s*\)\s*;', ss_tunnel_start) is not None,
        "legacy tunnel restart must preserve its NVRAM gate and avoid launching an absent helper")
require("stop_ss_tunnel()" in ss_tunnel_restart and
        "start_ss_tunnel_with_mode(ss_tunnel_mode)" in ss_tunnel_restart,
        "legacy tunnel restart must preserve stop-before-start ordering")

ss_restart_config_log = ss_tunnel_restart.index(
    "Shadowsocks tunnel restart aborted because configuration is unavailable"
)
ss_restart_config_restore = ss_tunnel_restart.index(
    "rc_service_lifecycle_restore_errno(config_status);", ss_restart_config_log
)
ss_restart_config_return = ss_tunnel_restart.index(
    "return config_status;", ss_restart_config_restore
)
require(ss_restart_config_log < ss_restart_config_restore < ss_restart_config_return,
        "ss-tunnel restart configuration errno must survive logging")
ss_restart_stop_log = ss_tunnel_restart.index(
    "Shadowsocks tunnel restart aborted: previous daemon absence is unconfirmed"
)
ss_restart_stop_restore = ss_tunnel_restart.index(
    "rc_service_lifecycle_restore_errno(failure_errno);", ss_restart_stop_log
)
ss_restart_stop_return = ss_tunnel_restart.index(
    "return stop_status;", ss_restart_stop_restore
)
require(ss_restart_stop_log < ss_restart_stop_restore < ss_restart_stop_return,
        "ss-tunnel restart postcondition errno must survive logging")
print("Shadowsocks legacy tunnel helper availability contract: PASS")

ss_load_state = shell_function(script, "ss_load_runtime_state")
ss_load_enable = shell_function(script, "ss_load_enabled_selector")
ss_locked_action = shell_function(script, "ss_lifecycle_locked_action")
ss_lock_run = shell_function(script, "ss_lifecycle_lock_run")
ss_run_bin = shell_function(script, "run_bin")
ss_watchcat_launch = shell_function(script, "ss_launch_watchcat")
ss_dns_restart = shell_function(script, "ss_restart_dhcpd")
require('. /usr/bin/shadowsocks_lifecycle_lock.sh || exit 1' in script and
        "$(ROMFSINST) $(THISDIR)/scripts/ /usr/bin/" in makefile,
        "the Shadowsocks launcher must install and source its lifecycle lock helper")
require("nvram get pppoemwan_enable" in ss_load_state and
        "nvram get http_username" in ss_load_state and
        "nvram get ss_run_mode" in ss_load_state and
        "nvram get lan_con" in ss_load_state and
        "nvram get global_server" in ss_load_state and
        "nvram get pppoemwan_enable" not in script[:script.index("ss_load_runtime_state() {")],
        "mutable Shadowsocks runtime selectors must be snapshotted after lock acquisition")
require("nvram get_checked ss_enable" in ss_load_enable and "''|0|1" in ss_load_enable and
        "return 22" in ss_load_enable,
        "Shadowsocks start/restart must fail closed on unreadable or malformed enable state")
ordered(ss_locked_action, ["ss_load_enabled_selector", "ss_load_runtime_state", 'case "$ss_action" in',
                           "restart)", "ssp_close || return $?", 'if [ "$ss_enable" = "1" ]; then',
                           "ssp_start || return $?", "ss_drop_caches"],
        "locked Shadowsocks restart order")
require("ss_lifecycle_lock_prepare" in ss_lock_run and "ss_lifecycle_lock_execute" in ss_lock_run and
        "ss_lifecycle_locked_action" in ss_lock_run and
        "start|start-for-firmware-restore|stop|restart|reserver" in ss_lock_run,
        "all mutating Shadowsocks actions must share one bounded lifecycle lock")
require("9>&-" in ss_run_bin and "9>&-" in ss_watchcat_launch and
        script.count(">/dev/null 2>&1 9>&- &") == 1 and "9>&-" in ss_dns_restart,
        "long-lived proxy, DNS and monitor children must not retain the lifecycle lock FD")
require("stat -c '%u %a %h'" in lock_helper and "flock -n 9" in lock_helper and
        "return 127" in lock_helper and "exec 9>>" in lock_helper and "rm -f" not in lock_helper,
        "the stable lock inode must be private, bounded and fail closed without flock")
require("lifecycle actions interleaved" in lock_test and "FD 9 leaked" in lock_test and
        "invalid enable selector was accepted" in lock_test and
        "restart stopped the service after selector read failure" in lock_test and
        "backup selector failure stopped or changed the primary proxy" in lock_test and
        "backup-switch stop failure" in lock_test,
        "Shadowsocks regression must cover contention, FD hygiene and selector failures")
require("trunk/user/shadowsocks/scripts/shadowsocks_lifecycle_lock.sh" in workflow and
        "trunk/user/shadowsocks/tests/lifecycle_lock.sh" in workflow and
        "sh trunk/user/shadowsocks/tests/lifecycle_lock.sh" in workflow,
        "push and pull-request workflow must run the lifecycle lock regression")

ss_start_c = c_function(services_source, "start_ss(void)")
ss_restore_start_c = c_function(services_source, "start_ss_for_firmware_restore(void)")
ss_restart_c = c_function(services_source, "restart_ss(void)")
ss_eval_action = c_function(
    services_source, "services_eval_script_action_status(const char *service_name,"
)
ss_restore_compact = "".join(ss_restore_start_c.split())
ss_eval_action_compact = "".join(ss_eval_action.split())
ss_start_compact = "".join(ss_start_c.split())
ss_restart_compact = "".join(ss_restart_c.split())
require('returnservices_eval_script_action_status("Shadowsocks","/usr/bin/shadowsocks.sh","start");' in ss_start_compact and
        'services_eval_script_action_status("Shadowsocks","/usr/bin/shadowsocks.sh","start-for-firmware-restore");' in ss_restore_compact and
        'eval("/usr/bin/shadowsocks.sh", "start-for-firmware-restore")' not in ss_restore_start_c and
        'eval("/usr/bin/shadowsocks.sh", "start-for-firmware-restore")' not in ss_eval_action and
        "eval(script_path,action)" in ss_eval_action_compact and
        "rc_service_eval_failure_errno(" in ss_eval_action_compact and
        "errno=failure_errno;" in ss_eval_action_compact and
        'returnservices_eval_script_action_status("Shadowsocks","/usr/bin/shadowsocks.sh","restart");' in ss_restart_compact and
        "stop_ss()" not in ss_restart_c and "start_ss_with_mode" not in ss_restart_c,
        "firmware-restore Shadowsocks start must normalize the lock-owning launcher result")
print("Shadowsocks lifecycle serialization and RC integration source contract: PASS")

cgroup_helpers = script[script.index("ss_cgroup_mkdir() {"):script.index("cgroups_cleanup() {")]
cgroup_init = cgroup_helpers[cgroup_helpers.index("cgroups_init() {"):]
cgroup_cleanup_move = shell_function(script, "ss_cgroup_cleanup_move_tasks")
cgroup_cleanup_remove = shell_function(script, "ss_cgroup_cleanup_remove_dir")
cgroup_cleanup = shell_function(script, "cgroups_cleanup")
require(
    "mkdir -p" in cgroup_helpers
    and "printf" in cgroup_helpers
    and 'cat "$1"' in cgroup_helpers
    and '[ -d "$1" ] || return 0' in cgroup_cleanup_move
    and 'task_list=$(cat "$1/tasks")' in cgroup_cleanup_move
    and 'while IFS= read -r task_pid' in cgroup_cleanup_move
    and 'ss_cgroup_write_value "$task_pid" "$2"' in cgroup_cleanup_move
    and 'cat "$1/tasks" > "$2"' not in cgroup_cleanup_move
    and '[ -d "$1" ] || return 0' in cgroup_cleanup_remove
    and 'rmdir "$1"' in cgroup_cleanup_remove,
    "cgroup cleanup must migrate one task ID per write and tolerate already-absent groups",
)
for operation in (
    "ss_cgroup_mkdir \"$cpu_dir\"",
    "ss_cgroup_mkdir \"$memory_dir\"",
    "ss_cgroup_write_value \"$cpu_limit\" \"$cpu_dir/cpu.shares\"",
    "ss_cgroup_write_value \"$mem_limit\" \"$memory_dir/memory.limit_in_bytes\"",
    "ss_cgroup_read_value \"$memory_dir/memory.limit_in_bytes\"",
):
    require(operation in cgroup_init, f"cgroups_init is missing {operation}")
require(cgroup_init.count("status=$?") >= 5,
        "cgroups_init must preserve mkdir/write/read child exit codes")
for marker in (
    "resource-limit directory creation failure",
    "CPU shares write failure",
    "memory limit write failure",
    "memory limit readback failure",
    "CPU cgroup task migration failure propagation",
    "memory cgroup directory removal failure propagation",
    "absent cgroup directories were not treated as an already-clean state",
    "cgroup task migration uses one PID per write: PASS",
    "cgroup task migration preserves first error and continues: PASS",
):
    require(marker in startup_test, f"cgroup regression is missing {marker}")
require(
    all(operation in cgroup_cleanup for operation in (
        'ss_cgroup_cleanup_move_tasks "$cpu_cgroup" "/sys/fs/cgroup/cpu/tasks"',
        'ss_cgroup_cleanup_remove_dir "$cpu_cgroup"',
        'ss_cgroup_cleanup_move_tasks "$memory_cgroup" "/sys/fs/cgroup/memory/tasks"',
        'ss_cgroup_cleanup_remove_dir "$memory_cgroup"',
    ))
    and cgroup_cleanup.count("command_status=$?") >= 4
    and 'return "$cleanup_status"' in cgroup_cleanup,
    "cgroups_cleanup must attempt all operations and preserve the first cleanup error",
)
print("Shadowsocks cgroup initialization status source contract: PASS")

dns_proxy_config = shell_function(script, "ss_dns_proxy_config_read")
dns_proxy_start = shell_function(script, "start_dns_proxy")
dns_proxy_restart = shell_function(script, "ss_restart_dns_proxy")
dns_start = shell_function(script, "start_dns")
require("nvram get pdnsd_enable" in dns_proxy_config and
        "nvram get tunnel_forward" in dns_proxy_config and
        'ss_find_executable "$dns_process"' in dns_proxy_config and
        'command -v "$dns_process"' not in dns_proxy_config and
        'case "$dnsserver" in' in dns_proxy_config and
        '*[[:space:]]*' in dns_proxy_config and
        "SS_DNS_PROXY_PROCESS=$dns_process" in dns_proxy_config and
        "SS_DNS_PROXY_EXECUTABLE=$dns_process_executable" in dns_proxy_config and
        "SS_DNS_PROXY_SERVER=$dnsserver" in dns_proxy_config and
        "nvram get" not in dns_proxy_start and
        'local dns_process_executable="$SS_DNS_PROXY_EXECUTABLE"' in dns_proxy_start and
        'run_bin "$dns_process_executable" -d -p 5353 -R "$dns_upstream"' in dns_proxy_start and
        "SS_DNS_PROXY_SERVER" in dns_proxy_start,
        "DNS proxy selector/upstream and executable path must be validated before service stop and reused for launch")
ordered(dns_proxy_restart, ("ss_dns_proxy_config_read", "stop_dns_proxy", "start_dns_proxy"),
        "DNS proxy preflight/stop/start order")
dns_start_lines = [line.strip() for line in dns_start.splitlines()]
require(dns_start.count("ss_restart_dns_proxy") == 2 and
        not any(line.startswith(("stop_dns_proxy", "start_dns_proxy",
                                 "if stop_dns_proxy", "if start_dns_proxy"))
                for line in dns_start_lines),
        "router and gfw modes must use the checked DNS proxy restart path")
for marker in ("DNS proxy selector read failure", "DNS upstream read failure",
               "empty DNS upstream", "unsupported DNS proxy selector",
               "whitespace-only DNS upstream", "whitespace within DNS upstream",
               "DNS proxy executable missing",
               "DNS proxy stop failure", "DNS proxy start failure",
               "Shadowsocks DNS proxy preflight regression: PASS"):
    require(marker in start_status_test, f"DNS proxy regression is missing {marker}")
require("ss_dns_proxy_config_read" in test and
        "ss_dns_proxy_config_read || fail" in test and
        "empty DNS upstream rejected before launch" in test and
        "unsupported DNS proxy backend rejected before launch" in test,
        "direct DNS process lifecycle tests must load a validated selector/upstream snapshot before launching")
print("Shadowsocks DNS proxy preflight source contract: PASS")
