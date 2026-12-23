#!/usr/bin/env python3
import re
from pathlib import Path

BASE = Path("trunk/user/miniupnpd/miniupnpd-2.x")
SOAP = (BASE / "upnpsoap.c").read_text()
REDIRECT = (BASE / "upnpredirect.c").read_text()
NATPMP = (BASE / "natpmp.c").read_text()
PCP = (BASE / "pcpserver.c").read_text()
PINHOLE = (BASE / "upnppinhole.c").read_text()
DAEMON = (BASE / "miniupnpd.c").read_text()
POLICY = (BASE / "miniupnpd_text_policy.h").read_text()
LEASE_TIME_POLICY = (BASE / "miniupnpd_lease_time_policy.h").read_text()
PROTOCOL_POLICY = (BASE / "miniupnpd_redirect_protocol_policy.h").read_text()
TEST = (BASE / "tests/miniupnpd_text_policy_test.c").read_text()
WORKFLOW = Path(".github/workflows/miniupnpd-text-input-policy.yml").read_text()


def function_body(source, marker):
    start = source.find(marker)
    assert start >= 0, f"missing function marker: {marker}"
    brace = source.find("{", start + len(marker))
    assert brace >= 0, f"missing function body: {marker}"
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError(f"unterminated function: {marker}")


lease_loader = function_body(REDIRECT, "int\nreload_from_lease_file()")
assert "char *eport_field, *iport_field, *timestamp_field;" in lease_loader
assert "size_t line_length, eport_length, iport_length, timestamp_length;" in lease_loader
assert "unsigned int numeric_value;" in lease_loader
assert "int line_status;" in lease_loader
assert "miniupnpd_lease_time_policy.h" in DAEMON
tomato_save = " ".join(function_body(DAEMON, "tomato_save(const char *fname)").split())
assert "miniupnpd_tomato_lease_description_is_serializable" in POLICY
tomato_description_guard = "miniupnpd_tomato_lease_description_is_serializable( desc, sizeof(desc))"
assert tomato_description_guard in tomato_save
assert tomato_save.index(tomato_description_guard) < tomato_save.index("fprintf(f,")
assert "test_tomato_lease_description_serialization" in TEST
assert "description[0] = '\\0';" in TEST

assert "UPNP_REDIRECTION_INFO_CLOCK_ERROR" in (BASE / "upnpredirect.h").read_text()
assert "return UPNP_REDIRECTION_INFO_CLOCK_ERROR;" in function_body(REDIRECT, "upnp_get_redirection_infos(unsigned short eport")
assert "return UPNP_REDIRECTION_INFO_CLOCK_ERROR;" in function_body(REDIRECT, "upnp_get_redirection_infos_by_index(int index")
specific_lookup = function_body(SOAP, "GetSpecificPortMappingEntry(struct upnphttp")
generic_lookup = function_body(SOAP, "GetGenericPortMappingEntry(struct upnphttp")
mapping_list = function_body(SOAP, "GetListOfPortMappings(struct upnphttp")
assert "r == UPNP_REDIRECTION_INFO_CLOCK_ERROR" in specific_lookup
assert "r == UPNP_REDIRECTION_INFO_CLOCK_ERROR" in generic_lookup
assert "r == UPNP_REDIRECTION_INFO_CLOCK_ERROR" in mapping_list
assert 'SoapError(h, 501, "ActionFailed")' in specific_lookup
assert 'SoapError(h, 501, "ActionFailed")' in generic_lookup
assert "free(port_list);" in mapping_list and "free(body);" in mapping_list

tomato_load = function_body(DAEMON, "tomato_load(void)")
assert "miniupnpd_lease_expiry_now(leaseduration, &timestamp)" in tomato_save
assert "result == UPNP_REDIRECTION_INFO_CLOCK_ERROR" in tomato_save
assert "if (save_ok && rename(tmp, fname) < 0)" in tomato_save
assert "time(NULL) + leaseduration" not in tomato_save
assert "miniupnpd_lease_time_to_uint(time(NULL), &current_time)" in tomato_load
tomato_line_loop = "while ((line_status = miniupnpd_text_read_bounded_line("
assert tomato_line_loop in tomato_load
assert tomato_load.index("miniupnpd_lease_time_to_uint(time(NULL), &current_time)") < tomato_load.index(tomato_line_loop)
assert "skipping saved UPnP mappings" in tomato_load
assert "miniupnpd_tomato_lease_record_parse" in POLICY
assert "miniupnpd_text_read_bounded_line(" in tomato_load
assert "miniupnpd_tomato_lease_record_parse(" in tomato_load
assert "sscanf(" not in tomato_load
assert "MINIUPNPD_TEXT_LINE_INVALID" in tomato_load
assert "MINIUPNPD_TEXT_LINE_ERROR" in tomato_load
assert "test_tomato_lease_record_parser_rejects_malformed_fields" in TEST
assert "miniupnpd_tomato_lease_record_parse" in POLICY
assert "miniupnpd_text_read_bounded_line(" in tomato_load
assert "miniupnpd_tomato_lease_record_parse(" in tomato_load
assert "sscanf(" not in tomato_load
assert "MINIUPNPD_TEXT_LINE_INVALID" in tomato_load
assert "MINIUPNPD_TEXT_LINE_ERROR" in tomato_load
assert "test_tomato_lease_record_parser_rejects_malformed_fields" in TEST

assert "return UPNP_REDIRECTION_INFO_CLOCK_ERROR;" in function_body(REDIRECT, "upnp_get_redirection_infos_by_index(int index")

assert "miniupnpd_lease_time_policy.h" in PINHOLE
assert "miniupnpd_lease_remaining_now" in LEASE_TIME_POLICY
pinhole_add = function_body(PINHOLE, "upnp_add_inboundpinhole(const char * raddr")
pinhole_info = function_body(PINHOLE, "upnp_get_pinhole_info(unsigned short uid")
pinhole_update = function_body(PINHOLE, "upnp_update_inboundpinhole(unsigned short uid")
assert "upnp_update_inboundpinhole(*uid, leasetime)" in pinhole_add
assert "upnp_update_inboundpinhole(*uid, timestamp)" not in pinhole_add
assert "miniupnpd_lease_expiry_now(leasetime, &timestamp)" in pinhole_add
assert pinhole_add.index("upnp_find_inboundpinhole(") < pinhole_add.index("miniupnpd_lease_expiry_now(leasetime, &timestamp)")
assert "miniupnpd_lease_remaining_now(timestamp, leasetime)" in pinhole_info
assert "miniupnpd_lease_expiry_now(leasetime, &timestamp)" in pinhole_update
assert pinhole_update.index("miniupnpd_lease_expiry_now(leasetime, &timestamp)") < pinhole_update.index("update_pinhole(uid, timestamp)")
assert "time(NULL) + leasetime" not in pinhole_add + pinhole_update

assert "miniupnpd_lease_time_policy.h" in NATPMP
assert "miniupnpd_lease_time_policy.h" in PCP
assert "miniupnpd_lease_expiry_now" in LEASE_TIME_POLICY
natpmp_handler = function_body(NATPMP, "void ProcessIncomingNATPMPPacket(")
# Positive-lifetime NAT-PMP creation/renewal delegates lease validation and
# rollback to upnp_redirect(), avoiding a delete-first replacement gap.
natpmp_redirect_call = "upnp_redirect(NULL, eport, senderaddrstr, iport,"
assert natpmp_redirect_call in natpmp_handler
renewal_start = natpmp_handler.index("while(resp[3] == 0)", natpmp_handler.index("case 1:\\t/* UDP port mapping request */"))
renewal_end = natpmp_handler.index("WRITENU16(resp+8, iport)", renewal_start)
natpmp_renewal = natpmp_handler[renewal_start:renewal_end]
assert "desc, lifetime);" in natpmp_renewal
assert "miniupnpd_lease_expiry_now(lifetime, &timestamp)" not in natpmp_renewal
assert "upnp_redirect_internal(" not in natpmp_renewal
assert "_upnp_delete_redir(" not in natpmp_renewal
assert "timestamp = time(NULL) + lifetime" not in natpmp_renewal
pcp_peer_nat = function_body(PCP, "static int CreatePCPPeer_NAT(")
pcp_map_nat = function_body(PCP, "static int CreatePCPMap_NAT(")
pcp_expiry_guard = "miniupnpd_lease_expiry_now(pcp_msg_info->lifetime, &timestamp)"
assert pcp_expiry_guard in pcp_peer_nat
assert pcp_peer_nat.index(pcp_expiry_guard) < pcp_peer_nat.index("FillSA(")
assert pcp_expiry_guard in pcp_map_nat
assert pcp_map_nat.index(pcp_expiry_guard) < pcp_map_nat.index("do {")
assert "time(NULL) + pcp_msg_info->lifetime" not in pcp_peer_nat + pcp_map_nat

assert '#include "miniupnpd_lease_time_policy.h"' in REDIRECT
expiry_wrapper = function_body(REDIRECT, "miniupnpd_set_lease_expiry(unsigned int leaseduration")
remaining_wrapper = function_body(REDIRECT, "miniupnpd_get_lease_remaining(unsigned int timestamp")
assert "miniupnpd_lease_expiry_from_time(" in expiry_wrapper
assert "miniupnpd_lease_remaining_from_time(" in remaining_wrapper
assert expiry_wrapper.index("errno = 0;") < expiry_wrapper.index("current_time = time(NULL);")
assert remaining_wrapper.index("errno = 0;") < remaining_wrapper.index("current_time = time(NULL);")
assert "miniupnpd_lease_time_to_uint" in LEASE_TIME_POLICY
assert "wide_value > (unsigned long long)UINT_MAX" in LEASE_TIME_POLICY
redirect_create = function_body(REDIRECT, "upnp_redirect(const char * rhost")
assert redirect_create.count("miniupnpd_set_lease_expiry(leaseduration, &timestamp)") == 2
specific_info = function_body(REDIRECT, "upnp_get_redirection_infos(unsigned short eport")
indexed_info = function_body(REDIRECT, "upnp_get_redirection_infos_by_index(int index")
assert "miniupnpd_get_lease_remaining(timestamp, leaseduration)" in specific_info
assert "miniupnpd_get_lease_remaining(timestamp, leaseduration)" in indexed_info
assert "time_t current_time;" not in specific_info
assert "time_t current_time;" not in indexed_info
rule_cleanup = function_body(REDIRECT, "get_upnp_rules_state_list(int max_rules_number_target)")
assert "errno = 0;" in rule_cleanup
rule_clock_guard = "if (miniupnpd_lease_time_to_uint(time(NULL), &current_time) != 0)"
assert rule_clock_guard in rule_cleanup
rule_cleanup_compact = " ".join(rule_cleanup.split())
rule_scan = rule_cleanup.index("for (;;)")
rule_scan_compact = rule_cleanup_compact.index("for (;;)")
lookup_call = rule_cleanup_compact.index(
    "lookup_result = get_redirect_rule_by_index(", rule_scan_compact
)
assert rule_cleanup_compact.index("errno = 0;", rule_scan_compact) < lookup_call
clock_failure = rule_cleanup[rule_cleanup.index(rule_clock_guard):rule_scan]
assert rule_cleanup.index("errno = 0;") < rule_cleanup.index(rule_clock_guard) < rule_scan
assert "saved_errno = errno ? errno : EIO;" in clock_failure
assert "could not read a valid system time; skipping UPnP rule cleanup" in clock_failure
assert "free(tmp);" not in clock_failure
assert "errno = saved_errno;" in clock_failure
assert "return 0;" in clock_failure
assert rule_cleanup.index("nextruletoclean_timestamp = 0;") < rule_cleanup.index(rule_clock_guard)
initial_allocation = rule_cleanup.index("tmp = malloc(sizeof(struct rule_state))")
assert rule_cleanup.index(rule_clock_guard) < initial_allocation
assert '#include "miniupnpd_text_policy.h"' in SOAP
assert '#include "miniupnpd_text_policy.h"' in REDIRECT
assert "miniupnpd_safe_isspace(rem_host[0])" in SOAP
assert "while(isspace(rem_host[0]))" not in SOAP
assert "miniupnpd_trim_delimited_text(" in lease_loader
assert "miniupnpd_text_read_bounded_line(" in lease_loader
lease_clock_guard = "if (miniupnpd_lease_time_to_uint(time(NULL), &current_time) != 0)"
assert lease_clock_guard in lease_loader
lease_stage_create = "miniupnpd_lease_replay_stage_create("
assert lease_stage_create in lease_loader
assert "unlink(lease_file)" not in lease_loader
assert lease_loader.index(lease_clock_guard) < lease_loader.index(lease_stage_create)
assert "errno = 0;" in lease_loader
assert "could not read a valid system time before lease replay" in lease_loader
assert "miniupnpd_text_parse_positive_uint_field(" in lease_loader
assert "miniupnpd_text_parse_uint_field(" in lease_loader
assert "USHRT_MAX" in lease_loader
assert "UINT_MAX" in lease_loader
assert "strcasecmp(proto, \"TCP\")" in lease_loader
assert "strcasecmp(proto, \"UDP\")" in lease_loader
assert re.search(r"(?<![A-Za-z0-9_])atoi\s*\(", lease_loader) is None
assert "strtoul(" not in lease_loader
assert "MINIUPNPD_TEXT_LINE_INVALID" in lease_loader
assert "MINIUPNPD_TEXT_LINE_ERROR" in lease_loader
assert "ignoring overlong or NUL-containing lease file record" in lease_loader
assert "miniupnpd_text_read_bounded_line" in POLICY
assert "miniupnpd_text_parse_uint_field" in POLICY
assert "digit > maximum" in POLICY
assert "if (ch == '\\0')" in POLICY
assert "if (ch == '\\n')" in POLICY
assert "while ((ch = fgetc(stream)) != EOF)" in POLICY
assert "line, sizeof(line), (size_t)(desc - line)" in lease_loader
assert "if (desc == NULL)" in lease_loader
for unsafe in ("while(*(p+1))", "isspace(*desc)", "isspace(*p)"):
    assert unsafe not in lease_loader

assert "isspace((unsigned char)value)" in POLICY
assert "while (end < capacity && buffer[end] != '\\0')" in POLICY
assert "if (end == capacity)" in POLICY
assert "buffer[--end] = '\\0'" in POLICY
for marker in (
    "test_safe_ctype_for_network_and_file_bytes",
    "test_trim_delimited_text_with_leading_and_trailing_space",
    "test_nonzero_field_offset_after_delimiter",
"test_empty_field_at_last_buffer_byte_never_reads_past_end",
    "test_whitespace_only_and_high_bit_fields",
    "test_missing_terminator_and_invalid_offsets_are_rejected",
    "test_bounded_lease_line_reader",
    "test_lease_numeric_fields_are_strict_and_bounded",
    "test_lease_time_to_uint_policy",
    "test_tomato_lease_record_parser_rejects_malformed_fields",
    "test_lease_expiry_now_permanent_and_invalid_output",
    "test_lease_remaining_now_permanent_and_invalid_output",
    "test_lease_expiry_time_policy",
    "test_lease_remaining_time_policy",
    "miniupnpd_lease_expiry_from_time",
    "miniupnpd_lease_remaining_from_time",
    "miniupnpd_lease_time_to_uint",
    "miniupnpd_text_parse_uint_field",
    "miniupnpd_text_parse_positive_uint_field",
    "miniupnpd_text_read_bounded_line",
    "MINIUPNPD_TEXT_LINE_INVALID",
    "PASS: MiniUPnP bounded text trimming and ctype input policy",
):
    assert marker in TEST

before_pr = WORKFLOW.split("  pull_request:", 1)[0]
pr_section = WORKFLOW.split("  pull_request:", 1)[1].split("permissions:", 1)[0]


def watched_paths(section):
    return tuple(
        line.strip()[3:-1]
        for line in section.splitlines()
        if line.strip().startswith('- "')
    )


push_paths = watched_paths(before_pr)
pr_paths = watched_paths(pr_section)
assert push_paths == pr_paths
for path in (
    ".github/workflows/miniupnpd-text-input-policy.yml",
    "trunk/user/miniupnpd/miniupnpd-2.x/upnpsoap.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/upnpredirect.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/upnpredirect.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/natpmp.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/pcpserver.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/upnppinhole.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_text_policy.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_lease_time_policy.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_redirect_protocol_policy.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/tests/miniupnpd_text_policy_test.c",
    "scripts/check_miniupnpd_text_policy.py",
    "dev_log.md",
):
    assert push_paths.count(path) == 1


protocol_lookup = function_body(REDIRECT, "upnp_get_redirection_infos_by_index(int index")
number_of_entries = function_body(REDIRECT, "upnp_get_portmapping_number_of_entries()")
assert "char protocol[MINIUPNPD_REDIRECT_PROTOCOL_NAME_CAPACITY]" in number_of_entries
assert "protocol, sizeof(protocol), &iport" in number_of_entries
tomato_delete = function_body(DAEMON, "tomato_delete(void)")
generic_entry = function_body(SOAP, "GetGenericPortMappingEntry(struct upnphttp")
query_state = function_body(SOAP, "QueryStateVariable(struct upnphttp")
assert "UPNP_REDIRECTION_INFO_BUFFER_ERROR" in (BASE / "upnpredirect.h").read_text()
assert "size_t protocol_size" in (BASE / "upnpredirect.h").read_text()
assert '#include "miniupnpd_redirect_protocol_policy.h"' in REDIRECT
assert "protocol == NULL || protocol_size == 0" in protocol_lookup
assert "miniupnpd_redirect_protocol_copy(proto, protocol, protocol_size)" in protocol_lookup
assert "UPNP_REDIRECTION_INFO_BUFFER_ERROR" in protocol_lookup
assert 'memcpy(protocol, "UDPLITE", 8)' not in protocol_lookup
assert "MINIUPNPD_REDIRECT_PROTOCOL_NAME_CAPACITY 8U" in PROTOCOL_POLICY
assert "length >= capacity" in PROTOCOL_POLICY
assert "char proto[MINIUPNPD_REDIRECT_PROTOCOL_NAME_CAPACITY];" in tomato_save
assert "char proto[MINIUPNPD_REDIRECT_PROTOCOL_NAME_CAPACITY];" in tomato_load
assert "char proto[MINIUPNPD_REDIRECT_PROTOCOL_NAME_CAPACITY];" in tomato_delete
assert "proto, sizeof(proto), &iport" in tomato_save
assert "proto, sizeof(proto), &iport" in tomato_delete
assert 'sscanf(s, "%7s %hu", proto, &eport)' in tomato_delete
assert "protocol, sizeof(protocol), &iport" in generic_entry
assert "UPNP_REDIRECTION_INFO_BUFFER_ERROR" in tomato_save
assert "test_redirect_protocol_name_copy_is_bounded" in TEST
assert "IPPROTO_UDPLITE" in TEST and "ENOSPC" in TEST


assert "r == UPNP_REDIRECTION_INFO_CLOCK_ERROR ||" in number_of_entries
assert "r == UPNP_REDIRECTION_INFO_BUFFER_ERROR" in number_of_entries
assert "r == UPNP_REDIRECTION_INFO_BUFFER_ERROR" in generic_entry
assert "if (entries < 0)" in query_state
assert 'SoapError(h, 501, "ActionFailed");' in query_state

print("PASS: MiniUPnP network/lease text input source contract")
