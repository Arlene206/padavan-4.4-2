#!/usr/bin/env python3
"""Check DHCP packet send errno preservation and its exact host regression."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/busybox/busybox-1.24.x/networking/udhcp"
packet = (BASE / "packet.c").read_text()
d6_packet = (BASE / "d6_packet.c").read_text()
dhcp6_socket = (BASE / "dhcp6c_socket.c").read_text()
policy = (BASE / "udhcp_socket_policy.h").read_text()
test = (BASE / "tests/udhcp_socket_policy.c").read_text()
workflow = (ROOT / ".github/workflows/udhcp-socket-send-errno.yml").read_text()
xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
    raise AssertionError(f"unterminated function: {signature}")


def preceded_by_errno_clear(body: str, call: str) -> bool:
    call_pos = body.index(call)
    clear = body.rfind("errno = 0;", 0, call_pos)
    if clear < 0:
        return False
    prefix = body[clear + len("errno = 0;"):call_pos].strip()
    return prefix in ("if (", "result =")


assert '#include <errno.h>' in policy
error_helper = function_body(policy, "udhcp_socket_operation_errno(")
assert "operation_status >= 0" in error_helper
assert "operation_errno > 0 ? operation_errno : EIO" in error_helper
assert '#include "udhcp_socket_policy.h"' in packet

raw = function_body(packet, "int FAST_FUNC udhcp_send_raw_packet(")
raw_socket = raw.index("fd = socket(PF_PACKET, SOCK_DGRAM, htons(ETH_P_IP));")
raw_socket_clear = raw.rfind("errno = 0;", 0, raw_socket)
raw_socket_guard = raw.index("if (fd < 0)", raw_socket)
raw_socket_capture = raw.index("saved_errno = errno;", raw_socket_guard)
raw_socket_msg = raw.index('msg = "socket(%s)";', raw_socket_capture)
raw_socket_goto = raw.index("goto ret_msg;", raw_socket_msg)
raw_ret_msg = raw.index("ret_msg:", raw_socket_goto)
raw_socket_restore = raw.index(
    "errno = udhcp_socket_operation_errno(result, saved_errno);", raw_ret_msg
)
assert raw_socket_clear < raw_socket < raw_socket_guard < raw_socket_capture < \
       raw_socket_msg < raw_socket_goto < raw_ret_msg < raw_socket_restore
raw_close = raw.rindex("close(fd);")
raw_save = raw.rindex("saved_errno = errno;", 0, raw_close)
raw_save_if = raw.rindex("if (result < 0)", 0, raw_save)
raw_restore = raw.index("errno = udhcp_socket_operation_errno(result, saved_errno);", raw_close)
raw_log = raw.index('bb_perror_msg(msg, "PACKET");', raw_restore)
assert raw_save_if < raw_save < raw_close < raw_restore < raw_log
assert preceded_by_errno_clear(
    raw, "bind(fd, (struct sockaddr *)&dest_sll, sizeof(dest_sll))"
)
assert preceded_by_errno_clear(
    raw, "sendto(fd, &packet, IP_UDP_DHCP_SIZE - padding"
)

kernel = function_body(packet, "static int udhcp_send_kernel_packet_impl(")
kernel_socket = kernel.index("fd = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);")
kernel_socket_clear = kernel.rfind("errno = 0;", 0, kernel_socket)
kernel_socket_guard = kernel.index("if (fd < 0)", kernel_socket)
kernel_socket_capture = kernel.index("saved_errno = errno;", kernel_socket_guard)
kernel_socket_msg = kernel.index('msg = "socket(%s)";', kernel_socket_capture)
kernel_socket_goto = kernel.index("goto ret_msg;", kernel_socket_msg)
kernel_ret_msg = kernel.index("ret_msg:", kernel_socket_goto)
kernel_socket_restore = kernel.index(
    "errno = udhcp_socket_operation_errno(result, saved_errno);", kernel_ret_msg
)
assert kernel_socket_clear < kernel_socket < kernel_socket_guard < \
       kernel_socket_capture < kernel_socket_msg < kernel_socket_goto < \
       kernel_ret_msg < kernel_socket_restore
kernel_close = kernel.rindex("close(fd);")
kernel_save = kernel.rindex("saved_errno = errno;", 0, kernel_close)
kernel_save_if = kernel.rindex("if (result < 0)", 0, kernel_save)
kernel_restore = kernel.index("errno = udhcp_socket_operation_errno(result, saved_errno);", kernel_close)
kernel_log = kernel.index('bb_perror_msg(msg, "UDP");', kernel_restore)
assert kernel_save_if < kernel_save < kernel_close < kernel_restore < kernel_log
for call in (
    "bind(fd, (struct sockaddr *)&sa, sizeof(sa))",
    "connect(fd, (struct sockaddr *)&sa, sizeof(sa))",
    "safe_write(fd, dhcp_pkt, DHCP_SIZE - padding)",
):
    assert preceded_by_errno_clear(kernel, call)

# Reject a format-string call that supplies an ignored protocol label.
assert 'bb_perror_msg("interface %s", "UDP");' in kernel
assert 'bb_perror_msg("interface", "UDP");' not in kernel

# SO_BINDTODEVICE has its own close path and preserves the same first error.
bindto = kernel.index("setsockopt_bindtodevice(fd, device)")
bindto_close = kernel.index("close(fd);", bindto)
bindto_restore = kernel.index("errno = saved_errno;", bindto_close)
assert bindto < bindto_close < bindto_restore
assert "saved_errno = udhcp_socket_operation_errno(-1, errno);" in kernel


# DHCPv6 packet senders must preserve the primary syscall errno across close().
assert '#include "udhcp_socket_policy.h"' in d6_packet
d6_raw = function_body(d6_packet, "int FAST_FUNC d6_send_raw_packet(")
d6_raw_socket = d6_raw.index("fd = socket(PF_PACKET, SOCK_DGRAM, htons(ETH_P_IPV6));")
d6_raw_socket_clear = d6_raw.rfind("errno = 0;", 0, d6_raw_socket)
d6_raw_socket_guard = d6_raw.index("if (fd < 0)", d6_raw_socket)
d6_raw_socket_capture = d6_raw.index("saved_errno = errno;", d6_raw_socket_guard)
d6_raw_socket_goto = d6_raw.index("goto ret_msg;", d6_raw_socket_capture)
d6_raw_close = d6_raw.index("close(fd);", d6_raw_socket_goto)
d6_raw_ret_msg = d6_raw.index("ret_msg:", d6_raw_close)
d6_raw_restore = d6_raw.index(
    "errno = udhcp_socket_operation_errno(result, saved_errno);", d6_raw_ret_msg
)
d6_raw_close_capture = d6_raw.rindex("saved_errno = errno;", 0, d6_raw_close)
d6_raw_close_guard = d6_raw.rindex("if (result < 0)", 0, d6_raw_close_capture)
d6_raw_log = d6_raw.index('bb_perror_msg(msg, "PACKET");', d6_raw_restore)
assert d6_raw_socket_clear < d6_raw_socket < d6_raw_socket_guard < \
       d6_raw_socket_capture < d6_raw_socket_goto < d6_raw_close < \
       d6_raw_ret_msg < d6_raw_restore < d6_raw_log
assert d6_raw_close_guard < d6_raw_close_capture < d6_raw_close
assert "int saved_errno = 0;" in d6_raw
assert preceded_by_errno_clear(
    d6_raw, "bind(fd, (struct sockaddr *)&dest_sll, sizeof(dest_sll))"
)
assert preceded_by_errno_clear(
    d6_raw, "sendto(fd, &packet, offsetof(struct ip6_udp_d6_packet, data) + d6_pkt_size"
)

d6_kernel = function_body(d6_packet, "int FAST_FUNC d6_send_kernel_packet(")
d6_kernel_socket = d6_kernel.index("fd = socket(PF_INET6, SOCK_DGRAM, IPPROTO_UDP);")
d6_kernel_socket_clear = d6_kernel.rfind("errno = 0;", 0, d6_kernel_socket)
d6_kernel_socket_guard = d6_kernel.index("if (fd < 0)", d6_kernel_socket)
d6_kernel_socket_capture = d6_kernel.index("saved_errno = errno;", d6_kernel_socket_guard)
d6_kernel_socket_goto = d6_kernel.index("goto ret_msg;", d6_kernel_socket_capture)
d6_kernel_close = d6_kernel.index("close(fd);", d6_kernel_socket_goto)
d6_kernel_ret_msg = d6_kernel.index("ret_msg:", d6_kernel_close)
d6_kernel_restore = d6_kernel.index(
    "errno = udhcp_socket_operation_errno(result, saved_errno);", d6_kernel_ret_msg
)
d6_kernel_close_capture = d6_kernel.rindex("saved_errno = errno;", 0, d6_kernel_close)
d6_kernel_close_guard = d6_kernel.rindex("if (result < 0)", 0, d6_kernel_close_capture)
d6_kernel_log = d6_kernel.index('bb_perror_msg(msg, "UDP");', d6_kernel_restore)
assert d6_kernel_socket_clear < d6_kernel_socket < d6_kernel_socket_guard < \
       d6_kernel_socket_capture < d6_kernel_socket_goto < d6_kernel_close < \
       d6_kernel_ret_msg < d6_kernel_restore < d6_kernel_log
assert d6_kernel_close_guard < d6_kernel_close_capture < d6_kernel_close
assert "int saved_errno = 0;" in d6_kernel
for call in (
    "bind(fd, (struct sockaddr *)&sa, sizeof(sa))",
    "connect(fd, (struct sockaddr *)&sa, sizeof(sa))",
    "safe_write(fd, d6_pkt, d6_pkt_size)",
):
    assert preceded_by_errno_clear(d6_kernel, call)
assert "test_failed_socket_operations_keep_the_primary_error" in test
assert "simulate_failed_io_cleanup(-1, EACCES, EBADF)" in test

# DHCPv6 address ioctls return their primary errno to IA retry/cleanup callers.
dhcp6_ifaddrconf = function_body(
    dhcp6_socket,
    "int ifaddrconf(ifaddrconf_cmd_t cmd, const char *ifname, struct in6_addr *addr,",
)
address_ioctl = "ioctl(sk, ioctl_cmd, &req)"
assert preceded_by_errno_clear(dhcp6_ifaddrconf, address_ioctl)
ioctl_start = dhcp6_ifaddrconf.index("if (" + address_ioctl)
ioctl_capture = dhcp6_ifaddrconf.index(
    "ioctl_errno = udhcp_socket_operation_errno(-1, errno);", ioctl_start
)
ioctl_publish = dhcp6_ifaddrconf.index("errno = ioctl_errno;", ioctl_capture)
ia_completion = dhcp6_ifaddrconf.index(
    "dhcp6c_ia_ifaddr_change_complete(cmd == IFADDRCONF_ADD, errno,", ioctl_publish
)
ioctl_log = dhcp6_ifaddrconf.index("bb_perror_msg(", ia_completion)
ioctl_close = dhcp6_ifaddrconf.index("close(sk);", ioctl_log)
ioctl_restore = dhcp6_ifaddrconf.index("errno = ioctl_errno;", ioctl_close)
ioctl_return = dhcp6_ifaddrconf.index("return -1;", ioctl_restore)
assert ioctl_start < ioctl_capture < ioctl_publish < ia_completion
assert ia_completion < ioctl_log < ioctl_close < ioctl_restore < ioctl_return
assert "test_ioctl_failure_keeps_primary_error_after_socket_close" in test
assert "simulate_failed_io_cleanup(-1, EADDRNOTAVAIL, EBADF)" in test

for token in (
    "test_failed_socket_operations_keep_the_primary_error",
    "test_errno_less_socket_failure_maps_to_eio",
    "test_success_does_not_invent_an_operation_error",
    "simulate_failed_io_cleanup(-1, EACCES, EBADF)",
    "simulate_failed_io_cleanup(-1, 0, EBADF)",
):
    assert token in test

expected = (
    ".github/workflows/udhcp-socket-send-errno.yml",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/packet.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/d6_packet.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcp6c_socket.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/udhcp_socket_policy.h",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/tests/udhcp_socket_policy.c",
    "scripts/check_udhcp_socket_errno.py",
)
push = workflow.split("  pull_request:", 1)[0]
pr = workflow.split("permissions:", 1)[0].split("  pull_request:", 1)[1]
for path in expected:
    quoted = '"' + path + '"'
    assert push.count(quoted) == 1, ("missing/duplicate push path", path)
    assert pr.count(quoted) == 1, ("missing/duplicate PR path", path)

# The production packet.c and shared policy header already trigger XY-C1.
for path in expected[1:3] + (
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcp6c_socket.c",
):
    assert xy_workflow.count('"' + path + '"') == 1, ("XY-C1 missing/duplicate path", path)

print("DHCP socket send errno integration contract: PASS")

# The XY-C1 build also compiles the changed DHCPv6 socket setup path.
assert xy_workflow.count('"trunk/user/busybox/busybox-1.24.x/networking/udhcp/d6_packet.c"') == 1
