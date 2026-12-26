#!/usr/bin/env python3
"""Guard PCP PEER conntrack lookups against fail-open and resource errors."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
PCP = (BASE / "pcpserver.c").read_text()
ENDPOINT_POLICY = (BASE / "pcp_peer_endpoint_policy.h").read_text()
RULE_POLICY = (BASE / "miniupnpd_peer_rule_policy.h").read_text()
ENDPOINT_TEST = (BASE / "tests/pcp_peer_endpoint_policy_test.c").read_text()


def function_body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth, state, quote, index = 0, "code", "", opening
    while index < len(source):
        char = source[index]
        nxt = source[index + 1] if index + 1 < len(source) else ""
        if state == "line-comment":
            if char == "\n":
                state = "code"
        elif state == "block-comment":
            if char == "*" and nxt == "/":
                state = "code"
                index += 1
        elif state == "quoted":
            if char == "\\":
                index += 1
            elif char == quote:
                state = "code"
        else:
            if char == "/" and nxt == "/":
                state = "line-comment"
                index += 1
            elif char == "/" and nxt == "*":
                state = "block-comment"
                index += 1
            elif char in ('"', "'"):
                quote = char
                state = "quoted"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:index]
        index += 1
    raise AssertionError("unterminated function: " + signature)


assert "DeletePCPPeer(" not in PCP
external_address_check = function_body(
    PCP, "static int CheckExternalAddress("
)
assert "miniupnpd_pcp_external_address_mismatch_requires_failure(" in external_address_check
assert "pcp_msg_info->opcode == PCP_OPCODE_PEER" in external_address_check

assert "miniupnpd_pcp_external_address_mismatch_requires_failure" in ENDPOINT_POLICY
assert "miniupnpd_pcp_peer_external_port_mismatch" in ENDPOINT_POLICY
assert "test_peer_external_address_suggestion_implies_prefer_failure" in ENDPOINT_TEST
assert "test_peer_external_port_suggestion_must_match_conntrack" in ENDPOINT_TEST

validator = function_body(PCP, "static int ValidatePCPMsg(")
peer_lifetime_guard = validator[
    validator.index("#ifdef PCP_PEER"):validator.index("/* RFC 6887, section 8.2")
]
assert "pcp_msg_info->opcode == PCP_OPCODE_PEER" in peer_lifetime_guard
assert "pcp_msg_info->lifetime == 0" in peer_lifetime_guard
assert "PCP_ERR_MALFORMED_REQUEST" in peer_lifetime_guard
assert "zero lifetime cannot delete or shorten a mapping" in peer_lifetime_guard
assert peer_lifetime_guard.index("return 0;") < validator.index("if (CheckExternalAddress(")
peer_runner = (ROOT / "scripts/test_miniupnpd_pcp_peer_endpoint.py").read_text()
assert "test_peer_zero_lifetime_is_rejected_without_mapping_checks();" in peer_runner
assert "test_peer_zero_lifetime_rejects_before_flowp_mutation();" in peer_runner
assert "test_flowp_state_does_not_leak_between_requests();" in peer_runner
peer_tuple_guard_start = validator.index("RFC 6887 section 12.1 requires the protocol, internal port, and")
peer_tuple_guard_end = validator.index("#endif", peer_tuple_guard_start)
peer_tuple_guard = validator[peer_tuple_guard_start:peer_tuple_guard_end]
assert "pcp_msg_info->opcode == PCP_OPCODE_PEER" in peer_tuple_guard
for required_field in (
    "pcp_msg_info->protocol == 0",
    "pcp_msg_info->int_port == 0",
    "pcp_msg_info->peer_port == 0",
):
    assert required_field in peer_tuple_guard
assert "PCP_ERR_MALFORMED_REQUEST" in peer_tuple_guard
assert peer_tuple_guard.count("errno = EINVAL;") == 2
assert peer_tuple_guard.index("errno = EINVAL;") < peer_tuple_guard.index("syslog(")
assert peer_tuple_guard.index("syslog(") < peer_tuple_guard.rindex("errno = EINVAL;")
assert peer_tuple_guard.index("return 0;") < validator.index("if (CheckExternalAddress(")

endpoint_runner = (ROOT / "scripts/test_miniupnpd_pcp_peer_endpoint.py").read_text()
assert 'extract_function("static int ValidatePCPMsg(")' in endpoint_runner
assert "        if block_comment:\n            if char == \"*\" and following == \"/\":\n                block_comment = False\n            continue\n" in endpoint_runner
for test_name in (
    "test_peer_remote_port_zero_is_rejected();",
    "test_peer_zero_protocol_and_internal_port_are_rejected();",
    "test_peer_zero_internal_port_is_rejected();",
    "test_peer_nonzero_remote_port_is_accepted();",
    "test_map_all_protocols_with_zero_internal_port_remains_valid();",
    "test_map_zero_peer_port_is_not_rejected();",
):
    assert test_name in endpoint_runner

peer = function_body(PCP, "static int CreatePCPPeer_NAT(")
expiry_guard = "if (miniupnpd_lease_expiry_now(pcp_msg_info->lifetime, &timestamp) != 0)"
assert expiry_guard in peer
assert peer.index(expiry_guard) < peer.index("FillSA(")
for flowp_local in ("int flowp_up_added = 0;", "int flowp_down_added = 0;", "int flowp_errno;", "int flowp_cleanup_errno;"):
    assert flowp_local in peer
family_guard = peer.index(
    "if (intip.ss_family != AF_INET || peerip.ss_family != AF_INET)"
)
internal_address_guard = peer.index(
    "miniupnpd_pcp_peer_ipv4_address_is_usable(", family_guard
)
remote_address_guard = peer.index(
    "miniupnpd_pcp_peer_ipv4_address_is_usable(", internal_address_guard + 1
)
lookup = peer.index("conntrack_result = get_nat_ext_addr(")
assert family_guard < internal_address_guard < remote_address_guard < lookup
assert "internal address" in peer[internal_address_guard:remote_address_guard]
assert "remote peer address" in peer[remote_address_guard:lookup]
assert "errno = EINVAL;" in peer[internal_address_guard:lookup]
assert peer[internal_address_guard:lookup].count("return PCP_ERR_MALFORMED_REQUEST;") == 2
assert "test_non_unicast_internal_address_is_rejected_before_nat_mutation();" in endpoint_runner
assert "test_non_unicast_remote_peer_is_rejected_before_nat_mutation();" in endpoint_runner
error_guard = peer.index("if (conntrack_result < 0)", lookup)
reuse = peer.index("if (conntrack_result == 1)", error_guard)
copy_endpoint = peer.index("miniupnpd_pcp_peer_copy_external_endpoint(", reuse)
port_suggestion_check = peer.index(
    "miniupnpd_pcp_peer_external_port_mismatch(", copy_endpoint
)
set_response_address = peer.index(
    "pcp_msg_info->ext_ip = &pcp_msg_info->ext_ip_storage;", port_suggestion_check
)
select_endpoint = peer.index("extip = ret_extip;", set_response_address)
format_endpoint = peer.index("inet_satop((struct sockaddr*)&extip,", select_endpoint)
flowp_start = peer.index("#ifdef PCP_FLOWP", format_endpoint)
flowp_end = peer.index("#endif", flowp_start)
external_family_guard = peer.index("if (extip.ss_family != AF_INET)", select_endpoint)
external_address_guard = peer.index(
    "miniupnpd_pcp_peer_ipv4_address_is_usable(", external_family_guard
)
external_guard = peer[external_address_guard:format_endpoint]
assert external_family_guard < external_address_guard < format_endpoint < flowp_start
assert "invalid IPv4 external address" in external_guard
assert "errno = EADDRNOTAVAIL;" in external_guard
assert "return PCP_ERR_CANNOT_PROVIDE_EXTERNAL;" in external_guard
assert "test_non_unicast_conntrack_external_address_is_rejected_before_flowp_mutation();" in endpoint_runner
flowp_block = peer[flowp_start:flowp_end]
assert "flowp_up_added = 1;" in flowp_block
assert "flowp_down_added = 1;" in flowp_block
assert flowp_start < peer.index("r = add_peer_redirect_rule2(")
mutation = peer.index("add_peer_redirect_rule2(", format_endpoint)
assert lookup < error_guard < reuse < copy_endpoint
assert copy_endpoint < port_suggestion_check < set_response_address
assert set_response_address < select_endpoint < format_endpoint < mutation
assert "uint16_t suggested_eport = pcp_msg_info->ext_port;" in peer
assert "errno = EADDRNOTAVAIL;" in peer[port_suggestion_check:set_response_address]
assert "return PCP_ERR_CANNOT_PROVIDE_EXTERNAL;" in peer[port_suggestion_check:set_response_address]
assert "test_ipv4_conntrack_hit_rejects_different_suggested_port();" in endpoint_runner
assert "test_ipv4_conntrack_hit_accepts_matching_suggested_port();" in endpoint_runner
assert "if (ret_extip.ss_family != AF_INET)" in peer
assert "proto, (struct sockaddr *)&ret_extip);" in peer
assert "-Wno-incompatible-pointer-types" not in endpoint_runner
assert "if (extip.ss_family != AF_INET)" in peer
assert "errno = EAFNOSUPPORT;" in peer
assert "return PCP_ERR_CANNOT_PROVIDE_EXTERNAL;" in peer
assert "return PCP_ERR_NETWORK_FAILURE;" in peer[error_guard:reuse]
assert "conntrack_result != 0 && conntrack_result != 1" in peer
assert "#include \"pcp_peer_endpoint_policy.h\"" in PCP
assert "struct in6_addr ext_ip_storage;" in PCP


# MAP deletion must distinguish an absent mapping from an outbound PEER flow
# sharing the same local address, port and transport protocol.
map_delete = function_body(PCP, "static void DeletePCPMap(")
peer_delete_check = map_delete[map_delete.index("#ifdef PCP_PEER"):map_delete.index("#endif /* PCP_PEER */")]
assert "get_peer_rule_by_index(" in peer_delete_check
assert "peer_lookup_result == UPNP_REDIRECTION_INFO_BACKEND_ERROR" in peer_delete_check
assert "peer_lookup_errno != 0 && peer_lookup_errno != ENOENT" in peer_delete_check
assert "strcmp(peer_iaddr, pcp_msg_info->mapped_str)" in peer_delete_check
assert "peer_proto == proto && peer_iport == iport" in peer_delete_check
assert "pcp_msg_info->result_code = PCP_ERR_NOT_AUTHORIZED;" in peer_delete_check
assert map_delete.index("if (!pcp_msg_info->is_fw)") < map_delete.index("get_peer_rule_by_index(")
assert map_delete.index("get_peer_rule_by_index(") < map_delete.index("if (!mapping_found)")
map_delete_runner = (ROOT / "scripts/test_miniupnpd_pcp_map_delete.py").read_text()
for test_name in (
    "test_nat_peer_mapping_is_not_authorized_for_map_delete();",
    "test_nat_peer_mapping_with_different_local_tuple_is_absent();",
    "test_nat_peer_enumeration_backend_error_stays_failure();",
):
    assert test_name in map_delete_runner

# All supported Makefile variants must rebuild pcpserver.o when the new
# optional endpoint-policy header changes.
for makefile_name in ("Makefile", "Makefile.linux", "Makefile.linux_nft"):
    makefile = (BASE / makefile_name).read_text()
    pcp_dependencies = "\n".join(
        line for line in makefile.splitlines()
        if line.startswith("pcpserver.o:")
    )
    assert pcp_dependencies
    assert "pcp_peer_endpoint_policy.h" in pcp_dependencies


assert "source->ss_family == AF_INET" in ENDPOINT_POLICY
assert "source->ss_family == AF_INET6" in ENDPOINT_POLICY
assert "external_address->s6_addr[10] = 0xff;" in ENDPOINT_POLICY
assert "external_address->s6_addr[11] = 0xff;" in ENDPOINT_POLICY
assert "uint16_t translated_port = ntohs(source4->sin_port);" in ENDPOINT_POLICY
assert "uint16_t translated_port = ntohs(source6->sin6_port);" in ENDPOINT_POLICY
assert ENDPOINT_POLICY.count("if (translated_port == 0)") == 2
assert "source4->sin_addr.s_addr == INADDR_ANY" in ENDPOINT_POLICY
assert "IN6_IS_ADDR_UNSPECIFIED(&source6->sin6_addr)" in ENDPOINT_POLICY
assert "miniupnpd_pcp_peer_ipv4_address_is_usable" in ENDPOINT_POLICY
assert "miniupnpd_peer_rule_ipv4_address_is_usable(address)" in ENDPOINT_POLICY
assert "(host_address & 0xff000000U) == 0x7f000000U" in RULE_POLICY
assert "IN_MULTICAST(host_address)" in RULE_POLICY
assert "INADDR_BROADCAST" in RULE_POLICY
assert "(host_address & 0xf0000000U) == 0xf0000000U" in RULE_POLICY
assert "test_pcp_peer_ipv4_remote_address_validation" in ENDPOINT_TEST
assert "test_unspecified_conntrack_addresses_fail_without_output_changes" in ENDPOINT_TEST
assert "test_unspecified_conntrack_external_address_fails_closed" in (
    ROOT / "scripts/test_miniupnpd_pcp_peer_endpoint.py"
).read_text()
assert ENDPOINT_POLICY.count("errno = EINVAL;") >= 3
assert "*external_port = translated_port;" in ENDPOINT_POLICY
assert "test_zero_conntrack_ports_fail_without_output_changes" in ENDPOINT_TEST
assert "errno = EAFNOSUPPORT;" in ENDPOINT_POLICY
assert "errno = EINVAL;" in ENDPOINT_POLICY
assert "test_ipv4_conntrack_endpoint_is_mapped_for_pcp" in ENDPOINT_TEST
assert "test_ipv6_conntrack_endpoint_is_preserved" in ENDPOINT_TEST
assert "test_invalid_family_and_null_arguments_fail_without_output_changes" in ENDPOINT_TEST

# pcp_msg_info is a stack object that remains live through response serialization.
request_caller = function_body(PCP, "int ProcessIncomingPCPPacket(")
request_dispatch = request_caller.index(
    "processPCPRequest(buff, len, &pcp_msg_info)"
)
response_serialize = request_caller.index(
    "createPCPResponse(buff, &pcp_msg_info)", request_dispatch
)
assert "pcp_info_t pcp_msg_info;" in request_caller
assert request_dispatch < response_serialize

# The selected endpoint must be used for both the kernel rule and PCP response.
lookup = peer.index("conntrack_result = get_nat_ext_addr(")
format_endpoint = peer.index("inet_satop((struct sockaddr*)&extip,", lookup)
mutation = peer.index("add_peer_redirect_rule2(", format_endpoint)
response_port = peer.index("pcp_msg_info->ext_port = eport;", mutation)
assert lookup < format_endpoint < mutation < response_port

for relative in ("netfilter/nfct_get.c", "netfilter_nft/nfct_get.c"):
    source = (BASE / relative).read_text()
    callback = function_body(source, "static int data_cb(")
    # Attribute calls are intentionally line-wrapped in C; check their
    # identifiers and counts rather than relying on one-line formatting.
    assert "ATTR_REPL_IPV4_DST" in callback
    assert "ATTR_REPL_IPV6_DST" in callback
    assert callback.count("ATTR_REPL_PORT_DST") == 2
    assert callback.count("nfct_get_attr(") == 4
    assert "nfct_get_attr_u32(" not in callback
    assert "nfct_get_attr_u16(" not in callback
    assert callback.count("if (translated == NULL)") == 2
    assert callback.count("if (translated_port == NULL)") == 2
    assert callback.count("if (attr_errno != 0)") == 2
    assert callback.count("attr_errno = errno ? errno : EIO;") == 4
    assert callback.index("if (attr_errno != 0)") < callback.index("d->ext->ss_family = AF_INET")
    assert "#include <errno.h>" in source
    assert "struct mnl_socket *nl = NULL;" in source
    assert "struct nf_conntrack *ct = NULL;" in source
    assert "data.found = 0;" in source
    assert "if (nl != NULL)" in source
    assert "if (ct != NULL)" in source
    assert "return MNL_CB_ERROR;" in source
    assert "if (errno == ENOENT)" in source
    assert "mnl_socket_close(nl);" in source
    fallback = source.split("#else\n#define DST", 1)[1]
    assert "if (src == NULL || dst == NULL || ret_ext == NULL)" in fallback
    assert "if (af != AF_INET)" in fallback
    assert "if (ferror(f))" in fallback
    assert "if (fclose(f) != 0 && scan_errno == 0)" in fallback
    assert "return -1;" in fallback


# PEER is create/renew-only; indexed description scans remain in MAP deletion.
assert "static void DeletePCPPeer(" not in PCP


map_delete = function_body(PCP, "static void DeletePCPMap(")
map_lookup = map_delete.index("get_redirect_rule_by_index(")
assert r"desc[0] = '\0';" in map_delete[:map_lookup]

pinhole_lookup = map_delete.index("upnp_get_pinhole_info(")
assert r"desc[0] = '\0';" in map_delete[:pinhole_lookup]

# The IPv6 firewall pinhole backend supports TCP/UDP and optional UDP-Lite,
# but not other IP protocols or wildcard destination ports. Reject unsupported
# requests before looking up or creating pinhole state.
map_delete = function_body(PCP, "static void DeletePCPMap(")
assert "int mapping_found = 0;" in map_delete
assert map_delete.count("mapping_found = 1;") == 2
assert "if (!mapping_found)" in map_delete
assert "pcp_msg_info->result_code = PCP_SUCCESS;" in map_delete
assert "PCP MAP: mapping %s:%hu protocol %u already absent" in map_delete
assert "failed to inspect pinhole" in map_delete
pinhole_delete = map_delete[map_delete.index("r = upnp_delete_inboundpinhole(uid);"):]
assert "if (r == -2)" in pinhole_delete
assert pinhole_delete.index("if (r == -2)") < pinhole_delete.index("r = 0;")
delete_runner = (ROOT / "scripts/test_miniupnpd_pcp_map_delete.py").read_text()
for test_name in (
    "test_nat_missing_mapping_is_success();",
    "test_nat_wildcard_delete_missing_mapping_is_success();",
    "test_nat_backend_error_stays_failure();",
    "test_nat_wrong_nonce_stays_not_authorized();",
    "test_nat_delete_failure_stays_failure();",
    "test_firewall_missing_mapping_is_success();",
    "test_firewall_wildcard_delete_missing_mapping_is_success();",
    "test_firewall_info_error_stays_failure();",
    "test_firewall_wrong_nonce_stays_not_authorized();",
    "test_firewall_delete_failure_stays_failure();",
    "test_firewall_delete_missing_rule_is_success();",
):
    assert test_name in delete_runner

map_fw = function_body(PCP, "static int CreatePCPMap_FW(")
map_fw_lookup = map_fw.index("uid = upnp_find_inboundpinhole(")
assert "unsigned int existing_expiry = 0;" in map_fw
assert "&existing_expiry" in map_fw
assert "miniupnpd_lease_remaining_now(existing_expiry," in map_fw
assert map_fw.index("&existing_expiry") < map_fw.index("if (strcmp(existing_desc")
assert map_fw.index("existing_expiry == 0") < map_fw.index("miniupnpd_lease_remaining_now")
assert 'strncmp(existing_desc, "PCP ", 4) != 0' in map_fw
map_fw_guard = map_fw[:map_fw_lookup]
for required in (
    "pcp_msg_info->protocol != IPPROTO_TCP",
    "pcp_msg_info->protocol != IPPROTO_UDP",
    "pcp_msg_info->int_port == 0",
    "PCP_ERR_UNSUPP_PROTOCOL",
    "EPROTONOSUPPORT",
):
    assert required in map_fw_guard
assert map_fw_guard.index("PCP_ERR_UNSUPP_PROTOCOL") < map_fw_lookup
assert map_fw_guard.index("PCP_ERR_UNSUPP_PROTOCOL") < map_fw.index("upnp_add_inboundpinhole(")
assert "#ifdef IPPROTO_UDPLITE" in map_fw_guard
# The NAT redirect backends model only TCP and UDP transport headers.
# Reject unsupported protocol numbers before conntrack, port scanning, or rule
# mutation; otherwise the backend's non-TCP branch is incorrectly treated as UDP.
peer_nat = function_body(PCP, "static int CreatePCPPeer_NAT(")
peer_protocol_guard = peer_nat[:peer_nat.index("if (miniupnpd_lease_expiry_now(")]
assert "proto != IPPROTO_TCP && proto != IPPROTO_UDP" in peer_protocol_guard
assert "PCP_ERR_UNSUPP_PROTOCOL" in peer_protocol_guard
assert "EPROTONOSUPPORT" in peer_protocol_guard
assert peer_protocol_guard.index("PCP_ERR_UNSUPP_PROTOCOL") < peer_nat.index("get_nat_ext_addr(")
assert peer_protocol_guard.index("PCP_ERR_UNSUPP_PROTOCOL") < peer_nat.index("add_peer_redirect_rule2(")

map_nat = function_body(PCP, "static int CreatePCPMap_NAT(")
map_protocol_guard = map_nat[:map_nat.index("if (miniupnpd_lease_expiry_now(")]
assert "pcp_msg_info->protocol != IPPROTO_TCP" in map_protocol_guard
assert "pcp_msg_info->protocol != IPPROTO_UDP" in map_protocol_guard
assert "pcp_msg_info->int_port == 0" in map_protocol_guard
assert "PCP_ERR_UNSUPP_PROTOCOL" in map_protocol_guard
assert "EPROTONOSUPPORT" in map_protocol_guard
assert map_protocol_guard.index("PCP_ERR_UNSUPP_PROTOCOL") < map_nat.index("get_redirect_rule(")
assert map_protocol_guard.index("PCP_ERR_UNSUPP_PROTOCOL") < map_nat.index("upnp_redirect_internal(")
# A NAT MAP response must report the external port actually installed. The
# selected port may differ from the internal port after collision scanning.
map_install = map_nat.index("r = upnp_redirect_internal(")
map_install_result = map_nat.index("if (r < 0)", map_install)
assert "pcp_msg_info->ext_port = pcp_msg_info->int_port;" not in map_nat[map_install_result:]
assert "pcp_msg_info->ext_port" in map_nat[map_install:map_install_result]


endpoint_runner = (ROOT / "scripts/test_miniupnpd_pcp_peer_endpoint.py").read_text()
for test_name in (
    "test_unsupported_peer_protocol_fails_before_nat_mutation();",
    "test_udp_peer_protocol_remains_supported();",
):
    assert test_name in endpoint_runner

# inet_n46top() failures must never leave the PCP result code at its default
# success value or allow a caller to use an uninitialized address buffer.
for signature, return_statement in (
    ("static void CreatePCPPeer(", "return;"),
    ("static int ValidatePCPMsg(", "return 0;"),
):
    body = function_body(PCP, signature)
    failure_at = body.index("if (!inet_n46top(")
    failure = body[failure_at:]
    assert "address_errno = errno ? errno : EIO;" in failure
    assert "PCP_ERR_NETWORK_FAILURE" in failure
    assert "errno = address_errno;" in failure
    assert return_statement in failure
    assert failure.index("strerror(address_errno)") < failure.index("errno = address_errno;")
    assert failure.index("errno = address_errno;") < failure.index(return_statement)

map_fw_runner = (ROOT / "scripts/test_miniupnpd_pcp_map_firewall.py").read_text()
assert 'c_file.write_text(C_PRELUDE + "\\n" + protocol_name + "\\n" + production + "\\n" + create_map + "\\n" + C_TESTS)' in map_fw_runner
assert "#include <syslog.h>" in map_fw_runner
assert "test_unsupported_protocol_is_reported_as_unsupported();" in map_fw_runner
assert "test_all_protocols_wildcard_is_rejected_before_pinhole_lookup();" in map_fw_runner
assert "test_tcp_pinhole_creation_is_preserved();" in map_fw_runner
assert "test_udp_existing_pinhole_refresh_requires_same_nonce();" in map_fw_runner
assert "test_existing_pinhole_with_different_nonce_is_not_authorized();" in map_fw_runner
assert "test_existing_nonce_mismatch_reports_remaining_lifetime();" in map_fw_runner
assert "test_permanent_existing_non_pcp_pinhole_is_static_mapping();" in map_fw_runner
assert "test_permanent_existing_pcp_pinhole_retains_nonce_ownership();" in map_fw_runner
assert "test_existing_nonce_mismatch_clock_failure_fails_closed();" in map_fw_runner
assert "test_pinhole_lookup_error_does_not_create_duplicate();" in map_fw_runner


endpoint_runner = (ROOT / "scripts/test_miniupnpd_pcp_peer_endpoint.py").read_text()
assert "#define PCP_FLOWP 1" in endpoint_runner
assert "rollback_peer_dscp_rules2(" in endpoint_runner

flowp_up = peer_nat.index("if (pcp_msg_info->flowp_present && pcp_msg_info->dscp_up)")
flowp_down = peer_nat.index("if (pcp_msg_info->flowp_present && pcp_msg_info->dscp_down)")
flowp_snat = peer_nat.index("r = add_peer_redirect_rule2(")
upstream_block = peer_nat[flowp_up:flowp_down]
downstream_block = peer_nat[flowp_down:peer_nat.index("#endif", flowp_down)]
snat_block = peer_nat[flowp_snat:]
assert "flowp_up_added = 1;" in upstream_block
assert "flowp_down_added = 1;" in downstream_block
assert "rollback_peer_dscp_rules2(" not in upstream_block
assert "rollback_peer_dscp_rules2(" in downstream_block
assert "rollback_peer_dscp_rules2(" in snat_block[:snat_block.index("pcp_msg_info->ext_port = eport;")]
for test_name in (
    "test_flowp_success_installs_both_directions();",
    "test_flowp_downstream_failure_rolls_back_only_upstream();",
    "test_flowp_upstream_failure_does_not_remove_preexisting_rules();",
    "test_flowp_snat_failure_rolls_back_both_directions();",
    "test_flowp_rollback_failure_preserves_original_errno();",
):
    assert test_name in endpoint_runner


print("MiniUPnP PCP PEER conntrack lookup fail-closed contract: PASS")
