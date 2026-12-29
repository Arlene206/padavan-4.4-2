#!/usr/bin/env python3
"""Bind the RFC 5969 multi-border-relay parser to its regression test."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net_wan6.c").read_text()
POLICY = (ROOT / "trunk/user/rc/src/wan6_sixrd_option_policy.h").read_text()
PREFIX_POLICY = (ROOT / "trunk/user/rc/src/wan6_sixrd_prefix_policy.h").read_text()
TEST = (ROOT / "trunk/user/rc/src/tests/wan6_sixrd_option_policy.c").read_text()
ADDRESS_POLICY = (ROOT / "trunk/user/rc/src/wan6_address_policy.h").read_text()
IPV4_POLICY = (ROOT / "trunk/user/rc/src/wan_ipv4_endpoint_policy.h").read_text()
ADDRESS_TEST = (ROOT / "trunk/user/rc/src/tests/wan6_address_policy.c").read_text()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"WAN 6rd multi-relay regression: FAIL: {message}")


require('#include "wan6_sixrd_option_policy.h"' in SOURCE,
        "net_wan6 must include the relay-list policy")
require("char ip6rd[WAN6_SIXRD_OPTION_VALUE_MAX];" in SOURCE,
        "DHCP 6rd text buffer must hold the complete maximum-length option")
require("char *value, *values[3], *end;" in SOURCE,
        "the fixed fields must be parsed separately from the relay list")
PARSER_START = SOURCE.index("static int\nwan6_parse_6rd_dhcp_option(")
PARSER_END = SOURCE.index(
    "\nint\nwan6_sixrd_dhcp_option_changed_status(", PARSER_START
)
PARSER = SOURCE[PARSER_START:PARSER_END]
STORE_START = SOURCE.index("int\nstore_ip6rd_from_dhcp_status(")
STORE_END = SOURCE.index("\nvoid\nstore_ip6rd_from_dhcp(", STORE_START)
STORE = SOURCE[STORE_START:STORE_END]
require("wan6_sixrd_relay_list_first_valid(" in PARSER and
        "value, relay4, relay4_size, wan6_sixrd_ipv4_literal_is_valid" in PARSER,
        "all relays must use strict IPv4 literal validation and the first selected")
require("format_ipv4_literal(candidate, normalized, sizeof(normalized)) == 0" in SOURCE and
        "wan_ipv4_address_is_usable_unicast(&addr)" in SOURCE,
        "production relay validation must reject legacy aliases and non-unicast endpoints")
require("first_octet != 0U" in IPV4_POLICY and
        "first_octet != 127U" in IPV4_POLICY and
        "first_octet < 224U" in IPV4_POLICY,
        "shared IPv4 endpoint policy must reject class-zero, loopback, multicast and class-E space")
require('#include "../wan_ipv4_endpoint_policy.h"' in TEST and
        "wan_ipv4_literal_is_usable_unicast(address)" in TEST and
        '"224.0.0.1"' in TEST and '255.255.255.255' in TEST,
        "6rd relay regression must exercise production endpoint class validation")
require("wan6_parse_6rd_dhcp_option(" in STORE and
        "wan6_publish_6rd_snapshot(" in STORE and
        "prefix, addr6, size4, relay4, &rollback_status" in STORE,
        "the normalized first relay and prefix must be published together")

# The mode selector and automatic/manual flag are read under the exact same
# NVRAM transaction as publication. A stale DHCP callback cannot repopulate
# the 6rd tuple after the router has moved to another IPv6 service.
require("wan6_sixrd_dhcp_update_allowed" in POLICY and
        "test_dhcp_update_gate_requires_active_automatic_6rd" in TEST and
        "test_dhcp_update_gate_requires_active_automatic_6rd();" in TEST,
        "6rd publication needs explicit active-service and automatic-mode gate coverage")
PUBLISH_START = SOURCE.index("static int\\nwan6_publish_6rd_snapshot(")
PUBLISH_END = SOURCE.index("\\nstatic int\\nwan6_read_6rd_dhcp_config_snapshot(", PUBLISH_START)
PUBLISH = SOURCE[PUBLISH_START:PUBLISH_END]
TXN_BEGIN = PUBLISH.index("nvram_transaction_begin(&transaction)")
SERVICE_READ = PUBLISH.index('wan6_dhcp_nvram_transaction_get_value(\\n\\t\\t&transaction, "ip6_service", &service_value)')
TYPE_PARSE = PUBLISH.index("ipv6_service_type_parse_status(")
FLAG_READ = PUBLISH.index('wan6_dhcp_nvram_transaction_get_value(\\n\\t\\t\\t&transaction, "ip6_6rd_dhcp", &sixrd_dhcp_value)')
FLAG_MATCH = PUBLISH.index('rc_wan_nvram_match_status(\\n\\t\\t\\t\\t0, sixrd_dhcp_value, "0", &sixrd_dhcp_disabled)')
UPDATE_GATE = PUBLISH.index("wan6_sixrd_dhcp_update_allowed(")
FIRST_WRITE = PUBLISH.index("dhcp_lease_nvram_publish(")
require(TXN_BEGIN < SERVICE_READ < TYPE_PARSE < FLAG_READ < FLAG_MATCH < UPDATE_GATE < FIRST_WRITE,
        "6rd active-service and automatic selector checks must precede every tuple write under one transaction")
CHANGE_START = SOURCE.index("int\\nwan6_sixrd_dhcp_option_changed_status(")
CHANGE_END = SOURCE.index("\\nint\\nstore_ip6rd_from_dhcp_status(", CHANGE_START)
CHANGE = SOURCE[CHANGE_START:CHANGE_END]
require('wan6_read_service_flag_snapshot(\\n\\t\\tIPV6_6RD, "ip6_6rd_dhcp", &mode_snapshot)' in CHANGE and
        "wan6_sixrd_dhcp_update_allowed(" in CHANGE and
        "get_ipv6_type_status(" not in CHANGE and
        "wan6_read_nvram_match_status(" not in CHANGE,
        "6rd renewal comparison must read the service selector and manual flag coherently")

require("length >= sizeof(candidate)" in POLICY and
        "!validate_ipv4(candidate)" in POLICY and
        "relay_count >= WAN6_SIXRD_MAX_RELAY_COUNT" in POLICY and
        "relay_count != 0" in POLICY,
        "relay parser must cap, validate and require at least one address")
require("wan6_sixrd_prefix_mapping_is_valid" in PREFIX_POLICY and
        "ipv6_prefix_len <= 128 - (32 - ipv4_mask_len)" in PREFIX_POLICY and
        "wan6_sixrd_prefix_normalize_usable" in PREFIX_POLICY and
        "wan6_address_is_usable_unicast(prefix)" in PREFIX_POLICY,
        "6rd mapping bounds and normalized global-unicast prefix policy must be present")
require("at most 59 IPv4 relay addresses" in POLICY,
        "text buffer bound must document the DHCP option's maximum relay count")

require("test_multiple_relays_select_first_and_validate_all" in TEST,
        "multiple relay behavior must have a regression test")
require("test_reject_legacy_ipv4_aliases" in TEST and
        '"127.1"' in TEST and '"0xC0000201"' in TEST,
        "inet_aton-only IPv4 aliases must be rejected")
require("999.1.1.1" in TEST and "198.51.100.256" in TEST,
        "malformed trailing relay addresses must be rejected")
require("test_accept_maximum_relay_text" in TEST and
        "WAN6_SIXRD_MAX_RELAY_COUNT" in TEST,
        "maximum-size DHCP relay list must be covered")
require("test_reject_relay_count_above_dhcp_limit" in TEST and
        "WAN6_SIXRD_MAX_RELAY_COUNT + 1U" in TEST,
        "the first over-limit relay count must be rejected")

# A failed 6rd publication can be followed immediately by a newer DHCP lease.
# Capture the exact post-compensation tuple while the original transaction is
# held, then restore under a fresh transaction only if that tuple still matches.
RESTORE_START = SOURCE.index("static int\nwan6_restore_6rd_values(")
RESTORE_END = SOURCE.index("static int\nwan6_publish_6rd_snapshot(", RESTORE_START)
RESTORE = SOURCE[RESTORE_START:RESTORE_END]
require("dhcp_lease_nvram_restore_if_current(" in RESTORE and
        "wan6_dhcp_nvram_transaction_get_value" in RESTORE and
        "wan6_dhcp_nvram_transaction_set" in RESTORE and
        "dhcp_lease_nvram_restore(" not in RESTORE,
        "6rd rollback must compare the complete current tuple before restoring")

PUBLISH_START = SOURCE.index("static int\nwan6_publish_6rd_snapshot(")
PUBLISH_END = SOURCE.index("\nint\nstore_ip6rd_from_dhcp_status(", PUBLISH_START)
PUBLISH = SOURCE[PUBLISH_START:PUBLISH_END]
SNAPSHOT_CAPTURE = PUBLISH.index("dhcp_lease_nvram_snapshot_copy(")
TRANSACTION_END = PUBLISH.index("nvram_transaction_end(&transaction)")
require(SNAPSHOT_CAPTURE < TRANSACTION_END and
        "wan6_dhcp_nvram_transaction_get_value" in PUBLISH and
        "sizeof(current_text[0]), current_values" in PUBLISH,
        "failed 6rd publication tuple must be captured before releasing its transaction")
require("if (snapshot_status != 0)" in PUBLISH and
        "values, current_values, &recovery_detail" in PUBLISH,
        "6rd recovery must fail closed when snapshot capture fails and use exact compare-and-restore")

LEASE_TEST = (ROOT / "trunk/user/rc/src/tests/dhcp_lease_policy.c").read_text()
require("test_dhcp_lease_nvram_restore_if_current_protects_newer_writer" in LEASE_TEST,
        "guarded NVRAM restore must retain its concurrent-newer-writer regression")


# Reject invalid SIT address classes before stopping a previous client. The
# 6rd host suffix is ignored, so classification is applied after normalization.
WAN_UP_START = SOURCE.index("int wan6_up(")
WAN_UP_END = SOURCE.index("#undef WAN6_NATIVE_CHECK", WAN_UP_START)
WAN_UP = SOURCE[WAN_UP_START:WAN_UP_END]
PREFLIGHT = WAN_UP[WAN_UP.index("preflight_prefix_len = ipv6_from_string("):WAN_UP.index("status = stop_dhcp6c();")]
SIT_START = SOURCE.index("start_sit_tunnel_with_snapshot(")
SIT_END = SOURCE.index("#undef WAN6_SIT_CHECK", SIT_START)
SIT = SOURCE[SIT_START:SIT_END]
SIT_6IN4_START = SIT.index("if (ipv6_type == IPV6_6IN4)")
SIT_6IN4_END = SIT.index("} else if (ipv6_type == IPV6_6TO4)", SIT_6IN4_START)
SIT_6IN4 = SIT[SIT_6IN4_START:SIT_6IN4_END]
SIT_6RD_START = SIT.index("} else if (ipv6_type == IPV6_6RD)")
SIT_6RD_END = SIT.index("\n\t} else {", SIT_6RD_START)
SIT_6RD = SIT[SIT_6RD_START:SIT_6RD_END]
require('#include "wan6_address_policy.h"' in SOURCE and
        "wan6_address_is_usable_unicast" in ADDRESS_POLICY,
        "SIT startup must use the shared IPv6 unicast address policy")
require("wan6_sixrd_prefix_normalize_usable" in PREFLIGHT and
        PREFLIGHT.index("wan6_sixrd_prefix_normalize_usable") <
        WAN_UP.index("status = stop_dhcp6c();") and
        "wan6_address_is_usable_unicast(&preflight_addr6)" in PREFLIGHT,
        "6in4/6rd invalid classes must be rejected before stopping the previous client")
require("wan6_address_is_usable_unicast(&addr6)" in SIT_6IN4,
        "direct 6in4 startup must reject non-unicast tunnel addresses")
require("wan6_sixrd_prefix_normalize_usable(&addr6, size6)" in SIT_6RD and
        "sit_relay = sit_relay_text;" in SIT_6RD and
        "sit_ep = sit_relay_text;" in SIT_6RD,
        "direct 6rd startup must validate the prefix and retain its checked relay endpoint")
require('#include "wan6_sixrd_prefix_policy.h"' in ADDRESS_TEST and
        "wan6_sixrd_prefix_normalize_usable" in ADDRESS_TEST and
        "is_usable_sixrd_prefix" in ADDRESS_TEST and
        "test_sixrd_prefix_mapping_bounds" in ADDRESS_TEST and
        "test_sixrd_global_unicast_boundaries" in ADDRESS_TEST and
        "wan6_sixrd_prefix_mapping_is_valid(0, 96)" in ADDRESS_TEST and
        "wan6_sixrd_prefix_mapping_is_valid(0, 97)" in ADDRESS_TEST and
        '"2000::1", 3' in ADDRESS_TEST and
        '"3fff:ffff:ffff:ffff::1", 3' in ADDRESS_TEST and
        '"1fff::1", 3' in ADDRESS_TEST and
        '"4000::1", 3' in ADDRESS_TEST and
        '"2001:db8:abcd::1", 32' in ADDRESS_TEST and
        '"ff02::1", 16' in ADDRESS_TEST and
        '"fd12:3456::1", 32' in ADDRESS_TEST and
        '"fe80::1", 10' in ADDRESS_TEST and
        '"64:ff9b::c000:201", 96' in ADDRESS_TEST and
        '"2001:db8::1", 0' in ADDRESS_TEST,
        "host tests must cover valid, multicast, mapping-length and global-prefix boundaries")

PREFIX_VALIDATION = PARSER.index("wan6_sixrd_prefix_normalize_usable(")
PARSER_CALL = STORE.index("wan6_parse_6rd_dhcp_option(")
PREFIX_PUBLICATION = STORE.index("wan6_publish_6rd_snapshot(")
require(PREFIX_VALIDATION >= 0 and PARSER_CALL < PREFIX_PUBLICATION,
        "unusable DHCP 6rd prefixes must be rejected before replacing the last-good NVRAM tuple")

print("WAN 6rd multi-border-relay and guarded rollback integration regression: PASS")
