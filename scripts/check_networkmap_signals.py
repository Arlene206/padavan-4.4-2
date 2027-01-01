#!/usr/bin/env python3
"""Source, lifecycle and integration contracts for networkmap signal handling."""
from pathlib import Path
import re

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
        nxt = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "code":
            if ch == '"':
                state = "string"
            elif ch == "'":
                state = "char"
            elif ch == "/" and nxt == "*":
                state = "block_comment"
                pos += 1
            elif ch == "/" and nxt == "/":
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
            if ch == "*" and nxt == "/":
                state = "code"
                pos += 1
        elif state == "line_comment" and ch == "\n":
            state = "code"
        pos += 1
    raise AssertionError("unterminated function: " + signature)


source = read("trunk/user/networkmap/src/networkmap.c")
policy = read("trunk/user/networkmap/src/networkmap_signal_policy.h")
arp_policy = read("trunk/user/networkmap/src/networkmap_arp_policy.h")
arp_nvram_snapshot_policy = read("trunk/user/networkmap/src/networkmap_arp_nvram_snapshot_policy.h")
arp_test = read("trunk/user/networkmap/src/tests/networkmap_arp_policy.c")
socket_error_policy = function_body(
    arp_policy, "networkmap_arp_socket_error_status(")
link_address_policy = function_body(
    arp_policy, "networkmap_arp_socket_link_address_status(")
packet_string_policy = read("trunk/user/networkmap/src/networkmap_packet_string_policy.h")
packet_string_test = read("trunk/user/networkmap/src/tests/networkmap_packet_string_policy.c")
output_policy = read("trunk/user/networkmap/src/networkmap_output_file_policy.h")
output_test = read("trunk/user/networkmap/src/tests/networkmap_output_file_policy.c")
pid_policy = read("trunk/user/networkmap/src/networkmap_pid_file_policy.h")
pid_test = read("trunk/user/networkmap/src/tests/networkmap_pid_file_policy.c")
ibox_header = read("trunk/user/shared/src/include/ibox.h")
test = read("trunk/user/networkmap/src/tests/networkmap_signal_policy.c")
daemon_test = read("trunk/user/rc/src/tests/networkmap_daemon_policy.c")
shared = read("trunk/user/networkmap/src/function.c")
socket_timeout_policy = read("trunk/user/networkmap/src/networkmap_socket_timeout_policy.h")
socket_timeout_test = read("trunk/user/networkmap/src/tests/networkmap_socket_timeout_policy.c")
packet_buffer_policy = read("trunk/user/networkmap/src/networkmap_packet_buffer_policy.h")
packet_buffer_test = read("trunk/user/networkmap/src/tests/networkmap_packet_buffer_policy.c")
lease_file_policy = read("trunk/user/networkmap/src/networkmap_lease_file_policy.h")
lease_file_test = read("trunk/user/networkmap/src/tests/networkmap_lease_file_policy.c")
peer_policy = read("trunk/user/networkmap/src/networkmap_peer_policy.h")
peer_test = read("trunk/user/networkmap/src/tests/networkmap_peer_policy.c")
http_status_policy = read("trunk/user/networkmap/src/networkmap_http_status_policy.h")
http_status_test = read("trunk/user/networkmap/src/tests/networkmap_http_status_policy.c")
src_makefile = read("trunk/user/networkmap/src/Makefile")
package_makefile = read("trunk/user/networkmap/Makefile")
user_makefile = read("trunk/user/Makefile")
services = read("trunk/user/rc/src/services.c")
daemon_policy = read("trunk/user/rc/src/networkmap_daemon_policy.h")
daemon_test = read("trunk/user/rc/src/tests/networkmap_daemon_policy.c")
lifecycle_lock = read("trunk/user/rc/src/networkmap_lifecycle_lock.h")
lifecycle_lock_test = read("trunk/user/rc/src/tests/networkmap_lifecycle_lock.c")
rc = read("trunk/user/rc/src/rc.c")
rc_header = read("trunk/user/rc/src/rc.h")
net_lan = read("trunk/user/rc/src/net_lan.c")
workflow = read(".github/workflows/networkmap-signal-stability.yml")

for token in (
    "#define networkmap_signal_record", "volatile sig_atomic_t",
    "SIGUSR1", "SIGTERM", "*(refresh_state) = 1", "*(exit_state) = 1",
    "SIG_BLOCK", "SIG_SETMASK", "*refresh_requested = 0",
):
    assert token in policy, token

for signature in ("sig_refresh(int sig)", "sig_exit(int sig)"):
    body = function_body(source, signature)
    compact = re.sub(r"\s+", "", body)
    assert compact == (
        "networkmap_signal_record(&networkmap_refresh_requested,&daemon_exit,sig);"
    ), signature + " must only record a signal-safe event"

assert "static volatile sig_atomic_t daemon_exit = 0;" in source
assert "static volatile sig_atomic_t networkmap_refresh_requested = 0;" in source
assert "unsigned int scan_now = 0;" in source
assert "static int networkmap_fullscan = 1;" in source
assert "volatile unsigned int scan_now" not in source
assert "static volatile int networkmap_fullscan" not in source

install = function_body(policy, "networkmap_signal_install_handlers(")
assert "if (!refresh_handler || !exit_handler)" in install
assert "errno = EINVAL;" in install
assert install.index("action.sa_handler = SIG_IGN") < install.index("sigaction(SIGPIPE") < install.index("sigaction(SIGHUP") < install.index("sigaction(SIGUSR2")
assert install.index("action.sa_handler = refresh_handler") < install.index("sigaction(SIGUSR1")
assert install.index("action.sa_handler = exit_handler") < install.index("sigaction(SIGTERM")
assert install.count("return -1;") == 5
assert "networkmap_signal_install_handlers(NULL, test_signal_handler)" in test
for signal_name in ("SIGPIPE", "SIGHUP", "SIGUSR2", "SIGUSR1", "SIGTERM"):
    assert "sigaction(" + signal_name in test
assert "action.sa_handler != SIG_IGN" in test
assert "networkmap signal setup" in source

take = function_body(policy, "networkmap_signal_take_refresh(")
block = take.index("sigprocmask(SIG_BLOCK")
snapshot = take.index("requested = *refresh_requested")
clear = take.index("*refresh_requested = 0")
restore = take.index("sigprocmask(SIG_SETMASK")
assert block < snapshot < clear < restore
assert "if (!refresh_requested)" in take
assert "errno = EINVAL" in take
assert "if (sigprocmask(SIG_SETMASK" in take
assert "*refresh_requested = 1;" in take[restore:]

main = function_body(source, "main(int argc, char *argv[])")
signal_install = main.index("networkmap_signal_install_handlers(sig_refresh, sig_exit)")
signal_failure = main.index("if (networkmap_signal_install_handlers(sig_refresh, sig_exit) < 0)")
signal_cleanup = main.index("clear_resources();", signal_failure)
signal_return = main.index("return exit_status;", signal_failure)
daemonize = main.index("daemon(0, 0)")
assert signal_failure < signal_install < signal_cleanup < signal_return < daemonize < main.index("while (!daemon_exit)")
assert "exit_status = errno ? errno : EIO;" in main[signal_failure:signal_cleanup]
assert "networkmap signal setup" in main[signal_failure:signal_cleanup]
assert "signal(SIGUSR1, sig_refresh);" not in main
assert "signal(SIGTERM, sig_exit);" not in main
loop = main.index("while (!daemon_exit)")
consume = main.index("networkmap_signal_take_refresh(&networkmap_refresh_requested)", loop)
mask_failure = main.index("if (refresh < 0)", consume)
refresh_gate = main.index("if (refresh)", mask_failure)
fullscan = main.index("networkmap_fullscan = 1;", refresh_gate)
scan_reset = main.index("scan_now = 0;", fullscan)
iterate = main.index("nmap_iterate() < 0", scan_reset)
cleanup = main.index("clear_resources();", iterate)
assert loop < consume < mask_failure < refresh_gate < fullscan < scan_reset < iterate < cleanup
assert "exit_status = 1;" in main
assert "return exit_status;" in main
for signature in ("sig_refresh(int sig)", "sig_exit(int sig)"):
    handler = function_body(source, signature)
    assert "clear_resources();" not in handler and "exit(" not in handler

socket_valid = function_body(arp_policy, "networkmap_arp_socket_fd_is_valid(int fd)")
socket_duplicate = function_body(arp_policy, "networkmap_arp_socket_fd_needs_duplication(int fd)")
assert "return fd >= 0;" in socket_valid
assert "fd >= 0 && fd <= 2" in socket_duplicate
for fd_case in ("networkmap_arp_socket_fd_is_valid(-1)",
                "networkmap_arp_socket_fd_is_valid(0)",
                "networkmap_arp_socket_fd_needs_duplication(2)",
                "networkmap_arp_socket_fd_needs_duplication(3)"):
    assert fd_case in arp_test
iface_get_id = function_body(source, "iface_get_id(int fd, const char *device)")
assert "networkmap_arp_interface_name_is_valid(device" in iface_get_id
assert "memcpy(ifr.ifr_name, device, device_length + 1U)" in iface_get_id
assert "strncpy(ifr.ifr_name" not in iface_get_id
assert iface_get_id.index("saved_errno = errno ? errno : EIO") < iface_get_id.index('perror("iface_get_id ERR:')
assert "errno = saved_errno;" in iface_get_id
assert "networkmap_arp_interface_index_is_valid(ifr.ifr_ifindex)" in iface_get_id

create_socket = function_body(source, "create_socket(const char *device)")
assert "F_DUPFD, 3" in create_socket
assert "networkmap_arp_interface_index_is_valid(device_id)" in create_socket
index_check = create_socket.index("networkmap_arp_interface_index_is_valid(device_id)")
bind_call = create_socket.index("iface_bind(sock_fd, device_id)")
assert create_socket.index("device_id = iface_get_id(sock_fd, device)") < index_check < bind_call
assert create_socket.index("close(sock_fd);", index_check) < bind_call
assert create_socket.index("errno = saved_errno;", index_check) < bind_call
assert "networkmap_arp_socket_fd_needs_duplication(sock_fd)" in create_socket

# getsockopt(SO_ERROR) returns the pending socket error in optval. A positive
# value must become errno before create_socket() captures the bind failure.
arp_bind = function_body(source, "iface_bind(int fd, int ifindex)")
so_error_call = arp_bind.index("getsockopt(fd, SOL_SOCKET, SO_ERROR")
so_error_check = arp_bind.index("networkmap_arp_socket_error_status(")
assert so_error_call < so_error_check
assert "returned_length != expected_length" in socket_error_policy
assert "errno = EPROTO;" in socket_error_policy
assert "errno = EIO;" in socket_error_policy
assert "errno = socket_error;" in socket_error_policy
assert "networkmap_arp_socket_link_address_status(" in arp_bind
assert "src_sockll.sll_halen" in arp_bind
assert "errno = EAFNOSUPPORT;" in link_address_policy
for expected in (
    "test_socket_so_error_is_propagated_through_errno",
    "test_socket_so_error_rejects_malformed_option_lengths",
    "test_non_arpable_interface_reports_address_family_error",
    "ENETDOWN, sizeof(int), sizeof(int)",
    "ENODEV, sizeof(int), sizeof(int)",
    "networkmap ARP frame, receive and socket error policy: PASS",
):
    assert expected in arp_test, expected

assert "errno = saved_errno;" in create_socket
assert create_socket.index("iface_bind(sock_fd, device_id)") < create_socket.index("F_DUPFD, 3")
for token in (
    'networkmap_arp_interface_name_is_valid("br0", 16U)',
    'networkmap_arp_interface_name_is_valid("123456789012345", 16U)',
    'networkmap_arp_interface_name_is_valid("1234567890123456", 16U)',
    'networkmap_arp_interface_name_is_valid(NULL, 16U)',
    "networkmap_arp_interface_index_is_valid(0)",
    "networkmap_arp_interface_index_is_valid(-1)",
):
    assert token in arp_test
cleanup_resources = function_body(source, "clear_resources(void)")
assert "networkmap_arp_socket_fd_is_valid(arp_sockfd)" in cleanup_resources
assert "arp_sockfd > 0" not in cleanup_resources

arp_policy_function = function_body(arp_policy, "networkmap_arp_receive_error_is_retryable(int error)")
assert "error == EINTR" in arp_policy_function
assert "error == EAGAIN" in arp_policy_function
assert "error == EWOULDBLOCK" in arp_policy_function
arp_frame = function_body(arp_policy, "networkmap_arp_frame_is_supported(")
assert "ntohs(hardware_type) == ARPHRD_ETHER" in arp_frame
assert "ntohs(protocol_type) == ETH_P_IP" in arp_frame
assert "hardware_address_length == 6U" in arp_frame
assert "protocol_address_length == 4U" in arp_frame
assert "host_operation == ARPOP_REQUEST" in arp_frame
assert "host_operation == ARPOP_REPLY" in arp_frame
arp_mac = function_body(arp_policy, "networkmap_arp_sender_mac_is_valid(")
arp_sender_ip = function_body(
    arp_policy, "networkmap_arp_sender_ipv4_is_usable(")
assert "networkmap_arp_netmask_is_contiguous(network_mask)" in arp_sender_ip
assert "host_mask > 1U" in arp_sender_ip
assert "sender_address == network_address" in arp_sender_ip
assert "sender_address == broadcast_address" in arp_sender_ip
arp_receive = function_body(source, "nmap_receive_arp(void)")
assert "networkmap_arp_sender_ipv4_is_usable(" in arp_receive
assert arp_receive.index("networkmap_arp_sender_ipv4_is_usable(") < arp_receive.index(
    "is_same_subnet(&src_addr, &my_ipaddr, &my_ipmask)")
assert "if (!sender_mac || (sender_mac[0] & 0x01U))" in arp_mac
assert "return nonzero != 0;" in arp_mac
for token in (
    "test_sender_ipv4_rejects_network_and_broadcast_addresses",
    "networkmap ARP sender IPv4 host-address validation: PASS",
):
    assert token in arp_test, token
for required in ("ARPHRD_IEEE802", "ETH_P_IPV6", "htons(3)",
                 "zero_mac", "multicast_mac", "broadcast_mac"):
    assert required in arp_test
assert "networkmap ARP frame, receive and socket error policy: PASS" in arp_test
sent_arp = function_body(
    source, "sent_arppacket(int raw_sockfd, struct in_addr *dst_ip)")
assert "NETWORKMAP_ARP_PACKET_BUFFER packet_buffer;" in sent_arp
assert "bzero(packet_buffer.data, sizeof(packet_buffer.data));" in sent_arp
assert "arp = (ARP_HEADER *)packet_buffer.data;" in sent_arp
assert "networkmap_arp_sendto_exact(" in sent_arp
assert "sendto(raw_sockfd, packet_buffer.data" not in sent_arp
sendto_policy = function_body(arp_policy, "networkmap_arp_sendto_exact_with(")
assert "NETWORKMAP_ARP_SEND_MAX_EINTR_RETRIES" in sendto_policy
assert "errno == EINTR" in sendto_policy
assert "errno = EIO" in sendto_policy
assert "test_arp_sendto_retries_eintr_and_requires_full_frames" in arp_test
assert "test_arp_sendto_retries_eintr_and_requires_full_frames();" in arp_test

assert "char raw_buffer[46]" not in sent_arp
assert "#define NETWORKMAP_ARP_PACKET_SEND_SIZE 46U" in packet_buffer_policy

for token in (
    "typedef union {",
    "IBOX_COMM_PKT_RES_EX alignment;",
    "NBNS_RESPONSE alignment;",
    "ARP_HEADER alignment;",
    "NETWORKMAP_DISCOVERY_PACKET_BUFFER_SIZE 512U",
    "NETWORKMAP_ARP_PACKET_SEND_SIZE 46U",

    "NETWORKMAP_ARP_PACKET_BUFFER_SIZE 64U",
):
    assert token in packet_buffer_policy, token
for token in (
    "NETWORKMAP_IBOX_PACKET_BUFFER ibox_buffer = {0};",
    "NETWORKMAP_NBNS_PACKET_BUFFER nbns_buffer = {0};",
    "NETWORKMAP_ARP_PACKET_BUFFER arp_buffer = {0};",
    "__alignof__(IBOX_COMM_PKT_RES_EX)",
    "__alignof__(NBNS_RESPONSE)",
    "__alignof__(ARP_HEADER)",
    "#include <netinet/in.h>",
    "networkmap ARP/IBOX/NBNS receive and transmit buffers preserve parser alignment and wire capacity: PASS",
):
    assert token in packet_buffer_test, token
for retryable in ("EINTR", "EAGAIN", "EWOULDBLOCK"):
    assert "networkmap_arp_receive_error_is_retryable(" + retryable + ")" in arp_test
for fatal in ("EIO", "EBADF", "ENODEV", "ENETDOWN"):
    assert "!networkmap_arp_receive_error_is_retryable(" + fatal + ")" in arp_test

receive = function_body(source, "nmap_receive_arp(void)")
assert "NETWORKMAP_ARP_PACKET_BUFFER packet_buffer;" in receive
assert "sizeof(packet_buffer.data)" in receive
assert "sizeof(buffer)" not in receive
assert "int receive_error = 0;" in receive
recv_call = receive.index("recvsize = recvfrom(arp_sockfd")
recv_statement_end = receive.index(";", recv_call)
assert "MSG_TRUNC" in receive[recv_call:recv_statement_end]
recv_error = receive.index("if (recvsize < 0)", recv_call)
retry_gate = receive.index("networkmap_arp_receive_error_is_retryable(saved_errno)", recv_error)
save_fatal = receive.index("receive_error = saved_errno;", retry_gate)
error_break = receive.index("break;", save_fatal)
storm_count = receive.index("arp_count++;", error_break)
truncated_frame = receive.index(
    "if (!networkmap_arp_datagram_fits((size_t)recvsize, sizeof(packet_buffer.data)))",
    storm_count)
short_frame = receive.index("if (recvsize < (int)sizeof(ARP_HEADER))", truncated_frame)
arp_policy = (ROOT / "trunk/user/networkmap/src/networkmap_arp_policy.h").read_text(encoding="utf-8")
arp_test = (ROOT / "trunk/user/networkmap/src/tests/networkmap_arp_policy.c").read_text(encoding="utf-8")
assert "networkmap_arp_datagram_fits(size_t received_length" in arp_policy
assert "networkmap_arp_datagram_fits(1500U, 64U)" in arp_test
assert "test_truncated_arp_datagrams_are_rejected" in arp_test

probe_policy = function_body(
    arp_policy, "networkmap_probe_record_send_result(")
probe_loop = function_body(source, "nmap_ping_hosts_again(void)")
assert "sent_status" not in probe_loop
assert "send_status = sent_arppacket(arp_sockfd, &in);" in probe_loop
assert "networkmap_probe_record_send_result(" in probe_loop
probe_result = probe_loop.index("networkmap_probe_record_send_result(")
pending_update = probe_loop.index("item->pending = next_pending;", probe_result)
delay_update = probe_loop.index("item->skip_ping = next_skip_ping;", probe_result)
assert probe_result < pending_update < delay_update
assert "if (send_status == 0)" in probe_policy
assert "*next_skip_ping = NETWORKMAP_PROBE_RETRY_DELAY;" in probe_policy
assert "*next_skip_ping = NETWORKMAP_PROBE_SUCCESS_DELAY;" in probe_policy
for marker in (
    "test_failed_local_probe_does_not_age_client",
    "test_successful_probe_increments_pending_and_sets_normal_delay",
    "test_probe_pending_saturates_without_four_bit_wraparound",
    "test_probe_result_rejects_invalid_output_or_pending_state",
):
    assert marker in arp_test, marker

short_continue = receive.index("continue;", short_frame)
packet_access = receive.index("arp_ptr = (ARP_HEADER*)packet_buffer.data;", short_continue)
header_check = receive.index("networkmap_arp_frame_is_supported(", packet_access)
header_reject = receive.index("continue;", header_check)
mac_check = receive.index("networkmap_arp_sender_mac_is_valid(", header_reject)
mac_reject = receive.index("continue;", mac_check)
debug_packet = receive.index('NMP_DEBUG("Receive ARP', mac_reject)
source_address = receive.index("memcpy(&src_addr, arp_ptr->source_ipaddr, 4);", debug_packet)
assert recv_call < recv_error < retry_gate < save_fatal < error_break < storm_count < truncated_frame < short_frame < short_continue < packet_access < header_check < header_reject < mac_check < mac_reject < debug_packet < source_address
assert "arp_ptr->hardware_type" in receive[header_check:header_reject]
assert "arp_ptr->protocol_type" in receive[header_check:header_reject]
assert "arp_ptr->hwaddr_len" in receive[header_check:header_reject]
assert "arp_ptr->ipaddr_len" in receive[header_check:header_reject]
assert "arp_ptr->message_type" in receive[header_check:header_reject]
assert "arp_ptr->source_hwaddr" in receive[mac_check:mac_reject]
assert "errno = receive_error;" in receive
assert "return -1;" in receive
assert "return 0;" in receive
assert "recvsize < (int)(sizeof(ARP_HEADER))" not in receive
assert "NETWORKMAP_ARP_PACKET_BUFFER packet_buffer;" in receive
assert "recvfrom(arp_sockfd, packet_buffer.data, sizeof(packet_buffer.data)" in receive
assert "arp_ptr = (ARP_HEADER*)packet_buffer.data;" in receive
assert "static int\nnmap_receive_arp(void)" in source

iterate_body = function_body(source, "nmap_iterate(void)")
assert "return nmap_receive_arp();" in iterate_body
assert "static int\nnmap_iterate(void)" in source
assert "if (nmap_init() < 0)" in iterate_body
reset_guard = "if (net_clients_reset() < 0)"
proc_guard = "if (scan_block && arp_proc_fetch() < 0)"
assert reset_guard in iterate_body and proc_guard in iterate_body
assert "net_clients_release();" in iterate_body
assert iterate_body.index("if (nmap_init() < 0)") < iterate_body.index(
    "net_clients_release();"
) < iterate_body.index(proc_guard) < iterate_body.index(reset_guard)
assert "net_clients_release();" not in function_body(source, "net_clients_reset(void)")

proc_fetch = function_body(source, "arp_proc_fetch(void)")
assert "static int\narp_proc_fetch(void)" in source
assert 'fopen("/proc/net/arp", "r")' in proc_fetch
assert "networkmap_arp_proc_table_result(" in proc_fetch
assert "ferror(fp)" in proc_fetch and "fclose(fp)" in proc_fetch
assert "header_status = 1;" in proc_fetch
assert "read_status = -1;" in proc_fetch
assert "if (status != 0)" in proc_fetch and "return -1;" in proc_fetch
assert "test_arp_proc_table_failures_are_not_treated_as_empty_inventory" in arp_test

main = function_body(source, "main(int argc, char *argv[])")
fatal_receive = main.index("if (!daemon_exit && nmap_iterate() < 0)")
receive_log = main.index('perror("networkmap ARP receive");', fatal_receive)
receive_break = main.index("break;", receive_log)
cleanup = main.index("clear_resources();", receive_break)
assert fatal_receive < receive_log < receive_break < cleanup
assert "exit_status = errno ? errno : EIO;" in main[fatal_receive:receive_log]

init = function_body(source, "nmap_init(void)")
assert "static int\nnmap_init(void)" in source
assert "struct timeval arp_timeout = {2, 0};" in init
assert "networkmap_arp_nvram_snapshot_read(" in init
assert "nvram_safe_get(" not in init
assert init.index("networkmap_arp_nvram_snapshot_read(") < init.index("ether_atoe(")
assert "config_snapshot.hardware_address" in init
assert "config_snapshot.ipv4_address" in init
assert "config_snapshot.netmask" in init
assert "networkmap_arp_init_config_status(" in init
for key in ("lan_hwaddr", "lan_ipaddr_t", "lan_netmask_t"):
    assert '"'+key+'"' in arp_nvram_snapshot_policy
assert "networkmap_arp_nvram_snapshot_begin" in source
assert "nvram_transaction_begin" in function_body(source, "networkmap_arp_nvram_snapshot_begin(void *context)")
assert "nvram_transaction_get" in function_body(source, "networkmap_arp_nvram_snapshot_get(void *context,")
assert "nvram_transaction_end" in function_body(source, "networkmap_arp_nvram_snapshot_end(void *context)")
assert "test_networkmap_arp_nvram_snapshot_is_one_checked_transaction" in arp_test
for token in (
    "fake.begin_calls == 1U",
    "fake.get_calls == 3U",
    "fake.end_calls == 1U",
    "fake.begin_errno = EACCES",
    "fake.get_errno = ENOMEM",
    "fake.values[1] = NULL",
    "012345678901234567890123",
    "fake.end_errno = EIO",
):
    assert token in arp_test, token
assert "networkmap_arp_sender_mac_is_valid(my_hwaddr)" in init
assert "networkmap_arp_netmask_is_contiguous(ntohl(my_ipmask.s_addr))" in init
assert "if (init_status != 0)" in init
assert "errno = init_status;" in init and "return -1;" in init
assert "arp_proc_fetch();" not in init
assert "return networkmap_set_receive_timeout(&arp_timeout);" in init
timeout_helper = function_body(source, "networkmap_set_receive_timeout(const struct timeval *timeout)")
assert "SO_RCVTIMEO" in timeout_helper
assert "networkmap_arp_receive_timeout_error(" in timeout_helper
assert "errno = status;" in timeout_helper
assert "if (nmap_init() < 0)" in main
assert 'perror("networkmap receive timeout");' in main
iterate_body = function_body(source, "nmap_iterate(void)")
assert "if (networkmap_set_receive_timeout(&arp_timeout) < 0)" in iterate_body
assert "return -1;" in iterate_body
assert "networkmap_arp_receive_timeout_error(-1, EACCES)" in arp_test
assert "networkmap_arp_init_config_status(0, 1, 1) == EINVAL" in arp_test
assert "networkmap_arp_init_config_status(1, 0, 1) == EINVAL" in arp_test
assert "networkmap_arp_init_config_status(1, 1, 0) == EINVAL" in arp_test
assert "networkmap_arp_netmask_is_contiguous(0xff00ff00U)" in arp_test
assert "!networkmap_arp_netmask_is_contiguous(0xff00ff00U)" in arp_test
assert "struct timeval arp_timeout = {2, 0};" in source[source.index("nmap_iterate(void)"):]

# RFC 3021 /31 has two usable endpoints, but the old host-index range is empty.
rfc3021_peer = function_body(
    arp_policy, "networkmap_arp_scan_rfc3021_peer(")
assert "if (host_mask != 1U)" in rfc3021_peer
assert "local_address == network_address" in rfc3021_peer
assert "local_address == network_address + 1U" in rfc3021_peer
assert "*peer_address = peer;" in rfc3021_peer
assert "errno = EINVAL;" in rfc3021_peer
for token in (
    "test_rfc3021_scan_selects_the_other_endpoint",
    "0xc0a80100U, 1U, 0xc0a80100U",
    "0xc0a80100U, 1U, 0xc0a80101U",
    "networkmap RFC 3021 /31 peer scan selection: PASS",
):
    assert token in arp_test, token
assert "static uint32_t scan_rfc3021_peer;" in source
assert "static int scan_rfc3021_peer_valid;" in source
init = function_body(source, "nmap_init(void)")
assert "scan_rfc3021_peer_valid = 0;" in init
assert "networkmap_arp_scan_rfc3021_peer(" in init
assert init.index("networkmap_arp_scan_rfc3021_peer(") < init.index(
    "if (lan_pool < NUM_CLIENTS_SCAN)")
assert "scan_rfc3021_peer_valid = (peer_status > 0);" in init
rfc3021_iterate = iterate_body[iterate_body.index(
    "if (scan_rfc3021_peer_valid)"):
    iterate_body.index("return nmap_receive_arp();")]
assert "if (scan_now == 0)" in rfc3021_iterate
assert "peer.s_addr = htonl(scan_rfc3021_peer);" in rfc3021_iterate
assert "if (networkmap_send_scan_probe(&peer) < 0)" in rfc3021_iterate
assert "sent_arppacket(arp_sockfd, &peer);" not in rfc3021_iterate
assert "scan_now = 2;" in rfc3021_iterate
assert "networkmap_fullscan = 0;" in rfc3021_iterate

regular_scan_send = iterate_body[iterate_body.index("} else {", iterate_body.index(
    "if (scan_rfc3021_peer_valid)")):]
assert "if (networkmap_send_scan_probe(&in) < 0)" in regular_scan_send
assert "sent_arppacket(arp_sockfd, &in);" not in regular_scan_send
scan_sender = function_body(source, "networkmap_send_scan_probe(struct in_addr *dst_ip)")
assert scan_sender.index("errno = 0;") < scan_sender.index(
    "send_status = sent_arppacket(arp_sockfd, dst_ip);")
assert scan_sender.index("saved_errno = errno;") < scan_sender.index(
    "networkmap_arp_scan_send_status(send_status, saved_errno)")
assert "errno = status;" in scan_sender and "return -1;" in scan_sender
assert "int saved_errno = errno > 0 ? errno : EIO;" in sent_arp
assert "errno = saved_errno;" in sent_arp
assert "networkmap_arp_scan_send_status(1, ENOBUFS) == ENOBUFS" in arp_test
assert "networkmap fullscan failed-send status preservation: PASS" in arp_test
scan_status_policy = function_body(
    arp_policy, "networkmap_arp_scan_send_status(int send_status, int saved_errno)")
assert "if (send_status == 0)" in scan_status_policy
assert "saved_errno > 0 ? saved_errno : EIO" in scan_status_policy

# Snapshot write failures remain dirty and retry at a bounded receive interval.
reset_snapshot = function_body(source, "net_clients_reset(void)")
assert "networkmap_output_file_publication_pending(status)" in reset_snapshot
assert "saved_errno = errno > 0 ? errno : EIO;" in reset_snapshot
update_snapshot = function_body(source, "net_clients_update(void)")
assert "saved_errno = errno > 0 ? errno : EIO;" in update_snapshot
assert "errno = saved_errno;" in update_snapshot
assert "return -1;" in update_snapshot
receive_update = function_body(source, "nmap_receive_arp(void)")
assert "need_update_file = networkmap_snapshot_update_pending;" in receive_update
assert "networkmap_output_file_publication_pending(update_status)" in receive_update
assert "networkmap_set_receive_timeout(&retry_timeout)" in receive_update
assert "networkmap_restore_receive_timeout()" in receive_update
restore_timeout = function_body(
    source, "networkmap_restore_receive_timeout(void)")
assert "networkmap_output_file_receive_timeout_usec(" in restore_timeout
assert "networkmap_fullscan, scan_block" in restore_timeout
assert "struct timeval retry_timeout = {2, 0};" in receive_update
pending_policy = function_body(
    output_policy, "networkmap_output_file_publication_pending(int publish_status)")
assert "return publish_status != 0;" in pending_policy
cadence_policy = function_body(
    output_policy, "networkmap_output_file_receive_timeout_usec(int fullscan, int scan_block)")
assert "(fullscan && !scan_block) ? 60000U : 2000000U" in cadence_policy
assert "networkmap_output_file_publication_pending(-1) == 1" in output_test
assert "networkmap_output_file_receive_timeout_usec(1, 0) == 60000U" in output_test

assert "extern unsigned int scan_now;" in shared
assert "OBJS = function.o networkmap.o" in src_makefile
assert src_makefile.index("all: $(EXEC)") < src_makefile.index("networkmap.o: networkmap_lease_file_policy.h")
assert src_makefile.index("all: $(EXEC)") < src_makefile.index("$(EXEC): $(OBJS)")
assert "$(eval $(call BuildPackage,networkmap))" in package_makefile
assert "$(INSTALL_BIN) $(PKG_BUILD_DIR)/networkmap $(ROMFSDIR)/usr/sbin/networkmap" in package_makefile
assert "+= networkmap" in user_makefile

start = function_body(services, "start_networkmap_unlocked(int first_call)")
stop = function_body(services, "stop_networkmap_unlocked(void)")
restart = function_body(services, "restart_networkmap_unlocked(void)")
start_wrapper = function_body(services, "start_networkmap(int first_call)")
stop_wrapper = function_body(services, "stop_networkmap(void)")
restart_wrapper = function_body(services, "restart_networkmap(void)")
assert 'eval("/usr/sbin/networkmap"' in start
assert "networkmap_start_allowed(state)" in start
assert "if (first_call)" not in start

assert 'process_inventory_scan("networkmap", &snapshot)' in start
assert "if (state == PROCESS_PRESENCE_RUNNING)" in start
assert "networkmap_start_allowed(state)" in start
assert "return state == PROCESS_PRESENCE_ABSENT;" in daemon_policy
assert "networkmap_start_postcondition" in daemon_policy
assert "NETWORKMAP_START_PROBE_ATTEMPTS 4" in daemon_policy
assert "NETWORKMAP_START_INITIAL_WAIT_SECONDS" in start
assert "NETWORKMAP_START_PROBE_ATTEMPTS" in start
retry_wait_pattern = r'service_start_probe_wait\(\s*"networkmap",\s*NETWORKMAP_START_RETRY_WAIT_SECONDS\)'
retry_wait_matches = list(re.finditer(retry_wait_pattern, start))
retry_branch_pattern = r'if\s*\(\s*probe_decision\s*==\s*NETWORKMAP_START_PROBE_RETRY\b'
retry_branch_matches = list(re.finditer(retry_branch_pattern, start))
assert len(retry_wait_matches) == 1
assert len(retry_branch_matches) == 1
assert retry_branch_matches[0].start() < retry_wait_matches[0].start()
assert "networkmap_start_probe_decide(state, snapshot.error)" in start
assert "probe_decision == NETWORKMAP_START_PROBE_READY" in start
assert "probe_decision == NETWORKMAP_START_PROBE_ABORT" in start
assert "probe_decision == NETWORKMAP_START_PROBE_RETRY" in start
probe_decide = function_body(daemon_policy, "networkmap_start_probe_decide(")
assert "networkmap_start_postcondition(0, process_state)" in probe_decide
assert "process_state == PROCESS_PRESENCE_ABSENT" in probe_decide
assert "process_state == PROCESS_PRESENCE_UNKNOWN && scan_error == EAGAIN" in probe_decide
compact_probe_decide = re.sub(r"\s+", " ", probe_decide)
assert "errno = process_state == PROCESS_PRESENCE_UNKNOWN && scan_error > 0 ? scan_error : EIO;" in compact_probe_decide
assert "errno = ETIMEDOUT;" in start
assert "return eval(" not in start

# Every diagnostic on a failed process inventory or signal path must preserve
# the original errno before the lifecycle wrapper observes the return value.
start_inventory_log = start.index("networkmap start aborted: process inventory unknown")
start_inventory_restore = start.index("rc_service_lifecycle_restore_errno(scan_error);", start_inventory_log)
start_inventory_return = start.index("return -1;", start_inventory_restore)
assert start_inventory_log < start_inventory_restore < start_inventory_return

launch_eval = start.index('launch_status = eval("/usr/sbin/networkmap"')
launch_error = start.index("launch_errno = rc_service_eval_failure_errno(launch_status, errno);", launch_eval)
launch_log = start.index('logmessage(LOGNAME, "networkmap launch failed (status=%d, errno=%d)", launch_status, launch_errno);', launch_eval)
launch_rollback = start.index('return optional_daemon_rollback_failed_start("networkmap", launch_status, launch_errno);', launch_eval)
launch_log_start = start.rfind("logmessage(LOGNAME,", 0, launch_log)
launch_log_end = start.index(");", launch_log)
assert "launch_errno" in start[launch_log_start:launch_log_end]
assert launch_eval < launch_error < launch_log < launch_rollback

probe_abort = start.index("if (probe_decision == NETWORKMAP_START_PROBE_ABORT)")
probe_snapshot_error = start.index("scan_error = snapshot.error > 0 ? snapshot.error :", probe_abort)
probe_errno_capture = start.index("launch_errno = scan_error;", probe_abort)
probe_log = start.index("networkmap startup inventory unavailable", probe_abort)
probe_rollback = start.index('return optional_daemon_rollback_failed_start("networkmap", -1, launch_errno);', probe_abort)
assert probe_snapshot_error < probe_errno_capture < probe_log < probe_rollback

restart_inventory_log = restart.index("networkmap restart aborted: process inventory unknown")
restart_inventory_restore = restart.index("rc_service_lifecycle_restore_errno(scan_error);", restart_inventory_log)
restart_inventory_return = restart.index("return -1;", restart_inventory_restore)
assert restart_inventory_log < restart_inventory_restore < restart_inventory_return

restart_signal_log = restart.index("networkmap refresh signal failed")
restart_signal_restore = restart.index("rc_service_lifecycle_restore_errno(saved_errno);", restart_signal_log)
restart_signal_return = restart.index("return -1;", restart_signal_restore)
assert restart_signal_log < restart_signal_restore < restart_signal_return

restart_exhaustion_log = restart.index("networkmap restart could not refresh a stable process generation")
restart_exhaustion_restore = restart.index("rc_service_lifecycle_restore_errno(EAGAIN);", restart_exhaustion_log)
restart_exhaustion_return = restart.index("return -1;", restart_exhaustion_restore)
assert restart_exhaustion_log < restart_exhaustion_restore < restart_exhaustion_return

stop_clear_errno = stop_wrapper.index("errno = 0;")
stop_operation = stop_wrapper.index("status = stop_networkmap_unlocked();")
stop_capture = stop_wrapper.index("saved_errno = rc_service_stop_failure_errno(status, errno);")
stop_release = stop_wrapper.index("networkmap_lifecycle_lock_release(lock_fd)")
stop_restore = stop_wrapper.index("rc_service_lifecycle_restore_errno(saved_errno);")
stop_success_clear = stop_wrapper.index("errno = 0;", stop_restore)
assert stop_clear_errno < stop_operation < stop_capture < stop_release < stop_restore < stop_success_clear
assert "saved_errno = errno;" not in stop_wrapper
assert "rc_service_stop_failure_errno(-1, 0) == EIO" in daemon_test
assert '#include "service_start_status.h"' in daemon_test
launch = start.index('launch_status = eval("/usr/sbin/networkmap"')
initial_wait = start.index('service_start_probe_wait("networkmap", NETWORKMAP_START_INITIAL_WAIT_SECONDS)')
post_launch_inventory = start.index('state = process_inventory_scan("networkmap", &snapshot);', launch)
assert launch < initial_wait < post_launch_inventory
assert "pids(" not in start
assert '"networkmap"' in stop and "kill_services(" in stop
assert 'process_inventory_scan("networkmap", &snapshot)' in restart
assert "networkmap_action_for_presence(state)" in restart
assert "networkmap_signal_snapshot(&snapshot, SIGUSR1" in restart
assert "killall" not in restart and "pids(" not in restart
assert "start_networkmap_unlocked(0);" in restart
assert "NETWORKMAP_REFRESH_RETRY_ATTEMPTS 3" in daemon_policy
assert "for (attempt = 0; attempt < NETWORKMAP_REFRESH_RETRY_ATTEMPTS; attempt++)" in restart
assert "if (saved_errno != ESRCH)" in restart
refresh_signal = function_body(daemon_policy, "networkmap_signal_snapshot(")
assert "int signalled = 0, vanished = 0;" in refresh_signal
assert "signalled = 1;" in refresh_signal
assert refresh_signal.count("vanished = 1;") == 2
assert "if (vanished)" in refresh_signal
assert refresh_signal.index("if (vanished)") < refresh_signal.index("return 0;")
assert "if (!signalled)" in refresh_signal
assert "errno = ESRCH;" in refresh_signal
assert "start_networkmap(0);" not in restart
assert "start_networkmap(1);" in services
boot_start = function_body(services, "start_services_once(int is_ap_mode, int *fatal_rollback_status,")
networkmap_start_call = "networkmap_start_status = start_networkmap(1);"
assert "int networkmap_start_status = 0, networkmap_start_errno = 0;" in boot_start
assert "if (lan_bound_services_start_allowed) {" in boot_start
assert networkmap_start_call in boot_start
boot_start_compact = "".join(boot_start.split())
assert "errno=0;networkmap_start_status=start_networkmap(1);networkmap_start_errno=errno;" in boot_start_compact
assert "start_status=rc_service_start_status_with_errno(start_status,networkmap_start_status,networkmap_start_errno);" in boot_start_compact
assert "rc_first_service_start_status(start_status,networkmap_start_status)" not in boot_start_compact
assert "if (networkmap_start_status != 0)" in boot_start
assert re.search(
    r'logmessage\s*\(\s*LOGNAME\s*,\s*"networkmap boot startup failed \(status=%d\)"',
    boot_start,
)
assert boot_start.index("if (lan_bound_services_start_allowed) {") < boot_start.index(
    networkmap_start_call
) < boot_start.index("if (networkmap_start_status != 0)") < boot_start.index(
    "networkmap boot startup failed (status=%d)"
)
assert '#include "networkmap_daemon_policy.h"' in services
assert "networkmap_action_for_presence" in daemon_policy
assert "process_identity_validate" in services
assert "networkmap_signal_snapshot" in daemon_policy
assert "PROCESS_PRESENCE_UNKNOWN" in daemon_test
assert "networkmap_start_postcondition(0, PROCESS_PRESENCE_RUNNING)" in daemon_test
assert "networkmap_start_postcondition(0, PROCESS_PRESENCE_UNKNOWN)" in daemon_test
assert "EACCES" in daemon_test and "EPERM" in daemon_test and "ESRCH" in daemon_test
assert "fake.signal_attempt_count == 2" in daemon_test
assert "fake.signalled_pids[0] == 202" in daemon_test

# A single lifecycle lock spans every externally callable networkmap transition.
assert '#include "networkmap_lifecycle_lock.h"' in services
lock_acquire = function_body(lifecycle_lock, "networkmap_lifecycle_lock_acquire_path(")
lock_release = function_body(lifecycle_lock, "networkmap_lifecycle_lock_release(")
assert "O_NOFOLLOW" in lock_acquire and "O_CLOEXEC" in lock_acquire
assert "st.st_uid != geteuid()" in lock_acquire and "st.st_nlink != 1" in lock_acquire
assert "(st.st_mode & 077) != 0" in lock_acquire and "fchmod(fd, S_IRUSR | S_IWUSR)" in lock_acquire
assert "F_SETLK" in lock_acquire and "service_wait_seconds(1)" in lock_acquire
assert "rc_lifecycle_lock_retry_interrupted(&interruptions)" in lock_release
for wrapper, helper in (
    (start_wrapper, "start_networkmap_unlocked"),
    (stop_wrapper, "stop_networkmap_unlocked"),
    (restart_wrapper, "restart_networkmap_unlocked"),
):
    acquire_pos = wrapper.index("networkmap_lifecycle_lock_acquire()")
    action_pos = wrapper.index(helper + "(")
    release_pos = wrapper.index("networkmap_lifecycle_lock_release(lock_fd)")
    assert acquire_pos < action_pos < release_pos
    assert "saved_errno" in wrapper and "status == 0" in wrapper
    acquire_fail = wrapper.index("if (lock_fd < 0)")
    acquire_log = wrapper.index("logmessage(", acquire_fail)
    acquire_restore = wrapper.index("rc_service_lifecycle_restore_errno(lock_status)", acquire_log)
    acquire_return = wrapper.index("return -1;", acquire_restore)
    assert acquire_log < acquire_restore < acquire_return
    release_fail = wrapper.index("if (networkmap_lifecycle_lock_release(lock_fd) != 0)")
    release_log = wrapper.index("logmessage(", release_fail)
    release_restore = wrapper.index("rc_service_lifecycle_restore_errno(release_errno)", release_log)
    release_return = wrapper.index("return -1;", release_restore)
    assert release_log < release_restore < release_return
assert "return start_networkmap_unlocked(0);" in restart
assert "start_networkmap(0);" not in restart
assert "NETWORKMAP_LIFECYCLE_LOCK_FILE" in lifecycle_lock
for token in ("test_rejects_symlink", "test_rejects_hard_link",
              "test_serializes_processes_and_preserves_inode",
              "networkmap_lifecycle_lock_release"):
    assert token in lifecycle_lock_test

stop_services = function_body(services, "stop_services_internal(int stopall, int stop_usb_printer)")
assert 'RECORD_SERVICE_STOP(&stop_status, &stop_errno, "networkmap", stop_networkmap());' in stop_services
assert "errno = stop_errno;" in stop_services
assert "return stop_status;" in stop_services
# The restart applet runs in a short-lived process whose br0 readiness
# snapshot is uninitialized; route it through PID 1's serialized handler.
networkmap_alias = function_body(
    rc, 'else if (!strcmp(base, "restart_networkmap"))'
)
networkmap_alias_compact = re.sub(r"\s+", "", networkmap_alias)
assert "notify_rc_status(RCN_RESTART_NETWORKMAP)" in networkmap_alias_compact
assert "restart_networkmap()" not in networkmap_alias_compact
lan_bound = function_body(
    net_lan, "udhcpc_lan_bound(char *lan_ifname, int is_renew)"
)
assert "lan_dhcp_networkmap_retry_pending()" in lan_bound
assert "notify_rc_status(RCN_RESTART_NETWORKMAP)" in lan_bound
assert "restart_networkmap()" not in lan_bound

assert "int start_networkmap(int first_call);" in rc_header
assert "int stop_networkmap(void);" in rc_header
assert "int restart_networkmap(void);" in rc_header


packet_string_guard = function_body(
    packet_string_policy, "networkmap_fixed_field_is_nul_terminated("
)
assert "if (!field || field_size == 0U)" in packet_string_guard
assert "field[i] == '\\0'" in packet_string_guard
assert "BYTE ProductID[32];" in ibox_header

asus_query = function_body(shared, "asus_dd_query(")
asus_query_compact = re.sub(r"\s+", "", asus_query)
packet_guard = asus_query_compact.index(
    "networkmap_fixed_field_is_nul_terminated(dd_info->ProductID,"
)
packet_validator = asus_query_compact.index(
    "is_valid_hostname((constchar*)dd_info->ProductID)"
)
packet_copy = asus_query_compact.index(
    "memcpy(pnet_client->device_name,dd_info->ProductID,18)"
)
assert packet_guard < packet_validator < packet_copy
assert 'NMP_DEBUG_M("DD:productID=%.*s\\n",' in asus_query_compact
assert "(int)sizeof(dd_info->ProductID)" in asus_query_compact
assert asus_query_compact.index(
    "recvlen>=(int)(sizeof(IBOX_COMM_PKT_RES)+sizeof(PKT_GET_INFO))"
) < packet_guard
assert "NETWORKMAP_IBOX_PACKET_BUFFER packet_buffer;" in asus_query
assert "recvfrom(sock_dd,packet_buffer.data,sizeof(packet_buffer.data),MSG_TRUNC" in asus_query_compact
assert "(IBOX_COMM_PKT_RES_EX*)packet_buffer.data" in asus_query_compact
assert "(PKT_GET_INFO*)(packet_buffer.data+sizeof(IBOX_COMM_PKT_RES))" in asus_query_compact

for expected in (
    "networkmap_fixed_field_is_nul_terminated(product_id,",
    "networkmap_fixed_field_is_nul_terminated(adjacent_field,",
    "networkmap fixed-width packet string bounds: PASS",
    "adjacent_field[sizeof(product_id)] = '\\0';",
):
    assert expected in packet_string_test, expected


paths = (
    ".github/workflows/networkmap-signal-stability.yml",
    "scripts/check_networkmap_signals.py",
    "trunk/user/networkmap/src/networkmap.c",
    "trunk/user/networkmap/src/networkmap_signal_policy.h",
    "trunk/user/networkmap/src/tests/networkmap_signal_policy.c",
    "trunk/user/networkmap/src/function.c",
    "trunk/user/networkmap/src/networkmap_http_status_policy.h",
    "trunk/user/networkmap/src/tests/networkmap_http_status_policy.c",
    "trunk/user/networkmap/src/networkmap_socket_timeout_policy.h",
    "trunk/user/networkmap/src/tests/networkmap_socket_timeout_policy.c",
    "trunk/user/networkmap/src/networkmap_packet_string_policy.h",
    "trunk/user/networkmap/src/tests/networkmap_packet_string_policy.c",
    "trunk/user/networkmap/src/networkmap_output_file_policy.h",
    "trunk/user/networkmap/src/tests/networkmap_output_file_policy.c",
    "trunk/user/networkmap/src/networkmap_peer_policy.h",
    "trunk/user/networkmap/src/tests/networkmap_peer_policy.c",
    "trunk/user/shared/src/include/ibox.h",
    "trunk/user/networkmap/src/networkmap.h",
    "trunk/user/networkmap/src/Makefile",
    "trunk/user/networkmap/Makefile",
    "trunk/user/Makefile",
    "trunk/user/rc/src/services.c",
    "trunk/user/rc/src/networkmap_lifecycle_lock.h",
    "trunk/user/rc/src/tests/networkmap_lifecycle_lock.c",
    "trunk/user/rc/src/networkmap_daemon_policy.h",
    "trunk/user/rc/src/tests/networkmap_daemon_policy.c",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/Makefile",
)
filters = workflow.split("jobs:", 1)[0]
push_filters, pr_filters = filters.split("  pull_request:", 1)
for path in paths:
    quoted = '"' + path + '"'
    assert push_filters.count(quoted) == 1, "push path count: " + path
    assert pr_filters.count(quoted) == 1, "pull_request path count: " + path

for expected in (
    "SIGUSR1 requests refresh only",
    "repeated refresh requests coalesce",
    "SIGTERM requests shutdown",
    "unmanaged signals are ignored",
    "pending SIGUSR1",
    "networkmap signal deferral policy: PASS",
):
    assert expected in test, expected

http_probe = function_body(shared, "http_query(")
assert '#include "networkmap_http_status_policy.h"' in shared
assert "char response[NETWORKMAP_HTTP_STATUS_PREFIX_LENGTH + 1U] = {0};" in http_probe
assert "recv(sock_http, response, NETWORKMAP_HTTP_STATUS_PREFIX_LENGTH, MSG_WAITALL)" in re.sub(r"\s+", " ", http_probe)
assert "networkmap_http_status_is_supported(response, (size_t)(recvlen > 0 ? recvlen : 0))" in re.sub(r"\s+", " ", http_probe)
assert "NETWORKMAP_HTTP_STATUS_PREFIX_LENGTH 13U" in http_status_policy
request_format = function_body(http_status_policy, "networkmap_http_request_format(")
for token in (
    "formatted_length = snprintf(buffer, capacity",
    "formatted_length < 0",
    "(size_t)formatted_length >= capacity",
    "errno = ENOSPC",
    "*request_length = (size_t)formatted_length",
):
    assert token in request_format, token

assert "char buffer[128] = {0};" in http_probe
assert "char buffer[14]" not in http_probe
assert "networkmap_http_request_format(" in http_probe
assert "inet_ntoa(dst_saddr.sin_addr)" in http_probe
assert http_probe.index("networkmap_http_request_format(") < http_probe.index("networkmap_socket_send_all_with(")
assert "request_length = strlen(buffer)" not in http_probe

for token in (
    "test_http_request_is_complete",
    "test_http_request_rejects_truncation_without_partial_output",
    "test_http_request_rejects_invalid_inputs",
    "networkmap HTTP request formatting and fragmented status-line detection policy: PASS",
    '"HTTP/1.1 200 OK "',
    '"HTTP/1.1 302 Found"',
    '"HTTP/1.1 401 Unauthorized"',
    "networkmap_http_status_is_supported(NULL",
    "networkmap HTTP request formatting and fragmented status-line detection policy: PASS",
):
    assert token in http_status_test, token
for token in ("length < 13U", 'response[8] != \' \'',
              "status >= 200U && status < 400U", "status == 401U"):
    assert token in http_status_policy, token

nbns_peer = function_body(shared, "nbns_query(")
nbns_compact = "".join(nbns_peer.split())
assert "recvlen>=(int)offsetof(NBNS_RESPONSE,device_name1)" in nbns_compact
assert "NETWORKMAP_NBNS_PACKET_BUFFER packet_buffer;" in nbns_peer
assert "recvfrom(sock_nbns,packet_buffer.data,sizeof(packet_buffer.data),MSG_TRUNC" in nbns_compact
assert "(NBNS_RESPONSE*)packet_buffer.data" in nbns_compact
assert "networkmap_nbns_complete_name_count((size_t)recvlen,offsetof(NBNS_RESPONSE,device_name1)," in nbns_compact
assert "sizeof(nbns_rsp->device_name1)+sizeof(nbns_rsp->name_flags1)" in nbns_compact
assert "complete_name_count>0U" in nbns_compact
assert "networkmap_nbns_response_header_matches(nbns_rsp->transaction_id,nbns_rsp->flags,sizeof(nbns_rsp->flags))" in nbns_compact
for count in range(1, 4):
    assert "complete_name_count>%dU" % count in nbns_compact
for token in (
    "networkmap_nbns_complete_name_count(",
    "networkmap_nbns_response_header_matches(",
    "ntohs(transaction_id) == NETWORKMAP_NBNS_QUERY_TRANSACTION_ID",
    "test_nbns_reply_must_match_query_transaction_id",
    "networkmap NBNS query transaction-ID/opcode correlation: PASS",
    "received_length - first_record_offset",
    "required_count >",
    "test_nbns_reply_requires_complete_declared_name_records",
    "networkmap NBNS reply complete-name bounds: PASS",
):
    assert token in peer_policy + peer_test, token

print("networkmap signal deferral and lifecycle source contracts: PASS")

# Root-generated snapshots in shared /tmp must not follow pre-created links.
output_open = function_body(output_policy, "networkmap_output_file_open(")
assert "mkstemp(temp_path)" in output_open
assert "fchmod(fd, mode)" in output_open
assert 'fdopen(fd, "w")' in output_open
output_publish = function_body(output_policy, "networkmap_output_file_publish(")
assert "fflush(stream)" in output_publish and "fclose(stream)" in output_publish
assert "rename(temp_path, destination)" in output_publish
assert "unlink(temp_path)" in output_publish
assert "networkmap_output_file_open(" in function_body(source, "networkmap_write_text_file(")
assert "networkmap_output_file_publish(" in function_body(source, "networkmap_write_text_file(")
# DHCP lease-name lookup must reject symlinks and non-regular /tmp objects.
dhcp_lease_lookup = function_body(source, "lookup_dhcp_list(struct in_addr *dst_ip")
dhcp_lease_lookup_compact = " ".join(dhcp_lease_lookup.split())
assert 'networkmap_open_regular_file_nofollow("/tmp/dnsmasq.leases")' in dhcp_lease_lookup_compact
assert 'fopen("/tmp/dnsmasq.leases"' not in dhcp_lease_lookup
assert not re.search(r"^\s*return\s+[^;]+;", dhcp_lease_lookup, re.MULTILINE)
assert "int ret = 0;" not in dhcp_lease_lookup
assert "int i;" not in dhcp_lease_lookup
assert "ip6_count" not in dhcp_lease_lookup
assert "networkmap_lease_read_line(fp, buff, sizeof(buff))" in dhcp_lease_lookup_compact
assert "NETWORKMAP_LEASE_LINE_TOO_LONG" in dhcp_lease_lookup
assert "strlen(dh_host) >= sizeof(dh_host) - 1U" in dhcp_lease_lookup
for token in (
    "O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC",
    "fstat(fd, &st)",
    "S_ISREG(st.st_mode)",
    "fcntl(fd, F_SETFL, flags & ~O_NONBLOCK)",
    'fdopen(fd, "r")',
    "errno = EINVAL;",
    "NETWORKMAP_LEASE_MAX_EINTR_RETRIES 8U",
    "networkmap_lease_read_line(FILE *stream, char *buffer, size_t capacity)",
    "clearerr(stream)",
    "buffer[0]",
    "return NETWORKMAP_LEASE_LINE_TOO_LONG",
):
    assert token in lease_file_policy, token
for token in (
    'expect_rejected(link_path, ELOOP)',
    'expect_rejected(fifo_path, EINVAL)',
    'expect_rejected(dir_path, EINVAL)',
    'expect_rejected(missing_path, ENOENT)',
    "FD_CLOEXEC",
    "O_NONBLOCK",
    "networkmap dnsmasq lease open rejects symlinks, FIFOs, directories and invalid paths: PASS",
    "overlong row must be drained",
    "next-row",
    "123456789012345",
    "networkmap_lease_read_line(NULL, line, sizeof(line))",
):
    assert token in lease_file_test, token

lock_status_policy = function_body(
    output_policy, "networkmap_output_file_lock_status(")
assert "if (lock_fd >= 0)" in lock_status_policy
assert "saved_errno > 0 ? saved_errno : EIO" in lock_status_policy
assert "networkmap_output_file_lock_status(0, 0) == 0" in output_test
assert "networkmap_output_file_lock_status(-1, EACCES) == EACCES" in output_test
assert "networkmap_output_file_lock_status(-1, 0) == EIO" in output_test
for signature in (
    "net_clients_reset(void)",
    "net_clients_update(void)",
):
    snapshot_writer = function_body(source, signature)
    lock_call = snapshot_writer.index('lock = file_lock("networkmap");')
    lock_capture = snapshot_writer.index("lock_errno = errno;", lock_call)
    lock_check = snapshot_writer.index(
        "networkmap_output_file_lock_status(lock, lock_errno)", lock_capture)
    reject = snapshot_writer.index("if (status != 0)", lock_check)
    unlocked_return = snapshot_writer.index("return -1;", reject)
    first_write = min(
        index for index in (
            snapshot_writer.find("networkmap_write_text_file("),
            snapshot_writer.find("networkmap_write_client_table("),
        ) if index >= 0
    )
    assert lock_call < lock_capture < lock_check < reject < unlocked_return < first_write
    assert "errno = 0;" in snapshot_writer[:lock_call]
    assert "file_unlock(lock);" in snapshot_writer
assert "if (net_clients_reset() < 0)" in function_body(source, "nmap_iterate(void)")
receive_snapshot_publish = function_body(source, "nmap_receive_arp(void)")
assert "update_status = net_clients_update();" in receive_snapshot_publish
assert "if (update_status < 0)" in receive_snapshot_publish
assert "networkmap_output_file_publication_pending(update_status)" in receive_snapshot_publish
assert "networkmap snapshot lock acquisition failed during reset" in source
assert "networkmap snapshot lock acquisition failed during update" in source
assert "networkmap static-IP snapshot locking, symlink and atomic-publication policy: PASS" in output_test

table_writer = function_body(source, "networkmap_write_client_table(")
assert 'networkmap_output_file_open("/tmp/static_ip.inf"' in table_writer
assert 'networkmap_output_file_publish(fp, temp_path,' in table_writer
assert 'networkmap_write_text_file("/tmp/static_ip.inf", "")' in function_body(source, "net_clients_reset(void)")
assert 'networkmap_write_text_file("/tmp/static_ip.num", "0")' in function_body(source, "net_clients_reset(void)")
assert "networkmap_write_client_table(&valid_count)" in function_body(source, "net_clients_update(void)")
assert 'networkmap_write_text_file("/tmp/static_ip.num"' in function_body(source, "net_clients_update(void)")
assert 'fopen("/tmp/static_ip.inf", "w")' not in source
assert 'fopen("/tmp/static_ip.num", "w")' not in source
for token in ("test_symlink_target_is_never_opened_or_truncated",
              "test_aborted_snapshot_preserves_previous_file",
              "test_failed_rename_removes_staging_file",
              "networkmap static-IP snapshot locking, symlink and atomic-publication policy: PASS"):
    assert token in output_test, token


# PID publication replaces symlinks atomically; cleanup owns only the inode
# it published, so stale daemons cannot remove a successor's PID file.
assert '#include "networkmap_pid_file_policy.h"' in source
main_body = function_body(source, "int main(")
clear_body = function_body(source, "clear_resources(")
assert 'networkmap_pid_file_publish("/var/run/networkmap.pid"' in main_body
assert 'networkmap_pid_file_remove("/var/run/networkmap.pid"' in clear_body
cleanup_errno_save = clear_body.index("saved_errno = errno;")
cleanup_nvram = clear_body.index('nvram_set_int_temp("networkmap_fullscan", 0);')
cleanup_pid = clear_body.index("networkmap_pid_file_remove(")
cleanup_errno_restore = clear_body.rindex("errno = saved_errno;")
assert cleanup_errno_save < cleanup_nvram < cleanup_pid < cleanup_errno_restore
assert 'fopen("/var/run/networkmap.pid", "w")' not in source
assert 'remove("/var/run/networkmap.pid")' not in source
pid_publish_failure = main_body[
    main_body.index('if (networkmap_pid_file_publish("/var/run/networkmap.pid"'):
    main_body.index("scan_now = 0;", main_body.index('if (networkmap_pid_file_publish("/var/run/networkmap.pid"'))
]
for token in (
    "networkmap_pid_file_publish_error(errno)",
    "errno = exit_status",
    'perror("networkmap PID file publication")',
    "clear_resources()",
    "return exit_status",
):
    assert token in pid_publish_failure, token
assert pid_publish_failure.index("networkmap_pid_file_publish_error(errno)") < pid_publish_failure.index("clear_resources()")
assert pid_publish_failure.index("clear_resources()") < pid_publish_failure.index("return exit_status")
assert main_body.index('if (networkmap_pid_file_publish("/var/run/networkmap.pid"') < main_body.index("nmap_init()")
pid_publish_error = function_body(pid_policy, "networkmap_pid_file_publish_error(")
assert "saved_errno > 0 ? saved_errno : EIO" in pid_publish_error

pid_lock = function_body(pid_policy, "networkmap_pid_file_lock(")
pid_publish = function_body(pid_policy, "networkmap_pid_file_publish(")
pid_remove = function_body(pid_policy, "networkmap_pid_file_remove(")
assert "O_NOFOLLOW" in pid_lock
assert "networkmap_pid_file_flock_with_retry(" in pid_lock
assert "NETWORKMAP_PID_FILE_FLOCK" in pid_lock
assert "S_ISREG(st.st_mode)" in pid_lock
assert "#define NETWORKMAP_PID_FILE_LOCK_MAX_INTERRUPTS 8U" in pid_policy
pid_lock_retry = function_body(
    pid_policy, "networkmap_pid_file_flock_with_retry(")
assert "errno != EINTR" in pid_lock_retry
assert "interruptions >= NETWORKMAP_PID_FILE_LOCK_MAX_INTERRUPTS" in pid_lock_retry
assert "++interruptions;" in pid_lock_retry
assert "mkstemp(temp_path)" in pid_publish
assert "fchmod(fd, 0644)" in pid_publish
assert "NETWORKMAP_PID_FILE_WRITE(" in pid_publish
assert "networkmap_pid_file_retry_interrupted(&interruptions)" in pid_publish
assert "interruptions = 0;" in pid_publish
assert "write(fd, content + written" not in pid_publish
assert "#define NETWORKMAP_PID_FILE_MAX_INTERRUPTS 8U" in pid_policy
pid_retry = function_body(pid_policy, "networkmap_pid_file_retry_interrupted(")
assert "if (*interruptions >= NETWORKMAP_PID_FILE_MAX_INTERRUPTS)" in pid_retry
assert "++*interruptions;" in pid_retry
assert "rename(temp_path, path)" in pid_publish
assert "identity->device = st.st_dev" in pid_publish
assert "identity->inode = st.st_ino" in pid_publish
assert "lstat(path, &st)" in pid_remove
assert "st.st_dev == identity->device" in pid_remove
assert "st.st_ino == identity->inode" in pid_remove
assert pid_remove.index("lstat(path, &st)") < pid_remove.index("unlink(path)")
for token in (
    "networkmap_pid_file_publish(path, 101, &old_identity)",
    "persistent_interruptions",
    "progress_resets_budget",
    "NETWORKMAP_PID_FILE_LOCK_MAX_INTERRUPTS",
    "test_lock_script.interruptions_remaining",
    "test_lock_script.final_error = EACCES",
    "networkmap_pid_file_publish(lock_retry_path, 709,",
    "networkmap_pid_file_publish(lock_interrupted_path, 710,",
    "networkmap_pid_file_publish(lock_error_path, 711,",
    "assert(errno == EINTR);",
    "NETWORKMAP_PID_FILE_MAX_INTERRUPTS + 1U",
    "assert_directory_empty(dir);",
    "networkmap_pid_file_publish(interrupted_path, 707,",
    "networkmap_pid_file_publish(progress_path, 708,",
    "networkmap_pid_file_publish(path, 202, &new_identity)",
    "networkmap_pid_file_remove(path, &old_identity)",
    "networkmap_pid_file_remove(path, &new_identity)",
    "symlink(target, path)",
    "symlink(target, blocked_lock)",
    "external replacement",
    "networkmap_pid_file_publish(blocked_path, 505, &old_identity)",
):
    assert token in pid_test, ("PID lifecycle regression missing", token)
assert "networkmap PID file atomic publish, symlink rejection and inode-owned cleanup: PASS" in pid_test


# UDP discovery data must be attributed to the exact endpoint queried. Checking
# only a response payload (or only its source IP) permits another local peer
# to spoof ASUS device identity / NBNS names.
peer_match = function_body(peer_policy, "networkmap_discovery_peer_matches(")
assert "peer_length != (socklen_t)sizeof(*peer)" in peer_match
assert "peer->sin_family == AF_INET" in peer_match
assert "expected->sin_family == AF_INET" in peer_match
assert "peer->sin_addr.s_addr == expected->sin_addr.s_addr" in peer_match
assert "peer->sin_port == expected->sin_port" in peer_match

asus_discovery = re.sub(r"\s+", "", function_body(shared, "asus_dd_query("))
assert "recvfrom(sock_dd,packet_buffer.data,sizeof(packet_buffer.data),MSG_TRUNC,(structsockaddr*)&peer_addr,&peer_addr_len)" in asus_discovery
assert "networkmap_discovery_datagram_fits((size_t)recvlen,sizeof(packet_buffer.data))" in asus_discovery
assert "networkmap_discovery_peer_matches(&peer_addr,peer_addr_len,&dst_saddr)" in asus_discovery
assert "recv(sock_dd," not in asus_discovery
assert asus_discovery.index("networkmap_discovery_peer_matches(") < asus_discovery.index("dd_res->ServiceID")

nbns_discovery = re.sub(r"\s+", "", function_body(shared, "nbns_query("))
assert "recvfrom(sock_nbns,packet_buffer.data,sizeof(packet_buffer.data),MSG_TRUNC,(structsockaddr*)&other_addr2,&other_addr_len2)" in nbns_discovery
assert "networkmap_discovery_datagram_fits((size_t)recvlen,sizeof(packet_buffer.data))" in nbns_discovery
assert "networkmap_discovery_peer_matches(&other_addr2,other_addr_len2,&dst_saddr)" in nbns_discovery
assert nbns_discovery.index("networkmap_discovery_peer_matches(") < nbns_discovery.index("networkmap_nbns_response_header_matches(")

for expected in (
    "networkmap_discovery_peer_matches(",
    "peer.sin_addr.s_addr = htonl(INADDR_LOOPBACK)",
    "peer.sin_port = htons(10000)",
    "peer.sin_family = AF_UNSPEC",
    "networkmap_discovery_datagram_fits(65535U, 512U)",
    "test_discovery_datagram_size_must_fit",
    "networkmap UDP discovery peer address/port binding: PASS",
):
    assert expected in peer_test, expected

# Discovery sockets must fail closed if the kernel rejects either timeout.
timeout_option = function_body(
    socket_timeout_policy, "networkmap_socket_set_timeout_option_with(")
timeout_pair = function_body(
    socket_timeout_policy, "networkmap_socket_set_timeouts_with(")
assert "socket_fd < 0" in timeout_option
assert "timeout->tv_usec >= 1000000" in timeout_option
assert "(timeout->tv_sec == 0 && timeout->tv_usec == 0)" in timeout_option
assert "saved_errno > 0 ? saved_errno : EIO" in timeout_option
assert "SO_SNDTIMEO" in timeout_pair and "SO_RCVTIMEO" in timeout_pair

asus_timeout = function_body(shared, "asus_dd_query(")
http_timeout = function_body(shared, "http_query(")
nbns_timeout = function_body(shared, "nbns_query(")
for body, fd, first_io in (
    (asus_timeout, "sock_dd", "networkmap_socket_sendto_exact("),
    (http_timeout, "sock_http", "networkmap_socket_connect_with_timeout("),
    (nbns_timeout, "sock_nbns", "networkmap_socket_sendto_exact("),
):
    failure = body.index("if (networkmap_socket_set_timeouts_with(setsockopt, " + fd)
    close = body.index("close(" + fd + ");", failure)
    reject = body.index("return -1;", close)
    io = body.index(first_io, failure)
    assert failure < close < reject < io
for fd in ("sock_dd", "sock_http", "sock_nbns"):
    assert "setsockopt(" + fd + ", SOL_SOCKET, SO_RCVTIMEO" not in shared
for expected in (
    "networkmap_socket_set_timeouts_with(",
    "fake_fail_option = SO_SNDTIMEO",
    "fake_fail_option = SO_RCVTIMEO",
    "fake_fail_errno = 0",
    "networkmap discovery socket timeouts, bounded TCP connect, complete HTTP writes and exact UDP requests: PASS",
):
    assert expected in socket_timeout_test, expected

# The TCP connect handshake is separate from SO_RCVTIMEO/SO_SNDTIMEO:
# use O_NONBLOCK + select + SO_ERROR, then restore the original descriptor flags.
connect_policy = function_body(
    socket_timeout_policy, "networkmap_socket_connect_with_timeout(")
for token in (
    "socket_fd >= FD_SETSIZE",
    "original_flags | O_NONBLOCK",
    "connect_call(socket_fd, address, address_length)",
    "status = select_call(socket_fd + 1, NULL, &write_fds, NULL",
    "saved_errno = ETIMEDOUT",
    "getsockopt_call(socket_fd, SOL_SOCKET, SO_ERROR",
    "saved_errno = socket_error",
    "fcntl_call(socket_fd, F_SETFL, original_flags)",
):
    assert token in connect_policy, token

http_body = function_body(shared, "http_query(")
assert "networkmap_socket_connect_with_timeout(" in http_body
assert "connect(sock_http" not in http_body
assert http_body.index("networkmap_socket_set_timeouts_with") < http_body.index("networkmap_socket_connect_with_timeout")
for token in (
    "test_nonblocking_connect_success_restores_original_flags",
    "test_in_progress_connect_waits_for_writable_and_checks_so_error",
    "test_connect_timeout_is_reported_and_flags_are_restored",
    "test_select_interruption_is_bounded_and_preserved",
    "test_completed_connect_propagates_socket_error",
    "test_immediate_connect_error_is_preserved",
    "test_fcntl_restore_failure_fails_closed",
    "test_invalid_connect_inputs_fail_before_syscalls",
    "networkmap discovery socket timeouts, bounded TCP connect, complete HTTP writes and exact UDP requests: PASS",
):
    assert token in socket_timeout_test, token

# TCP discovery must not inspect a response after a partial request write.
send_all = function_body(
    socket_timeout_policy, "networkmap_socket_send_all_with(")
assert "if (sent < 0)" in send_all
assert "if (sent == 0)" in send_all and "errno = EPIPE;" in send_all
assert "if ((size_t)sent > remaining)" in send_all
assert "remaining -= (size_t)sent;" in send_all
http_body = function_body(shared, "http_query(")
http_send = http_body.index("networkmap_socket_send_all_with(send, sock_http")
http_receive = http_body.index("recv(sock_http", http_send)
assert http_send < http_receive
assert "send(sock_http, buffer" not in http_body

# UDP discovery requests must be emitted as complete datagrams after bounded EINTR retries.
udp_sendto = function_body(
    socket_timeout_policy, "networkmap_socket_sendto_exact_with(")
assert "NETWORKMAP_SOCKET_SENDTO_MAX_EINTR_RETRIES" in udp_sendto
assert "errno == EINTR" in udp_sendto
assert "errno = EIO" in udp_sendto
for body, fd in ((asus_timeout, "sock_dd"), (nbns_timeout, "sock_nbns")):
    assert "networkmap_socket_sendto_exact(" in body
    compact_body = re.sub(r"\s+", "", body)
    assert body.index("networkmap_socket_sendto_exact(") < body.index("recvfrom(")
    assert "sendto(" + fd + "," not in compact_body
for expected in (
    "test_udp_discovery_sendto_retries_eintr_and_requires_one_complete_datagram",
    "test_udp_discovery_sendto_retries_eintr_and_requires_one_complete_datagram();",
    'fake_sendto_interruptions = 2U',
    "NETWORKMAP_SOCKET_SENDTO_MAX_EINTR_RETRIES",
    "networkmap discovery socket timeouts, bounded TCP connect, complete HTTP writes and exact UDP requests: PASS",
):
    assert expected in socket_timeout_test, expected
for expected in (
    "networkmap_socket_send_all_with(",
    'fake_send_script[0] = 3',
    'fake_send_script[1] = 5',
    'fake_send_script[2] = 8',
    'fake_send_script[0] = 0',
    "fake_send_errno[0] = EINTR",
    "networkmap discovery socket timeouts, bounded TCP connect, complete HTTP writes and exact UDP requests: PASS",
):
    assert expected in socket_timeout_test, expected
