#!/usr/bin/env python3
from pathlib import Path

BASE = Path("trunk/user/miniupnpd/miniupnpd-2.x")
POLICY = (BASE / "miniupnpd_udp_receive_policy.h").read_text()
TEST = (BASE / "tests/miniupnpd_udp_receive_policy_test.c").read_text()
NATPMP = (BASE / "natpmp.c").read_text()
MINISSDP = (BASE / "minissdp.c").read_text()
MAIN = (BASE / "miniupnpd.c").read_text()
PCP = (BASE / "pcpserver.c").read_text()
PCP_POLICY = (BASE / "pcp_packet_policy.h").read_text()
PCP_TEST = (BASE / "tests/pcp_packet_policy_test.c").read_text()
WORKFLOW = Path(".github/workflows/miniupnpd-udp-receive-stability.yml").read_text()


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


assert "received < 0" in POLICY
assert "received > capacity" in POLICY
assert "MSG_TRUNC | MSG_CTRUNC" in POLICY
assert "errno = EMSGSIZE" in POLICY

natpmp_receive = function_body(NATPMP, "int ReceiveNATPMPOrPCPPacket(")
assert natpmp_receive.count("recvmsg(s, &msg, 0)") == 2
assert "recvfrom(" not in natpmp_receive
assert natpmp_receive.count(
    "miniupnpd_udp_receive_is_complete(n, msg_buff_size, msg.msg_flags)"
) == 2
assert natpmp_receive.index("miniupnpd_udp_receive_is_complete") < natpmp_receive.index(
    "CMSG_FIRSTHDR(&msg)"
)
assert "h->cmsg_len < CMSG_LEN(sizeof(*ipi6))" in natpmp_receive
assert natpmp_receive.count("*senderaddrlen = msg.msg_namelen;") == 2

ssdp_receive = function_body(
    MINISSDP, "ProcessSSDPRequest(int s, unsigned short http_port"
)
assert "recvmsg(s, &msg, 0)" in ssdp_receive
assert "recvfrom(" not in ssdp_receive
assert "miniupnpd_udp_receive_is_complete(n, sizeof(bufr), msg.msg_flags)" in ssdp_receive
assert ssdp_receive.index("miniupnpd_udp_receive_is_complete") < ssdp_receive.index(
    "ProcessSSDPData("
)

natpmp_call = MAIN.index("ReceiveNATPMPOrPCPPacket(snatpmp[i]")
assert MAIN.index("if (len < 1)", natpmp_call) < MAIN.index(
    "ProcessIncomingNATPMPPacket", natpmp_call
)
pcp6_call = MAIN.index("ReceiveNATPMPOrPCPPacket(spcp_v6")
assert MAIN.index("if(len >= 1)", pcp6_call) < MAIN.index(
    "ProcessIncomingPCPPacket", pcp6_call
)

pcp_entry = function_body(PCP, "int ProcessIncomingPCPPacket(")
assert "miniupnpd_pcp_response_flag(buff, len)" in pcp_entry
assert pcp_entry.index("miniupnpd_pcp_response_flag(buff, len)") < pcp_entry.index(
    "if (response_flag)"
)
assert "buff[1]" not in pcp_entry
pcp_option = function_body(PCP, "static int parsePCPOption(")
assert "unsigned int option_length;" in pcp_option
assert "miniupnpd_pcp_option_total_length(" in pcp_option
assert "(unsigned int)remain < option_length" in pcp_option
assert "unsigned short option_length;" not in pcp_option
for marker in (
    "test_response_flag_requires_received_header_byte",
    "test_option_length_does_not_narrow_to_16_bits",
    "PASS: MiniUPnP PCP header and option-length boundaries",
):
    assert marker in PCP_TEST
for marker in (
    "packet_length < 2",
    "errno = EMSGSIZE",
    "UINT_MAX - (unsigned int)payload_length",
    "unpadded_length = header_length + (unsigned int)payload_length",
    "padding_length = (4U - (unpadded_length & 3U)) & 3U",
    "padding_length > UINT_MAX - unpadded_length",
    "*total_length = unpadded_length + padding_length",
):
    assert marker in PCP_POLICY

assert "padding_index < padding_length" in pcp_option
assert "pcp_buf[PCP_OPTION_HDR_SIZE + payload_length + padding_index] != 0" in pcp_option

for marker in (
    "test_complete_datagram_at_capacity_is_accepted",
    "test_oversized_datagram_is_rejected",
    "test_control_truncation_is_rejected",
    "test_invalid_lengths_and_syscall_errors_fail_closed",
):
    assert marker in TEST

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
    ".github/workflows/miniupnpd-udp-receive-stability.yml",
    "trunk/user/miniupnpd/miniupnpd-2.x/natpmp.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/minissdp.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/pcpserver.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/pcp_packet_policy.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/tests/pcp_packet_policy_test.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_udp_receive_policy.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/tests/miniupnpd_udp_receive_policy_test.c",
    "scripts/check_miniupnpd_udp_receive.py",
    "dev_log.md",
):
    assert watched_paths(push_section).count(path) == 1

print("PASS: MiniUPnP UDP receive source and path-filter contract")
