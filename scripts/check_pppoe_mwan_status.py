#!/usr/bin/env python3
"""Verify PPPoE-MWAN detect.sh failures reach WAN-up and WAN-down results."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
FIREWALL = (RC / "firewall_ex.c").read_text()
WAN = (RC / "net_wan.c").read_text()
PPP = (RC / "net_ppp.c").read_text()
RC_HEADER = (RC / "rc.h").read_text()
XL2TP_POLICY = (RC / "xl2tpd_start_policy.h").read_text()
XL2TP_TEST = (RC / "tests/xl2tpd_start_policy.c").read_text()
WORKFLOW = (ROOT / ".github/workflows/wan-route-status.yml").read_text()
XY_WORKFLOW = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
DETECT = (ROOT / "trunk/user/pppoe/detect.sh").read_text()
DETECT_TEST = (ROOT / "trunk/user/pppoe/tests/detect_status.sh").read_text()
MWAN = (ROOT / "trunk/user/pppoe/mwan.sh").read_text()
MWAN_TEST = (ROOT / "trunk/user/pppoe/tests/mwan_lifecycle.sh").read_text()
WAN_EXECUTABLE_PREFLIGHT_TEST = (RC / "tests/ppp_wan_executable_preflight_policy.c").read_text()
PPP_OPTIONS_TEST = (RC / "tests/ppp_options_file.c").read_text()
PPP_CALLBACK_STATE_TEST = (RC / "tests/ppp_callback_state_file.c").read_text()


def braced_body(source, opening):
    depth = 0
    state = "code"
    quote = ""
    index = opening
    while index < len(source):
        char = source[index]
        nxt = source[index + 1] if index + 1 < len(source) else ""
        if state == "code":
            if char == "/" and nxt == "*":
                state = "block"
                index += 2
                continue
            if char == "/" and nxt == "/":
                state = "line"
                index += 2
                continue
            if char in ("'", '"'):
                quote = char
                state = "quote"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:index], index + 1
        elif state == "quote":
            if char == chr(92):
                index += 2
                continue
            if char == quote:
                state = "code"
        elif state == "line" and char == chr(10):
            state = "code"
        elif state == "block" and char == "*" and nxt == "/":
            state = "code"
            index += 2
            continue
        index += 1
    raise AssertionError("unterminated C block")


def function_body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    return braced_body(source, opening)[0]


def require(condition, message):
    if not condition:
        raise SystemExit("PPPoE-MWAN WAN lifecycle contract: FAIL: " + message)


def check_caller(signature, direction, diagnostic, enabled_branch):
    caller = function_body(WAN, signature)
    read = caller.index("pppoemwan_status = get_nvram_match_checked_status(")
    read_error = caller.index("if (pppoemwan_status != 0)", read)
    read_merge = caller.index(
        "status = route_status_accumulate(status, pppoemwan_status);",
        read_error,
    )
    read_log = caller.index(
        "cannot read PPPoE-MWAN enable setting during " + direction,
        read_error,
    )
    enabled = caller.index(enabled_branch, read_error)
    launch = caller.index('route_status = eval("/usr/bin/detect.sh");', enabled)
    merge = caller.index("status = route_status_accumulate(status, route_status);", launch)
    failure_check = caller.index("if (route_status != 0)", merge)
    log = caller.index(diagnostic, failure_check)
    require(
        read < read_error < read_merge < read_log < enabled < launch
        < merge < failure_check < log,
        direction + " must report checked configuration errors and aggregate detector status in order",
    )
    require(
        'nvram_match("pppoemwan_enable", "1")' not in caller
        and 'doSystem("/usr/bin/detect.sh")' not in caller
        and "return status;" in caller[log:],
        direction + " must not use an unchecked gate and must return accumulated status",
    )


# The checked matcher is implemented in net_wan.c but consumed by net_ppp.c.
# Keep it externally linked and declared in the shared RC header; a file-local
# static definition compiles with an implicit declaration and fails MIPS link.
require(
    "static int\nget_nvram_match_checked_status(" not in WAN
    and "\nint\nget_nvram_match_checked_status(" in WAN
    and "int get_nvram_match_checked_status(const char *param_name," in RC_HEADER
    and "const char *expected, int *matches);" in RC_HEADER,
    "checked NVRAM match helper used across net_wan.c/net_ppp.c must be externally linked and declared in rc.h",
)

check_caller(
    "wan_up_internal_with_route_status(char *wan_ifname, int unit,",
    "WAN-up",
    "WAN PPPoE-MWAN detection incomplete",
    "else if (pppoemwan_enabled)",
)
check_caller(
    "wan_down_internal(char *wan_ifname, int unit, int is_static,",
    "WAN-down",
    "WAN PPPoE-MWAN reconfiguration incomplete",
    "if (pppoemwan_status == 0 && pppoemwan_enabled)",
)

ppp_route_restore = function_body(
    PPP, "preset_wan_ppp_routes(char *ppp_ifname, int unit)"
)
mwan_read = ppp_route_restore.index(
    "pppoemwan_status = get_nvram_match_checked_status("
)
mwan_read_error = ppp_route_restore.index(
    "if (pppoemwan_status != 0)", mwan_read
)
mwan_read_merge = ppp_route_restore.index(
    "status = route_status_accumulate(status, pppoemwan_status);",
    mwan_read_error,
)
legacy_gate = ppp_route_restore.index(
    "route_status_legacy_ppp_default_route_add_allowed(",
    mwan_read_error,
)
primary_read = ppp_route_restore.index(
    'get_wan_unit_value_int_status(unit, "primary", &primary)', legacy_gate
)
legacy_add = ppp_route_restore.index(
    'route_add(ppp_ifname, 1, "0.0.0.0", "0.0.0.0", "0.0.0.0")',
    primary_read,
)
static_restore = ppp_route_restore.index(
    "add_static_wan_routes(ppp_ifname)", legacy_add
)
require(
    mwan_read < mwan_read_error < mwan_read_merge < legacy_gate
    < primary_read < legacy_add < static_restore
    and '"pppoemwan_enable", "1", &pppoemwan_enabled' in
        ppp_route_restore[mwan_read:mwan_read + 160]
    and "skipping legacy PPP default-route restoration" in ppp_route_restore
    and "cannot read PPPoE-MWAN enable setting before restoring PPP routes" in ppp_route_restore
    and "test_pppoe_mwan_does_not_restore_a_legacy_peer_default_route" in
        (RC / "tests/route_status_policy.c").read_text(),
    "PPP-down must not reinstall a legacy default through a disconnected MWAN peer and must still restore independent static routes",
)

# The read-only mode validates dependencies and all shell-level launch
# inputs before C stops the old PPPD set. It must not require RC's deferred
# /tmp/ppp directory or mutate interfaces/credential files.
cleanup_mode = MWAN.index('if [ "$MWAN_CLEANUP_ONLY" -eq 1 ]; then')
required_tools = MWAN.index("for mwan_command in nvram ip ifconfig cat awk chmod mv rm stat base64; do")
pppd_preflight = MWAN.index("if [ ! -f /usr/sbin/pppd ] || [ ! -x /usr/sbin/pppd ]; then")
config_keys = (
    "pppoesync_enable", "pppoe_num", "vlan_filter", "vlan_vid_cpu",
    "wan_pppoe_username", "wan_pppoe_passwd", "wan_pppoe_mtu", "wan_pppoe_mru",
)
snapshot_call = "nvram get_snapshot_checked -- " + " ".join(config_keys)
snapshot_read = MWAN.index(snapshot_call)
snapshot_field_count = MWAN.index('[ "$mwan_snapshot_field_count" -eq 8 ]', snapshot_read)
decoded_fields = (
    'mwan_decode_snapshot_field "$mwan_sync_encoded"',
    'mwan_decode_snapshot_field "$mwan_ppp_num_encoded"',
    'mwan_decode_snapshot_field "$mwan_vlan_enable_encoded"',
    'mwan_decode_snapshot_field "$mwan_vlan_id_encoded"',
    'mwan_decode_snapshot_field "$mwan_username_encoded"',
    'mwan_decode_snapshot_field "$mwan_password_encoded"',
    'mwan_decode_snapshot_field "$mwan_mtu_encoded"',
    'mwan_decode_snapshot_field "$mwan_mru_encoded"',
)
decoded_positions = [MWAN.index(token, snapshot_field_count) for token in decoded_fields]
config_validation = MWAN.index('if PPP_COUNT="$(mwan_uint_normalize "$PPP_NUM" 3)"; then :; else')
username_quote = MWAN.index('if quoted_user="$(mwan_pppd_quote "$userid")"; then :; else')
password_quote = MWAN.index('if quoted_pass="$(mwan_pppd_quote "$userpw")"; then :; else')
parent_mac_read = MWAN.index('if base_mac="$(cat "/sys/class/net/$ethname/address")"; then :; else')
parent_mac_validate = MWAN.index('case "$base_mac" in')
parent_mac_invalid = MWAN.index('mwan_die 2 "invalid base MAC address for $ethname"')
preflight_only = MWAN.index('if [ "$MWAN_PREFLIGHT_ONLY" -eq 1 ]; then')
preflight_only_end = MWAN.index("\nfi", preflight_only)
ppp_directory_preflight = MWAN.index('if [ ! -d /tmp/ppp ] || [ -L /tmp/ppp ]; then')
first_cleanup = MWAN.index("mwan_cleanup_interfaces || :", ppp_directory_preflight)
require(
    cleanup_mode < required_tools < pppd_preflight < snapshot_read
    and MWAN.count(snapshot_call) == 1
    and "nvram get_checked" not in MWAN
    and "nvram get " not in MWAN
    and snapshot_read < snapshot_field_count < min(decoded_positions)
    and decoded_positions == sorted(decoded_positions)
    and max(decoded_positions) < config_validation < username_quote < password_quote
    < parent_mac_read < parent_mac_validate < parent_mac_invalid < preflight_only
    < ppp_directory_preflight < first_cleanup
    and '[ "$#" -eq 2 ] && [ "$1" = "--rc-lifecycle-locked" ] && [ "$2" = "--preflight" ]' in MWAN
    and "exit 0" in MWAN[preflight_only:preflight_only_end]
    and 'mwan_die 127 "required command not found: $mwan_command"' in MWAN
    and 'mwan_die 127 "required command not executable: /usr/sbin/pppd"' in MWAN
    and "PPPoE-MWAN read-only configuration preflight works before the private PPP directory exists: PASS" in MWAN_TEST
    and "PPPoE-MWAN read-only configuration preflight preserves old interfaces and credentials: PASS" in MWAN_TEST
    and "PPPoE-MWAN preflight and startup checked NVRAM failures preserve prior sessions and fail closed: PASS" in MWAN_TEST
    and "PPPoE-MWAN preflight rejects invalid PPP count before replacing existing sessions: PASS" in MWAN_TEST
    and "PPPoE-MWAN preflight rejects unsafe credentials before replacing existing sessions: PASS" in MWAN_TEST
    and "PPPoE-MWAN preflight rejects unsafe password before replacing existing sessions: PASS" in MWAN_TEST
    and "PPPoE-MWAN preflight rejects invalid VLAN selector before replacing existing sessions: PASS" in MWAN_TEST
    and "PPPoE-MWAN preflight rejects missing parent MAC before replacing existing sessions: PASS" in MWAN_TEST
    and "PPPoE-MWAN preflight-only mode rejects missing required applets before state changes: PASS" in MWAN_TEST
    and "PPPoE-MWAN requires base64 before reading startup state: PASS" in MWAN_TEST
    and "PPPoE-MWAN rejects truncated, invalid-base64, empty-field and extra-field snapshots before side effects: PASS" in MWAN_TEST
    and "PPPoE-MWAN cleanup-only mode remains operational without the PPPD executable: PASS" in MWAN_TEST,
    "preflight must validate all shell launch input before destructive teardown",
)

# RC validates executable type, then helper dependencies, before teardown/fencing.
wan_ppp_launch = function_body(PPP, "launch_wan_pppd_locked(int unit, int wan_proto,")
rc_pppd_preflight = 'ppp_wan_executable_preflight_status("/usr/sbin/pppd")'
rc_mwan_executable = 'ppp_wan_executable_preflight_status("/usr/bin/mwan.sh")'
rc_mwan_preflight_call = 'launch_status = eval("/usr/bin/mwan.sh",'
rc_pppd_pos = wan_ppp_launch.index(rc_pppd_preflight)
rc_mwan_executable_pos = wan_ppp_launch.index(rc_mwan_executable)
rc_preflight_call_pos = wan_ppp_launch.index(rc_mwan_preflight_call)
rc_stop_pos = wan_ppp_launch.index("kill_services(svcs_pppd, 5, 1)")
rc_generation_pos = wan_ppp_launch.index(
    "ppp_wan_session_generation_change(&callback_generation)"
)
require(
    '"--rc-lifecycle-locked", "--preflight"' in wan_ppp_launch[rc_preflight_call_pos:rc_stop_pos]
    and 'if (launch_status != 0)' in wan_ppp_launch[rc_preflight_call_pos:rc_stop_pos]
    and 'return -1;' in wan_ppp_launch[rc_preflight_call_pos:rc_stop_pos]
    and rc_pppd_pos < rc_mwan_executable_pos < rc_preflight_call_pos
    < rc_stop_pos < rc_generation_pos,
    "RC must validate PPPD and helper paths, then shell dependencies, before stop and callback fencing",
)

# The callback-state lock/read path is also a launch prerequisite. Exercise it
# while the current session is still intact, not after killing the old PPPD set.
state_preflight = function_body(PPP, "ppp_wan_session_state_preflight(void)")
state_lock = state_preflight.index("ppp_wan_session_state_lock(&current_generation, 1)")
state_next = state_preflight.index("ppp_callback_generation_next(current_generation, &next_generation)")
state_error_unlock = state_preflight.index("ppp_wan_session_state_unlock(fd)", state_next)
state_errno_restore = state_preflight.index("errno = saved_errno", state_error_unlock)
state_success_unlock = state_preflight.rindex("ppp_wan_session_state_unlock(fd)")
state_preflight_call = "ppp_wan_session_state_preflight()"
state_preflight_pos = wan_ppp_launch.index(state_preflight_call)
l2tp_stop_pos = wan_ppp_launch.index("kill_services(svcs, 5, 1)")
pppd_stop_pos = wan_ppp_launch.index("kill_services(svcs_pppd, 5, 1)")
require(
    state_lock < state_next < state_error_unlock < state_errno_restore < state_success_unlock
    and "saved_errno = errno ? errno : ERANGE" in state_preflight
    and "ppp_wan_session_generation_change" not in state_preflight
    and "ppp_callback_state_file_publish" not in state_preflight
    and rc_preflight_call_pos < state_preflight_pos
    < l2tp_stop_pos < pppd_stop_pos < rc_generation_pos
    and "PPP options directory readiness rejects symlink and non-directory paths: PASS" in PPP_OPTIONS_TEST
    and "PPP callback generation overflow is rejected before lifecycle replacement: PASS" in PPP_CALLBACK_STATE_TEST,
    "callback-state preflight must validate that generation can advance and release its lock before L2TP or PPPD teardown without publishing",
)


# Distinguish expected PPP disappearance from a real inspection failure.
require(
    'MWAN_SYS_CLASS_NET="${MWAN_SYS_CLASS_NET:-/sys/class/net}"' in DETECT
    and 'mwan_get_ppp_ipv4()' in DETECT
    and '[ -d "$MWAN_SYS_CLASS_NET/$iface" ] || return 1' in DETECT
    and 'if [ -d "$MWAN_SYS_CLASS_NET/$iface" ]; then' in DETECT
    and 'mwan_fail "$rc" "ifconfig $iface"' in DETECT
    and 'return 0\n\telse\n\t\trc=$?\n\tfi' in DETECT[
        DETECT.index("mwan_get_ppp_ipv4() {"):DETECT.index("mwan_parse_rule()")
    ]
    and DETECT.count('if mwan_get_ppp_ipv4 "ppp$count"; then') == 1
    and "PPP_IPS=()" in DETECT
    and 'PPP_IPS[i]="$ppp_ip"' in DETECT
    and 'ppp_ip="${PPP_IPS[i]:-}"' in DETECT
    and "PPPoE-MWAN uses one PPP address snapshot for multipath and per-peer routes: PASS" in DETECT_TEST,
    "each PPP peer must use one validated address snapshot for all route planes",
)
require(
    "PPPoE-MWAN probes independent peers but fails closed before publishing policy on an unreadable live peer: PASS" in DETECT_TEST
    and "ifconfig ran for an interface absent from sysfs" in DETECT_TEST,
    "PPP interface presence/error regression cases are missing",
)

inventory_loop_start = DETECT.index("PPP_IPS=()")
inventory_loop_end = DETECT.index("\n# Do not expose a partial policy", inventory_loop_start)
inventory_guard_start = DETECT.index('if [ "$MWAN_STATUS" -ne 0 ]; then', inventory_loop_end)
inventory_guard_end = DETECT.index("\nfi", inventory_guard_start)
first_route_publication = DETECT.index(
    'mwan_run_checked ip route replace default via "$ppp_ip"',
    inventory_guard_end,
)
require(
    inventory_loop_start < inventory_loop_end < inventory_guard_start
    < inventory_guard_end < first_route_publication
    and 'mwan_run ip route flush cache' in DETECT[inventory_guard_start:inventory_guard_end]
    and 'exit "$MWAN_STATUS"' in DETECT[inventory_guard_start:inventory_guard_end]
    and '[ ! -s "$RULES" ] || fail \'incomplete peer inventory published a private fwmark selector\'' in DETECT_TEST
    and '[ ! -s "$ROUTES" ] || fail \'incomplete peer inventory published a private route table\'' in DETECT_TEST
    and "incomplete peer inventory published firewall rules" in DETECT_TEST,
    "an incomplete PPP snapshot must abort before any new route, selector or firewall policy is published",
)


require(
    'active_count=0' in DETECT
    and 'active_count=$((active_count + 1))' in DETECT
    and 'if [ "$active_count" -eq 0 ]; then' in DETECT
    and "leaving main default route unchanged" in DETECT
    and "MWAN_MAIN_ROUTE_PROTOCOL=242" in DETECT
    and 'route_replace=(route replace default proto "$MWAN_MAIN_ROUTE_PROTOCOL" scope global)' in DETECT
    and "mwan_parse_owned_main_default_route()" in DETECT
    and "mwan_cleanup_owned_main_default_routes()" in DETECT
    and "ip -4 -o route show default" in DETECT
    and 'ip -4 "${MWAN_DEFAULT_ROUTE_DELETE_ARGS[@]}"' in DETECT
    and 'if [ -z "${PPP_IPS[if_value]:-}" ]; then' in DETECT
    and "PPPoE-MWAN removes only its tagged main default and preserves the independent WAN default when no PPP peers are active: PASS" in DETECT_TEST
    and "PPPoE-MWAN cleanup preserves an untagged independent PPP default: PASS" in DETECT_TEST
    and "PPPoE-MWAN cleanup fails closed on malformed ownership-tagged defaults: PASS" in DETECT_TEST
    and "PPPoE-MWAN cleanup propagates tagged main-default deletion failures: PASS" in DETECT_TEST
    and "PPPoE-MWAN skips static-client marks for unavailable PPP peers: PASS" in DETECT_TEST
    and r"--set-mark\t22" in DETECT_TEST,
    "owned main default routes must be tagged and selectively removed without deleting independent PPP/WAN defaults",
)


# The firewall rebuild also invokes this detector before WAN protocol clients
# are launched. Its command result must not disappear at this third call site.
firewall_reconcile = function_body(FIREWALL, "start_firewall_ex_locked(void)")
mwan_gate = "if (is_pppoemwan_enabled)"
mwan_preflight = 'status = firewall_read_enabled_setting("pppoemwan_enable", &is_pppoemwan_enabled);'
mwan_call = 'hook_error = firewall_log_command_failure("PPPoE-MWAN detection",'
mwan_merge = "status = rc_first_service_start_status(status, hook_error);"
firewall_entry = function_body(FIREWALL, "start_firewall_ex(void)")
firewall_lock = firewall_entry.index("firewall_lifecycle_lock_acquire()")
firewall_worker = firewall_entry.index("status = start_firewall_ex_locked();")
firewall_unlock = firewall_entry.index("firewall_lifecycle_lock_release(lock_fd)")
require(firewall_lock < firewall_worker < firewall_unlock, "firewall rebuild must serialize the entire worker transaction")
mwan_call_pos = firewall_reconcile.find(mwan_call)
mwan_merge_pos = firewall_reconcile.find(mwan_merge, mwan_call_pos)
mwan_preflight_pos = firewall_reconcile.find(mwan_preflight)
mwan_sysctl_pos = firewall_reconcile.find(
    'set_interface_conf_int("ipv4", man_if, "rp_filter", i_rp)'
)
mwan_gate_pos = firewall_reconcile.find(mwan_gate)
require(
    mwan_preflight_pos >= 0
    and mwan_sysctl_pos > mwan_preflight_pos
    and mwan_gate_pos > mwan_sysctl_pos
    and mwan_call_pos > mwan_gate_pos
    and mwan_merge_pos > mwan_call_pos
    and 'nvram_match("pppoemwan_enable", "1")' not in firewall_reconcile,
    "firewall rebuild must check the PPPoE-MWAN toggle before sysctls and aggregate detector status",
)
require(
    'doSystem("/usr/bin/detect.sh");' not in firewall_reconcile,
    "firewall rebuild must not discard a PPPoE-MWAN detector result",
)

flush_helper_start = DETECT.index("mwan_flush_fail()")
flush_helper_end = DETECT.index(chr(10), flush_helper_start)
require(
    '[ "$rc" -ne 0 ] || return 0' in DETECT[flush_helper_start:flush_helper_end]
    and "MWAN_FLUSH_FAILED=1" in DETECT[flush_helper_start:flush_helper_end]
    and 'mwan_flush_fail "$rc" "iptables-save -t $table"' in DETECT
    and 'mwan_flush_fail 2 "cannot safely parse $table iptables-save rule"' in DETECT
    and 'mwan_flush_fail "$rc" "iptables -t $table rule deletion"' in DETECT
    and 'MWAN_RULE_TAG="Padavan-PPPoE-MWAN"' in DETECT
    and 'mwan_rule_is_owned()' in DETECT
    and '[ "${MWAN_RULE_ARGS[i+1]}" = "$MWAN_RULE_TAG" ]' in DETECT,
    "snapshot, parse and old-rule deletion failures must poison prior-policy cleanup",
)
preflight_start = DETECT.index('if webrule=$(nvram get_checked pppoemwan_443)')
preflight_end = DETECT.index("mwan_flush_iptables mangle", preflight_start)
ppp_count_read = DETECT.index("if PPP_NUM=$(nvram get_checked pppoe_num)")
require(ppp_count_read < preflight_start < preflight_end,
        "PPP peer count must use a checked NVRAM read before interface setup and policy cleanup")
require(DETECT.count("nvram get_checked") == 6 and "nvram get " not in DETECT,
        "all PPPoE-MWAN detector settings must use the checked NVRAM API")
for marker in (
    'if rulesenable=$(nvram get_checked pppoemwan_rules_x)',
    'if num=$(nvram get_checked pppoemwan_staticnum_x)',
    'if ip_value=$(nvram get_checked "$ipname")',
    'if if_value=$(nvram get_checked "$ifname")',
):
    require(preflight_start < DETECT.index(marker) < preflight_end,
            "all optional multi-WAN NVRAM inputs must be read before cleanup")
require(
    'STATIC_IPS[i]="$ip_value"' in DETECT
    and 'STATIC_INTERFACES[i]="$if_value"' in DETECT
    and 'ip_value="${STATIC_IPS[i]}"' in DETECT
    and 'if_value="${STATIC_INTERFACES[i]}"' in DETECT,
    "static rules must consume the validated preflight snapshot",
)
ipv4_validator_start = DETECT.index("mwan_ipv4_valid() {")
ipv4_validator_end = DETECT.index("mwan_ipv4_from_ifconfig()", ipv4_validator_start)
ipv4_validator = DETECT[ipv4_validator_start:ipv4_validator_end]
require(
    'case "$octet" in 0) ;; 0*) return 1;; esac' in ipv4_validator
    and 'mwan_ipv4_valid "$address" || return 1' in DETECT
    and 'mwan_ipv4_unicast_valid "$ip_value" || mwan_die 2' in DETECT
    and "PPPoE-MWAN rejects octal-ambiguous static IPv4 before policy cleanup: PASS" in DETECT_TEST,
    "static IPv4 input must reject leading-zero octal aliases before old firewall policy is changed",
)
require(
    "mwan_uint_normalize()" in DETECT
    and 'if_value="$(mwan_uint_normalize "$if_value" 3)"' in DETECT
    and 'if [ "$if_value" -lt 1 ] || [ "$if_value" -gt "$PPP_COUNT" ]; then' in DETECT
    and "PPPoE-MWAN normalizes zero-padded static peer indexes to the generated fwmark: PASS" in DETECT_TEST
    and "PPPoE-MWAN rejects zero-based static peer indexes before policy cleanup: PASS" in DETECT_TEST
    and "PPPoE-MWAN rejects unconfigured static peer indexes before policy cleanup: PASS" in DETECT_TEST,
    "static PPPoE-MWAN client indexes must be canonical 1-based references to a configured PPP peer",
)
require(
    "mwan_run_checked()" in DETECT
    and "mwan_rollback_new_policy()" in DETECT
    and DETECT.index('mwan_run_checked ip route replace default via')
        < DETECT.index('mwan_run_checked ip rule add')
        < DETECT.index('mwan_run iptables -t mangle -A PREROUTING -i br0 -m comment --comment "$MWAN_RULE_TAG" -s "$lan_cidr"')
    and "if [ \"$MWAN_STATUS\" -ne 0 ]; then" in DETECT
    and "PPPoE-MWAN private route-table failure rolls back before publishing marks or main default: PASS" in DETECT_TEST
    and "PPPoE-MWAN fwmark-rule failure removes orphan tables and blocks partial policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN firewall failure rolls back peer tables before publishing main default: PASS" in DETECT_TEST,
    "PPPoE-MWAN must publish private routes/rules before marks and rollback partial setup",
)
require(
    "mwan_ipv4_mask_from_ifconfig()" in DETECT
    and "mwan_ipv4_prefix_from_netmask()" in DETECT
    and 'lanmask=$(mwan_ipv4_mask_from_ifconfig "$bridge")' in DETECT
    and 'lanprefix=$(mwan_ipv4_prefix_from_netmask "$lanmask")' in DETECT
    and 'lan_cidr="$lanip/$lanprefix"' in DETECT
    and DETECT.count('-s "$lan_cidr"') == 2
    and '"$lanip/24"' not in DETECT
    and "PPPoE-MWAN uses the configured /16 LAN subnet for mangle and NAT rules: PASS" in DETECT_TEST
    and '[ "$prefix" -gt 0 ] || return 1' in DETECT
    and "PPPoE-MWAN rejects non-contiguous bridge netmasks before policy cleanup: PASS" in DETECT_TEST
    and "mwan_ipv4_unicast_valid()" in DETECT
    and 'mwan_ipv4_unicast_valid "$lanip"' in DETECT
    and 'mwan_ipv4_unicast_valid "$ip_value"' in DETECT
    and 'if mwan_ipv4_unicast_valid "$ppp_ip"; then' in DETECT
    and "PPPoE-MWAN rejects an unspecified bridge netmask before old policy cleanup: PASS" in DETECT_TEST
    and "PPPoE-MWAN rejects an unspecified bridge address before old policy cleanup: PASS" in DETECT_TEST
    and "PPPoE-MWAN rejects multicast static-client addresses before old policy cleanup: PASS" in DETECT_TEST
    and "PPPoE-MWAN ignores unusable PPP local addresses when building policy routes: PASS" in DETECT_TEST,
    "multi-WAN firewall rules must use the active contiguous LAN netmask rather than assuming /24",
)
require(
    "PPPoE-MWAN PPP count read failure preserves the old policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN 443 selector read failure preserves the old policy: PASS" in DETECT_TEST    and "PPPoE-MWAN static-rule enable read failure preserves the old policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN static-rule count read failure preserves the old policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN static-IP read failure preserves the old policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN static-interface read failure preserves the old policy: PASS" in DETECT_TEST,
    "NVRAM preflight failure matrix is incomplete",
)
policy_index = DETECT[DETECT.index("mwan_policy_rule_index()"):DETECT.index("mwan_cleanup_policy_routes()")]
require(
    "from[[:space:]]+all[[:space:]]+fwmark" in policy_index
    and 'table="${BASH_REMATCH[3]}"' in policy_index
    and 'expected_mark_value=$((10#2${suffix}))' in policy_index
    and "[[:space:]]+proto[[:space:]]+" in policy_index
    and ("[[:space:]]*$" + chr(39)) in policy_index
    and "PPPoE-MWAN recognizes iproute2 proto-tagged policy rules: PASS" in DETECT_TEST
    and "PPPoE-MWAN numeric rule inventory resolves configured table aliases: PASS" in DETECT_TEST,
    "managed policy-rule matching must require the exact generated fwmark/table pair",
)
route_cleanup_start = DETECT.index("mwan_cleanup_policy_routes()")
route_cleanup_end = DETECT.index("# Keep the shared /tmp/lock presence convention", route_cleanup_start)
route_cleanup = DETECT[route_cleanup_start:route_cleanup_end]
require(
    "ip -4 -N rule show" in route_cleanup
    and 'ip rule del fwmark "$mark" table "$table"' in route_cleanup
    and 'ip route flush table "$table"' in route_cleanup
    and route_cleanup.index('ip route flush table "$table"')
        < route_cleanup.index('ip rule del fwmark "$mark" table "$table"'),
    "a failed private-table flush must retain its rule so a later WAN event can retry cleanup",
)
require(
    "PPPoE-MWAN failed table flush retains ownership for a successful retry: PASS" in DETECT_TEST,
    "failed private-table cleanup must retain ownership and pass a later retry",
)
require(
    "ip -4 -N rule show" in route_cleanup
    and 'ip rule del fwmark "$mark" table "$table"' in route_cleanup
    and 'ip route flush table "$table"' in route_cleanup
    and "mwan_cleanup_policy_routes" in DETECT
    and 'mwan_run_checked ip route replace default via "$ppp_ip" dev "ppp$count" table "$table"' in DETECT
    and "PPPoE-MWAN repeated WAN events replace rules and gateways idempotently: PASS" in DETECT_TEST
    and "PPPoE-MWAN peer-down removes the disconnected peer policy route: PASS" in DETECT_TEST,
    "PPPoE-MWAN WAN transitions must retire stale per-peer rules/tables and replace current gateways",
)
require(
    "PPPoE-MWAN policy-rule cleanup failure blocks new policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN policy-table cleanup failure blocks new policy: PASS" in DETECT_TEST,
    "per-peer route cleanup failure must fail closed before the new firewall policy",
)
require(
    "mwan_policy_table_index()" in DETECT
    and "mwan_cleanup_orphan_policy_tables()" in DETECT
    and "ip -4 -N route show table all" in DETECT
    and 'mwan_policy_table_index "$table"' in DETECT
    and 'mwan_flush_fail "$rc" "ip -4 -N route show table all"' in DETECT
    and "PPPoE-MWAN route-table inventory failure blocks new policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN orphan private-table recovery after rollback failure: PASS" in DETECT_TEST,
    "orphaned reserved PPPoE-MWAN tables must be discoverable and fail closed when route inventory is unavailable",
)
rollback_start = DETECT.index("mwan_rollback_new_policy() {")
rollback_end = DETECT.index(
    "# Keep the shared /tmp/lock presence convention", rollback_start
)
rollback_body = DETECT[rollback_start:rollback_end]
require(
    rollback_body.index("mwan_cleanup_orphan_policy_tables")
        < rollback_body.index("mwan_cleanup_policy_routes"),
    "partial-policy rollback must retry orphan table discovery before removing selectors",
)
require(
    'mwan_flush_iptables mangle\nmwan_flush_iptables nat\nmwan_cleanup_orphan_policy_tables\nmwan_cleanup_policy_routes' in DETECT,
    "normal WAN reconciliation must retire orphan route tables before policy publication",
)

flush_start = DETECT.index("mwan_flush_iptables mangle")
flush_gate = DETECT.index('if [ "$MWAN_FLUSH_FAILED" -ne 0 ]; then', flush_start)
new_policy_start = DETECT.index(chr(10) + "last=1", flush_start)
require(
    DETECT.index("mwan_flush_iptables nat", flush_start) < flush_gate
    and flush_gate < DETECT.index('mwan_run ip route flush cache', flush_gate)
    and DETECT.index('exit "$MWAN_STATUS"', flush_gate) < new_policy_start,
    "both owned-rule tables must be cleaned before cache flush and abort before new policy",
)
iptables_add_lines = [
    line.strip() for line in DETECT.splitlines()
    if line.strip().startswith("mwan_run iptables")
]
require(
    len(iptables_add_lines) == 7
    and all('--comment "$MWAN_RULE_TAG"' in line for line in iptables_add_lines),
    "every newly generated multi-WAN iptables rule must carry the exact owner marker",
)
mangle_prerouting_lines = [
    line.strip() for line in DETECT.splitlines()
    if line.strip().startswith("mwan_run iptables -t mangle -A PREROUTING")
]
require(
    len(mangle_prerouting_lines) == 5
    and all(" -i br0 " in line for line in mangle_prerouting_lines)
    and "PPPoE-MWAN limits every managed mangle PREROUTING classifier to br0 ingress: PASS" in DETECT_TEST,
    "all connection-mark classifiers and restoration must be restricted to LAN bridge ingress",
)
require(
    "PPPoE-MWAN mangle snapshot failure blocks new policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN NAT snapshot failure blocks new policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN old-rule deletion failure blocks new policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN malformed saved rule blocks new policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN cleanup deletes only rules with the exact owner comment: PASS" in DETECT_TEST,
    "PPPoE-MWAN cleanup fail-closed regression matrix is incomplete",
)

require(
    "MWAN_LOCK_WAIT_LIMIT=30" in DETECT
    and 'if [ "$MWAN_LOCK_WAITED" -ge "$MWAN_LOCK_WAIT_LIMIT" ]; then' in DETECT
    and 'timed out after ${MWAN_LOCK_WAIT_LIMIT}s' in DETECT
    and 'if [ "$MWAN_LOCK_OWNED" -eq 1 ]' in DETECT
    and "PPPoE-MWAN lock contention is bounded and foreign lock preserved: PASS" in DETECT_TEST,
    "PPPoE-MWAN lock contention must be bounded and a foreign/stale lock left untouched",
)

lock_exit = function_body(DETECT, "mwan_exit()")
require(
    'if rmdir "$MWAN_LOCK_RECOVERY_DIR" >/dev/null 2>&1; then' in lock_exit
    and 'mwan_log "failed to release lock-recovery guard $MWAN_LOCK_RECOVERY_DIR"' in lock_exit
    and '[ "$rc" -ne 0 ] || rc=1' in lock_exit
    and "PPPoE-MWAN exit trap reports failed stale-lock recovery guard cleanup: PASS" in DETECT_TEST,
    "lock exit trap must report a recovery-guard cleanup failure and preserve a failing exit status",
)


config_keys = (
    "pppoesync_enable", "pppoe_num", "vlan_filter", "vlan_vid_cpu",
    "wan_pppoe_username", "wan_pppoe_passwd", "wan_pppoe_mtu", "wan_pppoe_mru",
)
snapshot_call = "nvram get_snapshot_checked -- " + " ".join(config_keys)
require(
    MWAN.count(snapshot_call) == 1
    and "nvram get_checked" not in MWAN
    and "nvram get " not in MWAN,
    "multi-WAN must read all eight ordered startup values from one checked NVRAM transaction",
)
require(sum(1 for line in MWAN_TEST.splitlines() if line.startswith("check_nvram_failure ")) == 8,
        "multi-WAN must inject failure for each of its eight NVRAM inputs")
require("PPPoE-MWAN preflight and startup checked NVRAM failures preserve prior sessions and fail closed: PASS" in MWAN_TEST,
        "checked multi-WAN NVRAM failure-preservation regression is missing")
# Keep shell-generated PPP options consistent with the safe RC C writer.
require(
    "umask 077" in MWAN
    and "mwan_pppd_quote()" in MWAN
    and 'options_file="/tmp/ppp/options.wan$count"' in MWAN
    and 'options_tmp="/tmp/ppp/.options.wan$count.$$"' in MWAN
    and 'if [ -L "$options_file" ]; then' in MWAN
    and 'if [ -e "$options_file" ] && [ ! -f "$options_file" ]; then' in MWAN
    and 'chmod 600 "$options_tmp"' in MWAN
    and 'mv -f "$options_tmp" "$options_file"' in MWAN
    and "printf 'user %s\\n' \"$quoted_user\"" in MWAN
    and "printf 'password %s\\n' \"$quoted_pass\"" in MWAN
    and 'if /usr/sbin/pppd file "$options_file"; then :; else' in MWAN
    and 'base_mac_suffix=$((0x${base_mac##*:}))' in MWAN
    and 'mac_suffix_value=$(((mac_suffix_value + 1) % 256))' in MWAN
    and '[ "$mac_suffix_value" -eq "$base_mac_suffix" ]' in MWAN
    and 'echo "user $userid' not in MWAN
    and "/tmp/ppp/options.wan0" not in MWAN,
    "multi-WAN must quote credentials, atomically publish private per-session files, and retain command failures",
)
require(
    "PPPoE-MWAN quotes PPP credentials without altering their value: PASS" in MWAN_TEST
    and "PPPoE-MWAN rejects line-injected PPP credentials before launch: PASS" in MWAN_TEST
    and "PPPoE-MWAN avoids reusing a parent MAC suffix: PASS" in MWAN_TEST
    and "PPPoE-MWAN preserves the virtual MAC sequence for an unused parent suffix: PASS" in MWAN_TEST
    and "PPPoE-MWAN preserves first PPPD launch failure after later success: PASS" in MWAN_TEST
    and "PPPoE-MWAN unlinks stale credential symlinks without following targets before replacement: PASS" in MWAN_TEST
    and "PPPoE-MWAN fails closed on stale non-regular credential paths before creating interfaces or launching PPPD: PASS" in MWAN_TEST
    and "PPPoE-MWAN credential cleanup refuses non-regular paths and continues independent removals: PASS" in MWAN_TEST
    and "PPPoE-MWAN enforces callback generation argument before side effects: PASS" in MWAN_TEST,
    "multi-WAN regression must cover credential escaping/injection, partial launch and symlink paths",
)


# Reserved-name ownership is checked before teardown and before any new add.
require(
    "mwan_preflight_reserved_interfaces()" in MWAN
    and "mwan_interface_owned_by_helper" in MWAN
    and 'mwan_die "$MWAN_STATUS" "reserved PPPoE-MWAN interface preflight failed"' in MWAN
    and "mwan_reserved_slots_clear()" in MWAN
    and 'mwan_die "$MWAN_STATUS" "requested PPPoE-MWAN interface slots are not empty after cleanup"' in MWAN,
    "reserved macvlan names must be validated before RC teardown and remain empty after cleanup",
)
shell_cleanup_start = MWAN.index("mwan_cleanup_interfaces() {")
shell_cleanup_end = MWAN.index("# Remove stale credential-bearing PPP options files", shell_cleanup_start)
shell_cleanup_body = MWAN[shell_cleanup_start:shell_cleanup_end]
require(
    shell_cleanup_body.index("mwan_interface_owned_by_helper") < shell_cleanup_body.index('ip link del "$mwan_cleanup_name"')
    and "preserving $mwan_cleanup_name: PPPoE-MWAN ownership not verified" in shell_cleanup_body
    and 'ip -d link show dev "$mwan_interface_check_name"' in MWAN
    and "stat -c '%a %h %s' \"$mwan_legacy_file\"" in MWAN,
    "cleanup must prove kernel macvlan type and exact safe ownership before deletion",
)
shell_create = MWAN.index('if ip link add link "$ethname" "$macvlan" type macvlan; then :; else')
shell_tag_write = MWAN.index('mwan_expected_alias="$MWAN_INTERFACE_ALIAS_PREFIX$macvlan"', shell_create)
shell_tag_readback = MWAN.index('[ "$mwan_actual_alias" = "$mwan_expected_alias" ]', shell_tag_write)
shell_configure = MWAN.index('if ifconfig "$macvlan" hw ether', shell_tag_readback)
require(
    shell_create < shell_tag_write < shell_tag_readback < shell_configure
    and "MWAN_INTERFACE_ALIAS_PREFIX=padavan-pppoe-mwan-v1:" in MWAN
    and "for mwan_command in nvram ip ifconfig cat awk chmod mv rm stat base64; do" in MWAN,
    "new devices must be tagged and read back before any MAC/interface setup",
)
for marker in (
    "PPPoE-MWAN read-only preflight accepts a private exact legacy macvlan association: PASS",
    "PPPoE-MWAN preflight preserves and rejects foreign interface aliases: PASS",
    "PPPoE-MWAN preflight rejects non-macvlan reserved-name collisions: PASS",
    "PPPoE-MWAN checks configured slots again after old-interface cleanup: PASS",
    "PPPoE-MWAN tags new macvlans before configuration and PPPD: PASS",
    "PPPoE-MWAN rolls back new macvlans when alias readback fails: PASS",
    "PPPoE-MWAN cleanup removes an exactly tagged macvlan: PASS",
    "PPPoE-MWAN cleanup removes legacy macvlan with exact private nic association: PASS",
    "PPPoE-MWAN cleanup preserves macvlans carrying foreign aliases: PASS",
    "PPPoE-MWAN cleanup preserves untagged macvlans with mismatched nic association: PASS",
    "PPPoE-MWAN cleanup preserves untagged macvlans with insecure options files: PASS",
    "PPPoE-MWAN cleanup preserves non-macvlan reserved-name collisions: PASS",
    "PPPoE-MWAN removes only its tagged main default and preserves the independent WAN default when no PPP peers are active: PASS",
):
    require(marker in MWAN_TEST or marker in DETECT_TEST,
            "PPPoE-MWAN ownership/empty-peer regression missing: " + marker)


mwan_cleanup = function_body(WAN, "stop_pppoe_mwan_interfaces(void)")
mwan_eval = mwan_cleanup.index('cleanup_status = eval("/usr/bin/mwan.sh"')
mwan_errno = mwan_cleanup.index(
    "saved_errno = rc_service_eval_failure_errno(cleanup_status, errno);",
    mwan_eval,
)
mwan_log = mwan_cleanup.index("logmessage(", mwan_errno)
mwan_restore = mwan_cleanup.index("errno = saved_errno;", mwan_log)
require(
    mwan_eval < mwan_errno < mwan_log < mwan_restore
    and "(cleanup_status > 0 ? cleanup_status : EIO)" not in mwan_cleanup,
    "PPPoE-MWAN cleanup must not treat the wait status as errno",
)

rpl2tp_start = function_body(PPP, "start_rpl2tp(int unit)")
daemon_start = 'status = eval("/usr/sbin/l2tpd");'
daemon_errno_clear = rpl2tp_start.index("errno = 0;", rpl2tp_start.index("l2tp_config_file_publish("))
daemon_start_at = rpl2tp_start.index(daemon_start)
daemon_errno_capture = rpl2tp_start.index(
    "saved_errno = rc_service_eval_failure_errno(status, errno);",
    daemon_start_at,
)
daemon_log = rpl2tp_start.index("rp-l2tp daemon launch failed", daemon_errno_capture)
daemon_errno_restore = rpl2tp_start.index("errno = saved_errno;", daemon_log)
daemon_return = rpl2tp_start.index("return status;", daemon_errno_restore)
require(
    daemon_errno_clear < daemon_start_at < daemon_errno_capture
    < daemon_log < daemon_errno_restore < daemon_return,
    "RPL2TP daemon eval must clear stale errno, normalize wait failure and restore errno after diagnostics",
)
session_start = 'status = eval("/usr/sbin/l2tp-control", "start-session 0.0.0.0");'
session_errno_clear = rpl2tp_start.rindex("errno = 0;", 0, rpl2tp_start.index(session_start))
session_gate = rpl2tp_start.index(session_start)
session_errno_capture = rpl2tp_start.index(
    "saved_errno = rc_service_eval_failure_errno(status, errno);",
    session_gate,
)
cleanup_gate = rpl2tp_start.index("if (xl2tpd_start_policy_rpl2tp_failure_requires_cleanup(status))", session_gate)
cleanup_call = rpl2tp_start.index("stop_status = kill_services(svcs_l2tp, 5, 1);", cleanup_gate)
cleanup_result = rpl2tp_start.index("xl2tpd_start_policy_rpl2tp_failure_status(status, stop_status)", cleanup_call)
restore_errno = rpl2tp_start.index("errno = saved_errno;", cleanup_result)
session_log = rpl2tp_start.index("rp-l2tp start-session failed", session_errno_capture)
require(
    session_errno_clear < session_gate < cleanup_gate < session_errno_capture
    < session_log < cleanup_call < cleanup_result < restore_errno
    and "if (stop_status != 0)" in rpl2tp_start[cleanup_call:cleanup_result]
    and "rp-l2tp daemon rollback after session failure was incomplete" in rpl2tp_start,
    "RPL2TP session eval must clear stale errno and preserve its normalized failure across daemon cleanup",
)
require(
    '#include "service_start_status.h"' in PPP
    and '#include "service_start_status.h"' in XL2TP_TEST
    and "test_rpl2tp_eval_wait_status_is_not_errno" in XL2TP_TEST
    and "test_rpl2tp_eval_wait_status_is_not_errno() == 0" in XL2TP_TEST
    and "rc_service_eval_failure_errno(17, errno)" in XL2TP_TEST
    and "rc_service_eval_failure_errno(-1, ENOENT)" in XL2TP_TEST,
    "RPL2TP eval errno regression must compile and cover child wait and syscall failures",
)
require(
    "xl2tpd_start_policy_rpl2tp_failure_requires_cleanup(1)" in XL2TP_TEST
    and "xl2tpd_start_policy_rpl2tp_failure_status(7, EBUSY) == 7" in XL2TP_TEST
    and "xl2tpd_start_policy_rpl2tp_failure_status(0, EBUSY) == EBUSY" in XL2TP_TEST
    and "xl2tpd_start_policy_rpl2tp_failure_requires_cleanup" in XL2TP_POLICY,
    "RPL2TP rollback policy must cover success, session failure and cleanup failure",
)

ppp_launch = function_body(PPP, "launch_wan_pppd_locked(int unit, int wan_proto,")
ppp_launch_compact = "".join(ppp_launch.split())
require(
    'eval("/usr/bin/mwan.sh","--rc-lifecycle-locked",callback_generation_text,ipv6cp_enabled?"1":"0")' in ppp_launch_compact
    and 'fprintf(fp, "ipparam %s\\n", callback_generation_text)' in ppp_launch,
    "multi-WAN launcher must pass the current callback generation into the shell helper",
)
require(
    'MWAN_IPV6CP_ENABLED="$3"' in MWAN
    and 'case "$MWAN_IPV6CP_ENABLED" in' in MWAN
    and 'if [ "$MWAN_IPV6CP_ENABLED" = 1 ]; then' in MWAN
    and "PPPoE-MWAN validates IPv6CP selector before side effects: PASS" in MWAN_TEST
    and "PPPoE-MWAN omits IPv6CP when the checked WAN policy disables it: PASS" in MWAN_TEST,
    "multi-WAN PPP options must honor checked IPv6CP mode instead of enabling it unconditionally",
)

require(
    'MWAN_CALLBACK_GENERATION="$2"' in MWAN
    and 'mwan_uint_normalize "$MWAN_CALLBACK_GENERATION" 20' in MWAN
    and "printf 'ipparam %s\\n' \"$MWAN_CALLBACK_GENERATION\" || exit 1" in MWAN
    and "grep -Fqx 'ipparam 1'" in MWAN_TEST
    and "run_missing_generation()" in MWAN_TEST
    and "run_invalid_generation()" in MWAN_TEST
    and "PPPoE-MWAN enforces callback generation argument before side effects: PASS" in MWAN_TEST,
    "every PPPoE-MWAN link must publish a validated ipparam callback generation",
)

mwan_launch_call = ppp_launch.index(
    'launch_status = eval("/usr/bin/mwan.sh", "--rc-lifecycle-locked",'
)
launch_failure_start = ppp_launch.index(
    "if (launch_status != 0)", mwan_launch_call
)
launch_failure_open = ppp_launch.index("{", launch_failure_start)
launch_failure, _ = braced_body(ppp_launch, launch_failure_open)
mwan_gate_start = launch_failure.index('if (wan_proto != IPV4_WAN_PROTO_L2TP &&')
mwan_gate_open = launch_failure.index("{", mwan_gate_start)
mwan_rollback, _ = braced_body(launch_failure, mwan_gate_open)
mwan_fence = function_body(PPP, "ppp_wan_multiwan_start_rollback_fence(void *context)")
mwan_stop = function_body(PPP, "ppp_wan_multiwan_start_rollback_stop(void *context)")
mwan_rollback_function = function_body(
    PPP, "ppp_wan_multiwan_start_rollback(void *context)"
)
fence_call = mwan_rollback_function.index(
    "vpn_client_pppd_start_policy_rollback_after_fence("
)
fence_check = mwan_rollback_function.index("if (fence_status != 0)")
stop_check = mwan_rollback_function.index("else if (stop_status != 0)")
stop_call = mwan_stop.index("kill_services(services, 5, 1)")
route_cleanup_eval = mwan_stop.index("route_cleanup_status = eval(")
route_cleanup_detector = mwan_stop.index(
    '"/usr/bin/detect.sh", "--cleanup-only"',
    route_cleanup_eval,
)
cleanup_eval = mwan_stop.index("\n\tcleanup_status = eval(", route_cleanup_detector)
cleanup_interfaces = mwan_stop.index(
    '"/usr/bin/mwan.sh", "--rc-lifecycle-locked", "--cleanup"',
    cleanup_eval,
)
rollback_call = launch_failure.index(
    "cleanup_status = ppp_wan_multiwan_start_rollback(NULL)"
)
restore_errno = launch_failure.index("errno = saved_errno;")
require(
    "ppp_wan_session_generation_change(NULL)" in mwan_fence
    and "kill_services(services, 5, 1)" in mwan_stop,
    "multi-WAN rollback must separate callback fencing from the PPPD stop",
)
require(
    fence_call < fence_check < stop_check
    and stop_call < route_cleanup_eval < route_cleanup_detector < cleanup_eval < cleanup_interfaces
    and rollback_call < restore_errno
    and "ppp_wan_multiwan_start_rollback_fence" in mwan_rollback_function
    and "ppp_wan_multiwan_start_rollback_stop" in mwan_rollback_function
    and "PPPD stop and macvlan cleanup skipped" in mwan_rollback_function
    and "launch_mode->multiwan_enabled" in launch_failure[mwan_gate_start:mwan_gate_open]
    and "if (stop_status != 0)" in mwan_stop,
    "partial multi-WAN launch failure must fence callbacks, stop PPPD, then clean macvlans only after stop succeeds",
)
require(
    'MWAN_CLEANUP_ONLY=0' in DETECT
    and '[ "${1:-}" != "--cleanup-only" ] || MWAN_CLEANUP_ONLY=1' in DETECT
    and 'if [ "$MWAN_CLEANUP_ONLY" -eq 1 ]; then' in DETECT
    and "mwan_cleanup_orphan_policy_tables" in DETECT
    and "mwan_cleanup_policy_routes" in DETECT
    and 'exit "$MWAN_STATUS"' in DETECT,
    "detector cleanup-only mode must reuse exact-owner route/firewall cleanup before normal NVRAM/bridge validation",
)
require(
    'bash "$SCRIPT" --cleanup-only' in DETECT_TEST
    and 'export FAIL_NVRAM=pppoe_num FAIL_BR0=1' in DETECT_TEST
    and "cleanup-only mode removed an unrelated policy rule" in DETECT_TEST
    and "cleanup-only mode removed an unrelated route table" in DETECT_TEST,
    "cleanup-only regression must bypass failed config reads without deleting unrelated routes",
)
require(
    "ppp_wan_session_generation_change(NULL)" not in mwan_rollback
    and "kill_services(svcs_pppd, 5, 1)" not in mwan_rollback
    and "else if (ppp_wan_session_generation_change(NULL) != 0)" in launch_failure,
    "multi-WAN rollback must not bypass callback fencing; non-multi-WAN launch failure must still invalidate callbacks",
)


for marker in (
    "trunk/user/rc/src/net_ppp.c",
    "scripts/check_pppoe_mwan_status.py",
    "trunk/user/pppoe/mwan.sh",
    "trunk/user/pppoe/tests/mwan_lifecycle.sh",
):
    require(WORKFLOW.count(f'"{marker}"') >= 2,
            "WAN push/pull triggers are missing " + marker)
require(
    'bash trunk/user/pppoe/tests/mwan_lifecycle.sh "$GITHUB_WORKSPACE"' in WORKFLOW
    and "python3 scripts/check_pppoe_mwan_status.py" in WORKFLOW
    and "bash trunk/user/pppoe/tests/detect_status.sh" in WORKFLOW,
    "WAN workflow must run detector + multi-WAN regressions and source contracts",
)
for marker in (
    "trunk/user/rc/src/net_ppp.c",
    "trunk/user/pppoe/detect.sh",
    "trunk/user/pppoe/tests/detect_status.sh",
    "scripts/check_pppoe_mwan_status.py",
    "trunk/user/pppoe/mwan.sh",
    "trunk/user/pppoe/tests/mwan_lifecycle.sh",
):
    require(f'"{marker}"' in XY_WORKFLOW,
            "XY-C1 push paths must include multi-WAN source and regression")
require(
    "bash -n trunk/user/pppoe/detect.sh" in XY_WORKFLOW
    and "bash trunk/user/pppoe/tests/detect_status.sh" in XY_WORKFLOW
    and 'bash trunk/user/pppoe/tests/mwan_lifecycle.sh "$GITHUB_WORKSPACE"' in XY_WORKFLOW
    and "python3 scripts/check_pppoe_mwan_status.py" in XY_WORKFLOW,
    "XY-C1 workflow must run detector and multi-WAN shell regressions/contracts before firmware build",
)

# An IPv6 teardown error must not short-circuit independent IPv4 route/service cleanup.
wan_down_lifecycle = function_body(
    WAN, "wan_down_internal(char *wan_ifname, int unit, int is_static,"
)
ipv6_call = "ipv6_status = wan6_down(wan_ifname, unit);"
ipv6_merge = "status = route_status_accumulate(status, ipv6_status);"
ipv6_error_check = "if (ipv6_status != 0)"
ipv4_teardown = "identity_status = wan_modem_identity_snapshot_status("
protocol_error = "if (identity_status != 0)"
ipv4_lease_cleanup = "del_dhcp_routes_by_prefix(prefix, wan_ifname, 0)"
require(
    ipv6_call in wan_down_lifecycle
    and ipv6_merge in wan_down_lifecycle
    and ipv6_error_check in wan_down_lifecycle
    and ipv4_teardown in wan_down_lifecycle
    and "proto_status = identity_status;" in wan_down_lifecycle
    and "modem_status = identity_status;" in wan_down_lifecycle
    and "get_wan_unit_proto_checked_status(unit, &wan_proto)" not in wan_down_lifecycle
    and "is_ifunit_modem_status(wan_ifname, unit, &modem_unit_id)" not in wan_down_lifecycle
    and wan_down_lifecycle.index(ipv6_call)
        < wan_down_lifecycle.index(ipv6_merge)
        < wan_down_lifecycle.index(ipv6_error_check)
        < wan_down_lifecycle.index(ipv4_teardown)
        < wan_down_lifecycle.index(protocol_error)
        < wan_down_lifecycle.index(ipv4_lease_cleanup),
    "WAN-down must retain IPv6/protocol errors and continue to independent IPv4 cleanup",
)
require(
    "status = route_status_accumulate(status, identity_status);" in wan_down_lifecycle,
    "WAN-down must report a checked protocol read failure",
)
require(
    "return ipv6_status;" not in wan_down_lifecycle,
    "WAN-down must not abandon IPv4 cleanup after an IPv6 teardown failure",
)

for signature, internal_call in (
    (
        "wan_up(char *wan_ifname, int unit, int is_static)",
        "wan_up_internal(wan_ifname, unit, is_static)",
    ),
    (
        "wan_down(char *wan_ifname, int unit, int is_static)",
        "wan_down_internal(wan_ifname, unit, is_static, 0)",
    ),
):
    wrapper = function_body(WAN, signature)
    require(internal_call in wrapper and "return status;" in wrapper,
            internal_call + " result must be returned by its public wrapper")

for marker in (
    "trunk/user/rc/src/net_wan.c",
    "scripts/check_pppoe_mwan_status.py",
):
    require(WORKFLOW.count(f'"{marker}"') >= 2,
            "WAN push/pull triggers are missing " + marker)
require(
    "python3 scripts/check_pppoe_mwan_status.py" in WORKFLOW
    and "bash trunk/user/pppoe/tests/detect_status.sh" in WORKFLOW,
    "WAN CI must execute both detector and caller regressions",
)
print("PPPoE-MWAN WAN-up/WAN-down failure propagation: PASS")


# The firewall rebuild also invokes this detector before WAN protocol clients
# are launched. Its command result must not disappear at this third call site.
firewall_reconcile = function_body(FIREWALL, "start_firewall_ex_locked(void)")
mwan_gate = "if (is_pppoemwan_enabled)"
mwan_preflight = 'status = firewall_read_enabled_setting("pppoemwan_enable", &is_pppoemwan_enabled);'
mwan_call = 'hook_error = firewall_log_command_failure("PPPoE-MWAN detection",'
mwan_merge = "status = rc_first_service_start_status(status, hook_error);"
firewall_entry = function_body(FIREWALL, "start_firewall_ex(void)")
firewall_lock = firewall_entry.index("firewall_lifecycle_lock_acquire()")
firewall_worker = firewall_entry.index("status = start_firewall_ex_locked();")
firewall_unlock = firewall_entry.index("firewall_lifecycle_lock_release(lock_fd)")
require(firewall_lock < firewall_worker < firewall_unlock, "firewall rebuild must serialize the entire worker transaction")
mwan_call_pos = firewall_reconcile.find(mwan_call)
mwan_merge_pos = firewall_reconcile.find(mwan_merge, mwan_call_pos)
mwan_preflight_pos = firewall_reconcile.find(mwan_preflight)
mwan_sysctl_pos = firewall_reconcile.find(
    'set_interface_conf_int("ipv4", man_if, "rp_filter", i_rp)'
)
mwan_gate_pos = firewall_reconcile.find(mwan_gate)
require(
    mwan_preflight_pos >= 0
    and mwan_sysctl_pos > mwan_preflight_pos
    and mwan_gate_pos > mwan_sysctl_pos
    and mwan_call_pos > mwan_gate_pos
    and mwan_merge_pos > mwan_call_pos
    and 'nvram_match("pppoemwan_enable", "1")' not in firewall_reconcile,
    "firewall rebuild must check the PPPoE-MWAN toggle before sysctls and aggregate detector status",
)
require(
    'doSystem("/usr/bin/detect.sh");' not in firewall_reconcile,
    "firewall rebuild must not discard a PPPoE-MWAN detector result",
)

flush_helper_start = DETECT.index("mwan_flush_fail()")
flush_helper_end = DETECT.index(chr(10), flush_helper_start)
require(
    '[ "$rc" -ne 0 ] || return 0' in DETECT[flush_helper_start:flush_helper_end]
    and "MWAN_FLUSH_FAILED=1" in DETECT[flush_helper_start:flush_helper_end]
    and 'mwan_flush_fail "$rc" "iptables-save -t $table"' in DETECT
    and 'mwan_flush_fail 2 "cannot safely parse $table iptables-save rule"' in DETECT
    and 'mwan_flush_fail "$rc" "iptables -t $table rule deletion"' in DETECT
    and 'MWAN_RULE_TAG="Padavan-PPPoE-MWAN"' in DETECT
    and 'mwan_rule_is_owned()' in DETECT
    and '[ "${MWAN_RULE_ARGS[i+1]}" = "$MWAN_RULE_TAG" ]' in DETECT,
    "snapshot, parse and old-rule deletion failures must poison prior-policy cleanup",
)
preflight_start = DETECT.index('if webrule=$(nvram get_checked pppoemwan_443)')
preflight_end = DETECT.index("mwan_flush_iptables mangle", preflight_start)
ppp_count_read = DETECT.index("if PPP_NUM=$(nvram get_checked pppoe_num)")
require(ppp_count_read < preflight_start < preflight_end,
        "PPP peer count must use a checked NVRAM read before interface setup and policy cleanup")
require(DETECT.count("nvram get_checked") == 6 and "nvram get " not in DETECT,
        "all PPPoE-MWAN detector settings must use the checked NVRAM API")
for marker in (
    'if rulesenable=$(nvram get_checked pppoemwan_rules_x)',
    'if num=$(nvram get_checked pppoemwan_staticnum_x)',
    'if ip_value=$(nvram get_checked "$ipname")',
    'if if_value=$(nvram get_checked "$ifname")',
):
    require(preflight_start < DETECT.index(marker) < preflight_end,
            "all optional multi-WAN NVRAM inputs must be read before cleanup")
require(
    'STATIC_IPS[i]="$ip_value"' in DETECT
    and 'STATIC_INTERFACES[i]="$if_value"' in DETECT
    and 'ip_value="${STATIC_IPS[i]}"' in DETECT
    and 'if_value="${STATIC_INTERFACES[i]}"' in DETECT,
    "static rules must consume the validated preflight snapshot",
)
ipv4_validator_start = DETECT.index("mwan_ipv4_valid() {")
ipv4_validator_end = DETECT.index("mwan_ipv4_from_ifconfig()", ipv4_validator_start)
ipv4_validator = DETECT[ipv4_validator_start:ipv4_validator_end]
require(
    'case "$octet" in 0) ;; 0*) return 1;; esac' in ipv4_validator
    and 'mwan_ipv4_valid "$address" || return 1' in DETECT
    and 'mwan_ipv4_unicast_valid "$ip_value" || mwan_die 2' in DETECT
    and "PPPoE-MWAN rejects octal-ambiguous static IPv4 before policy cleanup: PASS" in DETECT_TEST,
    "static IPv4 input must reject leading-zero octal aliases before old firewall policy is changed",
)
require(
    "mwan_uint_normalize()" in DETECT
    and 'if_value="$(mwan_uint_normalize "$if_value" 3)"' in DETECT
    and 'if [ "$if_value" -lt 1 ] || [ "$if_value" -gt "$PPP_COUNT" ]; then' in DETECT
    and "PPPoE-MWAN normalizes zero-padded static peer indexes to the generated fwmark: PASS" in DETECT_TEST
    and "PPPoE-MWAN rejects zero-based static peer indexes before policy cleanup: PASS" in DETECT_TEST
    and "PPPoE-MWAN rejects unconfigured static peer indexes before policy cleanup: PASS" in DETECT_TEST,
    "static PPPoE-MWAN client indexes must be canonical 1-based references to a configured PPP peer",
)
require(
    "mwan_run_checked()" in DETECT
    and "mwan_rollback_new_policy()" in DETECT
    and DETECT.index('mwan_run_checked ip route replace default via')
        < DETECT.index('mwan_run_checked ip rule add')
        < DETECT.index('mwan_run iptables -t mangle -A PREROUTING -i br0 -m comment --comment "$MWAN_RULE_TAG" -s "$lan_cidr"')
    and "if [ \"$MWAN_STATUS\" -ne 0 ]; then" in DETECT
    and "PPPoE-MWAN private route-table failure rolls back before publishing marks or main default: PASS" in DETECT_TEST
    and "PPPoE-MWAN fwmark-rule failure removes orphan tables and blocks partial policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN firewall failure rolls back peer tables before publishing main default: PASS" in DETECT_TEST,
    "PPPoE-MWAN must publish private routes/rules before marks and rollback partial setup",
)
require(
    "mwan_ipv4_mask_from_ifconfig()" in DETECT
    and "mwan_ipv4_prefix_from_netmask()" in DETECT
    and 'lanmask=$(mwan_ipv4_mask_from_ifconfig "$bridge")' in DETECT
    and 'lanprefix=$(mwan_ipv4_prefix_from_netmask "$lanmask")' in DETECT
    and 'lan_cidr="$lanip/$lanprefix"' in DETECT
    and DETECT.count('-s "$lan_cidr"') == 2
    and '"$lanip/24"' not in DETECT
    and "PPPoE-MWAN uses the configured /16 LAN subnet for mangle and NAT rules: PASS" in DETECT_TEST
    and '[ "$prefix" -gt 0 ] || return 1' in DETECT
    and "PPPoE-MWAN rejects non-contiguous bridge netmasks before policy cleanup: PASS" in DETECT_TEST
    and "mwan_ipv4_unicast_valid()" in DETECT
    and 'mwan_ipv4_unicast_valid "$lanip"' in DETECT
    and 'mwan_ipv4_unicast_valid "$ip_value"' in DETECT
    and 'if mwan_ipv4_unicast_valid "$ppp_ip"; then' in DETECT
    and "PPPoE-MWAN rejects an unspecified bridge netmask before old policy cleanup: PASS" in DETECT_TEST
    and "PPPoE-MWAN rejects an unspecified bridge address before old policy cleanup: PASS" in DETECT_TEST
    and "PPPoE-MWAN rejects multicast static-client addresses before old policy cleanup: PASS" in DETECT_TEST
    and "PPPoE-MWAN ignores unusable PPP local addresses when building policy routes: PASS" in DETECT_TEST,
    "multi-WAN firewall rules must use the active contiguous LAN netmask rather than assuming /24",
)
require(
    "PPPoE-MWAN PPP count read failure preserves the old policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN 443 selector read failure preserves the old policy: PASS" in DETECT_TEST    and "PPPoE-MWAN static-rule enable read failure preserves the old policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN static-rule count read failure preserves the old policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN static-IP read failure preserves the old policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN static-interface read failure preserves the old policy: PASS" in DETECT_TEST,
    "NVRAM preflight failure matrix is incomplete",
)
policy_index = DETECT[DETECT.index("mwan_policy_rule_index()"):DETECT.index("mwan_cleanup_policy_routes()")]
require(
    "from[[:space:]]+all[[:space:]]+fwmark" in policy_index
    and 'table="${BASH_REMATCH[3]}"' in policy_index
    and 'expected_mark_value=$((10#2${suffix}))' in policy_index
    and "[[:space:]]+proto[[:space:]]+" in policy_index
    and ("[[:space:]]*$" + chr(39)) in policy_index
    and "PPPoE-MWAN recognizes iproute2 proto-tagged policy rules: PASS" in DETECT_TEST
    and "PPPoE-MWAN numeric rule inventory resolves configured table aliases: PASS" in DETECT_TEST,
    "managed policy-rule matching must require the exact generated fwmark/table pair",
)
route_cleanup_start = DETECT.index("mwan_cleanup_policy_routes()")
route_cleanup_end = DETECT.index("# Keep the shared /tmp/lock presence convention", route_cleanup_start)
route_cleanup = DETECT[route_cleanup_start:route_cleanup_end]
require(
    "ip -4 -N rule show" in route_cleanup
    and 'ip rule del fwmark "$mark" table "$table"' in route_cleanup
    and 'ip route flush table "$table"' in route_cleanup
    and route_cleanup.index('ip route flush table "$table"')
        < route_cleanup.index('ip rule del fwmark "$mark" table "$table"'),
    "a failed private-table flush must retain its rule so a later WAN event can retry cleanup",
)
require(
    "PPPoE-MWAN failed table flush retains ownership for a successful retry: PASS" in DETECT_TEST,
    "failed private-table cleanup must retain ownership and pass a later retry",
)
require(
    "ip -4 -N rule show" in route_cleanup
    and 'ip rule del fwmark "$mark" table "$table"' in route_cleanup
    and 'ip route flush table "$table"' in route_cleanup
    and "mwan_cleanup_policy_routes" in DETECT
    and 'mwan_run_checked ip route replace default via "$ppp_ip" dev "ppp$count" table "$table"' in DETECT
    and "PPPoE-MWAN repeated WAN events replace rules and gateways idempotently: PASS" in DETECT_TEST
    and "PPPoE-MWAN peer-down removes the disconnected peer policy route: PASS" in DETECT_TEST,
    "PPPoE-MWAN WAN transitions must retire stale per-peer rules/tables and replace current gateways",
)
require(
    "PPPoE-MWAN policy-rule cleanup failure blocks new policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN policy-table cleanup failure blocks new policy: PASS" in DETECT_TEST,
    "per-peer route cleanup failure must fail closed before the new firewall policy",
)
require(
    "mwan_policy_table_index()" in DETECT
    and "mwan_cleanup_orphan_policy_tables()" in DETECT
    and "ip -4 -N route show table all" in DETECT
    and 'mwan_policy_table_index "$table"' in DETECT
    and 'mwan_flush_fail "$rc" "ip -4 -N route show table all"' in DETECT
    and "PPPoE-MWAN route-table inventory failure blocks new policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN orphan private-table recovery after rollback failure: PASS" in DETECT_TEST,
    "orphaned reserved PPPoE-MWAN tables must be discoverable and fail closed when route inventory is unavailable",
)
rollback_start = DETECT.index("mwan_rollback_new_policy() {")
rollback_end = DETECT.index(
    "# Keep the shared /tmp/lock presence convention", rollback_start
)
rollback_body = DETECT[rollback_start:rollback_end]
require(
    rollback_body.index("mwan_cleanup_orphan_policy_tables")
        < rollback_body.index("mwan_cleanup_policy_routes"),
    "partial-policy rollback must retry orphan table discovery before removing selectors",
)
require(
    'mwan_flush_iptables mangle\nmwan_flush_iptables nat\nmwan_cleanup_orphan_policy_tables\nmwan_cleanup_policy_routes' in DETECT,
    "normal WAN reconciliation must retire orphan route tables before policy publication",
)

flush_start = DETECT.index("mwan_flush_iptables mangle")
flush_gate = DETECT.index('if [ "$MWAN_FLUSH_FAILED" -ne 0 ]; then', flush_start)
new_policy_start = DETECT.index(chr(10) + "last=1", flush_start)
require(
    DETECT.index("mwan_flush_iptables nat", flush_start) < flush_gate
    and flush_gate < DETECT.index('mwan_run ip route flush cache', flush_gate)
    and DETECT.index('exit "$MWAN_STATUS"', flush_gate) < new_policy_start,
    "both owned-rule tables must be cleaned before cache flush and abort before new policy",
)
iptables_add_lines = [
    line.strip() for line in DETECT.splitlines()
    if line.strip().startswith("mwan_run iptables")
]
require(
    len(iptables_add_lines) == 7
    and all('--comment "$MWAN_RULE_TAG"' in line for line in iptables_add_lines),
    "every newly generated multi-WAN iptables rule must carry the exact owner marker",
)
mangle_prerouting_lines = [
    line.strip() for line in DETECT.splitlines()
    if line.strip().startswith("mwan_run iptables -t mangle -A PREROUTING")
]
require(
    len(mangle_prerouting_lines) == 5
    and all(" -i br0 " in line for line in mangle_prerouting_lines)
    and "PPPoE-MWAN limits every managed mangle PREROUTING classifier to br0 ingress: PASS" in DETECT_TEST,
    "all connection-mark classifiers and restoration must be restricted to LAN bridge ingress",
)
require(
    "PPPoE-MWAN mangle snapshot failure blocks new policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN NAT snapshot failure blocks new policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN old-rule deletion failure blocks new policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN malformed saved rule blocks new policy: PASS" in DETECT_TEST
    and "PPPoE-MWAN cleanup deletes only rules with the exact owner comment: PASS" in DETECT_TEST,
    "PPPoE-MWAN cleanup fail-closed regression matrix is incomplete",
)

require(
    "MWAN_LOCK_WAIT_LIMIT=30" in DETECT
    and 'if [ "$MWAN_LOCK_WAITED" -ge "$MWAN_LOCK_WAIT_LIMIT" ]; then' in DETECT
    and 'timed out after ${MWAN_LOCK_WAIT_LIMIT}s' in DETECT
    and 'if [ "$MWAN_LOCK_OWNED" -eq 1 ]' in DETECT
    and "PPPoE-MWAN lock contention is bounded and foreign lock preserved: PASS" in DETECT_TEST,
    "PPPoE-MWAN lock contention must be bounded and a foreign/stale lock left untouched",
)

lock_exit = function_body(DETECT, "mwan_exit()")
require(
    'if rmdir "$MWAN_LOCK_RECOVERY_DIR" >/dev/null 2>&1; then' in lock_exit
    and 'mwan_log "failed to release lock-recovery guard $MWAN_LOCK_RECOVERY_DIR"' in lock_exit
    and '[ "$rc" -ne 0 ] || rc=1' in lock_exit
    and "PPPoE-MWAN exit trap reports failed stale-lock recovery guard cleanup: PASS" in DETECT_TEST,
    "lock exit trap must report a recovery-guard cleanup failure and preserve a failing exit status",
)


config_keys = (
    "pppoesync_enable", "pppoe_num", "vlan_filter", "vlan_vid_cpu",
    "wan_pppoe_username", "wan_pppoe_passwd", "wan_pppoe_mtu", "wan_pppoe_mru",
)
snapshot_call = "nvram get_snapshot_checked -- " + " ".join(config_keys)
require(
    MWAN.count(snapshot_call) == 1
    and "nvram get_checked" not in MWAN
    and "nvram get " not in MWAN,
    "multi-WAN must read all eight ordered startup values from one checked NVRAM transaction",
)
require(sum(1 for line in MWAN_TEST.splitlines() if line.startswith("check_nvram_failure ")) == 8,
        "multi-WAN must inject failure for each of its eight NVRAM inputs")
require("PPPoE-MWAN preflight and startup checked NVRAM failures preserve prior sessions and fail closed: PASS" in MWAN_TEST,
        "checked multi-WAN NVRAM failure-preservation regression is missing")
# Keep shell-generated PPP options consistent with the safe RC C writer.
require(
    "umask 077" in MWAN
    and "mwan_pppd_quote()" in MWAN
    and 'options_file="/tmp/ppp/options.wan$count"' in MWAN
    and 'options_tmp="/tmp/ppp/.options.wan$count.$$"' in MWAN
    and 'if [ -L "$options_file" ]; then' in MWAN
    and 'if [ -e "$options_file" ] && [ ! -f "$options_file" ]; then' in MWAN
    and 'chmod 600 "$options_tmp"' in MWAN
    and 'mv -f "$options_tmp" "$options_file"' in MWAN
    and "printf 'user %s\\n' \"$quoted_user\"" in MWAN
    and "printf 'password %s\\n' \"$quoted_pass\"" in MWAN
    and 'if /usr/sbin/pppd file "$options_file"; then :; else' in MWAN
    and 'base_mac_suffix=$((0x${base_mac##*:}))' in MWAN
    and 'mac_suffix_value=$(((mac_suffix_value + 1) % 256))' in MWAN
    and '[ "$mac_suffix_value" -eq "$base_mac_suffix" ]' in MWAN
    and 'echo "user $userid' not in MWAN
    and "/tmp/ppp/options.wan0" not in MWAN,
    "multi-WAN must quote credentials, atomically publish private per-session files, and retain command failures",
)
require(
    "PPPoE-MWAN quotes PPP credentials without altering their value: PASS" in MWAN_TEST
    and "PPPoE-MWAN rejects line-injected PPP credentials before launch: PASS" in MWAN_TEST
    and "PPPoE-MWAN avoids reusing a parent MAC suffix: PASS" in MWAN_TEST
    and "PPPoE-MWAN preserves the virtual MAC sequence for an unused parent suffix: PASS" in MWAN_TEST
    and "PPPoE-MWAN preserves first PPPD launch failure after later success: PASS" in MWAN_TEST
    and "PPPoE-MWAN unlinks stale credential symlinks without following targets before replacement: PASS" in MWAN_TEST
    and "PPPoE-MWAN fails closed on stale non-regular credential paths before creating interfaces or launching PPPD: PASS" in MWAN_TEST
    and "PPPoE-MWAN credential cleanup refuses non-regular paths and continues independent removals: PASS" in MWAN_TEST
    and "PPPoE-MWAN enforces callback generation argument before side effects: PASS" in MWAN_TEST,
    "multi-WAN regression must cover credential escaping/injection, partial launch and symlink paths",
)


# Reserved-name ownership is checked before teardown and before any new add.
require(
    "mwan_preflight_reserved_interfaces()" in MWAN
    and "mwan_interface_owned_by_helper" in MWAN
    and 'mwan_die "$MWAN_STATUS" "reserved PPPoE-MWAN interface preflight failed"' in MWAN
    and "mwan_reserved_slots_clear()" in MWAN
    and 'mwan_die "$MWAN_STATUS" "requested PPPoE-MWAN interface slots are not empty after cleanup"' in MWAN,
    "reserved macvlan names must be validated before RC teardown and remain empty after cleanup",
)
shell_cleanup_start = MWAN.index("mwan_cleanup_interfaces() {")
shell_cleanup_end = MWAN.index("# Remove stale credential-bearing PPP options files", shell_cleanup_start)
shell_cleanup_body = MWAN[shell_cleanup_start:shell_cleanup_end]
require(
    shell_cleanup_body.index("mwan_interface_owned_by_helper") < shell_cleanup_body.index('ip link del "$mwan_cleanup_name"')
    and "preserving $mwan_cleanup_name: PPPoE-MWAN ownership not verified" in shell_cleanup_body
    and 'ip -d link show dev "$mwan_interface_check_name"' in MWAN
    and "stat -c '%a %h %s' \"$mwan_legacy_file\"" in MWAN,
    "cleanup must prove kernel macvlan type and exact safe ownership before deletion",
)
shell_create = MWAN.index('if ip link add link "$ethname" "$macvlan" type macvlan; then :; else')
shell_tag_write = MWAN.index('mwan_expected_alias="$MWAN_INTERFACE_ALIAS_PREFIX$macvlan"', shell_create)
shell_tag_readback = MWAN.index('[ "$mwan_actual_alias" = "$mwan_expected_alias" ]', shell_tag_write)
shell_configure = MWAN.index('if ifconfig "$macvlan" hw ether', shell_tag_readback)
require(
    shell_create < shell_tag_write < shell_tag_readback < shell_configure
    and "MWAN_INTERFACE_ALIAS_PREFIX=padavan-pppoe-mwan-v1:" in MWAN
    and "for mwan_command in nvram ip ifconfig cat awk chmod mv rm stat base64; do" in MWAN,
    "new devices must be tagged and read back before any MAC/interface setup",
)
for marker in (
    "PPPoE-MWAN read-only preflight accepts a private exact legacy macvlan association: PASS",
    "PPPoE-MWAN preflight preserves and rejects foreign interface aliases: PASS",
    "PPPoE-MWAN preflight rejects non-macvlan reserved-name collisions: PASS",
    "PPPoE-MWAN checks configured slots again after old-interface cleanup: PASS",
    "PPPoE-MWAN tags new macvlans before configuration and PPPD: PASS",
    "PPPoE-MWAN rolls back new macvlans when alias readback fails: PASS",
    "PPPoE-MWAN cleanup removes an exactly tagged macvlan: PASS",
    "PPPoE-MWAN cleanup removes legacy macvlan with exact private nic association: PASS",
    "PPPoE-MWAN cleanup preserves macvlans carrying foreign aliases: PASS",
    "PPPoE-MWAN cleanup preserves untagged macvlans with mismatched nic association: PASS",
    "PPPoE-MWAN cleanup preserves untagged macvlans with insecure options files: PASS",
    "PPPoE-MWAN cleanup preserves non-macvlan reserved-name collisions: PASS",
    "PPPoE-MWAN removes only its tagged main default and preserves the independent WAN default when no PPP peers are active: PASS",
):
    require(marker in MWAN_TEST or marker in DETECT_TEST,
            "PPPoE-MWAN ownership/empty-peer regression missing: " + marker)


mwan_cleanup = function_body(WAN, "stop_pppoe_mwan_interfaces(void)")
mwan_eval = mwan_cleanup.index('cleanup_status = eval("/usr/bin/mwan.sh"')
mwan_errno = mwan_cleanup.index(
    "saved_errno = rc_service_eval_failure_errno(cleanup_status, errno);",
    mwan_eval,
)
mwan_log = mwan_cleanup.index("logmessage(", mwan_errno)
mwan_restore = mwan_cleanup.index("errno = saved_errno;", mwan_log)
require(
    mwan_eval < mwan_errno < mwan_log < mwan_restore
    and "(cleanup_status > 0 ? cleanup_status : EIO)" not in mwan_cleanup,
    "PPPoE-MWAN cleanup must not treat the wait status as errno",
)

rpl2tp_start = function_body(PPP, "start_rpl2tp(int unit)")
daemon_start = 'status = eval("/usr/sbin/l2tpd");'
daemon_errno_clear = rpl2tp_start.index("errno = 0;", rpl2tp_start.index("l2tp_config_file_publish("))
daemon_start_at = rpl2tp_start.index(daemon_start)
daemon_errno_capture = rpl2tp_start.index(
    "saved_errno = rc_service_eval_failure_errno(status, errno);",
    daemon_start_at,
)
daemon_log = rpl2tp_start.index("rp-l2tp daemon launch failed", daemon_errno_capture)
daemon_errno_restore = rpl2tp_start.index("errno = saved_errno;", daemon_log)
daemon_return = rpl2tp_start.index("return status;", daemon_errno_restore)
require(
    daemon_errno_clear < daemon_start_at < daemon_errno_capture
    < daemon_log < daemon_errno_restore < daemon_return,
    "RPL2TP daemon eval must clear stale errno, normalize wait failure and restore errno after diagnostics",
)
session_start = 'status = eval("/usr/sbin/l2tp-control", "start-session 0.0.0.0");'
session_errno_clear = rpl2tp_start.rindex("errno = 0;", 0, rpl2tp_start.index(session_start))
session_gate = rpl2tp_start.index(session_start)
session_errno_capture = rpl2tp_start.index(
    "saved_errno = rc_service_eval_failure_errno(status, errno);",
    session_gate,
)
cleanup_gate = rpl2tp_start.index("if (xl2tpd_start_policy_rpl2tp_failure_requires_cleanup(status))", session_gate)
cleanup_call = rpl2tp_start.index("stop_status = kill_services(svcs_l2tp, 5, 1);", cleanup_gate)
cleanup_result = rpl2tp_start.index("xl2tpd_start_policy_rpl2tp_failure_status(status, stop_status)", cleanup_call)
restore_errno = rpl2tp_start.index("errno = saved_errno;", cleanup_result)
session_log = rpl2tp_start.index("rp-l2tp start-session failed", session_errno_capture)
require(
    session_errno_clear < session_gate < cleanup_gate < session_errno_capture
    < session_log < cleanup_call < cleanup_result < restore_errno
    and "if (stop_status != 0)" in rpl2tp_start[cleanup_call:cleanup_result]
    and "rp-l2tp daemon rollback after session failure was incomplete" in rpl2tp_start,
    "RPL2TP session eval must clear stale errno and preserve its normalized failure across daemon cleanup",
)
require(
    '#include "service_start_status.h"' in PPP
    and '#include "service_start_status.h"' in XL2TP_TEST
    and "test_rpl2tp_eval_wait_status_is_not_errno" in XL2TP_TEST
    and "test_rpl2tp_eval_wait_status_is_not_errno() == 0" in XL2TP_TEST
    and "rc_service_eval_failure_errno(17, errno)" in XL2TP_TEST
    and "rc_service_eval_failure_errno(-1, ENOENT)" in XL2TP_TEST,
    "RPL2TP eval errno regression must compile and cover child wait and syscall failures",
)
require(
    "xl2tpd_start_policy_rpl2tp_failure_requires_cleanup(1)" in XL2TP_TEST
    and "xl2tpd_start_policy_rpl2tp_failure_status(7, EBUSY) == 7" in XL2TP_TEST
    and "xl2tpd_start_policy_rpl2tp_failure_status(0, EBUSY) == EBUSY" in XL2TP_TEST
    and "xl2tpd_start_policy_rpl2tp_failure_requires_cleanup" in XL2TP_POLICY,
    "RPL2TP rollback policy must cover success, session failure and cleanup failure",
)

ppp_launch = function_body(PPP, "launch_wan_pppd_locked(int unit, int wan_proto,")
ppp_launch_compact = "".join(ppp_launch.split())
require(
    'eval("/usr/bin/mwan.sh","--rc-lifecycle-locked",callback_generation_text,ipv6cp_enabled?"1":"0")' in ppp_launch_compact
    and 'fprintf(fp, "ipparam %s\\n", callback_generation_text)' in ppp_launch,
    "multi-WAN launcher must pass the current callback generation into the shell helper",
)
require(
    'MWAN_IPV6CP_ENABLED="$3"' in MWAN
    and 'case "$MWAN_IPV6CP_ENABLED" in' in MWAN
    and 'if [ "$MWAN_IPV6CP_ENABLED" = 1 ]; then' in MWAN
    and "PPPoE-MWAN validates IPv6CP selector before side effects: PASS" in MWAN_TEST
    and "PPPoE-MWAN omits IPv6CP when the checked WAN policy disables it: PASS" in MWAN_TEST,
    "multi-WAN PPP options must honor checked IPv6CP mode instead of enabling it unconditionally",
)

require(
    'MWAN_CALLBACK_GENERATION="$2"' in MWAN
    and 'mwan_uint_normalize "$MWAN_CALLBACK_GENERATION" 20' in MWAN
    and "printf 'ipparam %s\\n' \"$MWAN_CALLBACK_GENERATION\" || exit 1" in MWAN
    and "grep -Fqx 'ipparam 1'" in MWAN_TEST
    and "run_missing_generation()" in MWAN_TEST
    and "run_invalid_generation()" in MWAN_TEST
    and "PPPoE-MWAN enforces callback generation argument before side effects: PASS" in MWAN_TEST,
    "every PPPoE-MWAN link must publish a validated ipparam callback generation",
)

mwan_launch_call = ppp_launch.index(
    'launch_status = eval("/usr/bin/mwan.sh", "--rc-lifecycle-locked",'
)
launch_failure_start = ppp_launch.index(
    "if (launch_status != 0)", mwan_launch_call
)
launch_failure_open = ppp_launch.index("{", launch_failure_start)
launch_failure, _ = braced_body(ppp_launch, launch_failure_open)
mwan_gate_start = launch_failure.index('if (wan_proto != IPV4_WAN_PROTO_L2TP &&')
mwan_gate_open = launch_failure.index("{", mwan_gate_start)
mwan_rollback, _ = braced_body(launch_failure, mwan_gate_open)
mwan_fence = function_body(PPP, "ppp_wan_multiwan_start_rollback_fence(void *context)")
mwan_stop = function_body(PPP, "ppp_wan_multiwan_start_rollback_stop(void *context)")
mwan_rollback_function = function_body(
    PPP, "ppp_wan_multiwan_start_rollback(void *context)"
)
fence_call = mwan_rollback_function.index(
    "vpn_client_pppd_start_policy_rollback_after_fence("
)
fence_check = mwan_rollback_function.index("if (fence_status != 0)")
stop_check = mwan_rollback_function.index("else if (stop_status != 0)")
stop_call = mwan_stop.index("kill_services(services, 5, 1)")
route_cleanup_eval = mwan_stop.index("route_cleanup_status = eval(")
route_cleanup_detector = mwan_stop.index(
    '"/usr/bin/detect.sh", "--cleanup-only"',
    route_cleanup_eval,
)
cleanup_eval = mwan_stop.index("\n\tcleanup_status = eval(", route_cleanup_detector)
cleanup_interfaces = mwan_stop.index(
    '"/usr/bin/mwan.sh", "--rc-lifecycle-locked", "--cleanup"',
    cleanup_eval,
)
rollback_call = launch_failure.index(
    "cleanup_status = ppp_wan_multiwan_start_rollback(NULL)"
)
restore_errno = launch_failure.index("errno = saved_errno;")
require(
    "ppp_wan_session_generation_change(NULL)" in mwan_fence
    and "kill_services(services, 5, 1)" in mwan_stop,
    "multi-WAN rollback must separate callback fencing from the PPPD stop",
)
require(
    fence_call < fence_check < stop_check
    and stop_call < route_cleanup_eval < route_cleanup_detector < cleanup_eval < cleanup_interfaces
    and rollback_call < restore_errno
    and "ppp_wan_multiwan_start_rollback_fence" in mwan_rollback_function
    and "ppp_wan_multiwan_start_rollback_stop" in mwan_rollback_function
    and "PPPD stop and macvlan cleanup skipped" in mwan_rollback_function
    and "launch_mode->multiwan_enabled" in launch_failure[mwan_gate_start:mwan_gate_open]
    and "if (stop_status != 0)" in mwan_stop,
    "partial multi-WAN launch failure must fence callbacks, stop PPPD, then clean macvlans only after stop succeeds",
)
require(
    'MWAN_CLEANUP_ONLY=0' in DETECT
    and '[ "${1:-}" != "--cleanup-only" ] || MWAN_CLEANUP_ONLY=1' in DETECT
    and 'if [ "$MWAN_CLEANUP_ONLY" -eq 1 ]; then' in DETECT
    and "mwan_cleanup_orphan_policy_tables" in DETECT
    and "mwan_cleanup_policy_routes" in DETECT
    and 'exit "$MWAN_STATUS"' in DETECT,
    "detector cleanup-only mode must reuse exact-owner route/firewall cleanup before normal NVRAM/bridge validation",
)
require(
    'bash "$SCRIPT" --cleanup-only' in DETECT_TEST
    and 'export FAIL_NVRAM=pppoe_num FAIL_BR0=1' in DETECT_TEST
    and "cleanup-only mode removed an unrelated policy rule" in DETECT_TEST
    and "cleanup-only mode removed an unrelated route table" in DETECT_TEST,
    "cleanup-only regression must bypass failed config reads without deleting unrelated routes",
)
require(
    "ppp_wan_session_generation_change(NULL)" not in mwan_rollback
    and "kill_services(svcs_pppd, 5, 1)" not in mwan_rollback
    and "else if (ppp_wan_session_generation_change(NULL) != 0)" in launch_failure,
    "multi-WAN rollback must not bypass callback fencing; non-multi-WAN launch failure must still invalidate callbacks",
)


for marker in (
    "trunk/user/rc/src/net_ppp.c",
    "scripts/check_pppoe_mwan_status.py",
    "trunk/user/pppoe/mwan.sh",
    "trunk/user/pppoe/tests/mwan_lifecycle.sh",
):
    require(WORKFLOW.count(f'"{marker}"') >= 2,
            "WAN push/pull triggers are missing " + marker)
require(
    'bash trunk/user/pppoe/tests/mwan_lifecycle.sh "$GITHUB_WORKSPACE"' in WORKFLOW
    and "python3 scripts/check_pppoe_mwan_status.py" in WORKFLOW
    and "bash trunk/user/pppoe/tests/detect_status.sh" in WORKFLOW,
    "WAN workflow must run detector + multi-WAN regressions and source contracts",
)
for marker in (
    "trunk/user/rc/src/net_ppp.c",
    "trunk/user/pppoe/detect.sh",
    "trunk/user/pppoe/tests/detect_status.sh",
    "scripts/check_pppoe_mwan_status.py",
    "trunk/user/pppoe/mwan.sh",
    "trunk/user/pppoe/tests/mwan_lifecycle.sh",
):
    require(f'"{marker}"' in XY_WORKFLOW,
            "XY-C1 push paths must include multi-WAN source and regression")
require(
    "bash -n trunk/user/pppoe/detect.sh" in XY_WORKFLOW
    and "bash trunk/user/pppoe/tests/detect_status.sh" in XY_WORKFLOW
    and 'bash trunk/user/pppoe/tests/mwan_lifecycle.sh "$GITHUB_WORKSPACE"' in XY_WORKFLOW
    and "python3 scripts/check_pppoe_mwan_status.py" in XY_WORKFLOW,
    "XY-C1 workflow must run detector and multi-WAN shell regressions/contracts before firmware build",
)

# An IPv6 teardown error must not short-circuit independent IPv4 route/service cleanup.
wan_down_lifecycle = function_body(
    WAN, "wan_down_internal(char *wan_ifname, int unit, int is_static,"
)
ipv6_call = "ipv6_status = wan6_down(wan_ifname, unit);"
ipv6_merge = "status = route_status_accumulate(status, ipv6_status);"
ipv6_error_check = "if (ipv6_status != 0)"
ipv4_teardown = "identity_status = wan_modem_identity_snapshot_status("
protocol_error = "if (identity_status != 0)"
ipv4_lease_cleanup = "del_dhcp_routes_by_prefix(prefix, wan_ifname, 0)"
require(
    ipv6_call in wan_down_lifecycle
    and ipv6_merge in wan_down_lifecycle
    and ipv6_error_check in wan_down_lifecycle
    and ipv4_teardown in wan_down_lifecycle
    and "proto_status = identity_status;" in wan_down_lifecycle
    and "modem_status = identity_status;" in wan_down_lifecycle
    and "get_wan_unit_proto_checked_status(unit, &wan_proto)" not in wan_down_lifecycle
    and "is_ifunit_modem_status(wan_ifname, unit, &modem_unit_id)" not in wan_down_lifecycle
    and wan_down_lifecycle.index(ipv6_call)
        < wan_down_lifecycle.index(ipv6_merge)
        < wan_down_lifecycle.index(ipv6_error_check)
        < wan_down_lifecycle.index(ipv4_teardown)
        < wan_down_lifecycle.index(protocol_error)
        < wan_down_lifecycle.index(ipv4_lease_cleanup),
    "WAN-down must retain IPv6/protocol errors and continue to independent IPv4 cleanup",
)
require(
    "status = route_status_accumulate(status, identity_status);" in wan_down_lifecycle,
    "WAN-down must report a checked protocol read failure",
)
require(
    "return ipv6_status;" not in wan_down_lifecycle,
    "WAN-down must not abandon IPv4 cleanup after an IPv6 teardown failure",
)

for signature, internal_call in (
    (
        "wan_up(char *wan_ifname, int unit, int is_static)",
        "wan_up_internal(wan_ifname, unit, is_static)",
    ),
    (
        "wan_down(char *wan_ifname, int unit, int is_static)",
        "wan_down_internal(wan_ifname, unit, is_static, 0)",
    ),
):
    wrapper = function_body(WAN, signature)
    require(internal_call in wrapper and "return status;" in wrapper,
            internal_call + " result must be returned by its public wrapper")

for marker in (
    "trunk/user/rc/src/net_wan.c",
    "scripts/check_pppoe_mwan_status.py",
):
    require(WORKFLOW.count(f'"{marker}"') >= 2,
            "WAN push/pull triggers are missing " + marker)
require(
    "python3 scripts/check_pppoe_mwan_status.py" in WORKFLOW
    and "bash trunk/user/pppoe/tests/detect_status.sh" in WORKFLOW,
    "WAN CI must execute both detector and caller regressions",
)
print("PPPoE-MWAN WAN-up/WAN-down failure propagation: PASS")
