#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(".")
BASE = ROOT / "trunk/user/busybox/busybox-1.24.x/networking/udhcp"
dhcpd = (BASE / "dhcpd.c").read_text()
leases = (BASE / "leases.c").read_text()
policy = (BASE / "udhcp_server_message_policy.h").read_text()
test = (BASE / "tests/udhcp_server_message_policy.c").read_text()
workflow = (ROOT / ".github/workflows/udhcp-server-message-policy.yml").read_text()
xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()

# Empty/invalid client identities must not resolve to unused lease slots.
chaddr_guard = dhcpd.index(
    "udhcp_server_ethernet_chaddr_valid(packet.hlen, packet.chaddr)"
)
lease_lookup_use = dhcpd.index("find_lease_by_mac(packet.chaddr)")
assert chaddr_guard < lease_lookup_use
lease_lookup_start = leases.index("struct dyn_lease* FAST_FUNC find_lease_by_mac(")
lease_lookup_end = leases.index("/* Find the first lease that matches IP", lease_lookup_start)
lease_lookup = leases[lease_lookup_start:lease_lookup_end]
assert "udhcp_server_lease_mac_matches(g_leases[i].lease_nip" in lease_lookup
assert "g_leases[i].lease_mac, mac" in lease_lookup
assert "test_ethernet_chaddr_must_be_six_bytes_and_nonzero" in test
assert "test_empty_lease_slot_cannot_match_its_zeroed_mac" in test
assert "udhcp_server_lease_mac_matches(0U, client_mac, client_mac)" in test

# DHCPDISCOVER must not let a requested address bypass static reservations.
offer_start = dhcpd.index("static NOINLINE void send_offer(")
offer_end = dhcpd.index("\n}", offer_start) + 2
offer = dhcpd[offer_start:offer_end]
requested_start = offer.index("else if (requested_ip_opt != NULL")
requested_end = offer.index("\n\t\tif (!packet.yiaddr)", requested_start)
requested_offer = offer[requested_start:requested_end]
assert "udhcp_server_requested_ip_eligible(" in requested_offer
assert "udhcp_server_ip_in_dynamic_pool(ntohl(req_nip)" in requested_offer
assert requested_offer.count("is_nip_reserved(server_config.static_leases, req_nip)") == 1
assert requested_offer.index("udhcp_server_requested_ip_eligible(") < requested_offer.index("is_nip_reserved(")
probe = requested_offer.index("udhcp_probe_ip_assignment(req_nip, oldpacket->chaddr, arpping_ms)")
decision = requested_offer.index("udhcp_arp_probe_decision_from_result(")
assert decision < probe
assert "if (arp_probe_decision == UDHCP_ARP_PROBE_USE)" in requested_offer
assert "packet.yiaddr = req_nip;" in requested_offer
assert "else if (arp_probe_decision == UDHCP_ARP_PROBE_ABORT)" in requested_offer
assert "return;" in requested_offer
fallback = offer.index("if (!packet.yiaddr)", requested_end)
free_pool = offer.index("find_free_or_expired_nip(oldpacket->chaddr, arpping_ms)", fallback)
assert requested_end < fallback < free_pool
assert "test_requested_ip_rejects_static_reservations_and_active_leases" in test
assert "udhcp_server_requested_ip_eligible(1, 1, 0, 0)" in test
assert "udhcp_server_ip_in_dynamic_pool(uint32_t address" in policy
assert "test_dynamic_pool_rejects_server_network_and_broadcast_addresses" in test

# Previously issued dynamic leases must also remain within today's pool
# and outside every current static reservation before being re-offered.
dynamic_start = offer.index("if (lease &&")
dynamic_end = offer.index("\n\t\t/* Or: if client has requested a usable, currently unleased IP */", dynamic_start)
dynamic_lease = offer[dynamic_start:dynamic_end]
assert "udhcp_server_ip_is_dynamic_candidate(" in dynamic_lease
assert "udhcp_server_ip_in_dynamic_pool(ntohl(lease->lease_nip)" in dynamic_lease
assert "is_nip_reserved(server_config.static_leases, lease->lease_nip)" in dynamic_lease
assert "test_dynamic_lease_reuse_rejects_out_of_pool_and_reserved_addresses" in test

decline_start = dhcpd.index("case DHCPDECLINE:")
release_start = dhcpd.index("case DHCPRELEASE:", decline_start)
inform_start = dhcpd.index("case DHCPINFORM:", release_start)
decline = dhcpd[decline_start:release_start]
release = dhcpd[release_start:inform_start]

decline_guard = decline.index("udhcp_server_decline_ciaddr_valid(packet.ciaddr)")
decline_deadline = decline.index("udhcp_lease_deadline_from_now(server_config.decline_time")
decline_mutation = decline.index("memset(lease->lease_mac")
assert decline_guard < decline_deadline < decline_mutation
assert "lease->expires = UINT32_MAX;" in decline
assert "server_id_opt" in decline and "requested_ip_opt" in decline

release_guard = release.index(
    "udhcp_server_release_has_no_requested_ip(requested_ip_opt != NULL)"
)
release_mutation = release.index("lease->expires = 0;")
assert release_guard < release_mutation
assert "packet.ciaddr == lease->lease_nip" in release
assert "server_id_opt" in release

# The legacy get_option32() helper conflates malformed-present and absent
# address options. DHCP message-state decisions must use status + exact length.
dhcpd_compact = "".join(dhcpd.split())
for option_name, status_name, length_name in (
    ("SERVER_ID", "server_id_status", "server_id_length"),
    ("REQUESTED_IP", "requested_ip_status", "requested_ip_length"),
):
    lookup = "udhcp_get_option_with_length(&packet,DHCP_" + option_name
    lookup_pos = dhcpd_compact.index(lookup)
    validation = "udhcp_server_ipv4_option_length_valid(" + status_name + "," + length_name
    validation_pos = dhcpd_compact.index(validation, lookup_pos)
    assert lookup_pos < validation_pos
    assert "continue;" in dhcpd_compact[validation_pos:validation_pos + 500]
    assert "udhcp_get_option32(&packet,DHCP_" + option_name + ")" not in dhcpd_compact

release_status_gate = dhcpd_compact.index(
    "udhcp_server_ipv4_option_length_valid(requested_ip_status,requested_ip_length)"
)
release_mutation = dhcpd_compact.index("lease->expires=0;")
assert release_status_gate < release_mutation

# The required DHCP message-type option must be exactly one byte before use.
message_type_lookup = dhcpd_compact.index(
    "udhcp_get_option_with_length(&packet,DHCP_MESSAGE_TYPE,&state,&message_type_length)"
)
message_type_validation = dhcpd_compact.index(
    "udhcp_server_message_type_length_valid(message_type_status,message_type_length)",
    message_type_lookup,
)
message_type_use = dhcpd_compact.index("state[0]<DHCP_MINTYPE", message_type_validation)
assert message_type_lookup < message_type_validation < message_type_use
assert "test_message_type_option_requires_exactly_one_byte" in test
for token in (
    "test_ipv4_address_options_distinguish_malformed_from_absent",
    "udhcp_server_ipv4_option_length_valid(1, 0U)",
    "udhcp_server_ipv4_option_length_valid(1, 3U)",
    "udhcp_server_ipv4_option_length_valid(1, 5U)",
    "udhcp_server_ipv4_option_length_valid(-1, 0U)",
):
    assert token in test

inform_start = dhcpd.index("case DHCPINFORM:", release_start)
inform_case = dhcpd[inform_start:]
inform_guard = inform_case.index(
    "if (!udhcp_server_inform_ciaddr_valid(packet.ciaddr))"
)
inform_send = inform_case.index("send_inform(&packet)")
assert inform_guard < inform_send
assert "Ignoring DHCPINFORM with zero ciaddr" in inform_case[inform_guard:inform_send]

assert "return ciaddr == 0U" in policy
assert "return requested_ip_present == 0" in policy

request_start = dhcpd.index("case DHCPREQUEST:")
decline_start = dhcpd.index("case DHCPDECLINE:", request_start)
request_case = dhcpd[request_start:decline_start]
request_guard = request_case.index("udhcp_server_request_fields_valid(")
request_lease_selection = request_case.index("if (!requested_ip_opt)")
request_ack = request_case.index("send_ACK(&packet, lease->lease_nip, static_lease_nip != 0)")
assert request_guard < request_lease_selection < request_ack
request_nak_guard = request_case.index("udhcp_server_request_should_nak(")
request_nak_send = request_case.index("send_NAK(&packet)")
assert request_ack < request_nak_guard < request_nak_send
assert "Do not NAK an INIT-REBOOT client unknown to this server" in request_case
assert "Ignoring DHCPREQUEST with inconsistent ciaddr and options" in request_case
assert "if (ciaddr == 0U)" in policy
assert "return requested_ip_present != 0;" in policy
assert "return server_id_present == 0 && requested_ip_present == 0;" in policy
assert "requested_ip_present != 0 && lease_known != 0" in policy
for token in (
    "test_request_requires_valid_state_field_combinations",
    "udhcp_server_request_fields_valid(1, 1, 0U)",
    "udhcp_server_request_fields_valid(0, 1, 0U)",
    "udhcp_server_request_fields_valid(0, 0, 1U)",
    "udhcp_server_request_fields_valid(1, 1, 1U)",
    "test_request_nak_requires_record_for_init_reboot",
    "udhcp_server_request_should_nak(0, 1, 0)",
):
    assert token in test
for token in (
    "test_decline_requires_zero_ciaddr",
    "test_release_rejects_requested_ip_option",
    "0xffffffffU",
):
    assert token in test

expected = (
    ".github/workflows/udhcp-server-message-policy.yml",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcpd.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/leases.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/udhcp_server_message_policy.h",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/tests/udhcp_server_message_policy.c",
    "scripts/check_udhcp_server_message_policy.py",
)
push = workflow.split("  pull_request:", 1)[0]
pr = workflow.split("  pull_request:", 1)[1].split("permissions:", 1)[0]
for path in expected:
    quoted = '"' + path + '"'
    assert push.count(quoted) == 1, ("missing or duplicate push path", path)
    assert pr.count(quoted) == 1, ("missing or duplicate PR path", path)
for path in expected[1:5]:
    assert xy_workflow.count('"' + path + '"') == 1, ("XY-C1 missing/duplicate source path", path)

print("DHCP server message-field integration contract: PASS")
