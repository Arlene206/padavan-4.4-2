#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(".")
BASE = ROOT / "trunk/user/busybox/busybox-1.24.x/networking/udhcp"
relay = (BASE / "dhcprelay.c").read_text()
policy = (BASE / "udhcp_relay_xid_policy.h").read_text()
test = (BASE / "tests/dhcprelay_xid_policy.c").read_text()
workflow = (ROOT / ".github/workflows/udhcp-relay-xid-policy.yml").read_text()
xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()


def body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:index]
    raise AssertionError("unterminated function: " + signature)


xid_add = body(relay, "xid_add(uint32_t xid")
xid_expire = body(relay, "xid_expire(void)")
xid_find = body(relay, "xid_find(const struct dhcp_packet *p)")
xid_del_item = body(relay, "xid_del_item(struct xid_item *target)")
pass_to_server = body(relay, "pass_to_server(struct dhcp_packet *p")
pass_to_client = body(relay, "pass_to_client(struct dhcp_packet *p")

assert "#include <stdint.h>" in policy
assert "#include <stdint.h>" in test
assert "UDHCP_RELAY_MAX_PENDING_XIDS 1024U" in policy
assert "budget->pending >= UDHCP_RELAY_MAX_PENDING_XIDS" in policy
assert "++budget->pending" in policy
assert "--budget->pending" in policy
assert "udhcp_relay_xid_reserve(&xid_budget)" in xid_add
assert "udhcp_relay_xid_release(&xid_budget)" in xid_expire
assert "udhcp_relay_xid_release(&xid_budget)" in xid_del_item
assert "udhcp_relay_xid_reply_key_matches(" in xid_add
assert "udhcp_relay_xid_reply_key_ambiguous(" in xid_add
assert "item->client == client && reply_key_matches" in xid_add
ambiguous_guard = xid_add.index("udhcp_relay_xid_reply_key_ambiguous(")
same_client_match = xid_add.index("item->client == client && reply_key_matches")
refresh = xid_add.index("matching_item->ip = *ip")
assert ambiguous_guard < same_client_match < refresh
assert "udhcp_relay_xid_reply_key_matches(" in xid_find
assert "UDHCP_RELAY_XID_CHADDR_SIZE 16U" in policy
assert "static inline int\\nudhcp_relay_xid_reply_key_ambiguous" not in policy.replace("\\n", "\n") or "reply_key_matches && existing_client != incoming_client" in policy
one_way_gate = pass_to_server.index(
    "if (!udhcp_relay_xid_response_expected(type, DHCPDECLINE, DHCPRELEASE))"
)
one_way_send = pass_to_server.index(
    "(void)sendto_ip4(fds[0], p, packet_len, server_addr);"
)
one_way_return = pass_to_server.index("return;", one_way_send)
xid_reservation = pass_to_server.index("xid_add(p->xid, p, client_addr, client, &created)")
assert one_way_gate < one_way_send < one_way_return < xid_reservation
assert "udhcp_relay_xid_response_expected" in policy
assert "test_one_way_messages_do_not_require_xid_entries" in test

assert "xid_add(p->xid, p, client_addr, client, &created)" in pass_to_server
assert "if (NULL == item)" in pass_to_server
assert "if (created < 0)" in pass_to_server
assert "reply key is ambiguous across client interfaces" in pass_to_server
assert "!udhcp_relay_send_result_ok(sendto_ip4(fds[0], p, packet_len, server_addr)) && created" in pass_to_server
assert "xid_del_item(item)" in pass_to_server
assert "xid_find(p)" in pass_to_client
assert "client_dest = item->ip" in pass_to_client
assert "client_dest.sin_port = htons(CLIENT_PORT)" in pass_to_client
assert "udhcp_relay_client_destination(" in pass_to_client
assert "if (udhcp_relay_send_result_ok(sendto_ip4(fds[item->client], p, packet_len, &client_dest)))" in pass_to_client
assert "item->ip.sin_addr.s_addr = htonl(INADDR_BROADCAST)" not in pass_to_client
assert "if (if (" not in pass_to_client
assert "xid_del_item(item)" in pass_to_client
assert "Unable to forward DHCP reply; retaining transaction for retry" in pass_to_client
assert "xid_del(p->xid)" not in relay

for token in (
    "test_reservation_limit",
    "test_release_allows_next_transaction",
    "test_send_result_status",
    "test_reply_key_ambiguity",
    "udhcp_relay_xid_reply_key_ambiguous(1, 2, matches)",
    "UDHCP_RELAY_XID_CHADDR_SIZE - 1U",
    "UDHCP_RELAY_MAX_PENDING_XIDS",
    "budget.pending == 0U",
):
    assert token in test, token

expected = (
    ".github/workflows/udhcp-relay-xid-policy.yml",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcprelay.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/udhcp_relay_xid_policy.h",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/tests/dhcprelay_xid_policy.c",
    "scripts/check_udhcp_relay_xid_policy.py",
)
push = workflow.split("  pull_request:", 1)[0]
pr = workflow.split("  pull_request:", 1)[1].split("permissions:", 1)[0]
for path in expected:
    quoted = '"' + path + '"'
    assert push.count(quoted) == 1, ("missing or duplicate push path", path)
    assert pr.count(quoted) == 1, ("missing or duplicate PR path", path)

for path in expected[1:4]:
    assert xy_workflow.count('"' + path + '"') == 1, ("XY-C1 missing/duplicate production path", path)

print("DHCP relay bounded XID transaction integration contract: PASS")
