#!/usr/bin/env python3
"""Check status propagation for WAN network sysctl operations."""
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
RC=ROOT/"trunk/user/rc/src"
NET=(RC/"net.c").read_text()
COMMON=(RC/"common_ex.c").read_text()
WAN=(RC/"net_wan.c").read_text()
HEADER=(RC/"network_sysctl.h").read_text()
RC_HEADER=(RC/"rc.h").read_text()
POLICY=(RC/"network_sysctl_policy.h").read_text()
TEST=(RC/"tests/network_sysctl_policy.c").read_text()
WAN_NVRAM_TEST=(RC/"tests/wan_nvram_status_policy.c").read_text()
WF=(ROOT/".github/workflows/wan-route-status.yml").read_text()
XY=(ROOT/".github/workflows/xy-c1-firmware-validation.yml").read_text()

def body(source, signature):
    start=source.index(signature)
    opening=source.index("{",start)
    depth=0
    state="code"
    quote=""
    i=opening
    while i<len(source):
        c=source[i]
        n=source[i+1] if i+1<len(source) else ""
        if state=="code":
            if c=="/" and n=="/": state="line"; i+=2; continue
            if c=="/" and n=="*": state="block"; i+=2; continue
            if c in ("'",'"'): quote=c; state="quote"
            elif c=="{": depth+=1
            elif c=="}":
                depth-=1
                if depth==0: return source[opening+1:i]
        elif state=="quote":
            if c==chr(92): i+=2; continue
            if c==quote: state="code"
        elif state=="line" and c==chr(10): state="code"
        elif state=="block" and c=="*" and n=="/": state="code"; i+=2; continue
        i+=1
    raise AssertionError("unterminated: "+signature)

def require(ok,msg):
    if not ok: raise SystemExit("Network sysctl status contract: FAIL: "+msg)

nf=body(NET,"set_nf_conntrack(void)")
nf_read = nf.index('nvram_get_checked("nf_max_conn"')
nf_normalize = nf.index("rc_wan_nvram_legacy_int_range_status(")
nf_write = nf.index('return fput_int("/proc/sys/net/nf_conntrack_max", i_nf_val);')
require(nf_read < nf_normalize < nf_write and "nvram_safe_get_int(" not in nf,
        "conntrack limit must be checked and range-normalized before its sysctl write")
require("test_legacy_checked_integer_range_preserves_defaults_and_read_errors" in WAN_NVRAM_TEST,
        "conntrack NVRAM error path must retain legacy-range failure regressions")
tcp=body(NET,"set_tcp_syncookies(int enabled, int *syncookies_status)")
require("rc_network_sysctl_apply(3, write_tcp_syncookies_operation, &context)" in tcp,
        "all three TCP/ICMP settings must be attempted")
tcp_writer=body(NET,"write_tcp_syncookies_operation(")
for token in ('/proc/sys/net/ipv4/tcp_syncookies',
              '/proc/sys/net/ipv4/icmp_ignore_bogus_error_responses',
              '/proc/sys/net/ipv4/icmp_echo_ignore_broadcasts'):
    require(token in tcp_writer,"missing TCP/ICMP sysctl write: "+token)
require("context.enabled = enabled ? 1 : 0;" in tcp and
        "context->syncookies_status" in tcp_writer and
        "*syncookies_status = context.syncookies_status" in tcp,
        "exact SYN-cookie operation status must be returned separately")
igmp=body(NET,"set_igmp_mld_version(void)")
igmp_writer=body(NET,"write_igmp_mld_operation(")
igmp_compact = "".join(igmp.split())
snapshot_read = igmp_compact.index("rc_wan_nvram_copy_snapshot(")
ifname_validate = igmp_compact.index("wan_ifname_copy(")
resolve_values = igmp_compact.index("rc_network_sysctl_multicast_values_resolve(")
first_sysctl = igmp_compact.index("rc_network_sysctl_apply(")
require(snapshot_read < ifname_validate < resolve_values < first_sysctl,
        "WAN interface validation and multicast selector resolution must follow one checked snapshot and precede sysctl writes")
require("struct rc_wan_nvram_snapshot_field fields[3]" in igmp and
        'fields[0].param_name = "wan0_ifname"' in igmp and
        'fields[1].param_name = "force_igmp"' in igmp and
        'fields[2].param_name = "force_mld"' in igmp and
        "field_count = 2;" in igmp and "field_count = 3;" in igmp,
        "WAN interface, IGMP and conditional MLD selectors must be members of the same NVRAM transaction")
require("fields[0].destination = ifname_text" in igmp and
        "fields[1].destination = igmp_text" in igmp and
        "fields[2].destination = mld_text" in igmp,
        "multicast snapshot destinations must preserve the matching selector values")
require("get_wan_unit_value_copy_status(" not in igmp,
        "multicast interface identity must not be read outside its selector transaction")
require("char ifname[IFNAMSIZ]" in NET and
        "get_man_ifname(0)" not in igmp and
        "get_wan_unit_value_copy_status(" not in igmp,
        "multicast sysctl must use only the coherent checked WAN interface snapshot")
require("wan_ifname_copy(" in igmp,
        "multicast sysctl must validate interface token bounds before constructing sysctl paths")
require("test_multicast_interface_name_validation" in TEST and
        '#include "wan_ifname_policy.h"' in TEST,
        "multicast interface validation must have valid, empty, unsafe-token and overlong-name regression coverage")
require('fields[1].param_name = "force_igmp"' in igmp and
        'fields[2].param_name = "force_mld"' in igmp,
        "IGMP and MLD selectors must be captured together under one NVRAM transaction")
require("net_nvram_transaction_begin" in igmp and
        "net_nvram_transaction_get" in igmp and
        "net_nvram_transaction_end" in igmp,
        "multicast selector snapshot must close its checked NVRAM transaction")
require("rc_wan_nvram_legacy_int_range_status(" in igmp and
        "nvram_safe_get_int(" not in igmp,
        "multicast selector read failures must not become legacy defaults")
require("test_multicast_values_preserve_legacy_ranges" in TEST and
        "test_multicast_snapshot_errors_fail_closed" in TEST,
        "regression must cover multicast value compatibility and read failures")
require("rc_network_sysctl_multicast_values_resolve" in POLICY,
        "multicast checked snapshot resolver missing")
require("rc_network_sysctl_apply(3, write_igmp_mld_operation, &context)" in igmp
        and "rc_network_sysctl_apply(6, write_igmp_mld_operation, &context)" in igmp,
        "IPv4 writes and optional IPv6 writes must be attempted")
for token in ('set_interface_conf_int("ipv4", "all"',
              'set_interface_conf_int("ipv4", context->ifname',
              'set_interface_conf_int("ipv4", IFNAME_BR',
              'set_interface_conf_int("ipv6", "all"',
              'set_interface_conf_int("ipv6", context->ifname',
              'set_interface_conf_int("ipv6", IFNAME_BR'):
    require(token in igmp_writer,"missing multicast sysctl write: "+token)
require("first failure" in POLICY,"policy must document first-error semantics")
require("return first_status;" in POLICY,"policy must preserve first failure")
apply_policy = body(POLICY, "rc_network_sysctl_apply(")
require("int first_errno = 0;" in apply_policy and
        "errno = 0;" in apply_policy and
        "operation_errno = errno;" in apply_policy and
        "first_errno = operation_errno > 0 ? operation_errno : EIO;" in apply_policy and
        "if (status > 0)" in apply_policy and
        "else if (status == INT_MIN)" in apply_policy and
        "if (first_status != 0)" in apply_policy and
        "errno = first_errno;" in apply_policy,
        "multi-write sysctl policy must preserve errno paired with the first positive, raw -1 or encoded negative status")
require("test_negative_status_preserves_first_errno" in TEST and
        "assert(errno == ENOSPC);" in TEST and
        "assert(errno == EIO);" in TEST and
        "assert(errno == ENOENT);" in TEST and
        "mock_status[0] = -ENOSPC;" in TEST and
        "mock_status[0] = INT_MIN;" in TEST,
        "sysctl regression must cover positive status, raw -1, encoded negative errno and INT_MIN")
require("read_result < 0" in POLICY and "read_result > 1" in POLICY,
        "SYN-cookie policy parsing must reject failed/invalid NVRAM read results")
require("strtol(value, &end, 10)" in POLICY and
        "end == value" in POLICY and "*end != '\\0'" in POLICY and
        "parsed_value != 0 && parsed_value != 1" in POLICY and
        "errno == ERANGE" in POLICY and "atoi(value)" not in POLICY,
        "SYN-cookie parsing must accept only complete boolean 0/1 values and reject overflow")
require("test_syncookies_boolean_domain_and_overflow" in TEST and
        "\"2\"" in TEST and "\"-1\"" in TEST and
        "\"1junk\"" in TEST and "\"not-a-number\"" in TEST,
        "regression must reject malformed and out-of-domain SYN-cookie selectors")
require('"+1"' in TEST and '"-0"' in TEST and '" 0"' in TEST and
        r'"\t1"' in TEST and r'"\n0"' in TEST,
        "regression must reject leading whitespace and sign prefixes")
syncookie_parser = body(POLICY, "rc_network_sysctl_parse_syncookies_status(")
require("value[0] < '0' || value[0] > '9'" in syncookie_parser and
        syncookie_parser.index("value[0] < '0'") < syncookie_parser.index("strtol(value, &end, 10)"),
        "SYN-cookie parser must reject non-digit prefixes before strtol normalization")
require("return connected" not in POLICY,"unrelated readiness policy must not be included")
require("mock_status[0] = EIO" in TEST and "mock_status[3] = EACCES" in TEST,
        "regression must verify first-error and continue-after-failure")
require("assert(mock_calls == 4)" in TEST,"regression must assert all independent operations ran")
require("test_configured_syncookies_gate" in TEST and
        "rc_network_sysctl_tcp_syncookies_allows_wan(1, EIO)" in TEST,
        "regression must cover explicitly enabled SYN-cookie failure")
for proto in ("int set_nf_conntrack(void);","int set_tcp_syncookies(int enabled, int *syncookies_status);","int set_igmp_mld_version(void);"):
    require(proto in HEADER,"missing status-returning prototype: "+proto)
for obsolete in ("void set_nf_conntrack(void);","void set_tcp_syncookies(void);","void set_igmp_mld_version(void);"):
    require(obsolete not in RC_HEADER,"stale void prototype remains in rc.h: "+obsolete)
sysctl_reload=body(COMMON,"restart_all_sysctl(void)")
syncookies_reload_compact = "".join(sysctl_reload.split())
require("int syncookies_enabled = 1;" in sysctl_reload and
        'syncookies_read_result=nvram_get_checked("fw_syn_cook",&syncookies_value);' in syncookies_reload_compact and
        "rc_network_sysctl_parse_syncookies_status(" in syncookies_reload_compact and
        "syncookies_status=operation_status;" in syncookies_reload_compact,
        "sysctl reload must distinguish NVRAM failure from an explicit SYN-cookie disable")
read_pos = syncookies_reload_compact.index('syncookies_read_result=nvram_get_checked("fw_syn_cook",&syncookies_value);')
parse_pos = syncookies_reload_compact.index("operation_status=rc_network_sysctl_parse_syncookies_status(", read_pos)
write_pos = syncookies_reload_compact.index("operation_status=set_tcp_syncookies(syncookies_enabled,&syncookies_status);", parse_pos)
require(read_pos < parse_pos < write_pos and
        syncookies_reload_compact.index("if(operation_status!=0){", parse_pos) < write_pos,
        "sysctl reload must gate writes on a successful checked policy read")
require('nvram_get_int("fw_syn_cook")' not in sysctl_reload,
        "unchecked SYN-cookie NVRAM reads must be removed from reload path")
require("rc_network_sysctl_parse_syncookies_status" in POLICY and
        "test_syncookies_checked_read_failure_does_not_disable_policy" in TEST,
        "policy tests must cover checked-read errors without lowering the WAN gate")
require("if (!rc_network_sysctl_tcp_syncookies_allows_wan(" in sysctl_reload and
        "syncookies_enabled, syncookies_status)" in sysctl_reload,
        "runtime sysctl reload must enforce the same configured SYN-cookie prerequisite")
require("stop_wan_status = stop_wan();" in sysctl_reload,
        "runtime SYN-cookie failure must stop the existing WAN")
require(sysctl_reload.index("stop_wan_status = stop_wan();") <
        sysctl_reload.index("passthrough_status = set_passthrough_pppoe(1);"),
        "runtime failure must not restart PPPoE passthrough after WAN stop")
wan_start=body(WAN,"start_wan_internal(int *remote_service_status_out)")
legacy_wan_wrapper=body(WAN,"start_wan(void)")
require("return start_wan_internal(NULL);" in legacy_wan_wrapper,
        "legacy start_wan entry point must remain a status-preserving compatibility wrapper")
for name in ("set_nf_conntrack","set_igmp_mld_version"):
    require(name+"();" in wan_start and "= "+name+"();" in wan_start,
            "WAN startup must capture "+name+" result")

def require_wan_first_errno_capture(call, diagnostic):
    call_pos = wan_start.index(call)
    clear_pos = wan_start.rfind("errno = 0;", 0, call_pos)
    capture_pos = wan_start.index(
        "wan_start_failure_errno = rc_service_start_first_negative_errno(",
        call_pos,
    )
    diagnostic_pos = wan_start.index(diagnostic, call_pos)
    aggregate_pos = wan_start.index(
        "wan_start_status = rc_first_service_start_status", call_pos
    )
    require(clear_pos < call_pos < capture_pos < diagnostic_pos < aggregate_pos,
            "WAN startup must snapshot raw -1 errno before diagnostics and aggregation: "+call)

for call in (
    "sysctl_status = set_tcp_syncookies(tcp_syncookies_enabled, &tcp_syncookies_status);",
    "sysctl_status = set_nf_conntrack();",
    "sysctl_status = set_igmp_mld_version();",
):
    require_wan_first_errno_capture(call, "if (sysctl_status != 0)")

require("test_wan_start_sysctl_errno_survives_diagnostics" in
        (RC / "tests/service_start_status.c").read_text(),
        "WAN sysctl first-errno preservation needs a caller-specific regression")
wan_start_compact = "".join(wan_start.split())
syncookie_read = 'syncookies_read_result=nvram_get_checked("fw_syn_cook",&syncookies_value);'
syncookie_parse = "nvram_status=rc_network_sysctl_parse_syncookies_status(syncookies_read_result,syncookies_read_errno,syncookies_value,&tcp_syncookies_enabled);"
syncookie_write = "sysctl_status=set_tcp_syncookies(tcp_syncookies_enabled,&tcp_syncookies_status);"
require(syncookie_read in wan_start_compact and syncookie_parse in wan_start_compact and
        syncookie_write in wan_start_compact,
        "WAN startup must use the strict checked SYN-cookie parser and capture exact write status")
syncookie_read_pos = wan_start_compact.index(syncookie_read)
syncookie_parse_pos = wan_start_compact.index(syncookie_parse, syncookie_read_pos)
syncookie_error_pos = wan_start_compact.index("if(nvram_status!=0)", syncookie_parse_pos)
syncookie_abort_pos = wan_start_compact.index("wan_start_abort_with_remote_service_status(", syncookie_error_pos)
syncookie_errno_restore_pos = wan_start_compact.index("errno=nvram_status;", syncookie_abort_pos)
syncookie_write_pos = wan_start_compact.index(syncookie_write, syncookie_errno_restore_pos)
require(syncookie_read_pos < syncookie_parse_pos < syncookie_error_pos <
        syncookie_abort_pos < syncookie_errno_restore_pos < syncookie_write_pos,
        "WAN startup must reject malformed SYN-cookie values and abort before applying sysctls")
require('get_nvram_int_checked_status("fw_syn_cook"' not in wan_start_compact and
        "tcp_syncookies_enabled=tcp_syncookies_enabled?1:0;" not in wan_start_compact,
        "WAN startup must not coerce noncanonical SYN-cookie values into a boolean")
require("int tcp_syncookies_status = 0;" in wan_start,
        "WAN startup must initialize dedicated SYN-cookie status")
wan_compact=" ".join(wan_start.split())
require("rc_network_sysctl_tcp_syncookies_allows_wan( tcp_syncookies_enabled, tcp_syncookies_status)" in wan_compact,
        "configured SYN-cookie failure must block WAN")
require(wan_start.index("sysctl_status = set_tcp_syncookies") < wan_start.index("if (create_cb_links() != 0)"),
        "SYN-cookie admission must run before callback links and WAN side effects")
tcp_abort_pos = wan_start.index("if (!rc_network_sysctl_tcp_syncookies_allows_wan(")
tcp_abort_publish = wan_start.index(
    "abort_status = wan_start_abort_with_remote_service_status(",
    tcp_abort_pos,
)
tcp_abort_errno_restore = wan_start.index(
    "rc_service_lifecycle_restore_errno(wan_start_failure_errno);",
    tcp_abort_publish,
)
tcp_abort_return = wan_start.index("return abort_status;", tcp_abort_errno_restore)
require(
    "rc_first_service_start_status(wan_start_status, tcp_syncookies_status)" in
    wan_start[tcp_abort_publish:tcp_abort_errno_restore] and
    "if (wan_start_status < 0 && wan_start_failure_errno > 0)" in
    wan_start[tcp_abort_publish:tcp_abort_errno_restore] and
    tcp_abort_pos < tcp_abort_publish < tcp_abort_errno_restore < tcp_abort_return,
    "WAN rejection must preserve exact SYN-cookie error, publish remote-service status, then restore errno")
require(wan_start.count("set_tcp_syncookies(")==1,
        "WAN startup must not duplicate or defer SYN-cookie setting")
require(wan_start.count("rc_first_service_start_status(")>=3,
        "WAN startup must preserve independent sysctl failures")
required=("trunk/user/rc/src/net.c","trunk/user/rc/src/common_ex.c",
 "trunk/user/rc/src/net_wan.c","trunk/user/rc/src/rc.h",
 "trunk/user/rc/src/network_sysctl.h",
 "trunk/user/rc/src/network_sysctl_policy.h",
 "trunk/user/rc/src/tests/network_sysctl_policy.c","scripts/check_network_sysctl_status.py")
spl=WF.split("jobs:",1)[0].split("  pull_request:",1)
require(len(spl)==2,"WAN workflow must have push and PR filters")
for trigger,label in ((spl[0],"push"),(spl[1],"pull_request")):
    for path in required:
        require('"'+path+'"' in trigger,label+" filter missing "+path)
require("network-sysctl-policy" in WF,"WAN workflow must compile/run the policy regression")
require("python3 scripts/check_network_sysctl_status.py" in WF,"WAN workflow must run source checker")
xy=XY.split("  workflow_dispatch:",1)[0]
for path in ("trunk/user/rc/src/net.c","trunk/user/rc/src/rc.h",
             "trunk/user/rc/src/common_ex.c","trunk/user/rc/src/net_wan.c",
             "trunk/user/rc/src/network_sysctl_policy.h"):
    require('"'+path+'"' in xy,"XY-C1 filter missing "+path)
# Boot-time TCP tweaks use the same first-failure/errno contract as WAN sysctls.
INIT=(RC/"init.c").read_text()
TCP_POLICY=(RC/"tcp_tweaks_policy.h").read_text()
TCP_TEST=(RC/"tests/tcp_tweaks_policy.c").read_text()
tcp_policy=body(TCP_POLICY,"rc_tcp_tweaks_apply(")
tcp_writer=body(NET,"write_tcp_tweak(void")
tcp_apply=body(NET,"set_tcp_tweaks(void)")
init_sysctl=body(INIT,"init_sysctl(void)")
require(
    "#include <limits.h>" in TCP_POLICY and
    "errno = 0;" in tcp_policy and "operation_errno = errno;" in tcp_policy and
    "int first_errno = 0;" in tcp_policy and
    "if (status > 0)" in tcp_policy and
    "first_errno = status;" in tcp_policy and
    "else if (status == -1)" in tcp_policy and
    "first_errno = operation_errno > 0 ? operation_errno : EIO;" in tcp_policy and
    "else if (status == INT_MIN)" in tcp_policy and
    "first_errno = -status;" in tcp_policy and
    "if (first_status != 0)" in tcp_policy and
    "errno = first_errno;" in tcp_policy,
    "TCP tweak loop must preserve errno paired with the first positive, raw -1 or encoded negative failure")
require(
    "failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);" in tcp_writer and
    tcp_writer.index("failure_errno =") < tcp_writer.index("logmessage(") <
    tcp_writer.index("errno = failure_errno;"),
    "TCP tweak diagnostics must not overwrite the original sysctl write errno")
require("return rc_tcp_tweaks_apply(write_tcp_tweak, NULL);" in tcp_apply and
        "status = set_tcp_tweaks();" in init_sysctl,
        "PID 1 early sysctl initialization must use the checked TCP tweak policy")
for token in (
    "test_negative_failure_preserves_first_errno_across_later_writes",
    "test_negative_failure_without_errno_uses_eio",
    "assert(errno == ENOSPC);",
    "assert(errno == EIO);",
    "writer.error[1] = EACCES;",
    "assert(errno == EACCES);",
    "writer.status[1] = -ENOSPC;",
    "writer.status[1] = INT_MIN;",
):
    require(token in TCP_TEST, "TCP tweak errno regression missing " + token)
require(
    "trunk/user/rc/src/init.c" in WF and
    "trunk/user/rc/src/tcp_tweaks_policy.h" in WF and
    "trunk/user/rc/src/tests/tcp_tweaks_policy.c" in WF and
    "Compile and run early TCP tweaks result policy regression" in WF,
    "WAN route workflow must track the init caller, TCP policy/test and execute the errno regression")
print("WAN startup/reload network sysctl result propagation: PASS")
