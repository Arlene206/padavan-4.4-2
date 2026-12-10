#!/usr/bin/env python3
from pathlib import Path

BASE = Path("trunk/user/miniupnpd/miniupnpd-2.x")
SOURCE = (BASE / "miniupnpd.c").read_text()
POLICY = (BASE / "miniupnpd_nfqueue_ssdp_policy.h").read_text()
TEST = (BASE / "tests/miniupnpd_nfqueue_ssdp_policy_test.c").read_text()
WORKFLOW = Path(".github/workflows/miniupnpd-nfqueue-ssdp-stability.yml").read_text()


def function_body(source, marker):
    start = source.find(marker)
    assert start >= 0, f"missing function: {marker}"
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


for token in (
    "packet_length < 20",
    "(packet[0] >> 4) != 4",
    "ip_header_length < 20",
    "ip_total_length > packet_length",
    "fragment_field & 0xbfffU",
    "packet[9] != 17U",
    "packet + 16",
    "packet + udp_offset + 4",
    "udp_length < 8U",
    "udp_length != ip_payload_length",
):
    assert token in POLICY, f"missing IPv4/UDP validation: {token}"

callback = function_body(
    SOURCE, "static int nfqueue_cb(\n                struct nfq_q_handle"
)
assert "nfq_get_payload(nfa, &packet)" in callback
assert "packet_length > 0 && packet != NULL" in callback
assert "miniupnpd_nfqueue_ssdp_parse(" in callback
assert callback.index("miniupnpd_nfqueue_ssdp_parse(") < callback.index("memcpy(&sendername.sin_port")
assert "view.payload_length > 0" in callback
assert "packet + 12" in callback
assert "nfq_set_verdict(qh, packet_id, NF_ACCEPT, 0, NULL)" in callback
assert "struct ip *" not in callback and "struct udphdr *" not in callback
assert "identify_ip_protocol" not in SOURCE
assert "get_udp_dst_port" not in SOURCE

for marker in (
    "test_valid_minimum_ipv4_udp_ssdp_packet",
    "test_ipv4_options_and_udp_payload_boundary",
    "test_short_ip_headers_are_rejected",
    "test_version_and_header_length_are_validated",
    "test_ip_total_length_is_bounded_by_capture",
    "test_non_udp_and_wrong_destination_or_port_are_ignored",
    "test_udp_header_and_length_are_validated",
    "test_fragmented_or_reserved_packets_are_rejected",
    "test_zero_payload_is_valid_but_empty",
    "test_invalid_helper_arguments_fail_closed",
):
    assert marker in TEST

receive = function_body(SOURCE, "static void ProcessNFQUEUE(int fd)")
assert "recvmsg(fd, &message, 0)" in receive
assert "recvfrom(" not in receive
assert "MSG_TRUNC | MSG_CTRUNC" in receive
assert receive.index("MSG_TRUNC | MSG_CTRUNC") < receive.index("nfq_handle_packet(")
assert "nfq_handle_packet(nfqHandle, buf, (int)received) < 0" in receive

before_jobs = WORKFLOW.split("jobs:", 1)[0]
push_section, pr_section = before_jobs.split("  pull_request:", 1)


def watched_paths(section):
    return tuple(
        line.strip()[3:-1]
        for line in section.splitlines()
        if line.strip().startswith('- "')
    )


assert watched_paths(push_section) == watched_paths(pr_section)
for path in (
    ".github/workflows/miniupnpd-nfqueue-ssdp-stability.yml",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_nfqueue_ssdp_policy.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/tests/miniupnpd_nfqueue_ssdp_policy_test.c",
    "scripts/check_miniupnpd_nfqueue_ssdp.py",
    "dev_log.md",
):
    assert watched_paths(push_section).count(path) == 1

print("PASS: MiniUPnP NFQUEUE SSDP packet parser and trigger contract")
