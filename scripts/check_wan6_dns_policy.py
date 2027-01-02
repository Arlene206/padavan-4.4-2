#!/usr/bin/env python3
"""Bind static WAN DNS literal validation to the production publisher."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net_wan6.c").read_text()
POLICY = (ROOT / "trunk/user/rc/src/wan6_dns_policy.h").read_text()
TEST = (ROOT / "trunk/user/rc/src/tests/wan6_dns_policy.c").read_text()
IDENTITY_POLICY = (ROOT / "trunk/user/rc/src/wan6_identity_policy.h").read_text()
IDENTITY_TEST = (ROOT / "trunk/user/rc/src/tests/wan6_identity_policy.c").read_text()
CALLBACK_SNAPSHOT_POLICY = (ROOT / "trunk/user/rc/src/wan6_dhcp_callback_snapshot_policy.h").read_text()
CALLBACK_SNAPSHOT_TEST = (ROOT / "trunk/user/rc/src/tests/wan6_dhcp_callback_snapshot_policy.c").read_text()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"WAN IPv6 static DNS policy: FAIL: {message}")


start = SOURCE.index("build_dns6_value(")
opening = SOURCE.index("{", start)
depth = 0
end = opening
while end < len(SOURCE):
    if SOURCE[end] == "{":
        depth += 1
    elif SOURCE[end] == "}":
        depth -= 1
        if depth == 0:
            break
    end += 1
require(depth == 0, "build_dns6_value body must be complete")
builder = SOURCE[opening + 1:end]

validation = "status = wan6_dns_validate_static_server(snapshot->dns_servers[i]);"
assertion = "written = snprintf(dns6s, dns6_size,"
require(validation in builder, "each static DNS slot must be validated")
require(builder.index(validation) < builder.index(assertion),
        "validation must happen before resolver-facing string construction")
require("if (status != 0)" in builder[builder.index(validation):builder.index(assertion)],
        "an invalid static DNS field must abort publication")

require("inet_pton(AF_INET6, address, &parsed) == 1" in POLICY,
        "policy must accept only one IPv6 literal")
require('#include "wan6_address_policy.h"' in POLICY and
        "wan6_address_has_embedded_ipv4(address)" in POLICY and
        "IN6_IS_ADDR_LOOPBACK(address)" in POLICY,
        "DNS endpoints must reject embedded-IPv4 forms without rejecting the loopback proxy exception")
require(TEST.count('"::192.0.2.53"') >= 2 and
        TEST.count('"::ffff:192.0.2.53"') >= 2,
        "both static and DHCPv6 DNS tests must reject IPv4-compatible and IPv4-mapped addresses")
require(TEST.count('"64:ff9b::c000:201"') >= 2,
        "static and DHCPv6 DNS validation must preserve legitimate NAT64-prefix endpoints")
require("test_static_dns_server_validation_accepts_ipv6_and_empty_slots" in TEST,
        "valid IPv6 and optional empty slots need regression coverage")
require("test_static_dns_server_validation_rejects_non_literals_and_injection" in TEST,
        "hostnames, IPv4, prefixes and CR/LF injection need regression coverage")
require("2001:db8::53\\nnameserver 192.0.2.1" in TEST,
        "newline injection case must remain in the test")

store_start = SOURCE.index("int store_wan_dns6(")
store_open = SOURCE.index("{", store_start)
depth = 0
store_end = store_open
while store_end < len(SOURCE):
    if SOURCE[store_end] == "{":
        depth += 1
    elif SOURCE[store_end] == "}":
        depth -= 1
        if depth == 0:
            break
    store_end += 1
require(depth == 0, "store_wan_dns6 body must be complete")
store = SOURCE[store_open + 1:store_end]
server_list_validation = "status = wan6_dns_validate_server_list(dns6s);"
publish_call = "status = wan6_publish_dhcp_dns_snapshot(dns6s);"
require(server_list_validation in store,
        "DHCPv6-provided DNS servers must be validated")
require(publish_call in store and
        store.index(server_list_validation) < store.index(publish_call),
        "invalid DHCPv6 DNS must be rejected before transactional publication")
require("rejected malformed DHCPv6 DNS server list" in store,
        "invalid DHCPv6 DNS rejection must remain observable")
require("wan6_dns_validate_server_list" in POLICY and
        "inet_pton(AF_INET6, address, &parsed) != 1" in POLICY,
        "DHCPv6 DNS token parser must reject non-IPv6 literals")

# A stale dhcp6c callback must not republish automatic DNS after the user
# changes either the IPv6 service type or the automatic-DNS selector.
dns_publish_start = SOURCE.index("static int\nwan6_publish_dhcp_dns_snapshot(")
dns_publish_open = SOURCE.index("{", dns_publish_start)
depth = 0
dns_publish_end = dns_publish_open
while dns_publish_end < len(SOURCE):
    if SOURCE[dns_publish_end] == "{":
        depth += 1
    elif SOURCE[dns_publish_end] == "}":
        depth -= 1
        if depth == 0:
            break
    dns_publish_end += 1
assert depth == 0, "DHCPv6 DNS publisher body must be complete"
dns_publish = SOURCE[dns_publish_open + 1:dns_publish_end]
dns_publish_compact = "".join(dns_publish.split())
assert 'nvram_transaction_begin(&transaction)' in dns_publish_compact
assert 'wan6_dhcp_nvram_transaction_get_value(&transaction,"ip6_service",&service_value)' in dns_publish_compact
assert 'ipv6_service_type_parse_status(' in dns_publish_compact
assert 'wan6_dhcp_nvram_transaction_get_value(&transaction,"ip6_dns_auto",&dns_auto_value)' in dns_publish_compact
assert 'rc_wan_nvram_parse_int_value(' in dns_publish_compact
assert 'wan6_dhcp_flags_validate(&dns_auto_enabled,1U)' in dns_publish_compact
assert 'wan6_dns_dhcp_update_allowed(ipv6_type,IPV6_NATIVE_DHCP6,dns_auto_enabled)' in dns_publish_compact
assert 'wan6_dhcp_nvram_transaction_get_value(&transaction,"wan0_dns6",&current_dns_value)' in dns_publish_compact
assert 'wan6_dhcp_nvram_transaction_set(&transaction,"wan0_dns6",dns_value)' in dns_publish_compact
assert dns_publish_compact.index('nvram_transaction_begin(&transaction)') < dns_publish_compact.index('"ip6_service"')
assert dns_publish_compact.index('"ip6_service"') < dns_publish_compact.index('"ip6_dns_auto"')
assert dns_publish_compact.index('"ip6_dns_auto"') < dns_publish_compact.index('wan6_dns_dhcp_update_allowed(')
assert dns_publish_compact.index('wan6_dns_dhcp_update_allowed(') < dns_publish_compact.index('"wan0_dns6"')
assert dns_publish_compact.index('"wan0_dns6"') < dns_publish_compact.index('nvram_transaction_set(')
assert 'set_wan_unit_value_status(0,"dns6"' not in dns_publish_compact
assert "wan6_dns_dhcp_update_allowed" in POLICY
assert "test_dhcp_dns_publication_requires_active_automatic_mode" in TEST
assert "test_dhcp_dns_publication_requires_active_automatic_mode();" in TEST
require("test_dhcp_dns_server_list_accepts_valid_literals_and_withdrawal" in TEST and
        "test_dhcp_dns_server_list_rejects_malformed_tokens_and_controls" in TEST,
        "DHCPv6 DNS list needs positive and fail-closed tests")

callback_start = SOURCE.index("int dhcp6c_main(")
callback_open = SOURCE.index("{", callback_start)
depth = 0
callback_end = callback_open
while callback_end < len(SOURCE):
    if SOURCE[callback_end] == "{":
        depth += 1
    elif SOURCE[callback_end] == "}":
        depth -= 1
        if depth == 0:
            break
    callback_end += 1
require(depth == 0, "dhcp6c_main body must be complete")
callback = SOURCE[callback_open + 1:callback_end]
refresh_pending = "dns_refresh_pending = wan6_dns_refresh_required(dns_status);"
session_unlock = "unlock_status = dhcp6c_callback_session_unlock(callback_fd);"
refresh_gate = "if (wan6_dhcp_callback_refresh_dns_after_unlock("
refresh_call = 'refresh_resolvconf_nonfatal("DHCPv6 DNS reconciliation", 0);'
require(refresh_pending in callback,
        "unchanged successful DHCPv6 DNS leases must retry resolver reconciliation")
require(session_unlock in callback and refresh_gate in callback and refresh_call in callback,
        "resolver reconciliation must be deferred until after callback-session unlock")
dns_store_at = callback.index("dns_status = store_wan_dns6(dns6_new);")
refresh_pending_at = callback.index(refresh_pending, dns_store_at)
session_unlock_at = callback.index(session_unlock, refresh_pending_at)
refresh_gate_at = callback.index(refresh_gate, session_unlock_at)
refresh_call_at = callback.index(refresh_call, refresh_gate_at)
require(dns_store_at < refresh_pending_at < session_unlock_at <
        refresh_gate_at < refresh_call_at,
        "DHCPv6 DNS reconciliation must follow the checked store and release its session lock first")
CALLBACK_POLICY = (ROOT / "trunk/user/rc/src/wan6_dhcp_callback_snapshot_policy.h").read_text()
CALLBACK_TEST = (ROOT / "trunk/user/rc/src/tests/wan6_dhcp_callback_snapshot_policy.c").read_text()
require("refresh_required != 0 && unlock_status == 0" in CALLBACK_POLICY,
        "DNS refresh must require a confirmed callback-session unlock")
require("test_dns_refresh_waits_until_callback_lock_is_released" in CALLBACK_TEST and
        "test_dns_refresh_waits_until_callback_lock_is_released();" in CALLBACK_TEST,
        "callback lock ordering needs a regression test")
require("wan6_dns_refresh_required" in POLICY,
        "DHCPv6 resolver retry policy must be explicit")
require("test_resolver_refresh_retries_after_unchanged_dhcpv6_dns_lease" in TEST and
        "test_resolver_refresh_retries_after_unchanged_dhcpv6_dns_lease();" in TEST,
        "unchanged DHCPv6 DNS resolver retry needs regression coverage")

print("WAN IPv6 static and DHCP DNS literal validation contract: PASS")


def extract_body(text: str, signature: str) -> str:
    start = text.index(signature)
    opening = text.index("{", start)
    depth = 0
    for position in range(opening, len(text)):
        if text[position] == "{":
            depth += 1
        elif text[position] == "}":
            depth -= 1
            if depth == 0:
                return text[opening + 1:position]
    raise AssertionError(f"unterminated function: {signature}")

# The mode selector and all static DNS values are read under one transaction.
mode_snapshot = extract_body(POLICY, "wan6_dns_config_snapshot_read_with(")
mode_compact = "".join(mode_snapshot.split())
assert 'get_value(context,"ip6_service",&service_value)' in mode_compact
assert '"ip6_dns_auto"' in mode_compact
assert 'rc_wan_nvram_match_status(0,dns_auto_value,"0",&dns_auto_matches)' in mode_compact
assert 'dns_names[WAN6_DNS_CONFIG_VALUE_COUNT]' in mode_compact
assert "wan6_startup_snapshot_read_value(" in mode_compact
assert mode_compact.index('get_value(context,"ip6_service",&service_value)') < mode_compact.index("end_transaction(context)")
assert "test_dns_mode_and_servers_share_one_nvram_generation" in TEST
assert "test_automatic_dns_mode_does_not_read_static_servers" in TEST
assert "test_dns_mode_snapshot_fails_closed_on_partial_read" in TEST

dns_builder = extract_body(
    SOURCE,
    "build_dns6_value(const struct wan6_startup_snapshot *snapshot,",
)
dns_builder_compact = "".join(dns_builder.split())
assert "snapshot->dns_static!=1" in dns_builder_compact
assert "snapshot->dns_servers[i]" in dns_builder_compact
assert "wan6_dns_config_snapshot_read_with(" not in dns_builder_compact
assert "is_wan_dns6_static_status(" not in dns_builder_compact
assert "wan6_dns_copy_config_snapshot(" not in dns_builder_compact
assert "status=wan6_dns_validate_static_server(snapshot->dns_servers[i]);" in dns_builder_compact
assert "status=publish_dns6_var_status(&startup_snapshot);" in SOURCE.replace(" ", "").replace("\t", "")

# The legacy DHCPv6 DNS callback returns -1 and exposes the checked
# validation/publication error through errno. Preserve it after logmessage.
store_error_body = extract_body(SOURCE, "int store_wan_dns6(char *dns6_new)")
store_error_compact = "".join(store_error_body.split())
for diagnostic, saved_errno in (
    ("rejectedmalformedDHCPv6DNSserverlist", "status"),
    ("failedtopublishDHCPv6DNSstate(status=%d)", "-status"),
):
    log_at = store_error_compact.index(diagnostic)
    restore_at = store_error_compact.index(
        f"rc_service_lifecycle_restore_errno({saved_errno});", log_at
    )
    return_at = store_error_compact.index("return-1;", restore_at)
    assert log_at < restore_at < return_at

# The DHCPv6 LAN address callback also revalidates its service and automatic
# selector inside the transaction that publishes lan_addr6.
lan_publish = extract_body(SOURCE, "wan6_publish_dhcp_lan_addr6_snapshot(")
lan_publish_compact = "".join(lan_publish.split())
for fragment in (
    "nvram_transaction_begin(&transaction)",
    'wan6_dhcp_nvram_transaction_get_value(&transaction,"ip6_service",&service_value)',
    "ipv6_service_type_parse_status(",
    'wan6_dhcp_nvram_transaction_get_value(&transaction,"ip6_lan_auto",&lan_auto_value)',
    "rc_wan_nvram_parse_int_value(",
    "wan6_dhcp_flags_validate(&lan_auto_enabled,1U)",
    "wan6_lan_addr6_dhcp_update_allowed(ipv6_type,IPV6_NATIVE_DHCP6,lan_auto_enabled)",
    'wan6_dhcp_nvram_transaction_get_value(&transaction,"lan_addr6",&current_address)',
    'wan6_dhcp_nvram_transaction_set(&transaction,"lan_addr6",address)',
):
    assert fragment in lan_publish_compact, fragment
assert lan_publish_compact.index('nvram_transaction_begin(&transaction)') < lan_publish_compact.index('"ip6_service"')
assert lan_publish_compact.index('"ip6_service"') < lan_publish_compact.index('"ip6_lan_auto"')
assert lan_publish_compact.index('"ip6_lan_auto"') < lan_publish_compact.index("wan6_lan_addr6_dhcp_update_allowed(")
assert lan_publish_compact.index("wan6_lan_addr6_dhcp_update_allowed(") < lan_publish_compact.index('"lan_addr6"')
assert lan_publish_compact.index('"lan_addr6"') < lan_publish_compact.index("nvram_transaction_set(")
lan_callback = extract_body(SOURCE, "wan6_publish_lan_addr6_status(void *context, const char *address)")
lan_callback_compact = "".join(lan_callback.split())
assert "wan6_publish_dhcp_lan_addr6_snapshot(address)" in lan_callback_compact
assert "store_lan_addr6(" not in lan_callback_compact
assert "wan6_lan_addr6_dhcp_update_allowed" in IDENTITY_POLICY
assert "test_dhcp_lan_addr6_publication_requires_active_automatic_mode" in IDENTITY_TEST
assert "test_dhcp_lan_addr6_publication_requires_active_automatic_mode();" in IDENTITY_TEST

# A LAN prefix-expiry event must not depend on the DNS auto-publication flag.
require("int include_dns_settings," in CALLBACK_SNAPSHOT_POLICY,
        "callback snapshot must support an explicit LAN-only mode")
require("if (status == 0 && include_dns_settings)" in CALLBACK_SNAPSHOT_POLICY,
        "the ip6_dns_auto read must be conditional")
require('get_value, context, "ip6_lan_auto"' in CALLBACK_SNAPSHOT_POLICY,
        "LAN auto-publication remains in the checked snapshot")
require('get_value, context, "ip6_dns_auto"' in CALLBACK_SNAPSHOT_POLICY,
        "ordinary DHCPv6 callbacks still read the DNS selector")
require("include_dns_settings ? 2U : 1U" in CALLBACK_SNAPSHOT_POLICY,
        "validate only selectors that were read")
require("test_lan_pd_expiry_snapshot_does_not_read_dns_selector" in CALLBACK_SNAPSHOT_TEST,
        "LAN-only snapshot succeeds if DNS selector read fails")
require("test_callback_snapshot_rejects_invalid_dns_read_selector" in CALLBACK_SNAPSHOT_TEST,
        "invalid include-DNS selector is rejected")
require('callback_reason = getenv("REASON");' in SOURCE and
        'strcmp(callback_reason, "LAN_PD_EXPIRE") == 0' in SOURCE,
        "expiry reason chooses the LAN-only snapshot")
require(SOURCE.index('callback_reason = getenv("REASON");') <
        SOURCE.index("settings_status = wan6_read_dhcp_callback_snapshot("),
        "reason is captured before snapshot selection")
require("include_dns_settings, wan6_snapshot_transaction_begin" in SOURCE,
        "the production wrapper passes the DNS read decision")

print("WAN IPv6 DNS mode and static resolver tuple snapshot contract: PASS")
