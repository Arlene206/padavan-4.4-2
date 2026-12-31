#!/usr/bin/env python3
import re
from pathlib import Path

ROOT = Path(".")
BASE = ROOT / "trunk/user/udpxy/src"
parser = (BASE / "rparse.c").read_text()
caller = (BASE / "udpxy.c").read_text()
test = (BASE / "test/rparse_request_bounds.c").read_text()
http_request_buffer_policy = (BASE / "udpxy_http_request_buffer_policy.h").read_text()
http_request_buffer_test = (BASE / "test/udpxy_http_request_buffer_policy.c").read_text()
rtp_parser = (BASE / "rtp.c").read_text()
rtp_header = (BASE / "rtp.h").read_text()
rtp_test = (BASE / "test/rtp_header_bounds.c").read_text()
dpkt = (BASE / "dpkt.c").read_text()
packet_policy = (BASE / "udpxy_packet_registry_policy.h").read_text()
packet_test = (BASE / "test/udpxy_packet_registry_growth.c").read_text()
workflow = (ROOT / ".github/workflows/udpxy-request-parser-stability.yml").read_text()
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


get_request = body(parser, "get_request( const char* src")
parse_param = body(parser, "parse_param( const char* s")
parse_udprelay = body(parser, "parse_udprelay( const char* opt")
# Inspect code, not comments: the parser deliberately documents why strchr()
# is unsafe for signed high-bit bytes, and that comment must not trip the gate.
parse_udprelay_code = re.sub(r"/\*.*?\*/|//[^\n]*", "", parse_udprelay, flags=re.S)
read_command = body(caller, "read_command( int sockfd")
rtp_hdrlen = body(rtp_parser, "RTP_hdrlen( const char* buf")
rtp_process = body(rtp_parser, "RTP_process( void** pbuf")
read_rtp_file = body(dpkt, "read_rtp_file( int fd")
register_packet = body(dpkt, "register_packet( struct dstream_ctx* spc")
init_dstream_ctx = body(dpkt, "init_dstream_ctx( struct dstream_ctx* ds")
get_mstream_type = body(dpkt, "get_mstream_type( const char* data")

assert "memchr(src, '\\0', srclen)" in get_request
assert "memcmp(src, HEAD, head_len) != 0" in get_request
assert "p = src + head_len;" in get_request
assert "memcmp(src + i, HEAD, head_len)" not in get_request
assert "memchr(p, ' ', remaining)" in get_request
for token in ("strstr(", "strcspn(", "strlen(", "strncpy("):
    assert token not in get_request, token

assert "memchr(s, '\\0', slen)" in parse_param
assert "memchr(s + i, '?', len - i)" in parse_param
assert "(i < len) && (s[i] == DLM)" in parse_param
assert "memcpy(tail, query, copy_len)" in parse_param
for token in ("strcspn(", "strncpy(", "strlen("):
    assert token not in parse_param, token

assert "memchr(opt, '\\0', optlen)" in parse_udprelay
assert "at >= s_addrlen" in parse_udprelay
assert "host_len >= addrlen" in parse_udprelay
assert "host[i] < '0' || host[i] > '9'" in parse_udprelay
assert "host[i] == ':' || host[i] == '%' || host[i] == '~'" in parse_udprelay
assert "strchr(" not in parse_udprelay_code
assert "s_addr[0] = '\\0'" in parse_udprelay
for token in ("strchr(", "strncpy(", "strcspn(", "atoi(", "strlen("):
    assert token not in parse_udprelay_code, token

recv_policy = Path("trunk/user/udpxy/src/udpxy_recv_retry_policy.h").read_text()
io_policy = Path("trunk/user/udpxy/src/udpxy_io_retry_policy.h").read_text()
recv_test = Path("trunk/user/udpxy/src/test/udpxy_recv_retry_policy.c").read_text()
assert '#include "udpxy_recv_retry_policy.h"' in caller
assert "udpxy_recv_with_retry( sockfd, httpbuf, sizeof(httpbuf) - 1U, 0 )" in read_command
assert "recv( sockfd, httpbuf" not in read_command
assert "udpxy_io_retry_on_error(err, &retries)" in recv_policy
assert '#include "udpxy_io_retry_policy.h"' in recv_policy
assert "UDPXY_IO_EINTR_RETRY_LIMIT" in io_policy
for token in (
    "test_eintr_then_request_bytes",
    "test_eintr_retry_limit",
    "test_non_eintr_error_and_eof",
    "UDPXY request receive bounded EINTR regression: PASS",
):
    assert token in recv_test
assert "get_request( httpbuf, (size_t)hlen, request, &rlen )" in read_command
assert '#include "udpxy_http_request_buffer_policy.h"' in caller
assert "char httpbuf[ DBUF_SZ + 1U ]" in read_command
assert "udpxy_recv_with_retry( sockfd, httpbuf, sizeof(httpbuf) - 1U, 0 )" in read_command
assert "udpxy_http_request_terminate(httpbuf, sizeof(httpbuf), hlen)" in read_command
assert read_command.index("udpxy_http_request_terminate(") < read_command.index('"HTTP buffer [%ld bytes] received\\n%s"')
assert "received < 0" in http_request_buffer_policy
assert "(size_t)received >= capacity" in http_request_buffer_policy
assert "buffer[(size_t)received] = '\\0';" in http_request_buffer_policy
for token in (
    "test_empty_and_full_payloads_are_terminated",
    "test_invalid_lengths_fail_without_mutating_buffer",
    "received HTTP request termination regression: PASS",
):
    assert token in http_request_buffer_test, token

for token in (
    "test_unterminated_request_buffer",
    "test_http_request_line_must_start_with_get",
    "prefixed",
    "leading_space",
    "unsupported_method",
    "test_length_delimited_parameters",
    "test_source_address_bounds_and_port",
    "high_byte_group",
    "5000junk",
    "source_len",
):
    assert token in test, token

paths = (
    ".github/workflows/udpxy-request-parser-stability.yml",
    "trunk/user/udpxy/src/udpxy_http_request_buffer_policy.h",
    "trunk/user/udpxy/src/test/udpxy_http_request_buffer_policy.c",
    "trunk/user/udpxy/src/rparse.c",
    "trunk/user/udpxy/src/rparse.h",
    "trunk/user/udpxy/src/udpxy.c",
    "trunk/user/udpxy/src/test/rparse_request_bounds.c",
    "scripts/check_udpxy_request_parser.py",
)
push, pr = workflow.split("  pull_request:", 1)[0], workflow.split("  pull_request:", 1)[1].split("permissions:", 1)[0]
for path in paths:
    quoted = '"' + path + '"'
    assert push.count(quoted) == 1, ("push path missing/duplicated", path)
    assert pr.count(quoted) == 1, ("pull_request path missing/duplicated", path)

assert xy_workflow.count('"trunk/user/udpxy/**"') == 1

print("UDPXY request parsing source and workflow contract: PASS")

# RTP extension length fields follow the complete CSRC list and are decoded as
# unsigned network-order bytes. ENOMEM reports the next minimum header size.
assert "header_len = RTP_HDR_SIZE + ((size_t)csrc_count * CSRC_SIZE)" in rtp_hdrlen
assert "(unsigned char)buf[header_len + 2U]" in rtp_hdrlen
assert "(unsigned char)buf[header_len + 3U]" in rtp_hdrlen
assert "extension_words * 4U" in rtp_hdrlen
assert "if (len < header_len)" in rtp_hdrlen
assert "XTLEN_OFFSET" not in rtp_header
assert "RTP_hdrlen(buf, pkt_len, &front_skip, log) != 0" in rtp_process
assert "(unsigned char)buf[pkt_len - 1U]" in rtp_process
assert "pad_len == 0U || pad_len > pkt_len - front_skip" in rtp_process
assert "*len = pkt_len - front_skip - pad_len" in rtp_process
assert "if (verify && pkt_len <" not in rtp_process
assert "while (ENOMEM == rc)" in read_rtp_file
assert "hdrlen > len" in read_rtp_file
assert "RTP_hdrlen(data, (size_t)offset, &hdrlen, log)" in read_rtp_file
assert "(len <= hdrlen)" in get_mstream_type
for token in (
    "test_extension_follows_complete_csrc_list",
    "test_extension_word_is_unsigned",
    "test_valid_padding_is_removed",
    "test_padding_is_validated_without_payload_verification",
    "check_invalid_padding(0x80U",
):
    assert token in rtp_test, token

print("UDPXY RTP variable-header and padding source contract: PASS")

# Scattered RTP packet-registry growth must be arithmetic-safe and transactional:
# a failed realloc must leave the old allocation and capacity available.
assert "udpxy_packet_registry_next_capacity" in packet_policy
assert "udpxy_packet_registry_next_capacity(" in register_packet
assert "struct iovec* new_registry = NULL;" in register_packet
assert "new_registry = realloc(" in register_packet
assert "if( NULL == new_registry )" in register_packet
assert register_packet.index("new_registry = realloc(") < register_packet.index("if( NULL == new_registry )")
assert register_packet.index("if( NULL == new_registry )") < register_packet.index("spc->pkt = new_registry;")
assert register_packet.index("spc->pkt = new_registry;") < register_packet.index("spc->max_pkt = (int32_t)next_capacity;")
assert "spc->pkt = realloc(" not in register_packet
assert "spc->max_pkt <<= 1" not in register_packet
assert "nmsgs > (ssize_t)INT32_MAX" in init_dstream_ctx
assert "(size_t)nmsgs > ((size_t)-1) / sizeof(ds->pkt[0])" in init_dstream_ctx
for token in (
    "test_registry_growth_doubles_available_capacity",
    "test_registry_growth_saturates_at_signed_capacity_limit",
    "test_registry_growth_rejects_invalid_state",
    "test_registry_growth_rejects_capacity_and_allocation_overflow",
    "UDPXY packet registry growth regression: PASS",
):
    assert token in packet_test, token

# send() on a TCP stream may be interrupted or accept only a prefix. A
# successful response requires every formatted header byte to be transmitted.
http_send_policy = Path("trunk/user/udpxy/src/udpxy_http_send_policy.h").read_text()
http_send_test = Path("trunk/user/udpxy/src/test/udpxy_http_send_policy.c").read_text()
response = body(caller, "send_http_response( int sockfd")
socket_sender = body(caller, "udpxy_http_socket_send(int fd")
assert '#include "udpxy_http_send_policy.h"' in caller
assert "return send(fd, buffer, length, 0);" in socket_sender
assert "udpxy_http_send_all_with(sockfd, msg, (size_t)msglen" in response
assert "nsent = send(" not in response
assert "(size_t)msglen >= sizeof(msg)" in response
assert "if (errno == EINTR)" in http_send_policy
assert "offset += (size_t)sent" in http_send_policy
assert "test_short_writes_and_eintr_complete_the_response" in http_send_test
assert "test_zero_write_fails_with_epipe" in http_send_test
