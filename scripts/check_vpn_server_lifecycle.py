#!/usr/bin/env python3
"""Semantic source contract for VPN server lifecycle serialization."""
from pathlib import Path
import re

ROOT=Path(__file__).resolve().parents[1]
def read(path): return (ROOT/path).read_text(encoding="utf-8")
def require(ok,msg):
    if not ok: raise AssertionError(msg)

def body(src,sig):
    # Match a complete function-name token. A line-start-only match rejects
    # signatures supplied without their return-type prefix, while an
    # unrestricted substring can confuse start_foo with restart_foo.
    for match in re.finditer(re.escape(sig), src):
        if match.start() and (src[match.start()-1].isalnum() or src[match.start()-1] == "_"):
            continue
        brace=src.find("{",match.end())
        terminator=src.find(";",match.end())
        if brace < 0:
            continue
        if terminator >= 0 and terminator < brace:
            # K&R C definitions (still used by this bundled pppd version)
            # put parameter declarations between ')' and '{'. Distinguish
            # them from prototypes, which terminate immediately with ';'.
            knr_declarations = src[match.end():brace]
            if not re.fullmatch(
                r"\s*(?:int\s+[A-Za-z_]\w*\s*;\s*)+",
                knr_declarations,
            ):
                continue
        depth=0; state="code"; i=brace
        while i<len(src):
            ch=src[i]; nxt=src[i+1] if i+1<len(src) else ""
            if state=="code":
                if ch=="/" and nxt=="*": state="comment"; i+=2; continue
                if ch=="/" and nxt=="/": state="line"; i+=2; continue
                if ch=='"': state="string"
                elif ch=="'": state="char"
                elif ch=="{": depth+=1
                elif ch=="}":
                    depth-=1
                    if depth==0: return src[brace+1:i]
            elif state=="comment":
                if ch=="*" and nxt=="/": state="code"; i+=2; continue
            elif state=="line":
                if ch==chr(10): state="code"
            elif state in ("string","char"):
                if ch==chr(92): i+=2; continue
                if (state=="string" and ch=='"') or (state=="char" and ch=="'"): state="code"
            i+=1
    raise AssertionError(f"missing function body: {sig}")
def braced_body(source, opening):
    """Extract a C compound statement beginning at an opening brace."""
    if opening < 0 or opening >= len(source) or source[opening] != "{":
        raise AssertionError("compound statement must start at an opening brace")
    depth=0; state="code"; quote=""; index=opening
    while index < len(source):
        char=source[index]
        nxt=source[index+1] if index+1 < len(source) else ""
        if state=="code":
            if char=="/" and nxt=="*":
                state="block"; index+=2; continue
            if char=="/" and nxt=="/":
                state="line"; index+=2; continue
            if char in ("'", '"'):
                quote=char; state="quote"
            elif char=="{":
                depth+=1
            elif char=="}":
                depth-=1
                if depth==0:
                    return source[opening+1:index], index+1
        elif state=="quote":
            if char==chr(92):
                index+=2; continue
            if char==quote:
                state="code"
        elif state=="line" and char==chr(10):
            state="code"
        elif state=="block" and char=="*" and nxt=="/":
            state="code"; index+=2; continue
        index+=1
    raise AssertionError("unterminated C compound statement")


def body_definition(src,sig):
    """Extract the definition when a forward declaration appears first."""
    start=src.rfind(sig)
    require(start>=0,f"missing function definition: {sig}")
    return body(src[start:],sig)

_definition_fixture = chr(10).join((
    "static int",
    "probe(int value);",
    "static int",
    "intermediate(void)",
    "{",
    "    return 0;",
    "}",
    "static int",
    "probe(int value)",
    "{",
    "    return value;",
    "}",
))
_definition_body=body_definition(_definition_fixture,"probe(int value)")
require("return value;" in _definition_body and "return 0;" not in _definition_body,
        "function-definition extraction must skip an earlier prototype")

_body_fixture = chr(10).join((
    "static int",
    "restart_probe(void);",
    "static int",
    "start_probe(void)",
    "{ return 7; }",
    "static int",
    "restart_probe(void)",
    "{ return 9; }",
))
require("return 7;" in body(_body_fixture,"start_probe(void)"),
        "body extraction must not match a helper-name suffix")
require("return 9;" in body(_body_fixture,"restart_probe(void)"),
        "body extraction must skip the matching forward declaration")

_body_comment_fixture=chr(10).join((
    "static int",
    "line_comment_probe(void)",
    "{",
    "    // braces inside comments must not close the function: }",
    "    /* block comment } */",
    "    return 1;",
    "}",
))
require("return 1;" in body(_body_comment_fixture,"line_comment_probe(void)"),
        "body extraction must resume after a line comment")

_body_knr_fixture=chr(10).join((
    "static int",
    "legacy_probe(value)",
    "    int value;",
    "{",
    "    return value;",
    "}",
))
require("return value;" in body(_body_knr_fixture,"legacy_probe(value)"),
        "body extraction must accept K&R parameter declarations before the opening brace")
def ordered(txt,tokens,label):
    pos=-1
    for token in tokens:
        found=txt.find(token,pos+1); require(found>=0,f"{label}: missing/out of order {token!r}")
        pos=found

vpn=read("trunk/user/rc/src/vpn_server.c")
vpn_openvpn=read("trunk/user/rc/src/vpn_openvpn.c")
openvpn_server_lease_policy=read("trunk/user/rc/src/openvpn_server_lease_policy.h")
openvpn_ccd_name_policy=read("trunk/user/rc/src/openvpn_ccd_name_policy.h")
openvpn_server_lease_test=read("trunk/user/rc/src/tests/openvpn_server_lease_policy.c")
wait_policy=read("trunk/user/rc/src/service_wait_policy.h")
wait_test=read("trunk/user/rc/src/tests/service_wait_policy.c")
retry_policy=read("trunk/user/rc/src/rc_io_retry_policy.h")
retry_policy_test=read("trunk/user/rc/src/tests/rc_io_retry_policy.c")
config_file_sync=read("trunk/user/rc/src/config_file_sync.h")
config_file_sync_test=read("trunk/user/rc/src/tests/config_file_sync_parent_path.c")
cert_script=read("trunk/user/openvpn/openvpn-cert.sh")
cert_input_policy=read("trunk/user/rc/src/openvpn_cert_input_policy.h")
cert_input_policy_test=read("trunk/user/rc/src/tests/openvpn_cert_input_policy.c")
config_policy=read("trunk/user/rc/src/vpn_server_config_policy.h")
ap_mode_policy=read("trunk/user/rc/src/vpn_ap_mode_policy.h")
config_policy_test=read("trunk/user/rc/src/tests/vpn_server_config_policy.c")
server_restart_policy_test=read("trunk/user/rc/src/tests/vpn_server_restart_policy.c")
route_status_policy=read("trunk/user/rc/src/route_status_policy.h")
route_status_test=read("trunk/user/rc/src/tests/route_status_policy.c")
rc_header=read("trunk/user/rc/src/rc.h")
lock=read("trunk/user/rc/src/vpn_server_lifecycle_lock.h")
lifecycle_lock_test=read("trunk/user/rc/src/tests/vpn_server_lifecycle_lock.c")
lease_lock=read("trunk/user/rc/src/vpn_server_lease_lock.h")
lease_lock_test=read("trunk/user/rc/src/tests/vpn_server_lease_lock.c")
lease_lock_ppp_test=read("trunk/user/rc/src/tests/vpn_server_lease_lock_ppp.c")
lease_policy=read("trunk/user/rc/src/vpn_server_lease_policy.h")
lease_policy_test=read("trunk/user/rc/src/tests/vpn_server_lease_policy.c")
route_acl_policy=read("trunk/user/rc/src/vpn_server_route_acl_policy.h")
route_acl_policy_test=read("trunk/user/rc/src/tests/vpn_server_route_acl_policy.c")
rc=read("trunk/user/rc/src/rc.c")
services=read("trunk/user/rc/src/services.c")
services_ex=read("trunk/user/rc/src/services_ex.c")
boot_services=body(services,"int\nstart_services_once(int is_ap_mode, int *fatal_rollback_status,")
boot_services_compact = "".join(boot_services.split())
require("errno=0;vpn_start_status=start_vpn_server();vpn_start_errno=errno;" in boot_services_compact and
        "if(vpn_start_status!=0)logmessage(LOGNAME,\"VPNserverbootstartupfailed(status=%d,errno=%d)\",vpn_start_status,vpn_start_errno);" in boot_services_compact and
        "start_status=rc_service_start_status_with_errno(start_status,vpn_start_status,vpn_start_errno);" in boot_services_compact and
        "rc_first_service_start_status(start_status,vpn_start_status)" not in boot_services_compact,
        "boot must log VPN startup failures and preserve captured errno in first-error aggregation")
# VPN/WireGuard revocation is a separate pre-service barrier, not part of
# start_services_once(): every denied remote listener must be stopped before
# any later service startup can expose it.
remote_stop_registry = services.split(
    "services_remote_listener_boot_stop_functions[] = {", 1
)[1].split("\n};", 1)[0]
require("stop_vpn_server" in remote_stop_registry and
        "#if defined(APP_WIREGUARD)" in remote_stop_registry and
        "stop_wireguard" in remote_stop_registry,
        "pre-service remote listener registry must contain VPN and guarded WireGuard stop hooks")

boot_listener_preflight = body_definition(
    services, "services_prepare_boot_listener_policy("
)
boot_listener_preflight_compact = "".join(boot_listener_preflight.split())
for token in (
    "firewall_startup_policy_stop_boot_listener_groups_if_denied(",
    "allow_remote_listeners,",
    "services_remote_listener_boot_stop_functions,",
    "&remote_result,",
    "remote_result.status",
    "remote_result.saved_errno",
    "first_errno=remote_result.saved_errno",
    "if(status!=0)errno=first_errno;",
    "returnstatus;",
):
    require(token in boot_listener_preflight_compact,
            "remote VPN pre-service stop contract missing: " + token)
require('"remote VPN listener pre-service containment failed (status=%d errno=%d)"' in
        boot_listener_preflight and
        "remote_result.status, remote_result.saved_errno" in boot_listener_preflight,
        "remote VPN containment failure must be logged with the captured operation errno")

firewall_startup_policy_test = read(
    "trunk/user/rc/src/tests/firewall_startup_policy.c"
)
for marker in (
    "test_boot_listener_preflight_attempts_all_groups_and_preserves_each_errno",
    "test_boot_listener_preflight_ap_mode_still_stops_remote_and_upnp",
):
    require(marker in firewall_startup_policy_test and marker + "();" in firewall_startup_policy_test,
            "boot listener policy regression is missing or not invoked: " + marker)

init_router = body_definition(rc, "init_router(void)")
containment_call = init_router.index(
    "boot_listener_containment_status = services_prepare_boot_listener_policy("
)
containment_failure = init_router.index(
    "if (boot_listener_containment_status != 0)", containment_call
)
containment_fatal = init_router.index(
    "return INIT_ROUTER_RESULT_FATAL;", containment_failure
)
service_start = init_router.index(
    "start_services_once(", containment_call
)
require(containment_call < containment_failure < containment_fatal < service_start,
        "PID 1 must abort on unconfirmed listener containment before starting services")
require("stop_vpn_server()" not in boot_services and
        "stop_wireguard()" not in boot_services,
        "remote listener teardown must not be deferred into ordinary service startup")
net_ppp=read("trunk/user/rc/src/net_ppp.c")
xl2tpd_control_fifo=read("trunk/user/rc/src/vpn_client_control_fifo.h")
xl2tpd_control_policy=read("trunk/user/rc/src/xl2tpd_control_policy.h")
xl2tpd_control_policy_test=read("trunk/user/rc/src/tests/xl2tpd_control_policy.c")
xl2tpd_control_fifo_test=read("trunk/user/rc/src/tests/vpn_client_control_fifo.c")
xl2tpd_source=read("trunk/user/xl2tpd/src/xl2tpd.c")
xl2tpd_file=read("trunk/user/xl2tpd/src/file.c")
xl2tpd_file_header=read("trunk/user/xl2tpd/src/file.h")
xl2tpd_lns_policy=read("trunk/user/xl2tpd/src/xl2tpd_lns_reload_policy.h")
xl2tpd_lns_test=read("trunk/user/xl2tpd/src/tests/xl2tpd_lns_reload_policy.c")
xl2tpd_string_policy=read("trunk/user/xl2tpd/src/xl2tpd_string_policy.h")
xl2tpd_string_test=read("trunk/user/xl2tpd/src/tests/xl2tpd_string_policy.c")
xl2tpd_ipv4_range_policy=read("trunk/user/xl2tpd/src/xl2tpd_ipv4_range_policy.h")
xl2tpd_ipv4_range_test=read("trunk/user/xl2tpd/src/tests/xl2tpd_ipv4_range_policy.c")
xl2tpd_config_line_policy=read("trunk/user/xl2tpd/src/xl2tpd_config_line_policy.h")
xl2tpd_config_line_test=read("trunk/user/xl2tpd/src/tests/xl2tpd_config_line_policy.c")
xl2tpd_makefile=read("trunk/user/xl2tpd/src/Makefile")
workflow=read(".github/workflows/vpn-server-stability.yml")
dev_init=read("trunk/user/scripts/files/sbin/dev_init.sh")

xl2tpd_policy=read("trunk/user/rc/src/xl2tpd_start_policy.h")
xl2tpd_test=read("trunk/user/rc/src/tests/xl2tpd_start_policy.c")
l2tp_config_file=read("trunk/user/rc/src/l2tp_config_file.h")
l2tp_config_file_test=read("trunk/user/rc/src/tests/l2tp_config_file.c")
mwan=read("trunk/user/pppoe/mwan.sh")

rpl2tp_start=body(net_ppp,"static int\nstart_rpl2tp(int unit)")
require('#include "l2tp_config_file.h"' in net_ppp and
        'l2tp_config_file_publish("/etc/l2tp", "l2tp.conf"' in rpl2tp_start and
        "rpl2tp_config_write" in rpl2tp_start and
        "mkdir_if_none(" not in rpl2tp_start and
        "fopen(" not in rpl2tp_start and
        "chmod(" not in rpl2tp_start,
        "rp-l2tp must use the no-follow atomic configuration publisher")
for token in ("O_DIRECTORY", "O_NOFOLLOW", "fstat(fd, &st)",
              "st.st_uid != geteuid()", "fchmod(fd, safe_mode)",
              "path_st.st_ino != st.st_ino", "mkstemp(temporary_path)",
              "st.st_nlink != 1", "rename(temporary_path, target_path)",
              "unlink(temporary_path)"):
    require(token in l2tp_config_file,f"rp-l2tp config helper missing safety invariant {token}")
for token in ("test_symlink_directory_is_rejected",
              "test_file_symlink_is_replaced_without_touching_target",
              "test_failed_publish_preserves_existing_file_and_cleans_temp",
              "umask(0000)", "ENOSPC", "(st.st_mode & 0777) != 0600"):
    require(token in l2tp_config_file_test,f"rp-l2tp config regression missing {token}")

safe_start_xl2tpd = body(net_ppp, "static int\nsafe_start_xl2tpd_locked_with_policy(int allow_vpn_server)")
safe_start_xl2tpd_compact = "".join(safe_start_xl2tpd.split())
require("unsignedintvpn_server_address=0,vpn_server_mask=0;" in
        safe_start_xl2tpd_compact and
        "unsignedintvpn_pool_start=0,vpn_pool_end=0;" in
        safe_start_xl2tpd_compact and all(
            token in safe_start_xl2tpd_compact for token in (
                "writer_context.vpn_server_address=vpn_server_address;",
                "writer_context.vpn_server_mask=vpn_server_mask;",
                "writer_context.vpn_pool_start=vpn_pool_start;",
                "writer_context.vpn_pool_end=vpn_pool_end;",
            )
        ),
        "disabled VPN server must pass initialized zero address-pool values to the writer")
config_publish = safe_start_xl2tpd.index('l2tp_config_file_publish("/etc", "xl2tpd.conf"')
lns_refresh_gate = safe_start_xl2tpd.index("if (presence_status == 1) {", config_publish)
lns_refresh_call = safe_start_xl2tpd.index("xl2tpd_refresh_lns_config();", lns_refresh_gate)
refresh_gate = safe_start_xl2tpd.index("if (presence_status == 1 && use_vpnc", lns_refresh_call)
refresh_call = safe_start_xl2tpd.index("xl2tpd_refresh_vpnc_lac(", refresh_gate)
start_failure = safe_start_xl2tpd.index("if (presence_status < 0)", refresh_call)
refresh_block = safe_start_xl2tpd[lns_refresh_gate:start_failure]
require(config_publish < lns_refresh_gate < lns_refresh_call < refresh_gate < refresh_call < start_failure and
        "refresh_status = xl2tpd_refresh_lns_config();" in refresh_block and
        "cannot synchronize live xl2tpd default-LNS configuration" in refresh_block and
        "writer_context.vpnc_peer" in refresh_block and
        "writer_context.vpnc_user" in refresh_block and
        "refresh_status = xl2tpd_refresh_vpnc_lac(" in refresh_block and
        "presence_status = refresh_status;" in refresh_block and
        "refresh_status == XL2TPD_START_STATUS_UNKNOWN" in refresh_block,
        "running xl2tpd must ACK default-LNS refresh before applying a live VPNC LAC update")
lns_parser = body(xl2tpd_file, "static int\nread_default_lns_config(struct lns **candidate_out)")
lns_publish = body(xl2tpd_file, "int\nreload_lns_config(void)")
string_setter = body(
    xl2tpd_file, "int set_string (char *word, char *value, char *ptr, int len)"
)
require('#include "xl2tpd_string_policy.h"' in xl2tpd_file and
        "xl2tpd_string_copy(ptr, (size_t)len, value)" in string_setter and
        "if (len <= 0)" in string_setter and
        "length >= destination_size" in xl2tpd_string_policy and
        "errno = ENAMETOOLONG;" in xl2tpd_string_policy and
        "memset(destination, 0, destination_size);" in xl2tpd_string_policy and
        "test_largest_terminated_value_is_accepted" in xl2tpd_string_test and
        "test_exact_capacity_is_rejected_without_mutation" in xl2tpd_string_test and
        "test_invalid_arguments_are_rejected" in xl2tpd_string_test,
        "xl2tpd fixed-size string options must reject unterminated overlong values")
require("xl2tpd_string_policy.h" in xl2tpd_makefile.split("HDRS=", 1)[1].splitlines()[0] and
        "file.o: xl2tpd_lns_reload_policy.h xl2tpd_string_policy.h xl2tpd_ipv4_range_policy.h" in xl2tpd_makefile and
        workflow.count("      - 'trunk/user/xl2tpd/src/xl2tpd_string_policy.h'") == 2 and
        workflow.count("      - 'trunk/user/xl2tpd/src/tests/xl2tpd_string_policy.c'") == 2 and
        "Compile and run bounded xl2tpd string-copy regression" in workflow,
        "VPN workflow and xl2tpd Makefile must cover the bounded string-copy contract")

range_setter = body(
    xl2tpd_file, "struct iprange *set_range (char *word, char *value, struct iprange *in)"
)
auth_setter = body(xl2tpd_file, "int set_authfile (char *word, char *value, int context, void *item)")
lns_setter = body(xl2tpd_file, "int set_lns (char *word, char *value, int context, void *item)")
config_parser = body(xl2tpd_file, "int parse_config (FILE * f)")
require('#include "xl2tpd_ipv4_range_policy.h"' in xl2tpd_file and
        "xl2tpd_ipv4_range_expand_suffix(ip_hi, sizeof(ip_hi), d)" in range_setter and
        "xl2tpd_string_copy(ip_hi, sizeof(ip_hi), value)" in range_setter and
        "strcpy(ip_hi, value)" not in range_setter and "if (!ipr)" in range_setter and
        "xl2tpd_string_copy(((struct global *)item)->authfile" in auth_setter and
        "xl2tpd_string_copy(ipr->hostname, sizeof(ipr->hostname), value)" in lns_setter and
        "if (!ipr)" in lns_setter and "xl2tpd_string_copy(gconfig.authfile" in xl2tpd_file,
        "xl2tpd parser must reject overlong auth paths, LNS hosts and unsafe IP-range expansion")
require("xl2tpd_string_copy(entry_name, sizeof(entry_name), d)" in config_parser and
        "LNS entry name must be shorter than %d bytes" in config_parser and
        "LAC entry name must be shorter than %d bytes" in config_parser and
        "memcpy(((struct lns *)data)->entname, entry_name" in config_parser and
        "memcpy(((struct lac *)data)->entname, entry_name" in config_parser and
        "strncpy (((struct lns *) data)->entname" not in config_parser and
        "strncpy (((struct lac *) data)->entname" not in config_parser,
        "LNS/LAC section names must be validated before publishing fixed-size fields")
require("test_single_component_suffix" in xl2tpd_ipv4_range_test and
        "test_two_component_suffix" in xl2tpd_ipv4_range_test and
        "test_three_component_suffix" in xl2tpd_ipv4_range_test and
        "test_missing_prefix_component_is_rejected_without_mutation" in xl2tpd_ipv4_range_test and
        "test_capacity_failure_is_rejected_without_mutation" in xl2tpd_ipv4_range_test and
        "test_unterminated_input_is_rejected" in xl2tpd_ipv4_range_test and
        "dots_to_replace = suffix_dots + 1U;" in xl2tpd_ipv4_range_policy and
        "remaining = address_size -" in xl2tpd_ipv4_range_policy and
        "memcpy(replacement, suffix, suffix_length + 1U);" in xl2tpd_ipv4_range_policy,
        "abbreviated IPv4 suffixes need bounded expansion and edge-case regression coverage")
require("xl2tpd_ipv4_range_policy.h" in xl2tpd_makefile.split("HDRS=",1)[1].splitlines()[0] and
        "file.o: xl2tpd_lns_reload_policy.h xl2tpd_string_policy.h xl2tpd_ipv4_range_policy.h xl2tpd_config_line_policy.h" in xl2tpd_makefile and
        workflow.count("      - 'trunk/user/xl2tpd/src/xl2tpd_ipv4_range_policy.h'") == 2 and
        workflow.count("      - 'trunk/user/xl2tpd/src/tests/xl2tpd_ipv4_range_policy.c'") == 2 and
        "Compile and run bounded xl2tpd IPv4 range suffix regression" in workflow,
        "VPN workflow and Makefile must cover IPv4 suffix contract")

require('#include "xl2tpd_config_line_policy.h"' in xl2tpd_file and
        "xl2tpd_config_line_read(f, buf, sizeof(buf))" in config_parser and
        "fgets (buf, sizeof (buf), f)" not in config_parser and
        "buf[strlen(buf) - 1]" not in config_parser and
        "errno == EILSEQ" in config_parser and
        "errno == EOVERFLOW" in config_parser and
        "xl2tpd_config_line_read(fp, buf, sizeof(buf))" in lns_parser and
        "fgets(buf, sizeof(buf), fp)" not in lns_parser and
        "line_status < 0" in lns_parser and
        "embedded_nul = 1;" in xl2tpd_config_line_policy and
        "overlong = 1;" in xl2tpd_config_line_policy and
        "if (comment_started)" in xl2tpd_config_line_policy and
        "test_embedded_nul_at_start_is_rejected_and_drained" in xl2tpd_config_line_test and
        "test_embedded_nul_after_text_is_rejected" in xl2tpd_config_line_test and
        "test_overlong_line_is_rejected_and_drained" in xl2tpd_config_line_test and
        "test_long_trailing_comment_is_ignored_without_overflow" in xl2tpd_config_line_test and
        "test_max_capacity_option_can_have_trailing_comment" in xl2tpd_config_line_test and
        "test_comment_after_oversized_option_does_not_hide_overflow" in xl2tpd_config_line_test,
        "xl2tpd config reader must reject embedded NUL/overlong options and preserve long comment handling")
require("xl2tpd_config_line_policy.h" in xl2tpd_makefile.split("HDRS=", 1)[1].splitlines()[0] and
        "file.o: xl2tpd_lns_reload_policy.h xl2tpd_string_policy.h xl2tpd_ipv4_range_policy.h xl2tpd_config_line_policy.h" in xl2tpd_makefile and
        workflow.count("      - 'trunk/user/xl2tpd/src/xl2tpd_config_line_policy.h'") == 2 and
        workflow.count("      - 'trunk/user/xl2tpd/src/tests/xl2tpd_config_line_policy.c'") == 2 and
        "Compile and run xl2tpd config-line framing regression" in workflow,
        "xl2tpd line framing helper must be built and exercised in VPN lifecycle workflow")




require('fopen(gconfig.configfile,"r")' in "".join(lns_parser.split()) and
        "parse_one_option(s, t, CONTEXT_LNS | CONTEXT_DEFAULT," in lns_parser and
        "read_default_lns_config(&candidate)" in lns_publish and
        "xl2tpd_lns_reload_publish(&deflns, &retired_deflns, candidate)" in lns_publish and
        "free_lns_config(candidate)" in lns_publish and
        "extern int reload_lns_config (void);" in xl2tpd_file_header,
        "default-LNS reload must parse into a candidate and publish only after validation")
require("case 'n':" in xl2tpd_source and
        "reload_lns_config () == 0" in xl2tpd_source and
        '"%02i OK\\n"' in xl2tpd_source,
        "xl2tpd must ACK or reject the dedicated default-LNS reload command")
require("xl2tpd_lns_reload_publish" in xl2tpd_lns_policy and
        "entry->config = *active;" in xl2tpd_lns_policy and
        "xl2tpd_lns_config_equal" in xl2tpd_lns_policy and
        "xl2tpd_lns_reload_ranges_equal" in xl2tpd_lns_policy and
        "xl2tpd_lns_config_equal(deflns, candidate)" in lns_publish and
        lns_publish.index("xl2tpd_lns_config_equal(deflns, candidate)") <
        lns_publish.index("xl2tpd_lns_reload_publish(") and
        "test_publish_retires_old_config_until_daemon_exit" in xl2tpd_lns_test and
        "test_removing_default_preserves_existing_session_config" in xl2tpd_lns_test and
        "test_identical_configuration_ignores_runtime_state" in xl2tpd_lns_test and
        "test_configuration_changes_are_detected" in xl2tpd_lns_test and
        "test_invalid_publish_arguments_fail_closed" in xl2tpd_lns_test,
        "default-LNS reload must skip identical snapshots and preserve old objects for active tunnels")
require("shared xl2tpd LNS reload lifetime regression" in workflow and
        "trunk/user/xl2tpd/src/tests/xl2tpd_lns_reload_policy.c" in workflow and
        "trunk/user/xl2tpd/src/file.c" in workflow and
        "trunk/user/xl2tpd/src/xl2tpd_lns_reload_policy.h" in workflow,
        "VPN workflow must run LNS lifetime regression and watch parser source paths")

require("XL2TPD_START_STATUS_UNKNOWN (-2)" in xl2tpd_policy,
        "shared xl2tpd must expose a distinct unverified-presence status")
presence_failure_policy = body(
    xl2tpd_policy, "xl2tpd_start_policy_presence_failure_result("
)
require("presence == PROCESS_PRESENCE_ABSENT ? -1" in presence_failure_policy and
        "XL2TPD_START_STATUS_UNKNOWN" in presence_failure_policy,
        "only verified ABSENT may authorize dependency-marker rollback")
presence_wait_policy = body(
    xl2tpd_policy, "xl2tpd_start_policy_wait_for_presence("
)
require("enum process_presence *last_presence_out" in
        xl2tpd_policy[xl2tpd_policy.index("xl2tpd_start_policy_wait_for_presence("):] and
        "*last_presence_out = PROCESS_PRESENCE_UNKNOWN;" in presence_wait_policy and
        "*last_presence_out = presence;" in presence_wait_policy,
        "xl2tpd readiness policy must publish final process inventory state")
require("last_presence == PROCESS_PRESENCE_UNKNOWN" in xl2tpd_test and
        "last_presence == PROCESS_PRESENCE_ABSENT" in xl2tpd_test and
        "last_presence == PROCESS_PRESENCE_RUNNING" in xl2tpd_test,
        "xl2tpd readiness regression must distinguish final ABSENT from UNKNOWN")
retry_wait_failure_test = body(
    xl2tpd_test,
    "test_detached_xl2tpd_retry_wait_failure_invalidates_absence(void)"
)
require("fixture.states[0] = PROCESS_PRESENCE_ABSENT;" in retry_wait_failure_test and
        "fixture.wait_results[1] = EINTR;" in retry_wait_failure_test and
        "last_presence == PROCESS_PRESENCE_UNKNOWN" in retry_wait_failure_test and
        "xl2tpd_start_policy_presence_failure_result(last_presence)" in
        retry_wait_failure_test,
        "failed retry delay must invalidate a stale ABSENT snapshot before owner-marker rollback")
retry_wait_block = presence_wait_policy[presence_wait_policy.index("wait_fn(XL2TPD_START_RETRY_WAIT_SECONDS"):]
require("*last_presence_out = PROCESS_PRESENCE_UNKNOWN;" in retry_wait_block,
        "retry-wait failure must downgrade the previous process snapshot to UNKNOWN")

initial_scan_gate = safe_start_xl2tpd.index(
    'process_inventory_scan("xl2tpd", &process_snapshot)'
)
initial_scan_failure = safe_start_xl2tpd.index(
    "if (presence_status < 0)", initial_scan_gate
)
require("return XL2TPD_START_STATUS_UNKNOWN;" in
        safe_start_xl2tpd[initial_scan_failure:initial_scan_failure + 500],
        "initial unknown inventory must preserve shared-owner markers")
safe_start_xl2tpd_compact = "".join(safe_start_xl2tpd.split())
require("xl2tpd_start_process_presence(" in safe_start_xl2tpd_compact and
        "xl2tpd_start_policy_presence_failure_result(final_presence)" in
        safe_start_xl2tpd_compact and
        "&saved_errno,&final_presence" in safe_start_xl2tpd_compact and
        "returnpresence_status;" in safe_start_xl2tpd_compact,
        "post-launch failure must preserve unverified presence through marker rollback")
xl2tpd_public_start = body(net_ppp, "safe_start_xl2tpd(void)")
require("if (result >= 0)" in xl2tpd_public_start and
        "result = XL2TPD_START_STATUS_UNKNOWN;" in xl2tpd_public_start,
        "lifecycle lock-release failure must not invite owner rollback")
require('#include "vpn_client_control_fifo.h"' in net_ppp and
        '#include "xl2tpd_control_policy.h"' in net_ppp,
        "shared xl2tpd control transport and policy headers must be included by net_ppp")
for token in ("mkstemp(response_path_template)", "O_NOFOLLOW",
              "response_stat.st_ino != temporary_stat.st_ino",
              "vpn_client_control_fifo_open_writer_wait",
              "vpn_client_control_fifo_write_fd", "response_attempts",
              "ETIMEDOUT", "unlink(response_path_template)"):
    require(token in xl2tpd_control_fifo,
            "xl2tpd acknowledgement transport missing safety invariant " + token)
response_parent = body(xl2tpd_control_fifo, "vpn_client_control_fifo_response_parent_is_private(")
response_directory = body(xl2tpd_control_policy, "xl2tpd_control_prepare_response_directory(")
refresh_function = body(net_ppp, "xl2tpd_refresh_vpnc_lac(")
require('#define XL2TPD_CONTROL_RESPONSE_DIRECTORY "/tmp/xl2tpd-control-results"' in xl2tpd_control_policy and
        '#define XL2TPD_CONTROL_RESPONSE_PATH_TEMPLATE XL2TPD_CONTROL_RESPONSE_DIRECTORY "/rc-XXXXXX"' in xl2tpd_control_policy,
        "xl2tpd ACK files must live under the private sticky-/tmp namespace")
for token in ('lstat("/tmp", &temporary_stat)', "temporary_stat.st_uid != 0",
              "(temporary_stat.st_mode & S_ISVTX) == 0",
              "mkdir(XL2TPD_CONTROL_RESPONSE_DIRECTORY, 0700)",
              "lstat(XL2TPD_CONTROL_RESPONSE_DIRECTORY, &response_stat)",
              "response_stat.st_uid != geteuid()",
              "(response_stat.st_mode & 07777) != 0700"):
    require(token in response_directory,
            "xl2tpd private response directory missing invariant " + token)
require("required_dir 1777 /tmp || exit 1" in dev_init and
        "required_dir 777 /var/run || exit 1" in dev_init,
        "ACK response path must respect actual boot tmpfs permissions")
require("lstat(directory, &st)" in response_parent and
        "(st.st_mode & 07777) != 0700" in response_parent,
        "ACK response parent must be a no-follow, owner-private directory")
require(refresh_function.index("xl2tpd_control_prepare_response_directory()") <
        refresh_function.index("vpn_client_control_fifo_request_file_response(") and
        "&request_sent" in refresh_function and
        "return request_sent ? XL2TPD_START_STATUS_UNKNOWN : -1;" in refresh_function and
        "return XL2TPD_START_STATUS_UNKNOWN;" in refresh_function,
        "uncertain live LAC updates must preserve the newly published VPNC owner marker")
require("test_response_directory_is_private_under_sticky_tmp" in xl2tpd_control_policy_test,
        "xl2tpd policy regression must exercise the production ACK directory")

for token in ("autodial=no", "route_rdgw=%d", "lns=%s;name=%s",
              "xl2tpd_control_value_is_safe",
              "response[length - 1U] != '\\n'"):
    require(token in xl2tpd_control_policy,
            "xl2tpd live LAC policy missing " + token)
for token in ("vpn.example.net", "vpn;autodial=yes", "user;lns=evil",
              "Configuration parse error",
              "xl2tpd_control_response_errno(status) == ENOMEM"):
    require(token in xl2tpd_control_policy_test,
            "xl2tpd control policy regression missing " + token)
require("test_acknowledged_response(fifo, dir, 1)" in xl2tpd_control_fifo_test and
        "test_acknowledged_response(fifo, dir, 0)" in xl2tpd_control_fifo_test and
        "request_sent == 1" in xl2tpd_control_fifo_test and
        "test_request_not_sent_before_fifo_open" in xl2tpd_control_fifo_test,
        "control FIFO tests must distinguish ACK, timeout-after-send, and pre-send failure")
require("xl2tpd live VPNC LAC control policy regression" in workflow and
        "trunk/user/rc/src/tests/xl2tpd_control_policy.c" in workflow,
        "VPN workflow must run live LAC policy tests and watch its source paths")
net_wan=read("trunk/user/rc/src/net_wan.c")
vpn_client=read("trunk/user/rc/src/vpn_client.c")
makefile=read("trunk/user/rc/src/Makefile")
workflow=read(".github/workflows/vpn-server-stability.yml")
test=read("trunk/user/rc/src/tests/vpn_server_lifecycle_lock.c")
callback_policy=read("trunk/user/rc/src/vpn_server_callback_policy.h")
callback_test=read("trunk/user/rc/src/tests/vpn_server_callback_policy.c")
service_start_status=read("trunk/user/rc/src/service_start_status.h")
client_callback_policy=read("trunk/user/rc/src/vpn_client_callback_policy.h")
client_callback_test=read("trunk/user/rc/src/tests/vpn_client_callback_policy.c")
client_restart_policy=read("trunk/user/rc/src/vpn_client_restart_policy.h")
restart_policy=read("trunk/user/rc/src/vpn_server_restart_policy.h")
restart_policy_test=read("trunk/user/rc/src/tests/vpn_server_restart_policy.c")
process_pidfile=read("trunk/user/shared/src/process_pidfile.c")
pppd_ipcp=read("trunk/user/pppd/ppp-2.4.7/pppd/ipcp.c")
pppd_main=read("trunk/user/pppd/ppp-2.4.7/pppd/main.c")
pppd_options=read("trunk/user/pppd/ppp-2.4.7/pppd/options.c")
for signature,label in (
    ("ipup_vpns_main(int argc, char **argv)", "up"),
    ("ipdown_vpns_main(int argc, char **argv)", "down"),
):
    callback=body(vpn,signature)
    if label == "up":
        ordered(callback,[
            "hook_status = _eval(hook_argv, NULL, 0, NULL);",
            "if (hook_status != 0)",
            "cleanup_failed = 1;",
            "return cleanup_failed ? -1 : 0;"
        ], "VPN up custom hook result")
    else:
        ordered(callback,[
            "hook_status = _eval(hook_argv, NULL, 0, NULL);",
            "if (hook_status != 0)",
            "cleanup_failed = 1;",
            "if (cleanup_failed) {",
            "return -1;",
            "return 0;"
        ], "VPN down custom hook result")
require("test_vpn_server_custom_hook_failure_is_not_hidden" in route_status_test,
        "VPN server custom-hook failure regression missing")
require('#include "route_status_policy.h"' in vpn,
        "VPN server remote-LAN callbacks must use shared route-result policy")
require("int" + chr(10) + "vpns_route_to_remote_lan(" in vpn and
        "int vpns_route_to_remote_lan(const char *cname, char *ifname, char *gw, int add);" in rc_header,
        "VPN remote-LAN helper must expose operation status")
vpn_remote_route=body(vpn,"vpns_route_to_remote_lan(const char *cname, char *ifname, char *gw, int add)")
ordered(vpn_remote_route,[
    "if (!ifname || !ifname[0])",
    "vpn_server_route_acl_peer_lookup_status(cname)",
    "if (peer_lookup_status < 0)",
    "if (peer_lookup_status == 0)",
    "vpn_server_read_route_acl_snapshot(&snapshot)",
    "route_add(ifname, 0,",
    "route_del(ifname, 0,",
    "route_status_idempotent_add(route_status)",
    "route_status_idempotent_delete(route_status)",
    "if (route_status != 0)",
    "return route_status",
], "VPN server remote-LAN route status")
require("route_status_idempotent_add(EEXIST) == 0" in route_status_test and
        "route_status_idempotent_delete(ESRCH) == 0" in route_status_test and
        "test_vpn_server_remote_route_failure_survives_later_callback_work" in route_status_test,
        "VPN server route idempotence/error regression missing")
for signature,call,label in (
    ("ipup_vpns_main(int argc, char **argv)",
     "vpns_route_to_remote_lan(peer_name, argv[1], NULL, 1)", "up"),
    ("ipdown_vpns_main(int argc, char **argv)",
     "vpns_route_to_remote_lan(peer_name, argv[1], NULL, 0)", "down"),
):
    callback=body(vpn,signature)
    if label == "up":
        ordered(callback,[
            "route_status = "+call+";",
            "if (route_status != 0)",
            "cleanup_failed = 1;",
            "vpn_server_lifecycle_lock_release(lifecycle_fd)",
            "return cleanup_failed ? -1 : 0;"
        ], "VPN up callback route result")
    else:
        ordered(callback,[
            "route_status = "+call+";",
            "if (route_status != 0)",
            "cleanup_failed = 1;",
            "vpn_server_lifecycle_lock_release(lifecycle_fd)",
            "if (cleanup_failed) {",
            "return -1;",
            "return 0;"
        ], "VPN down callback route result")
require('#include "vpn_server_lifecycle_lock.h"' in vpn,"missing lifecycle lock include")
require("vpn_server.o" in makefile,"vpn_server.o missing from RC build")
for t in ("O_NOFOLLOW","O_CLOEXEC","fstat(fd, &st)","S_ISREG(st.st_mode)",
          "st.st_uid != geteuid()","st.st_nlink != 1","(st.st_mode & 077) != 0",
          "F_SETLK","VPN_SERVER_LIFECYCLE_LOCK_WAIT_SECONDS","EBUSY","EINTR","EAGAIN"):
    require(t in lock,f"lock helper missing safety property {t}")
require("unlink(" not in lock and "unlinkat(" not in lock,"stable lock inode may not be unlinked")
tmp_directory_policy = body(
    lock, "vpn_server_lifecycle_lock_tmp_directory_is_trusted("
)
require('lstat("/tmp", &tmp_stat)' in lock and
        "vpn_server_lifecycle_lock_tmp_directory_is_trusted(&tmp_stat)" in lock,
        "production lifecycle-lock acquisition must validate /tmp before opening its lock inode")
for token in ("!S_ISDIR(tmp_stat->st_mode)", "tmp_stat->st_uid != (uid_t)0",
              "(tmp_stat->st_mode & S_ISVTX) == 0"):
    require(token in tmp_directory_policy,
            "lifecycle lock parent-directory trust policy missing " + token)
require("test_lifecycle_tmp_directory_policy" in lifecycle_lock_test and
        "S_ISVTX" in lifecycle_lock_test and
        "tmp_stat.st_uid = (uid_t)1000" in lifecycle_lock_test,
        "lifecycle lock regression must reject non-sticky, non-root and non-directory parents")
lease_prune = body(vpn, "vpns_prune_lease_file(const char *disconnected_ifname, int *remaining_clients)")
require("config_file_unlink_staged(temp_path)" in lease_prune and
        "unlink(" not in lease_prune,
        "VPN lease pruning must retry temporary-file cleanup without changing its primary error")
lease_prune_compact = "".join(lease_prune.split())
require(
    "rc_io_open_with_retry(VPN_SERVER_LEASE_FILE,O_RDONLY|O_NOFOLLOW,rc_io_system_open,NULL)"
    in lease_prune_compact,
    "VPN lease pruning must retain O_NOFOLLOW while retrying bounded EINTR opens",
)

prune_failed_cleanup = lease_prune[lease_prune.rindex("\nfailed:"):]
ordered(prune_failed_cleanup, [
    "saved_errno = errno > 0 ? errno : EIO;",
    "cleanup_status = fclose(input);",
    "cannot close VPN lease source after prune failure",
    "cleanup_status = fclose(output);",
    "cannot close VPN lease temporary stream after prune failure",
    "cleanup_status = close(lease_fd);",
    "cannot close VPN lease source descriptor after prune failure",
    "cleanup_status = close(temp_fd);",
    "cannot close VPN lease temporary descriptor after prune failure",
    "config_file_unlink_staged(temp_path)",
    "cannot remove temporary VPN lease inventory",
    "rc_service_lifecycle_restore_errno(saved_errno);",
    "return -1;"
], "VPN lease prune must report each cleanup failure and restore its primary errno")
require("test_lease_prune_cleanup_preserves_primary_errno" in callback_test and
        "test_lease_prune_cleanup_preserves_primary_errno();" in callback_test,
        "VPN lease prune cleanup errno regression missing")


require(
    "test_open_retries_eintr_without_dropping_security_flags" in retry_policy_test,
    "VPN lease O_NOFOLLOW retry regression missing",
)
root_lease_clear=body(vpn,"static int\nclear_vpns_lease_file")
root_lease_clear_compact="".join(root_lease_clear.split())
require("rc_io_open_with_retry(VPN_SERVER_LEASE_FILE,O_RDONLY|O_NOFOLLOW|O_CLOEXEC,rc_io_system_open,NULL)" in root_lease_clear_compact,
        "VPN lease clear must retry EINTR without weakening O_NOFOLLOW/CLOEXEC")
require('#include "config_file_sync.h"' in vpn and
        "config_file_unlink_staged(VPN_SERVER_OPENVPN_PID_FILE)" in root_lease_clear_compact and
        "config_file_unlink_staged(VPN_SERVER_LEASE_FILE)" in root_lease_clear_compact and
        "unlink(" not in root_lease_clear,
        "VPN lease cleanup must use bounded EINTR-safe unlink for both identity markers")
require("CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES" in config_file_sync and
        "test_staged_unlink_retries_eintr_and_preserves_errors" in config_file_sync_test and
        "test_staged_unlinkat_retries_eintr_and_preserves_errors" in config_file_sync_test,
        "VPN marker removal must retain the shared bounded unlink retry regression")
lease_append_compact="".join(body(vpn,"append_vpns_lease_record(const char *record, size_t record_length)").split())
require("rc_io_open_with_mode_retry(VPN_SERVER_LEASE_FILE,O_RDWR|O_APPEND|O_CREAT|O_NOFOLLOW,S_IRUSR|S_IWUSR,rc_io_system_open_with_mode,NULL)" in lease_append_compact,
        "VPN lease append must retry EINTR while preserving O_CREAT mode")
for lock_open in ("O_WRONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC",
                  "O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC"):
    require("rc_io_open_with_mode_retry" in lease_lock and lock_open in lease_lock,
            "VPN lease lock open must use bounded mode-aware EINTR retry")

require('#define VPN_SERVER_OPENVPN_PID_FILE' in rc_header,
        "shared OpenVPN PID-file path is not declared in rc.h")
ordered(root_lease_clear, [
    "vpn_server_lease_lock_acquire(VPN_SERVER_LEASE_LOCK_FILE)",
    "rc_io_open_with_retry(VPN_SERVER_LEASE_FILE,",
    "fstat(lease_fd, &lease_stat)",
    "vpn_server_lease_read_records(input, records, MAX_CLIENTS_NUM,",
    "vpn_server_lease_cleanup_records(records, record_count,",
    "config_file_unlink_staged(VPN_SERVER_OPENVPN_PID_FILE)",
    "config_file_unlink_staged(VPN_SERVER_LEASE_FILE)",
    "vpn_server_lease_lock_release(lock_fd)",
], "root lease clear replays peer cleanup before removing markers")

require("int cleanup_status, cleanup_errno, lock_release_status;" in root_lease_clear,
        "VPN lease clear must track input close, descriptor close and lock release results")
ordered(root_lease_clear, [
    "cleanup_status = fclose(input);",
    "if (cleanup_status != 0) {",
    "cleanup_errno = errno > 0 ? errno : EIO;",
    "saved_errno = vpn_server_callback_first_errno(",
    "cannot close VPN lease inventory after cleanup",
    "cleanup_status = close(lease_fd);",
    "cannot close VPN lease inventory descriptor after cleanup",
    "lock_release_status = vpn_server_lease_lock_release(lock_fd);",
    "cannot release VPN lease lock after lease clear",
    "rc_service_lifecycle_restore_errno(saved_errno);",
    "return result;"
], "VPN lease clear must report every close/unlock failure and preserve the primary errno")
require("test_lease_clear_cleanup_failures_preserve_primary_errno" in callback_test and
        "test_lease_clear_cleanup_failures_preserve_primary_errno();" in callback_test,
        "VPN lease clear secondary-cleanup errno regression missing")

firewall_permission=body(vpn,"static int\nvpns_firewall_permission(char *ifname, int add, int *changed)")
ordered(firewall_permission, [
    'argv[1] = "-C";',
    "status = _eval(argv, NULL, 0, NULL);",
    "if ((add && status == 0) || (!add && status == 1))",
    "return 0;",
    "if ((add && status != 1) || (!add && status != 0))",
    'argv[1] = add ? "-A" : "-D";',
    "status = _eval(argv, NULL, 0, NULL);",
    "if (changed && add)",
    "*changed = 1;"
], "VPN firewall add/delete must be idempotent and report ownership")
lease_append=body(vpn,"append_vpns_lease_record(const char *record, size_t record_length)")
ordered(lease_append, [
    "vpn_server_lease_parse_record(record, record_length, &candidate)",
    "vpn_server_lease_read_line(",
    "vpn_server_lease_record_count_increment(&record_count,",
    "vpn_server_lease_record_match_status(&existing, &candidate)",
    "if (already_present)",
    "return 1;",
    "if (record_count >= MAX_CLIENTS_NUM)",
    "vpn_server_lease_append_record(fd, record, record_length)"
], "VPN up lease append recognizes exact callback replays and rejects conflicts")

lease_append_failure = lease_append[lease_append.rindex("\nfailed:"):]
ordered(lease_append_failure, [
    "saved_errno = errno > 0 ? errno : EIO;",
    "cleanup_status = fclose(reader);",
    "cannot close VPN lease reader after append failure",
    "cleanup_status = close(read_fd);",
    "cannot close duplicated VPN lease descriptor after append failure",
    "rollback_status = ftruncate(fd, original.st_size);",
    "vpn_server_lease_fsync_with_retry(fd)",
    "cannot roll back failed VPN lease append",
    "cleanup_status = close(fd);",
    "cannot close VPN lease descriptor after append failure",
    "errno = saved_errno;",
    "return -1;"
], "VPN lease append must report every failed cleanup while preserving its primary errno")
rollback_append = body(vpn, "rollback_vpns_lease_append(const struct stat *original, off_t expected_size)")
rollback_append_failure = rollback_append[rollback_append.rindex("\nfailed:"):]
ordered(rollback_append_failure, [
    "saved_errno = errno > 0 ? errno : EIO;",
    "close_status = close(fd);",
    "cannot close VPN lease rollback descriptor",
    "errno = saved_errno;",
    "return -1;"
], "VPN lease rollback must report descriptor-close failure without replacing its primary errno")
require("test_lease_append_cleanup_preserves_primary_errno" in callback_test and
        "test_lease_append_cleanup_preserves_primary_errno();" in callback_test,
        "VPN lease append/rollback cleanup errno regression missing")
require("vpn_server_lease_record_count_increment" in lease_policy and
        "test_lease_record_count_limit_is_fail_closed" in lease_policy_test,
        "VPN lease inventory row-count bound regression missing")
require("vpn_server_lease_record_count_increment(&record_count," in lease_append and
        "++record_count;" not in lease_append,
        "VPN lease append must count each validated row exactly once")
ordered(lease_prune, [
    "vpn_server_lease_read_line(",
    "vpn_server_lease_record_count_increment(&record_count,",
    "vpn_server_lease_parse_line(",
    "rename(temp_path, VPN_SERVER_LEASE_FILE)"
], "VPN lease pruning rejects inventories above the configured client limit")

require("vpn_server_lease_record_match_status" in lease_policy and
        "test_replayed_lease_record_is_idempotent_and_conflicts_fail_closed" in lease_policy_test,
        "VPN PPP up replay/conflict lease regression missing")

lease_cleanup=body(vpn,"static int\nvpn_server_cleanup_lease_record")
ordered(lease_cleanup, [
    "vpns_firewall_permission(ifname, 0, NULL)",
    "vpns_route_to_remote_lan(record->peer_name, ifname, NULL, 0)"
], "stop owner replays firewall and peer route cleanup")
require("vpn_server_lease_cleanup_records" in lease_policy and
        "test_vpn_server_stop_cleanup_retries_partial_lease_cleanup" in lease_policy_test and
        "test_pppd_child_wait_requires_stop_owner_replay" in lease_policy_test,
        "VPN skipped-callback replay regression missing")
pppd_childwait=body(pppd_main,"static void\nchildwait_end(arg)\n    void *arg;")
require("int\tchild_wait = 5;" in pppd_options and
        "VPN_SERVER_LIFECYCLE_LOCK_WAIT_SECONDS 10" in lock and
        "kill(chp->pid, SIGTERM);" in pppd_childwait and
        "ipcp_script_pid = run_program(script, argv, 0, ipcp_script_done," in pppd_ipcp,
        "PPPD may kill a down callback before the VPN lock wait expires")
stop_server=body(vpn,"stop_vpn_server_locked(void)")
ordered(stop_server, ["kill_services_with_pidfiles","clear_vpns_lease_file()"],
        "VPN stop owner replays cleanup after PPPD stop")
require("#if defined(APP_OPENVPN)" in lease_lock and
        "#else /* !APP_OPENVPN */" in lease_lock,
        "PPP-only builds must retain a root-private lease lock")
for t in ('lstat("/tmp", &tmp_stat)',
          "vpn_server_lease_lock_tmp_directory_is_trusted(&tmp_stat)",
          "S_ISVTX", "O_WRONLY", "O_NOFOLLOW", "O_CLOEXEC"):
    require(t in lease_lock,f"shared lease lock directory/open safety missing {t}")
ppp_only_lock=lease_lock.split("#else /* !APP_OPENVPN */",1)[1]
require('lstat("/tmp", &tmp_stat)' in ppp_only_lock and
        "vpn_server_lease_lock_tmp_directory_is_trusted(&tmp_stat)" in ppp_only_lock,
        "PPP-only lease lock must reject an untrusted /tmp parent")
require("test_tmp_directory_trust_policy" in lease_lock_ppp_test and
        "S_ISVTX" in lease_lock_ppp_test and
        "tmp_stat.st_uid = (uid_t)1" in lease_lock_ppp_test,
        "PPP-only trusted /tmp policy regression missing")
for t in ("getgrnam(SYS_GROUP_NOGROUP)", "fchown(fd, owner_uid, group_gid)",
          "VPN_SERVER_LEASE_LOCK_MODE", "O_NOFOLLOW", "O_CLOEXEC",
          "st.st_uid != owner_uid", "st.st_gid != group_gid", "F_SETLKW"):
    require(t in lease_lock,f"shared lease lock missing {t}")
require("fork()" in lease_lock_test and "select(" in lease_lock_test and
        "(st.st_mode & 07777) == 0620" in lease_lock_test and
        "setgid(vpn_group->gr_gid)" in lease_lock_test and
        "setuid(vpn_user->pw_uid)" in lease_lock_test and
        "#define APP_OPENVPN 1" in lease_lock_test and
        "mkfifo(path, 0600)" in lease_lock_test and
        "errno == ENXIO" in lease_lock_test,
        "shared lease lock ownership/contention regression incomplete")
lease_append=body(lease_policy,"vpn_server_lease_append_record(int fd")
ordered(lease_append,[
    "unsigned int interruptions = 0;",
    "write(fd, record + written, record_length - written)",
    "rc_io_retry_on_eintr(errno, &interruptions)",
    "if (result <= 0)",
    "rc_io_retry_progress(&interruptions)",
    "written += (size_t)result",
    "vpn_server_lease_fsync_with_retry(fd)"
],"VPN lease append must bound consecutive EINTR retries")
lease_fsync=body(lease_policy,"vpn_server_lease_fsync_with_retry(int fd)")
ordered(lease_fsync, [
    "if (fd < 0)",
    "fsync(fd)",
    "rc_io_retry_on_eintr(errno, &interruptions)"
], "VPN lease append and rollback fsync must retry bounded EINTR failures")

require("lease_test_write_eintr_remaining = 3" in lease_policy_test and
        "RC_IO_MAX_EINTR_RETRIES + 1U" in lease_policy_test and
        "lease_test_write_calls" in lease_policy_test and
        "lease_test_fsync_calls == 0" in lease_policy_test,
        "VPN lease append EINTR regression must cover progress and retry exhaustion")

require("attempt++ >= wait_seconds" in lock,"lock retry must be bounded")
lifecycle_lock_open=body(lock,"vpn_server_lifecycle_lock_acquire_path(")
ordered(lifecycle_lock_open, [
    "rc_io_open_with_mode_retry(path,",
    "VPN_SERVER_LIFECYCLE_LOCK_OPEN",
    "if (fd < 0)",
    "fstat(fd, &st)"
], "VPN lifecycle lock open retries interrupted O_CREAT safely")
require("test_lifecycle_open_eintr_remaining = 3" in lifecycle_lock_test and
        "RC_IO_MAX_EINTR_RETRIES + 1U" in lifecycle_lock_test and
        "VPN_SERVER_LIFECYCLE_LOCK_OPEN test_lifecycle_lock_open" in lifecycle_lock_test,
        "VPN lifecycle lock open EINTR regression missing")

lifecycle_lock_release=body(lock,"vpn_server_lifecycle_lock_release(int fd)")
ordered(lifecycle_lock_release,[
    "while (VPN_SERVER_LIFECYCLE_LOCK_FCNTL(fd, F_SETLK, &lock) != 0)",
    "rc_lifecycle_lock_retry_interrupted(&interruptions)",
    "VPN_SERVER_LIFECYCLE_LOCK_CLOSE(fd)",
    "if (saved_errno != 0)",
    "errno = saved_errno"
],"VPN lifecycle lock release retries bounded EINTR and preserves the first failure")
require("VPN_SERVER_LIFECYCLE_LOCK_FCNTL test_lifecycle_lock_fcntl" in lifecycle_lock_test and
        "VPN_SERVER_LIFECYCLE_LOCK_CLOSE test_lifecycle_lock_close" in lifecycle_lock_test and
        "test_lifecycle_lock_release_error_paths(path);" in lifecycle_lock_test and
        "RC_LIFECYCLE_LOCK_MAX_INTERRUPTS + 1U" in lifecycle_lock_test and
        "test_lifecycle_unlock_failure_errno = EIO;" in lifecycle_lock_test and
        "test_lifecycle_close_failure_errno = EBADF;" in lifecycle_lock_test and
        "test_lifecycle_close_failure_errno = EIO;" in lifecycle_lock_test,
        "VPN lifecycle lock release EINTR/close-error regressions missing")

s=body(vpn,"start_vpn_server(void)")
sp=body(vpn,"start_vpn_server_locked(void)")
t=body(vpn,"stop_vpn_server(void)")
start_gate=sp
enabled_reader=body(vpn,"vpn_server_read_enabled_status(int *enabled)")
type_reader=body(vpn,"vpn_server_read_type_status(int *type)")
ordered(start_gate,[
    "config_status = vpn_server_read_enabled_status(&enabled);",
    "if (config_status != 0)",
    "if (!enabled)",
    "config_status = get_ap_mode_status(&ap_mode);",
    "config_status = vpn_ap_mode_router_service_status(",
    "if (config_status != 0)",
    "if (!should_run_router_service)",
    "config_status = vpn_server_read_start_config_snapshot_status(",
    "if (config_status != 0)",
    "if (clear_vpns_lease_file() != 0)"
],"VPN server fail-closed startup configuration")
require('nvram_invmatch("vpns_enable", "1")' not in start_gate and
        'nvram_get_int("vpns_type")' not in start_gate,
        "VPN startup must not collapse missing/failed NVRAM reads into implicit defaults")

start_gate_compact = "".join(start_gate.split())
lease_clear_failure = (
    "if(clear_vpns_lease_file()!=0){"
    "saved_errno=errno>0?errno:EIO;"
    'logmessage(VPNS_LOG_NAME,"cannotclearVPNleaseinventorysafely(errno=%d)",saved_errno);'
    "errno=saved_errno;return-1;}"
)
require(start_gate_compact.count(lease_clear_failure) == 2,
        "VPN startup lease clear failures must preserve errno after diagnostics")
pptpd_start_wait = body(vpn, "vpn_server_pptpd_wait_for_start(void)")
ordered(pptpd_start_wait, [
    'logmessage(VPNS_LOG_NAME, "pptpd did not remain running after launch");',
    "errno = ETIMEDOUT;",
    "return -1;"
], "PPTP startup timeout must preserve ETIMEDOUT after diagnostics")
require('nvram_get_checked("vpns_enable", &value)' in enabled_reader and
        "vpn_server_config_enable_status" in enabled_reader,
        "VPN startup must use the checked enable-state reader")
require(start_gate.count("vpn_server_stop_after_policy_read_failure_locked(") == 3 and
        "after VPN server enable-state read failure" in start_gate and
        "after VPN server AP-mode read failure" in start_gate and
        "after VPN server configuration snapshot failure" in start_gate,
        "VPN startup must revoke listeners when checked policy reads fail")
policy_read_failure_cleanup = body(vpn, "vpn_server_stop_after_policy_read_failure_locked(const char *phase,")
ordered(policy_read_failure_cleanup, [
    "vpn_server_restart_read_failure_errno(read_status, errno)",
    "vpn_server_stop_with_shared_restore_locked(phase)",
    "if (stop_status != 0)",
    "errno = saved_errno;",
    "return -1;"
], "VPN policy read failure cleanup must restore while preserving its original errno")
server_options = body(vpn, "gen_vpns_pppd_options(int vpns_type)")
ordered(server_options, [
    "hostname = get_our_hostname();",
    "if (!hostname)",
    "vpn_server_config_hostname_status(hostname)",
    "if (hostname_status != 0)",
    "fp = ppp_options_file_open(vpns_opt);",
    'fprintf(fp, "name %s\\n", hostname);'
], "VPN server options must validate the fallback hostname before opening the live PPP file")

require('nvram_get_checked("vpns_type", &value)' in type_reader and
        "vpn_server_config_type_status" in type_reader and
        "vpn_server_config_type_supported" in type_reader and
        "#if defined(APP_OPENVPN)" in type_reader and
        "vpn_server_config_type_supported(*type, 1)" in type_reader and
        "#else" in type_reader and
        "vpn_server_config_type_supported(*type, 0)" in type_reader,
        "VPN startup must distinguish missing/default type, backend errors and unavailable OpenVPN builds")
reapply_gate=body(vpn,"reapply_vpn_server_locked(void)")
require("int ap_mode = 0, should_run_router_service = 0;" in reapply_gate,
        "VPN server reapply must declare and initialize checked router/AP outputs")
ordered(reapply_gate,[
    "config_status = vpn_server_read_enabled_status(&enabled);",
    "if (config_status != 0)",
    "if (!enabled)",
    "config_status = get_ap_mode_status(&ap_mode);",
    "config_status = vpn_ap_mode_router_service_status(",
    "if (config_status != 0)",
    "if (!should_run_router_service)",
    "config_status = vpn_server_read_start_config_snapshot_status(",
    "if (config_status != 0)"
],"VPN server fail-closed reapply configuration")
require('nvram_invmatch("vpns_enable", "1")' not in reapply_gate and
        'nvram_get_int("vpns_type")' not in reapply_gate,
        "VPN reapply must not collapse missing/failed NVRAM reads into implicit defaults")
require(reapply_gate.count("vpn_server_stop_after_policy_read_failure_locked(") == 3 and
        "after VPN server reapply enable-state read failure" in reapply_gate and
        "after VPN server reapply AP-mode read failure" in reapply_gate and
        "after VPN server reapply configuration snapshot failure" in reapply_gate,
        "VPN reapply must revoke listeners when checked policy reads fail")

acl_reader=body(vpn,"vpn_server_read_acl_snapshot(struct vpn_server_acl_entry *entries,")
acl_copy=body(vpn,"vpn_server_transaction_copy_text(struct nvram_transaction *transaction,")
ordered(acl_reader,[
    "nvram_transaction_begin(&transaction)",
    'nvram_transaction_get(&transaction, "vpns_num_x", &value)',
    "vpn_server_config_int_status(read_status, read_errno",
    "vpn_server_transaction_copy_text(&transaction, key",
    'nvram_transaction_get(&transaction, key, &value)',
    "nvram_transaction_end(&transaction)"
],"VPN CHAP credential transactional snapshot")
ordered(acl_reader,[
    "if (!entries[i].username[0] || !entries[i].password[0])",
    "active_usernames[active_username_count++] = entries[i].username;",
    "vpn_server_acl_usernames_unique(",
    'snprintf(key, sizeof(key), "vpns_addr_x%d", i)'
],"PPTP CHAP snapshot must reject duplicate active identities before address publication")
openvpn_acl_reader=body(vpn_openvpn,"openvpn_server_acl_read_snapshot(struct openvpn_server_acl_entry *entries,")
ordered(openvpn_acl_reader,[
    "if (!pending[i].username[0])",
    "if (!pending[i].remote_network[0] && !pending[i].remote_netmask[0])",
    "pending[i].present = 1;",
    "active_usernames[active_username_count++] = pending[i].username;",
    "vpn_server_acl_usernames_unique("
],"OpenVPN CCD snapshot must reject duplicate usernames before publishing route files")
require('#include "openvpn_ccd_name_policy.h"' in vpn_openvpn and
        "openvpn_ccd_name_valid(pending[i].username)" in openvpn_acl_reader,
        "OpenVPN CCD ACL names must pass the reserved-name/path-component validator")
require('strcmp(name, "DEFAULT") == 0' in openvpn_ccd_name_policy and
        "test_openvpn_ccd_name_rejects_reserved_default_fallback" in openvpn_server_lease_test,
        "OpenVPN DEFAULT CCD fallback filename must be rejected and regression-tested")
require("length >= buffer_size" in acl_copy and
        "*cursor < 0x20" in acl_copy and "*cursor == 0x7f" in acl_copy and
        "memcpy(buffer, value, length + 1)" in acl_copy,
        "VPN CHAP credentials must be bounded, copied and free of control characters")
ordered(sp,[
    "vpn_server_read_enabled_status(&enabled)",
    "vpn_server_read_start_config_snapshot_status(",
    "vpn_server_read_acl_snapshot(acl_entries, &acl_count)",
    "clear_vpns_lease_file()",
    "ppp_options_file_open(vpns_sec)"
],"VPN credentials must be snapshotted before destructive publication")
require('nvram_get_int("vpns_num_x")' not in sp and
        'nvram_get_int(acl_addr_var)' not in sp and
        'nvram_safe_get(acl_user_var)' not in sp and
        'nvram_safe_get(acl_pass_var)' not in sp,
        "VPN CHAP publication must not use unchecked per-row NVRAM getters")

pool_reader=body(vpn,"int\nget_vpns_pool(unsigned int *ip_v,")
ordered(pool_reader,[
    "nvram_transaction_begin(&transaction)",
    '"vpns_vuse"',
    '"lan_ipaddr"',
    '"lan_netmask"',
    "vpn_server_pool_parse_ipv4(lan_ip_text",
    "nvram_transaction_end(&transaction)"
],"VPN address-pool transactional snapshot")
require("vpn_server_pool_resolve_lan" in pool_reader and
        "vpn_server_pool_resolve_virtual" in pool_reader and
        "vpn_server_transaction_get_int" in pool_reader,
        "VPN client pool must use checked numeric reads and validated pool policies")
require("nvram_safe_get" not in pool_reader and "nvram_get_int" not in pool_reader,
        "VPN client pool must not use compatibility NVRAM getters")
ordered(sp,[
    "if (get_vpns_pool(&vaddr, &vmask, &vp_b, &vp_e) != 0)",
    "if (i_type != 1)"
],"VPN startup must validate the client pool before publishing PPTP configuration")
require("int get_vpns_pool(unsigned int *ip_v" in rc_header,
        "VPN pool API must propagate validation/read failures")

ppp_options=body(vpn,"gen_vpns_pppd_options(int vpns_type)")
ppp_snapshot_start=vpn.rfind("static int\nvpn_server_read_ppp_options_snapshot(struct vpn_server_ppp_options *options)")
require(ppp_snapshot_start>=0,"missing PPP options snapshot definition")
ppp_snapshot=body(vpn[ppp_snapshot_start:],"vpn_server_read_ppp_options_snapshot(struct vpn_server_ppp_options *options)")
ordered(ppp_snapshot,[
    "is_dhcpd_enabled_status(0, &options->dhcp_enabled)",
    "nvram_transaction_begin(&transaction)",
    '"vpns_auth"',
    '"vpns_mppe"',
    '"vpns_vuse"',
    '"vpns_mtu"',
    '"vpns_mru"',
    '"lan_ipaddr"',
    "vpn_server_pool_parse_ipv4(options->lan_ip",
    "nvram_transaction_end(&transaction)"
],"VPN PPP options checked NVRAM snapshot")
ordered(ppp_options,[
    "vpn_server_read_ppp_options_snapshot(&options)",
    "ppp_options_file_open(vpns_opt)"
],"VPN PPP options must be snapshotted before opening the options file")
require('nvram_get_int("vpns_auth")' not in ppp_options and
        'nvram_get_int("vpns_mppe")' not in ppp_options and
        'nvram_get_int("vpns_vuse")' not in ppp_options and
        'is_dhcpd_enabled(0)' not in ppp_options and
        'nvram_safe_get("lan_ipaddr")' not in ppp_options and
        'nvram_safe_get("dhcp_dns1_x")' not in ppp_options and
        'nvram_safe_get("dhcp_dns2_x")' not in ppp_options and
        'nvram_safe_get("dhcp_wins_x")' not in ppp_options and
        'nvram_safe_get_int("vpns_mtu"' not in ppp_options and
        'nvram_safe_get_int("vpns_mru"' not in ppp_options and
        'nvram_get_int("wins_enable")' not in ppp_options,
        "VPN PPP options must not use unchecked compatibility NVRAM getters")
require('is_dhcpd_enabled_status(0, &options->dhcp_enabled)' in ppp_snapshot and
        "vpn_server_transaction_get_int" in ppp_snapshot and
        "vpn_server_transaction_copy_text" in ppp_snapshot,
        "VPN PPP options snapshot must fail on checked DHCP/NVRAM read errors")
require("acl_entries[i].username" in sp and "acl_entries[i].password" in sp and
        "acl_entries[i].address" in sp,
        "VPN CHAP secrets must be emitted from the validated credential snapshot")
for marker in (
    "test_enable_missing_key_is_disabled",
    "test_enable_requires_exact_one",
    "test_enable_backend_error_fails_closed",
    "test_type_missing_key_preserves_pptp_default",
    "test_type_accepts_only_supported_modes",
    "test_type_rejects_malformed_and_unknown_values",
    "test_type_backend_error_fails_closed",
    "test_int_missing_and_empty_values_use_default",
    "test_int_accepts_only_complete_bounded_decimal",
    "test_int_rejects_malformed_and_out_of_range_values",
    "test_int_backend_error_fails_closed",
    "test_pool_ipv4_parser_is_strict",
    "test_pool_lan_defaults_and_client_range",
    "test_pool_lan_small_subnet_is_clamped_safely",
    "test_pool_lan_rejects_invalid_masks_hosts_and_gateway_overlap",
    "test_pool_virtual_private_network_and_lan_separation",
):
    require(marker in config_policy_test,f"VPN config-read regression missing {marker}")
require("read_status < 0" in config_policy and "read_status == 0" in config_policy and
        'strcmp(value, "1") == 0' in config_policy and
        "strtol(value, &end, 10)" in config_policy and
        "parsed > 2" in config_policy,
        "VPN config policy must distinguish absent/error and validate type bounds")
require("vpn_ap_mode_router_service_status" in ap_mode_policy and
        "read_status != 0" in ap_mode_policy and
        "test_router_service_requires_checked_ap_mode" in config_policy_test,
        "VPN client/server AP-mode backend errors must be unit tested and propagated")
require("vpn_server_config_int_status" in config_policy and
        "parsed < minimum || parsed > maximum" in config_policy,
        "VPN ACL integer policy must distinguish absent/error and enforce bounds")
require("vpn_server_acl_usernames_unique" in config_policy and
        "return EEXIST;" in config_policy and
        "test_vpn_acl_usernames_are_unique" in config_policy_test,
        "VPN ACL duplicate-username policy and unit regression missing")
require("vpn_server_pool_parse_ipv4" in config_policy and
        "vpn_server_pool_resolve_lan" in config_policy and
        "vpn_server_pool_resolve_virtual" in config_policy and
        "EADDRINUSE" in config_policy,
        "VPN client pool policy must validate subnets, ranges and overlap")
for path in (
    "trunk/user/rc/src/vpn_server_config_policy.h",
    "trunk/user/rc/src/tests/vpn_server_config_policy.c",
):
    push, pull_section = workflow.split("  pull_request:",1)
    pull = pull_section.split("  workflow_dispatch:",1)[0]
    require(push.count("      - '"+path+"'") == 1 and
            pull.count("      - '"+path+"'") == 1,
            f"VPN config policy workflow path missing or duplicated: {path}")
require("vpn-server-config-policy" in workflow and
        "tests/vpn_server_config_policy.c" in workflow,
        "VPN configuration gate unit test is not compiled by the VPN workflow")

tp=body(vpn,"stop_vpn_server_locked(void)")
firewall_restart=body(services_ex,"restart_firewall_with_upnp_lifecycle_lock_status(int *firewall_rules_status_out)")
r=body(vpn,"restart_vpn_server(void)")
a=body(vpn,"reapply_vpn_server(void)")
ap=body(vpn,"reapply_vpn_server_locked(void)")
ordered(s,["vpn_server_lifecycle_lock_acquire()","if (lock_fd < 0)","start_vpn_server_locked()","vpn_server_lifecycle_lock_release(lock_fd)"],"start")
require("return -1;" in s and "gen_vpns_pppd_options(i_type)" in sp,"start wrapper/private helper incomplete")
options_writer=body(vpn,"gen_vpns_pppd_options(int vpns_type)")
require('#include "ppp_options_file.h"' in vpn and
        "ppp_options_file_open(vpns_opt)" in options_writer and
        "ppp_options_file_finish(fp, vpns_opt)" in options_writer and
        "chmod(vpns_opt, 0644)" in options_writer and
        "return 0;" in options_writer,
        "PPP VPN options generation must use the private no-follow writer and report flush/close/permission failures")
require("if (gen_vpns_pppd_options(i_type) != 0)" in sp and
        "ppp_options_file_open(vpns_sec)" in sp and
        "ppp_options_file_finish(fp, vpns_sec)" in sp and
        "ppp_options_file_open(vpns_cfg)" in sp and
        "ppp_options_file_finish(fp, vpns_cfg)" in sp,
        "VPN server must refuse launch after any required PPP configuration publication failure")
require("test_stream_flush_reports_dev_full_failure" in
        read("trunk/user/rc/src/tests/file_write_status.c"),
        "PPP options stream close/write failure regression is missing")
ordered(t,["vpn_server_lifecycle_lock_acquire()","if (lock_fd < 0)",
            "vpn_server_stop_with_shared_restore_locked(",
            '"after public VPN teardown"',
            "vpn_server_lifecycle_lock_release(lock_fd)"],"stop")
require("stop_vpn_server_locked()" not in t,
        "public stop must use the shared xl2tpd restoration barrier")
ordered(t, [
    "if (lock_fd < 0) {",
    "saved_errno = errno > 0 ? errno : EIO;",
    'logmessage(VPNS_LOG_NAME, "cannot lock VPN server lifecycle for stop (errno=%d)", saved_errno);',
    "errno = saved_errno;",
    "return -1;"
], "VPN public stop must restore lock-acquisition errno after diagnostics")
require("kill_services_with_pidfiles(svcs, pidfile_paths, \"pppd\", 1, 5, 1)" in tp and "kill_pidfile_s" not in tp,"private stop helper must preflight all PPP clients before signaling")
restore_helper=body_definition(vpn,"restore_shared_xl2tpd_locked(const char *phase, int allow_server_listener)")
ordered(restore_helper,[
    "if (!xl2tpd_stop_attempted_vpns)",
    "vpn_server_read_shared_xl2tpd_dependencies(",
    "vpn_server_restart_should_attempt_restore_shared_xl2tpd(",
    "restore_status = allow_server_listener ? safe_start_xl2tpd_locked() :",
    "safe_start_xl2tpd_clients_locked();",
    "if (dependency_status != 0)",
    "return -1;",
    "return restore_status < 0 ? restore_status : 0;"
],"shared xl2tpd restore helper")
require("xl2tpd_stop_attempted_vpns = xl2tpd_active;" in tp and
        tp.index("xl2tpd_stop_attempted_vpns = xl2tpd_active;") < tp.index("kill_services_with_pidfiles("),
        "stop attempt must be recorded before a partial multi-target stop can fail")
ordered(r,[
    "vpn_server_lifecycle_lock_acquire()",
    "if (lock_fd < 0)",
    "stop_vpn_server_locked()",
    "if (stop_status != 0)",
    'restore_shared_xl2tpd_locked("after incomplete VPN teardown", 1)',
    "vpn_server_lifecycle_lock_release(lock_fd)",
    "restart_firewall_with_upnp_lifecycle_lock_status(\n\t\t&firewall_rules_status)",
    "vpn_server_restart_firewall_allows_start(firewall_rules_status)",
    "start_vpn_server_locked()",
    "restore_server_listener =",
    "vpn_server_restart_restore_allows_server_listener(",
    "nfs_reload_status = reload_nfsd();",
    "if (nfs_reload_status != 0)",
    "vpn_server_restart_first_error(restart_status,",
    "nfs_reload_status)",
    'restore_shared_xl2tpd_locked(\n\t\t"after VPN server restart", restore_server_listener)',
    "vpn_server_lifecycle_lock_release(lock_fd)",
    "return restart_status;"
],"restart")
require("return;" not in r and "return restart_status;" in r,
        "restart must return the accumulated stop/start/restore/unlock status")
marker_writer = body(vpn, "vpn_server_set_l2tp_server_marker(int enabled)")
require('nvram_set_int_temp("l2tp_srv_t", enabled)' in marker_writer and
        "vpn_server_config_write_status(api_result, saved_errno)" in marker_writer,
        "L2TP server ownership marker must normalize NVRAM write/close failures")
require(vpn.count('nvram_set_int_temp("l2tp_srv_t"') == 1,
        "L2TP marker writes must all pass through the checked setter")
require("test_runtime_marker_write_status_requires_success" in config_policy_test and
        "vpn_server_config_write_status(-1, EACCES) == EACCES" in config_policy_test and
        "vpn_server_config_write_status(-1, 0) == EIO" in config_policy_test,
        "L2TP runtime marker write failure regression is missing")

l2tp_start_marker = sp.split("if (i_type == 1) {", 1)[1]
ordered(l2tp_start_marker, [
    "marker_status = vpn_server_set_l2tp_server_marker(1);",
    "if (marker_status != 0)",
    "rollback_status = vpn_server_set_l2tp_server_marker(0);",
    "xl2tpd_status = safe_start_xl2tpd_locked();",
    "if (xl2tpd_status < 0)",
    "rollback_status = vpn_server_set_l2tp_server_marker(0);",
    "marker_status = vpn_server_set_l2tp_server_marker(0);",
    'pptpd_status = eval("/usr/sbin/pptpd", "-c", vpns_cfg)',
    "vpn_server_pptpd_wait_for_start()"
], "L2TP/PPTP server ownership marker publication and rollback")
require("refusing L2TP server startup: cannot publish ownership marker" in l2tp_start_marker and
        "refusing PPTP server startup: cannot clear L2TP server ownership marker" in l2tp_start_marker and
        "xl2tpd_status != XL2TPD_START_STATUS_UNKNOWN" in l2tp_start_marker and
        "retaining L2TP server ownership marker because xl2tpd presence is unknown" in l2tp_start_marker,
        "VPN server must retain its ownership marker while xl2tpd presence is unknown")
require('#include "xl2tpd_start_policy.h"' in vpn,
        "VPN server must include the shared xl2tpd start-result contract")
require("xl2tpd_status != XL2TPD_START_STATUS_UNKNOWN" in vpn_client and
        "retaining L2TP client ownership marker because xl2tpd presence is unknown" in vpn_client,
        "VPN client must retain its ownership marker while xl2tpd presence is unknown")

ordered(tp, [
    "marker_status = vpn_server_set_l2tp_server_marker(0);",
    "if (marker_status != 0)",
    'ppp_callback_link_remove_from_directory(\n\t\t    "/tmp/ppp", "/sbin/rc", VPNS_PPP_UP_SCRIPT)',
    'ppp_callback_link_remove_from_directory(\n\t\t    "/tmp/ppp", "/sbin/rc", VPNS_PPP_DW_SCRIPT)',
    "clear_vpns_lease_file()",
    "if (saved_errno != 0)",
    "return -1;"
], "VPN stop must report marker failure after attempting independent cleanup")

require("int restart_vpn_server(void);" in rc_header,
        "restart status must be part of the public RC declaration")
require('#include "vpn_server_restart_policy.h"' in vpn,
        "restart error policy helper is not integrated")
require("vpn_server_restart_firewall_allows_start" in restart_policy and
        "test_firewall_failure_blocks_vpn_server_restart" in restart_policy_test and
        "vpn_server_restart_restore_allows_server_listener" in restart_policy and
        "test_shared_daemon_restore_does_not_bypass_server_start_gate" in restart_policy_test,
        "VPN server must refuse restart after an unverified core firewall apply")
require("if (firewall_rules_status_out)" in firewall_restart and
        "*firewall_rules_status_out = preflight_status;" in firewall_restart and
        "*firewall_rules_status_out = firewall_status;" in firewall_restart and
        "restart_firewall_rules(&router_mode)" in firewall_restart,
        "firewall+UPnP restart must report the core firewall result separately")
require("restart_firewall_with_upnp_lifecycle_lock_status(" in r and
        "&firewall_rules_status" in r and
        "vpn_server_restart_firewall_allows_start(firewall_rules_status)" in r,
        "VPN server restart must gate listener startup on verified core firewall rules")

firewall_error_capture = r.index("saved_errno = vpn_server_restart_first_errno(")
start_call = r.index("start_status = start_vpn_server_locked();")
start_error_branch = r.index("if (start_status != 0)", start_call)
start_errno_capture = r.index("saved_errno = vpn_server_restart_first_errno(", start_error_branch)
start_status_merge = r.index(
    "restart_status = vpn_server_restart_first_error(restart_status, start_status);",
    start_error_branch,
)
require(firewall_error_capture < start_call < start_error_branch <
        start_errno_capture < start_status_merge,
        "VPN restart must preserve the earlier firewall/UPnP errno when VPN startup later fails")
require("vpn_server_restart_first_error" in restart_policy and
        "vpn_server_restart_first_errno" in restart_policy and
        "vpn_server_restart_read_failure_errno" in restart_policy and
        "test_first_errno_preserves_chronological_failure" in restart_policy_test and
        "test_restart_policy_read_failure_errno_is_preserved" in restart_policy_test and
        "vpn_server_restart_first_errno" in restart_policy_test and
        "vpn_server_restart_restore_failure_errno" in restart_policy and
        "test_shared_restore_failure_errno_is_preserved_after_diagnostic" in restart_policy_test and
        "vpn_server_stop_restore_run" in restart_policy and
        "test_vpn_server_stop_always_attempts_shared_restore" in restart_policy_test and
        "vpn_server_restart_should_restore_shared_xl2tpd" in restart_policy and
        "test_shared_xl2tpd_restoration_decision" in restart_policy_test and
        "vpn_server_restart_should_attempt_restore_shared_xl2tpd" in restart_policy and
        "test_shared_xl2tpd_restore_is_attempted_when_dependency_read_fails" in restart_policy_test,
        "restart first-error/shared-xl2tpd read-error restore policy or regression is missing")
notifications=body(rc,"handle_notifications(void)")
require("strcmp(entry->d_name, RCN_RESTART_VPNSVR)" in notifications and
        "action_result = rc_notify_merge_action_result(action_result, restart_vpn_server());" in notifications,
        "PID1 restart entry must retain failed VPN restart notifications")
require("stop_vpn_server();" not in r and "start_vpn_server();" not in r,"restart must use private non-recursive helpers")
require("reload_nfsd();" in r,"restart lost conditional NFS reload")
ordered(a,["vpn_server_lifecycle_lock_acquire()","if (lock_fd < 0)","return -1;","result = reapply_vpn_server_locked()","vpn_server_lifecycle_lock_release(lock_fd)","return result;"],"reapply")
require("gen_vpns_pppd_options(i_type)" in ap or "restart_openvpn_server()" in ap,"reapply lost update behavior")
require("reapply_vpn_server();" not in ap,"private reapply must not recurse")

require(re.search(r'RCN_RESTART_VPNSVR[\s\S]{0,220}restart_vpn_server\s*\(\)',rc),"PID1 restart entry missing")
require(re.search(r'RCN_REAPPLY_VPNSVR[\s\S]{0,220}reapply_vpn_server\s*\(\)',rc),"PID1 reapply entry missing")
require(re.search(r'RCN_RESTART_WINS[\s\S]{0,260}reapply_vpn_server\s*\(\)',rc),"WINS reapply entry missing")
require(re.search(r'!strcmp\(base,\s*"restart_vpn_server"\)[\s\S]{0,220}notify_rc_status\(RCN_RESTART_VPNSVR\)',rc),"direct RC applet must queue the PID1 restart entry")
require("start_vpn_server();" in body(services,"start_services_once(int is_ap_mode, int *fatal_rollback_status,"),"service start entry missing")
require('RECORD_SERVICE_STOP(&stop_status, &stop_errno, "VPN server", stop_vpn_server());' in body(services,"stop_services_internal(int stopall, int stop_usb_printer)"),"service stop result must be aggregated")
require("errno = stop_errno;" in body(services,"stop_services_internal(int stopall, int stop_usb_printer)"),"service stop must restore the first errno")
require("return stop_status;" in body(services,"stop_services_internal(int stopall, int stop_usb_printer)"),"service stop failure must reach caller")
for p in ("trunk/user/rc/src/vpn_server.c","trunk/user/rc/src/vpn_openvpn.c",
           "trunk/user/rc/src/vpn_server_route_acl_policy.h",
           "trunk/user/rc/src/tests/vpn_server_route_acl_policy.c",
          "trunk/user/openvpn/openvpn-cert.sh",
          "trunk/user/rc/src/vpn_server_lifecycle_lock.h",
          "trunk/user/rc/src/vpn_server_lease_lock.h",
          "trunk/user/rc/src/tests/vpn_server_lease_lock.c",
          "trunk/user/rc/src/tests/vpn_server_lifecycle_lock.c",
          "trunk/user/rc/src/vpn_server_restart_policy.h",
          "trunk/user/rc/src/tests/vpn_server_restart_policy.c","trunk/user/rc/src/rc.c",
          "trunk/user/rc/src/services.c","trunk/user/rc/src/services_ex.c","trunk/user/rc/src/rc.h",
          "trunk/user/pppoe/mwan.sh",
          "trunk/user/rc/src/net_ppp.c",
          "trunk/user/rc/src/vpn_client.c",
          "trunk/user/rc/src/xl2tpd_start_policy.h",
          "trunk/user/rc/src/tests/xl2tpd_start_policy.c",
          "scripts/check_vpn_server_lifecycle.py",".github/workflows/vpn-server-stability.yml"):
    require(p in workflow,f"workflow path filter missing {p}")
push_paths=workflow.split("  push:",1)[1].split("  pull_request:",1)[0]
pull_paths=workflow.split("  pull_request:",1)[1].split("  workflow_dispatch:",1)[0]
for path in ("trunk/user/rc/src/openvpn_interface_presence_policy.h",
             "trunk/user/rc/src/tests/openvpn_interface_presence_policy.c"):
    require(push_paths.count("      - '" + path + "'") == 1 and
            pull_paths.count("      - '" + path + "'") == 1,
            "VPN workflow must track OpenVPN TUN/TAP policy dependency: " + path)
require("Compile and run OpenVPN TUN/TAP interface presence policy regression" in workflow,
        "VPN workflow must execute TUN/TAP presence regression")
firewall_consumer_filter="      - 'trunk/user/rc/src/firewall_ex.c'"
require(push_paths.count(firewall_consumer_filter) == 1 and
        pull_paths.count(firewall_consumer_filter) == 1,
        "VPN workflow must rerun when its firewall VPN-lease consumer changes")
openvpn_filter="      - 'trunk/user/rc/src/vpn_openvpn.c'"
require(push_paths.count(openvpn_filter) == 1 and pull_paths.count(openvpn_filter) == 1,
        "OpenVPN production source path must appear exactly once in push and pull_request filters")
cert_filter="      - 'trunk/user/openvpn/openvpn-cert.sh'"
require(push_paths.count(cert_filter) == 1 and pull_paths.count(cert_filter) == 1,
        "OpenVPN certificate generator path must appear exactly once in push and pull_request filters")
require("fork()" in test and "errno==EBUSY" in test.replace(" ",""),"cross-process contention regression missing")
require("test_first_failure_survives_later_restore_and_unlock_errors" in restart_policy_test and
        "rc_notify_merge_action_result(0, status) == -1" in restart_policy_test,
        "VPN restart policy regression must preserve first error through notification aggregation")

# Every RC path that starts/stops the shared PPP/L2TP transport must
# participate in the same lifecycle barrier as server callbacks.
safe_start=body(net_ppp,"safe_start_xl2tpd(void)")
safe_start_locked = body(net_ppp, "safe_start_xl2tpd_locked_with_policy(int allow_vpn_server)")
public_shared_start = body(net_ppp, "int\nsafe_start_xl2tpd_locked(void)")
clients_only_start = body(net_ppp, "int\nsafe_start_xl2tpd_clients_locked(void)")
require("safe_start_xl2tpd_locked_with_policy(1)" in public_shared_start and
        "safe_start_xl2tpd_locked_with_policy(0)" in clients_only_start and
        "use_vpn_server = config_flags.use_vpn_server && allow_vpn_server;" in safe_start_locked and
        "allow_vpn_server != 0 && allow_vpn_server != 1" in safe_start_locked and
        "safe_start_xl2tpd_clients_locked" in read("trunk/user/rc/src/rc.h"),
        "shared xl2tpd restore must expose a validated clients-only start path")
runtime_marker_writer = body(
    net_ppp, "ppp_l2tp_runtime_marker_set_status(const char *name, int enabled)"
)
require('nvram_set_int_temp(name, enabled)' in runtime_marker_writer and
        "xl2tpd_start_policy_write_status(api_result, saved_errno)" in runtime_marker_writer and
        '"l2tp_cli_t"' in runtime_marker_writer and
        '"l2tp_wan_t"' in runtime_marker_writer,
        "shared xl2tpd runtime marker writes must use the checked allow-listed setter")
require('nvram_set_int_temp("l2tp_cli_t"' not in net_ppp and
        'nvram_set_int_temp("l2tp_wan_t"' not in net_ppp,
        "shared xl2tpd markers must not bypass checked writes")
require("test_runtime_marker_write_status" in xl2tpd_test and
        "xl2tpd_start_policy_write_status(-1, EACCES) == EACCES" in xl2tpd_test and
        "xl2tpd_start_policy_write_status(-1, 0) == EIO" in xl2tpd_test,
        "shared xl2tpd NVRAM marker status regression is missing")
vpnc_marker = safe_start_locked.index(
    'ppp_l2tp_runtime_marker_set_status("l2tp_cli_t", 1)'
)
vpnc_launch = safe_start_locked.index('eval("/usr/sbin/xl2tpd"')
require(vpnc_marker < vpnc_launch and
        "refusing xl2tpd launch: cannot publish VPN-client ownership marker" in safe_start_locked,
        "xl2tpd must not launch without publishing VPN-client ownership")

# If the common daemon start fails, roll back a client marker published by
# this invocation even when a WAN/server caller owns the outer start request.
vpnc_start_compact = "".join(safe_start_locked.split())
vpnc_published = vpnc_start_compact.index("vpnc_marker_published=1;")
vpnc_completion = vpnc_start_compact.index(
    "presence_status=xl2tpd_start_policy_completion_result("
)
vpnc_start_failure = vpnc_start_compact.index(
    "if(presence_status<0)", vpnc_completion
)
vpnc_rollback_gate = vpnc_start_compact.index(
    "xl2tpd_start_policy_vpnc_marker_rollback_required(", vpnc_start_failure
)
vpnc_rollback_call = vpnc_start_compact.index(
    'ppp_l2tp_runtime_marker_set_status("l2tp_cli_t",0)',
    vpnc_rollback_gate
)
vpnc_failure_return = vpnc_start_compact.index(
    "returnpresence_status;", vpnc_rollback_call
)
require(vpnc_marker < vpnc_launch and
        vpnc_published < vpnc_completion < vpnc_start_failure <
        vpnc_rollback_gate < vpnc_rollback_call < vpnc_failure_return and
        "errno=saved_errno;" in
        vpnc_start_compact[vpnc_rollback_gate:vpnc_failure_return] and
        "xl2tpd_start_policy_vpnc_marker_rollback_required(1,XL2TPD_START_STATUS_UNKNOWN)" in
        "".join(xl2tpd_test.split()),
        "shared-daemon failure must roll back only on confirmed absence and preserve UNKNOWN");
require("test_vpnc_marker_rolls_back_only_after_failed_start" in xl2tpd_test and
        "xl2tpd_start_policy_vpnc_marker_rollback_required(1, -1)" in xl2tpd_test,
        "VPN-client marker rollback policy regressions missing")

wan_start = body(net_ppp, "launch_wan_pppd_locked(int unit, int wan_proto,")
# Compare every source-order offset in the same whitespace-normalized view.
# Mixing raw and compact offsets can invert a correct source order when tabs,
# indentation and line breaks are removed from only part of the expression.
wan_start_compact = "".join(wan_start.split())
wan_marker = wan_start_compact.index(
    'ppp_l2tp_runtime_marker_set_status("l2tp_wan_t",1)'
)
wan_published = wan_start_compact.index("wan_marker_published=1;")
wan_launch = wan_start_compact.index("safe_start_xl2tpd_locked()")
wan_launch_failure = wan_start_compact.index("if(launch_status!=0)", wan_launch)
wan_rollback_gate = wan_start_compact.index(
    "xl2tpd_start_policy_wan_marker_rollback_required("
)
wan_rollback_call = wan_start_compact.index(
    'ppp_l2tp_runtime_marker_set_status("l2tp_wan_t",0)', wan_rollback_gate
)
wan_failure_return = wan_start_compact.index("return-1;", wan_launch_failure)
require(wan_marker < wan_published < wan_launch < wan_launch_failure <
        wan_rollback_gate < wan_rollback_call < wan_failure_return,
        "published WAN xl2tpd dependency must be rolled back only after a failed launch")
require("refusingxl2tpdWANlaunch:cannotpublishWANownershipmarker" in
        wan_start_compact and
        "marker_rollback_status=ppp_l2tp_runtime_marker_set_status(" in
        wan_start_compact[wan_rollback_gate:wan_failure_return] and
        "errno=saved_errno;" in
        wan_start_compact[wan_rollback_gate:wan_failure_return],
        "WAN marker cleanup must preserve the original launch errno")
xl2tpd_test_compact = "".join(xl2tpd_test.split())
for marker in ("xl2tpd_start_policy_wan_marker_rollback_required(0,-1)",
               "xl2tpd_start_policy_wan_marker_rollback_required(1,0)",
               "xl2tpd_start_policy_wan_marker_rollback_required(1,-1)",
               "xl2tpd_start_policy_wan_marker_rollback_required(1,XL2TPD_START_STATUS_UNKNOWN)"):
    require(marker in xl2tpd_test_compact,
            "WAN marker rollback policy regression missing: " + marker)

ordered(safe_start,["vpn_server_lifecycle_lock_acquire()",
                    "safe_start_xl2tpd_locked()",
                    "vpn_server_lifecycle_lock_release(lock_fd)"],"public xl2tpd start")
require('eval("/usr/sbin/xl2tpd"' in safe_start_locked,
        "locked xl2tpd starter lost daemon launch")
require('#include <process_inventory.h>' in net_ppp and
        '#include "xl2tpd_start_policy.h"' in net_ppp,
        "xl2tpd start must use tri-state process inventory policy")

# Every NVRAM selector and optional VPN-client credential consumed by
# xl2tpd must come from one checked snapshot before process scan/config I/O.
xl2tpd_snapshot = body(
    net_ppp, "xl2tpd_read_config_snapshot(struct xl2tpd_config_snapshot *snapshot)"
)
for key in ('"vpns_enable"', '"vpns_type"', '"vpnc_enable"', '"vpnc_type"',
            '"vpnc_dgw"', '"wan_l2tpd"', '"vpnc_peer"', '"vpnc_user"', '"l2tp_cli_t'):
    require(key in xl2tpd_snapshot,
            "xl2tpd selector/credential snapshot is missing " + key)
for token in ("rc_wan_nvram_copy_snapshot(",):
    require(token in xl2tpd_snapshot,
            "xl2tpd configuration must use checked NVRAM transaction: " + token)
for adapter, token in (
    ("xl2tpd_snapshot_transaction_begin(void *context)", "nvram_transaction_begin("),
    ("xl2tpd_snapshot_transaction_get(void *context,", "nvram_transaction_get("),
    ("xl2tpd_snapshot_transaction_end(void *context)", "nvram_transaction_end("),
):
    require(token in body(net_ppp, adapter),
            "xl2tpd transaction adapter is missing " + token)
xl2tpd_writer = body(net_ppp, "xl2tpd_config_write(FILE *fp, void *opaque)")
require('#include "l2tp_config_file.h"' in net_ppp and
        'l2tp_config_file_publish("/etc", "xl2tpd.conf"' in safe_start_locked and
        "xl2tpd_config_write" in safe_start_locked and
        'fopen(l2tp_conf, "w")' not in safe_start_locked and
        "unlink(l2tp_conf)" not in safe_start_locked,
        "shared xl2tpd config must use same-directory atomic publication")
for token in ('"[global]\\n"', '"[lns default]\\n"', '"[lac %s]\\n"',
              '"[lac VPNC]\\n"', "VPN_SERVER_PPPD_OPTIONS",
              "VPN_CLIENT_PPPD_OPTIONS", "config->wan_peer",
              "config->vpnc_peer", "config->vpnc_default_route"):
    require(token in xl2tpd_writer,
            "xl2tpd atomic writer missing existing config section/value: " + token)
require("return -1;" in xl2tpd_writer and "fprintf(fp," in xl2tpd_writer,
        "xl2tpd writer must propagate formatting/write failures")
require("xl2tpd_read_config_snapshot(&config_snapshot)" in safe_start_locked and
        safe_start_locked.index("xl2tpd_read_config_snapshot(&config_snapshot)") <
        safe_start_locked.index('process_inventory_scan("xl2tpd", &process_snapshot)') <
        safe_start_locked.index('l2tp_config_file_publish("/etc", "xl2tpd.conf"'),
        "xl2tpd snapshot failures must stop before process scan and atomic config publication")
require("xl2tpd_start_policy_config_flags(" in safe_start_locked and
        "config_snapshot.vpns_enable" in safe_start_locked and
        "config_snapshot.vpnc_enable" in safe_start_locked and
        "config_snapshot.wan_l2tpd" in safe_start_locked,
        "xl2tpd mode flags must derive only from the checked snapshot")
require("names[9]" in xl2tpd_snapshot and "fields[9]" in xl2tpd_snapshot and
        "destinations[9]" in xl2tpd_snapshot and "fields, 9," in xl2tpd_snapshot,
        "xl2tpd must snapshot the existing VPN-client marker with the selectors")
for forbidden in ('nvram_match("vpns_enable"',
                  'nvram_match("vpns_type"',
                  'nvram_match("vpnc_enable"',
                  'nvram_match("vpnc_type"',
                  'nvram_invmatch("wan_l2tpd"',
                  'nvram_match("vpnc_dgw"',
                  'nvram_safe_get("vpnc_peer"',
                  'nvram_safe_get("vpnc_user"'):
    require(forbidden not in safe_start_locked,
            "xl2tpd config must not use lossy NVRAM getter: " + forbidden)
for case in ("test_config_flags",
             "xl2tpd_start_policy_config_flags",
             "nvram_invmatch", "xl2tpd process-presence and launch-result policy: PASS"):
    require(case in xl2tpd_policy + xl2tpd_test,
            "xl2tpd checked configuration policy regression is missing: " + case)
require('process_inventory_scan("xl2tpd", &process_snapshot)' in safe_start_locked and
        "process_snapshot_release(&process_snapshot)" in safe_start_locked,
        "xl2tpd must obtain and release a complete process snapshot")
require(safe_start_locked.index('process_inventory_scan("xl2tpd", &process_snapshot)') <
        safe_start_locked.index('l2tp_config_file_publish("/etc", "xl2tpd.conf"'),
        "unknown process state must be rejected before atomic config publication")
pool_compact = re.sub(r"\s+", " ", safe_start_locked)
require("get_vpns_pool(&vpn_server_address, &vpn_server_mask, &vpn_pool_start, &vpn_pool_end) != 0" in pool_compact,
        "xl2tpd must consume the checked four-output VPN pool API")
pool_gate = safe_start_locked.index("if (use_vpn_server &&")
pool_call = safe_start_locked.index("get_vpns_pool(", pool_gate)
config_publish = safe_start_locked.index('l2tp_config_file_publish("/etc", "xl2tpd.conf"')
require(pool_gate < pool_call < config_publish,
        "VPN address-pool snapshot must complete before xl2tpd config publication")
pool_failure = safe_start_locked[pool_call:config_publish]
require("saved_errno = errno ? errno : EIO;" in pool_failure and
        "errno = saved_errno;" in pool_failure and "return -1;" in pool_failure,
        "VPN address-pool read errors must fail closed before xl2tpd config publication")
require('nvram_get_int("vpns_vuse")' not in safe_start_locked and
        "get_vpns_pool(nvram_get_int" not in safe_start_locked,
        "xl2tpd must not bypass the checked VPN address-pool snapshot")
writer_compact = "".join(xl2tpd_writer.split())
require("(config->vpn_server_address&config->vpn_server_mask)|config->vpn_pool_start" in writer_compact and
        "(config->vpn_server_address&config->vpn_server_mask)|config->vpn_pool_end" in writer_compact,
        "xl2tpd address ranges must use the validated snapshot outputs")
safe_start_compact = "".join(safe_start_locked.split())
marker_parse = safe_start_compact.index(
    "rc_wan_nvram_parse_int_value(config_snapshot.vpnc_marker,&vpnc_marker_active)")
marker_validation = safe_start_compact.index(
    "(vpnc_marker_active!=0&&vpnc_marker_active!=1)", marker_parse)
marker_process_scan = safe_start_compact.index(
    'process_inventory_scan("xl2tpd",&process_snapshot)')
marker_config_publish = safe_start_compact.index(
    'l2tp_config_file_publish("/etc","xl2tpd.conf"')
marker_policy = safe_start_compact.index(
    "xl2tpd_start_policy_vpnc_marker_publish_required(")
marker_write = safe_start_compact.index(
    'ppp_l2tp_runtime_marker_set_status("l2tp_cli_t",1)')
marker_owned = safe_start_compact.index("vpnc_marker_published=1;", marker_write)
require(marker_parse < marker_validation < marker_process_scan <
        marker_config_publish < marker_policy < marker_write < marker_owned,
        "xl2tpd must validate the snapshotted marker before side effects and acquire rollback ownership only after publishing")
require("return use_vpnc && marker_active == 0;" in xl2tpd_policy and
        "vpnc_marker_publish_required(1, 1)" in xl2tpd_test,
        "existing VPNC marker must suppress redundant publication")
require("presence_status < 0" in safe_start_locked and
        "scan_error ? scan_error : EIO" in safe_start_locked,
        "unknown xl2tpd presence must not look like already-running success")
require("if (presence_status == 0)" in safe_start_locked and
        'if (!pids("xl2tpd"))' not in safe_start_locked,
        "xl2tpd must launch only after confirmed absence")
require("xl2tpd_start_policy_completion_result(" in safe_start_locked and
        "xl2tpd_start_policy_wait_for_presence(" in safe_start_locked and
        "xl2tpd_start_process_presence" in safe_start_locked and
        "xl2tpd_start_process_wait" in safe_start_locked and
        "return eval(" not in safe_start_locked,
        "xl2tpd launch success must be followed by detached-process readiness verification")
for marker in ("XL2TPD_START_PROBE_ATTEMPTS 4U", "PROCESS_PRESENCE_RUNNING",
               "PROCESS_PRESENCE_ABSENT", "ETIMEDOUT",
               "test_detached_xl2tpd_requires_confirmed_running_child",
               "test_detached_xl2tpd_absence_times_out",
               "test_detached_xl2tpd_unknown_and_wait_failures_fail_closed",
               "xl2tpd detached daemon readiness regression: PASS"):
    require(marker in xl2tpd_policy + xl2tpd_test,
            f"xl2tpd detached readiness regression missing: {marker}")

for marker in ("PROCESS_PRESENCE_RUNNING", "PROCESS_PRESENCE_ABSENT",
               "PROCESS_PRESENCE_UNKNOWN",
               "xl2tpd_start_policy_vpnc_marker_publish_required",
               "test_vpnc_marker_is_published_only_when_unowned",
               "xl2tpd_start_policy_completion_result(0, 1)",
               "xl2tpd_start_policy_completion_result(0, 127)",
               "xl2tpd_start_policy_wan_launch_result(1)",
               "xl2tpd process-presence and launch-result policy: PASS"):
    require(marker in xl2tpd_policy + xl2tpd_test,
            f"xl2tpd lifecycle result test marker missing: {marker}")
rpl2tp_start=body(net_ppp,"start_rpl2tp(int unit)")
require("if (xl2tpd_start_policy_wait_full_delay(1, sleep) != 0)" in rpl2tp_start and
        "XL2TPD_START_MAX_DELAY_INTERRUPTS 8U" in xl2tpd_policy and
        "sleep(1);" not in rpl2tp_start,
        "rp-L2TP must use the bounded interruptible startup-delay policy")
wait_full_delay=body(xl2tpd_policy,"xl2tpd_start_policy_wait_full_delay(")
require("unsigned int remaining = sleep_fn(seconds);" in wait_full_delay and
        "if (remaining > seconds)" in wait_full_delay and
        "errno = EIO;" in wait_full_delay and
        "errno = EINTR;" in wait_full_delay and
        "test_wait_full_delay_resumes_remaining_seconds" in xl2tpd_test and
        "test_wait_full_delay_bounds_repeated_interruptions" in xl2tpd_test and
        "xl2tpd interrupted startup wait resumes remaining seconds: PASS" in xl2tpd_test,
        "rp-L2TP startup delay must resume the remainder and fail after bounded interruptions")
require("kill_services(svcs_l2tp, 5, 1)" in rpl2tp_start and
        rpl2tp_start.index("kill_services(svcs_l2tp, 5, 1)") <
        rpl2tp_start.index('eval("/usr/sbin/l2tp-control"') and
        "errno = saved_errno;" in rpl2tp_start,
        "rp-L2TP delay failure must roll back the newly launched daemon before returning")

client_start=body(vpn_client,"start_vpn_client_locked(void)")
require('#include "vpn_ap_mode_policy.h"' in vpn_client and
        "vpn_ap_mode_router_service_stop_required" in ap_mode_policy and
        "test_vpn_client_ap_mode_gate_requires_cleanup" in server_restart_policy_test,
        "VPN client AP-mode rejection must use the tested cleanup decision policy")
ordered(client_start,[
    "ap_mode_status = get_ap_mode_status(&ap_mode);",
    "ap_mode_status = vpn_ap_mode_router_service_stop_required(",
    "if (ap_mode_status != 0)",
    "vpn_client_stop_for_router_gate(",
    "if (stop_for_ap_mode)",
    "vpn_client_stop_for_router_gate(",
    "vpn_client_read_start_config_snapshot(&config)"
],"VPN client checked AP-mode startup and containment")
client_mode_gate=body_definition(
    vpn_client,"vpn_client_stop_for_router_gate(const char *phase, int primary_status)")
ordered(client_mode_gate,[
    "errno = 0;",
    "stop_status = stop_vpn_client_locked();",
    "if (stop_status != 0)",
    "VPN client containment failed",
    "if (saved_errno == 0)",
    "errno = saved_errno;"
],"VPN client AP-mode containment must stop under the lifecycle lock and preserve the primary error")
require("static int\nstop_vpn_client_locked(void);" in vpn_client,
        "VPN client mode-gate cleanup must have a prior locked-stop declaration")
require("xl2tpd_start_policy_vpnc_connect_required(xl2tpd_status)" in client_start and
        "xl2tpd_start_policy_vpnc_connect_required(int start_status)" in xl2tpd_policy and
        "test_vpnc_connect_runs_after_fresh_or_shared_daemon_start" in xl2tpd_test and
        "xl2tpd_start_policy_vpnc_connect_required(0)" in xl2tpd_test and
        "xl2tpd_start_policy_vpnc_connect_required(1)" in xl2tpd_test and
        "xl2tpd_start_policy_vpnc_connect_required(-1)" in xl2tpd_test and
        "XL2TPD_START_STATUS_UNKNOWN" in xl2tpd_test,
        "VPNC control must only target a confirmed running daemon; policy helper and fresh/shared/failed outcomes must stay covered")
server_start=body(vpn,"start_vpn_server_locked(void)")
require("xl2tpd_status < 0" in server_start,
        "L2TP server start must propagate unknown daemon state")
server_restart=body(vpn,"restart_vpn_server(void)")
ordered(server_restart,[
    "vpn_server_lifecycle_lock_acquire()",
    "if (lock_fd < 0)",
    "ap_mode_status = get_ap_mode_status(&ap_mode);",
    "ap_mode_status = vpn_ap_mode_router_service_status(",
    "if (ap_mode_status != 0)",
    "vpn_server_stop_after_policy_read_failure_locked(",
    "vpn_server_lifecycle_lock_release(lock_fd)",
    "if (!should_run_router_service)",
    "vpn_server_stop_with_shared_restore_locked("
],"VPN server checked AP-mode restart")
shared_restore=body_definition(vpn,"restore_shared_xl2tpd_locked(const char *phase, int allow_server_listener)")
restore_errno_reset = shared_restore.find("errno = 0;")
restore_call = shared_restore.find(
    "restore_status = allow_server_listener ? safe_start_xl2tpd_locked() :"
)
restore_errno_capture = shared_restore.find(
    "restore_errno = vpn_server_restart_restore_failure_errno("
)
restore_errno_capture_end = shared_restore.find(
    "restore_status, errno);", restore_errno_capture
)
restore_diagnostic = shared_restore.find(
    "logmessage(VPNS_LOG_NAME,", restore_errno_capture
)
restore_errno_restore = shared_restore.find(
    "rc_service_lifecycle_restore_errno(restore_errno);", restore_diagnostic
)
dependency_failure = shared_restore.find(
    "if (dependency_status != 0)", restore_errno_restore
)
final_restore_return = shared_restore.find(
    "return restore_status < 0 ? restore_status : 0;", dependency_failure
)
require("vpn_server_read_shared_xl2tpd_dependencies(" in shared_restore and
        "vpn_server_restart_should_attempt_restore_shared_xl2tpd(" in shared_restore and
        "allow_server_listener != 0 && allow_server_listener != 1" in shared_restore and
        "safe_start_xl2tpd_clients_locked();" in shared_restore and
        "if (dependency_status != 0)" in shared_restore and
        "return -1;" in shared_restore and
        restore_errno_reset >= 0 and
        restore_call > restore_errno_reset and
        restore_errno_capture > restore_call and
        restore_errno_capture_end > restore_errno_capture and
        restore_diagnostic > restore_errno_capture_end and
        restore_errno_restore > restore_diagnostic and
        dependency_failure > restore_errno_restore and
        final_restore_return > dependency_failure,
        "shared xl2tpd restore must preserve the server firewall gate and restore errno after diagnostics")
require('restore_shared_xl2tpd_locked("after incomplete VPN teardown", 1)' in server_restart and
        'restore_shared_xl2tpd_locked(\n\t\t"after VPN server restart", restore_server_listener)' in server_restart,
        "VPN server restart must restore shared clients after abort and normal restart")
firmware_stop = body(vpn, "stop_vpn_server_under_lifecycle_lock(void)")
ordered(firmware_stop, [
    "vpn_server_stop_with_shared_restore_locked(",
    '"after firmware VPN teardown"'
], "firmware caller shared xl2tpd restoration barrier")
stop_restore = body_definition(vpn,
    "vpn_server_stop_with_shared_restore_locked(const char *phase)")
ordered(stop_restore, [
    "memset(&state, 0, sizeof(state));",
    "state.phase = phase;",
    "vpn_server_stop_restore_run(",
    "vpn_server_stop_restore_stop",
    "vpn_server_stop_restore_shared",
    "if (status != 0)",
    "return status;"
], "shared xl2tpd restore after every VPN stop attempt")
stop_restore_stop = body(vpn,
    "static int\nvpn_server_stop_restore_stop(void *context)")
ordered(stop_restore_stop, [
    "xl2tpd_stop_attempted_vpns = 0;",
    "stop_vpn_server_locked()"
], "VPN stop attempt marker must be reset before every stop")
stop_restore_shared = body(vpn, "static int\nvpn_server_stop_restore_shared(void *context)")
require("restore_shared_xl2tpd_locked(state->phase, 0)" in stop_restore_shared and
        "static int restore_shared_xl2tpd_locked(const char *phase, int allow_server_listener);" in vpn and
        "static int vpn_server_stop_with_shared_restore_locked(const char *phase);" in vpn,
        "VPN stop wrapper must forward-declare shared restoration helper")
client_restart=body(vpn_client,"restart_vpn_client_locked(void)")
ordered(client_restart,[
    "ap_mode_status = get_ap_mode_status(&ap_mode);",
    "ap_mode_status = vpn_ap_mode_router_service_stop_required(",
    "if (ap_mode_status != 0)",
    "vpn_client_stop_for_router_gate(",
    "if (stop_for_ap_mode)",
    "vpn_client_stop_for_router_gate(",
    "xl2tpd_killed_vpnc = 0;",
    "stop_vpn_client_force()"
],"VPN client checked AP-mode restart and containment")
require("restore_status < 0" in client_restart and "start_status = -1" in client_restart,
        "VPNC restart must propagate failed shared daemon restoration")

wan_launch=body(net_ppp,"launch_wan_pppd(int unit, int wan_proto, const char *expected_ifname)")
wan_launch_locked=body(net_ppp,"launch_wan_pppd_locked(int unit, int wan_proto,")
expected_ifname_check=wan_launch.index("if (!expected_ifname || !expected_ifname[0])")
expected_ifname_error=wan_launch.index("errno = EINVAL;", expected_ifname_check)
unit_check=wan_launch.index("ppp_wan_launch_unit_status(unit)")
unit_error=wan_launch.index("if (mode_status != 0)", unit_check)
lifecycle_lock=wan_launch.index("vpn_server_lifecycle_lock_acquire()")
lock_error=wan_launch.index("if (lock_fd < 0)", lifecycle_lock)
snapshot_read=wan_launch.index("ppp_wan_launch_mode_snapshot_read(wan_proto, &launch_mode)")
snapshot_error=wan_launch.index("if (mode_status != 0)", snapshot_read)
locked_launch=wan_launch.index("result = launch_wan_pppd_locked(unit, wan_proto, expected_ifname, &launch_mode)")
lifecycle_release=wan_launch.index("vpn_server_lifecycle_lock_release(lock_fd)")
require(expected_ifname_check < expected_ifname_error < unit_check < unit_error < lifecycle_lock < lock_error < snapshot_read < snapshot_error < locked_launch < lifecycle_release,
        "every WAN PPP mode must hold the lifecycle lock across selector snapshot and launch")
require("wan_proto != IPV4_WAN_PROTO_L2TP && !launch_mode.multiwan_enabled" not in wan_launch,
        "single-WAN PPPoE/PPTP must not bypass the teardown/callback-generation barrier")
require("kill_services(svcs, 5, 1)" in wan_launch_locked and
        "xl2tpd_start_policy_wan_launch_result(" in wan_launch_locked,
        "WAN L2TP stop/config/start must remain in one locked helper")
require("xl2tpd_start_policy_wan_launch_result(" in wan_launch_locked and
        "safe_start_xl2tpd_locked()" in wan_launch_locked,
        "WAN L2TP launch must accept already-running xl2tpd as success")
wan_launch_locked_compact = "".join(wan_launch_locked.split())
ordered(wan_launch_locked,["launch_mode->multiwan_enabled",
                           "kill_services(svcs_pppd, 5, 1)",
                           "ppp_wan_session_generation_change(&callback_generation)"],
        "multi-WAN PPP stop before generation advance")
require('eval("/usr/bin/mwan.sh","--rc-lifecycle-locked",callback_generation_text,ipv6cp_enabled?"1":"0")' in
        wan_launch_locked_compact,
        "multi-WAN PPP helper must receive the active callback generation")
require("launch_mode->use_rpl2tp" in wan_launch_locked and
        'nvram_match("pppoemwan_enable"' not in wan_launch_locked and
        'nvram_match("wan_l2tpd"' not in wan_launch_locked,
        "WAN PPP L2TP daemon and multi-WAN decisions must use the checked immutable snapshot")
require("killall pppd" not in mwan and "pidof pppd" not in mwan and
        'kill -9 "$pppd_process"' not in mwan,
        "mwan.sh must not kill pppd outside the lifecycle-locked RC caller")
require('if [ "$#" -eq 2 ] && [ "$1" = "--rc-lifecycle-locked" ] && [ "$2" = "--cleanup" ]; then' in mwan and
        'elif [ "$#" -eq 3 ] && [ "$1" = "--rc-lifecycle-locked" ]; then' in mwan and
        'MWAN_CALLBACK_GENERATION="$2"' in mwan and
        'MWAN_IPV6CP_ENABLED="$3"' in mwan and
        'case "$MWAN_IPV6CP_ENABLED" in' in mwan and
        '0|1) ;;' in mwan and
        'mwan_uint_normalize "$MWAN_CALLBACK_GENERATION" 20' in mwan and
        '[ "$MWAN_GENERATION_NORMALIZED" = "$MWAN_CALLBACK_GENERATION" ]' in mwan and
        '[ "$MWAN_GENERATION_NORMALIZED" != 0 ]' in mwan and
        'mwan_die 2 "invalid PPP callback generation"' in mwan and
        'logger -t "MWAN" "refusing invalid IPv6CP mode"; exit 2' in mwan and
        "ipparam %s" in mwan and
        "MWAN_CLEANUP_ONLY=1" in mwan and
        'logger -t "MWAN" "refusing direct launch; use the RC WAN PPP lifecycle path"' in mwan,
        "mwan.sh must validate the RC callback generation and pass it to every PPPD link")

client_start=body(vpn_client,"start_vpn_client(void)")
client_start_locked=body(vpn_client,"start_vpn_client_locked(void)")
ordered(client_start,["vpn_server_lifecycle_lock_acquire()",
                      "start_vpn_client_locked()",
                      "vpn_server_lifecycle_lock_release(lock_fd)"],"VPN client start")
require("safe_start_xl2tpd_locked()" in client_start_locked,
        "L2TP client must use the non-recursive locked daemon starter")
client_openvpn_branch = client_start_locked.split(
    "if (i_type == 2) {", 1
)[1].split("#endif", 1)[0]
client_openvpn_compact = "".join(re.sub(r"/\*.*?\*/|//[^\n]*", "", client_openvpn_branch, flags=re.S).split())
require(
    "free(config.pppd_options);errno=0;openvpn_start_status=start_openvpn_client();"
    "openvpn_start_errno=errno;openvpn_start_status="
    "vpn_client_openvpn_start_status_normalize(openvpn_start_status,"
    "openvpn_start_errno,&saved_errno);if(openvpn_start_status!=0)"
    "errno=saved_errno;returnopenvpn_start_status;"
    in client_openvpn_compact and
    "vpn_client_openvpn_start_status_normalize" in client_restart_policy and
    "test_openvpn_client_legacy_start_failure_is_normalized" in restart_policy_test,
    "OpenVPN client positive configuration failures must normalize to negative RC status and preserve errno")
client_restart=body(vpn_client,"restart_vpn_client(void)")
client_restart_locked=body(vpn_client,"restart_vpn_client_locked(void)")
require('#include "xl2tpd_start_policy.h"' in vpn_client and
        "xl2tpd_start_policy_wait_full_delay(1, sleep);" in client_restart_locked and
        "sleep(1);" not in client_restart_locked,
        "VPN client restart must preserve its settling interval after an interrupted wait")
ordered(client_restart,["vpn_server_lifecycle_lock_acquire()",
                        "restart_vpn_client_locked()",
                        "vpn_server_lifecycle_lock_release(lock_fd)"],"VPN client restart")
require('vpn_client_restore_shared_xl2tpd_locked(\n\t\t\t"after incomplete VPN client teardown", 1)' in client_restart_locked and
        'vpn_client_restart_restore_allows_server_listener(firewall_status)' in client_restart_locked,
        "VPN client restart must retain server listener before firewall phase and gate final restore")
client_restart_firewall_pos = client_restart_locked.index("firewall_status = restart_firewall();")
client_restart_incomplete_restore_pos = client_restart_locked.index(
    'vpn_client_restore_shared_xl2tpd_locked(\n\t\t\t"after incomplete VPN client teardown", 1)')
client_restart_final_restore_pos = client_restart_locked.index(
    'vpn_client_restore_shared_xl2tpd_locked(\n\t\t"after VPN client restart",')
client_restart_final_gate_pos = client_restart_locked.index(
    "vpn_client_restart_restore_allows_server_listener(firewall_status)",
    client_restart_final_restore_pos)
require(client_restart_incomplete_restore_pos < client_restart_firewall_pos <
        client_restart_final_restore_pos < client_restart_final_gate_pos,
        "VPN client restart must restore the pre-existing listener only before firewall mutation, then gate it on firewall success")
client_stop=body(vpn_client,"stop_vpn_client(void)")
client_stop_locked=body(vpn_client,"stop_vpn_client_locked(void)")
client_force_stop=body(vpn_client,"stop_vpn_client_force(void)")
client_pid_plan=body_definition(vpn_client,"stop_vpn_client_ppp(int stop_xl2tpd)")
client_control=body(vpn_client,"control_xl2tpd(const char *cmd, const char *lac)")
ordered(client_stop,["vpn_server_lifecycle_lock_acquire()",
                     "stop_vpn_client_locked()",
                     "vpn_server_lifecycle_lock_release(lock_fd)"],"VPN client stop")
require("process_inventory_scan(\"xl2tpd\", &snapshot)" in client_stop_locked and
        "scan_error = snapshot.error;" in client_stop_locked and
        "process_snapshot_release(&snapshot);" in client_stop_locked and
        "process_presence_start_action_for_state(presence)" in client_stop_locked,
        "VPN client stop must use a complete xl2tpd tri-state inventory")
ordered(client_stop_locked,["scan_error = snapshot.error;",
                            "process_snapshot_release(&snapshot);",
                            "process_presence_start_action_for_state(presence)",
                            "stop_vpn_client_ppp(0)"],"VPN client stop preflight")
require("PROCESS_PRESENCE_START_ABORT" in client_stop_locked and
        "PROCESS_PRESENCE_START_NOTIFY" in client_stop_locked and
        "pids(" not in client_stop_locked,
        "VPN client stop must fail closed and remove lossy xl2tpd pids gate")
require('control_xl2tpd("d", "VPNC")' in client_stop_locked and
        "if (control_status != 0)" in client_stop_locked,
        "VPN client stop must propagate xl2tpd disconnect failures")
require('#include "vpn_client_control_fifo.h"' in vpn_client and
        '#include "xl2tpd_control_policy.h"' in vpn_client and
        "vpn_client_control_fifo_request_file_response(" in client_control and
        "xl2tpd_control_prepare_response_directory()" in client_control and
        "xl2tpd_control_parse_response(" in client_control and
        "xl2tpd_control_policy_command_result(" in client_control and
        "XL2TPD_START_STATUS_UNKNOWN" in client_control,
        "xl2tpd control helper must require bounded command ACKs and preserve indeterminate outcomes")
require('control_xl2tpd("c", "VPNC")' in client_start_locked and
        "cannot connect VPNC tunnel through xl2tpd control FIFO" in client_start_locked and
        "control_status != XL2TPD_START_STATUS_UNKNOWN" in client_start_locked and
        "retaining VPNC marker because xl2tpd connect outcome is unknown" in client_start_locked,
        "VPN client start must retain ownership after an unacknowledged connect command")
require("stop_vpn_client_ppp(0)" in client_stop_locked and "if (stop_status != 0)" in client_stop_locked,
        "VPN client stop must fail closed on unknown PPP link identity")

resolver_refresh_internal = body(net_wan,
    "static int\nrefresh_resolvconf_nonfatal_internal(")
resolver_refresh = body(net_wan,
    "int\nrefresh_resolvconf_nonfatal(const char *reason, int is_first_run)")
resolver_refresh_no_notify = body(net_wan,
    "int\nrefresh_resolvconf_nonfatal_no_notify(const char *reason, int is_first_run)")
client_openvpn_ifup = body(vpn_openvpn, "on_client_ifup(void)")
ordered(client_openvpn_ifup, [
    'dns_status = vpn_client_nvram_set_temp_status(NULL, "vpnc_dns_t", buf);',
    "status = route_status_accumulate(status, dns_status);",
    "if (dns_status == 0) {",
    "refresh_status = refresh_resolvconf_nonfatal(",
    '"OpenVPN client DNS update", 0);',
    "status = route_status_accumulate(status, refresh_status);",
    "if (refresh_status != 0)",
    '"OpenVPN client DNS resolver reconciliation failed (status=%d)"'
], "OpenVPN client up callback must surface resolver refresh failures")
require("refresh_status = refresh_resolvconf_nonfatal(" in client_openvpn_ifup and
        "status = route_status_accumulate(status, refresh_status);" in client_openvpn_ifup,
        "OpenVPN client DNS refresh result must be returned to the callback caller")

client_vpn_ipup = body(vpn_client, "ipup_vpnc_main(int argc, char **argv)")
ordered(client_vpn_ipup, [
    'route_status = vpn_client_nvram_set_temp_status(',
    '"vpnc_dns_t", buf);',
    "status = route_status_accumulate(status, route_status);",
    "if (route_status == 0) {",
    "refresh_status = refresh_resolvconf_nonfatal(",
    '"VPN client DNS update", 0);',
    "status = route_status_accumulate(status, refresh_status);",
    "if (refresh_status != 0)",
    '"VPN client DNS resolver reconciliation failed (status=%d)"'
], "PPP VPN client up callback must surface resolver refresh failures")
require("refresh_status = refresh_resolvconf_nonfatal(" in client_vpn_ipup and
        "status = route_status_accumulate(status, refresh_status);" in client_vpn_ipup,
        "PPP VPN client DNS refresh result must reach callback return status")

client_restore_dns = body(vpn_client, "int\nrestore_dns_from_vpnc(void)")
require("int  refresh_resolvconf_nonfatal(" in rc_header and
        "int  refresh_resolvconf_nonfatal_no_notify(" in rc_header and
        "void refresh_resolvconf_nonfatal(" not in rc_header,
        "resolver refresh API must expose its nonfatal update result")
ordered(resolver_refresh_internal, [
    "refresh_status = update_resolvconf(is_first_run, do_not_notify);",
    "wan_resolver_refresh_policy_action(refresh_status)",
    "return refresh_status;"
], "nonfatal resolver refresh status preservation")
require("return refresh_resolvconf_nonfatal_internal(reason, is_first_run, 0);" in resolver_refresh and
        "return refresh_resolvconf_nonfatal_internal(reason, is_first_run, 1);" in resolver_refresh_no_notify,
        "both resolver refresh wrappers must preserve their update status")
ordered(client_restore_dns, [
    "snapshot_read_status = status;",
    "if (snapshot_read_status != 0)",
    'if (api_result == 1 && vpnc_dns[0] != \'\\0\')',
    'snapshot_clear_status = vpn_client_nvram_set_temp_status(',
    "if (vpn_client_dns_restore_refresh_required(",
    "refresh_status = refresh_resolvconf_nonfatal(",
    "status = route_status_accumulate(status, refresh_status);",
    "domain_status = vpn_client_nvram_clear_domain_snapshot(",
    "status = route_status_accumulate(status, domain_status);"
], "VPN DNS teardown must retry resolver reconciliation and still clean domain state")
require("snapshot_clear_status = 0" in client_restore_dns and
        "vpn_client_dns_restore_refresh_required" in client_restore_dns,
        "VPN DNS reconciliation must be gated by a successful read and clear")
require("vpn_client_dns_restore_refresh_required" in
        (ROOT / "trunk/user/rc/src/vpn_client_nvram_policy.h").read_text(),
        "VPN DNS retry helper must be declared in the client policy")
require("refresh_status = refresh_resolvconf_nonfatal(" in client_restore_dns,
        "VPN DNS cleanup must capture the resolver refresh status")
require("kill_services_with_pidfiles" in client_pid_plan and
        'pidfile_paths, "pppd", 0, 5, 1' in client_pid_plan,
        "VPN client stop must bind pppd link PID file to process identity")
require("stop_vpn_client_ppp(1)" in client_force_stop and "if (stop_status != 0)" in client_force_stop,
        "forced VPN client stop must preflight PPP link PID and xl2tpd together")
require("stop_vpn_client_locked()" in client_restart_locked,
        "VPN client restart must use the non-recursive locked stop helper")

client_stop_failure=client_restart_locked.split(
    "stop_status = stop_vpn_client_locked();", 1)[1].split(
    "restore_dns_from_vpnc();", 1)[0]
ordered(client_stop_failure, [
    "if (stop_status != 0)",
    "saved_errno = errno ? errno : EIO;",
    "vpn_client_restore_shared_xl2tpd_locked(",
    "if (restore_status < 0)",
    "errno = saved_errno;",
    "return stop_status;"
], "VPN client incomplete-stop shared-daemon rollback")
require("cannot restore shared xl2tpd after incomplete VPN client teardown" in
        client_stop_failure,
        "VPN client rollback must log an unsuccessful shared-daemon restore")

client_active = body(vpn_client, "static int\nget_xl2tpd_vpnc_active(int *active)")
ordered(client_active, [
    "nvram_transaction_begin(&transaction)",
    '"vpnc_enable"',
    "vpn_client_read_transaction_int(",
    '"vpnc_type"',
    '"l2tp_cli_t"',
    "nvram_transaction_end(&transaction)",
    "*active = (enabled && type == 1) || l2tp_client;"
], "VPN client xl2tpd stop-set checked NVRAM snapshot")
require('nvram_match("vpnc_enable"' not in client_active and
        'nvram_match("vpnc_type"' not in client_active and
        'nvram_match("l2tp_cli_t"' not in client_active,
        "VPN client xl2tpd stop-set must not use error-collapsing match getters")

client_dependencies = body(vpn_client, "static int\nvpn_client_read_shared_xl2tpd_dependencies(")
ordered(client_dependencies, [
    "nvram_transaction_begin(&transaction)",
    '"l2tp_wan_t"',
    '"l2tp_srv_t"',
    "nvram_transaction_end(&transaction)"
], "VPN client shared xl2tpd dependency snapshot")
client_shared_restore = body(vpn_client, "static int\nvpn_client_restore_shared_xl2tpd_locked(")
ordered(client_shared_restore, [
    "allow_server_listener != 0 && allow_server_listener != 1",
    "if (!xl2tpd_killed_vpnc)",
    "vpn_client_read_shared_xl2tpd_dependencies(",
    "vpn_client_restart_should_attempt_restore_shared_xl2tpd(",
    "restore_status = allow_server_listener ? safe_start_xl2tpd_locked() :",
    "safe_start_xl2tpd_clients_locked();",
    "if (dependency_status != 0)",
    "return -1"
], "VPN client shared xl2tpd fail-safe restoration")
require("vpn_client_nvram_read_int_status" in
        (ROOT / "trunk/user/rc/src/vpn_client_nvram_policy.h").read_text() and
        "test_integer_read_status_preserves_defaults_and_checks_bounds" in
        (ROOT / "trunk/user/rc/src/tests/vpn_client_nvram_policy.c").read_text(),
        "VPN client transaction selector parser lacks bounded integer regression")

client_route_builder=body(vpn_client,
    "static int\nvpn_client_route_lease_build_record(")
route_nvram_begin=body(vpn_client,
    "static int\nvpn_client_route_nvram_begin(")
route_nvram_get=body(vpn_client,
    "static int\nvpn_client_route_nvram_get(")
route_nvram_end=body(vpn_client,
    "static int\nvpn_client_route_nvram_end(")
ordered(client_route_builder, [
    '"vpnc_dgw"',
    '"vpnc_rnet"',
    '"vpnc_rmsk"',
    '"lan_ipaddr"',
    '"lan_netmask"',
    "vpn_client_nvram_copy_snapshot(",
    "vpn_client_route_lease_remote_config_status(",
    "if (!remote_configured)",
    "vpn_client_route_lease_lan_config_status(",
    "is_same_subnet2("
], "VPN client route settings must use one checked NVRAM generation")
require("nvram_transaction_begin((struct nvram_transaction *)context)" in
        route_nvram_begin and
        "nvram_transaction_get((struct nvram_transaction *)context" in
        route_nvram_get and
        "nvram_transaction_end((struct nvram_transaction *)context)" in
        route_nvram_end,
        "VPN client route snapshot adapters must bind to NVRAM begin/get/end")
require("vpn_client_route_lease_lan_config_status" in
        (ROOT / "trunk/user/rc/src/vpn_client_route_lease_policy.h").read_text() and
        "test_lan_route_snapshot_requires_a_contiguous_local_netmask" in
        (ROOT / "trunk/user/rc/src/tests/vpn_client_route_lease_policy.c").read_text(),
        "VPN client LAN route mask must be contiguous and have a regression")
require("vpn_client_read_string_setting_checked" not in vpn_client and
        "vpn_client_read_match_setting_checked" not in vpn_client,
        "VPN client route setup must not regress to independent NVRAM reads")

require("vpn_client_restart_should_attempt_restore_shared_xl2tpd" in
        (ROOT / "trunk/user/rc/src/vpn_client_restart_policy.h").read_text() and
        "test_client_shared_xl2tpd_restore_is_attempted_when_dependency_read_fails" in
        (ROOT / "trunk/user/rc/src/tests/vpn_server_restart_policy.c").read_text() and
        "vpn_client_restart_restore_allows_server_listener" in
        (ROOT / "trunk/user/rc/src/vpn_client_restart_policy.h").read_text() and
        "test_client_shared_restore_obeys_firewall_gate" in
        (ROOT / "trunk/user/rc/src/tests/vpn_server_restart_policy.c").read_text(),
        "VPN client shared daemon firewall gate policy regression missing")

wan_stop_lock=body(net_wan,"run_wan_stop_under_vpn_lifecycle_lock(int (*operation)(void), const char *name)")
ordered(wan_stop_lock,["vpn_server_lifecycle_lock_acquire()",
                       "result = operation()",
                       "vpn_server_lifecycle_lock_release(lock_fd)"],"WAN stop lock")
wan_ppp_stop=body(net_wan,"stop_wan_ppp_locked(void)")
wan_full_stop=body(net_wan,"stop_wan_locked(void)")
client_stop_under_lock=body(vpn_client,"stop_vpn_client_under_lifecycle_lock(void)")
fence_call = "stop_status = invalidate_wan_ppp_callback_session();"
vpn_stop_call = "stop_status = stop_vpn_client_under_lifecycle_lock();"
ppp_kill_call = "stop_status = kill_services(svcs_ppp, 6, 1);"
require(vpn_stop_call in wan_ppp_stop and ppp_kill_call in wan_ppp_stop and
        fence_call in wan_ppp_stop and "stop_vpn_client() != 0" not in wan_ppp_stop,
        "WAN PPP stop must preserve VPN/PPP/fence statuses inside the lifecycle lock")
ppp_kill = wan_ppp_stop.index(ppp_kill_call)
ppp_gate = wan_ppp_stop.index("if (stop_status != 0)", ppp_kill)
ppp_abort = wan_ppp_stop.index("goto abort_resume_detect;", ppp_gate)
ppp_fence = wan_ppp_stop.index(fence_call)
ppp_clear_state = wan_ppp_stop.index("stop_status = clear_wan_state_status();")
require(wan_ppp_stop.index(vpn_stop_call) < ppp_kill < ppp_gate < ppp_abort < ppp_fence < ppp_clear_state,
        "WAN PPP stop must fence old callbacks only after the previous daemon stop succeeds")
require(fence_call in wan_full_stop and vpn_stop_call in wan_full_stop and
        ppp_kill_call in wan_full_stop and "if (stop_status != 0)" in wan_full_stop and
        "stop_vpn_client() != 0" not in wan_full_stop,
        "WAN full stop must preserve callback, VPN and PPP stop statuses inside the lock-owning wrapper")
full_kill = wan_full_stop.index(ppp_kill_call)
full_gate = wan_full_stop.index("if (stop_status != 0)", full_kill)
full_abort = wan_full_stop.index("goto abort_resume_detect;", full_gate)
full_fence = wan_full_stop.index(fence_call)
require(wan_full_stop.index(vpn_stop_call) < full_kill < full_gate < full_abort < full_fence,
        "WAN full stop must fence old callbacks only after the previous daemon stop succeeds")
restart_client_prototype = "static int\nrestart_vpn_client_locked(void);"
restart_client_definition = "static int\nrestart_vpn_client_locked(void)\n{"
restart_client_prototype_pos = vpn_client.find(restart_client_prototype)
restart_client_wrapper_pos = vpn_client.find("stop_vpn_client_under_lifecycle_lock(void)")
restart_client_call_pos = vpn_client.find(
    "restart_status = restart_vpn_client_locked();",
    restart_client_wrapper_pos)
restart_client_definition_pos = vpn_client.rfind(restart_client_definition)
require(restart_client_prototype_pos >= 0 and
        restart_client_prototype_pos < restart_client_wrapper_pos <
        restart_client_call_pos < restart_client_definition_pos,
        "VPN client locked restart helper must be forward-declared before rollback use and defined afterward")

require("stop_status = stop_vpn_client_locked();" in client_stop_under_lock and
        "if (stop_status != 0)" in client_stop_under_lock and
        "saved_errno = errno ? errno : EIO;" in client_stop_under_lock and
        "restart_status = restart_vpn_client_locked();" in client_stop_under_lock and
        "if (restart_status != 0)" in client_stop_under_lock and
        "VPN client stop failed and rollback restart was incomplete" in client_stop_under_lock and
        "errno = saved_errno;" in client_stop_under_lock and
        "return stop_status;" in client_stop_under_lock and
        "vpn_server_lifecycle_lock_acquire" not in client_stop_under_lock and
        "vpn_server_lifecycle_lock_release" not in client_stop_under_lock,
        "WAN's under-lock VPN client stop must attempt rollback, preserve the original errno, and never release the caller's process-associated lock")
ordered(client_stop_under_lock, [
    "stop_status = stop_vpn_client_locked();",
    "if (stop_status != 0)",
    "saved_errno = errno ? errno : EIO;",
    "restart_status = restart_vpn_client_locked();",
    "if (restart_status != 0)",
    "errno = saved_errno;",
    "return stop_status;"
], "WAN under-lock VPN client partial-stop rollback")
require("stop_vpn_client_under_lifecycle_lock" in rc_header,
        "the caller-holds-lock VPN client entry point must be declared")
require("run_wan_stop_under_vpn_lifecycle_lock(stop_wan_ppp_locked" in net_wan and
        "run_wan_stop_under_vpn_lifecycle_lock(stop_wan_locked" in net_wan,
        "both WAN teardown entry points must use the lifecycle barrier")

firmware=body(rc,"flash_firmware(void)")
ordered(firmware,["vpn_server_lifecycle_lock_acquire()",
                  "stop_vpn_client_under_lifecycle_lock()",
                  "stop_vpn_server_under_lifecycle_lock()",
                  "vpn_server_lifecycle_lock_release(lock_fd)",
                  "if (stop_status != 0)",
                  "stop_misc()"],"firmware VPN endpoint stop")
require("kill_services(svcs, 6, 1)" not in firmware and '"pppd"' not in firmware,
        "firmware rollback must not kill unrelated WAN PPP/L2TP sessions")
require("firmware update aborted: cannot lock VPN server lifecycle" in firmware,
        "firmware shutdown must fail closed on lifecycle lock failure")
require("safe_start_xl2tpd_locked();" in body(vpn,"start_vpn_server_locked(void)"),
        "server start must use non-recursive locked L2TP helper")

# In-flight PPP callbacks must share the lifecycle critical section and prove
# that their pppd parent and per-interface pidfile still identify one session.
for t in ("PPPD_PID", "getppid()", "/var/run/%s.pid",
          "vpn_server_callback_pids_match",
          'process_pidfile_read_identity(pidfile, "pppd", &identity)'):
    require(t in vpn,f"callback identity gate missing {t}")
for t in ("O_NOFOLLOW", "O_CLOEXEC", "O_NONBLOCK", "fstat(fd, &st)",
          "S_ISREG(st.st_mode)", "st.st_uid != 0", "st.st_nlink != 1",
          "(st.st_mode & 022) != 0"):
    require(t in process_pidfile,f"central PID-file reader missing safety property {t}")
for t in ("vpn_server_callback_pid_parse", "vpn_server_callback_pids_match",
          "callback_pid == parent_pid", "parent_pid == pidfile_pid"):
    require(t in callback_policy,f"callback policy missing {t}")
up=body(vpn,"ipup_vpns_main(int argc, char **argv)")
down=body(vpn,"ipdown_vpns_main(int argc, char **argv)")
for callback, label in ((up, "up"), (down, "down")):
    invalid_args = callback.index("if (argc < 7 || !argv || !argv[1] || !argv[5] || !argv[6])")
    invalid_args_errno = callback.index("errno = EINVAL;", invalid_args)
    invalid_args_return = callback.index("return -1;", invalid_args_errno)
    invalid_interface = callback.index("if (!firewall_ppp_interface_is_safe(")
    interface_log = callback.index("rejecting VPN " + label + " event with invalid PPP interface token", invalid_interface)
    interface_restore = callback.index("rc_service_lifecycle_restore_errno(EINVAL);", interface_log)
    interface_return = callback.index("return -1;", interface_restore)
    callback_gate = callback.index("callback_state = vpns_callback_lifecycle_enter(")
    callback_error_capture = callback.index(
        "saved_errno = errno > 0 ? errno : EIO;", callback_gate
    )
    callback_error_log = callback.index("cannot authenticate VPN " + label + " callback", callback_error_capture)
    callback_error_restore = callback.index(
        "rc_service_lifecycle_restore_errno(saved_errno);", callback_error_log
    )
    callback_error_return = callback.index("return -1;", callback_error_restore)
    require(
        invalid_args < invalid_args_errno < invalid_args_return
        < invalid_interface < interface_log < interface_restore < interface_return
        < callback_gate < callback_error_capture < callback_error_log
        < callback_error_restore < callback_error_return,
        f"VPN {label} callback must preserve validation/authentication errno after diagnostics",
    )
require(
    "test_callback_errno_survives_diagnostic_and_unlock" in callback_test
    and "test_callback_errno_survives_diagnostic_and_unlock();" in callback_test,
    "VPN callback errno regression missing",
)
require(
    "vpn_server_callback_first_errno" in callback_policy
    and "test_first_callback_errno_survives_followup_cleanup" in callback_test
    and "test_first_callback_errno_survives_followup_cleanup();" in callback_test,
    "VPN callback first-errno regression missing",
)
require(
    "rc_service_callback_gate_release_errno" in service_start_status
    and "test_callback_gate_release_errno_precedence" in callback_test
    and "test_callback_gate_release_errno_precedence();" in callback_test,
    "VPN callback identity/lock-release errno precedence regression missing",
)
server_gate = body(vpn, "static int\nvpns_callback_lifecycle_enter(const char *ifname, int *lifecycle_fd)")
ordered(server_gate, [
    "current = vpns_callback_session_is_current(ifname);",
    "if (current != 1) {",
    "saved_errno = errno > 0 ? errno : EIO;",
    "if (vpn_server_lifecycle_lock_release(fd) != 0) {",
    "release_errno = errno > 0 ? errno : EIO;",
    "logmessage(VPNS_LOG_NAME,",
    "errno = rc_service_callback_gate_release_errno(",
    "return -1;"
], "VPN server callback identity rejection and lock-release errno precedence")
mode_read_reset = down.index("errno = 0;")
mode_read_call = down.index(
    "mode_status = vpn_server_read_callback_mode_snapshot(&i_vuse, &i_cast);",
    mode_read_reset,
)
mode_read_failure = down.index("if (mode_status != 0) {", mode_read_call)
mode_errno_capture = down.index(
    "saved_errno = vpn_server_callback_first_errno(",
    mode_read_failure,
)
final_cleanup_failure = down.index("if (cleanup_failed) {", mode_errno_capture)
final_errno_guard = down.index("if (saved_errno > 0)", final_cleanup_failure)
final_errno_restore = down.index(
    "rc_service_lifecycle_restore_errno(saved_errno);", final_errno_guard
)
final_failure_return = down.index("return -1;", final_errno_restore)
final_success_return = down.index("return 0;", final_failure_return)
require(
    mode_read_reset < mode_read_call < mode_read_failure < mode_errno_capture
    < final_cleanup_failure < final_errno_guard < final_errno_restore
    < final_failure_return < final_success_return,
    "VPN down callback must restore mode-snapshot errno after independent teardown",
)
lock_acquire_down = down.index(
    "lock_fd = vpn_server_lease_lock_acquire(VPN_SERVER_LEASE_LOCK_FILE);"
)
lock_acquire_failure_down = down.index("if (lock_fd < 0) {", lock_acquire_down)
lock_acquire_errno_down = down.index(
    "saved_errno = vpn_server_callback_first_errno(saved_errno, errno);",
    lock_acquire_failure_down,
)
lock_acquire_log_down = down.index(
    "cannot lock VPN lease inventory for disconnect", lock_acquire_errno_down
)
lease_prune_down = down.index(
    "lease_status = vpns_prune_lease_file(argv[1], &i_clients);",
    lock_acquire_log_down,
)
lease_prune_failure_down = down.index("if (lease_status != 0) {", lease_prune_down)
lease_prune_errno_down = down.index(
    "saved_errno = vpn_server_callback_first_errno(saved_errno, errno);",
    lease_prune_failure_down,
)
lease_release_down = down.index(
    "if (vpn_server_lease_lock_release(lock_fd) != 0) {",
    lease_prune_errno_down,
)
lease_release_errno_down = down.index(
    "saved_errno = vpn_server_callback_first_errno(saved_errno, errno);",
    lease_release_down,
)
lifecycle_release_down = down.index(
    "if (vpn_server_lifecycle_lock_release(lifecycle_fd) != 0) {",
    lease_release_errno_down,
)
lifecycle_release_errno_down = down.index(
    "saved_errno = vpn_server_callback_first_errno(saved_errno, errno);",
    lifecycle_release_down,
)
final_down_failure = down.index("if (cleanup_failed) {", lifecycle_release_errno_down)
final_down_restore = down.index(
    "rc_service_lifecycle_restore_errno(saved_errno);", final_down_failure
)
final_down_return = down.index("return -1;", final_down_restore)
require(
    lock_acquire_down < lock_acquire_failure_down < lock_acquire_errno_down
    < lock_acquire_log_down < lease_prune_down < lease_prune_failure_down
    < lease_prune_errno_down < lease_release_down < lease_release_errno_down
    < lifecycle_release_down < lifecycle_release_errno_down
    < final_down_failure < final_down_restore < final_down_return
    and "test_down_lease_inventory_errno_survives_teardown" in callback_test
    and "test_down_lease_inventory_errno_survives_teardown();" in callback_test,
    "VPN down callback must preserve first errno from lease inventory and lock operations",
)
down_invalid_peer = down.index("if (!vpn_server_lease_peer_name_valid(peer_name))")
down_invalid_route_status = down.index("route_status = EINVAL;", down_invalid_peer)
down_invalid_route_errno = down.index(
    "saved_errno = vpn_server_callback_first_errno(saved_errno, route_status);",
    down_invalid_route_status,
)
down_invalid_peer_log = down.index(
    "VPN down callback has no valid peer name", down_invalid_route_errno
)
down_route_call = down.index(
    "route_status = vpns_route_to_remote_lan(peer_name, argv[1], NULL, 0);",
    down_invalid_peer_log,
)
down_route_failure = down.index("if (route_status != 0)", down_route_call)
down_route_errno = down.index(
    "saved_errno = vpn_server_callback_first_errno(saved_errno, route_status);",
    down_route_failure,
)
down_route_log = down.index(
    "cannot remove remote-LAN route for peer", down_route_errno
)
down_inventory_scan = down.index(
    'presence = process_inventory_scan("bcrelay", &snapshot);'
)
down_inventory_snapshot_error = down.index(
    "scan_error = snapshot.error;", down_inventory_scan
)
down_inventory_unknown = down.index(
    "if (presence != PROCESS_PRESENCE_RUNNING &&", down_inventory_snapshot_error
)
down_inventory_errno = down.index(
    "scan_error = process_inventory_presence_errno(", down_inventory_unknown
)
down_inventory_capture = down.index(
    "saved_errno = vpn_server_callback_first_errno(", down_inventory_errno
)
down_snapshot_release = down.index(
    "process_snapshot_release(&snapshot);", down_inventory_capture
)
require(
    down_invalid_peer < down_invalid_route_status < down_invalid_route_errno
    < down_invalid_peer_log < down_route_call < down_route_failure
    < down_route_errno < down_route_log < down_inventory_scan
    < down_inventory_snapshot_error < down_inventory_unknown
    < down_inventory_errno < down_inventory_capture < down_snapshot_release
    and "process_inventory_presence_errno" in vpn
    and '#include <process_inventory.h>' in callback_test
    and "test_down_route_and_inventory_errno_survive_teardown" in callback_test
    and "test_down_route_and_inventory_errno_survive_teardown();" in callback_test,
    "VPN down callback must preserve route and pre-release process-inventory errno",
)

append_failure_up = up.index("if (lease_status < 0)")
append_failure_return_up = up.index("return -1;", append_failure_up)
lease_release_up = up.index(
    "if (vpn_server_lease_lock_release(lock_fd) != 0) {",
    append_failure_return_up,
)
lease_release_capture_up = up.index(
    "saved_errno = vpn_server_callback_first_errno(saved_errno, errno);",
    lease_release_up,
)
lifecycle_release_up = up.index(
    "if (vpn_server_lifecycle_lock_release(lifecycle_fd) != 0) {",
    lease_release_capture_up,
)
lifecycle_release_capture_up = up.index(
    "saved_errno = vpn_server_callback_first_errno(saved_errno, errno);",
    lifecycle_release_up,
)
final_errno_guard_up = up.index(
    "if (cleanup_failed && saved_errno > 0)", lifecycle_release_capture_up
)
final_errno_restore_up = up.index(
    "rc_service_lifecycle_restore_errno(saved_errno);", final_errno_guard_up
)
final_return_up = up.index("return cleanup_failed ? -1 : 0;", final_errno_restore_up)
require(
    lease_release_up < lease_release_capture_up < lifecycle_release_up
    < lifecycle_release_capture_up < final_errno_guard_up
    < final_errno_restore_up < final_return_up
    and "test_callback_lock_release_errno_survives_cleanup" in callback_test
    and "test_callback_lock_release_errno_survives_cleanup();" in callback_test,
    "VPN up callback must preserve the first errno from lease/lifecycle lock release",
)
require("(void)vpn_server_lifecycle_lock_release" not in up,
        "VPN up callback must not discard lifecycle lock release results")
require("int release_status, release_errno;" in up,
        "VPN up callback must track lock release status and normalized errno")

peer_invalid = up.index("if (!vpn_server_lease_peer_name_valid(peer_name))")
peer_log = up.index("rejecting VPN up event without a peer name", peer_invalid)
peer_primary = up.index("saved_errno = EINVAL;", peer_log)
peer_unlock = up.index("release_status = vpn_server_lifecycle_lock_release(lifecycle_fd);", peer_primary)
peer_release_check = up.index("if (release_status != 0)", peer_unlock)
peer_release_errno = up.index("release_errno = errno > 0 ? errno : EIO;", peer_release_check)
peer_first_errno = up.index("saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);", peer_release_errno)
peer_release_log = up.index("cannot release VPN lifecycle lock after peer-name validation failure", peer_first_errno)
peer_restore = up.index("rc_service_lifecycle_restore_errno(saved_errno);", peer_release_log)
peer_return = up.index("return -1;", peer_restore)

malformed_log = up.index("rejecting malformed or non-roundtrippable VPN lease identity")
malformed_primary = up.index("saved_errno = EINVAL;", malformed_log)
malformed_unlock = up.index("release_status = vpn_server_lifecycle_lock_release(lifecycle_fd);", malformed_primary)
malformed_release_check = up.index("if (release_status != 0)", malformed_unlock)
malformed_release_errno = up.index("release_errno = errno > 0 ? errno : EIO;", malformed_release_check)
malformed_first_errno = up.index("saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);", malformed_release_errno)
malformed_release_log = up.index("cannot release VPN lifecycle lock after malformed lease identity", malformed_first_errno)
malformed_restore = up.index("rc_service_lifecycle_restore_errno(saved_errno);", malformed_release_log)
malformed_return = up.index("return -1;", malformed_restore)

snapshot_failure = up.index("if (vpn_server_read_callback_mode_snapshot(&i_vuse, &i_cast) != 0)")
snapshot_log = up.index("cannot read VPN callback mode", snapshot_failure)
snapshot_unlock = up.index("release_status = vpn_server_lifecycle_lock_release(lifecycle_fd);", snapshot_log)
snapshot_release_check = up.index("if (release_status != 0)", snapshot_unlock)
snapshot_release_errno = up.index("release_errno = errno > 0 ? errno : EIO;", snapshot_release_check)
snapshot_first_errno = up.index("saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);", snapshot_release_errno)
snapshot_release_log = up.index("cannot release VPN lifecycle lock after callback-mode snapshot failure", snapshot_first_errno)
snapshot_restore = up.index("rc_service_lifecycle_restore_errno(saved_errno);", snapshot_release_log)

lease_lock_failure = up.index("if (lock_fd < 0)")
lease_lock_log = up.index("cannot lock VPN lease inventory for connection", lease_lock_failure)
lease_unlock = up.index("release_status = vpn_server_lifecycle_lock_release(lifecycle_fd);", lease_lock_log)
lease_release_check = up.index("if (release_status != 0)", lease_unlock)
lease_release_errno = up.index("release_errno = errno > 0 ? errno : EIO;", lease_release_check)
lease_first_errno = up.index("saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);", lease_release_errno)
lease_release_log = up.index("cannot release VPN lifecycle lock after lease-lock acquisition failure", lease_first_errno)
lease_restore = up.index("rc_service_lifecycle_restore_errno(saved_errno);", lease_release_log)

firewall_failure = up.index("if (firewall_status != 0)")
firewall_lease_unlock = up.index("release_status = vpn_server_lease_lock_release(lock_fd);", firewall_failure)
firewall_lease_capture = up.index("saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);", firewall_lease_unlock)
firewall_lifecycle_unlock = up.index("release_status = vpn_server_lifecycle_lock_release(lifecycle_fd);", firewall_lease_capture)
firewall_lifecycle_capture = up.index("saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);", firewall_lifecycle_unlock)
firewall_restore = up.index("rc_service_lifecycle_restore_errno(saved_errno);", firewall_lifecycle_capture)

append_failure = up.index("if (lease_status < 0)")
append_lease_unlock = up.index("release_status = vpn_server_lease_lock_release(lock_fd);", append_failure)
append_lease_capture = up.index("saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);", append_lease_unlock)
append_lifecycle_unlock = up.index("release_status = vpn_server_lifecycle_lock_release(lifecycle_fd);", append_lease_capture)
append_lifecycle_capture = up.index("saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);", append_lifecycle_unlock)
append_final_log = up.index("cannot persist VPN lease record", append_lifecycle_capture)
append_restore = up.index("rc_service_lifecycle_restore_errno(saved_errno);", append_final_log)
append_return = up.index("return -1;", append_restore)

require(
    peer_log < peer_primary < peer_unlock < peer_release_check < peer_release_errno
    < peer_first_errno < peer_release_log < peer_restore < peer_return
    and malformed_log < malformed_primary < malformed_unlock < malformed_release_check
    < malformed_release_errno < malformed_first_errno < malformed_release_log
    < malformed_restore < malformed_return
    and snapshot_failure < snapshot_log < snapshot_unlock < snapshot_release_check
    < snapshot_release_errno < snapshot_first_errno < snapshot_release_log < snapshot_restore
    and lease_lock_failure < lease_lock_log < lease_unlock < lease_release_check
    < lease_release_errno < lease_first_errno < lease_release_log < lease_restore
    and firewall_failure < firewall_lease_unlock < firewall_lease_capture
    < firewall_lifecycle_unlock < firewall_lifecycle_capture < firewall_restore
    and append_failure < append_lease_unlock < append_lease_capture
    < append_lifecycle_unlock < append_lifecycle_capture
    < append_final_log < append_restore < append_return
    and "test_primary_callback_errno_survives_lifecycle_release_failure" in callback_test
    and "test_primary_callback_errno_survives_lifecycle_release_failure();" in callback_test,
    "VPN up callback must check every early/error-path lock release, log failures, and preserve the primary errno",
)

require('#include <process_inventory.h>' in vpn and
        '#include "process_presence_start_policy.h"' in vpn,
        "VPN server callbacks missing tri-state process inventory dependencies")
for callback, label in ((up, "VPN up bcrelay gate"), (down, "VPN down bcrelay gate")):
    require('process_inventory_scan("bcrelay", &snapshot)' in callback,
            f"{label}: missing complete process inventory scan")
    require("scan_error = snapshot.error;" in callback and
            "process_snapshot_release(&snapshot);" in callback and
            "process_presence_start_action_for_state(presence)" in callback,
            f"{label}: snapshot error/release/action order incomplete")
    ordered(callback, ["scan_error = snapshot.error;",
                       "if (presence != PROCESS_PRESENCE_RUNNING &&",
                       "scan_error = process_inventory_presence_errno(",
                       "saved_errno = vpn_server_callback_first_errno(",
                       "process_snapshot_release(&snapshot);",
                       "process_presence_start_action_for_state(presence)"],
            label)
    require("pids(svcs[0])" not in callback,
            f"{label}: lossy pids() gate remains")
require("PROCESS_PRESENCE_START_ABORT" in up and
        "PROCESS_PRESENCE_START_NOTIFY" in up and
        "PROCESS_PRESENCE_START_NEW" in up,
        "VPN up bcrelay start/stop tri-state branches incomplete")
require('#include "bridge_init_policy.h"' in vpn,
        "VPN callbacks missing the shared LAN bridge readiness policy")
new_relay_start = up.index(
    "else if (relay_action == PROCESS_PRESENCE_START_NEW && i_vuse == 0)"
)
relay_start_end = up.index("if (check_if_file_exist(script_name))", new_relay_start)
new_relay_branch = up[new_relay_start:relay_start_end]
new_relay_branch_compact = "".join(new_relay_branch.split())
readiness_check = new_relay_branch_compact.index(
    "bridge_readiness_status=lan_interface_readiness_status()"
)
readiness_gate = new_relay_branch_compact.index(
    "rc_lan_interface_bound_services_start_allowed(bridge_readiness_status)",
    readiness_check,
)
readiness_error = new_relay_branch_compact.index(
    "bridge_start_error=bridge_readiness_status>0?bridge_readiness_status:EIO;",
    readiness_gate,
)
for relay_call in (
    'eval("/usr/sbin/bcrelay","-d","-i",IFNAME_BR,"-o","ppp[1-5][0-9]","-n")',
    'eval("/usr/sbin/bcrelay","-d","-i","ppp[1-5][0-9]","-o",IFNAME_BR,"-n")',
):
    require(readiness_error < new_relay_branch_compact.index(relay_call),
            "bcrelay must not launch before br0 readiness is confirmed")
require("cleanup_failed = 1;" in new_relay_branch and
        "skipping bcrelay startup because br0 readiness is not confirmed" in new_relay_branch,
        "a blocked bcrelay start must be logged and propagated to the VPN up callback")
require('eval("/usr/sbin/bcrelay", "-d", "-i", IFNAME_BR, "-o", "ppp[1-5][0-9]", "-n")' in up,
        "VPN bcrelay bridge-to-client relay direction changed")
require('eval("/usr/sbin/bcrelay", "-d", "-i", "ppp[1-5][0-9]", "-o", IFNAME_BR, "-n")' in up,
        "VPN bcrelay client-to-bridge relay direction changed")
require("PROCESS_PRESENCE_START_ABORT" in down and
        "PROCESS_PRESENCE_START_NOTIFY" in down,
        "VPN down bcrelay UNKNOWN/stop branches incomplete")
require("cleanup_failed = 1;" in up and "cleanup_failed = 1;" in down,
        "VPN bcrelay failure must propagate to callback status")
ordered(up, ["if (relay_action == PROCESS_PRESENCE_START_ABORT)",
             "else if (relay_action == PROCESS_PRESENCE_START_NOTIFY)",
             "else if (relay_action == PROCESS_PRESENCE_START_NEW && i_vuse == 0)"],
        "VPN up bcrelay branch order")
ordered(down, ["if (relay_action == PROCESS_PRESENCE_START_ABORT)",
               "else if (relay_action == PROCESS_PRESENCE_START_NOTIFY)",
               "kill_services(svcs, 3, 1)"], "VPN down bcrelay branch order")
firewall=body(vpn, "static int\nvpns_firewall_permission(char *ifname, int add, int *changed)")
ordered(firewall, [
    "rc_service_lifecycle_restore_errno(EINVAL);",
    'argv[1] = "-C";',
    "errno = 0;",
    "status = _eval(argv, NULL, 0, NULL);",
    "if ((add && status == 0) || (!add && status == 1))",
    "if ((add && status != 1) || (!add && status != 0)) {",
    "command_errno = vpn_server_callback_command_failure_errno(status, errno);",
    "rc_service_lifecycle_restore_errno(command_errno);",
    "return status;",
    'argv[1] = add ? "-A" : "-D";',
    "errno = 0;",
    "status = _eval(argv, NULL, 0, NULL);",
    "if (status != 0) {",
    "command_errno = vpn_server_callback_command_failure_errno(status, errno);",
    "rc_service_lifecycle_restore_errno(command_errno);",
    "return status;"
], "VPN firewall command errno normalization")
cleanup_lease=body(vpn, "static int\nvpn_server_cleanup_lease_record(")
ordered(cleanup_lease, [
    "status = vpns_firewall_permission(ifname, 0, NULL);",
    "if (status != 0)",
    "saved_errno = vpn_server_callback_command_failure_errno(status, errno);",
    "logmessage(VPNS_LOG_NAME,",
    "errno = saved_errno;"
], "VPN lease cleanup firewall status normalization")
ordered(down, [
    "firewall_status = vpns_firewall_permission(argv[1], 0, NULL);",
    "if (firewall_status != 0) {",
    "saved_errno = vpn_server_callback_first_errno(",
    "vpn_server_callback_command_failure_errno(firewall_status, errno));",
    "cleanup_failed = 1;"
], "VPN down callback firewall failure errno retention")

ordered(up, [
    "errno = 0;",
    "ifconfig_status = _eval(ifconfig_argv, NULL, 0, NULL);",
    "if (ifconfig_status != 0) {",
    "command_errno = vpn_server_callback_command_failure_errno(",
    "saved_errno = vpn_server_callback_first_errno(",
    "route_status = vpns_route_to_remote_lan(peer_name, argv[1], NULL, 1);",
    "if (route_status != 0) {",
    "saved_errno = vpn_server_callback_first_errno(saved_errno, route_status);",
    "stop_status = kill_services(svcs, 3, 1);",
    "if (stop_status != 0) {",
    "saved_errno = vpn_server_callback_first_errno(",
    "bridge_start_error = bridge_readiness_status > 0 ?",
    "saved_errno = vpn_server_callback_first_errno(",
    "errno = 0;",
    'relay_status = eval("/usr/sbin/bcrelay", "-d", "-i", IFNAME_BR, "-o", "ppp[1-5][0-9]", "-n");',
    "command_errno = vpn_server_callback_command_failure_errno(",
    "saved_errno = vpn_server_callback_first_errno(",
    "errno = 0;",
    'relay_status = eval("/usr/sbin/bcrelay", "-d", "-i", "ppp[1-5][0-9]", "-o", IFNAME_BR, "-n");',
    "command_errno = vpn_server_callback_command_failure_errno(",
    "saved_errno = vpn_server_callback_first_errno(",
    "errno = 0;",
    "hook_status = _eval(hook_argv, NULL, 0, NULL);",
    "command_errno = vpn_server_callback_command_failure_errno(",
    "saved_errno = vpn_server_callback_first_errno(",
    "if (cleanup_failed && saved_errno > 0)",
    "rc_service_lifecycle_restore_errno(saved_errno);",
    "return cleanup_failed ? -1 : 0;"
], "VPN up callback first-error propagation for all post-lease operations")
require("test_up_callback_operation_errors_survive_cleanup" in callback_test and
        "test_up_callback_operation_errors_survive_cleanup();" in callback_test,
        "VPN up callback operation errno regression missing")
ordered(up,[
            "vpns_callback_lifecycle_enter(argv[1], &lifecycle_fd)",
            "vpn_server_lease_lock_acquire(VPN_SERVER_LEASE_LOCK_FILE)",
            "vpns_firewall_permission(argv[1], 1, &firewall_added)",
            "lease_status = append_vpns_lease_record(lease_record, (size_t)record_length);",
            "if (lease_status < 0)",
            "if (firewall_added &&",
            "vpns_route_to_remote_lan(peer_name, argv[1], NULL, 1)",
            "set_vpn_balancing(argv[1], 1)",
            "_eval(hook_argv, NULL, 0, NULL)",
            "vpn_server_lifecycle_lock_release(lifecycle_fd)"],"VPN up callback")
ordered(down, [
    "errno = 0;",
    "hook_status = _eval(hook_argv, NULL, 0, NULL);",
    "command_errno = vpn_server_callback_command_failure_errno(",
    "saved_errno = vpn_server_callback_first_errno(",
    "logmessage(VPNS_LOG_NAME, \"VPN down hook failed for peer %s (status=%d)\",",
    "cleanup_failed = 1;",
    "stop_status = kill_services(svcs, 3, 1);",
    "if (stop_status != 0) {",
    "saved_errno = vpn_server_callback_first_errno(",
    "logmessage(VPNS_LOG_NAME,",
    "cleanup_failed = 1;",
    "if (vpn_server_lifecycle_lock_release(lifecycle_fd) != 0)",
    "if (cleanup_failed) {",
    "rc_service_lifecycle_restore_errno(saved_errno);",
    "return -1;"
], "VPN down callback hook and relay-stop errno propagation")
require("test_down_callback_operation_errors_survive_cleanup" in callback_test and
        "test_down_callback_operation_errors_survive_cleanup();" in callback_test,
        "VPN down callback operation errno regression missing")
ordered(down,["vpns_callback_lifecycle_enter(argv[1], &lifecycle_fd)",
              "vpns_route_to_remote_lan(peer_name, argv[1], NULL, 0)",
              "vpn_server_lease_lock_acquire(VPN_SERVER_LEASE_LOCK_FILE)",
              "vpns_firewall_permission(argv[1], 0, NULL)",
              "if (route_status == 0 && firewall_status == 0)",
              "vpns_prune_lease_file",
              "else {",
              "lease_status = -1;",
              "preserving VPN lease row",
              "_eval(hook_argv, NULL, 0, NULL)",
              "vpn_server_lifecycle_lock_release(lifecycle_fd)"],"VPN down callback route/firewall retry retention")
require("ipcp_script(path_ipup, 0)" in pppd_ipcp and
        "ipcp_script(path_ipdown, 0)" in pppd_ipcp,
        "pppd callback scripts must remain asynchronous when taking lifecycle lock")
require("argv[6] = ipparam" in pppd_ipcp,"pppd ipparam ABI changed")
pppd_pidfile_policy=read("trunk/user/pppd/ppp-2.4.7/pppd/pppd_pidfile_policy.h")
pppd_base_pid_writer=body(pppd_main,"static void\ncreate_pidfile(pid)")
pppd_link_pid_writer=body(pppd_main,"void\ncreate_linkpidfile(pid)")
require('fatal("Failed to create identity-bound pid file' in pppd_base_pid_writer and
        "error(" not in pppd_base_pid_writer,
        "pppd must exit rather than continue without a process-identity PID file")
require('fatal("Failed to create identity-bound link pid file' in pppd_link_pid_writer and
        "error(" not in pppd_link_pid_writer,
        "pppd must exit rather than continue without a link-identity PID file")
require('script_setenv("PPPD_PID", numbuf, 1)' in pppd_main and
        "create_pidfile(getpid())" in pppd_main and
        "_PATH_VARRUN, ifname" in pppd_main and
        "write_pidfile_record(pidfilename, (pid_t)pid)" in pppd_main and
        "pppd_pidfile_parse_start_time" in pppd_pidfile_policy,
        "pppd parent/start-time pidfile identity source changed")
require("expect_invalid" in callback_test and
        "vpn_server_callback_pids_match" in callback_test,
        "callback regression lacks parser/session coverage")

# VPN-client PPP callbacks must be fenced before route, DNS or NVRAM effects.
for token in ("vpn_client_callback_interface_is_valid",
              "vpn_client_callback_session_matches",
              "VPN_CLIENT_CALLBACK_MAX_PPP_UNITS"):
    require(token in client_callback_policy,
            f"VPN client callback policy missing {token}")
for token in ("ppp_callback_parse_index", "vpn_server_callback_pid_parse",
              "vpn_server_callback_pids_match"):
    require(token in client_callback_policy,
            f"VPN client callback identity invariant missing {token}")
for token in ("ppp0", "ppp255", "ppp00", "ppp256",
              "VPN client PPP callback identity policy: PASS"):
    require(token in client_callback_test,
            f"VPN client callback regression missing {token}")
client_session=body(vpn_client,
    "static int\nvpn_client_callback_session_is_current(const char *ifname)")
ordered(client_session, [
    "vpn_client_callback_interface_is_valid(ifname)",
    'safe_getenv("PPPD_PID")',
    "getppid()",
    '"/var/run/%s.pid"',
    'process_pidfile_read_identity(pidfile, "pppd", &identity)',
    "vpn_client_callback_session_matches("
], "VPN client callback parent and pidfile authentication")
client_enter=body(vpn_client,
    "static int\nvpn_client_callback_lifecycle_enter(const char *ifname, int *lifecycle_fd)")
ordered(client_enter, [
    "vpn_server_lifecycle_lock_acquire()",
    "vpn_client_callback_session_is_current(ifname)",
    "vpn_server_lifecycle_lock_release(fd)"
], "VPN client callback lifecycle gate")
ordered(client_enter, [
    "current = vpn_client_callback_session_is_current(ifname);",
    "if (current != 1) {",
    "saved_errno = errno > 0 ? errno : EIO;",
    "if (vpn_server_lifecycle_lock_release(fd) != 0) {",
    "release_errno = errno > 0 ? errno : EIO;",
    "logmessage(VPNC_LOG_NAME,",
    "errno = rc_service_callback_gate_release_errno(",
    "return -1;"
], "VPN client callback identity rejection and lock-release errno precedence")
require('#include "vpn_client_callback_policy.h"' in vpn_client and
        '#include <process_pidfile.h>' in vpn_client,
        "VPN client callback implementation missing identity dependencies")
for signature,label,side_effect in (
    ("ipup_vpnc_main(int argc, char **argv)", "up",
     'vpn_client_nvram_set_temp_status(\n\t\tNULL, "vpnc_state_t", "1")'),
    ("ipdown_vpnc_main(int argc, char **argv)", "down",
     'vpn_client_nvram_set_temp_status(\n\t\t\tNULL, "vpnc_state_t", "0")')
):
    callback=body(vpn_client,signature)
    gate_failure = callback.index("if (callback_state <= 0)")
    auth_errno_capture = callback.index(
        "int callback_errno = errno > 0 ? errno : EIO;", gate_failure
    )
    auth_log = callback.index("cannot authenticate VPN client "+label+" callback",
                              auth_errno_capture)
    auth_restore = callback.index(
        "rc_service_lifecycle_restore_errno(callback_errno);", auth_log
    )
    auth_return = callback.index(
        "return callback_state == 0 ? 0 : -1;", auth_restore
    )
    require(
        gate_failure < auth_errno_capture < auth_log < auth_restore < auth_return,
        "VPN client "+label+" callback must restore identity errno after diagnostics",
    )
    ordered(callback, [
        "if (argc < 2 || !argv || !argv[1] || !ifname",
        "vpn_client_callback_lifecycle_enter(\n\t\targv[1], &lifecycle_fd)",
        "umask(0000)",
        side_effect,
        "vpn_server_lifecycle_lock_release(lifecycle_fd)",
        "return status;"
    ], "VPN client "+label+" callback fencing")
    require("ignoring stale VPN client "+label+" callback" in callback,
            "VPN client "+label+" callback must ignore stale sessions")
client_stop=body(vpn_client,"static int\nstop_vpn_client_locked(void)")
ordered(client_stop, [
    "stop_vpn_client_ppp(0)",
    "route_cleanup_status = vpn_client_route_lease_replay_saved();",
    "restore_dns_from_vpnc()",
    "if (route_cleanup_status == 0) {",
    'vpn_client_nvram_set_temp_status(\n\t\t\tNULL, "vpnc_state_t", "0")',
    'ppp_callback_link_remove_from_directory(\n\t\t    "/tmp/ppp", "/sbin/rc", VPNC_PPP_UP_SCRIPT)',
    'ppp_callback_link_remove_from_directory(\n\t\t    "/tmp/ppp", "/sbin/rc", VPNC_PPP_DW_SCRIPT)',
    "return cleanup_status;"
], "VPN client stop replays exact route lease before clearing state and removing callback links")
ppp_callback_policy=read("trunk/user/rc/src/ppp_callback_link_policy.h")
ppp_callback_test=read("trunk/user/rc/src/tests/ppp_callback_link_policy.c")
require('#include "ppp_callback_link_policy.h"' in vpn_client and
        '#include "ppp_callback_link_policy.h"' in vpn,
        "VPN stop paths must use the checked PPP callback-link policy")
for token in ("ppp_callback_link_remove_from_directory_with",
              "ppp_callback_link_remove_from_directory",
              "directory_stat.st_uid != ops->geteuid_fn()",
              "directory[directory_length - 1] == '/'",
              "ppp_callback_link_state_with(target, path, ops)"):
    require(token in ppp_callback_policy,
            f"PPP callback-link cleanup policy missing {token}")
for token in ("test_checked_remove_rejects_unsafe_directory",
              "test_checked_remove_rejects_directory_symlink",
              "test_checked_remove_rejects_non_child_path",
              "test_checked_remove_preserves_unlink_errno_and_object",
              "test_checked_remove_treats_missing_directory_as_clean"):
    require(token in ppp_callback_test and token + "();" in ppp_callback_test,
            f"PPP callback-link cleanup regression missing {token}")
client_restart=body(vpn_client,"static int\nrestart_vpn_client_locked(void)")
require("restore_dns_from_vpnc()" not in client_restart,
        "VPN client restart must not repeat the DNS restoration already performed by stop")


# OpenVPN callbacks run after privilege drop and must serialize against the
# root RC lease clear on the same inode, with a PID fence checked after lock.
openvpn=read("trunk/user/rc/src/vpn_openvpn.c")
openvpn_stop_policy=read("trunk/user/rc/src/openvpn_process_stop_policy.h")
openvpn_stop_test=read("trunk/user/rc/src/tests/openvpn_process_stop_policy.c")
openvpn_presence_policy=read("trunk/user/rc/src/openvpn_interface_presence_policy.h")
openvpn_presence_test=read("trunk/user/rc/src/tests/openvpn_interface_presence_policy.c")
require('#include "openvpn_process_stop_policy.h"' in openvpn,
        "OpenVPN process stop policy header is not integrated")
pid_identity=body(openvpn,"static enum process_presence\nopenvpn_read_process_identity")
ordered(pid_identity,["open(pidfile, O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK)",
    "fstat(fd, &before)","openvpn_process_stop_parse_pid(pid_text, used, &pid)",
    'process_inventory_scan("openvpn", &snapshot)',
    "snapshot.items[i].pid != pid","process_identity_validate(\"openvpn\", identity)"],
    "numeric OpenVPN PID mapping")
for token in ("before.st_uid != (uid_t)0","before.st_nlink != 1",
              "(before.st_mode & 022) != 0","before.st_size != after.st_size"):
    require(token in pid_identity,f"OpenVPN numeric PID file validation missing {token}")
require('#include "rc_io_retry_policy.h"' in openvpn,
        "OpenVPN PID readers must use shared bounded EINTR policy")
require("#define RC_IO_MAX_EINTR_RETRIES 8U" in retry_policy and
        "test_eintr_budget_is_bounded" in retry_policy_test,
        "shared bounded EINTR policy regression missing")
require("rc_io_retry_on_eintr(errno, &read_interruptions)" in pid_identity and
        "rc_io_retry_progress(&read_interruptions)" in pid_identity,
        "OpenVPN process identity PID-file read must bound EINTR and reset only on progress")
signal_identity=body(openvpn,"static int\nopenvpn_signal_process_identity")
ordered(signal_identity,["process_identity_validate(\"openvpn\", identity)",
    "kill(identity->pid, signal_number)"],"OpenVPN identity-bound signal")
stop_process=body(openvpn,"static int\nopenvpn_stop_pidfile_process")
ordered(stop_process,["openvpn_read_process_identity(pidfile, &identity)",
    "openvpn_signal_process_identity(&identity, SIGTERM)",
    "openvpn_wait_process_stopped(&identity)",
    "openvpn_signal_process_identity(&identity, SIGKILL)",
    "openvpn_wait_process_stopped(&identity)"],"OpenVPN bounded stop escalation")
require("ETIMEDOUT" in openvpn and "process_identity_validate(\"openvpn\", identity)" in openvpn,
        "OpenVPN stop must wait for a verified process exit")
require('#include "openvpn_interface_presence_policy.h"' in openvpn,
        "OpenVPN TUN/TAP presence policy header missing from production source")
for token in ("ifindex > 0","ifindex == 0","probe_errno == ENODEV || probe_errno == ENXIO"):
    require(token in openvpn_presence_policy, "OpenVPN presence policy tri-state mapping missing")
for token in ("test_existing_interface_stays_present","test_enodev_and_enxio_are_confirmed_absence",
              "test_permission_and_io_errors_fail_closed","test_zero_index_and_errno_less_failure_are_unknown",
              "test_missing_output_is_rejected"):
    require(token in openvpn_presence_test and token+"();" in openvpn_presence_test,
            "OpenVPN interface presence regression missing "+token)
presence_reader=body(openvpn,"static int\nopenvpn_interface_presence_read")
ordered(presence_reader,[
    "get_interface_index(ifname)",
    "probe_errno = errno;",
    "openvpn_interface_presence_status(ifindex, probe_errno, present)",
    "if (status != 0)",
    "errno = status;",
    "return status;",
], "OpenVPN checked interface-index reader")
tap_start=body(openvpn,"static int\nopenvpn_tapif_start")
tun_start=body(openvpn,"static int\nopenvpn_tunif_start")
tap_detach=body(openvpn,"static int\nopenvpn_tapif_detach_from_bridge")
ordered(tap_detach,[
    "openvpn_interface_presence_read(ifname, &present)",
    "if (probe_status != 0)", "return probe_status;", "if (!present)", "return 0;",
    "br_add_del_if(IFNAME_BR, ifname, 0)"
], "OpenVPN failed-start rollback detaches only owned membership")
tap_stop=body(openvpn,"static int\nopenvpn_tapif_stop")
tun_stop=body(openvpn,"static int\nopenvpn_tunif_stop")
ordered(tap_start,[
    "openvpn_interface_presence_read(ifname, &present)",
    "if (probe_status != 0)", "return probe_status;", "if (!present)",
    'doSystem("%s %s --dev %s", OPENVPN_EXE, "--mktun", ifname)',
    "if (status != 0)", "created = 1;", "*interface_created = created;",
    "if (insert_to_bridge)",
    "br_add_del_if_tracked(IFNAME_BR, ifname, 1,",
    "bridge_membership_created)",
    "if (status != 0)", "return status;",
    'doSystem("ifconfig %s %s %s", ifname, "0.0.0.0", "promisc up")',
    "if (status != 0)", "return status;", "set_vpn_balancing(ifname, is_server)",
], "OpenVPN TAP start requires confirmed absence before creating")
ordered(tun_start,[
    "openvpn_interface_presence_read(ifname, &present)",
    "if (probe_status != 0)", "return probe_status;", "if (!present)",
    'doSystem("%s %s --dev %s", OPENVPN_EXE, "--mktun", ifname)',
    "if (status != 0)", "created = 1;", "*interface_created = created;",
    "set_vpn_balancing(ifname, is_server)",
], "OpenVPN TUN start requires confirmed absence before creating")
for command_body, expected_count, label in (
    (tap_start, 2, "TAP start"),
    (tun_start, 1, "TUN start"),
    (tap_stop, 1, "TAP stop"),
    (tun_stop, 1, "TUN stop"),
):
    compact = "".join(command_body.split())
    require(compact.count("errno=0;") == expected_count and
            compact.count("command_errno=errno;") == expected_count and
            compact.count("openvpn_command_wait_status(status,command_errno)") == expected_count,
            f"OpenVPN {label} must normalize every raw system wait status")

require("is_interface_exist(" not in tap_start and "is_interface_exist(" not in tun_start,
        "OpenVPN startup must not collapse unknown interface state into absence")

ordered(tap_stop,[
    "openvpn_interface_presence_read(ifname, &present)",
    "if (probe_status != 0)", "return probe_status;", "if (!present)", "return 0;",
    "ifconfig(ifname, 0, NULL, NULL)", "if (status != 0)", "return status;",
    "br_add_del_if(IFNAME_BR, ifname, 0)",
    'doSystem("%s %s --dev %s", OPENVPN_EXE, "--rmtun", ifname)',
], "OpenVPN TAP stop skips only confirmed absence and checks removal")
ordered(tun_stop,[
    "openvpn_interface_presence_read(ifname, &present)",
    "if (probe_status != 0)", "return probe_status;", "if (!present)", "return 0;",
    "ifconfig(ifname, 0, NULL, NULL)", "if (status != 0)", "return status;",
    'doSystem("%s %s --dev %s", OPENVPN_EXE, "--rmtun", ifname)',
], "OpenVPN TUN stop skips only confirmed absence and checks removal")
require("is_interface_exist(" not in tap_stop and "is_interface_exist(" not in tun_stop,
        "OpenVPN stop must not report success for unknown interface state")
vpn_server_start = body(vpn, "static int\nstart_vpn_server_locked(void)")
ordered(vpn_server_start, [
    "openvpn_server_start_preflight()",
    "if (openvpn_preflight_status > 0)",
    "clear_vpns_lease_file()",
    "errno = 0;",
    "openvpn_start_status = start_openvpn_server();",
    "openvpn_start_errno = errno;",
    "vpn_server_openvpn_start_status_normalize(",
    "if (openvpn_start_status != 0)",
    "errno = saved_errno;",
    "return openvpn_start_status;",
], "OpenVPN server preflight and startup status normalization")
require("vpn_server_openvpn_start_status_normalize" in restart_policy and
        "test_openvpn_legacy_positive_start_failure_is_normalized" in restart_policy_test,
        "OpenVPN boot-start legacy failure normalization regression missing")
for signature,label in (("int\nstart_openvpn_server(void)","server"),
                         ("int\nstart_openvpn_client(void)","client")):
    start_fn=body(openvpn,signature)
    require("interface_status = openvpn_tunif_start(" in start_fn and
            "interface_status = openvpn_tapif_start(" in start_fn and
            "&interface_created" in start_fn and
            "&bridge_membership_created" in start_fn and
            "if (interface_status != 0)" in start_fn and
            start_fn.index("openvpn_script_link_ensure(") <
            start_fn.index("openvpn_tunif_start(") <
            start_fn.index("if (interface_status != 0)") <
            start_fn.index("launcher_status = _eval(openvpn_argv"),
            f"OpenVPN {label} startup must validate callback and report interface ownership before launch")
    ordered(start_fn, [
        "launcher_status = _eval(openvpn_argv, NULL, 0, NULL)",
        "detached_daemon_start_postcondition_with_ops(",
        "if (launch_status != 0)",
        "openvpn_start_rollback_failed(",
        "return 0;",
    ], f"OpenVPN {label} detached daemon identity postcondition and rollback")

rollback_fn=body(openvpn,"static int\nopenvpn_start_rollback_failed")
ordered(rollback_fn, [
    "openvpn_start_rollback_reconcile_with_ops(",
    "daemon_launch_attempted",
    "openvpn_start_rollback_cleanup_owned(process_state,",
    "openvpn_tunif_stop(ifname)",
    "openvpn_tapif_stop(ifname)",
    "openvpn_start_rollback_cleanup_bridge_membership(",
    "openvpn_tapif_detach_from_bridge(ifname)",
    "openvpn_script_link_remove_created(script_path,",
    "if (process_state != PROCESS_PRESENCE_ABSENT)",
    "retaining interface and callback link",
], "OpenVPN failed-start cleanup is identity-safe and ownership-gated")
for signature,label in (("int\nopenvpn_tapif_stop","TAP"),("int\nopenvpn_tunif_stop","TUN")):
    iface_stop=body(openvpn,signature)
    require("ifconfig(ifname, 0, NULL, NULL)" in iface_stop and
            'doSystem("%s %s --dev %s", OPENVPN_EXE, "--rmtun", ifname)' in iface_stop,
            f"OpenVPN {label} teardown must check interface-down and device-removal status")
server_openvpn_stop=body(openvpn,"int\nstop_openvpn_server(void)")
client_openvpn_stop=body(openvpn,"int\nstop_openvpn_client(void)")
ordered(server_openvpn_stop,["openvpn_stop_pidfile_process(SERVER_PID_FILE)",
    "openvpn_tapif_stop(IFNAME_SERVER_TAP)","openvpn_tunif_stop(IFNAME_SERVER_TUN)",
    "config_file_unlink_staged(vpns_scr)"],"OpenVPN server checked stop")
ordered(client_openvpn_stop,["openvpn_stop_pidfile_process(CLIENT_PID_FILE)",
    "openvpn_tapif_stop(IFNAME_CLIENT_TAP)","openvpn_tunif_stop(IFNAME_CLIENT_TUN)",
    "config_file_unlink_staged(vpnc_scr)"],"OpenVPN client checked stop")
require("openvpn_process_stop_parse_pid" in openvpn_stop_policy and
        "openvpn_process_stop_result" in openvpn_stop_policy and
        "openvpn_process_stop_missing_pidfile_presence" in openvpn_stop_policy and
        "inventory_presence == PROCESS_PRESENCE_ABSENT" in openvpn_stop_policy and
        "inventory_presence == PROCESS_PRESENCE_RUNNING" in openvpn_stop_policy and
        "errno = EAGAIN;" in openvpn_stop_policy,
        "OpenVPN stop policy must keep numeric parsing and fail-closed PID-file authority contract")
require('expect_pid("4242\\n", 5, (pid_t)4242)' in openvpn_stop_test and
        "PROCESS_PRESENCE_UNKNOWN" in openvpn_stop_test and
        "ETIMEDOUT" not in openvpn_stop_test,
        "OpenVPN stop policy regression missing numeric/UNKNOWN cases")
require("openvpn_process_stop_result(PROCESS_PRESENCE_RUNNING, 0) == -1" in openvpn_stop_test,
        "OpenVPN RUNNING state must not satisfy stop postcondition")
require("openvpn_process_stop_missing_pidfile_presence" in openvpn_stop_test and
        "PROCESS_PRESENCE_ABSENT, 0" in openvpn_stop_test and
        "PROCESS_PRESENCE_RUNNING, 0" in openvpn_stop_test and
        "PROCESS_PRESENCE_UNKNOWN, EACCES" in openvpn_stop_test,
        "OpenVPN missing PID-file authority regression must distinguish complete absence from RUNNING/UNKNOWN")

xy_workflow=read(".github/workflows/xy-c1-firmware-validation.yml")
for path in ("trunk/user/rc/src/l2tp_config_file.h",
             "trunk/user/rc/src/tests/l2tp_config_file.c",
             "trunk/user/rc/src/vpn_openvpn.c",
             "trunk/user/rc/src/openvpn_client_secret_file.h",
             "trunk/user/rc/src/openvpn_script_link.h",
             "trunk/user/rc/src/openvpn_start_rollback_policy.h",
             "trunk/user/openvpn/openvpn-cert.sh",
             "trunk/user/rc/src/openvpn_process_stop_policy.h",
             "trunk/user/rc/src/openvpn_interface_presence_policy.h",
             "trunk/user/rc/src/tests/openvpn_interface_presence_policy.c"):
    require(xy_workflow.count('      - "{}"'.format(path)) == 1,
            f"XY-C1 firmware workflow must rebuild OpenVPN source dependency: {path}")
vpn_server_stop=body(vpn,"static int\nstop_vpn_server_locked(void)")
require("if (stop_openvpn_server() != 0)" in vpn_server_stop and
        vpn_server_stop.index("if (stop_openvpn_server() != 0)") < vpn_server_stop.index("vpn_server_set_l2tp_server_marker(0)") and
        vpn_server_stop.index("if (stop_openvpn_server() != 0)") < vpn_server_stop.index('ppp_callback_link_remove_from_directory(\n\t\t    "/tmp/ppp", "/sbin/rc", VPNS_PPP_UP_SCRIPT)'),
        "VPN server cleanup must wait for OpenVPN stop")
vpn_client_stop=body(vpn_client,"static int\nstop_vpn_client_locked(void)")
require("stop_status = stop_openvpn_client();" in vpn_client_stop and
        "if (stop_status != 0)" in vpn_client_stop and
        vpn_client_stop.index("if (stop_status != 0)") <
        vpn_client_stop.index("route_cleanup_status = vpn_client_route_lease_replay_saved();"),
        "VPN client cleanup must wait for OpenVPN stop before route-lease replay")
ordered(vpn_client_stop, [
    "stop_status = stop_vpn_client_ppp(0)",
    "route_cleanup_status = vpn_client_route_lease_replay_saved();",
    "route_status = restore_dns_from_vpnc();",
    "if (route_cleanup_status == 0) {",
    'vpn_client_nvram_set_temp_status(\n\t\t\tNULL, "l2tp_cli_t", "0")',
    "cleanup_status = route_status_accumulate(cleanup_status, route_status);",
    'vpn_client_nvram_set_temp_status(\n\t\t\tNULL, "vpnc_state_t", "0")',
    "cleanup_status = route_status_accumulate(cleanup_status, route_status);",
    'ppp_callback_link_remove_from_directory(\n\t\t    "/tmp/ppp", "/sbin/rc", VPNC_PPP_UP_SCRIPT)',
    'ppp_callback_link_remove_from_directory(\n\t\t    "/tmp/ppp", "/sbin/rc", VPNC_PPP_DW_SCRIPT)',
    "return cleanup_status;"
], "VPN client route-lease replay and guarded NVRAM cleanup")
require("nvram_set_int_temp(" not in vpn_client,
        "VPN client must not retain unchecked temporary NVRAM setters")

require('#include "vpn_server_lease_lock.h"' in openvpn,
        "OpenVPN callbacks do not include the shared lease lock")
parent_fence=body(openvpn,"static int\nopenvpn_server_lease_parent_is_current(void)")
ordered(parent_fence,["parent_pid = getppid()",
    "open(SERVER_PID_FILE, O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC)",
    "fstat(fd, &st)","S_ISREG(st.st_mode)",
    "read(fd, pid_text, sizeof(pid_text))","openvpn_server_lease_pid_matches"],
    "OpenVPN callback daemon identity fence")
for token in ("st.st_uid != (uid_t)0","st.st_nlink != 1","(st.st_mode & 022) != 0"):
    require(token in parent_fence,f"OpenVPN PID marker trust validation missing {token}")
require("rc_io_retry_on_eintr(errno, &interruptions)" in parent_fence,
        "OpenVPN callback PID marker read must bound consecutive EINTR")
lease_update=body(openvpn,"static int\nopenvpn_server_lease_update(")
ordered(lease_update,["vpn_server_lease_lock_acquire(VPN_SERVER_LEASE_LOCK_FILE)",
    "openvpn_server_lease_parent_is_current()",
    "open(path, O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC)",
    "fstat(source_fd, &source_stat)","openvpn_server_lease_copy(" ,
    "openvpn_config_file_publish(" ,
    "vpn_server_lease_lock_release(lock_fd)"],"OpenVPN shared-lock lease publication")
require("stale_callback = 1" in lease_update and "return stale_callback ? -2 : -1" in lease_update,
        "OpenVPN lease update must distinguish late callbacks from I/O errors")
for signature,label in (("static void\non_server_client_connect(int is_tun)","connect"),
                        ("static void\non_server_client_disconnect(int is_tun)","disconnect")):
    callback=body(openvpn,signature)
    ordered(callback,["lease_status = openvpn_server_lease_update(",
        "if (lease_status == -2)","check_if_file_exist(script_name)",
        "_eval(hook_argv, NULL, 0, NULL)"],f"OpenVPN {label} stale callback hook gate")
lease_update_compact = "".join(lease_update.split())
require("openvpn_server_lease_callback_values_valid(ifname,peer_addr_l,peer_addr_r,common_name,is_add)" in
        lease_update_compact,
        "OpenVPN lease publication must use the shared strict callback identity validator")
for token in ("openvpn_server_lease_field_token_valid",
              "openvpn_server_lease_peer_name_span_valid",
              "openvpn_server_lease_peer_name_valid",
              "openvpn_server_lease_callback_values_valid",
              "ch <= 0x20 || ch == 0x7f",
              "peer_name[0] == ' ' || peer_name[length - 1] == ' '"):
    require(token in openvpn_server_lease_policy,
            "OpenVPN/PPP shared peer identity policy missing " + token)
require("test_openvpn_peer_name_validation" in openvpn_server_lease_test and
        "test_openvpn_server_lease_parser_rejects_noncanonical_identity" in openvpn_server_lease_test and
        "test_openvpn_server_lease_copy_rejects_invalid_peer_before_publish" in openvpn_server_lease_test,
        "OpenVPN server lease regression must cover identity validation and fail-closed parsing")
for signature,label in (("static void\non_server_client_connect(int is_tun)","connect"),
                        ("static void\non_server_client_disconnect(int is_tun)","disconnect")):
    callback=body(openvpn,signature)
    callback_compact = "".join(callback.split())
    require("if (strlen(dev_ifname) == 0 && is_tun >= 0)" in callback,
            f"OpenVPN {label} callback must not invent a device after a mode read failure")
    require("openvpn_server_lease_callback_values_valid(dev_ifname,peer_addr_l,peer_addr_r,common_name," +
            ("1" if label == "connect" else "0") + ")" in callback_compact and
            callback.index("openvpn_server_lease_callback_values_valid") <
            callback.index('logmessage(SERVER_LOG_NAME, "peer %s'),
            f"OpenVPN {label} callback must reject malformed identities before logging or hooks")
    ordered(callback,["lease_status = openvpn_server_lease_update(",
        "if (lease_status == -2)","check_if_file_exist(script_name)",
        "_eval(hook_argv, NULL, 0, NULL)"],f"OpenVPN {label} stale callback hook gate")
server_entry=body(openvpn,"int\novpn_server_script_main(int argc, char **argv)")
require('nvram_get_checked("vpns_ov_mode", &mode_value)' in server_entry and
        "vpn_server_config_int_status(" in server_entry and
        'nvram_get_int("vpns_ov_mode")' not in server_entry,
        "OpenVPN server callback mode fallback must use checked NVRAM reads")
ordered(server_entry,[
    'char *dev_ifname = safe_getenv("dev");',
    'if ((strcmp(script_type, "client-connect") == 0 ||',
    'api_result = nvram_get_checked("vpns_ov_mode", &mode_value);',
    "if (mode_status != 0)",
    "on_server_client_connect(i_mode_tun)",
    "on_server_client_disconnect(i_mode_tun)"
],"OpenVPN server callback device fallback and mandatory event dispatch")
ovpn_clear=body(openvpn,"static int\nopenvpn_server_lease_clear(void)")
ordered(ovpn_clear,["vpn_server_lease_lock_acquire(VPN_SERVER_LEASE_LOCK_FILE)",
    "config_file_unlink_staged(SERVER_PID_FILE)","config_file_unlink_staged(VPN_SERVER_LEASE_FILE)",
    "vpn_server_lease_lock_release(lock_fd)"],"OpenVPN restart lease clear")
ovpn_restart=body(openvpn,"int\nrestart_openvpn_server(void)")
require('#include "vpn_server_restart_policy.h"' in openvpn,
        "OpenVPN restart status policy is not integrated")
ordered(ovpn_restart,["vpn_openvpn_server_restart_run(stop_openvpn_server,",
    "openvpn_server_lease_clear","start_openvpn_server)",
    "if (restart_status != 0)","return restart_status"],
    "OpenVPN restart fail-closed stop/fence/start and result")
reapply_locked=body(vpn,"static int\nreapply_vpn_server_locked(void)")
reapply=body(vpn,"int\nreapply_vpn_server(void)")
require("return restart_openvpn_server();" in reapply_locked and
        "return gen_vpns_pppd_options(i_type);" in reapply_locked,
        "VPN reapply must return OpenVPN and PPP configuration failures")
ordered(reapply,["vpn_server_lifecycle_lock_acquire()",
    "result = reapply_vpn_server_locked()",
    "vpn_server_lifecycle_lock_release(lock_fd)","return result"],
    "VPN reapply lifecycle result propagation")
require("int reapply_vpn_server(void);" in rc_header and
        "int restart_openvpn_server(void);" in rc_header,
        "VPN reapply/OpenVPN restart declarations must expose status")
require(rc.count("action_result = rc_notify_merge_action_result(action_result, reapply_vpn_server());") == 2,
        "WINS and VPN reapply notifications must merge the reapply status")

for path in ("trunk/user/rc/src/l2tp_config_file.h",
             "trunk/user/rc/src/tests/l2tp_config_file.c"):
    push_paths, pull_request_section = workflow.split("  pull_request:", 1)
    pull_paths = pull_request_section.split("  workflow_dispatch:", 1)[0]
    require(push_paths.count(path) == 1 and pull_paths.count(path) == 1,
            f"VPN workflow must watch rp-L2TP config dependency exactly once: {path}")
require("l2tp-config-file" in workflow and
        "tests/l2tp_config_file.c" in workflow,
        "VPN workflow does not compile and run rp-L2TP config regression")
for path in ("trunk/user/rc/src/vpn_server_route_acl_policy.h",
             "trunk/user/rc/src/tests/vpn_server_route_acl_policy.c"):
    push_paths, pull_request_section = workflow.split("  pull_request:", 1)
    pull_paths = pull_request_section.split("  workflow_dispatch:", 1)[0]
    require(push_paths.count("      - '" + path + "'") == 1 and
            pull_paths.count("      - '" + path + "'") == 1,
            f"VPN route-ACL peer regression workflow path missing or duplicated: {path}")
require("vpn-server-route-acl-policy" in workflow and
        "tests/vpn_server_route_acl_policy.c" in workflow,
        "VPN route-ACL peer-name regression is not compiled by the VPN workflow")



route_snapshot=body(vpn,"vpn_server_read_route_acl_snapshot(struct vpn_server_route_acl_snapshot *snapshot)")
route_callback=body(vpn,"vpns_route_to_remote_lan(const char *cname, char *ifname, char *gw, int add)")
ordered(route_snapshot,[
    "nvram_transaction_begin(&transaction)",
    '"vpns_num_x"',
    '"lan_ipaddr"',
    '"lan_netmask"',
    '"vpns_user_x%d"',
    '"vpns_rnet_x%d"',
    '"vpns_rmsk_x%d"',
    "vpn_server_route_netmask_status(remote_mask)",
    "nvram_transaction_end(&transaction)"
],"VPN remote-LAN ACL transactional snapshot")
require("vpn_server_transaction_copy_text" in route_snapshot and
        "vpn_server_pool_validate_lan" in route_snapshot and
        "vpn_server_pool_parse_ipv4" in route_snapshot,
        "VPN remote-LAN ACL snapshot must use copied checked NVRAM and validated LAN/subnet addresses")
ordered(route_callback,[
    "vpn_server_read_route_acl_snapshot(&snapshot)",
    "for (i = 0; i < snapshot.entry_count; ++i)",
    "strcmp(snapshot.entries[i].username, cname)",
    "is_same_subnet2(",
    "route_add(ifname, 0",
],"VPN remote-LAN routes must use one completed ACL snapshot before mutation")
require("nvram_safe_get" not in route_callback and
        "nvram_get_int" not in route_callback and
        "nvram_safe_get" not in route_snapshot and
        "nvram_get_int" not in route_snapshot,
        "VPN remote-LAN route handling must not use unchecked NVRAM compatibility getters")
require("vpn_server_route_netmask_status" in config_policy and
        "test_route_netmask_validation" in config_policy_test,
        "VPN remote-LAN ACL mask validation needs unit regression")
require("#define VPN_SERVER_ACL_CREDENTIAL_MAX VPN_SERVER_ROUTE_ACL_USERNAME_MAX" in vpn and
        "vpn_server_route_acl_peer_lookup_status(const char *peer_name)" in route_acl_policy and
        "vpn_server_route_acl_peer_lookup_status(cname)" in vpn and
        "VPN_SERVER_ROUTE_ACL_USERNAME_MAX 32" in route_acl_policy and
        "test_route_acl_peer_lookup_bounds" in route_acl_policy_test and
        "test_route_acl_peer_lookup_rejects_empty_identity" in route_acl_policy_test,
        "VPN route-ACL peer-name bound and long-peer no-match regression missing")
require("peer_lookup_status == 0" in route_callback and
        "if (peer_lookup_status == 0)\n\t\treturn 0;" in route_callback and
        route_callback.index("peer_lookup_status == 0") <
        route_callback.index("vpn_server_read_route_acl_snapshot(&snapshot)"),
        "valid peer names that exceed the ACL field must skip impossible route lookups without failing VPN callbacks")

shared_dependency_reader=body(vpn,"vpn_server_read_shared_xl2tpd_dependencies(int *wan_l2tp_enabled,")
shared_restore=body_definition(vpn,"restore_shared_xl2tpd_locked(const char *phase, int allow_server_listener)")
ordered(shared_dependency_reader,[
    "nvram_transaction_begin(&transaction)",
    '"l2tp_wan_t"',
    '"l2tp_cli_t"',
    "vpn_server_config_int_status",
    "nvram_transaction_end(&transaction)"
],"VPN shared xl2tpd dependency snapshot")
ordered(shared_restore,[
    "if (!xl2tpd_stop_attempted_vpns)",
    "vpn_server_read_shared_xl2tpd_dependencies(",
    "vpn_server_restart_should_attempt_restore_shared_xl2tpd(",
    "restore_status = allow_server_listener ? safe_start_xl2tpd_locked() :",
    "safe_start_xl2tpd_clients_locked();",
    "if (dependency_status != 0)",
    "return -1"
],"VPN shared xl2tpd fail-safe restoration")
require("nvram_match(\"l2tp_wan_t\"" not in shared_restore and
        "nvram_match(\"l2tp_cli_t\"" not in shared_restore,
        "VPN shared xl2tpd restoration must not treat NVRAM read errors as disabled dependencies")
require("test_shared_xl2tpd_restore_is_attempted_when_dependency_read_fails" in restart_policy_test and
        "vpn_server_restart_should_attempt_restore_shared_xl2tpd" in restart_policy_test,
        "VPN shared xl2tpd read-error restoration regression missing")

xl2tpd_stop_set=body(vpn,"vpn_server_read_xl2tpd_stop_set_status(int *xl2tpd_active)")
ordered(xl2tpd_stop_set,[
    "nvram_transaction_begin(&transaction)",
    '"vpns_enable"',
    "vpn_server_config_enable_status",
    '"vpns_type"',
    "vpn_server_config_type_status",
    '"l2tp_srv_t"',
    "nvram_transaction_end(&transaction)",
    "vpn_server_xl2tpd_should_be_in_stop_set"
],"VPN shared xl2tpd stop-set ownership snapshot")
stop_server=body(vpn,"stop_vpn_server_locked(void)")
ordered(stop_server,[
    "vpn_server_read_xl2tpd_stop_set_status(&xl2tpd_active)",
    "if (config_status != 0)",
    'svcs[2] = "xl2tpd";',
    "xl2tpd_stop_attempted_vpns = xl2tpd_active;",
    "kill_services_with_pidfiles"
],"VPN stop must resolve shared xl2tpd dependencies before any daemon mutation")
require("nvram_match" not in xl2tpd_stop_set and
        "nvram_match" not in stop_server and
        "test_xl2tpd_stop_set_ownership_policy" in config_policy_test,
        "VPN shared xl2tpd stop-set must use checked ownership reads and tested dependency policy")

server_options_snapshot=body(vpn_openvpn,"openvpn_read_server_options_snapshot(struct openvpn_server_options_config *options)")
ordered(server_options_snapshot,[
    "is_dhcpd_enabled_status(0, &pending.dhcp_enabled)",
    "nvram_transaction_begin(&transaction)",
    '"vpns_ov_atls"',
    '"vpns_ov_tcv2"',
    '"vpns_ov_prot"',
    '"vpns_ov_rdgw"',
    '"vpns_ov_port"',
    '"vpns_ov_mdig"',
    '"vpns_ov_ciph"',
    '"vpns_ov_compress"',
    '"wins_enable"',
    '"vpns_ov_ncp_clist"',
    '"dhcp_dns1_x"',
    '"dhcp_dns2_x"',
    '"dhcp_wins_x"',
    "nvram_transaction_end(&transaction)",
    "*options = pending"
],"OpenVPN server option snapshot must check every scalar and copied DHCP option before publication")
server_export=body(vpn_openvpn,"ovpn_server_expcli_main(int argc, char **argv)")
ordered(server_export,[
    "openvpn_cert_days_valid_parse(",
    "if (days_status != 0)",
    "return 1;",
    "openvpn_read_server_network_snapshot(&network)",
    "openvpn_read_server_options_snapshot(&options)",
    "openvpn_check_key",
    "config_file_unlink_staged(tmp_ovpn_conf)",
    "mkdtemp(tmp_ovpn_path)",
    "openvpn_config_file_open(tmp_ovpn_conf, staged_ovpn_conf",
    "network.is_tun",
    "options.port"
],"OpenVPN exported client profile must use checked server snapshots before filesystem/key-generation side effects")
require("atoi(argv[3])" not in server_export and
        "OPENVPN_CERT_DAYS_MIN 1" in cert_input_policy and
        "OPENVPN_CERT_DAYS_MAX 36500" in cert_input_policy and
        "test_malformed_and_out_of_range_lifetimes" in cert_input_policy_test and
        "test_invalid_api_arguments" in cert_input_policy_test,
        "OpenVPN client certificate export must reject malformed/overflowing lifetime arguments before side effects")
require("options.auth_digest" in server_export and
        "options.cipher" in server_export and
        "options.compression" in server_export,
        "exported profile must carry validated auth, cipher and compression settings")
ordered(server_export,[
    "openvpn_add_auth(fp, options.auth_digest)",
    "openvpn_add_cipher(fp, options.cipher, options.ncp_cipher_list)",
    "openvpn_add_compress(fp, options.compression, 0)",
    'fprintf(fp, "remote-cert-tls server\\n");'
],"OpenVPN exported client profile must preserve crypto settings and verify server certificate purpose")
require("nvram_get_int" not in server_export and
        "nvram_safe_get_int" not in server_export and
        "nvram_get(" not in server_export and
        "nvram_safe_get(" not in server_export and
        "nvram_match" not in server_export,
        "OpenVPN export must not bypass the checked server settings snapshot")
protocol_resolver=body(vpn_openvpn,"openvpn_resolve_protocol_family(")
ordered(protocol_resolver,[
    "get_ipv6_type_status(&ipv6_type)",
    "openvpn_ipv6_protocol_apply_service_state(",
    "if (policy_status != 0)",
    "return policy_status;"
],"OpenVPN protocol resolver must preserve requested IPv6 transport on service-read failure")
protocol_policy=read("trunk/user/rc/src/openvpn_ipv6_protocol_policy.h")
protocol_policy_test=read("trunk/user/rc/src/tests/openvpn_ipv6_protocol_policy.c")
require("if (service_status != 0)" in protocol_policy and
        "return service_status;" in protocol_policy and
        "assert(status == EIO && protocol == 2)" in protocol_policy_test and
        "assert(status == EACCES && protocol == 3)" in protocol_policy_test,
        "OpenVPN IPv6 policy must not downgrade transport when the service-state read fails")
wan6_source=read("trunk/user/rc/src/net_wan6.c")
wan6_identity_policy=read("trunk/user/rc/src/wan6_identity_policy.h")
wan6_identity_test=read("trunk/user/rc/src/tests/wan6_identity_policy.c")
wan6_host_status=body(wan6_source,"get_wan_addr6_host_status(char *p_addr6s, const char **p_host)")
ordered(wan6_host_status,[
    "if (!p_addr6s || !p_host)",
    "*p_host = NULL",
    "get_wan_unit_value_copy_status(",
    "return wan6_identity_resolve_addr6_host("
],"WAN IPv6 host lookup must use a bounded checked interface identity")
wan6_lookup=body(wan6_source,"wan6_lookup_ifaddr6_status(")
ordered(wan6_lookup,[
    "errno = 0;",
    "get_ifaddr6(ifname, 0, address);",
    "if (!result)",
    "return errno ? errno : 0;",
    "*found = 1;"
],"WAN IPv6 address enumeration must preserve getifaddrs errors")
wan6_resolver=body(wan6_identity_policy,"wan6_identity_resolve_addr6_host(")
ordered(wan6_resolver,[
    "if (ifname_status != 0)",
    "return ifname_status;",
    "if (!ifname[0])",
    "status = get_addr6(context, ifname, address, &found);",
    "if (status != 0)",
    "return status;",
    "if (!found)",
    "*host = address;"
],"WAN IPv6 endpoint policy must distinguish errors from clean misses")
for token in (
    "test_wan6_address_host_read_error_fails_closed",
    "test_wan6_address_host_missing_interface_keeps_fallback_eligible",
    "test_wan6_address_host_extracts_prefix_free_public_address",
    "test_wan6_address_host_does_not_hide_address_enumeration_error",
    "test_wan6_address_host_no_address_is_a_non_error",
    "test_wan6_address_host_rejects_invalid_arguments"
):
    require(token in wan6_identity_test, f"WAN IPv6 identity regression is missing {token}")
dualstack_endpoint=server_export
ordered(dualstack_endpoint,[
    "openvpn_resolve_protocol_family(",
    "wan_addr6_status = get_wan_addr6_host_status(addr6s, &wan_addr);",
    "if (wan_addr6_status != 0)",
    "goto failed;",
    "if (!wan_addr)",
    "wan_addr = get_lan_addr6_host(addr6s);",
    "if (!wan_addr && i_prot > 3)",
    "endpoint_status = get_wan_unit_value_copy_status(",
    '0, "ipaddr", wan_addr_buffer, sizeof(wan_addr_buffer));',
    "if (endpoint_status != 0)",
    "goto failed;",
    "if (is_valid_ipv4(wan_addr_buffer))",
    "wan_addr = wan_addr_buffer;",
    'wan_addr = "{wan_address}";',
    "openvpn_safe_remote_host(wan_addr)",
    'fprintf(fp, "remote %s %d\\n", wan_addr, options.port);'
],"Dual-stack export must use checked IPv4 fallback only after a clean IPv6 miss and validate the final remote host")
require("wan_addr = get_wan_addr6_host(addr6s);" not in server_export,
        "OpenVPN export must not collapse WAN IPv6 lookup errors into a clean miss")
require('wan_addr = get_wan_unit_value(0, "ipaddr");' not in server_export and
        "get_wan_unit_value_copy_status(" in server_export,
        "OpenVPN export must not use an unchecked legacy WAN IPv4 NVRAM getter")
server_cert_flow=body(cert_script,"server()")
client_cert_flow=body(cert_script,"client()")
sign_cert_helper=body(cert_script,"sign_cert()")
require("extendedKeyUsage=serverAuth" in cert_script and
        "extendedKeyUsage=clientAuth" in cert_script and
        'sign_cert "$CA_KEY" "$CA_CRT" server.csr "$SERVER_CRT" "$CERT_DAYS" "$DGST_ALG" server || return $?' in server_cert_flow and
        "client_csr || return $?" in client_cert_flow and
        '"$OPENSSL" x509 -req' in sign_cert_helper and
        'OPENSSL=/usr/bin/openssl' in cert_script and
        'OPENSSL=/opt/bin/openssl' in cert_script and
        "openssl x509 -req" not in sign_cert_helper and
        ' "$6" -extfile "$SSL_EXT_FILE"' in sign_cert_helper and
        ' "-$6" ' not in sign_cert_helper,
        "certificate generation must preserve EKU roles, fail fast and use one digest-option dash")
require('fprintf(fp, ";remote-cert-tls %s\\n", "server");' not in server_export,
        "exported profile must not leave server certificate purpose validation commented out")

client_config_snapshot=body(vpn_openvpn,"openvpn_read_client_config_snapshot(struct openvpn_client_config_snapshot *config)")
ordered(client_config_snapshot,[
    "nvram_transaction_begin(&transaction)",
    '"vpnc_ov_mode"',
    '"vpnc_ov_auth"',
    '"vpnc_ov_atls"',
    '"vpnc_ov_prot"',
    '"vpnc_ov_port"',
    '"vpnc_ov_mdig"',
    '"vpnc_ov_ciph"',
    '"vpnc_ov_compress"',
    '"vpnc_dgw"',
    '"vpnc_ov_cnat"',
    '"vpnc_peer"',
    '"vpnc_ov_ncp_clist"',
    "openvpn_safe_remote_host(pending.peer)",
    "nvram_transaction_end(&transaction)",
    "*config = pending"
],"OpenVPN client settings must be validated as one transactionally copied snapshot")
client_writer=body(vpn_openvpn,"openvpn_create_client_conf(const char *conf_file,")
require("config->peer" in client_writer and
        "config->port" in client_writer and
        "config->auth_mode" in client_writer and
        "config->tls_mode" in client_writer and
        "config->ncp_cipher_list" in client_writer and
        "nvram_get_int" not in client_writer and
        "nvram_safe_get" not in client_writer and
        "nvram_get(" not in client_writer and
        "nvram_match" not in client_writer and
        "nvram_set_int" not in client_writer,
        "OpenVPN client config writer must consume only the checked client snapshot")
client_start=body(vpn_openvpn,"start_openvpn_client(void)")
ordered(client_start,[
    "openvpn_read_client_config_snapshot(&config)",
    'doSystem("mkdir -p -m %s %s", "755", CLIENT_ROOT_DIR)',
    "openvpn_create_client_conf(vpnc_cfg, &config,",
    "config.is_tun",
    "config.client_nat"
],"OpenVPN client startup must validate and reuse one snapshot before filesystem/interface side effects")
require("test_openvpn_client_option_bounds" in config_policy_test,
        "OpenVPN client option bounds regression missing")
server_network_snapshot=body(vpn_openvpn,"openvpn_read_server_network_snapshot(struct openvpn_server_network_config *network)")
ordered(server_network_snapshot,[
    "nvram_transaction_begin(&transaction)",
    '"vpns_ov_mode"',
    '"lan_ipaddr"',
    '"lan_netmask"',
    "vpn_server_pool_parse_ipv4",
    "vpn_server_pool_validate_lan",
    '"vpns_vnet"',
    "vpn_server_pool_resolve_virtual",
    '"vpns_cli0"',
    '"vpns_cli1"',
    "nvram_transaction_end(&transaction)",
    "*network = pending"
],"OpenVPN server network snapshot must read and validate mode/LAN/TUN-or-TAP settings atomically")
openvpn_server_start=body(vpn_openvpn,"start_openvpn_server(void)")
ordered(openvpn_server_start,[
    "openvpn_read_server_network_snapshot(&network)",
    "openvpn_read_server_options_snapshot(&options)",
    "mkdir_if_none(SERVER_ROOT_DIR, \"755\")",
    "openvpn_create_server_conf(vpns_cfg, &network, &options)",
    "if (network.is_tun)",
    "openvpn_tunif_start(IFNAME_SERVER_TUN, 1, &interface_created)",
    "openvpn_tapif_start(IFNAME_SERVER_TAP, 1, 1, &interface_created,"
],"OpenVPN must validate topology and service options before filesystem/config/interface side effects")
openvpn_server_writer=body(vpn_openvpn,"openvpn_create_server_conf(const char *conf_file,")
require("network->lan_ip" in openvpn_server_writer and
        "network->lan_netmask" in openvpn_server_writer and
        "network->virtual_network" in openvpn_server_writer and
        "network->tap_client_start" in openvpn_server_writer and
        "options->port" in openvpn_server_writer and
        "options->auth_digest" in openvpn_server_writer and
        "options->cipher" in openvpn_server_writer and
        "options->compression" in openvpn_server_writer and
        "options->dns1" in openvpn_server_writer and
        "options->wins" in openvpn_server_writer and
        "nvram_get_int" not in openvpn_server_writer and
        "nvram_safe_get" not in openvpn_server_writer and
        "nvram_get(" not in openvpn_server_writer and
        "nvram_set_int" not in openvpn_server_writer,
        "OpenVPN writer must consume checked topology/options snapshots without compatibility NVRAM rereads or writes")
require("test_pool_virtual_private_network_and_lan_separation" in config_policy_test and
        "test_openvpn_server_mode_bounds" in config_policy_test and
        "test_openvpn_server_option_bounds" in config_policy_test,
        "OpenVPN topology/mode/options policy regression coverage is missing")

server_acl_snapshot=body(vpn_openvpn,"openvpn_server_acl_read_snapshot(struct openvpn_server_acl_entry *entries,")
ordered(server_acl_snapshot,[
    "nvram_transaction_begin(&transaction)",
    '"vpns_num_x"',
    "vpn_server_config_int_status",
    '"vpns_user_x%d"',
    "openvpn_server_acl_copy_text",
    '"vpns_rnet_x%d"',
    '"vpns_rmsk_x%d"',
    "vpn_server_pool_parse_ipv4",
    "vpn_server_route_netmask_status",
    '"vpns_addr_x%d"',
    "nvram_transaction_end(&transaction)",
    "memcpy(entries, pending, sizeof(pending))"
],"OpenVPN server ACL atomic snapshot")
server_acl_writer=body(vpn_openvpn,"openvpn_create_server_acl(FILE *fp, const char *ccd, unsigned int vnet, unsigned int vmsk)")
ordered(server_acl_writer,[
    "openvpn_server_acl_read_snapshot(entries, &entry_count)",
    "mkdir(vpns_ccd, 0755)",
    "lstat(vpns_ccd, &ccd_stat)",
    "for (i = 0; i < entry_count; ++i)",
    "openvpn_config_file_open(ccf, staged_ccf",
    "openvpn_config_file_publish(&fp_ccf, staged_ccf, ccf, 0644,",
    "&ccf_dir_fd) != 0"
],"OpenVPN CCD publication must consume a complete validated ACL snapshot")
require("nvram_get_int" not in server_acl_writer and
        "nvram_safe_get" not in server_acl_writer and
        "test_route_netmask_validation" in config_policy_test,
        "OpenVPN server CCD writer must not use unchecked per-row NVRAM reads")
callback_modes=body(vpn,"vpn_server_read_callback_mode_snapshot(int *virtual_mode, int *cast_mode)")
ordered(callback_modes,[
    "nvram_transaction_begin(&transaction)",
    '"vpns_vuse"',
    '"vpns_cast"',
    "nvram_transaction_end(&transaction)"
],"VPN callback mode transactional snapshot")
ipup_callback=body(vpn,"ipup_vpns_main(int argc, char **argv)")
ordered(ipup_callback,[
    "vpn_server_read_callback_mode_snapshot(&i_vuse, &i_cast)",
    "vpn_server_lease_lock_acquire",
    "vpns_firewall_permission(argv[1], 1, &firewall_added)",
    "lease_status = append_vpns_lease_record(lease_record, (size_t)record_length);",
    "if (lease_status < 0)",
    "if (firewall_added &&",
    "if (i_vuse)",
    "if (i_cast == 0 || i_vuse == 0)"
],"VPN up callback must check modes and roll back only its own rule")
require("ifconfig_status = _eval(ifconfig_argv, NULL, 0, NULL);" in ipup_callback and
        "if (ifconfig_status != 0)" in ipup_callback and
        "cannot disable multicast on VPN interface" in ipup_callback and
        "cleanup_failed = 1;" in ipup_callback,
        "VPN up callback must report multicast-interface configuration failures")
require("vpn_server_lease_peer_name_valid" in lease_policy and
        "test_vpn_server_peer_name_validation" in lease_policy_test,
        "VPN callback peer-name bounds/control-byte policy regression missing")
require("peer_name[0] == ' '" in lease_policy and
        "peer_name[length - 1] == ' '" in lease_policy and
        'vpn_server_lease_peer_name_valid(" Alice")' in lease_policy_test and
        'vpn_server_lease_peer_name_valid("Alice ")' in lease_policy_test,
        "VPN peer names must reject unrepresentable leading/trailing spaces")
require("test_vpn_server_peer_identity_round_trip" in lease_policy_test and
        "test_vpn_server_peer_identity_round_trip();" in lease_policy_test and
        "strcmp(record.peer_name, leading_space_peer) != 0" in lease_policy_test,
        "VPN peer-name lease serialization round-trip regression missing")
up_callback=body(vpn,"ipup_vpns_main(int argc, char **argv)")
ordered(up_callback,[
    "vpn_server_lease_peer_name_valid(peer_name)",
    "vpn_server_lease_parse_record(lease_record, (size_t)record_length,",
    "&lease_candidate)",
    "strcmp(lease_candidate.ifname, argv[1]) != 0",
    "strcmp(lease_candidate.peer_name, peer_name) != 0",
    "append_vpns_lease_record(lease_record, (size_t)record_length)",
    "vpns_route_to_remote_lan(peer_name, argv[1], NULL, 1)"
], "VPN up callback exact serialized peer identity")
require("vpn_server_lease_peer_name_valid(peer_name)" in ipup_callback,
        "VPN up callback must validate peer identity before persisting a lease")
require("if (!vpn_server_lease_peer_name_valid(peer_name))" in down and
        "route_status = EINVAL;" in down and
        "preserving route lease" in down,
        "VPN down callback must preserve its route lease when peer identity is absent or malformed")
require("if (vpn_server_lease_peer_name_valid(peer_name) &&" in down and
        "check_if_file_exist(script_name))" in down,
        "VPN down hook must not receive a missing or malformed peer name")
ipdown_callback=body(vpn,"ipdown_vpns_main(int argc, char **argv)")
ordered(ipdown_callback,[
    "vpn_server_read_callback_mode_snapshot(&i_vuse, &i_cast)",
    "route_status = vpns_route_to_remote_lan(peer_name, argv[1], NULL, 0)",
    "vpn_server_lease_lock_acquire",
    "firewall_status = vpns_firewall_permission(argv[1], 0, NULL)",
    "if (route_status == 0 && firewall_status == 0)",
    "lease_status = vpns_prune_lease_file(argv[1], &i_clients)",
    "mode_status == 0 && i_cast == 0"
],"VPN down callback retains retry row until cleanup effects succeed")
require('nvram_get_int("vpns_vuse")' not in ipup_callback and
        'nvram_get_int("vpns_cast")' not in ipup_callback and
        'nvram_get_int("vpns_cast")' not in ipdown_callback,
        "VPN callbacks must not use unchecked mode getters")
require("test_vpn_callback_mode_bounds" in config_policy_test,
        "VPN callback mode bounds regression missing")

print("VPN server lifecycle, identity-bound OpenVPN stop and callback source contract: PASS")

# The bcrelay presence policy and its shared scanner are VPN callback dependencies.
for path in (
    "trunk/user/rc/src/vpn_server.c",
    "trunk/user/shared/src/process_inventory.c",
    "trunk/user/shared/src/process_inventory.h",
    "trunk/user/rc/src/process_presence_start_policy.h",
    "trunk/user/rc/src/tests/process_presence_start_policy.c",
):
    push, pull_request = workflow.split("  pull_request:", 1)
    require(push.count(path) == 1 and pull_request.count(path) == 1,
            f"VPN workflow missing/duplicated process-presence dependency: {path}")


# OpenVPN detached startup requires the exact daemon writepid identity. Rollback
# is permitted only for owned resources after two complete ABSENT inventories.
openvpn_rollback_policy = read("trunk/user/rc/src/openvpn_start_rollback_policy.h")
openvpn_rollback_test = read("trunk/user/rc/src/tests/openvpn_start_rollback_policy.c")
require('#include "detached_daemon_start_policy.h"' in vpn_openvpn and
        '#include "openvpn_start_rollback_policy.h"' in vpn_openvpn,
        "OpenVPN startup readiness/rollback policies must be included")
for token in ("OPENVPN_START_ROLLBACK_CONFIRM_SCANS 2",
              "OPENVPN_START_ROLLBACK_CONFIRM_WAIT_SECONDS 1",
              "state == PROCESS_PRESENCE_ABSENT",
              "state == PROCESS_PRESENCE_UNKNOWN",
              "state == PROCESS_PRESENCE_RUNNING",
              "errno = EIO"):
    require(token in openvpn_rollback_policy,
            f"OpenVPN rollback policy missing fail-closed rule {token}")
for token in ("test_started_daemon_rollback_stops_late_child",
              "test_unstarted_daemon_rollback_never_stops_process",
              "test_openvpn_rollback_unknown_and_wait_errors_fail_closed",
              "test_two_absent_scans_are_required",
              "test_second_running_scan_revokes_absence_confirmation",
              "test_unknown_inventory_propagates_error",
              "test_invalid_inventory_state_fails_closed",
              "test_interrupted_wait_fails_closed",
              "test_cleanup_requires_absence_and_ownership",
              "test_bridge_membership_cleanup_requires_ownership_and_absence"):
    require(token in openvpn_rollback_test,
            f"OpenVPN rollback regression missing {token}")
pidfile_scan = body(vpn_openvpn,
    "static enum process_presence\nopenvpn_start_pidfile_presence")
require("openvpn_read_process_identity((const char *)context, &identity)" in pidfile_scan,
        "OpenVPN startup readiness must bind to its exact writepid process identity")
rollback_scan = body(vpn_openvpn,
    "static enum process_presence\nopenvpn_start_rollback_scan")
require('process_inventory_scan("openvpn", &snapshot)' in rollback_scan and
        "process_snapshot_release(&snapshot)" in rollback_scan,
        "OpenVPN rollback must use and release a complete process inventory")
openvpn_rollback_stop = body(vpn_openvpn,
    "static int\nopenvpn_start_rollback_stop")
require("openvpn_stop_pidfile_process(pidfile)" in openvpn_rollback_stop and
        "SERVER_PID_FILE" in openvpn_rollback_stop and
        "CLIENT_PID_FILE" in openvpn_rollback_stop,
        "OpenVPN rollback must stop only a validated role PID file")
require("openvpn_start_rollback_reconcile_with_ops" in openvpn_rollback_policy and
        "detached_daemon_start_rollback_with_grace_ops" in openvpn_rollback_policy and
        "OPENVPN_START_ROLLBACK_GRACE_ATTEMPTS 3U" in openvpn_rollback_policy,
        "launched OpenVPN failures must use bounded detached-daemon grace")
require("openvpn_start_role_preflight_status" in openvpn_rollback_policy and
        "PROCESS_PRESENCE_START_NOTIFY" in openvpn_rollback_policy,
        "OpenVPN startup must leave an existing role instance untouched")
rollback_presence = body(vpn_openvpn,
    "static enum process_presence\nopenvpn_start_rollback_presence")
require("openvpn_start_rollback_confirm_absent_with_ops" in rollback_presence,
        "OpenVPN rollback must use the two-snapshot absence policy")
rollback_fn = body(vpn_openvpn,
    "static int\nopenvpn_start_rollback_failed")
ordered(rollback_fn, [
    "openvpn_start_rollback_reconcile_with_ops(",
    "daemon_launch_attempted",
    "openvpn_start_rollback_cleanup_owned(process_state,",
    "openvpn_tunif_stop(ifname)",
    "openvpn_tapif_stop(ifname)",
    "openvpn_start_rollback_cleanup_bridge_membership(",
    "openvpn_tapif_detach_from_bridge(ifname)",
    "openvpn_script_link_remove_created(script_path,",
    "if (process_state != PROCESS_PRESENCE_ABSENT)",
    "retaining interface and callback link"
], "OpenVPN startup rollback cleanup ownership/order")
require("resource_created == 1" in openvpn_rollback_policy and
        "process_state == PROCESS_PRESENCE_ABSENT" in openvpn_rollback_policy and
        "bridge_membership_created == 1 && interface_created == 0" in openvpn_rollback_policy,
        "OpenVPN cleanup requires this attempt's ownership and confirmed absence")
for helper_signature, label in (
    ("static int\nopenvpn_tapif_start", "TAP"),
    ("static int\nopenvpn_tunif_start", "TUN"),
):
    require(helper_signature in vpn_openvpn,
            f"OpenVPN {label} interface helper declaration is missing")
    helper_start = vpn_openvpn.index(helper_signature)
    helper_brace = vpn_openvpn.index("{", helper_start)
    helper_declaration = vpn_openvpn[helper_start:helper_brace]
    helper_body = body(vpn_openvpn, helper_signature)
    require("int *interface_created" in helper_declaration and
            "*interface_created = 0;" in helper_body and
            "*interface_created = created;" in helper_body,
            f"OpenVPN {label} helper must report only resources created by this attempt")
    if label == "TAP":
        require("int *bridge_membership_created" in helper_declaration and
                "*bridge_membership_created = 0;" in helper_body and
                helper_body.count("br_add_del_if_tracked(") == 1,
                "TAP helper must report bridge-membership ownership")
        require(helper_body.index("*interface_created = created;") <
                helper_body.index('status = doSystem("ifconfig %s %s %s"') and
                '"--rmtun"' not in helper_body and
                "br_add_del_if(IFNAME_BR, ifname, 0)" not in helper_body,
                "TAP preparation failure must defer cleanup to the process-inventory-gated caller")
for signature, pidfile, label in (
    ("start_openvpn_server(void)", "SERVER_PID_FILE", "server"),
    ("start_openvpn_client(void)", "CLIENT_PID_FILE", "client"),
):
    start_fn = body(vpn_openvpn, signature)
    ordered(start_fn, [
        "openvpn_script_link_ensure",
        "&interface_created",
        "if (interface_status != 0)",
        "openvpn_start_rollback_failed(",
        "_eval(openvpn_argv, NULL, 0, NULL)",
        "detached_daemon_start_postcondition_with_ops(",
        pidfile,
        "if (launch_status != 0)"
    ], f"OpenVPN {label} startup/readiness/rollback sequence")
    require("launch_errno" in start_fn and "launch_status" in start_fn,
            f"OpenVPN {label} startup must preserve the primary error")
require(vpn_openvpn.count("openvpn_start_rollback_failed(") >= 5,
        "both OpenVPN start paths must gate interface and daemon failures")
for path in (
    "trunk/user/rc/src/openvpn_start_rollback_policy.h",
    "trunk/user/rc/src/tests/openvpn_start_rollback_policy.c",
):
    push, pull_request = workflow.split("  pull_request:", 1)
    require(push.count("      - '" + path + "'") == 1 and
            pull_request.count("      - '" + path + "'") == 1,
            f"VPN workflow missing/duplicated OpenVPN rollback dependency: {path}")
require("openvpn_start_rollback_policy.c" in workflow and
        "ASAN_OPTIONS=detect_leaks=1 /tmp/openvpn-start-rollback-policy" in workflow,
        "VPN workflow must compile and run the rollback regression")
xy_workflow = read(".github/workflows/xy-c1-firmware-validation.yml")
xy_test = read("scripts/tests/test_xy_c1_firmware_inputs.py")
xy_policy_path = "trunk/user/rc/src/openvpn_start_rollback_policy.h"
require(xy_workflow.count('      - "' + xy_policy_path + '"') == 1 and
        "test_openvpn_start_rollback_policy_header_triggers_xy_c1_build" in xy_test,
        "XY-C1 detector/workflow must treat the rollback policy as production input")
print("OpenVPN detached startup readiness and safe rollback source contract: PASS")


# PPTP is a detached daemon: eval() returning zero is not proof that the
# process survived startup. Refuse unknown preflight state and probe the child.
pptpd_presence = body(vpn,
    "static enum process_presence\nvpn_server_pptpd_presence(int *scan_error)")
require('process_inventory_scan("pptpd", &snapshot)' in pptpd_presence and
        "process_snapshot_release(&snapshot)" in pptpd_presence,
        "PPTP startup must use and release a tri-state process inventory")
pptpd_wait = body(vpn, "static int\nvpn_server_pptpd_wait_for_start(void)")
ordered(pptpd_wait, [
    "service_wait_seconds(PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS)",
    "vpn_server_pptpd_presence(&scan_error)",
    "process_presence_start_postcondition(0, process_state)",
    "process_state == PROCESS_PRESENCE_UNKNOWN",
    "process_presence_start_retryable_unknown(",
    "process_state != PROCESS_PRESENCE_ABSENT",
    "service_wait_seconds(PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS)",
    "errno = ETIMEDOUT"
], "PPTP detached-daemon readiness probe")
pptpd_start = body(vpn, "start_vpn_server_locked(void)")
ordered(pptpd_start, [
    "vpn_server_read_start_config_snapshot_status(",
    "vpn_server_pptpd_presence(&scan_error)",
    "process_presence_start_action_for_state(process_state)",
    "vpn_server_read_acl_snapshot(acl_entries, &acl_count)",
    'eval("/usr/sbin/pptpd", "-c", vpns_cfg)',
    "vpn_server_pptpd_wait_for_start()"
], "PPTP startup must reject unknown/existing state and verify the detached child")
require("test_detached_daemon_start_requires_confirmed_presence" in
        read("trunk/user/rc/src/tests/process_presence_start_policy.c"),
        "detached daemon readiness regression missing")
require("test_only_pidfile_publication_eagain_is_retryable" in
        read("trunk/user/rc/src/tests/process_presence_start_policy.c"),
        "transient process-inventory retry regression missing")
require('#include "service_wait_policy.h"' in vpn and
        "PROCESS_PRESENCE_START_PROBE_ATTEMPTS" in pptpd_wait,
        "PPTP probe must use the bounded, EINTR-aware shared wait policy")
push, pull_request = workflow.split("  pull_request:", 1)
wait_path = "trunk/user/rc/src/service_wait_policy.h"
require(push.count("      - '" + wait_path + "'") == 1 and
        pull_request.count("      - '" + wait_path + "'") == 1,
        "VPN workflow must track the PPTP service-wait dependency")
openvpn_server_lease_clear = body(vpn_openvpn, "openvpn_server_lease_clear(void)")
openvpn_server_stop = body(vpn_openvpn, "stop_openvpn_server(void)")
openvpn_client_stop = body(vpn_openvpn, "stop_openvpn_client(void)")
openvpn_profile_export = body(vpn_openvpn, "ovpn_server_expcli_main(int argc, char **argv)")
require('#include "config_file_sync.h"' in vpn_openvpn and
        "unlink(" not in vpn_openvpn and
        "config_file_unlink_staged(vpns_scr)" in openvpn_server_stop and
        "config_file_unlink_staged(vpnc_scr)" in openvpn_client_stop and
        "config_file_unlink_staged(SERVER_PID_FILE)" in openvpn_server_lease_clear and
        "config_file_unlink_staged(VPN_SERVER_LEASE_FILE)" in openvpn_server_lease_clear and
        "config_file_unlink_staged(tmp_ovpn_conf)" in openvpn_profile_export,
        "OpenVPN script, lease markers and export staging cleanup must use bounded EINTR-safe unlink")
ordered(openvpn_server_lease_clear, [
    "vpn_server_lease_lock_acquire(VPN_SERVER_LEASE_LOCK_FILE)",
    "config_file_unlink_staged(SERVER_PID_FILE)",
    "config_file_unlink_staged(VPN_SERVER_LEASE_FILE)",
    "vpn_server_lease_lock_release(lock_fd)",
], "OpenVPN lease marker cleanup ordering")
require("test_staged_unlink_retries_eintr_and_preserves_errors" in config_file_sync_test and
        "Compile and run shared config-file unlink EINTR regression" in workflow,
        "OpenVPN cleanup must retain shared fault-injected EINTR coverage")
openvpn_probe_wait = body(vpn_openvpn,
    "openvpn_start_probe_wait(void *context, unsigned int seconds)")
openvpn_stop_wait = body(vpn_openvpn,
    "openvpn_wait_process_stopped(const struct process_identity *identity)")
require('#include "service_wait_policy.h"' in vpn_openvpn and
        "return service_wait_seconds(seconds);" in openvpn_probe_wait and
        "sleep(" not in openvpn_probe_wait and
        "if (service_wait_seconds(1) != 0)" in openvpn_stop_wait and
        "sleep(" not in openvpn_stop_wait,
        "OpenVPN startup and stop waits must use the shared bounded EINTR-aware policy")
require("SERVICE_WAIT_MAX_INTERRUPTS" in wait_policy and
        "seconds = remaining;" in wait_policy and
        "test_sleep_eintr_retries_use_unslept_remainder" in wait_test and
        "test_repeated_sleep_eintr_is_bounded" in wait_test,
        "OpenVPN waits must retain helper coverage for remainder recovery and EINTR exhaustion")
wait_test_path = "trunk/user/rc/src/tests/service_wait_policy.c"
require(push.count("      - '" + wait_test_path + "'") == 1 and
        pull_request.count("      - '" + wait_test_path + "'") == 1,
        "VPN workflow must track the shared service-wait regression source")
require("Compile and run bounded shared service-wait EINTR regression" in workflow and
        "ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 /tmp/service-wait-policy" in workflow,
        "VPN workflow must compile and execute the shared wait regression")
print("PPTP and OpenVPN detached-daemon startup readiness source contracts: PASS")


# A failed PPTP launcher or readiness probe may still leave a late detached
# child. Roll back only pptpd, then reconcile it from a fresh process snapshot;
# never route this failure path through shared xl2tpd teardown.
require('#include "detached_daemon_start_policy.h"' in vpn,
        "PPTP rollback must use the shared detached-daemon recovery contract")
pptpd_stop = body(vpn, "static int\nvpn_server_pptpd_rollback_stop(void *context)")
pptpd_stop_code = re.sub(r"/\\*.*?\\*/|//[^\\n]*", "", pptpd_stop, flags=re.S)
require('char *svcs[] = { "pptpd", NULL };' in pptpd_stop_code and
        "kill_services(svcs, 3, 1)" in pptpd_stop_code and
        "xl2tpd" not in pptpd_stop_code and "stop_vpn_server_locked" not in pptpd_stop_code,
        "PPTP rollback must stop only pptpd and must not tear down shared xl2tpd")
pptpd_scan = body(vpn, "static enum process_presence\nvpn_server_pptpd_rollback_scan(void *context, int *scan_error)")
require("vpn_server_pptpd_presence(scan_error)" in pptpd_scan,
        "PPTP rollback must perform a fresh tri-state process inventory")
pptpd_recover = body(vpn, "static int\nvpn_server_pptpd_start_failure_recover(const char *phase)")
pptpd_rollback_wait = body(
    vpn, "static int\nvpn_server_pptpd_rollback_wait(void *context, unsigned int seconds)"
)
ordered(pptpd_recover, [
    "int failure_errno = errno > 0 ? errno : EIO",
    "detached_daemon_start_rollback_with_grace_ops(",
    "vpn_server_pptpd_rollback_stop",
    "vpn_server_pptpd_rollback_scan",
    "vpn_server_pptpd_rollback_wait",
    "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS",
    "3U",
    "&stop_status, &final_state, &scan_error",
    "errno = failure_errno",
], "PPTP failure rollback must preserve the primary launch/readiness errno")
require("return service_wait_seconds(seconds);" in pptpd_rollback_wait,
        "PPTP rollback grace must use the EINTR-safe service wait adapter")
require("return -1;" in pptpd_recover and
        "PROCESS_PRESENCE_ABSENT" in pptpd_recover and
        "PROCESS_PRESENCE_UNKNOWN" in pptpd_recover and
        "stop_status" in pptpd_recover and "scan_error" in pptpd_recover,
        "PPTP rollback must report confirmed absence vs incomplete reconciliation")
require('return vpn_server_pptpd_start_failure_recover("launcher");' in pptpd_start and
        'return vpn_server_pptpd_start_failure_recover("readiness");' in pptpd_start,
        "Both PPTP launcher and detached-readiness failures must execute targeted rollback")
detached_test = read("trunk/user/rc/src/tests/detached_daemon_start_policy.c")
for token in (
    "test_late_child_after_initial_rollback_is_stopped",
    "test_rollback_grace_requires_absence_to_remain_stable",
    "test_late_child_that_resists_retry_remains_reported_running",
    "test_rollback_grace_unknown_or_wait_error_never_confirms_absence",
    "test_pptpd_failure_recovery_is_targeted_and_reconciles",
    "test_pptpd_recovery_keeps_primary_errno_when_child_remains",
    'strcmp(fixture->process_name, "pptpd") == 0',
    "fixture->operation_order == 1",
    "assert(errno == ETIMEDOUT)",
):
    require(token in detached_test,
            "PPTP rollback policy regression missing: " + token)
detached_policy = read("trunk/user/rc/src/detached_daemon_start_policy.h")
require("detached_daemon_start_rollback_with_ops" in detached_policy and
        "detached_daemon_start_rollback_with_grace_ops" in detached_policy and
        "final_state_out" in detached_policy,
        "PPTP rollback must report post-stop process inventory")
require("Compile and run PPTP detached-daemon rollback reconciliation regression" in workflow and
        "tests/detached_daemon_start_policy.c" in workflow,
        "VPN workflow must execute the ASan/UBSan PPTP rollback policy regression")
require("trunk/user/rc/src/tests/detached_daemon_start_policy.c" in workflow and
        "trunk/user/rc/src/detached_daemon_start_policy.h" in workflow,
        "VPN workflow must watch the detached-daemon rollback policy/test")
print("PPTP launcher/readiness failure rollback, scoped stop and errno preservation: PASS")



# Direct single-WAN PPP startup must verify the detached child, not just the
# successful exit of pppd's daemonizing parent.
wan_pppd_start = body(net_ppp, "static int\nlaunch_wan_pppd_locked(")
wan_pppd_identity = body(net_ppp,
    "static enum process_presence\nppp_wan_pppd_start_identity(")
wan_pppd_wait = body(net_ppp,
    "static int\nppp_wan_pppd_start_wait(")
wan_pppd_rollback = body(net_ppp,
    "static int\nppp_wan_pppd_start_rollback(")
pppd_main = read("trunk/user/pppd/ppp-2.4.7/pppd/main.c")
process_pidfile = read("trunk/user/shared/src/process_pidfile.c")
pppd_start_policy = read("trunk/user/rc/src/vpn_client_pppd_start_policy.h")
pppd_start_policy_test = read(
    "trunk/user/rc/src/tests/vpn_client_pppd_start_policy.c"
)
require('#include <process_pidfile.h>' in net_ppp and
        '#include "vpn_client_pppd_start_policy.h"' in net_ppp,
        "WAN PPP start must use shared PID-file identity and bounded readiness policies")
wan_pppd_identity_compact = "".join(wan_pppd_identity.split())
require('process_pidfile_read_identity_argv2(start->pidfile,"pppd",start->options_file,&identity)' in wan_pppd_identity_compact and
        "PROCESS_PRESENCE_UNKNOWN" in wan_pppd_identity and
        "errno > 0 ? errno : EIO" in wan_pppd_identity,
        "WAN PPP readiness must validate the link PID file and preserve unknown-state errors")
require("service_wait_seconds(seconds)" in wan_pppd_wait,
        "WAN PPP readiness must use the bounded EINTR-aware service wait")
wan_pppd_rollback_compact = "".join(wan_pppd_rollback.split())
wan_pppd_rollback_fence = body(net_ppp,
    "static int\nppp_wan_pppd_start_rollback_fence(")
wan_pppd_rollback_stop = body(net_ppp,
    "static int\nppp_wan_pppd_start_rollback_stop(")
require("vpn_client_pppd_start_policy_rollback_after_fence(" in wan_pppd_rollback and
        "if (fence_status != 0)" in wan_pppd_rollback and
        "ppp_wan_session_generation_change(NULL)" in wan_pppd_rollback_fence and
        "kill_services_with_pidfiles_argv2(" in wan_pppd_rollback_stop and
        "pppd stop skipped" in wan_pppd_rollback,
        "WAN PPP rollback must refuse to stop pppd unless callback generation fencing succeeds")
require("test_rollback_fence_failure_never_stops_pppd" in pppd_start_policy_test and
        "test_rollback_stops_only_after_successful_fence" in pppd_start_policy_test,
        "WAN PPP rollback fencing must have failure and success order regressions")
require("kill_services_with_pidfiles_argv2(" in wan_pppd_rollback_stop and
        '"pppd", start->options_file, 0, 5, 1' in wan_pppd_rollback_stop and
        "pidfiles[0] = start->pidfile" in wan_pppd_rollback_stop and
        "pidfiles[1] = NULL" in wan_pppd_rollback_stop and
        "kill_services_with_pidfiles(" not in wan_pppd_rollback_stop,
        "WAN PPP rollback stop must target only the attempted link PID-file identity")
wan_pppd_compact = "".join(wan_pppd_start.split())
require('"/var/run/ppp-wan%d.pid"' in wan_pppd_start and
        'elseif(wan_proto!=IPV4_WAN_PROTO_L2TP){' in wan_pppd_compact and
        "vpn_client_pppd_start_policy_wait_for_identity_with_rollback(" in wan_pppd_compact and
        "ppp_wan_pppd_start_identity" in wan_pppd_compact and
        "ppp_wan_pppd_start_wait" in wan_pppd_compact and
        "ppp_wan_pppd_start_rollback" in wan_pppd_compact,
        "single-WAN PPPoE/PPTP must wait for its own detached link identity")
require(wan_pppd_compact.index("if(launch_status!=0)") <
        wan_pppd_compact.index("vpn_client_pppd_start_policy_wait_for_identity_with_rollback("),
        "WAN PPP readiness must run only after the launcher succeeds")
require('"%sppp-%s.pid"' in pppd_main and
        "write_link_pidfile_record(linkpidfile, (pid_t)pid, ifname)" in pppd_main and
        "process_pidfile_parse_link_record(buffer, used, pid, start_time)" in process_pidfile,
        "checked WAN link PID path must match pppd's linkname record format")
require("PROCESS_PRESENCE_START_PROBE_ATTEMPTS" in pppd_start_policy and
        "process_presence_start_retryable_unknown(" in pppd_start_policy and
        "test_delayed_identity_appearance_is_accepted" in pppd_start_policy_test and
        "test_missing_identity_times_out" in pppd_start_policy_test and
        "test_start_failure_rolls_back_once_and_preserves_original_status" in pppd_start_policy_test,
        "WAN PPP detached readiness must retain bounded-delay, fail-closed and rollback regression coverage")
wan_vpn_push, wan_vpn_pull = workflow.split("  pull_request:", 1)
for path in (
    "trunk/user/rc/src/net_ppp.c",
    "trunk/user/rc/src/vpn_client_pppd_start_policy.h",
    "trunk/user/rc/src/tests/vpn_client_pppd_start_policy.c",
    "trunk/user/pppd/ppp-2.4.7/pppd/main.c",
    "trunk/user/shared/src/process_pidfile.c",
    "trunk/user/shared/src/process_pidfile.h",
    "scripts/check_vpn_server_lifecycle.py",
):
    quoted = "      - '" + path + "'"
    require(wan_vpn_push.count(quoted) >= 1 and wan_vpn_pull.count(quoted) >= 1,
            "VPN workflow must watch direct WAN PPP readiness dependencies: " + path)

# Multi-WAN pppd parents daemonize: verify every generated linkname PID file.
# Rollback remains callback-fenced and cleanup-only runs after all PPPD children stop.
mwan_rollback_fence = body(net_ppp,
    "static int\nppp_wan_multiwan_start_rollback_fence(")
mwan_rollback_stop = body(net_ppp,
    "static int\nppp_wan_multiwan_start_rollback_stop(")
mwan_rollback = body(net_ppp,
    "static int\nppp_wan_multiwan_start_rollback(")
mwan_collect = body(net_ppp,
    "static int\nppp_wan_mwan_collect_link_pidfiles(")
mwan_identity = body(net_ppp,
    "static enum process_presence\nppp_wan_mwan_start_identity(")
mwan_launch = body(net_ppp, "static int\nlaunch_wan_pppd_locked(")
mwan_launch_compact = "".join(mwan_launch.split())
mwan_stop_compact = "".join(mwan_rollback_stop.split())
pidfile_set_policy = read("trunk/user/shared/src/process_pidfile_set_policy.h")
pidfile_set_test = read("trunk/user/shared/src/tests/process_pidfile.c")
pidfile_header = read("trunk/user/shared/src/process_pidfile.h")
pidfile_batch = body(process_pidfile,
    "static enum process_presence\nprocess_pidfile_read_identity_set_internal(")
pidfile_batch_compact = "".join(pidfile_batch.split())
pidfile_identity_validation = body(process_pidfile,
    "static enum process_presence\nprocess_pidfile_read_identity_from_snapshot(")
require("ppp_wan_session_generation_change(NULL)" in mwan_rollback_fence and
        "kill_services(services, 5, 1)" in mwan_rollback_stop,
        "Multi-WAN rollback must separate callback fencing from its PPPD stop")
require("vpn_client_pppd_start_policy_rollback_after_fence(" in mwan_rollback and
        "ppp_wan_multiwan_start_rollback_fence" in mwan_rollback and
        "ppp_wan_multiwan_start_rollback_stop" in mwan_rollback and
        "if (fence_status != 0)" in mwan_rollback and
        "else if (stop_status != 0)" in mwan_rollback and
        "PPPD stop and macvlan cleanup skipped" in mwan_rollback,
        "Multi-WAN rollback must refuse to stop daemons unless callback fencing succeeds")
require("cleanup_status = eval(" in mwan_rollback_stop and
        '"/usr/bin/mwan.sh", "--rc-lifecycle-locked", "--cleanup"' in mwan_rollback_stop and
        mwan_stop_compact.index("kill_services(services,5,1)") <
        mwan_stop_compact.index("cleanup_status=eval("),
        "Multi-WAN cleanup-only mode must run only after all PPPD processes stop")
require("ppp_wan_multiwan_start_rollback(NULL)" in mwan_launch_compact,
        "Multi-WAN launcher failure must use the shared callback-fenced rollback")
require("PPP_WAN_MWAN_MAX_LINKS 255U" in net_ppp and
        'lstat("/tmp/ppp", &directory_status)' in mwan_collect and
        "directory_status.st_uid != 0" in mwan_collect and
        '"/tmp/ppp/options.wan%u"' in mwan_collect and
        "gap_seen" in mwan_collect and
        "options_status.st_uid != 0" in mwan_collect and
        "options_status.st_nlink != 1" in mwan_collect and
        "(options_status.st_mode & 077) != 0" in mwan_collect and
        '"/var/run/ppp-wan%u.pid"' in mwan_collect and
        "options_file_storage" in net_ppp and
        "options_files" in net_ppp and
        "context->options_files[context->count]" in mwan_collect and
        "context->options_file_storage[context->count]" in mwan_collect,
        "Multi-WAN readiness must enumerate only a contiguous private options/PID-file set")
require("count=$((i - 1))" in mwan and
        'options_file="/tmp/ppp/options.wan$count"' in mwan and
        "linkname wan%s\\n" in mwan and
        "ipparam %s" in mwan,
        "mwan.sh must preserve linkname numbering and pass callback ipparam to every PPPD link")
require("process_pidfile_read_identity_argv2_set(" in mwan_identity and
        'context->pidfiles,context->options_files,context->count,"pppd",scan_error' in
        "".join(mwan_identity.split()),
        "Multi-WAN readiness must bind every linkname PID file to its matching options file")
pidfile_batch_first_read = pidfile_batch_compact.index(
    "entries[i].read_result=process_pidfile_read("
)
pidfile_batch_first_scan = pidfile_batch_compact.index("state=ops?")
pidfile_batch_absent_guard = pidfile_batch_compact.index(
    "if(state==PROCESS_PRESENCE_ABSENT){"
)
pidfile_batch_missing_authority = pidfile_batch_compact.index(
    "entries[i].valid&&entries[i].read_result!=0&&entries[i].read_error==ENOENT",
    pidfile_batch_absent_guard,
)
pidfile_batch_retry_flag = pidfile_batch_compact.index(
    "retry_missing_snapshot=1;", pidfile_batch_missing_authority
)
pidfile_batch_retry_guard = pidfile_batch_compact.index(
    "if(retry_missing_snapshot){", pidfile_batch_retry_flag
)
pidfile_batch_refresh_release = pidfile_batch_compact.index(
    "process_snapshot_release(&snapshot);", pidfile_batch_retry_guard
)
pidfile_batch_refresh_scan = pidfile_batch_compact.index(
    "state=ops?", pidfile_batch_retry_guard
)
pidfile_batch_identity_check = pidfile_batch_compact.index(
    "process_pidfile_read_identity_from_snapshot(",
    pidfile_batch_refresh_scan,
)
pidfile_batch_recheck = pidfile_batch_compact.index("if(recheck_needed){")
pidfile_batch_recheck_scan = pidfile_batch_compact.index(
    "(void)(ops?process_inventory_scan_with_ops(process_name,&recheck_snapshot,ops,context):process_inventory_scan(process_name,&recheck_snapshot));",
    pidfile_batch_recheck,
)
pidfile_batch_recheck_confirm = pidfile_batch_compact.index(
    "process_pidfile_confirm_identity_absent(pidfile_paths[i],entries[i].pid,entries[i].start_time,&recheck_snapshot,entries,path_count)",
    pidfile_batch_recheck_scan,
)
pidfile_batch_recheck_release = pidfile_batch_compact.index(
    "process_snapshot_release(&recheck_snapshot);", pidfile_batch_recheck_confirm
)
pidfile_batch_initial_release = pidfile_batch_compact.index(
    "process_snapshot_release(&snapshot);", pidfile_batch_recheck_release
)
pidfile_batch_aggregate = pidfile_batch_compact.index(
    "process_pidfile_set_state_init(&aggregate);", pidfile_batch_initial_release
)
require(pidfile_batch_recheck < pidfile_batch_recheck_scan <
        pidfile_batch_recheck_confirm < pidfile_batch_recheck_release <
        pidfile_batch_initial_release < pidfile_batch_aggregate,
        "Multi-WAN PID absence rechecks must share one post-validation inventory before aggregate state is finalized")
pidfile_batch_state_scans = [
    line for line in pidfile_batch.splitlines()
    if line.lstrip().startswith("state = ops ?")
]
require(pidfile_batch_compact.count("process_inventory_scan(process_name,&snapshot);") == 2 and
        len(pidfile_batch_state_scans) == 2 and
        pidfile_batch.count("validation_state = ops ?") == 1 and
        pidfile_batch_compact.count("process_inventory_scan_with_ops(") == 3 and
        pidfile_batch_compact.count("if(retry_missing_snapshot){") == 1 and
        pidfile_batch_first_read < pidfile_batch_first_scan <
        pidfile_batch_absent_guard < pidfile_batch_missing_authority <
        pidfile_batch_retry_flag < pidfile_batch_retry_guard <
        pidfile_batch_refresh_release < pidfile_batch_refresh_scan <
        pidfile_batch_identity_check and
        "process_identity_validate_with_ops(" in pidfile_identity_validation and
        "process_pidfile_set_state_record(" in pidfile_batch and
        "process_pidfile_set_state_result(" in pidfile_batch,
        "Multi-WAN PID identity batch must reuse one initial procfs snapshot and at most one ENOENT-gated shared refresh")
require("process_pidfile_batch_pid_is_authorized(" in process_pidfile and
        "process_pidfile_batch_pid_is_authorized(entries,entry_count,snapshot->items[i].pid,snapshot->items[i].start_time)" in "".join(process_pidfile.split()),
        "Multi-WAN PID batch rechecks must authorize sibling processes only by validated PID/start-time authority")
require("const char *const expected_argv2[]" in process_pidfile and
        "strcmp(pidfile_paths[i],pidfile_paths[j])==0" in pidfile_batch_compact and
        "strcmp(expected_argv2[i],expected_argv2[j])==0" in pidfile_batch_compact and
        "entries[i].pid==entries[j].pid" in pidfile_batch_compact and
        "snapshot.count>path_count" in pidfile_batch_compact and
        "process_identity_argv2_matches(&identity,expected_argv2[i])" in pidfile_batch_compact and
        "process_identity_validate_with_ops(process_name,&identity,ops,context)" in pidfile_batch_compact,
        "Multi-WAN batch identity validation must enforce a unique PID/options bijection and revalidate argv[2]")
require("state->permanent_error" in pidfile_set_policy and
        "state->saw_retryable_unknown" in pidfile_set_policy and
        "error == EAGAIN" in pidfile_set_policy and
        "test_process_pidfile_set_state_policy" in pidfile_set_test and
        "assert(error == EACCES && errno == EACCES)" in pidfile_set_test,
        "PID identity aggregation must keep permanent errors above retryable EAGAIN")
require("process_pidfile_read_identity_set(" in pidfile_header and
        "process_pidfile_read_identity_set(" in process_pidfile and
        "process_pidfile_read_identity_argv2_set(" in pidfile_header and
        "process_pidfile_read_identity_argv2_set(" in process_pidfile and
        "process_pidfile_read_identity_argv2_set_with_ops(" in pidfile_header and
        "test_process_pidfile_argv2_identity_set" in pidfile_set_test,
        "Shared PID-file API and fake-proc tests must expose per-link argv[2] set validation")
require("ppp_wan_mwan_collect_link_pidfiles(&mwan_start_context)" in mwan_launch_compact and
        "ppp_wan_mwan_start_identity" in mwan_launch_compact and
        "ppp_wan_multiwan_start_rollback" in mwan_launch_compact and
        "vpn_client_pppd_start_policy_wait_for_identity_with_rollback(" in mwan_launch_compact,
        "Multi-WAN launch success must verify each detached link and roll back failures")
mwan_vpn_push, mwan_vpn_pull = workflow.split("  pull_request:", 1)
require("trunk/user/shared/src/process_pidfile_set_policy.h" in mwan_vpn_push and
        "trunk/user/shared/src/process_pidfile_set_policy.h" in mwan_vpn_pull,
        "VPN workflow must watch the PID identity-set aggregation policy")
print("Multi-WAN detached-child readiness and callback-fenced rollback contract: PASS")

print("direct WAN PPP detached-child readiness and scoped rollback contract: PASS")

# stop_vpn_server_locked returns -1 and exposes the failing process/daemon
# stop through errno. Keep those errors intact after diagnostic logging.
server_stop_errno_body = "".join(
    body(vpn, "stop_vpn_server_locked(void)").split()
)
for diagnostic in (
    "refusingVPNserverteardown:daemonorclientPPPidentityisunknown/active(errno=%d)",
    "refusingVPNservercleanupbecauseOpenVPNstopisincomplete(errno=%d)",
):
    log_at = server_stop_errno_body.index(diagnostic)
    restore_at = server_stop_errno_body.index(
        "rc_service_lifecycle_restore_errno(saved_errno);", log_at
    )
    return_at = server_stop_errno_body.index("return-1;", restore_at)
    require(log_at < restore_at < return_at,
            "VPN server stop must preserve errno after diagnostic logging")
