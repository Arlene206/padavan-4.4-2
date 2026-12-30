#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
script_path = ROOT / "trunk/user/adguardhome/adguardhome.sh"
test_path = ROOT / "trunk/user/adguardhome/tests/adguardhome_config_security.sh"
identity_test_path = ROOT / "trunk/user/adguardhome/tests/adguardhome_process_identity.sh"
package_makefile_path = ROOT / "trunk/user/adguardhome/Makefile"
user_makefile_path = ROOT / "trunk/user/Makefile"
services_path = ROOT / "trunk/user/rc/src/services.c"
service_status_path = ROOT / "trunk/user/rc/src/service_start_status.h"
service_status_test_path = ROOT / "trunk/user/rc/src/tests/service_start_status.c"
rc_header_path = ROOT / "trunk/user/rc/src/rc.h"
rc_path = ROOT / "trunk/user/rc/src/rc.c"
workflow_path = ROOT / ".github/workflows/adguardhome-config-security.yml"
variables_path = ROOT / "trunk/user/httpd/src/variables.c"
web_ex_path = ROOT / "trunk/user/httpd/src/web_ex.c"
busybox_config_path = ROOT / "trunk/configs/boards/busybox.config"
busybox_flock_path = ROOT / "trunk/user/busybox/busybox-1.24.x/util-linux/flock.c"
kernel_addrtype_path = ROOT / "trunk/linux-4.4.x/net/netfilter/xt_addrtype.c"
kernel_netfilter_makefile_path = ROOT / "trunk/linux-4.4.x/net/netfilter/Makefile"
kernel_netfilter_kconfig_path = ROOT / "trunk/linux-4.4.x/net/netfilter/Kconfig"
user_addrtype_path = ROOT / "trunk/user/iptables/iptables-1.8.7/extensions/libxt_addrtype.c"
iptables_package_makefile_path = ROOT / "trunk/user/iptables/Makefile"

script = script_path.read_text()
test = test_path.read_text()
identity_test = identity_test_path.read_text()
package_makefile = package_makefile_path.read_text()
user_makefile = user_makefile_path.read_text()
services = services_path.read_text()
service_status = service_status_path.read_text()
service_status_test = service_status_test_path.read_text()
rc_header = rc_header_path.read_text()
rc = rc_path.read_text()
workflow = workflow_path.read_text()
variables = variables_path.read_text()
web_ex = web_ex_path.read_text()
busybox_config = busybox_config_path.read_text()
busybox_flock = busybox_flock_path.read_text()
kernel_addrtype = kernel_addrtype_path.read_text()
kernel_netfilter_makefile = kernel_netfilter_makefile_path.read_text()
kernel_netfilter_kconfig = kernel_netfilter_kconfig_path.read_text()
user_addrtype = user_addrtype_path.read_text()
iptables_package_makefile = iptables_package_makefile_path.read_text()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"AdGuardHome config security contract: FAIL: {message}")


def function_body(source: str, signature: str) -> str:
    start = source.find(signature)
    require(start >= 0, f"missing function {signature}")
    opening = source.find("{", start)
    require(opening >= 0, f"missing opening brace for {signature}")
    closing = source.find(chr(10) + "}", opening + 1)
    require(closing >= 0, f"missing closing brace for {signature}")
    return source[opening + 1:closing]


config = function_body(script, "getconfig(){")
workdir_prepare = function_body(script, "adg_prepare_workdir() {")
dns_update = function_body(script, "adg_update_dns_config() {")
change_dns = function_body(script, "change_dns() {")
del_dns = function_body(script, "del_dns() {")
redirect_mode_reader = function_body(script, "adg_read_redirect_mode() {")
redirect_mode_effective = function_body(script, "adg_effective_redirect_mode() {")
start = function_body(script, "start_adg(){")
restart_preflight = function_body(script, "adg_prepare_restart_start_config() {")
remove_redirect = function_body(script, "adg_remove_redirect_rule()" + chr(10) + "{")
set_redirect = function_body(script, "set_iptable()" + chr(10) + "{")
clear_redirect = function_body(script, "clear_iptable()" + chr(10) + "{")
process_state = function_body(script, "adg_process_state() {")
wait_stopped = function_body(script, "adg_wait_stopped() {")
wait_started = function_body(script, "adg_wait_started() {")
stop_daemon = function_body(script, "adg_stop_daemon() {")
stop = function_body(script, "stop_adg(){")
lock_path = function_body(script, "adg_lifecycle_lock_path() {")
lock_prepare = function_body(script, "adg_lifecycle_lock_prepare() {")
lock_execute = function_body(script, "adg_lifecycle_lock_execute() {")
enable_reader = function_body(script, "adg_read_enable_state() {")
locked_action = function_body(script, "adg_lifecycle_locked_action() {")
lock_run = function_body(script, "adg_lifecycle_lock_run() {")
require('while [ "$adg_remove_count" -lt 64 ]; do' in remove_redirect and
        'case "$adg_check_status" in' in remove_redirect and
        '"$adg_iptables" -t nat -C PREROUTING "$@"' in remove_redirect and
        '"$adg_iptables" -t nat -D PREROUTING "$@"' in remove_redirect and
        'return "$adg_check_status"' in remove_redirect,
        "redirect cleanup must bound duplicate deletion and distinguish absent rules from xtables errors")
require("adg_effective_redirect_mode || return $?" in set_redirect and
        "if ! clear_iptable; then" in set_redirect and
        'if [ "$adg_redirect_mode" = 2 ]; then' in set_redirect,
        "redirect setup must validate the selector before cleanup and honor the configured mode")
require("nvram get_checked adg_redirect" in redirect_mode_reader and
        'case "$adg_redirect_raw" in' in redirect_mode_reader and
        "''|0)" in redirect_mode_reader and '1|2)' in redirect_mode_reader and
        "return 22" in redirect_mode_reader and
        'return "$adg_redirect_status"' in redirect_mode_reader,
        "redirect selector reads must distinguish a missing legacy default, valid modes and backend/invalid-value errors")
require('if [ "${adg_start_redirect_snapshot:-0}" = 1 ]; then' in redirect_mode_effective and
        "adg_read_redirect_mode" in redirect_mode_effective,
        "direct redirect helpers must read checked NVRAM while startup uses one pinned mode snapshot")
require("-m addrtype --dst-type LOCAL" in set_redirect and
        "! -d 127.0.0.0/8" in set_redirect and
        "! -d ::1/128" in set_redirect and "! -d fe80::/10" in set_redirect,
        "IPv4/IPv6 redirects must follow local route state while excluding loopback/link-local")
require('command -v ip6tables' not in set_redirect and
        'ip6tables -t nat -L PREROUTING -n' in set_redirect and
        '127)' in set_redirect and '检查IPv6 DNS NAT表失败' in set_redirect and
        'command -v ip6tables' not in clear_redirect and
        'ip6tables -t nat -L PREROUTING -n' in clear_redirect and
        '127)' in clear_redirect and '检查IPv6 DNS NAT表失败' in clear_redirect,
        "direct IPv6 probing must work without ash command -v, skip only an absent applet and fail closed on other errors")
require('command() { return 127; }' in test and
        'IPv6 redirects were skipped without command builtin' in test and
        'ip6tables() { return 127; }' in test,
        "AdGuardHome IPv6 regression must cover no-command ash and a missing optional ip6tables applet")
require("ifconfig" not in set_redirect and "inet addr" not in set_redirect,
        "redirect setup must not snapshot current addresses into firewall rules")
require("adg_remove_redirect_rule iptables -p tcp" in clear_redirect and
        "adg_remove_redirect_rule iptables -p udp" in clear_redirect and
        "adg_remove_redirect_rule ip6tables -p tcp" in clear_redirect and
        "adg_remove_redirect_rule ip6tables -p udp" in clear_redirect,
        "redirect cleanup must cover TCP/UDP in both address families")
require("clear_iptable" in set_redirect and
        "IPv6 UDP DNS重定向失败" in set_redirect,
        "partial redirect publication must roll back both address families")

require('MODULE_ALIAS("ip6t_addrtype")' in kernel_addrtype and
        '#if IS_ENABLED(CONFIG_IP6_NF_IPTABLES)' in kernel_addrtype and
        "addrtype_mt6" in kernel_addrtype,
        "Linux 4.4 addrtype implementation must retain IPv6 matching")
require("config NETFILTER_XT_MATCH_ADDRTYPE" in kernel_netfilter_kconfig and
        "obj-$(CONFIG_NETFILTER_XT_MATCH_ADDRTYPE) += xt_addrtype.o" in kernel_netfilter_makefile,
        "kernel Kconfig/Makefile must build the addrtype match")
require("--dst-type" in user_addrtype and '"LOCAL"' in user_addrtype,
        "iptables userspace extension must expose LOCAL addrtype matching")
require("PKG_VERSION:=1.8.7" in iptables_package_makefile and
        "xtables-legacy-multi" in iptables_package_makefile,
        "ROMFS iptables package must install the legacy xtables command family")

board_kernel_configs = sorted((ROOT / "trunk/configs/boards").glob("*/kernel-4.4.x.config"))
require(bool(board_kernel_configs), "no per-board Linux 4.4 configs were found")
missing_addrtype = [
    str(path.relative_to(ROOT)) for path in board_kernel_configs
    if "CONFIG_NETFILTER_XT_MATCH_ADDRTYPE=y" not in path.read_text()
    or "CONFIG_IP6_NF_IPTABLES=y" not in path.read_text()
]
require(not missing_addrtype,
        "all board profiles must retain IPv4/IPv6 addrtype support: " + ", ".join(missing_addrtype))

require('adg_file="${ADG_CONFIG_FILE:-/etc/storage/adg.sh}"' in config,
        "testable config path must retain the production default")
require('if [ -L "$adg_file" ]; then' in config,
        "symlink config destinations must be rejected before writes")
require('if [ -e "$adg_file" ] && [ ! -f "$adg_file" ]; then' in config,
        "non-regular config destinations must be rejected")
require('id -u' in config and "stat -c '%u'" in config and
        'if [ "$adg_config_owner" != "$adg_config_uid" ]; then' in config and
        'foreign-owned secret configuration was accepted or modified' in test and
        'secret config owner validation rejects foreign writers: PASS' in test,
        "secret-bearing config must belong to the privileged launcher so a foreign owner cannot rewrite it")
require('stat -c \'%h\' "$adg_file"' in config and
        'if [ "$adg_config_links" != 1 ]; then' in config,
        "hardlinked secret-bearing config files must be rejected before chmod")
require('hardlinked config destination was accepted' in test,
        "config hardlink regression must cover the privileged writer")
stage_allocator = function_body(script, "adg_create_private_stage_dir() {")
require("# CONFIG_MKTEMP is not set" in busybox_config,
        "firmware BusyBox profile must continue to expose the missing mktemp applet")
require('[ -d "$adg_stage_parent" ] && [ ! -L "$adg_stage_parent" ]' in stage_allocator and
        'while [ "$adg_stage_attempt" -lt 16 ]' in stage_allocator and
        'adg_stage_candidate="$adg_stage_parent/.$adg_stage_prefix.$$.${adg_stage_attempt}"' in stage_allocator and
        '(umask 077; mkdir "$adg_stage_candidate") 2>/dev/null' in stage_allocator,
        "private stage allocator must use bounded exclusive mode-0700 mkdir retries")
require('adg_create_private_stage_dir "$adg_config_parent" "adg-config"' in config and
        'adg_tmp="$adg_config_stage_dir/config"' in config and
        'cat > "$adg_tmp" <<-' in config and 'umask 077' in config,
        "default config must use an exclusive private sibling directory for its staging file")
require('chmod 600 "$adg_tmp"' in config and 'mv -nT "$adg_tmp" "$adg_file"' in config and
        'if [ -e "$adg_tmp" ] || [ -L "$adg_tmp" ]; then' in config and
        'adg_config_published=1' in config and
        'if [ ! -s "$adg_file" ]; then' in config and
        'rmdir "$adg_config_stage_dir"' in config and 'mktemp' not in config,
        "default config must be private, atomically no-replace published, preserve concurrent winners and reject ambiguous empty configs")
require('mktemp() { return 127; }' in test and
        'AdGuardHome default config generation succeeds when BusyBox mktemp is unavailable: PASS' in test and
        'exclusive private mkdir allocator collision and mode policy: PASS' in test,
        "default config regression must run with mktemp unavailable and cover allocator collisions")
require('chmod 600 "$adg_file"' in config and 'chmod 755 "$adg_file"' not in config,
        "all existing and generated config files must be mode 0600")
require('rm -f "$adg_tmp"' in config and 'return 1' in config,
        "failed staging, chmod or rename must clean up and fail closed")
require('auth_pass: adguardhome' in config and 'private_key: ""' in config,
        "source contract must recognize secret-bearing config fields")
require("ADG_WORKDIR='/etc/storage/AdGuardHome'" in script and
        'adg_work_dir="$ADG_WORKDIR"' in workdir_prepare and
        '[ -L "$adg_work_dir" ]' in workdir_prepare and
        '[ ! -d "$adg_work_dir" ]' in workdir_prepare and
        'umask 077' in workdir_prepare and
        "stat -c '%u' \"$adg_work_dir\"" in workdir_prepare and
        'chmod 700 "$adg_work_dir"' in workdir_prepare and
        'return 1' in workdir_prepare,
        "AdGuardHome working directory must be persistent, launcher-owned, non-symlink and mode 0700")
restart_preflight = function_body(script, "adg_prepare_restart_start_config() {")
require('if ! getconfig; then' in start and 'adg_read_redirect_mode || {' in start and
        'adg_start_redirect_snapshot=1' in start and
        'adg_prepare_workdir' in start and
        'if [ "$adg_start_uses_restart_preflight" != 1 ] && ! adg_prepare_workdir; then' in start and
        'if ! set_iptable; then' in start and
        start.index('if ! getconfig; then') < start.index('adg_read_redirect_mode || {') <
        start.index('adg_start_redirect_snapshot=1') < start.index('if ! set_iptable; then') <
        start.index('if ! change_dns; then') < start.index('AdGuardHome -c "$adg_file"') and
        'if ! getconfig; then' in restart_preflight and
        'adg_read_redirect_mode' in restart_preflight and
        'adg_prepare_workdir' in restart_preflight,
        "direct start and restart must validate persistent data/config before firewall, resolver and daemon effects")
require('nvram get adg_redirect' not in script,
        "legacy unchecked redirect-selector reads must not remain in the launcher")
require('adg_create_private_stage_dir "$adg_dns_parent" "adg-dns-config"' in dns_update and
        'adg_dns_tmp="$adg_dns_stage_dir/new"' in dns_update and
        'adg_dns_backup="$adg_dns_stage_dir/previous"' in dns_update and
        'cp -p "$adg_dns_conf" "$adg_dns_tmp"' in dns_update and
        'cp -p "$adg_dns_conf" "$adg_dns_backup"' in dns_update and
        'mv -fT "$adg_dns_tmp" "$adg_dns_conf"' in dns_update and
        'if adg_restart_dhcpd; then' in dns_update and
        'mv -fT "$adg_dns_backup" "$adg_dns_conf"' in dns_update and
        'AdGuardHome dnsmasq resolver publication, status, rollback and raced symlink leaves: PASS' in test and
        'rmdir "$adg_dns_stage_dir"' in dns_update and
        'mktemp' not in dns_update and
        dns_update.index('mv -fT "$adg_dns_tmp" "$adg_dns_conf"') <
        dns_update.index('if adg_restart_dhcpd; then') <
        dns_update.index('mv -fT "$adg_dns_backup" "$adg_dns_conf"') and
        'AdGuardHome DNS resolver staging succeeds when BusyBox mktemp is unavailable: PASS' in test,
        "resolver transaction must use private sibling staging, verify reload, rollback and work without mktemp")
require("/^server=127\.0\.0\.1$/d" in dns_update and
        "/^server=127\.0\.0\.1[#[:space:]]/d" in dns_update and
        "/^server=127\.0\.0\.1/d" not in dns_update,
        "DNS resolver cleanup must match the complete 127.0.0.1 address, not adjacent loopback IPs")
require('adg_effective_redirect_mode || return $?' in change_dns and
        '[ "$adg_redirect_mode" = 1 ] || return 0' in change_dns and
        'adg_update_dns_config enable' in change_dns and 'return 1' in change_dns and
        'adg_update_dns_config disable' in del_dns,
        "change_dns must fail closed on selector errors and preserve resolver transaction status")
dns_failure = start.index('if ! change_dns; then')
require('if ! change_dns; then' in start and
        '保留DNS防火墙拦截规则' in start[dns_failure:] and
        'clear_iptable' not in start[dns_failure:start.index('fi', dns_failure)],
        "failed resolver setup must retain DNS interception when the resolver runtime may still use the candidate upstream")

require('if adg_process_state; then' in start and
        'adg_start_state=$?' in start and 'if [ "$adg_start_state" -ne 1 ]; then' in start and
        'if pidof AdGuardHome' not in start and
        start.index('if adg_process_state; then') < start.index('getconfig') <
        start.index('if ! set_iptable; then') < start.index('change_dns') <
        start.index('AdGuardHome -c "$adg_file"'),
        "duplicate start must require a validated process inventory before side effects")
process_identity = function_body(script, "adg_process_identity() {")
process_cmdline = function_body(script, "adg_process_cmdline_matches() {")
process_start_time = function_body(script, "adg_read_process_start_time() {")
process_snapshot = function_body(script, "adg_read_process_snapshot() {")
process_scan = function_body(script, "adg_process_scan_once() {")
require('pidof AdGuardHome' in process_state and 'adg_pidof_status' in process_state and
        'adg_process_scan_once "$adg_process_pid_candidates"' in process_state and
        process_state.count('adg_process_scan_once "$adg_process_pid_candidates"') == 2 and
        'adg_scan_candidate_ids=' in process_scan and
        'adg_scan_candidate_ids="$adg_scan_candidate_ids $adg_scan_pid:$adg_candidate_start"' in process_scan and
        'adg_process_ids="$adg_process_ids' not in process_scan and
        'adg_process_pids="$adg_process_pids' not in process_scan and
        'return 2' in process_scan and 'return 1' in process_scan and
        'return 0' in process_scan and
        '[ -d "$ADG_PROC_ROOT" ]' in process_scan and
        'ls -1 "$ADG_PROC_ROOT"' in process_scan and
        'field[20] !~ /^[0-9]+$/' in process_snapshot and
        'index($0, expected_pid " (") != 1' in process_snapshot and
        'comm is mutable via PR_SET_NAME' in process_scan and
        'adg_process_has_no_userspace_image "$adg_scan_state" "$adg_scan_flags"' in process_scan and
        'adg_process_identity "$adg_scan_pid" "$adg_scan_start"' in process_scan and
        'for adg_scan_identity in $adg_scan_candidate_ids; do' in process_scan and
        'adg_process_identity "$adg_scan_check_pid" "$adg_scan_check_start"' in process_scan and
        'adg_process_pids=$adg_scan_verified_pids' in process_scan and
        'AdGuardHome procfs full-scan PID-generation revalidation: PASS' in identity_test and
        'AdGuardHome UNKNOWN inventory never publishes partial or stale process snapshots: PASS' in identity_test and
        'adg_process_ids=' in process_state and
        process_state.index('adg_process_ids=') < process_state.index('if adg_pidof_output='),
        "AdGuardHome inventory must revalidate previously matched PIDs after the complete procfs walk")
require('if [ -n "${2:-}" ] && [ "$adg_identity_start" != "$2" ]; then' in process_identity,
        "AdGuardHome identity must reject PID replacement between procfs scan and executable/argv inspection")
identity_initial_stat = process_identity.index(
    'adg_read_process_start_time "$adg_identity_pid"'
)
identity_exe = process_identity.index("stat -c '%N'")
identity_recheck_exe = process_identity.rindex("stat -c '%N'")
identity_initial_cmdline = process_identity.index(
    'adg_process_cmdline_matches "$adg_identity_pid"'
)
identity_recheck_cmdline = process_identity.rindex(
    'adg_process_cmdline_matches "$adg_identity_pid"'
)
identity_recheck_stat = process_identity.rindex(
    'adg_read_process_start_time "$adg_identity_pid"'
)
identity_initial_uid = process_identity.index('stat -c %u "$adg_identity_dir"')
identity_recheck_uid = process_identity.rindex('stat -c %u "$adg_identity_dir"')
require('adg_read_process_snapshot "$1"' in process_start_time and
        'set -- $adg_stat_summary' in process_start_time and
        '[ "$#" -eq 3 ] || return 2' in process_start_time and
        '"$adg_stat_dir/stat"' in process_snapshot and
        'field[20] !~ /^[0-9]+$/' in process_snapshot and
        'field[20]' in process_snapshot and
        '[ -s "$adg_cmdline_dir/cmdline" ]' not in process_cmdline and
        process_identity.count('adg_read_process_start_time "$adg_identity_pid"') == 2 and
        process_identity.count("stat -c '%N'") == 2 and
        process_identity.count('stat -c %u "$adg_identity_dir"') == 2 and
        'adg_identity_expected_uid=$(id -u' in process_identity and
        '[ "$adg_identity_uid" = "$adg_identity_expected_uid" ]' in process_identity and
        '[ "$adg_identity_final_uid" = "$adg_identity_expected_uid" ]' in process_identity and
        process_identity.count('adg_process_cmdline_matches "$adg_identity_pid"') == 2 and
        identity_initial_stat < identity_initial_uid < identity_exe < identity_initial_cmdline <
        identity_recheck_exe < identity_recheck_cmdline < identity_recheck_stat < identity_recheck_uid and
        '[ "$adg_identity_recheck_start" = "$adg_identity_start" ]' in process_identity and
        "'$adg_identity_dir/exe' -> '$ADG_EXECUTABLE'" in process_identity and
        "'$ADG_EXECUTABLE (deleted)'" in process_identity and
        "'$ADG_EXECUTABLE'" in process_identity and
        '"$adg_cmdline_dir/cmdline"' in process_cmdline and
        'hexdump -v -e' in process_cmdline and
        '1/1 "%02x"' in process_cmdline and
        'adg_cmdline_executable=${ADG_EXECUTABLE##*/}' in process_cmdline and
        r"printf '%s\000-c\000%s\000-w\000%s\000-v\000'" in process_cmdline and
        'adg_expected_cmdline_dump=$(' in process_cmdline and
        '[ "$adg_cmdline_dump" = "$adg_expected_cmdline_dump" ]' in process_cmdline and
        'readlink' not in process_identity and 'readlink' not in process_cmdline,
        "AdGuardHome identity must bind BusyBox stat %N executable target, config/workdir argv and matching pre/post procfs start_time samples")
require('while [ "$adg_wait" -lt 5 ]; do' in wait_stopped and
        'adg_process_state' in wait_stopped and 'sleep 1' in wait_stopped and
        'return 2' in wait_stopped,
        "daemon wait must use bounded tri-state polling and propagate UNKNOWN")
require('adg_process_state' in stop_daemon and 'adg_wait_status' in stop_daemon and
        'adg_stop_process_ids="$adg_process_ids"' in stop_daemon and
        'adg_process_identity "$adg_stop_pid"' in stop_daemon and
        '[ "$adg_current_start" = "$adg_stop_start" ]' in stop_daemon and
        'kill -TERM "$adg_stop_pid"' in stop_daemon and
        'adg_kill_process_ids="$adg_process_ids"' in stop_daemon and
        'adg_process_identity "$adg_kill_pid"' in stop_daemon and
        '[ "$adg_current_start" = "$adg_kill_start" ]' in stop_daemon and
        'kill -9 "$adg_kill_pid"' in stop_daemon and
        stop_daemon.index('kill -TERM "$adg_stop_pid"') <
        stop_daemon.index('adg_wait_stopped') <
        stop_daemon.index('adg_kill_process_ids="$adg_process_ids"') <
        stop_daemon.index('kill -9 "$adg_kill_pid"') <
        stop_daemon.rindex('adg_wait_stopped') and
        'killall AdGuardHome' not in stop_daemon and
        'killall -9 AdGuardHome' not in stop_daemon,
        "daemon stop must revalidate PID/start_time before per-PID TERM/KILL and block escalation on UNKNOWN")
restore_traffic = function_body(script, "adg_restore_traffic_state() {")
stop_resolver_failure = stop.index('if ! del_dns; then')
stop_firewall_restore = stop.index('if ! set_iptable; then', stop_resolver_failure)
stop_preflight_mode = stop.index('if ! adg_read_redirect_mode; then')
stop_preflight_inventory = stop.index('if adg_process_state; then')
stop_preflight_gate = stop.index('case "$adg_stop_preflight_state" in')
stop_clear = stop.index('if ! clear_iptable; then')
stop_daemon_gate = stop.index('if ! adg_stop_daemon; then')
require('adg_read_redirect_mode' in stop and
        'adg_stop_redirect_mode=$adg_redirect_mode' in stop and
        'adg_process_state' in stop and '0|1) ;;' in stop and
        stop_preflight_mode < stop_preflight_inventory < stop_preflight_gate <
        stop_clear < stop_resolver_failure < stop_firewall_restore < stop_daemon_gate and
        'adg_restore_traffic_state "$adg_stop_redirect_mode"' in stop and
        'set_iptable' in restore_traffic and 'change_dns' in restore_traffic and
        'adg_start_redirect_snapshot=1' in restore_traffic and
        'adg_redirect_mode=$adg_restore_previous_mode' in restore_traffic and
        'adg_start_redirect_snapshot=$adg_restore_previous_snapshot' in restore_traffic and
        'rm -rf' not in stop and 'ADG_WORKDIR' not in stop,
        "stop must preflight a checked policy and tri-state process inventory, then restore the pinned resolver/firewall state if shutdown is unconfirmed")
require('pidof AdGuardHome' in process_state and
        'adg_process_state' in stop_daemon and 'adg_process_state' in wait_stopped and
        'kill -TERM "$adg_stop_pid"' in stop_daemon and
        'kill -9 "$adg_kill_pid"' in stop_daemon,
        "stop must re-enumerate and signal only validated live PID snapshots")
require('echo /tmp/.adguardhome.lifecycle.lock' in lock_path and
        'never unlink this file' in script and
        '[ -L "$adg_lock_file" ]' in lock_prepare and
        'set -C' in lock_prepare and
        "stat -c '%u %a %h'" in lock_prepare and
        '[ "$2" != 600 ]' in lock_prepare and
        '[ "$3" != 1 ]' in lock_prepare,
        "lifecycle lock must use a private stable inode and reject symlink, mode and hardlink attacks")
lock_backoff_failure = lock_execute.split("if sleep 1; then", 1)[1].split("\n    fi", 1)[0]
require('flock -n 9' in lock_execute and
        'exec 9>>"$adg_lock_file"' in lock_execute and
        'while :; do' in lock_execute and
        'if flock -n 9; then' in lock_execute and
        '127)' in lock_execute and
        'return 127' in lock_execute and
        '[ "$adg_lock_attempt" -ge "$adg_wait_seconds" ]' in lock_execute and
        'adg_sleep_status=$?' in lock_backoff_failure and
        'exec 9>&-' in lock_backoff_failure and
        'return "$adg_sleep_status"' in lock_backoff_failure and
        'AdGuardHome lifecycle lock backoff failure preserves status and releases FD 9: PASS' in test,
        "lifecycle lock contention backoff must fail closed, preserve the sleep status, release FD 9 and have a focused regression")
require('nvram get_checked adg_enable' in enable_reader and
        "''|0|1)" in enable_reader and
        'AdGuardHome enable selector is invalid; refusing to change process state' in enable_reader and
        'return 22' in enable_reader,
        "AdGuardHome restart must validate a checked binary enable selector before changing process state")
restart_body=locked_action.split("restart)", 1)[1].split(";;", 1)[0]
require('adg_read_enable_state || return $?' in restart_body and
        'adg_prepare_restart_start_config' in restart_body and
        restart_body.index('adg_read_enable_state || return $?') <
        restart_body.index('adg_prepare_restart_start_config') <
        restart_body.index('if ! stop_adg; then') <
        restart_body.index('start_adg') and
        'getconfig' in restart_preflight and
        'adg_read_redirect_mode' in restart_preflight and
        'adg_prepare_workdir' in restart_preflight and
        'adg_restart_preflight_ready=1' in restart_preflight and
        'adg_start_uses_restart_preflight' in start and
        'adg_restart_redirect_mode' in start,
        "restart must preflight config, redirect policy and workdir before stop and reuse the validated snapshot")
require('nvram get adg_enable' not in restart_body,
        "restart must not use an unchecked enable-state read")
require("AdGuardHome stop signals only validated PID snapshots: PASS" in test and
        "wrong-exe" in test and "wrong-argv" in test and "bad-stat" in test and
        "AdGuardHome pre-signal PID owner revalidation fails closed: PASS" in test and
        "TEST_ADG_UID_READS_FILE" in test and
        "TEST_ADG_UID_RECHECKED_FILE" in test and
        'cat "$TEST_ADG_UID_READS_FILE"' in test and
        '[ -f "$TEST_ADG_UID_RECHECKED_FILE" ]' in test and
        'printf \'%s\\n\' "$adg_test_uid_reads" > "$TEST_ADG_UID_READS_FILE"' in test and
        "TEST_ADG_PROCESS_STATE_CALLS" in test and
        "signal path sent TERM to a PID after its procfs owner changed" in test and
        "malformed AdGuardHome proc metadata was not UNKNOWN" in test and
        "'-TERM 12345' '-TERM 23456'" in test and
        "'-TERM 24680' '-9 13579'" in test,
        "AdGuardHome lifecycle tests must cover procfs ownership, multiple PIDs and refreshed escalation targets")
require("pidof status 1 is not proof of absence" in test and
        "incomplete-proc" in test and
        "partial procfs directory listing was accepted" in test,
        "AdGuardHome tests must cover pidof omissions and incomplete procfs inventories")
require("UNKNOWN inventory changed DNS/firewall state before stop:" in test and
        "UNKNOWN process identity changed DNS/firewall state before stopping" in test and
        "UNKNOWN after TERM did not restore the DNS firewall path" in test and
        "sleep failure did not restore the DNS firewall path" in test and
        "failed stop did not restore the DNS firewall path" in test and
        'grep -Fqx change_dns "$TEST_ADG_EFFECTS_LOG"' in test,
        "AdGuardHome stop tests must prove UNKNOWN preflight is side-effect free and failed shutdown restores resolver/firewall state")
require("AdGuardHome command argv quoting and metacharacter safety: PASS" in test and
        "adguardhome-command-injected" in test and
        'printf \'<%s>\\n\' "$@"' in test and
        'cmp "$TEST_ADG_ARGV_EXPECTED" "$TEST_ADG_ARGV_LOG"' in test,
        "AdGuardHome launch must preserve one literal config argv argument and never evaluate its contents")
require("AdGuardHome persistent work directory symlink, type, ownership and mode policy: PASS" in test and
        "workdir-owner-mismatch" in test and
        "AdGuardHome restart preserves a healthy daemon on enable-read errors or invalid selectors: PASS" in test,
        "restart regression must verify NVRAM read failures and malformed selectors cause no stop/start side effects")
require('echo running > "$TEST_ADG_STATE"\n: > "$TEST_ADG_EFFECTS_LOG"' in test,
        "unsafe-workdir startup fixture must restore the shared process state before duplicate-start checks")
require('-w "$ADG_WORKDIR" -v > "$TEST_ADG_ARGV_EXPECTED"' in test,
        "process identity fixture must pass the persistent work directory as one quoted argv element")
require('adg_lifecycle_lock_prepare "$adg_lock_file"' in lock_run and
        'adg_lifecycle_lock_execute "$adg_lock_file"' in lock_run and
        'start|stop|restart' in lock_run,
        "all launcher service actions must pass through the same checked lock")
post_launch_del_dns = start.index("if ! del_dns; then", start.index("if adg_wait_started; then"))
post_launch_del_dns_else = start.index("else", post_launch_del_dns)
post_launch_clear_iptable = start.index("if ! clear_iptable; then", post_launch_del_dns_else)
require('( exec 9>&-; AdGuardHome -c "$adg_file" -w "$ADG_WORKDIR" -v ) &' in start and
        'eval "AdGuardHome -c $adg_file' not in start and
        "ADG_START_WAIT_ATTEMPTS=5" in script and
        "if adg_wait_started; then" in start and
        start.index(' ) &') < start.index("if adg_wait_started; then") and
        'logger -t "AdGuardHome" "启动后在限定时间内未检测到AdGuardHome进程' in start and
        start.index("if adg_wait_started; then") < post_launch_del_dns <
        post_launch_del_dns_else < post_launch_clear_iptable and
        'logger -t "AdGuardHome" "启动后无法确认AdGuardHome进程状态，保留DNS和防火墙配置"' in start and
        '/sbin/restart_dhcpd 9>&-' in script,
        "detached launch must verify RUNNING; roll back only confirmed ABSENT and preserve UNKNOWN state")
require('TEST_ADG_START_LOGGER="$TEST_TMP/start-dns-failure.logger.log"' in test and
        '[ "$(cat "$TEST_ADG_START_EFFECTS")" = "$(printf \'set_iptable\\nchange_dns\')" ]' in test and
        'grep -q "保留DNS防火墙拦截规则" "$TEST_ADG_START_LOGGER"' in test,
        "startup resolver failure regression must assert retained interception with separate diagnostics")

require('TEST_ADG_DEL_DNS_FAIL=1' in test and
        '[ "$(cat "$TEST_ADG_CLEANUP_LOG")" = del_dns ]' in test and
        "set_iptable')" in test,
        "rollback failures must preserve the DNS redirect rules and restore them after stop failure")
require('case "$ADG_START_WAIT_ATTEMPTS" in' in wait_started and
        'while [ "$adg_start_wait" -lt "$ADG_START_WAIT_ATTEMPTS" ]; do' in wait_started and
        "adg_process_state" in wait_started and
        "sleep 1" in wait_started and
        "return 2" in wait_started and "return 1" in wait_started,
        "startup must use bounded tri-state process polling and fail closed on UNKNOWN")
require('CONFIG_FLOCK=y' in busybox_config and
        'fd = xatoi_positive(argv[0]);' in busybox_flock and
        'if (flock(fd, mode) != 0)' in busybox_flock,
        "the common BusyBox target config must build descriptor-mode flock used by the shell launcher")

require('$(INSTALL_BIN) ./adguardhome.sh $(ROMFSDIR)/usr/bin/adguardhome.sh' in package_makefile,
        "ROMFS must install the audited launcher")
require('$(INSTALL_BIN) $(PKG_BUILD_DIR)/AdGuardHome $(ROMFSDIR)/usr/bin/AdGuardHome' in package_makefile,
        "ROMFS must install the daemon inspected by the lifecycle caller")
require('dir_$(CONFIG_FIRMWARE_INCLUDE_ADGUARDHOME)' in user_makefile and
        '+= adguardhome' in user_makefile,
        "user package graph must retain the firmware configuration gate")
action_runner = function_body(
    services, "adguardhome_run_action(const char *action)"
)
adguard_stop = function_body(services, "int stop_adguardhome(void){")
adguard_start = function_body(services, "start_adguardhome(void)")
adguard_restart = function_body(services, "int restart_adguardhome(void){")
boot_services = function_body(services, "start_services_once(int is_ap_mode, int *fatal_rollback_status)")
require('return adguardhome_run_action("stop");' in adguard_stop and
        'return adguardhome_run_action("start");' in adguard_start and
        'return adguardhome_run_action("restart");' in adguard_restart and
        'int restart_adguardhome(void)' in services,
        "RC stop/start/restart wrappers must use the ROMFS-installed launcher through the status adapter")
require('service_enabled_mode_status(' in adguard_start and
        '"AdGuardHome", "adg_enable", &adg_mode' in adguard_start and
        'if (config_status != 0)' in adguard_start and
        'return config_status;' in adguard_start and
        'if (adg_mode != 1)' in adguard_start and
        'services_protected_listener_start_status("AdGuardHome")' in adguard_start and
        'return adguardhome_run_action("start");' in adguard_start,
        "AdGuardHome boot wrapper must preserve checked enable-read and launcher status")
require('#if defined(APP_ADGUARDHOME)' in boot_services and
        'int adguardhome_start_status, adguardhome_start_errno;' in boot_services and
        'if (protected_listeners_boot_start_allowed)' in boot_services and
        'adguardhome_start_status = start_adguardhome();' in boot_services and
        'adguardhome_start_status = stop_adguardhome();' not in boot_services and
        'AdGuardHome startup skipped: pre-service firewall listener containment completed' in boot_services and
        'AdGuardHome boot startup/containment failed' in boot_services and
        'start_status = rc_service_start_status_with_errno(' in boot_services,
        "AdGuardHome wildcard listeners must be contained in the fatal pre-service firewall gate before startup")
adguard_start_call = 'adguardhome_start_status = start_adguardhome();'
adguard_start_at = boot_services.index(adguard_start_call)
adguard_start_clear = boot_services.rfind("errno = 0;", 0, adguard_start_at)
adguard_start_capture = boot_services.index(
    "adguardhome_start_errno = errno;", adguard_start_at
)
adguard_skip_at = boot_services.index(
    "AdGuardHome startup skipped: pre-service firewall listener containment completed",
    adguard_start_capture,
)
adguard_merge_at = boot_services.index(
    "start_status = rc_service_start_status_with_errno(",
    adguard_skip_at,
)
boot_services_compact = "".join(boot_services.split())
assert (
    adguard_start_clear < adguard_start_at < adguard_start_capture
    < adguard_skip_at < adguard_merge_at
)
assert "adguardhome_start_status=0;adguardhome_start_errno=0;" in boot_services_compact
assert (
    "start_status=rc_service_start_status_with_errno(start_status,adguardhome_start_status,adguardhome_start_errno);"
    in boot_services_compact
)

protected_stop_start = services.index("services_protected_listener_boot_stop_functions[] = {")
protected_stop_end = services.index("\n};", protected_stop_start)
protected_stop_group = services[protected_stop_start:protected_stop_end]
boot_preflight = function_body(services, "services_prepare_boot_listener_policy(")
router_definition = rc[rc.rindex("init_router(void)"):]
init_router = function_body(router_definition, "init_router(void)")
preflight_call = init_router.index("services_prepare_boot_listener_policy(")
preflight_errno = init_router.index("boot_listener_containment_errno = errno;", preflight_call)
preflight_fatal = init_router.index("if (boot_listener_containment_status != 0)", preflight_call)
preflight_return = init_router.index("return INIT_ROUTER_RESULT_FATAL;", preflight_fatal)
service_start = init_router.index("start_services_once(", preflight_call)
require("#if defined(APP_ADGUARDHOME)" in protected_stop_group and
        "stop_adguardhome," in protected_stop_group and
        "services_protected_listener_boot_stop_functions" in boot_preflight and
        "firewall_startup_policy_stop_boot_listener_groups_if_denied(" in boot_preflight and
        preflight_call < preflight_errno < preflight_fatal < preflight_return < service_start,
        "AdGuardHome stop must run in the fatal pre-service firewall gate before any wildcard service startup")

action_runner_compact = "".join(action_runner.split())
launch_at = action_runner_compact.index(
    'launch_status=eval("/usr/bin/adguardhome.sh",action);'
)
errno_clear_at = action_runner_compact.rfind("errno=0;", 0, launch_at)
errno_capture_at = action_runner_compact.index("launch_errno=errno;", launch_at)
success_gate_at = action_runner_compact.index(
    "if(launch_status==0)", errno_capture_at
)
normalize_at = action_runner_compact.index(
    "failure_errno=rc_service_eval_failure_errno(", success_gate_at
)
log_at = action_runner_compact.index("logmessage(", normalize_at)
errno_restore_at = action_runner_compact.index("errno=failure_errno;", log_at)
failure_return_at = action_runner_compact.index(
    "returnfailure_errno;", errno_restore_at
)
require(
    errno_clear_at < launch_at < errno_capture_at < success_gate_at
    < normalize_at < log_at < errno_restore_at < failure_return_at and
    "returnlaunch_status;" not in action_runner_compact and
    "rc_service_eval_failure_errno(int status, int operation_errno)" in service_status and
    "test_eval_child_exit_status_is_not_errno" in service_status_test and
    "rc_service_eval_failure_errno(1, 0) == EIO" in service_status_test and
    "rc_service_eval_failure_errno(17, 0) == EIO" in service_status_test and
    "rc_service_eval_failure_errno(127, 0) == EIO" in service_status_test and
    "rc_service_eval_failure_errno(255, 0) == EIO" in service_status_test,
    "AdGuardHome action adapter must normalize child wait statuses and preserve errno",
)
require('return adguardhome_run_action("restart");' in adguard_restart and
        'int start_adguardhome(void);' in rc_header and
        'int restart_adguardhome(void);' in rc_header,
        "RC restart wrapper must return normalized status from the atomic launcher action")
require('{"adg_enable", "", NULL, EVM_RESTART_ADGUARDHOME}' in variables and
        '{"AdguardHomeConf",\t\tvariables_AdguardHomeConf}' in variables and
        'notify_rc(events_desc[i].notify_cmd)' in web_ex and
        'RCN_RESTART_ADGUARDHOME' in rc and
        'rc_notify_merge_action_result(action_result, restart_adguardhome())' in rc,
        "AdGuardHome UI NVRAM changes must flow through the status-aware RC restart notification")

for marker in (
    "world-readable mode is repaired",
    "same-executable execve argv change after initial read was accepted",
    "same-executable execve argv revalidation: PASS",
    "procfs cmdline read failure was not kept UNKNOWN",
    "AdGuardHome procfs cmdline read error remains UNKNOWN: PASS",
    "empty trailing argv was dropped during command-line validation",
    "AdGuardHome trailing empty argv is rejected: PASS",
    "embedded newline in one argv value was treated as an argument separator",
    "AdGuardHome argv boundaries survive embedded newlines: PASS",
    "symlink config destination was accepted",
    "FIFO config destination was accepted",
    "rename failure did not clean the private stage",
    "chmod failure published a config",
    "startup changed DNS/firewall before config validation",
    "duplicate start changed config/DNS/firewall state or launched again",
    "stop accepted UNKNOWN process inventory:",
    "UNKNOWN after TERM triggered name-wide SIGKILL",
    "sleep failure triggered SIGKILL",
    "nonzero TERM status overrode confirmed ABSENT",
    "stop reported success while AdGuardHome remained alive after SIGKILL",
    "signal path sent TERM to a PID after its procfs owner changed",
    "pre-signal identity did not recheck procfs ownership",
    "owner-changed PID received TERM or SIGKILL",
    "failed stop did not restore the DNS firewall path",
    "UNKNOWN process identity changed DNS/firewall state before stopping",
    "UNKNOWN inventory changed DNS/firewall state before stop:",
    "UNKNOWN after TERM did not restore the DNS firewall path",
    "sleep failure did not restore the DNS firewall path",
    "address-independent IPv4/IPv6 DNS redirects, duplicate cleanup and rollback: PASS",
    "repeated start left duplicate IPv4 redirect rules",
    "redirect rules still depend on enumerated interface address snapshots",
    "failed IPv6 publication did not roll back IPv4/IPv6 rules",
    "redirect cleanup ignored the 64-rule safety bound",
    "cleanup treated an xtables -C error as an absent rule",
    "set_iptable ignored an IPv6 NAT table probe failure",
    "clear_iptable ignored an IPv6 NAT table probe failure",
    "stop reported success after firewall cleanup failed",
    "start_adg ignored a firewall setup failure",
    "AdGuardHome redirect selector checked-read and fail-closed validation: PASS",
    "AdGuardHome dnsmasq resolver publication, status, rollback and raced symlink leaves: PASS",
    "dnsmasq resolver update did not preserve the previous config on failure",
    "start continued after resolver reload failure",
    "stop reported success after resolver removal failed",
    "lifecycle flock policy, serialization or stale-owner recovery failed",
    "AdGuardHome lifecycle lock stable inode, permissions and stale-owner recovery: PASS",
    "AdGuardHome lifecycle lock excludes concurrent transitions and releases after failed actions: PASS",
    "AdGuardHome pre-signal PID owner revalidation fails closed: PASS",
    "restart did not keep stop and conditional start in a single locked action",
    "AdGuardHome restart preflight preserves the healthy daemon on config/redirect/workdir errors: PASS" in identity_test and
        "AdGuardHome restart is a single locked stop/start transaction: PASS",
):
    require(marker in test, f"host regression missing case: {marker}")

paths = [
    ".github/workflows/adguardhome-config-security.yml",
    "scripts/check_adguardhome_config.py",
    "trunk/user/adguardhome/adguardhome.sh",
    "trunk/user/adguardhome/tests/adguardhome_config_security.sh",
    "trunk/user/adguardhome/Makefile",
    "trunk/user/Makefile",
    "trunk/user/rc/src/services.c",
    "trunk/user/rc/src/service_start_status.h",
    "trunk/user/rc/src/tests/service_start_status.c",
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/rc.c",
    "trunk/user/httpd/src/variables.c",
    "trunk/user/httpd/src/web_ex.c",
    "trunk/configs/boards/busybox.config",
    "trunk/user/busybox/busybox-1.24.x/util-linux/flock.c",
    "trunk/configs/boards/*/kernel-4.4.x.config",
    "trunk/linux-4.4.x/net/netfilter/xt_addrtype.c",
    "trunk/linux-4.4.x/net/netfilter/Makefile",
    "trunk/linux-4.4.x/net/netfilter/Kconfig",
    "trunk/user/iptables/iptables-1.8.7/extensions/libxt_addrtype.c",
    "trunk/user/iptables/Makefile",
]
push = workflow.split("  push:", 1)[1].split("  pull_request:", 1)[0]
pull = workflow.split("  pull_request:", 1)[1].split("permissions:", 1)[0]
for path in paths:
    token = f'      - "{path}"'
    require(push.count(token) == 1 and pull.count(token) == 1,
            f"{path} must appear exactly once in push and pull_request path filters")

print("AdGuardHome config privacy, bounded firewall cleanup and RC integration contracts: PASS")
