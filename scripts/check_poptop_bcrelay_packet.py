#!/usr/bin/env python3
"""Compile and exercise BCrelay's real IPv4/UDP packet parser."""

import shutil
import subprocess
import tempfile
from pathlib import Path


SOURCE = Path("trunk/user/poptop/pptpd-1.4.0/bcrelay.c")
SIGNATURE = "static int bcrelay_parse_ipv4_udp_packet("
SEND_SIGNATURE = "static int\nbcrelay_send_succeeded("
SEND_ERROR_SIGNATURE = "static int\nbcrelay_send_error_is_transient("

PREAMBLE = r'''#include <arpa/inet.h>
#include <errno.h>
#include <netinet/ip.h>
#include <netinet/udp.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>
#include <string.h>
'''

TESTS = r'''
union packet_storage {
        unsigned long align;
        unsigned char bytes[128];
};

static int failures;

static void check(int condition, const char *name)
{
        if (!condition) {
                fprintf(stderr, "BCrelay packet parser regression failed: %s\n",
                        name);
                ++failures;
        }
}

static size_t make_packet(union packet_storage *storage, unsigned int ihl)
{
        struct iphdr *ip;
        struct udphdr *udp;
        size_t header_len = ihl * 4;
        size_t packet_len = header_len + sizeof(*udp);

        memset(storage, 0, sizeof(*storage));
        ip = (struct iphdr *)storage->bytes;
        ip->version = 4;
        ip->ihl = ihl;
        ip->protocol = IPPROTO_UDP;
        ip->ttl = 64;
        ip->tot_len = htons((unsigned short)packet_len);
        ip->id = htons(0x1234);
        ip->saddr = htonl(0xc0a80102);
        ip->daddr = htonl(0xc0a801ff);
        udp = (struct udphdr *)(storage->bytes + header_len);
        udp->source = htons(12345);
        udp->dest = htons(1900);
        udp->len = htons(sizeof(*udp));
        udp->check = htons(0x1234);
        return packet_len;
}

static int parse(union packet_storage *storage, size_t length,
                 struct iphdr **ip, struct udphdr **udp, size_t *packet_len)
{
        *ip = NULL;
        *udp = NULL;
        *packet_len = 999;
        return bcrelay_parse_ipv4_udp_packet(storage->bytes, length,
                                             ip, udp, packet_len);
}

int main(void)
{
        union packet_storage storage;
        struct iphdr *ip;
        struct udphdr *udp;
        size_t packet_len;
        size_t length;

        check(bcrelay_send_error_is_transient(EINTR),
              "interrupted nonblocking send is transient");
        check(bcrelay_send_error_is_transient(ENETDOWN),
              "network-down send error is transient");
        check(bcrelay_send_error_is_transient(ENXIO),
              "missing-interface send error is transient");
        check(bcrelay_send_error_is_transient(ENOBUFS),
              "send buffer exhaustion is transient");
        check(bcrelay_send_error_is_transient(EAGAIN),
              "nonblocking send queue exhaustion is transient");
        check(bcrelay_send_error_is_transient(EWOULDBLOCK),
              "would-block send error is transient");
        check(!bcrelay_send_error_is_transient(EINVAL),
              "invalid send arguments remain fatal");
        check(!bcrelay_send_error_is_transient(EPIPE),
              "unexpected send errors remain fatal");

        check(bcrelay_send_succeeded(28, 28),
              "complete datagram send accepted");
        check(!bcrelay_send_succeeded(-1, 28),
              "failed datagram send rejected");
        check(!bcrelay_send_succeeded(27, 28),
              "short datagram send rejected");
        check(!bcrelay_send_succeeded(0, 28),
              "zero-byte datagram send rejected");
        check(!bcrelay_send_succeeded(29, 28),
              "oversized datagram send result rejected");
        check(!bcrelay_send_succeeded(0, 0),
              "empty packet length rejected");

        length = make_packet(&storage, 5);
        check(parse(&storage, length, &ip, &udp, &packet_len) == 1,
              "valid IPv4 UDP packet accepted");
        check(ip == (struct iphdr *)storage.bytes, "IPv4 header pointer");
        check(udp == (struct udphdr *)(storage.bytes + 20),
              "UDP header follows IPv4 header");
        check(packet_len == 28, "declared packet length returned");

        /* IP options move the UDP header; never use a fixed struct overlay. */
        length = make_packet(&storage, 6);
        check(parse(&storage, length, &ip, &udp, &packet_len) == 1,
              "valid IPv4 packet with options accepted");
        check(udp == (struct udphdr *)(storage.bytes + 24),
              "UDP pointer respects IPv4 IHL");

        /* Ethernet minimum-frame padding is not part of the IP datagram. */
        length = make_packet(&storage, 5);
        check(parse(&storage, 60, &ip, &udp, &packet_len) == 1,
              "valid packet with trailing frame padding accepted");
        check(packet_len == length, "frame padding excluded from relay length");

        make_packet(&storage, 5);
        check(parse(&storage, 0, &ip, &udp, &packet_len) == 0,
              "empty read rejected");
        check(parse(&storage, sizeof(struct iphdr) - 1,
                    &ip, &udp, &packet_len) == 0,
              "short IPv4 header rejected");

        make_packet(&storage, 5);
        ip = (struct iphdr *)storage.bytes;
        ip->version = 6;
        check(parse(&storage, 28, &ip, &udp, &packet_len) == 0,
              "non-IPv4 packet rejected");

        make_packet(&storage, 5);
        ip = (struct iphdr *)storage.bytes;
        ip->ihl = 4;
        check(parse(&storage, 28, &ip, &udp, &packet_len) == 0,
              "IPv4 IHL below five rejected");

        make_packet(&storage, 5);
        ip = (struct iphdr *)storage.bytes;
        ip->ihl = 15;
        check(parse(&storage, 28, &ip, &udp, &packet_len) == 0,
              "truncated IPv4 options rejected");

        make_packet(&storage, 5);
        ip = (struct iphdr *)storage.bytes;
        ip->tot_len = htons(20);
        check(parse(&storage, 28, &ip, &udp, &packet_len) == 0,
              "IPv4 length shorter than UDP header rejected");

        make_packet(&storage, 5);
        ip = (struct iphdr *)storage.bytes;
        ip->tot_len = htons(100);
        check(parse(&storage, 28, &ip, &udp, &packet_len) == 0,
              "declared IPv4 length beyond captured bytes rejected");

        make_packet(&storage, 5);
        ip = (struct iphdr *)storage.bytes;
        ip->frag_off = htons(IP_MF);
        check(parse(&storage, 28, &ip, &udp, &packet_len) == 0,
              "fragment with more-fragments flag rejected");

        make_packet(&storage, 5);
        ip = (struct iphdr *)storage.bytes;
        ip->frag_off = htons(1);
        check(parse(&storage, 28, &ip, &udp, &packet_len) == 0,
              "non-initial fragment rejected");

        make_packet(&storage, 5);
        udp = (struct udphdr *)(storage.bytes + 20);
        udp->len = htons(7);
        check(parse(&storage, 28, &ip, &udp, &packet_len) == 0,
              "undersized UDP header length rejected");

        make_packet(&storage, 5);
        udp = (struct udphdr *)(storage.bytes + 20);
        udp->len = htons(9);
        check(parse(&storage, 28, &ip, &udp, &packet_len) == 0,
              "UDP length inconsistent with IPv4 payload rejected");

        make_packet(&storage, 5);
        ip = (struct iphdr *)storage.bytes;
        ip->protocol = IPPROTO_TCP;
        check(parse(&storage, 28, &ip, &udp, &packet_len) == 0,
              "non-UDP IPv4 packet rejected");

        if (failures != 0)
                return 1;
        puts("BCrelay IPv4 UDP bounds and fragment parser: PASS");
        return 0;
}
'''


def extract_function(source: str, signature: str = SIGNATURE) -> str:
    start = source.find(signature)
    if start < 0:
        raise AssertionError("BCrelay function is missing: " + signature)
    brace = source.find("{", start)
    if brace < 0:
        raise AssertionError("BCrelay IPv4 UDP parser has no body")
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[start:pos + 1]
    raise AssertionError("unterminated BCrelay parser")


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")

    main_start = source.rfind("static void mainloop(int argc, char **argv)")
    if main_start < 0:
        raise AssertionError("BCrelay mainloop is missing")
    mainloop = source[main_start:]
    if "struct iphdr ip_header_alignment;" not in mainloop:
        raise AssertionError("packet storage must be aligned for IPv4 headers")
    if "struct udphdr udp_header_alignment;" not in mainloop:
        raise AssertionError("packet storage must be aligned for UDP headers")
    if "read(cur_ifsnr[i].sock_nr, packet_buf.bytes, sizeof(packet_buf.bytes))" not in mainloop:
        raise AssertionError("packet read must use aligned packet storage")
    if "bcrelay_parse_ipv4_udp_packet(packet_buf.bytes, (size_t)rlen," not in mainloop:
        raise AssertionError("packet parser must consume the aligned read buffer")
    send_call = "nrsent = sendto(cur_ifsnr[j].sock_nr, ip, packet_len,"
    if send_call not in mainloop:
        raise AssertionError("relay must send only the validated IP datagram length")
    send_at = mainloop.index(send_call)
    send_error_at = mainloop.index("if (nrsent < 0)", send_at)
    send_errno_at = mainloop.index("int send_errno = errno;", send_error_at)
    transient_check_at = mainloop.index(
        "bcrelay_send_error_is_transient(send_errno)", send_errno_at
    )
    send_short_at = mainloop.index(
        "if (!bcrelay_send_succeeded((ssize_t)nrsent, packet_len))", send_at
    )
    success_at = mainloop.index("Successfully relayed %d bytes", send_at)
    success_log_at = mainloop.index(
        'logstr_cntr = sprintf(logstr, "%s ", iflistLogRToString(', send_at
    )
    success_marker_at = mainloop.index("relayed_any = 1;", send_at)
    summary_at = mainloop.index(
        'if (vnologging == 0 && relayed_any)', send_at
    )
    if not send_at < send_error_at < send_errno_at < transient_check_at < send_short_at < success_at:
        raise AssertionError("failed or incomplete sends must not reach success output")
    if not success_at < success_log_at < success_marker_at < summary_at:
        raise AssertionError("only complete sends may enter the successful relay log")
    if "continue;" not in mainloop[send_error_at:send_short_at]:
        raise AssertionError("transient send errors must skip success accounting")
    if "continue;" not in mainloop[send_short_at:success_at]:
        raise AssertionError("short sends must skip success accounting")
    if "struct packet *ipp_p" in mainloop or "ipp_p->" in mainloop:
        raise AssertionError("fixed packet overlay must not return")

    function = extract_function(source, SIGNATURE)
    send_error_function = extract_function(source, SEND_ERROR_SIGNATURE)
    send_function = extract_function(source, SEND_SIGNATURE)
    compiler = shutil.which("cc")
    if not compiler:
        raise SystemExit("C compiler is required for the BCrelay parser regression")

    with tempfile.TemporaryDirectory(prefix="bcrelay-ipv4-udp-") as tmp:
        root = Path(tmp)
        harness = root / "bcrelay_packet_parser.c"
        executable = root / "bcrelay_packet_parser"
        harness.write_text(
            PREAMBLE + "\n" + send_error_function + "\n" + send_function + "\n" + function + "\n" + TESTS,
                           encoding="utf-8")
        build = subprocess.run(
            [compiler, "-std=gnu89", "-Wall", "-Wextra", "-Werror",
             "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
             str(harness), "-o", str(executable)],
            text=True, capture_output=True, check=False)
        if build.returncode:
            raise AssertionError(build.stdout + build.stderr)
        run = subprocess.run([str(executable)], text=True,
                             capture_output=True, check=False)
        if run.returncode:
            raise AssertionError(run.stdout + run.stderr)

    print("BCrelay IPv4 UDP bounds and fragment parser: PASS")


if __name__ == "__main__":
    main()
