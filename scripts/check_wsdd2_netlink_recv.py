#!/usr/bin/env python3
"""Enforce bounded parsing of WSDD2 route-notification datagrams."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/wsdd2/src/wsdd2.c").read_text()
POLICY = (ROOT / "trunk/user/wsdd2/src/wsd_netlink_recv_policy.h").read_text()
TEST = (ROOT / "trunk/user/wsdd2/src/tests/wsd_netlink_recv_policy_test.c").read_text()
IFADDR_POLICY = (ROOT / "trunk/user/wsdd2/src/wsd_ifaddr_policy.h").read_text()
IFADDR_TEST = (ROOT / "trunk/user/wsdd2/src/tests/wsd_ifaddr_policy_test.c").read_text()
RUNNER = (ROOT / "scripts/test_wsdd2_netlink_recv.sh").read_text()
WORKFLOW = (ROOT / ".github/workflows/wsdd2-netlink-recv-regression.yml").read_text()
XY_WORKFLOW = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()


def compact(value):
    return re.sub(r"\s+", " ", value).strip()


def function_body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


assert '#include "wsd_netlink_recv_policy.h"' in SOURCE
assert '#include "wsd_ifaddr_policy.h"' in SOURCE
connected = function_body(SOURCE, "int connected_if(")
assert "memset(ci, 0, sizeof(*ci))" in connected
assert "wsd_ifaddr_has_compatible_netmask(ifa, sa->ss.ss_family)" in compact(connected)
assert "wsd_ifaddr_matches_scope(sa->in6.sin6_scope_id, ifa->ifa_name)" in compact(connected)
assert connected.index("wsd_ifaddr_matches_scope") < connected.index("if (debug_W >= 5)")
assert "sin6_scope_id" in IFADDR_POLICY or "sin6_scope_id" in connected
assert "if_nametoindex(interface_name) == scope_id" in IFADDR_POLICY
assert "test_ipv6_scope_id_selects_matching_interface" in IFADDR_TEST
assert connected.index("wsd_ifaddr_has_compatible_netmask") < connected.index("ifa->ifa_netmask->sa_family")
assert "ifa->ifa_addr->sa_family == family" in IFADDR_POLICY
assert "ifa->ifa_netmask->sa_family == family" in IFADDR_POLICY
assert "test_ipv4_entry_requires_matching_netmask" in IFADDR_TEST
assert "test_ipv6_entry_requires_matching_netmask" in IFADDR_TEST
assert "test_missing_ifaddr_fields_are_rejected" in IFADDR_TEST
assert "wsd_ifaddr_policy_test.c" in RUNNER
receiver = function_body(SOURCE, "static int netlink_recv(struct endpoint *ep)\n{")
assert "recvmsg(ep->sock, &msg, 0)" in receiver
assert "wsd_netlink_sender_is_kernel(&sa, msg.msg_namelen)" in compact(receiver)
assert "sender_is_kernel < 0" in receiver
assert "sender_is_kernel == 0" in receiver
assert "ignored userspace netlink sender" in receiver
assert "wsd_netlink_datagram_truncated(msg.msg_flags)" in receiver
assert "wsd_netlink_datagram_has_address_change(buf, (size_t)msglen)" in compact(receiver)
assert receiver.index("wsd_netlink_sender_is_kernel(&sa, msg.msg_namelen)") < receiver.index(
    "wsd_netlink_datagram_truncated(msg.msg_flags)"
) < receiver.index("wsd_netlink_datagram_has_address_change")
assert "is_new_addr(" not in SOURCE
assert "address_change < 0" in receiver
assert "malformed datagram" in receiver
assert "address_change > 0" in receiver and "restart_service();" in receiver

policy = compact(POLICY)
for token in (
    "address_length < sizeof(*sender)",
    "sender->nl_family != AF_NETLINK",
    "sender->nl_pid == 0",
    "header.nlmsg_len < sizeof(header)",
    "(size_t)header.nlmsg_len > remaining",
    "attribute.rta_len < sizeof(attribute)",
    "(size_t)attribute.rta_len > remaining",
    "payload_length < sizeof(cache_info)",
    "RTA_ALIGN(attribute.rta_len)",
    "NLMSG_ALIGN(header.nlmsg_len)",
    "attribute.rta_len != remaining",
    "header.nlmsg_len != remaining",
    "header.nlmsg_type == RTM_DELADDR ? 1 : is_new",
):
    assert token in policy, token

assert "MSG_TRUNC" in POLICY
assert "message_flags & MSG_TRUNC" in policy
for token in (
    "MSG_TRUNC",
    "MSG_DONTWAIT",
    "test_kernel_netlink_sender_is_accepted",
    "test_userspace_netlink_sender_is_ignored",
    "test_invalid_netlink_sender_metadata_is_rejected",
    "test_new_address_without_cacheinfo_triggers_refresh",
    "test_old_address_cacheinfo_is_ignored",
    "test_short_ifaddr_payload_is_rejected",
    "test_short_cacheinfo_payload_is_rejected",
    "test_attribute_header_and_length_are_validated",
    "test_final_attribute_without_alignment_padding_is_valid",
    "test_incomplete_alignment_padding_is_rejected",
    "test_delete_address_requires_complete_ifaddr_header",
    "test_delete_address_rejects_malformed_attributes",
    "test_trailing_garbage_and_malformed_message_lengths_fail",
    "test_multiple_messages_are_checked_and_combined",
):
    assert token in TEST, token

assert "-std=gnu89 -Wall -Wextra -Werror" in RUNNER
assert "-fsanitize=address,undefined" in RUNNER
assert "wsd_netlink_recv_policy_test.c" in RUNNER
for path in (
    ".github/workflows/wsdd2-netlink-recv-regression.yml",
    "trunk/user/wsdd2/src/wsdd2.c",
    "trunk/user/wsdd2/src/wsd_netlink_recv_policy.h",
    "trunk/user/wsdd2/src/tests/wsd_netlink_recv_policy_test.c",
    "trunk/user/wsdd2/src/wsd_ifaddr_policy.h",
    "trunk/user/wsdd2/src/tests/wsd_ifaddr_policy_test.c",
    "scripts/test_wsdd2_netlink_recv.sh",
    "scripts/check_wsdd2_netlink_recv.py",
):
    assert path in WORKFLOW, path
assert 'trunk/user/wsdd2/**' in XY_WORKFLOW
print("wsdd2 netlink datagram bounds source contract: PASS")
