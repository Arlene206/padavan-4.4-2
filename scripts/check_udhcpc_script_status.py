#!/usr/bin/env python3
"""Verify udhcpc event-script status propagation and lease-state gating."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(relative):
    return (ROOT / relative).read_text()


def function_body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    pos = brace
    state = "code"
    while pos < len(source):
        ch = source[pos]
        next_ch = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "code":
            if ch == '"':
                state = "string"
            elif ch == "'":
                state = "char"
            elif ch == "/" and next_ch == "*":
                state = "block_comment"
                pos += 1
            elif ch == "/" and next_ch == "/":
                state = "line_comment"
                pos += 1
            elif ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return source[brace + 1:pos]
        elif state in ("string", "char"):
            if ch == "\\":
                pos += 1
            elif state == "string" and ch == '"':
                state = "code"
            elif state == "char" and ch == "'":
                state = "code"
        elif state == "block_comment":
            if ch == "*" and next_ch == "/":
                state = "code"
                pos += 1
        elif state == "line_comment" and ch == "\n":
            state = "code"
        pos += 1
    raise AssertionError("unterminated function: " + signature)


udhcp_dir = "trunk/user/busybox/busybox-1.24.x/networking/udhcp/"
dhcpc = read(udhcp_dir + "dhcpc.c")
signalpipe = read(udhcp_dir + "signalpipe.c")
d6_dhcpc = read(udhcp_dir + "d6_dhcpc.c")
dhcp6client = read(udhcp_dir + "dhcp6c.c")
select_fd_policy = read(udhcp_dir + "udhcp_select_fd_policy.h")
packet_source = read(udhcp_dir + "packet.c")
socket_policy = read(udhcp_dir + "udhcp_socket_policy.h")
dhcpd = read(udhcp_dir + "dhcpd.c")
common = read(udhcp_dir + "common.c")
common_header = read(udhcp_dir + "common.h")
option_parser = read(udhcp_dir + "option_parser_policy.h")
policy = read(udhcp_dir + "udhcpc_script_policy.h")
test = read(udhcp_dir + "tests/udhcpc_script_policy.c")
arpping_source = read(udhcp_dir + "arpping.c")
arp_conflict_policy = read(udhcp_dir + "udhcp_arp_conflict_policy.h")
spawn = read("trunk/user/busybox/busybox-1.24.x/libbb/vfork_daemon_rexec.c")
libbb = read("trunk/user/busybox/busybox-1.24.x/include/libbb.h")
workflow = read(".github/workflows/udhcpc-script-status-stability.yml")

assert '#include "udhcpc_script_policy.h"' in dhcpc

# Client unicast renewal/release sockets must be interface-bound. Keep
# the generic DHCP-server relay sender unbound so the kernel can route to
# a relay on another interface.
socket_name_policy = function_body(
    socket_policy, "udhcp_socket_interface_name(")
assert "strrchr(interface, ':')" in socket_name_policy
assert "memcpy(device, interface, length);" in socket_name_policy
assert "device[length] = '\\0';" in socket_name_policy
assert "length == 0U || length >= device_size" in socket_name_policy
assert '#include "udhcp_socket_policy.h"' in packet_source
send_impl = function_body(
    packet_source, "static int udhcp_send_kernel_packet_impl(")
assert send_impl.index("udhcp_socket_interface_name(interface, device, sizeof(device))") < send_impl.index("socket(PF_INET")
assert send_impl.index("setsockopt_bindtodevice(fd, device)") < send_impl.index("bind(fd,")
assert send_impl.index("setsockopt_bindtodevice(fd, device)") < send_impl.index("connect(fd,")
assert "saved_errno = errno;" in send_impl
assert "errno = udhcp_socket_operation_errno(result, saved_errno);" in send_impl
assert "saved_errno = udhcp_socket_operation_errno(-1, errno);" in send_impl
socket_operation_errno = function_body(
    socket_policy, "udhcp_socket_operation_errno(")
assert "operation_errno > 0 ? operation_errno : EIO" in socket_operation_errno
assert "test_socket_operation_errno_normalizes_cleanup_failures" in test
assert "test_socket_operation_errno_normalizes_cleanup_failures() != 0" in test
generic_send = function_body(packet_source, "int FAST_FUNC udhcp_send_kernel_packet(")
assert "udhcp_send_kernel_packet_impl(" in generic_send
assert "dest_port, NULL);" in generic_send
bound_send = function_body(
    packet_source, "int FAST_FUNC udhcp_send_kernel_packet_on_interface(")
assert "dest_port, interface);" in bound_send
client_sender = function_body(dhcpc, "static int bcast_or_ucast(")
assert "udhcp_send_kernel_packet_on_interface(packet" in client_sender
assert "client_config.interface" in client_sender
relay_sender = function_body(dhcpd, "static void send_packet_to_relay(")
assert "udhcp_send_kernel_packet(dhcp_pkt" in relay_sender
assert "udhcp_send_kernel_packet_on_interface" in common_header
assert "test_socket_interface_binding_normalizes_aliases_and_rejects_invalid_names" in test
assert "test_socket_interface_binding_normalizes_aliases_and_rejects_invalid_names() != 0" in test

# fd_set has FD_SETSIZE bits; never pass an unrepresentable descriptor
# to FD_SET/FD_ISSET. Fail closed before touching the fixed-size set.
select_fd_single = function_body(
    select_fd_policy, "udhcp_select_fd_fits_set(")
select_fd_pair = function_body(
    select_fd_policy, "udhcp_select_fd_pair_fits_set(")
assert "fd >= 0 && fd_set_size > 0 && fd < fd_set_size" in select_fd_single
assert "udhcp_select_fd_fits_set(signal_fd, fd_set_size)" in select_fd_pair
assert "extra_fd < 0 || udhcp_select_fd_fits_set(extra_fd, fd_set_size)" in select_fd_pair
assert '#include "udhcp_select_fd_policy.h"' in signalpipe
sp_set = function_body(signalpipe, "int FAST_FUNC udhcp_sp_fd_set(")
assert sp_set.index("udhcp_select_fd_pair_fits_set(") < sp_set.index("FD_ZERO(rfds);")
assert "errno = EOVERFLOW;" in sp_set and "return -1;" in sp_set
sp_read = function_body(signalpipe, "int FAST_FUNC udhcp_sp_read(")
assert sp_read.index("udhcp_select_fd_fits_set(signal_pipe.rd, FD_SETSIZE)") < sp_read.index("FD_ISSET(signal_pipe.rd, rfds)")
assert "errno = EOVERFLOW;" in sp_read and "return -1;" in sp_read
d4_main = function_body(dhcpc, "int udhcpc_main(")
assert d4_main.index("max_fd = udhcp_sp_fd_set(&rfds, sockfd);") < d4_main.index("if (max_fd < 0)") < d4_main.index("retval = select(max_fd + 1")
assert "select_error_cleanup_required = 1;" in d4_main
assert "udhcpc_select_error_requires_deconfig(" in d4_main
d6_main = function_body(d6_dhcpc, "int udhcpc6_main(")
assert d6_main.index("max_fd = udhcp_sp_fd_set(&rfds, sockfd);") < d6_main.index("if (max_fd < 0)") < d6_main.index("retval = select(max_fd + 1")
assert d6_main.index("if (max_fd < 0)") < d6_main.index("if (retval < 0)")
assert "udhcpc_select_error_requires_deconfig(" in d6_main
server_main = function_body(dhcpd, "int udhcpd_main(")
assert server_main.index("max_sock = udhcp_sp_fd_set(&rfds, server_socket);") < server_main.index("if (max_sock < 0)") < server_main.index("retval = select(max_sock + 1")
assert "errno = EOVERFLOW;" in server_main and "goto ret;" in server_main
assert '#include "udhcp_select_fd_policy.h"' in dhcp6client
d6_loop = function_body(dhcp6client, "static void client6_mainloop(void)\n{")
assert d6_loop.index("udhcp_select_fd_fits_set(csock, FD_SETSIZE)") < d6_loop.index("FD_SET(csock, &r)")
assert "errno = EOVERFLOW;" in d6_loop
assert "ret = -1;" in d6_loop
assert "test_select_fd_policy_rejects_out_of_range_descriptors" in test
assert "test_select_fd_policy_rejects_out_of_range_descriptors() != 0" in test

# A raw DHCP datagram must have non-underflowing, mutually consistent IPv4,
# UDP and fixed BOOTP/cookie lengths before header subtraction or packet copy.
raw_length_policy = function_body(policy, "udhcp_raw_packet_length_is_valid(")
assert "udp_header_length > maximum - minimum_dhcp_payload_length" in raw_length_policy
assert "ip_header_length > maximum - minimum_udp_length" in raw_length_policy
assert "received_length < ip_total_length" in raw_length_policy
assert "udp_length < minimum_udp_length" in raw_length_policy
assert "udp_length == ip_total_length - ip_header_length" in raw_length_policy
assert "test_raw_packet_lengths_reject_underflow_and_truncation" in test

raw_receiver = function_body(dhcpc, "static NOINLINE int udhcp_recv_raw_packet(")
raw_receiver_compact = "".join(raw_receiver.split())
assert raw_receiver.index("memset(&packet, 0, sizeof(packet));") < raw_receiver.index("recvmsg(fd, &msg, 0);")
assert raw_receiver.index("udhcp_raw_packet_length_is_valid(") < raw_receiver.index("/* verify IP checksum */")
assert raw_receiver.index("udhcp_raw_packet_length_is_valid(") < raw_receiver.index("if (packet.data.cookie")
assert raw_receiver.index("memset(dhcp_pkt, 0, sizeof(*dhcp_pkt));") < raw_receiver.index("memcpy(dhcp_pkt, &packet.data")
assert "offsetof(struct dhcp_packet, options)" in raw_receiver
assert "memcpy(dhcp_pkt, &packet.data, (size_t)bytes);" in raw_receiver
assert "test_raw_packet_lengths_reject_underflow_and_truncation() != 0" in test

# DHCPv6 has the same signed-length subtraction hazard and stale-tail risk.
d6_dhcpc = read(udhcp_dir + "d6_dhcpc.c")
assert '#include "udhcpc_script_policy.h"' in d6_dhcpc
d6_runner = function_body(d6_dhcpc, "static int d6_run_script(")
assert "script_status = spawn_and_wait(argv);" in d6_runner
assert "return script_status;" in d6_runner
assert "return EINVAL;" in d6_runner
assert "#define DECONFIG_PENDING 7" in d6_dhcpc
assert "static smallint deconfig_resume_state;" in d6_dhcpc
assert "d6_schedule_deconfig_retry(INIT_SELECTING)" in d6_dhcpc
assert "case DECONFIG_PENDING:" in d6_dhcpc

# A fatal DHCPv6 select error must not leave a configured address without
# its renewal client. Retain -R release semantics and retry failed deconfig.
d6_main = function_body(d6_dhcpc, "int udhcpc6_main(int argc UNUSED_PARAM")
d6_select_error = function_body(d6_main, "if (retval < 0)")
assert d6_select_error.index("if (errno == EINTR)") < d6_select_error.index('bb_perror_msg("select");')
assert "select_failed = 1;" in d6_select_error
assert "if (state == DECONFIG_PENDING)" in d6_select_error
assert d6_select_error.index("if (state == DECONFIG_PENDING)") < d6_select_error.index(
    "if (udhcpc_select_error_requires_deconfig(")
for active_state in ("state == BOUND", "state == RENEWING",
                     "state == RENEW_REQUESTED", "state == REBINDING"):
    assert active_state in d6_select_error
assert "if (opt & OPT_R)" in d6_select_error
assert d6_select_error.index("if (opt & OPT_R)") < d6_select_error.index(
    'script_status = d6_run_script(NULL, "deconfig", NULL);')
assert 'script_status = d6_run_script(NULL, "deconfig", NULL);' in d6_select_error
assert "d6_schedule_deconfig_retry(RELEASED);" in d6_select_error
assert "change_listen_mode(LISTEN_NONE);" in d6_select_error
assert "state = RELEASED;" in d6_select_error
assert "goto ret0;" in d6_select_error and "goto ret;" in d6_select_error
d6_exit_start = d6_main.index("\n ret0:")
d6_exit_end = d6_main.index("\n ret:", d6_exit_start + 1)
d6_exit_cleanup = d6_main[d6_exit_start:d6_exit_end]
assert "while (state == DECONFIG_PENDING)" in d6_exit_cleanup
assert "retval = select_failed ? 1 : 0;" in d6_exit_cleanup
assert "udhcpc_select_error_requires_deconfig(" in policy
assert "test_fatal_select_error_deconfigures_only_an_active_lease" in test

d6_script_call_lines = [
    line.strip() for line in d6_dhcpc.splitlines()
    if "d6_run_script(" in line
    and not line.lstrip().startswith("static int d6_run_script(")
]
assert d6_script_call_lines
assert all("= d6_run_script(" in line for line in d6_script_call_lines)
d6_validator = function_body(d6_dhcpc, "d6_option_list_is_well_formed(uint8_t *option,")
d6_find = function_body(d6_dhcpc, "static void *d6_find_option(")
d6_env = function_body(d6_dhcpc, "static int option_to_env_level(")
assert "udhcpc6_option_list_is_well_formed" in policy
assert "length < 4U" in policy and "length -= option_size;" in policy
option_code_decoder = function_body(policy, "udhcpc6_option_code_value(")
option_length_decoder = function_body(policy, "udhcpc6_option_payload_length(")
assert "option[0] << 8" in option_code_decoder
assert "option[2] << 8" in option_length_decoder
assert "udhcpc6_option_payload_length(options)" in function_body(policy, "udhcpc6_option_list_is_well_formed(")
assert "remaining < 4U" in d6_validator and "remaining -= option_size;" in d6_validator
assert "udhcpc6_option_code_value(option)" in d6_validator
assert "udhcpc6_option_payload_length(option)" in d6_validator
assert "option[0] != 0" not in d6_validator and "option[2] != 0" not in d6_validator
assert "depth > 1U" in d6_validator
assert "D6_OPT_IA_NA" in d6_validator and "option + 16" in d6_validator
assert "D6_OPT_IAADDR" in d6_validator and "option + 28" in d6_validator
assert "D6_OPT_IAPREFIX" in d6_validator and "option + 33" in d6_validator
assert "D6_OPT_CLIENTID" in d6_validator and "udhcpc6_duid_payload_is_valid(payload_length)" in d6_validator
assert "D6_OPT_SERVERID" in d6_validator
assert "D6_OPT_STATUS_CODE" in d6_validator and "udhcpc6_status_code_payload_is_valid(payload_length)" in d6_validator
duid_validator = function_body(policy, "udhcpc6_duid_payload_is_valid(")
client_id_matcher = function_body(policy, "udhcpc6_client_id_option_matches(")
assert "udhcpc6_duid_payload_is_valid(expected_length)" in client_id_matcher
assert "udhcpc6_duid_payload_is_valid(received_length)" in client_id_matcher
assert "expected_length != received_length" in client_id_matcher
assert "expected_option[4U + i] != received_option[4U + i]" in client_id_matcher
message_identity = function_body(
    policy, "udhcpc6_message_identity_is_valid("
)
assert "code == 1U" in message_identity and "code == 2U" in message_identity
assert "if (client_id)" in message_identity and "if (server_id" in message_identity
assert "udhcpc6_client_id_option_matches(expected_client_id, client_id)" in message_identity
d6_identity_start = d6_dhcpc.index("type_is_ok:")
d6_identity_end = d6_dhcpc.index(
    "option = d6_find_option(packet.d6_options, packet_end, D6_OPT_STATUS_CODE);",
    d6_identity_start,
)
d6_identity_checks = d6_dhcpc[d6_identity_start:d6_identity_end]
assert "udhcpc6_message_identity_is_valid(" in d6_identity_checks
assert "client_config.clientid" in d6_identity_checks
assert d6_identity_end < d6_dhcpc.index('d6_run_script(&packet, "nak"', d6_identity_end)
assert "test_dhcpv6_client_id_requires_exact_duid_echo" in test
assert "test_dhcpv6_client_id_requires_exact_duid_echo() != 0" in test
assert "test_dhcpv6_message_identity_requires_unique_server_and_matching_client" in test
assert "test_dhcpv6_message_identity_requires_unique_server_and_matching_client() != 0" in test
assert "payload_length >= 3U" in duid_validator and "payload_length <= 130U" in duid_validator
assert "test_dhcpv6_status_and_duid_payloads_validate_bounds" in test
assert "test_dhcpv6_status_and_duid_payloads_validate_bounds() != 0" in test
assert "move_from_unaligned16(status_code, option->data);" in d6_dhcpc
assert "status_code = ntohs(status_code);" in d6_dhcpc
assert "option->data[4]" not in d6_dhcpc
assert "d6_option_list_is_well_formed(option, option_end, 0U)" in d6_find
assert "udhcpc6_option_tlv_size" in d6_find and "remaining -= option_size;" in d6_find
assert "udhcpc6_option_payload_length(option)" in d6_find
assert "udhcpc6_option_code_value(option) == code" in d6_find
assert "xmemdup(opt, udhcpc6_option_payload_length(opt) + 4U)" in d6_dhcpc
assert "d6_option_list_is_well_formed(option, option_end, depth)" in d6_env
assert "remaining != 0U" in d6_env and "remaining -= option_size;" in d6_env
assert "udhcpc6_option_payload_length(option)" in d6_env
assert "udhcpc6_option_code_value(option)" in d6_env
assert "ntohl(preferred_lifetime)" in d6_env and "ntohl(valid_lifetime)" in d6_env
assert "udhcpc6_address_lifetimes_usable" in d6_env
assert "option + 4 + 4 + 4 + 1" in d6_env
assert "option[4 + 4 + 4]" in d6_env
assert 'packet_end < packet.d6_options' in d6_dhcpc
assert 'd6_option_list_is_well_formed(packet.d6_options, packet_end, 0U)' in d6_dhcpc
assert "static char **fill_envp(struct d6_packet *packet, uint8_t *packet_end)" in d6_dhcpc
assert "option_to_env(packet->d6_options, packet_end)" in d6_dhcpc
assert 'd6_run_script(&packet, "nak", packet_end)' in d6_dhcpc
d6_reply_start = d6_dhcpc.index("/* It's a D6_MSG_REPLY */")
d6_reply_marker = "state = BOUND;"
d6_reply_end = d6_dhcpc.index(d6_reply_marker, d6_reply_start) + len(d6_reply_marker)
d6_reply = d6_dhcpc[d6_reply_start:d6_reply_end]
assert "udhcpc6_option_tlv_size" in d6_reply
assert "udhcpc6_option_payload_length(iaaddr_cursor)" in d6_reply
assert "udhcpc6_option_code_value(iaaddr_cursor)" in d6_reply
assert "client6_data.ia_na->len" not in d6_reply
assert "udhcpc6_address_lifetimes_usable" in d6_reply
assert "udhcpc6_valid_lifetime_normalize(valid_lifetime)" in d6_reply
assert "script_status = d6_run_script(&packet," in d6_reply
assert "udhcpc_deconfig_retry_required(script_status)" in d6_reply
assert 'deconfig_status = d6_run_script(NULL, "deconfig", NULL);' in d6_reply
assert d6_reply.index("script_status = d6_run_script(&packet,") < d6_reply.index("state = BOUND;")
assert "if (!reply_ipv6)" in d6_reply and 'd6_run_script(NULL, "deconfig", NULL);' in d6_reply
assert "requested_ipv6 = NULL;" in d6_reply and "state = INIT_SELECTING;" in d6_reply
assert "lease_seconds < 0x10" not in d6_reply
assert "test_dhcpv6_tlv_lengths_are_bounded" in test
assert "test_dhcpv6_option_lists_consume_the_exact_span" in test
assert "extended_code" in test and "extended_length[260]" in test
assert "truncated_extended_length[259]" in test
assert "test_dhcpv6_lifetimes_discard_revoked_and_invalid_addresses" in test
assert "test_dhcpv6_option_lists_consume_the_exact_span() != 0" in test
d6_receiver = function_body(d6_dhcpc, "static NOINLINE int d6_recv_raw_packet(")
assert d6_receiver.index("memset(&packet, 0, sizeof(packet));") < d6_receiver.index("safe_read(fd, &packet, sizeof(packet));")
assert d6_receiver.index("udhcp_raw_packet_length_is_valid(") < d6_receiver.index("d6_dump_packet(&packet.data);")
assert d6_receiver.index("udhcp_raw_packet_length_is_valid(") < d6_receiver.index("memcpy(d6_pkt, &packet.data")
assert d6_receiver.index("memset(d6_pkt, 0, sizeof(*d6_pkt));") < d6_receiver.index("memcpy(d6_pkt, &packet.data")
assert "offsetof(struct d6_packet, d6_options)" in d6_receiver
assert "memcpy(d6_pkt, &packet.data, (size_t)bytes);" in d6_receiver
assert "udhcp_raw_packet_length_is_valid(48U, 40U, 0U" in test
assert "udhcp_raw_packet_length_is_valid(52U, 52U, 12U" in test



# Every automatic read must begin defined; blocking waits refresh it before use.
assert "unsigned timestamp_before_wait = 0;" in dhcpc
assert "unsigned timestamp_before_wait = timestamp_before_wait;" not in dhcpc
assert "tv.tv_sec = (long)udhcpc_listen_socket_wait_seconds(" in dhcpc
wait_remaining = function_body(policy, "udhcpc_wait_remaining_seconds(")
assert "timeout <= 0" in wait_remaining
assert "already_waited_sec >= (unsigned int)timeout" in wait_remaining
assert "return (unsigned int)timeout - already_waited_sec;" in wait_remaining

listen_reopen = function_body(policy, "udhcpc_listen_socket_reopen_required(")
assert "listen_mode != listen_none" in listen_reopen
assert "socket_fd < 0" in listen_reopen
listen_wait = function_body(policy, "udhcpc_listen_socket_wait_seconds(")
assert "UDHCP_LISTEN_SOCKET_RETRY_INTERVAL_SECONDS" in listen_wait
assert "udhcpc_listen_socket_reopen_required(" in listen_wait
assert "test_listener_socket_recovery_preserves_lease_deadline" in test

reopen_call = "udhcpc_listen_socket_reopen_required(listen_mode,"
assert reopen_call in dhcpc
reopen_at = dhcpc.index(reopen_call)
fd_set_at = dhcpc.index("max_fd = udhcp_sp_fd_set(&rfds, sockfd);")
assert reopen_at < fd_set_at
assert "change_listen_mode(listen_mode);" in dhcpc[reopen_at:fd_set_at]
assert "tv.tv_sec = (long)udhcpc_listen_socket_wait_seconds(" in dhcpc
assert "already_waited_sec +=\n\t\t\t\t\t\t(unsigned)monotonic_sec() - timestamp_before_wait;" in dhcpc
assert "if (udhcpc_wait_remaining_seconds(" in dhcpc
assert "timeout, already_waited_sec) > 0" in dhcpc
assert "test_select_wait_clamps_elapsed_timeout_before_unsigned_subtraction" in test
assert "test_select_wait_clamps_elapsed_timeout_before_unsigned_subtraction() != 0" in test

# Every received DHCPv4 reply must carry a one-byte message-type TLV.
# Normalize C whitespace because the production call is intentionally wrapped.
dhcpc_compact = "".join(dhcpc.split())
message_lookup = dhcpc_compact.index(
    "message_status=udhcp_get_option_with_length(&packet,DHCP_MESSAGE_TYPE,&message,&message_length)"
)
message_length_gate = dhcpc_compact.index(
    "udhcpc_message_type_option_length_valid(message_status,message_length)",
    message_lookup,
)
message_dispatch = dhcpc_compact.index("switch(state)", message_length_gate)
assert message_lookup < message_length_gate < message_dispatch
assert "test_message_type_option_requires_exactly_one_byte" in test
assert "udhcp_get_option(&packet,DHCP_MESSAGE_TYPE)" not in dhcpc_compact

# Validate the selected offer before entering REQUESTING. Address-less
# servers may omit server ID or explicitly return 0.0.0.0; a limited-broadcast
# server ID must never be sent back in a SELECT packet.
offer_start = dhcpc.index("if (*message == DHCPOFFER)")
offer_end = dhcpc.index("\n\t\t\tcontinue;\n\t\tcase REQUESTING:", offer_start)
offer = dhcpc[offer_start:offer_end]
offer_compact = "".join(offer.split())
offer_id_read = offer_compact.index(
    "server_id_status=udhcp_get_option_with_length(&packet,DHCP_SERVER_ID,&temp,&server_id_length)")
offer_id_length_check = offer_compact.index(
    "udhcpc_server_id_option_status_valid(server_id_status,server_id_length)")
offer_id_check = offer_compact.index(
    "udhcpc_server_id_rejected(0,0,server_id_status>0,server_addr)")
offer_request_state = offer_compact.index("state=REQUESTING;")
assert offer_id_read < offer_id_length_check < offer_id_check < offer_request_state
assert "received DHCP OFFER with malformed server ID, ignoring packet" in offer

# DHCP option TLV parsing validates header and full payload before use.
assert '#include "option_parser_policy.h"' in common
assert "udhcp_get_option_with_length" in common_header
option_lookup = function_body(common, "udhcp_get_option_internal(struct dhcp_packet *packet")
assert "int include_empty" in common
assert "include_empty || optionptr[OPT_LEN] != 0" in option_lookup
assert "found_value = optionptr + OPT_DATA;" in option_lookup
assert "found_length = optionptr[OPT_LEN];" in option_lookup
assert "*option_value = found_value;" in option_lookup
assert "*option_length = found_length;" in option_lookup
assert "return -1;" in option_lookup
assert "return 0;" in option_lookup
assert "return 1;" in option_lookup
length_api = function_body(common, "int FAST_FUNC udhcp_get_option_with_length(")
assert "option_length,1)" in "".join(length_api.split())
legacy_api = function_body(common, "uint8_t* FAST_FUNC udhcp_get_option(")
assert "option_length,0)" in "".join(legacy_api.split())
assert "udhcpc_server_id_option_status_valid" in policy
assert "returnlookup_status==0?option_length==0U:lookup_status==1&&option_length==sizeof(uint32_t);" in "".join(policy.split())
assert "test_server_id_option_requires_exactly_one_ipv4_address" in test
assert "test_server_id_option_requires_exactly_one_ipv4_address()!=0" in "".join(test.split())
assert "empty_server_id" in test and "udhcp_option_tlv_size(empty_server_id,2U,&total_size)" in "".join(test.split())
assert 'udhcp_option_tlv_size(const uint8_t *option' in option_parser
assert 'option[2] < 1U || option[2] > 3U' in option_parser
assert 'udhcp_option_overload_location_valid' in option_parser
assert 'remaining < 2U' in option_parser
assert 'payload_length > remaining - 2U' in option_parser
assert 'option[1] != 1U' in option_parser
assert 'option[2] < 1U || option[2] > 3U' in option_parser
option_parser_body = function_body(common, "udhcp_get_option_internal(struct dhcp_packet *packet")
tlv_guard = option_parser_body.index("udhcp_option_tlv_size(optionptr")
overload_check = option_parser_body.index("udhcp_option_overload_fields(optionptr")
length_access = option_parser_body.index("optionptr[OPT_LEN]")
cursor_advance = option_parser_body.index("optionptr += option_size")
assert tlv_guard < overload_check < length_access < cursor_advance
assert "*option_value = NULL;" in option_parser_body
assert option_parser_body.index("*option_value = NULL;") < option_parser_body.index("if (!packet)")
found_capture = option_parser_body.index("found_value = optionptr + OPT_DATA;")
found_cursor_advance = option_parser_body.index("optionptr += option_size", found_capture)
found_return = option_parser_body.rindex("return 1;")
assert found_capture < found_cursor_advance < found_return
assert "if (found) {" in option_lookup
assert option_lookup.index("optionptr += option_size") < option_lookup.rindex("if (found)")
assert option_lookup.index("*option_value = found_value;") > option_lookup.rindex("if (found)")
assert "return -1;" in option_lookup
assert option_lookup.index("*option_value = NULL;") < option_lookup.index("if (!packet)")
overload_location_check = option_parser_body.index("udhcp_option_overload_location_valid")
overload_seen_mark = option_parser_body.index("overload_seen = 1", overload_location_check)
assert overload_location_check < overload_check < overload_seen_mark
assert option_parser_body.count("in_overloaded_field = 1") == 2
assert 'if (!found && optionptr[OPT_CODE] == code &&' in option_parser_body
assert '(include_empty || optionptr[OPT_LEN] != 0)' in option_parser_body
assert 'if (found) {' in option_parser_body
assert '*option_value = found_value;' in option_parser_body
assert '*option_length = found_length;' in option_parser_body
assert 'if (rem < 0) continue' not in option_parser_body
assert "test_dhcp_option_tlv_bounds" in test
assert "test_dhcp_option_overload_is_a_validated_single_byte" in test
assert "test_dhcp_option_tlv_bounds() != 0" in test
assert "test_dhcp_option_overload_is_a_validated_single_byte() != 0" in test
assert "test_dhcp_option_overload_is_unique_to_main_field" in test
assert "test_dhcp_option_overload_is_unique_to_main_field() != 0" in test
assert 'option_parser_policy.h' in workflow
assert 'udhcpc_subnet_mask_prefix_length(uint32_t mask, unsigned int *prefix_length)' in policy
assert 'test_subnet_mask_requires_contiguous_network_bits' in test
assert 'test_subnet_mask_requires_contiguous_network_bits() != 0' in test
assert '#define BMASK(i) (udhcpc_option_bitmap_mask((unsigned)(i)))' in dhcpc
assert '#define BITMAP unsigned' in dhcpc
fill_envp = function_body(dhcpc, "static char **fill_envp(struct dhcp_packet *packet)")
ip_lists_guard = fill_envp.index(
    "udhcpc_fixed_width_option_list_is_well_formed("
)
scalar_guard = fill_envp.index(
    "udhcpc_fixed_width_scalar_option_is_well_formed("
)
scalar_invalid = fill_envp.index(
    'xasprintf("%s=!invalid!", opt_name)', scalar_guard
)
scalar_convert = fill_envp.index(
    "xmalloc_optname_optval(temp, &dhcp_optflags[i], opt_name)",
    scalar_guard
)
assert "!(dhcp_optflags[i].flags & OPTION_LIST)" in fill_envp
for scalar_type in ("OPTION_IP", "OPTION_U8", "OPTION_U16", "OPTION_U32", "OPTION_S32"):
    assert "option_type == " + scalar_type in fill_envp
assert "dhcp_option_lengths[option_type]" in fill_envp
assert scalar_guard < scalar_invalid < scalar_convert
assert "udhcpc_fixed_width_scalar_option_is_well_formed" in policy
assert "test_fixed_width_scalar_options_require_exact_size" in test
assert "test_fixed_width_scalar_options_require_exact_size() != 0" in test

static_routes_guard = fill_envp.index(
    "udhcpc_static_routes_option_is_well_formed("
)
ip_lists_invalid = fill_envp.index(
    'xasprintf("%s=!invalid!", opt_name)', ip_lists_guard
)
ip_lists_convert = fill_envp.index(
    "xmalloc_optname_optval(temp, &dhcp_optflags[i], opt_name)",
    ip_lists_guard
)
static_routes_invalid = fill_envp.index(
    'xasprintf("%s=!invalid!", opt_name)', static_routes_guard
)
static_routes_convert = fill_envp.index(
    "xmalloc_optname_optval(temp, &dhcp_optflags[i], opt_name)",
    static_routes_guard
)
assert "dhcp_optflags[i].flags & OPTION_LIST" in fill_envp
assert "option_type == OPTION_IP" in fill_envp
assert "option_type == OPTION_IP_PAIR" in fill_envp
assert "option_type == OPTION_IP ? 4U : 8U" in fill_envp
assert "temp[-OPT_DATA + OPT_LEN]" in fill_envp
assert ip_lists_guard < ip_lists_invalid < ip_lists_convert
assert static_routes_guard < static_routes_invalid < static_routes_convert
assert "udhcpc_fixed_width_option_list_is_well_formed" in policy
assert "udhcpc_6rd_option_is_well_formed" in policy
assert "udhcpc_6rd_option_is_well_formed" in fill_envp
assert "((dhcp_optflags[i].flags & OPTION_TYPE_MASK) == OPTION_STATIC_ROUTES)" in fill_envp
assert "#if ENABLE_FEATURE_UDHCP_RFC5969" in fill_envp
assert "((dhcp_optflags[i].flags & OPTION_TYPE_MASK) == OPTION_6RD)" in fill_envp
assert "while (len >= 4)" in dhcpc
assert "len -= 1 + 1 + 16;" in dhcpc
assert "len -= 1 + 1 + 16 + 4;" not in dhcpc
assert "test_6rd_option_rejects_invalid_prefixes_and_partial_br_addresses" in test
assert "test_6rd_option_rejects_invalid_prefixes_and_partial_br_addresses() != 0" in test
assert "test_fixed_width_option_lists_reject_partial_tuples" in test
assert "test_fixed_width_option_lists_reject_partial_tuples() != 0" in test
assert "test_static_routes_reject_malformed_trailing_tuples" in test
assert "test_static_routes_reject_malformed_trailing_tuples() != 0" in test
assert 'return 1U << (option_code % (sizeof(unsigned int) * 8U));' in policy
assert 'test_option_bitmap_mask_uses_unsigned_high_bit' in test
assert 'test_option_bitmap_mask_uses_unsigned_high_bit() != 0' in test
runner = function_body(dhcpc, "static int udhcp_run_script")
assert "int status;" in runner
assert "status = spawn_and_wait(argv);" in runner
assert "if (status != 0)" in runner
assert "DHCP event script %s failed with status %d" in runner
assert "return status;" in runner
assert "static void udhcp_run_script" not in dhcpc
assert 'opt_complementary = "O::x::T+:t+:A+"' in dhcpc

spawn_body = function_body(spawn, "int FAST_FUNC spawn_and_wait(char **argv)")
assert "return wait4pid(rc);" in spawn_body
assert "int spawn_and_wait(char **argv) FAST_FUNC;" in libbb
assert "Returns sig + 0x180 if child is killed by signal." in libbb

ack_start = dhcpc.index("if (*message == DHCPACK)")
nak_start = dhcpc.index("if (*message == DHCPNAK)", ack_start)
ack = dhcpc[ack_start:nak_start]
expired_policy = function_body(policy, "udhcpc_active_lease_expired(")
assert "lease_deadlines_valid" in expired_policy
assert "udhcpc_deadline_remaining_seconds(now, expiry_deadline) == 0U" in expired_policy
assert "test_failed_renewal_expiry_forces_deconfiguration" in test
assert "test_failed_renewal_expiry_forces_deconfiguration() != 0" in test

subnet_validation = function_body(dhcpc, "static int udhcpc_subnet_mask_option_valid")
subnet_validation_compact = "".join(subnet_validation.split())
assert "udhcp_get_option_with_length(packet,DHCP_SUBNET," in subnet_validation_compact
assert "udhcpc_subnet_mask_option_status_valid(lookup_status,option_length)" in subnet_validation_compact
assert "lookup_status==0" in subnet_validation_compact
assert "if (option == NULL)" in subnet_validation
assert "udhcpc_subnet_mask_prefix_length(ntohl(subnet)" in subnet_validation
subnet_status_policy = function_body(
    policy, "udhcpc_subnet_mask_option_status_valid("
)
subnet_status_compact = "".join(subnet_status_policy.split())
assert "udhcpc_uint32_option_status_valid(lookup_status,option_length)" in subnet_status_compact
assert "test_subnet_mask_option_status_rejects_invalid_presence" in test
assert "test_subnet_mask_option_status_rejects_invalid_presence() != 0" in test
subnet_gate = ack.index("if (!udhcpc_subnet_mask_option_valid(&packet))")
subnet_retry = ack.index("udhcpc_script_failure_prepare_retry", subnet_gate)
subnet_continue = ack.index("continue;", subnet_retry)
lease_time_read = ack.index(
    "lease_time_status = udhcp_get_option_with_length("
)
lease_time_validate = ack.index(
    "if (!udhcpc_lease_time_option_status_valid(", lease_time_read)
lease_time_retry = ack.index(
    "udhcpc_script_failure_prepare_retry", lease_time_validate)
lease_time_continue = ack.index("continue;", lease_time_retry)
lease_time_default = ack.index("if (lease_time_status == 0)", lease_time_continue)
lease_time_fallback = ack.index(
    "udhcpc_lease_time_effective(0U, 0)", lease_time_default)
lease_time_decode = ack.index(
    "move_from_unaligned32(lease_seconds, lease_time_option)",
    lease_time_default)
lease_time_normalize = ack.index(
    "udhcpc_lease_time_effective(", lease_time_decode)
lease_time_policy = function_body(
    policy, "udhcpc_uint32_option_status_valid(")
lease_time_policy_compact = "".join(lease_time_policy.split())
assert "lookup_status==0?option_length==0U:" in lease_time_policy_compact
assert ("lookup_status==1&&option_length==sizeof(uint32_t)"
        in lease_time_policy_compact)
test_compact = "".join(test.split())
assert "test_lease_time_option_requires_exactly_one_uint32" in test_compact
assert "test_lease_time_option_requires_exactly_one_uint32()!=0||" in test_compact
assert (subnet_gate < subnet_retry < subnet_continue < lease_time_read <
        lease_time_validate < lease_time_retry < lease_time_continue <
        lease_time_default < lease_time_fallback < lease_time_decode <
        lease_time_normalize)
script_call = ack.index("script_status = udhcp_run_script")
failure_gate = ack.index("if (script_status != 0)", script_call)
retry = ack.index("udhcpc_script_failure_prepare_retry", failure_gate)
cleanup_gate = ack.index(
    "udhcpc_bound_script_failure_requires_deconfig(", retry)
assert "state == REQUESTING" in ack[cleanup_gate:cleanup_gate + 160]
deconfig_call = ack.index('deconfig_status = udhcp_run_script(NULL, "deconfig");',
                          cleanup_gate)
cleanup_retry_gate = ack.index(
    "udhcpc_deconfig_retry_required(deconfig_status)", deconfig_call)
cleanup_retry = ack.index(
    "udhcpc_schedule_deconfig_retry(INIT_SELECTING, 0,", cleanup_retry_gate)
cleanup_continue = ack.index("continue;", cleanup_retry)
cleanup_state = ack.index("state = INIT_SELECTING;", cleanup_continue)
failed_script_end = ack.index(
    "The callback can consume the whole lease.", script_call
)
failed_script_block = ack[script_call:failed_script_end]
expiry_gate = failed_script_block.index("udhcpc_active_lease_expired(")
expiry_deconfig = failed_script_block.index('deconfig_status = udhcp_run_script(NULL, "deconfig");', expiry_gate)
expiry_retry_gate = failed_script_block.index(
    "udhcpc_deconfig_retry_required(deconfig_status)", expiry_deconfig
)
expiry_retry = failed_script_block.index(
    "udhcpc_schedule_deconfig_retry(INIT_SELECTING, 0,", expiry_retry_gate
)
expiry_retry_continue = failed_script_block.index("continue;", expiry_retry)
expiry_reset_state = failed_script_block.index("state = INIT_SELECTING;", expiry_retry_continue)
expiry_reset_continue = failed_script_block.index("continue;", expiry_reset_state)
active_retry = failed_script_block.index("udhcpc_active_lease_retry_plan(", expiry_reset_continue)
assert (
    expiry_gate < expiry_deconfig < expiry_retry_gate < expiry_retry <
    expiry_retry_continue < expiry_reset_state < expiry_reset_continue <
    active_retry
)
assert "lease_deadlines_valid = 0;" in failed_script_block[expiry_gate:expiry_deconfig]
assert "change_listen_mode(LISTEN_RAW);" in failed_script_block[expiry_reset_state:expiry_reset_continue]
assert "client_config.first_secs = 0;" in failed_script_block[expiry_reset_state:expiry_reset_continue]
assert "requested_ip = 0;" in failed_script_block[expiry_reset_state:expiry_reset_continue]
assert "timeout = 0;" in failed_script_block[expiry_reset_state:expiry_reset_continue]
assert "packet_num = 0;" in failed_script_block[expiry_reset_state:expiry_reset_continue]
final_continue = ack.index("continue;", cleanup_state)
bound_publish = ack.index("state = BOUND;", final_continue)
assert (script_call < failure_gate < retry < cleanup_gate < deconfig_call <
        cleanup_retry_gate < cleanup_retry < cleanup_continue < cleanup_state <
        final_continue < bound_publish)
assert "script_status != 0" in ack[failure_gate:final_continue]
assert "if (state == REQUESTING)" in ack[failure_gate:retry]
assert "tryagain_timeout" in ack[retry:cleanup_gate]
assert "script_elapsed" in ack[retry:cleanup_gate]
assert "change_listen_mode(LISTEN_RAW);" in ack[cleanup_state:final_continue]
assert "requested_ip = 0;" in ack[cleanup_state:final_continue]
for forbidden_commit in (
    "server_addr = udhcpc_server_addr_after_ack(",
    "already_waited_sec = script_elapsed;",
    "timeout = lease_seconds / 2;",
    "requested_ip = packet.yiaddr;",
    "state = BOUND;",
):
    assert forbidden_commit not in ack[script_call:final_continue], forbidden_commit
lease_script_plan_commit = ack.index(
    "lease_plan_status = udhcpc_lease_script_plan(", final_continue)
lease_expiry_commit = ack.index("if (lease_plan_status != 0)", lease_script_plan_commit)
lease_cleanup_commit = ack.index('deconfig_status = udhcp_run_script(NULL, "deconfig");',
                                 lease_expiry_commit)
lease_cleanup_retry = ack.index("udhcpc_schedule_deconfig_retry(INIT_SELECTING, 0,",
                                lease_cleanup_commit)
lease_cleanup_continue = ack.index("continue;", lease_cleanup_retry)
server_address_commit = ack.index("server_addr = udhcpc_server_addr_after_ack(",
                                  lease_cleanup_continue)
t1_deadline_commit = ack.index("lease_t1_deadline = start + renewal_seconds;", server_address_commit)
t2_deadline_commit = ack.index("lease_t2_deadline = start + rebinding_seconds;", t1_deadline_commit)
expiry_deadline_commit = ack.index("lease_expiry_deadline = start + lease_seconds;", t2_deadline_commit)
requested_ip_commit = ack.index("requested_ip = packet.yiaddr;", expiry_deadline_commit)
bound_transition = ack.index("state = BOUND;", requested_ip_commit)
assert (final_continue < lease_script_plan_commit < lease_expiry_commit <
        lease_cleanup_commit < lease_cleanup_retry < lease_cleanup_continue <
        server_address_commit < t1_deadline_commit < t2_deadline_commit <
        expiry_deadline_commit < requested_ip_commit < bound_transition)
assert "state == REBINDING" in ack[server_address_commit:bound_transition]
assert "server_id_status > 0" in ack[server_address_commit:bound_transition]
assert "udhcpc_server_addr_after_ack" in policy
assert "test_ack_updates_server_address_after_rebinding" in test
assert "decline_server_addr == alternate_server" in test
assert "test_ack_updates_server_address_after_rebinding() != 0" in test
ack_clock_start = ack.index("start = monotonic_sec();")
arp_probe_start = ack.index("arp_probe_start_ms = monotonic_ms();")
script_call = ack.index("script_status = udhcp_run_script")
assert ack_clock_start < arp_probe_start < script_call
assert "script_elapsed = (unsigned)monotonic_sec() - start;" in ack
lease_script_plan = ack.index("lease_plan_status = udhcpc_lease_script_plan(")
lease_expiry_gate = ack.index("if (lease_plan_status != 0)", lease_script_plan)
lease_deconfig = ack.index('deconfig_status = udhcp_run_script(NULL, "deconfig");',
                           lease_expiry_gate)
lease_deconfig_retry = ack.index("udhcpc_schedule_deconfig_retry(INIT_SELECTING, 0,",
                                 lease_deconfig)
lease_deconfig_continue = ack.index("continue;", lease_deconfig_retry)
server_address_commit = ack.index("server_addr = udhcpc_server_addr_after_ack(",
                                  lease_deconfig_continue)
t1_deadline_commit = ack.index("lease_t1_deadline = start + renewal_seconds;", server_address_commit)
t2_deadline_commit = ack.index("lease_t2_deadline = start + rebinding_seconds;", t1_deadline_commit)
expiry_deadline_commit = ack.index("lease_expiry_deadline = start + lease_seconds;", t2_deadline_commit)
requested_ip_commit = ack.index("requested_ip = packet.yiaddr;", expiry_deadline_commit)
bound_transition = ack.index("state = BOUND;", requested_ip_commit)
assert (final_continue < lease_script_plan < lease_expiry_gate <
        lease_deconfig < lease_deconfig_retry < lease_deconfig_continue <
        server_address_commit < t1_deadline_commit < t2_deadline_commit <
        expiry_deadline_commit < requested_ip_commit < bound_transition)
assert "already_waited_sec = script_elapsed;" not in ack
lease_plan_call = "udhcpc_lease_script_plan(lease_seconds,renewal_seconds,script_elapsed," in "".join(ack.split())
assert lease_plan_call
assert "renew_at = renewal_seconds" in policy
assert "renew_at - script_elapsed" in policy
assert "script_elapsed >= lease_seconds" in policy
assert "*already_waited_sec = 0;" in policy
assert "*timeout = 0;" in policy
assert "test_successful_event_script_consumes_only_the_elapsed_lease_time" in test
assert "test_successful_event_script_consumes_only_the_elapsed_lease_time() != 0" in test
assert "DHCPACK for %s" in ack

# The exported lease duration and internal timer must share one normalization.
fill_envp = function_body(dhcpc, "static char **fill_envp")
assert "if (code == DHCP_SUBNET)" in fill_envp
assert "udhcpc_subnet_mask_prefix_length(ntohl(subnet)" in fill_envp
assert 'xasprintf("mask=%u", subnet_prefix_length)' in fill_envp
assert "mton(subnet)" not in fill_envp
assert "if (code == DHCP_LEASE_TIME)" in fill_envp
assert "udhcp_get_option32(packet, code)" in fill_envp
assert "udhcpc_lease_time_effective(" in fill_envp
assert 'xasprintf("%s=%u", opt_name' in fill_envp
lease_ack_start = ack.index(
    "lease_time_status = udhcp_get_option_with_length("
)
lease_ack = ack[lease_ack_start:ack.index(
    "#if ENABLE_FEATURE_UDHCPC_ARPING", lease_ack_start
)]
lease_ack_compact = "".join(lease_ack.split())
lease_read = lease_ack_compact.index(
    "lease_time_status=udhcp_get_option_with_length(&packet,DHCP_LEASE_TIME,&lease_time_option,&lease_time_length)"
)
lease_length_check = lease_ack_compact.index(
    "udhcpc_lease_time_option_status_valid(lease_time_status,lease_time_length)"
)
lease_bad_retry = lease_ack_compact.index(
    "udhcpc_script_failure_prepare_retry(1,tryagain_timeout,0,&timeout,&already_waited_sec,&packet_num)"
)
lease_default = lease_ack_compact.index("lease_time_status==0")
lease_decode = lease_ack_compact.index(
    "move_from_unaligned32(lease_seconds,lease_time_option)"
)
assert lease_read < lease_length_check < lease_bad_retry < lease_default < lease_decode
assert "udhcpc_lease_time_effective(0U, 0)" in lease_ack
assert "udhcpc_lease_time_effective(" in lease_ack
assert "udhcp_get_option32(&packet, DHCP_LEASE_TIME)" not in ack
assert "udhcpc_lease_time_option_status_valid(int lookup_status," in policy
assert "lookup_status == 0 ? option_length == 0U" in policy
assert "lookup_status == 1 && option_length == sizeof(uint32_t)" in policy
assert "test_lease_time_option_requires_exactly_one_uint32" in test
assert "test_lease_time_option_requires_exactly_one_uint32()!=0||" in "".join(test.split())
assert "lease_seconds < 0x10" not in lease_ack
assert "lease_seconds >= 0x10000000" not in lease_ack
assert "UDHCP_LEASE_TIME_DEFAULT_SECONDS 3600U" in policy
assert "UDHCP_LEASE_TIME_MIN_SECONDS 0x10U" in policy
assert "UDHCP_LEASE_TIME_MAX_SECONDS 0x0fffffffU" in policy
assert "test_effective_lease_time_bounds_match_client_timer" in test
assert "test_effective_lease_time_bounds_match_client_timer() != 0" in test

# A failed deconfig blocks NAK/expiry/release/manual-renew state transitions.
assert "#define DECONFIG_PENDING 7" in dhcpc
assert "static smallint deconfig_resume_state;" in dhcpc
scheduler = function_body(dhcpc, "udhcpc_schedule_deconfig_retry(")
assert "struct udhcpc_deconfig_retry_plan plan;" in scheduler
assert "udhcpc_deconfig_retry_plan_init(&plan, resume_state, release_on_usr2," in scheduler
assert "change_listen_mode(LISTEN_NONE)" in scheduler
assert "state = DECONFIG_PENDING;" in scheduler
assert "deconfig_resume_state = plan.resume_state;" in scheduler
assert "deconfig_release_on_usr2 = plan.release_on_usr2;" in scheduler
assert "*timeout = plan.timeout;" in scheduler
assert "*packet_num = plan.packet_num;" in scheduler
assert "*already_waited_sec = plan.already_waited_sec;" in scheduler
assert "static smallint deconfig_release_on_usr2;" in dhcpc
manual_renew = dhcpc[dhcpc.index("case SIGUSR1:"):dhcpc.index("case SIGUSR2:")]
assert "udhcpc_schedule_deconfig_retry(INIT_SELECTING, state == RENEW_REQUESTED," in " ".join(manual_renew.split())
pending = dhcpc.rindex("case DECONFIG_PENDING:")
pending_end = dhcpc.index("/* case RELEASED:", pending)
pending_body = dhcpc[pending:pending_end]
assert 'udhcp_run_script(NULL, "deconfig")' in pending_body
assert "udhcpc_deconfig_retry_required(deconfig_status)" in pending_body
assert "state = deconfig_resume_state;" in pending_body
assert "change_listen_mode(LISTEN_RAW)" in pending_body
nak_start = dhcpc.index('bb_info_msg("Received DHCP NAK")')
nak_end = dhcpc.index("change_listen_mode(LISTEN_RAW);", nak_start)
nak = dhcpc[nak_start:nak_end]
assert "udhcpc_deconfig_retry_required(deconfig_status)" in nak
assert "udhcpc_schedule_deconfig_retry(INIT_SELECTING" in nak


# A NAK during initial REQUESTING does not trigger deconfig; a NAK after an
# acquired lease must deconfigure before returning to INIT_SELECTING.
nak_branch_start = dhcpc.index("if (*message == DHCPNAK)")
nak_branch_end = dhcpc.index("/* case BOUND: - ignore all packets */", nak_branch_start)
nak_branch = dhcpc[nak_branch_start:nak_branch_end]
assert "udhcpc_nak_requires_deconfig(state == REQUESTING)" in nak_branch
assert "udhcpc_nak_requires_deconfig(int requesting)" in policy
assert "test_nak_only_deconfigures_an_active_lease" in test
assert "test_nak_only_deconfigures_an_active_lease() != 0" in test
ack_branch_start = dhcpc.index("if (*message == DHCPACK)")
ack_branch_end = dhcpc.index("if (*message == DHCPNAK)", ack_branch_start)
ack_branch = dhcpc[ack_branch_start:ack_branch_end]
assert "udhcpc_server_id_rejected(state == REBINDING" in ack_branch
assert "received DHCP ACK with wrong server ID" in ack_branch
ack_branch_compact = "".join(ack_branch.split())
ack_id_read = ack_branch_compact.index(
    "server_id_status=udhcp_get_option_with_length(&packet,DHCP_SERVER_ID,&server_id_option,&server_id_length)")
ack_id_length_check = ack_branch_compact.index(
    "udhcpc_server_id_option_status_valid(server_id_status,server_id_length)")
ack_id_check = ack_branch_compact.index(
    "udhcpc_server_id_rejected(state==REBINDING,server_addr,server_id_status>0,svid)")
ack_subnet_check = ack_branch_compact.index("udhcpc_subnet_mask_option_valid(&packet)")
assert ack_id_read < ack_id_length_check < ack_id_check < ack_subnet_check
assert "test_ack_server_id_filter_respects_selected_server" in test
assert "test_ack_server_id_filter_respects_selected_server()!=0" in "".join(test.split())
assert "udhcpc_server_id_rejected(1, selected_server, 1, 0)" in test
assert "udhcpc_nak_server_id_rejected(1, original_server, 1, 0)" in test
assert "!udhcpc_server_id_rejected(0, 0, 1, 0)" in test
assert "udhcpc_server_id_rejected(0, selected_server, 1, 0)" in test
assert "!udhcpc_nak_server_id_rejected(0, 0, 1, 0)" in test
assert "udhcpc_nak_server_id_rejected(0, original_server, 1, 0)" in test
assert "udhcpc_server_id_rejected(0, 0, 1, 0xffffffffU)" in test
assert "udhcpc_server_id_rejected(0, 0xffffffffU, 1, 0xffffffffU)" in test
assert "udhcpc_server_id_rejected(1, selected_server, 1, 0xffffffffU)" in test
assert "udhcpc_nak_server_id_rejected(0, 0, 1, 0xffffffffU)" in test
assert "udhcpc_nak_server_id_rejected(0, 0xffffffffU, 1, 0xffffffffU)" in test
assert "udhcpc_nak_server_id_rejected(1, original_server, 1, 0xffffffffU)" in test
assert "udhcpc_server_addr_after_ack(0, 0, 1, 0) == 0" in test

nak_branch_compact = "".join(nak_branch.split())
policy_compact = "".join(policy.split())
test_compact = "".join(test.split())
nak_id_read = nak_branch_compact.index(
    "server_id_status=udhcp_get_option_with_length(&packet,DHCP_SERVER_ID,&temp,&server_id_length)")
nak_id_length_check = nak_branch_compact.index(
    "udhcpc_server_id_option_status_valid(server_id_status,server_id_length)")
nak_id_check = nak_branch_compact.index(
    "udhcpc_nak_server_id_rejected(state==REBINDING,server_addr,server_id_status>0,svid)")
nak_event = nak_branch_compact.index('udhcp_run_script(&packet,"nak")')
nak_deconfig = nak_branch_compact.index('udhcp_run_script(NULL,"deconfig")')
nak_retry = nak_branch_compact.index("udhcpc_schedule_deconfig_retry(INIT_SELECTING", nak_deconfig)
assert nak_id_read < nak_id_length_check < nak_id_check < nak_event < nak_deconfig < nak_retry
assert "received DHCP NAK with wrong" in nak_branch
assert ("staticinlineintudhcpc_server_id_rejected(intrebinding,uint32_texpected_server_id,"
        "intserver_id_present,uint32_treceived_server_id)") in policy_compact
assert ("if(server_id_present&&(received_server_id==0xffffffffU||(received_server_id==0U&&(rebinding||expected_server_id!=0U))))return1;"
        "if(rebinding)return!server_id_present;"
        "returnexpected_server_id!=0&&(!server_id_present||received_server_id!=expected_server_id)") in policy_compact
assert "returnudhcpc_server_id_rejected(rebinding,expected_server_id,server_id_present,received_server_id);" in policy_compact
assert "test_nak_server_id_filter_respects_rebinding_broadcast" in test
assert "test_nak_server_id_filter_respects_rebinding_broadcast()!=0" in test_compact
assert "udhcpc_nak_requires_deconfig(state==REQUESTING)" in nak_branch_compact[nak_event:nak_retry]

# A REBINDING request is broadcast to any server; don't pin its DHCPNAK to
# the server that issued the original lease. Missing server IDs stay invalid.
assert "state == REBINDING, server_addr" in nak_branch
assert "if (rebinding)" in policy
assert "return !server_id_present;" in policy
assert "test_nak_server_id_filter_respects_rebinding_broadcast" in test

# leasefail is advisory: its exit status must not suppress retry/background/
# abort behavior after DHCP discovery is exhausted.
leasefail_start = dhcpc.index("\n leasefail:")
leasefail_end = dhcpc.index("\n\t\t\tcase REQUESTING:", leasefail_start)
leasefail = dhcpc[leasefail_start:leasefail_end]
assert 'udhcp_run_script(NULL, "leasefail");' in leasefail
assert 'script_status = udhcp_run_script(NULL, "leasefail")' not in leasefail
assert "timeout = udhcpc_retry_delay(tryagain_timeout);" in leasefail
assert "timeout = tryagain_timeout;" not in leasefail
assert 'opt_complementary = "O::x::T+:t+:A+"' in dhcpc
assert "packet_num = 0;" in leasefail
assert "continue;" in leasefail
assert leasefail.index('udhcp_run_script(NULL, "leasefail");') < leasefail.index("udhcpc_retry_delay(tryagain_timeout);") < leasefail.index("continue;")

# getopt32's T+ accepts zero. Combined with -t 0 (unlimited retries), an
# unnormalized discovery timeout skips select() and sends DHCPDISCOVER in a
# tight loop. Normalize the configured timeout before the state machine starts.
client_main = function_body(dhcpc, "int udhcpc_main(")
discovery_floor = client_main.index(
    "discover_timeout = udhcpc_retry_delay(discover_timeout);"
)
discovery_init = client_main.index("state = INIT_SELECTING;")
assert client_main.index('opt_complementary = "O::x::T+:t+:A+"') < discovery_floor
assert client_main.index("opt = getopt32(") < discovery_floor < discovery_init
assert client_main.count("timeout = discover_timeout;") == 2
assert "if (!discover_retries || packet_num < discover_retries)" in client_main
assert "udhcpc_retry_delay(int retry_timeout)" in policy
assert "return retry_timeout > 0 ? retry_timeout : 1;" in policy
assert "test_discovery_retry_delay_has_one_second_floor" in test
assert "test_discovery_retry_delay_has_one_second_floor() != 0" in test

# DHCPv6 accepts the same T+ and A+ options. Normalize both values before
# entering its event loop, just as IPv4 does, so -T 0/-t 0 cannot busy-spin
# and -A 0 cannot trigger an immediate leasefail retry.
client6_main = function_body(d6_dhcpc, "int udhcpc6_main(")
discovery6_floor = client6_main.index(
    "discover_timeout = udhcpc_retry_delay(discover_timeout);"
)
discovery6_init = client6_main.index("state = INIT_SELECTING;")
assert 'opt_complementary = "O::x::T+:t+:A+"' in client6_main
assert client6_main.index("opt = getopt32(") < discovery6_floor < discovery6_init
leasefail6_start = d6_dhcpc.index("\n leasefail:")
leasefail6_end = d6_dhcpc.index("\n\t\t\tcase REQUESTING:", leasefail6_start)
leasefail6 = d6_dhcpc[leasefail6_start:leasefail6_end]
assert "timeout = udhcpc_retry_delay(tryagain_timeout);" in leasefail6
assert "timeout = tryagain_timeout;" not in leasefail6
assert leasefail6.index('d6_run_script(NULL, "leasefail", NULL);') < leasefail6.index(
    "udhcpc_retry_delay(tryagain_timeout);"
) < leasefail6.index("continue;")

# If daemonizing succeeds but atomically republishing the child PID identity
# fails, never leave a bound address running without a manageable renewer.
background_body = function_body(dhcpc, "static int client_background(")
assert "return -1;" in background_body
assert "return 0;" in background_body
assert "bb_perror_msg_and_die" not in background_body
assert dhcpc.count("if (client_background() != 0)") == 2
assert "udhcpc_background_failure_requires_deconfig" in policy
assert "test_background_pidfile_failure_cleans_only_an_active_lease" in test
assert "udhcpc_background_failure_requires_deconfig(state == BOUND)" in client_main
bound_background_failure = client_main[client_main.index(
    "if (client_background() != 0)", client_main.index("state = BOUND;")
):client_main.index("continue; /* back to main loop */",
    client_main.index("if (client_background() != 0)", client_main.index("state = BOUND;")))]
assert "udhcpc_schedule_deconfig_retry(RELEASED, 0," in bound_background_failure
assert "background_pidfile_failed = 1;" in bound_background_failure
assert "goto ret0;" in bound_background_failure
assert "retval = (background_pidfile_failed || select_failed) ? 1 : 0;" in client_main
select_error = function_body(client_main, "if (retval < 0)")
assert select_error.index("if (errno == EINTR)") < select_error.index('bb_perror_msg("select");')
assert "continue;" in select_error
assert "select_failed = 1;" in select_error
assert "udhcpc_select_error_requires_deconfig(" in select_error
for active_state in ("state == BOUND", "state == RENEWING",
                     "state == RENEW_REQUESTED", "state == REBINDING",
                     "state == DECONFIG_PENDING"):
    assert active_state in select_error
assert "select_error_cleanup_required = 1;" in select_error
assert "goto ret0;" in select_error
assert "retval = 1;" in select_error
assert "goto ret;" in select_error
assert 'bb_perror_msg_and_die("select")' not in select_error
select_error_policy = function_body(
    policy, "udhcpc_select_error_requires_deconfig(")
assert "return lease_active != 0;" in select_error_policy
ret0_cleanup = client_main[client_main.index(" ret0:"):]
assert "select_error_cleanup_required" in ret0_cleanup
assert "test_fatal_select_error_deconfigures_only_an_active_lease" in test
assert "test_fatal_select_error_deconfigures_only_an_active_lease() != 0" in test
leasefail_background = leasefail[leasefail.index("if (client_background() != 0)"):]
assert "retval = 1;" in leasefail_background
assert "goto ret;" in leasefail_background



arpping_body = function_body(arpping_source, "int FAST_FUNC arpping(")
arpping_compact = "".join(arpping_body.split())
arp_policy_compact = "".join(arp_conflict_policy.split())
assert '#include "udhcp_arp_conflict_policy.h"' in arpping_source
assert ("staticinlineintudhcp_arp_reply_is_conflict(constuint8_t*safe_mac,"
        "constuint8_t*reply_mac)") in arp_policy_compact
assert "if(!safe_mac||!reply_mac)return1;" in arp_policy_compact
assert "udhcp_arp_reply_is_conflict(safe_mac,arp.sHaddr)" in arpping_compact
assert "test_arp_reply_ignores_the_client_mac" in test
assert "test_arp_reply_ignores_the_client_mac()!=0" in "".join(test.split())
assert "Returns 1 for no conflict, 0 for conflict, and -1 on probe I/O error." in arpping_source
assert "rv = -1;" in arpping_body
assert "send_result != (int)sizeof(arp)" in arpping_body
assert "if (r < 0)" in arpping_body
assert "if (r <= 0)" in arpping_body

arp_start = dhcpc.index("arp_probe_status = arpping(")
arp_end = dhcpc.index("temp_addr.s_addr = packet.yiaddr", arp_start)
arp_conflict = dhcpc[arp_start:arp_end]
arp_conflict_compact = "".join(arp_conflict.split())
assert ("arpping(packet.yiaddr,client_config.client_mac,(uint32_t)0,"
        "client_config.client_mac,client_config.interface,arpping_ms)") in arp_conflict_compact
assert "udhcpc_arp_probe_failed(arp_probe_status)" in arp_conflict
assert "if (state == REQUESTING)" in arp_conflict
assert "udhcpc_script_failure_prepare_retry(1," in arp_conflict
assert arp_conflict.index("udhcpc_arp_probe_failed(arp_probe_status)") < arp_conflict.index("if (arp_probe_status == 0)") < arp_conflict.index("udhcpc_server_addr_after_ack(") < arp_conflict.index("send_decline(ack_server_addr, packet.yiaddr)")
assert "udhcpc_arp_probe_failed(int probe_status)" in policy
assert "test_arp_probe_errors_do_not_publish_a_dhcp_lease" in test
assert "test_arp_probe_errors_do_not_publish_a_dhcp_lease() != 0" in test

assert "uint32_t ack_server_addr;" in arp_conflict
assert "decline_status = send_decline(ack_server_addr, packet.yiaddr);" in arp_conflict
assert "udhcpc_packet_send_failed(decline_status)" in arp_conflict
assert "decline_server_addr = ack_server_addr;" in arp_conflict
assert "decline_requested_ip = packet.yiaddr;" in arp_conflict
assert "send_decline(server_addr, packet.yiaddr);" not in arp_conflict
assert "DECLINE_PENDING : INIT_SELECTING" in " ".join(arp_conflict.split())
assert "state = DECLINE_PENDING;" in arp_conflict
assert arp_conflict.count("timeout = udhcpc_decline_retry_delay(tryagain_timeout);") == 2
assert "udhcpc_packet_send_failed(int send_status)" in policy
assert "udhcpc_decline_retry_delay(int retry_timeout)" in policy
assert "test_failed_packet_send_blocks_dhcp_reselection_until_retry" in test
assert "if (state != REQUESTING)" in arp_conflict
assert "udhcpc_deconfig_retry_required(deconfig_status)" in arp_conflict
assert "udhcpc_schedule_deconfig_retry(resume_state, 0," in arp_conflict

decline_start = dhcpc.index("case DECLINE_PENDING:")
decline_end = dhcpc.index("/* case RELEASED:", decline_start)
decline_pending = dhcpc[decline_start:decline_end]
assert "send_decline(decline_server_addr" in decline_pending
assert "decline_requested_ip" in decline_pending
assert "udhcpc_packet_send_failed(decline_status)" in decline_pending
assert decline_pending.count("timeout = udhcpc_decline_retry_delay(tryagain_timeout);") == 2
assert decline_pending.index("send_decline(") < decline_pending.index("state = INIT_SELECTING;")
resume_pending = pending_body[pending_body.index("state = deconfig_resume_state;"):]
assert "else if (state == DECLINE_PENDING)" in resume_pending
assert "timeout = 0;" in resume_pending
arp_conflict_cleanup = arp_conflict[arp_conflict.index("if (arp_probe_status == 0)"):]
assert arp_conflict_cleanup.index("udhcpc_schedule_deconfig_retry") < arp_conflict_cleanup.index("change_listen_mode(LISTEN_RAW)")
expiry_start = dhcpc.index('bb_info_msg("Lease expired, entering init state")')
expiry_end = dhcpc.index("case DECONFIG_PENDING:", expiry_start)
expiry = dhcpc[expiry_start:expiry_end]
assert "udhcpc_deconfig_retry_required(deconfig_status)" in expiry
assert "udhcpc_schedule_deconfig_retry(INIT_SELECTING" in expiry
renew = function_body(dhcpc, "static int perform_renew")
assert "return script_status;" in renew
release = function_body(dhcpc, "static int perform_release")
assert "udhcpc_deconfig_pending_release_required(deconfig_release_on_usr2, 1)" in release
assert "release_status = send_release(server_addr, requested_ip);" in release
assert "udhcpc_packet_send_failed(release_status)" in release
assert "if (release_status != 0)" not in release
assert "DHCP release packet send failed with status %d" in release
assert "deconfig_release_on_usr2 = 0;" in release
assert "return script_status;" in release
assert "if (!udhcpc_deconfig_retry_required(script_status))" in release
signal_release = dhcpc[dhcpc.index("case SIGUSR2:"):dhcpc.index("/* Is it a packet? */")]
assert "if (state == DECONFIG_PENDING)" in signal_release
assert "script_status = perform_release(server_addr, requested_ip)" in signal_release
assert "udhcpc_schedule_deconfig_retry(RELEASED, 0," in " ".join(signal_release.split())
pending_signal = signal_release[signal_release.index("if (state == DECONFIG_PENDING)"): ]
assert pending_signal.index("script_status = perform_release(server_addr, requested_ip)") < pending_signal.index("udhcpc_schedule_deconfig_retry(RELEASED, 0,") < pending_signal.index("continue;")
assert "udhcpc_deconfig_pending_release_required" in policy
assert "test_pending_deconfig_manual_stop_releases_existing_lease" in test

exit_cleanup = dhcpc[dhcpc.index(" ret0:"):]

# One tested retry-delay policy is shared by scheduler, pending cleanup,
# decline retry, and process-exit cleanup.
assert "udhcpc_retry_delay(int retry_timeout)" in policy
assert "returnretry_timeout>0?retry_timeout:1;" in policy_compact
assert "udhcpc_deconfig_retry_plan_init(&plan, resume_state, release_on_usr2," in scheduler
assert "timeout=udhcpc_retry_delay(tryagain_timeout);" in "".join(pending_body.split())
assert "intretry_delay=udhcpc_retry_delay(tryagain_timeout);" in "".join(exit_cleanup.split())
assert "returnudhcpc_retry_delay(retry_timeout);" in policy_compact
assert "test_cleanup_retry_delay_has_one_second_floor" in test
assert "test_cleanup_retry_delay_has_one_second_floor()!=0" in test_compact

scheduler_compact = "".join(scheduler.split())
assert (scheduler_compact.index("udhcpc_deconfig_retry_plan_init(&plan,resume_state,release_on_usr2,retry_timeout);") <
        scheduler_compact.index("change_listen_mode(LISTEN_NONE);") <
        scheduler_compact.index("deconfig_resume_state=plan.resume_state;") <
        scheduler_compact.index("deconfig_release_on_usr2=plan.release_on_usr2;") <
        scheduler_compact.index("state=DECONFIG_PENDING;") <
        scheduler_compact.index("*timeout=plan.timeout;") <
        scheduler_compact.index("*packet_num=plan.packet_num;") <
        scheduler_compact.index("*already_waited_sec=plan.already_waited_sec;"))
assert "structudhcpc_deconfig_retry_plan" in policy_compact
assert "plan->resume_state=resume_state;" in policy_compact
assert "plan->release_on_usr2=release_on_usr2!=0;" in policy_compact
assert "plan->timeout=udhcpc_retry_delay(retry_timeout);" in policy_compact
assert "plan->packet_num=0;" in policy_compact
assert "plan->already_waited_sec=0;" in policy_compact
assert "test_deconfig_retry_plan_resets_state_and_timer" in test
assert "test_deconfig_retry_plan_resets_state_and_timer()!=0" in test_compact

pending_compact = "".join(pending_body.split())
pending_fail = pending_compact.index("if(udhcpc_deconfig_retry_required(deconfig_status))")
pending_continue = pending_compact.index("continue;", pending_fail)
pending_resume = pending_compact.index("state=deconfig_resume_state;", pending_continue)
pending_clear = pending_compact.index("deconfig_release_on_usr2=0;", pending_resume)
assert pending_fail < pending_continue < pending_resume < pending_clear
assert "timeout=udhcpc_retry_delay(tryagain_timeout);" in pending_compact[pending_fail:pending_continue]
resume_init = pending_compact.index("if(state==INIT_SELECTING)", pending_clear)
assert "change_listen_mode(LISTEN_RAW);" in pending_compact[resume_init:]
assert "client_config.first_secs=0;" in pending_compact[resume_init:]
assert "requested_ip=0;" in pending_compact[resume_init:]
assert "packet_num=0;" in pending_compact[resume_init:]
assert "timeout=0;" in pending_compact[resume_init:]
resume_decline = pending_compact.index("elseif(state==DECLINE_PENDING)", resume_init)
resume_other = pending_compact.index("else{", resume_decline)
assert "change_listen_mode(LISTEN_NONE);" in pending_compact[resume_other:]
assert "timeout=INT_MAX;" in pending_compact[resume_other:]

expiry_compact = "".join(expiry.split())
expiry_deconfig = expiry_compact.index('udhcp_run_script(NULL,"deconfig")')
expiry_retry = expiry_compact.index("udhcpc_schedule_deconfig_retry(INIT_SELECTING", expiry_deconfig)
expiry_continue = expiry_compact.index("continue;", expiry_retry)
expiry_resume = expiry_compact.index("state=INIT_SELECTING;", expiry_continue)
assert expiry_deconfig < expiry_retry < expiry_continue < expiry_resume
assert "change_listen_mode(LISTEN_RAW);" in expiry_compact[expiry_resume:]

manual_renew_compact = "".join(manual_renew.split())
manual_renew_call = manual_renew_compact.index("script_status=perform_renew();")
manual_renew_retry = manual_renew_compact.index(
    "udhcpc_schedule_deconfig_retry(INIT_SELECTING,state==RENEW_REQUESTED,",
    manual_renew_call
)
manual_renew_continue = manual_renew_compact.index("continue;", manual_renew_retry)
manual_renew_success = manual_renew_compact.index("if(state==RENEW_REQUESTED)", manual_renew_continue)
assert manual_renew_call < manual_renew_retry < manual_renew_continue < manual_renew_success

release_compact = "".join(release.split())
pending_release_gate = release_compact.index(
    "udhcpc_deconfig_pending_release_required(deconfig_release_on_usr2,1)"
)
release_send = release_compact.index("release_status=send_release(server_addr,requested_ip);")
release_flag_clear = release_compact.index("deconfig_release_on_usr2=0;")
release_deconfig = release_compact.index('script_status=udhcp_run_script(NULL,"deconfig");')
assert release_compact.index("if(state==DECONFIG_PENDING)") < pending_release_gate < release_send
assert release_send < release_flag_clear < release_deconfig
assert "if(script_status){intrelease_status;" in release_compact[:release_send]
assert release_compact.index("if(!udhcpc_deconfig_retry_required(script_status))") < release_compact.index("state=RELEASED;")
assert release_compact.index("if(!udhcpc_deconfig_retry_required(script_status))") < release_compact.index("state=RELEASED;")

signal_release_compact = "".join(signal_release.split())
pending_signal_start = signal_release_compact.index("if(state==DECONFIG_PENDING)")
pending_signal_branch = signal_release_compact[pending_signal_start:]
assert pending_signal_branch.index("script_status=perform_release(server_addr,requested_ip);") < pending_signal_branch.index(
    "udhcpc_schedule_deconfig_retry(RELEASED,0,"
) < pending_signal_branch.index("continue;")
assert "timeout=INT_MAX;" in pending_signal_branch

assert "select_error_cleanup_required" in exit_cleanup
assert "if((opt&OPT_R)||state==DECONFIG_PENDING||select_error_cleanup_required)" in "".join(exit_cleanup.split())
assert "if (opt & OPT_R)" in exit_cleanup
assert "release_status = perform_release(server_addr, requested_ip);" in exit_cleanup
assert "while (udhcpc_deconfig_retry_required(release_status))" in exit_cleanup
assert "sleep(retry_delay);" in exit_cleanup
assert 'release_status = udhcp_run_script(NULL, "deconfig");' in exit_cleanup
exit_compact = "".join(exit_cleanup.split())
assert (exit_compact.index("if(opt&OPT_R)") <
        exit_compact.index("release_status=perform_release(server_addr,requested_ip);") <
        exit_compact.index("while(udhcpc_deconfig_retry_required(release_status))") <
        exit_compact.index("sleep(retry_delay);") <
        exit_compact.rindex('release_status=udhcp_run_script(NULL,"deconfig");'))

assert "if (acquiring)" in policy
assert "*timeout = retry_timeout > 0 ? retry_timeout : 1;" in policy
assert "A+" in dhcpc
assert "*packet_num = 0;" in policy
assert "script_elapsed >= remaining" in policy
assert "*already_waited_sec += script_elapsed;" in policy
assert "udhcpc_retry_timer_remaining(*timeout, *already_waited_sec)" in policy
assert "udhcpc_retry_timer_overrun" in policy
assert "timer_overrun" not in dhcpc
assert "lease_t1_deadline" in dhcpc
assert "lease_t2_deadline" in dhcpc
assert "lease_expiry_deadline" in dhcpc
assert "udhcpc_deadline_retry_delay(" in dhcpc
assert "rebind_timeout" not in dhcpc
assert "return script_status != 0;" in policy
assert "test_failed_deconfig_blocks_state_transition" in test
assert "udhcpc_bound_script_failure_requires_deconfig" in policy

for marker in (
    "test_raw_packet_lengths_reject_underflow_and_truncation",
    "test_raw_packet_lengths_reject_underflow_and_truncation() != 0",
    "test_initial_acquisition_retries_selected_request",
    "test_nonpositive_retry_interval_is_throttled",
    "test_leasefail_and_decline_backoff_have_one_second_floor",
    "test_leasefail_and_decline_backoff_have_one_second_floor() != 0",
    "test_failed_renewal_preserves_existing_lease_deadline",
    "test_bound_script_failure_requires_deconfiguration_but_renewal_does_not",
    "test_script_runtime_crosses_retry_interval_without_dropping_lease",
    "test_exact_retry_interval_keeps_following_lease_budget",
    "test_past_due_retry_interval_keeps_later_lease_budget",
    "test_repeated_failed_rebinding_acks_preserve_server_and_deadline",
    "test_repeated_failed_rebinding_acks_preserve_server_and_deadline() != 0",
    "test_retry_timer_overrun_is_carried_across_multiple_intervals",
    "test_retry_timer_overrun_is_carried_across_multiple_intervals() != 0",
    "test_script_runtime_at_full_lease_expiry_does_not_resurrect",
    "test_script_runtime_at_full_lease_expiry_does_not_resurrect() != 0",
    "udhcpc script failure and deconfig retry policy: PASS",
):
    assert marker in test, marker

paths = (
    ".github/workflows/udhcpc-script-status-stability.yml",
    "scripts/check_udhcpc_script_status.py",
    udhcp_dir + "dhcpc.c",
    udhcp_dir + "signalpipe.c",
    udhcp_dir + "d6_dhcpc.c",
    udhcp_dir + "dhcpd.c",
    udhcp_dir + "dhcp6c.c",
    udhcp_dir + "udhcp_select_fd_policy.h",
    udhcp_dir + "packet.c",
    udhcp_dir + "udhcp_socket_policy.h",
    udhcp_dir + "arpping.c",
    udhcp_dir + "udhcp_arp_conflict_policy.h",
    udhcp_dir + "udhcpc_script_policy.h",
    udhcp_dir + "tests/udhcpc_script_policy.c",
    "trunk/user/busybox/busybox-1.24.x/libbb/vfork_daemon_rexec.c",
    "trunk/user/busybox/busybox-1.24.x/include/libbb.h",
)
filters = workflow.split("jobs:", 1)[0]
push_filters, pr_filters = filters.split("  pull_request:", 1)
for path in paths:
    quoted = '"' + path + '"'
    assert push_filters.count(quoted) == 1, "push path count: " + path
    assert pr_filters.count(quoted) == 1, "pull_request path count: " + path


# RFC 2131/2132 T1/T2 options and absolute monotonic deadline regression.
assert "#define DHCP_RENEWAL_TIME       0x3a" in common_header
assert "#define DHCP_REBINDING_TIME     0x3b" in common_header
assert "{ OPTION_U32 | OPTION_REQ                  , 0x3a }" in common
assert "{ OPTION_U32 | OPTION_REQ                  , 0x3b }" in common
assert '"renewal" "\\0"' in common
assert '"rebinding" "\\0"' in common
uint32_policy = function_body(policy, "udhcpc_uint32_option_status_valid(")
assert "lookup_status == 0 ? option_length == 0U" in uint32_policy
assert "lookup_status == 1 && option_length == sizeof(uint32_t)" in uint32_policy
lease_times_policy = function_body(policy, "udhcpc_lease_times_resolve(")
assert "lease_seconds / 2U" in lease_times_policy
assert "(lease_seconds * 7U) / 8U" in lease_times_policy
assert "renewal >= rebinding" in lease_times_policy
assert "rebinding >= lease_seconds" in lease_times_policy
deadline_policy = function_body(policy, "udhcpc_deadline_remaining_seconds(")
assert "(int32_t)(deadline - now)" in deadline_policy
retry_policy = function_body(policy, "udhcpc_deadline_retry_delay(")
assert "remaining / 2U" in retry_policy
assert "if (delay < 60U)" in retry_policy
assert "if (delay > remaining)" in retry_policy
assert "test_dhcp_t1_t2_defaults_and_server_values" in test
assert "test_absolute_renewal_retry_stays_inside_deadline" in test
assert "test_event_script_plan_uses_server_supplied_t1" in test
assert "test_dhcp_t1_t2_defaults_and_server_values() != 0" in test
assert "test_absolute_renewal_retry_stays_inside_deadline() != 0" in test
assert "test_event_script_plan_uses_server_supplied_t1() != 0" in test
assert "DHCP_RENEWAL_TIME" in ack and "DHCP_REBINDING_TIME" in ack
assert ack.index("DHCP_RENEWAL_TIME") < ack.index("DHCP_REBINDING_TIME")
assert ack.index("DHCP_REBINDING_TIME") < ack.index("udhcpc_lease_times_resolve(")
assert ack.index("udhcpc_lease_times_resolve(") < ack.index("script_status = udhcp_run_script")
assert "lease_t1_deadline = start + renewal_seconds;" in ack
assert "lease_t2_deadline = start + rebinding_seconds;" in ack
assert "lease_expiry_deadline = start + lease_seconds;" in ack
assert "lease_deadlines_valid = 1;" in ack



# Malformed ACKs during renewal retain the original lease T2/expiry schedule.
for retry_gate in (
    "if (!udhcpc_subnet_mask_option_valid(&packet))",
    "if (!udhcpc_lease_time_option_status_valid(",
    "if (!udhcpc_uint32_option_status_valid(",
    "if (udhcpc_lease_times_resolve(",
):
    retry_pos = ack.index(retry_gate)
    retry_end = ack.index("continue;", retry_pos)
    retry_plan = ack.index("udhcpc_active_lease_retry_plan(", retry_pos)
    assert retry_pos < retry_plan < retry_end
active_retry_policy = function_body(policy, "udhcpc_active_lease_retry_plan(")
active_retry_compact = "".join(active_retry_policy.split())
assert "udhcpc_deadline_remaining_seconds(now,t2_deadline)==0U" in active_retry_compact
assert "deadline=expiry_deadline;" in active_retry_compact
assert "udhcpc_deadline_retry_delay(now,deadline)" in active_retry_compact
assert "test_active_lease_retry_uses_original_t2_and_expiry" in test
assert "test_active_lease_retry_uses_original_t2_and_expiry() != 0" in test
assert dhcpc.count("udhcpc_active_lease_retry_plan(") == 6

# A matching xid/chaddr is insufficient: replies must use BOOTREPLY
# and the Ethernet htype/hlen this client advertised.
receive_start = dhcpc.index("/* Is it a packet? */")
bootp_gate = dhcpc.index(
    "if (!udhcpc_bootp_reply_header_valid(packet.op, packet.htype,", receive_start
)
xid_gate = dhcpc.index("if (packet.xid != xid)", bootp_gate)
chaddr_gate = dhcpc.index(
    "if (memcmp(packet.chaddr, client_config.client_mac, 6) != 0)", xid_gate
)
message_gate = dhcpc.index("/* DHCP_MESSAGE_TYPE is required", chaddr_gate)
assert receive_start < bootp_gate < xid_gate < chaddr_gate < message_gate
assert 'log1("invalid BOOTP reply header, ignoring packet");' in dhcpc
assert "udhcpc_bootp_reply_header_valid(uint8_t op, uint8_t htype, uint8_t hlen)" in policy
assert "op == UDHCP_BOOTP_OP_REPLY" in policy
assert "htype == UDHCP_BOOTP_HTYPE_ETHERNET" in policy
assert "hlen == UDHCP_BOOTP_HLEN_ETHERNET" in policy
assert "test_incoming_packets_require_ethernet_bootp_reply_fields" in test
assert "test_incoming_packets_require_ethernet_bootp_reply_fields() != 0" in test

print("udhcpc event-script status and lease-state source contracts: PASS")
