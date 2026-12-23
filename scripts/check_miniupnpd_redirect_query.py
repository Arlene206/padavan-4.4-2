#!/usr/bin/env python3
"""Bind fail-closed query policy to MiniUPnP allocation and deletion callers."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
PROC_POLICY = (BASE / "miniupnpd_procfs_port_policy.h").read_text()
PROC_TEST = (BASE / "tests/miniupnpd_procfs_port_policy_test.c").read_text()
PORT = (BASE / "portinuse.c").read_text()
NATPMP = (BASE / "natpmp.c").read_text()
PCP = (BASE / "pcpserver.c").read_text()
REDIRECT = (BASE / "upnpredirect.c").read_text()
DAEMON = (BASE / "miniupnpd.c").read_text()
CLEANUP_POLICY = (BASE / "miniupnpd_redirect_cleanup_policy.h").read_text()
CLEANUP_TEST = (BASE / "tests/miniupnpd_redirect_cleanup_policy_test.c").read_text()
SOAP = (BASE / "upnpsoap.c").read_text()
DESC = (BASE / "upnpdescgen.c").read_text()
POLICY = (BASE / "miniupnpd_redirect_query_policy.h").read_text()
WORKFLOW = (ROOT / ".github/workflows/miniupnpd-config-stability.yml").read_text()
MAKE_NFT = (BASE / "Makefile.linux_nft").read_text()
MAKE_IPT = (BASE / "Makefile.linux").read_text()

def function_body(source, signature):
    """Return one C function including its outer braces."""
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for offset in range(opening, len(source)):
        if source[offset] == "{":
            depth += 1
        elif source[offset] == "}":
            depth -= 1
            if depth == 0:
                return source[start:offset + 1]
    raise ValueError("unterminated C function: " + signature)


assert "MINIUPNPD_PORT_PROBE_UNKNOWN" in POLICY
assert "return result < 0 && query_errno != ENOENT;" in POLICY
assert "query_errno != 0" not in POLICY
assert "struct miniupnpd_natpmp_delete_plan" in POLICY
assert "new_capacity <= plan->count" in POLICY
assert '#include "miniupnpd_redirect_query_policy.h"' in PORT
assert "lookup_result = get_nat_redirect_rule(" in PORT
assert "miniupnpd_redirect_query_is_backend_error(lookup_result, lookup_errno)" in PORT
assert "if (ferror(f) && scan_error == 0)" in PORT
assert "if (fclose(f) != 0 && scan_error == 0)" in PORT
assert 'strstr(line, "local_address") == NULL' in PORT
assert "miniupnpd_procfs_parse_socket_line(line, &local_addr" in PORT
assert "strchr(line, '\\n') == NULL && !feof(f)" in PORT
assert "scan_error != 0" in PORT and "errno = scan_error;" in PORT
assert "strlen(address_text) != 8" in PROC_POLICY
assert "strlen(port_text) != 4" in PROC_POLICY
assert "line[consumed] != '\\0'" in PROC_POLICY
assert "[0] = (unsigned char)octets[0]" in PROC_POLICY
assert "[3] = (unsigned char)octets[3]" in PROC_POLICY
assert "line[0] == '\\0'" in PORT
assert "line[consumed]" in PROC_POLICY
assert "test_malformed_and_truncated_rows_fail_closed" in PROC_TEST
assert "test_wildcard_udp_endpoint" in PROC_TEST

# A missing interface address makes local-socket ownership ambiguous; it is
# not a reason to fall back to 0.0.0.0 and declare the port available.
interface_lookup = PORT.index("errno = 0;")
interface_guard_end = PORT.index('syslog(LOG_DEBUG, "Check protocol', interface_lookup)
interface_guard = PORT[interface_lookup:interface_guard_end]
assert "int address_errno = errno ? errno : EIO;" in interface_guard
assert "errno = address_errno;" in interface_guard
assert "return -1;" in interface_guard
assert "ip_addr.s_addr = 0;" not in interface_guard
assert "f = fopen(" not in interface_guard

assert '#include "miniupnpd_redirect_query_policy.h"' in NATPMP
assert "upnp_redirect(NULL, eport, senderaddrstr, iport," in NATPMP
nat_delete_start = NATPMP.index("if(lifetime == 0)")
nat_delete_scan_start = NATPMP.index("lookup_result = get_redirect_rule_by_index(", nat_delete_start)
nat_delete_apply_start = NATPMP.index("if (snapshot_complete && resp[3] == 0)", nat_delete_scan_start)
nat_delete_reset = NATPMP.index("miniupnpd_natpmp_delete_plan_reset(&delete_plan)", nat_delete_apply_start)
nat_delete_scan = NATPMP[nat_delete_scan_start:nat_delete_apply_start]
nat_delete_apply = NATPMP[nat_delete_apply_start:nat_delete_reset]
assert "miniupnpd_redirect_query_is_backend_error(lookup_result, errno)" in nat_delete_scan
nat_delete_scan_compact = "".join(nat_delete_scan.split())
assert "miniupnpd_natpmp_delete_plan_append(&delete_plan,eport2,proto2)" in nat_delete_scan_compact
assert "miniupnpd_natpmp_delete_mapping_matches(proto2,iport2,proto,iport)" in nat_delete_scan_compact
assert "((iport == 0) || ((iport == iport2) && (proto == proto2)))" not in nat_delete_scan
assert "miniupnpd_natpmp_delete_mapping_matches" in POLICY
assert "miniupnpd_natpmp_delete_mapping_is_owned" in POLICY
assert "miniupnpd_natpmp_description_is_owned(desc)" in nat_delete_scan_compact

# inet_ntop() failure must not fall through and read/log the uninitialized
# sender address or use it as a firewall mapping destination.
natpmp_handler = function_body(NATPMP, "ProcessIncomingNATPMPPacket(")
assert "char senderaddrstr[16] = { 0 };" in natpmp_handler
inet_ntop_at = natpmp_handler.index("if(!inet_ntop(AF_INET")
request_log_at = natpmp_handler.index('syslog(LOG_INFO, "NAT-PMP request received from')
inet_ntop_failure = natpmp_handler[inet_ntop_at:request_log_at]
assert "address_errno = errno ? errno : EIO;" in inet_ntop_failure
assert "errno = address_errno;" in inet_ntop_failure
assert "return;" in inet_ntop_failure

assert "miniupnpd_natpmp_description_is_owned" in POLICY
assert "miniupnpd_natpmp_existing_mapping_matches" in POLICY
assert "miniupnpd_natpmp_clear_failed_mapping_fields" in POLICY
assert "test_natpmp_failed_response_clears_unassigned_fields" in (BASE / "tests/miniupnpd_redirect_query_policy_test.c").read_text()
assert "test_natpmp_existing_mapping_retry_identity" in (BASE / "tests/miniupnpd_redirect_query_policy_test.c").read_text()
description_lookup = NATPMP.index(
    "lookup_result = get_redirect_rule_by_index(", nat_delete_start
)
description_init = NATPMP.rfind("desc[0] = '\\0';", nat_delete_start,
                                description_lookup)
assert description_init >= nat_delete_start
assert description_init < description_lookup
assert "memcmp(desc, \"NAT-PMP\", 7)" not in nat_delete_scan
assert "unauthorized_mapping = 1" in nat_delete_scan
assert "miniupnpd_natpmp_delete_mapping_is_owned(client_matches,natpmp_mapping)" in nat_delete_scan_compact
assert "resp[3] = 2" in nat_delete_apply
assert "_upnp_delete_redir(" not in nat_delete_scan
assert "snapshot_complete = 0" in nat_delete_scan
assert "miniupnpd_natpmp_delete_plan_apply(" in nat_delete_apply
assert "natpmp_delete_mapping_callback" in nat_delete_apply
assert "failure_count" not in nat_delete_apply
assert "resp[3] = 3" in nat_delete_apply
delete_callback = function_body(
    NATPMP, "natpmp_delete_mapping_callback(void *context, unsigned short eport,"
)
assert "_upnp_delete_redir(eport, proto)" in delete_callback
assert "errno = saved_errno;" in delete_callback
plan_apply = " ".join(function_body(
    POLICY, "miniupnpd_natpmp_delete_plan_apply("
).split())
assert "for (i = 0; i < plan->count; i++)" in plan_apply
assert "if (callback_status < 0)" in plan_apply
assert "first_errno = callback_errno" in plan_apply
assert "failures++;" in plan_apply
assert "break;" not in plan_apply
assert "test_natpmp_delete_plan_attempts_every_mapping_after_failures" in " ".join(
    (BASE / "tests/miniupnpd_redirect_query_policy_test.c").read_text().split()
)
assert "miniupnpd_natpmp_delete_plan_reset(&delete_plan)" in NATPMP

# Failed NAT-PMP mapping responses must not echo an unassigned suggestion.
response_normalize = NATPMP.index(
    "miniupnpd_natpmp_clear_failed_mapping_fields(resp[3], &eport, &lifetime);"
)
public_port_write = NATPMP.index("WRITENU16(resp+10, eport)", response_normalize)
lease_write = NATPMP.index("WRITENU32(resp+12, lifetime)", response_normalize)
assert response_normalize < public_port_write < lease_write
failed_fields = function_body(POLICY, "miniupnpd_natpmp_clear_failed_mapping_fields(")
assert "if (result_code == 0)" in failed_fields
assert "*external_port = 0;" in failed_fields
assert "*lifetime = 0;" in failed_fields

# NAT-PMP §3.3 retransmissions must recover an existing internal endpoint
# before trying the suggested external port again after a lost acknowledgement.
renewal_case = NATPMP.index("case 1:\t/* UDP port mapping request */")
renewal_start = NATPMP.index("} else { /* iport > 0 && lifetime > 0 */", renewal_case)
renewal_end = NATPMP.index("WRITENU16(resp+8, iport)", renewal_start)
renewal = NATPMP[renewal_start:renewal_end]
renewal_compact = "".join(renewal.split())
assert "get_redirect_rule_by_index(" in renewal
assert "miniupnpd_natpmp_existing_mapping_matches(" in renewal
assert "miniupnpd_redirect_query_is_backend_error(mapping_lookup_result,mapping_lookup_errno)" in renewal_compact
assert "miniupnpd_natpmp_description_is_owned(mapping_desc)" in renewal_compact
assert "mapping_iaddr[sizeof(mapping_iaddr)-1]='\\0';" in renewal_compact
assert "mapping_desc[sizeof(mapping_desc)-1]='\\0';" in renewal_compact
assert "mapping_rhost[sizeof(mapping_rhost)-1]='\\0';" in renewal_compact
assert renewal.index("get_redirect_rule_by_index(") < renewal.index("if(eport==0)")
assert renewal.index("if(eport==0)") < renewal.index("while(resp[3] == 0)")
existing = renewal[renewal.index("if (existing_mapping_found)"):renewal.index("} else if (resp[3] == 0)")]
assert "check_upnp_rule_against_permissions(" in existing
assert "else if (existing_mapping_owned)" in existing
assert "mapping_timestamp" not in renewal
assert "mapping_rhost[0] ? mapping_rhost : NULL" in existing
assert "mapping_desc, lifetime);" in existing
assert "resp[3] = 3" in existing
assert "if (mapping_lookup_errno == 0)" in renewal
assert "mapping table index overflow" in renewal
allocation_start = renewal.index("while(resp[3] == 0)")
allocation = renewal[allocation_start:]
assert "upnp_redirect(NULL, eport, senderaddrstr, iport," in allocation
assert '(proto==IPPROTO_TCP)?"TCP":"UDP"' in allocation
assert "desc, lifetime);" in allocation
assert "errno = 0;" in allocation[:allocation.index("r = upnp_redirect(")]
assert "miniupnpd_natpmp_redirect_result_is_retryable(r)" in allocation
failure_at = allocation.index("} else if (r < 0)")
failure_end = allocation.index("break;", failure_at)
failure_block = allocation[failure_at:failure_end]
assert "if (errno == 0) errno = EIO;" in " ".join(failure_block.split())
assert "if (r == -3)" in allocation
assert "upnp_redirect_internal(" not in renewal
assert "_upnp_delete_redir(" not in renewal
assert "get_redirect_rule(ext_if_name, eport, proto," not in renewal
assert "miniupnpd_lease_expiry_now(lifetime, &timestamp)" not in renewal
assert "CHECK_PORTINUSE" not in renewal
assert "return result == -2 || result == -4;" in POLICY

assert '#include "miniupnpd_redirect_query_policy.h"' in PCP
assert "miniupnpd_port_probe_status(" in PCP
assert "miniupnpd_redirect_query_is_backend_error(r, errno)" in PCP
create_start = PCP.index("static int CreatePCPMap_NAT")
create_end = PCP.index("static int CreatePCPMap_FW", create_start)
create_body = PCP[create_start:create_end]
assert create_body.index("miniupnpd_redirect_query_is_backend_error(r, errno)") < create_body.index("upnp_redirect_internal(")
delete_start = PCP.index("static void DeletePCPMap")
delete_end = PCP.index("static int ValidatePCPMsg", delete_start)
delete_body = PCP[delete_start:delete_end]
assert "lookup_result = get_redirect_rule_by_index(" in delete_body
assert "miniupnpd_redirect_query_is_backend_error(lookup_result, errno)" in delete_body
assert delete_body.index("miniupnpd_redirect_query_is_backend_error(lookup_result, errno)") < delete_body.index("_upnp_delete_redir(")

assert '#include "miniupnpd_redirect_query_policy.h"' in REDIRECT
redirect_lookup = REDIRECT.index("miniupnpd_redirect_query_is_backend_error(r, errno)")
redirect_map = REDIRECT.index("if(r == 0)", redirect_lookup)
assert redirect_lookup < redirect_map
assert "miniupnpd_port_probe_status(" in REDIRECT
assert "MINIUPNPD_PORT_PROBE_UNKNOWN" in REDIRECT

# The control socket must distinguish an explicit end-of-table from an
# incomplete backend snapshot and must not leak stale errno into the query.
details_start = REDIRECT.index("write_ruleset_details(int s)")
details_end = REDIRECT.index("\n#endif", details_start)
details = REDIRECT[details_start:details_end]
details_lookup = details.index("lookup_result = get_redirect_rule_by_index(")
details_errno = details.index("lookup_errno = errno;", details_lookup)
details_check = details.index("miniupnpd_redirect_query_is_backend_error(", details_errno)
details_errno_reset = details.index("errno = 0;")
assert details_errno_reset < details_lookup < details_errno < details_check
assert "Ruleset incomplete after %d entries:" in details
assert "lookup_errno ? lookup_errno : EIO" in details
assert "strerror(error_number)" in details
assert "if (n >= (int)sizeof(buffer))" in details

# Expiry cleanup retries incomplete scans/deletes and retains failed rows.
snapshot_start = REDIRECT.index("get_upnp_rules_state_list(int max_rules_number_target)")
snapshot_end = REDIRECT.index("remove_unused_rules(struct rule_state * list)", snapshot_start)
snapshot = REDIRECT[snapshot_start:snapshot_end]
assert "miniupnpd_redirect_cleanup_retry_timestamp(" in snapshot
assert "saved_errno = errno ? errno : ENOMEM;" in snapshot
assert "if (snapshot_failed || allocation_failed)" in snapshot
assert "delete_status = _upnp_delete_redir(tmp->eport, tmp->proto);" in snapshot
assert "if (delete_status >= 0)" in snapshot
assert "cleanup_failed = 1;" in snapshot
assert "retry scheduled" in snapshot
assert "if (cleanup_failed)" in snapshot
assert "MINIUPNPD_REDIRECT_CLEANUP_RETRY_SECONDS 60U" in CLEANUP_POLICY
assert "test_expiry_cleanup_retry_preserves_earlier_deadline" in CLEANUP_TEST
expiry_call = DAEMON.index("expired_rule_list = get_upnp_rules_state_list(0);")
expiry_next = DAEMON.index("expired_rule_next = expired_rule_list->next;", expiry_call)
expiry_free = DAEMON.index("free(expired_rule_list);", expiry_next)
assert expiry_call < expiry_next < expiry_free

# Both indexed and keyed wrappers treat only explicit ENOENT as a clean miss.
keyed_start = REDIRECT.index("upnp_get_redirection_infos(unsigned short")
keyed_end = REDIRECT.index("\nint\nupnp_get_redirection_infos_by_index", keyed_start)
keyed_lookup = REDIRECT[keyed_start:keyed_end]
assert "miniupnpd_redirect_query_is_backend_error(r, errno)" in keyed_lookup
assert "if (errno == 0)" in keyed_lookup and "errno = EIO;" in keyed_lookup

indexed_start = REDIRECT.index("upnp_get_redirection_infos_by_index(")
indexed_end = REDIRECT.index("/* called from natpmp.c too */", indexed_start)
indexed_lookup = REDIRECT[indexed_start:indexed_end]
assert "miniupnpd_redirect_query_is_backend_error(r, errno)" in indexed_lookup
assert "if (errno == 0)" in indexed_lookup and "errno = EIO;" in indexed_lookup

# DeletePortMapping checks existence in every mode and must never convert an
# unclassified delete failure (including errno==0) into UPnP 714.
soap_start = SOAP.index("DeletePortMapping(struct upnphttp")
soap_end = SOAP.index("/* DeletePortMappingRange", soap_start)
soap_delete = SOAP[soap_start:soap_end]
soap_lookup = soap_delete.index("r = upnp_get_redirection_infos(")
soap_delete_call = soap_delete.index("r = upnp_delete_redirection(")
assert soap_lookup < soap_delete_call
assert soap_delete.index("if (GETFLAG(SECUREMODEMASK))") > soap_lookup
assert "if (r == -1 && errno == ENOENT)" in soap_delete
assert "if (errno == ENOENT)" in soap_delete[soap_delete_call:]
assert "errno != 0 && errno != ENOENT" not in soap_delete[soap_delete_call:]

# Every redirection-info caller must distinguish a buffer contract failure
# from a missing mapping; list actions must abort rather than return partial XML.
specific_start = SOAP.index("GetSpecificPortMappingEntry(struct upnphttp")
specific_call = SOAP.index("r = upnp_get_redirection_infos(", specific_start)
specific_error = SOAP.index("if (r == UPNP_REDIRECTION_INFO_CLOCK_ERROR", specific_call)
specific_missing = SOAP.index("else if(r < 0)", specific_error)
specific_status = SOAP[specific_error:specific_missing]
assert "UPNP_REDIRECTION_INFO_BUFFER_ERROR" in specific_status
assert "UPNP_REDIRECTION_INFO_BACKEND_ERROR" in specific_status

list_start = SOAP.index("GetListOfPortMappings(struct upnphttp")
list_call = SOAP.index("r = upnp_get_redirection_infos(port_list[i]", list_start)
list_error = SOAP.index("if (r == UPNP_REDIRECTION_INFO_CLOCK_ERROR", list_call)
list_success = SOAP.index("if (r == 0)", list_error)
list_status = SOAP[list_error:list_success]
assert "UPNP_REDIRECTION_INFO_BUFFER_ERROR" in list_status
assert "UPNP_REDIRECTION_INFO_BACKEND_ERROR" in list_status
assert list_error < list_success

assert "mapping_count = upnp_get_portmapping_number_of_entries();" in DESC
assert "if (mapping_count < 0)" in DESC

for makefile in (MAKE_NFT, MAKE_IPT):
    assert "portinuse.o natpmp.o pcpserver.o upnpredirect.o: miniupnpd_redirect_query_policy.h" in makefile
    assert "upnpredirect.o: miniupnpd_redirect_cleanup_policy.h" in makefile
for path in (
    "trunk/user/miniupnpd/miniupnpd-2.x/portinuse.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_procfs_port_policy.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/tests/miniupnpd_procfs_port_policy_test.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/natpmp.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/pcpserver.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/upnpredirect.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/upnpdescgen.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_redirect_query_policy.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/tests/miniupnpd_redirect_query_policy_test.c",
    "scripts/check_miniupnpd_redirect_query.py",
):
    assert WORKFLOW.count(f'      - "{path}"') == 2, path

print("MiniUPnP redirect-query fail-closed caller contract: PASS")
