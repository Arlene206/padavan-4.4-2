#!/usr/bin/env python3
"""Guard SmartDNS process-state handling and stop postconditions."""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
script = (root / "trunk/user/smartdns/smartdns.sh").read_text()
services_source = (root / "trunk/user/rc/src/services.c").read_text()
helper = (root / "trunk/user/smartdns/smartdns_process_lifecycle.sh").read_text()
config_file = (root / "trunk/user/smartdns/smartdns_config_file.sh").read_text()
config_test = (root / "trunk/user/smartdns/tests/smartdns_config_file.sh").read_text()
test = (root / "trunk/user/smartdns/tests/smartdns_process_lifecycle.sh").read_text()
launch_test = (root / "trunk/user/smartdns/tests/smartdns_launch_arguments.sh").read_text()
autostart_test = (root / "trunk/user/scripts/tests/autostart_optional_start_status.sh").read_text()
makefile = (root / "trunk/user/smartdns/Makefile").read_text()
busybox_config = (root / "trunk/configs/boards/busybox.config").read_text()
process_workflow = (root / ".github/workflows/process-lifecycle-regression.yml").read_text()
dnsmasq_workflow = (root / ".github/workflows/dnsmasq-lifecycle.yml").read_text()
storage_workflow = (root / ".github/workflows/storage-hotplug-stability.yml").read_text()
xy_workflow = (root / ".github/workflows/xy-c1-firmware-validation.yml").read_text()

def body(source, start, end):
    assert source.count(start) == 1, f"expected one function marker: {start}"
    return source.split(start, 1)[1].split(end, 1)[0]

assert 'smartdns_process_lifecycle_lib="/usr/bin/smartdns_process_lifecycle.sh"' in script
assert '. "$smartdns_process_lifecycle_lib"' in script
assert '$(INSTALL_BIN) ./smartdns_process_lifecycle.sh $(ROMFSDIR)/usr/bin/smartdns_process_lifecycle.sh' in makefile
assert 'smartdns_process_state()' in helper and 'smartdns_stop_process()' in helper
assert '$(mktemp' not in script and '$(mktemp' not in config_file
assert 'smartdns_temp_file_create()' in config_file and 'smartdns_temp_file_cleanup()' in config_file
assert '$_smartdns_temp_name.tmp.$$.$_smartdns_temp_attempt' in config_file
assert 'mkdir -m 0700' in config_file
assert script.count('smartdns_temp_file_create') >= 5
assert script.count('smartdns_temp_file_cleanup') >= 10
assert 'SMARTDNS_NO_MKTEMP' in config_test and 'MKTEMP_CALLS' in config_test
assert 'smartdns_temp_file_create' in config_test
named_state = body(helper, 'smartdns_named_process_state()\n{', '\n}\n\n# Return start_time')
process_state = body(helper, 'smartdns_process_state()\n{', '\n}\n\n# Return 0 when absent')
process_identity = body(helper, 'smartdns_process_identity()\n{', '\n}\n\n# Confirm ABSENT')
process_uid = body(helper, 'smartdns_process_uid_status()\n{', '\n}\n\n# Return start_time')
executable_match = body(helper, 'smartdns_process_executable_matches()\n{', '\n}\n\n# Return start_time')
process_start_time = body(helper, 'smartdns_read_process_start_time()\n{', '\n}\n\n# Return start_time')
stop_state = body(helper, 'smartdns_stop_process()\n{', '\n}')
assert '[ "$#" -eq 1 ] || return 2' in named_state
assert 'pidof "$_smartdns_name"' in named_state
assert '[!0123456789' in named_state
assert 'esac\n            case $- in' in named_state
assert 'case "$_smartdns_pid" in' in named_state
assert '                esac\n            done' in named_state
shared_loader = helper.split("smartdns_load_shared_process_lifecycle()", 1)[1].split("smartdns_named_process_state()", 1)[0]
assert 'smartdns_load_shared_process_lifecycle || return 2' in named_state
assert 'smartdns_load_shared_process_lifecycle || return 2' in helper
assert '. "$_smartdns_shared_process_lib" || return 2' in shared_loader
assert not any(line.lstrip().startswith("command -v ") for line in helper.splitlines())
assert "command builtin" in test and "smartdns_process_confirm_absent" in test
assert 'PL_PROC_ROOT="${SMARTDNS_PROC_ROOT:-/proc}" pl_process_state "$_smartdns_name"' in named_state
assert "procfs discovers live Adbyby omitted by pidof" in test
assert "incomplete Adbyby procfs inventory fails closed" in test
change_adbyby = body(script, 'Change_adbyby () {', "\n}\n\nChange_dnsmasq")
assert 'smartdns_named_process_state adbyby' in change_adbyby
assert 'Cannot determine Adbyby process state' in change_adbyby
assert 'pidof adbyby' not in script
assert 'Adbyby process inventory errors preserve DNS ownership' in test
assert '[ -z "$_smartdns_pid_output" ] || return 2' in process_state
assert "smartdns_process_scan_procfs()" in helper
assert "smartdns_process_scan_procfs" in process_state
process_scan = body(helper, 'smartdns_process_scan_procfs()\n{', '\n}\n\n# pidof supplies candidates')
scan_first_identity = process_scan.index('smartdns_process_identity "$_smartdns_scan_pid"')
scan_recheck_identity = process_scan.index('smartdns_process_identity "$_smartdns_recheck_pid"')
scan_publish = process_scan.index('smartdns_process_ids=$_smartdns_verified_ids')
assert '_smartdns_scan_candidates=' in process_scan
assert '_smartdns_scan_candidates="$_smartdns_scan_candidates' in process_scan
assert scan_first_identity < scan_recheck_identity < scan_publish
assert '[ "$_smartdns_recheck_start" = "$_smartdns_saved_start" ] || return 2' in process_scan
scan_recheck_branch = process_scan[scan_recheck_identity:scan_publish]
assert 'case "$_smartdns_recheck_status" in' in scan_recheck_branch
assert '1)' in scan_recheck_branch and 'continue' in scan_recheck_branch
assert '2)' in scan_recheck_branch and '[ -d "$_smartdns_scan_root/$_smartdns_recheck_pid" ] || continue' in scan_recheck_branch
assert 'return 2' in scan_recheck_branch
assert '_smartdns_verified_ids=' in process_scan and '_smartdns_verified_pids=' in process_scan
assert "procfs finds exact SmartDNS omitted beside a pidof impostor" in test
assert "late nonmatching PID reuse preserves remaining verified daemon" in test
assert '[ "$smartdns_process_ids" = "2356:12356" ]' in test
assert '[ "$smartdns_process_pids" = "2356" ]' in test
assert 'late scan signalled a recycled PID or missed the remaining daemon' in test
assert "printf '%s\\000' \"$SMARTDNS_IMPOSTOR\" > \"$SMARTDNS_PROC_ROOT/2355/cmdline\"" in test
assert "printf '%s %s\\n' \"$1\" \"$2\" >> \"$SMARTDNS_LATE_SCAN_SIGNAL_LOG\"" in test
assert 'SmartDNS late unrelated PID reuse is skipped without losing other verified identities' in test
assert 'SMARTDNS_FULL_SCAN_REUSE_TRIGGER' in test

assert 'wc -l < "$_smartdns_proc_dir/cmdline"' in process_identity
assert 'case "$_smartdns_cmdline_lf_count" in' in process_identity
assert 'smartdns_read_process_start_time "$_smartdns_identity_pid"' in process_identity
assert 'prefix = expected_pid " ("' in process_start_time
assert '$1 !~ /^[RSDZTtXxKWPI]$/' in process_start_time
assert '$20 !~ /^[0-9]+$/' in process_start_time
assert '$20 !~ /[1-9]/' in process_start_time
assert 'smartdns_process_confirm_absent()' in helper
assert "CONFIG_READLINK=y" in busybox_config
assert "CONFIG_TEST=y" in busybox_config
assert '[ "$1" -ef "$2" ]' in executable_match
assert '[ -L "$1" ] && [ -e "$1" ] || return 2' in executable_match
assert 'smartdns_process_executable_matches "$_smartdns_proc_dir/exe" "$_smartdns_expected_exe"' in process_identity
assert 'readlink "$_smartdns_proc_dir/exe"' not in process_identity
assert process_identity.index('smartdns_read_process_start_time "$_smartdns_identity_pid"') < process_identity.index('smartdns_process_executable_matches "$_smartdns_proc_dir/exe"') < process_identity.rindex('smartdns_read_process_start_time "$_smartdns_identity_pid"')
assert "readlink() {" in test
assert "READLINK_CALLS=0" in test
assert "process identity works without BusyBox readlink" in test
assert '[ "$_smartdns_start_time_after" = "$_smartdns_start_time_before" ] || return 2' in process_identity
assert process_identity.count('smartdns_process_uid_status "$_smartdns_identity_pid"') == 2
assert '$1 == "Uid:"' in process_uid
assert '$2 !~ /^[0-9]+$/' in process_uid and '$3 !~ /^[0-9]+$/' in process_uid
assert '[ "$1" = 0 ] && [ "$2" = 0 ] && return 0' in process_uid
assert "non-root exact-binary SmartDNS lookalike is excluded from stop authority" in test
assert "malformed SmartDNS UID status fails closed without signalling" in test
assert "PID identity rejects mixed procfs reads across start_time change" in test
assert process_identity.index('wc -l < "$_smartdns_proc_dir/cmdline"') < process_identity.index("if ! tr '\\000' '\\n'")
assert '*) return 2 ;;' in named_state
assert 'smartdns_signal_process_ids TERM' in stop_state and 'smartdns_signal_process_ids KILL' in stop_state
assert 'smartdns_wait_stopped' in stop_state
signal_helper = body(helper, 'smartdns_signal_process_ids()\n{', '\n}\n\nsmartdns_stop_process')
assert 'smartdns_process_identity "$_smartdns_signal_pid"' in signal_helper
assert '[ "$_smartdns_current_start" = "$_smartdns_signal_start" ] || continue' in signal_helper
assert 'kill "-$_smartdns_signal" "$_smartdns_signal_pid"' in signal_helper
assert 'killall' not in helper
assert '[ "$KILLALL_CALLS" -eq 0 ] || fail "PID-scoped stop never calls name-wide killall"' in test
reader = body(script, 'Read_ini () {', '\n}\n\nCheck_md5')
assert 'if [ -L "$smartdns_Ini" ]; then' in reader
assert '[ -r "$smartdns_Ini" ] && [ -s "$smartdns_Ini" ] || return 1' in reader
assert 'case "$hosts_type" in SmartDNS|dnsmasq|0) ;; *) return 1 ;; esac' in reader
assert 'sdns_ported=$(smartdns_dnsmasq_normalize_port "$sdns_ported") || return 1' in reader
assert 'managed-v1) ;;' in reader
assert 'elif [ -e "$smartdns_Ini" ]; then\n        return 1' in reader
assert 'if Read_ini; then\n    Main\nelse' in script
assert 'Saved SmartDNS resolver state is invalid; preserving DNSMasq configuration' in script
assert 'exit "$smartdns_ini_status"' in script
assert 'SMARTDNS_STATUS=45' in autostart_test
assert 'SMARTDNS_NOTIFY_STATUS=45' in autostart_test
assert "protected-listener:smartdns" in autostart_test
assert 'SmartDNS start request rejected (status=45)' in autostart_test
assert 'autostart bypassed PID 1 while dispatching SmartDNS' in autostart_test
assert 'autostart consumed malformed SmartDNS saved state' in autostart_test
assert 'cmp -s "$TMP_DIR/dnsmasq.before" "$TMP_DIR/storage/dnsmasq/dnsmasq.conf"' in autostart_test
assert 'cmp -s "$TMP_DIR/smartdns-state.before" "$TMP_DIR/storage/smartdns_conf.ini"' in autostart_test
assert 'SMARTDNS_STATUS=0' in autostart_test
assert 'SmartDNS failure blocked independent DDNSTO startup' in autostart_test
assert 'SmartDNS failure blocked independent FRP startup' in autostart_test
start = body(script, 'Start_smartdns () {', '\n}\n\nStop_smartdns')
stop = body(script, 'Stop_smartdns () {', '\n}\n\nMain')
runtime_nvram = body(script, 'smartdns_load_runtime_nvram_state()', '\n}\n\n')
dnsmasq_md5_reader = body(script, 'smartdns_read_dnsmasq_md5()', '\n}')
assert 'if output=$(md5sum "$dnsmasq_Conf"); then' in dnsmasq_md5_reader
assert 'digest_status=$?' in dnsmasq_md5_reader and 'return "$digest_status"' in dnsmasq_md5_reader
assert 'digest=${output%% *}' in dnsmasq_md5_reader
assert '[ "${#digest}" -eq 32 ] || return 5' in dnsmasq_md5_reader
assert 'if dnsmasq_md5=$(smartdns_read_dnsmasq_md5); then' in runtime_nvram
assert 'return "$dnsmasq_digest_status"' in runtime_nvram
assert 'if dnsmasq_current_md5=$(smartdns_read_dnsmasq_md5); then' in start
assert 'smartdns_start_config_rollback "$dnsmasq_digest_status"' in start
assert 'if dnsmasq_current_md5=$(smartdns_read_dnsmasq_md5); then' in stop
assert 'return "$dnsmasq_digest_status"' in stop
assert stop.index('dnsmasq_current_md5') < stop.index('Change_iptable stop')
assert 'md5sum "$dnsmasq_Conf" | awk' not in script

launch_process = body(script, 'smartdns_launch_process () {', '\n}\n\nsmartdns_restore_previous_instance')
assert 'case "${sdns_coredump:-0}" in' in launch_process
assert ' -S >/dev/null 2>&1 &' in launch_process
assert ' -c "$smartdns_Conf" >/dev/null 2>&1 &' in launch_process
restore_instance = body(script, 'smartdns_restore_previous_instance()\n{', '\n}\n\nsmartdns_start_config_rollback')
assert 'smartdns_launch_process' in restore_instance
assert start.count('smartdns_launch_process') == 2
assert ' "$args"' not in start and ' "$args"' not in restore_instance
assert script.count('smartdns_launch_process') == 4
assert 'run_case 1 ' in launch_test
assert "run_case '' " in launch_test
assert 'invalid coredump selector fails closed before launch' in launch_test


port53_order_test = (root / "trunk/user/smartdns/tests/smartdns_dnsmasq_port53_stop_order.sh").read_text()
assert 'smartdns_restart_dnsmasq()' in script
restart_dnsmasq_helper = body(script, 'smartdns_restart_dnsmasq()', '\n}\n\nStop_smartdns')
assert '/sbin/restart_dhcpd >/dev/null 2>&1' in restart_dnsmasq_helper
assert '[ "$sdns_ported" = 53 ]' in stop
assert 'Change_dnsmasq stop' in stop
assert 'smartdns_port53_handoff' in stop
assert stop.index('smartdns_restart_dnsmasq') < stop.index('Change_iptable stop')
port53_handoff = stop.split('if [ \"$smartdns_port53_handoff\" = 1 ]; then', 1)[1]
assert port53_handoff.index('smartdns_process_state') < port53_handoff.index('smartdns_stop_process')
assert port53_handoff.index('smartdns_stop_process') < port53_handoff.index('smartdns_restart_dnsmasq')
assert 'smartdns_restore_previous_instance' in port53_handoff
assert 'retaining saved state for retry' in port53_handoff
assert 'port-53 DNSMasq restart occurs only after SmartDNS releases the listener' in port53_order_test
assert 'non-53 upstream keeps current reload-before-daemon-stop ordering' in port53_order_test
assert 'unknown SmartDNS process state aborts port handoff' in port53_order_test
assert 'failed port-53 reload restores SmartDNS and preserves retry state' in port53_order_test

main = body(script, 'Main () {', '\n}\n\nRead_ini')
assert start.index('smartdns_process_state') < start.index('smartdns_stop_process')
assert start.index('smartdns_stop_process') < start.index('smartdns_dnsmasq_remove_saved_directives')
assert start.index('smartdns_dnsmasq_remove_saved_directives') < start.index('smartdns_write_ini_state')
assert start.index('smartdns_write_ini_state') < start.index('Change_dnsmasq start')
assert 'smartdns_state_version=managed-v1' in start
assert ':>"$smartdns_Ini"' not in start
writer = body(script, 'smartdns_write_ini_state () {', '\n}\n\n')
assert 'smartdns_temp_file_create "$smartdns_Ini"' in writer
assert 'smartdns_temp_file_cleanup "$smartdns_ini_tmp"' in writer
assert 'chmod 600 "$smartdns_ini_tmp"' in writer
assert 'mv -f "$smartdns_ini_tmp" "$smartdns_Ini"' in writer
assert 'smartdns_dnsmasq_publish_managed_block "$@"' in script
assert 'return 2' in start and 'return 1' in start
assert 'Cannot verify SmartDNS after launch' in start
assert 'pidof smartdns' not in script and 'killall' not in script
assert stop.index('smartdns_stop_process') < stop.index('Change_adbyby')
assert stop.index('if [ "$stop_status" -ne 0 ]') < stop.index('Change_adbyby')
assert 'return "$stop_status"' in stop
assert 'Change_dnsmasq stop' in stop
assert 'DNSMasq resolver cleanup incomplete' in stop
assert stop.index('if [ "$smartdns_dnsmasq_status" -ne 0 ]') < stop.index('rm -f "$smartdns_Ini"')
assert 'Start_smartdns\n        start_status=$?' in main
assert 'Stop_smartdns\n        stop_status=$?' in main
assert main.count('return "$start_status"') == 2
assert 'return "$stop_status"' in main
for phrase in ('status 1 plus empty output means absent','status 0 plus empty output is unknown',
               'pidof error is unknown','malformed PID list is unknown',
               'newline-containing config argv cannot spoof empty optional argument',
               'unknown daemon state fails closed','graceful signal is verified by fresh absent snapshot',
               'unknown post-signal state prevents force escalation',
               'force escalation occurs only after graceful timeout',
               'daemon still running after force escalation is reported',
               'zero process start-time is UNKNOWN and never signalled'):
    assert phrase in test, phrase
adblock = body(script, 'smartdns_prepare_adblock_filter()', '\n}\n\nStart_AD')
adblock_start = body(script, 'Start_AD () {', '\n}\n\nChange_adbyby')
adblock_preservation_test = (root / "trunk/user/smartdns/tests/smartdns_adblock_preservation.sh").read_text()
assert 'smartdns_temp_file_create "$_smartdns_adblock_output"' in adblock
assert 'cat "$_smartdns_adblock_input"' in adblock
assert 'smartdns_temp_file_cleanup' in adblock
assert 'grep -Eq' in adblock and 'awk ' in adblock
assert 'index(rule, "||") != 1' in adblock
assert 'converted == 0' in adblock
assert '^[[:space:]]*address=' in adblock and 'invalid = 1' in adblock
assert 'mv -f "$_smartdns_adblock_tmp" "$_smartdns_adblock_output"' in adblock
assert 'curl -fsS' in adblock_start
assert 'smartdns_prepare_adblock_filter "$_smartdns_adblock_download" "$_smartdns_adblock_output"' in adblock_start
assert '[ -L "$_smartdns_adblock_output" ]' in adblock_start
assert '[ ! -e "$_smartdns_adblock_output" ]' in adblock_start
assert "上次有效过滤列表" in adblock_start
assert "download failure preserves the previous valid filter" in adblock_preservation_test
assert "invalid native directive preserves the previous valid filter" in adblock_preservation_test
assert "first failed download initializes an empty filter" in adblock_preservation_test
assert "symlinked filter target is rejected without following it" in adblock_preservation_test
assert "sh trunk/user/smartdns/tests/smartdns_adblock_preservation.sh" in dnsmasq_workflow
assert 'check =' not in adblock_start
assert 'sdns_adblock_url' in adblock_start
assert '--connect-timeout 10' in adblock_start and '--max-time 30' in adblock_start
assert '--retry 1' in adblock_start
for phrase in ('Adblock Plus rules convert to SmartDNS address directives',
               'native SmartDNS address rules remain unchanged',
               'native SmartDNS filter rejects unrelated directives and preserves the previous output',
               'failed adblock conversion preserves the previous output'):
    assert phrase in test, phrase
assert 'scripts/check_smartdns_lifecycle.py' in process_workflow
assert 'sh trunk/user/smartdns/tests/smartdns_process_lifecycle.sh' in process_workflow
assert 'python3 scripts/check_smartdns_lifecycle.py' in process_workflow
assert storage_workflow.count('trunk/user/smartdns/**') == 2
assert '"$busybox_bin" ash trunk/user/smartdns/tests/smartdns_process_lifecycle.sh' in storage_workflow
# SmartDNS emits wildcard DNS listeners: ':' binds IPv4 and '[::]' enables
# dual-stack listening. Require the router's firewall authorization for both
# initial start and restart, and stop SmartDNS if runtime authorization is revoked.
assert 'echo "bind" ":$sdns_port $ARGS_1"' in script
assert 'echo "bind" "[::]:$sdns_port $ARGS_1"' in script
assert 'echo "bind-tcp" ":$sdns_port $ARGS_1"' in script
assert 'echo "bind-tcp" "[::]:$sdns_port $ARGS_1"' in script
assert 'ADDR=""' in script and 'ADDR="[::]"' in script
assert '"bind $ADDR:$sdnse_port $ARGS_2"' in script
smartdns_stop = body(
    services_source, 'int stop_smartdns(void){', '\n}\n\nint start_smartdns'
)
smartdns_stop_compact = "".join(smartdns_stop.split())
assert 'returnservices_eval_script_action_status("SmartDNS","/usr/bin/smartdns.sh","stop");' in smartdns_stop_compact
assert "eval(" not in smartdns_stop

smartdns_start = body(
    services_source, 'int start_smartdns(void){', '\n}\n\nint restart_smartdns'
)
smartdns_start_compact = "".join(smartdns_start.split())
assert 'service_enabled_mode_status("SmartDNS","sdns_enable",&smartdns_mode)' in smartdns_start_compact
assert 'services_protected_listener_start_status("SmartDNS")' in smartdns_start_compact
assert smartdns_start_compact.index("if(config_status!=0)") < smartdns_start_compact.index("if(smartdns_mode!=1)")
assert smartdns_start_compact.index("if(smartdns_mode!=1)") < smartdns_start_compact.index(
    'services_protected_listener_start_status("SmartDNS")'
) < smartdns_start_compact.index('returnservices_eval_script_action_status("SmartDNS","/usr/bin/smartdns.sh","start");')
assert "eval(" not in smartdns_start
smartdns_restart = body(
    services_source, 'int restart_smartdns(void){', '\n}\n#endif'
)
smartdns_restart_compact = "".join(smartdns_restart.split())
assert 'service_enabled_mode_status("SmartDNS","sdns_enable",&smartdns_mode)' in smartdns_restart_compact
assert 'if(smartdns_mode==1)' in smartdns_restart_compact
assert smartdns_restart_compact.index("if(config_status!=0)") < smartdns_restart_compact.index("if(smartdns_mode==1)") < smartdns_restart_compact.index(
    'services_protected_listener_start_status("SmartDNS")'
) < smartdns_restart_compact.index('returnservices_eval_script_action_status("SmartDNS","/usr/bin/smartdns.sh","restart");')
assert "eval(" not in smartdns_restart
protected_array_start = services_source.index(
    "services_protected_listener_boot_stop_functions[] = {"
)
protected_array_end = services_source.index("};", protected_array_start)
protected_stops = services_source[protected_array_start:protected_array_end]
assert "#if defined(APP_SMARTDNS)" in protected_stops
assert "stop_smartdns," in protected_stops
services_source_compact = "".join(services_source.split())
assert '#ifdefined(APP_SCUT)||defined(APP_MENTOHUST)||defined(APP_SHADOWSOCKS)||defined(APP_TTYD)||defined(APP_ZEROTIER)||defined(APP_ALDRIVER)||defined(APP_SMARTDNS)' in services_source_compact
smartdns_action_helper = body(
    services_source,
    'services_eval_script_action_status(const char *service_name,',
    '\n}\n#endif'
)
smartdns_action_helper_compact = "".join(smartdns_action_helper.split())
assert 'launch_status=eval(script_path,action);' in smartdns_action_helper_compact
assert 'failure_errno=rc_service_eval_failure_errno(launch_status,launch_errno);' in smartdns_action_helper_compact
assert 'errno=failure_errno;returnfailure_errno;' in smartdns_action_helper_compact

firewall_add = body(script, 'smartdns_firewall_add () {', '\\n}\\n\\nsmartdns_firewall_delete')
firewall_delete = body(script, 'smartdns_firewall_delete () {', '\\n}\\n\\nChange_iptable')
firewall = body(script, 'Change_iptable () {', '\\n}\\n\\nsmartdns_restore_previous_instance')
assert '"$@" >/dev/null 2>&1' in firewall_add
assert '"$firewall_tool" -t "$firewall_table" -C "$@"' in firewall_delete
assert '"$firewall_tool" -t "$firewall_table" -D "$@"' in firewall_delete
assert 'return "$check_status"' in firewall_delete
assert 'smartdns_firewall_delete iptables nat PREROUTING' in firewall
assert 'smartdns_firewall_delete ip6tables nat PREROUTING' in firewall
assert 'smartdns_firewall_add iptables -t nat -A PREROUTING' in firewall
assert 'smartdns_firewall_add ip6tables -t nat -A PREROUTING' in firewall
assert 'iptables -t nat -D' not in firewall and 'ip6tables -t nat -D' not in firewall
assert not any(line.lstrip().startswith(("iptables ", "ip6tables ")) for line in firewall.splitlines())
assert 'return 2' in firewall
assert 'if Change_iptable "$action"; then' in start
assert 'smartdns_start_config_rollback "$smartdns_firewall_status"' in start
assert start.index('if Change_iptable "$action"; then') < start.index('smartdns_start_config_rollback "$smartdns_firewall_status"')
assert 'if Change_iptable stop; then' in stop
assert 'preserving running daemon and saved state for retry' in stop
assert stop.index('if Change_iptable stop; then') < stop.index('smartdns_stop_process') < stop.index('rm -f "$smartdns_Ini"')
assert 'smartdns_firewall_status.sh' in dnsmasq_workflow
assert 'sh trunk/user/smartdns/tests/smartdns_firewall_status.sh' in dnsmasq_workflow
assert 'python3 scripts/check_smartdns_lifecycle.py' in dnsmasq_workflow
assert 'scripts/check_smartdns_lifecycle.py' in process_workflow
assert xy_workflow.count('trunk/user/smartdns/**') == 1
print("SmartDNS lifecycle, daemon argv, firewall status and fail-closed cleanup contract: PASS")
