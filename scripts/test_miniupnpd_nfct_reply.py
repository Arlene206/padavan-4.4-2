#!/usr/bin/env python3
"""Compile and execute both MiniUPnP conntrack reply attribute callbacks."""
from pathlib import Path
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"


def extract_function(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    state = "code"
    quote = ""
    index = opening
    while index < len(source):
        char = source[index]
        nxt = source[index + 1] if index + 1 < len(source) else ""
        if state == "line":
            if char == "\n":
                state = "code"
        elif state == "block":
            if char == "*" and nxt == "/":
                state = "code"
                index += 1
        elif state == "quote":
            if char == "\\":
                index += 1
            elif char == quote:
                state = "code"
        else:
            if char == "/" and nxt == "/":
                state = "line"
                index += 1
            elif char == "/" and nxt == "*":
                state = "block"
                index += 1
            elif char in ('"', "'"):
                quote = char
                state = "quote"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[start:index + 1]
        index += 1
    raise RuntimeError("unterminated function: " + signature)


C_PRELUDE = r'''
#include <arpa/inet.h>
#include <assert.h>
#include <errno.h>
#include <linux/netlink.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MNL_CB_ERROR -1
#define MNL_CB_OK 1

enum nf_conntrack_attr {
    ATTR_REPL_IPV4_DST = 1,
    ATTR_REPL_IPV6_DST = 2,
    ATTR_REPL_PORT_DST = 3
};

struct nf_conntrack {
    int has_ipv4;
    int has_ipv6;
    int has_port;
    uint32_t ipv4;
    struct in6_addr ipv6;
    uint16_t port;
};

struct data_cb_s {
    struct sockaddr_storage *ext;
    sa_family_t family;
    uint8_t found;
};

static struct nf_conntrack mock_record;
static int mock_parse_result;
static int mock_parse_errno;
static int mock_destroy_calls;

struct nf_conntrack *nfct_new(void)
{
    return (struct nf_conntrack *)calloc(1, sizeof(struct nf_conntrack));
}

void nfct_destroy(struct nf_conntrack *ct)
{
    ++mock_destroy_calls;
    free(ct);
}

int nfct_nlmsg_parse(const struct nlmsghdr *nlh, struct nf_conntrack *ct)
{
    (void)nlh;
    if (mock_parse_result < 0) {
        errno = mock_parse_errno;
        return -1;
    }
    *ct = mock_record;
    return 0;
}

const void *nfct_get_attr(const struct nf_conntrack *ct,
                          const enum nf_conntrack_attr attr)
{
    switch (attr) {
    case ATTR_REPL_IPV4_DST:
        if (ct->has_ipv4)
            return &ct->ipv4;
        break;
    case ATTR_REPL_IPV6_DST:
        if (ct->has_ipv6)
            return &ct->ipv6;
        break;
    case ATTR_REPL_PORT_DST:
        if (ct->has_port)
            return &ct->port;
        break;
    default:
        errno = EINVAL;
        return NULL;
    }
    errno = ENODATA;
    return NULL;
}

static void reset_mocks(void)
{
    memset(&mock_record, 0, sizeof(mock_record));
    mock_parse_result = 0;
    mock_parse_errno = 0;
    mock_destroy_calls = 0;
}
'''

C_TESTS = r'''
static void init_output(struct sockaddr_storage *output,
                        struct data_cb_s *data, sa_family_t family)
{
    memset(output, 0x5a, sizeof(*output));
    data->ext = output;
    data->family = family;
    data->found = 0;
}

static void test_valid_ipv4_reply_is_copied(void)
{
    struct sockaddr_storage output;
    struct sockaddr_in *actual = (struct sockaddr_in *)&output;
    struct sockaddr_in expected;
    struct data_cb_s data;
    struct nlmsghdr header;

    memset(&expected, 0, sizeof(expected));
    assert(inet_pton(AF_INET, "198.51.100.27", &expected.sin_addr) == 1);
    expected.sin_port = htons(45678);
    reset_mocks();
    mock_record.has_ipv4 = 1;
    mock_record.ipv4 = expected.sin_addr.s_addr;
    mock_record.has_port = 1;
    mock_record.port = expected.sin_port;
    init_output(&output, &data, AF_INET);

    assert(data_cb(&header, &data) == MNL_CB_OK);
    assert(data.found == 1 && mock_destroy_calls == 1);
    assert(output.ss_family == AF_INET);
    assert(actual->sin_addr.s_addr == expected.sin_addr.s_addr);
    assert(actual->sin_port == expected.sin_port);
}

static void test_missing_ipv4_address_attribute_fails_without_writes(void)
{
    struct sockaddr_storage output;
    struct sockaddr_storage before;
    struct data_cb_s data;
    struct nlmsghdr header;

    reset_mocks();
    mock_record.has_port = 1;
    mock_record.port = htons(45678);
    init_output(&output, &data, AF_INET);
    before = output;
    errno = 0;
    assert(data_cb(&header, &data) == MNL_CB_ERROR);
    assert(errno == ENODATA && data.found == 0);
    assert(mock_destroy_calls == 1);
    assert(memcmp(&output, &before, sizeof(output)) == 0);
}

static void test_missing_ipv4_port_attribute_fails_without_writes(void)
{
    struct sockaddr_storage output;
    struct sockaddr_storage before;
    struct data_cb_s data;
    struct nlmsghdr header;

    reset_mocks();
    mock_record.has_ipv4 = 1;
    assert(inet_pton(AF_INET, "198.51.100.27", &mock_record.ipv4) == 1);
    init_output(&output, &data, AF_INET);
    before = output;
    errno = 0;
    assert(data_cb(&header, &data) == MNL_CB_ERROR);
    assert(errno == ENODATA && data.found == 0);
    assert(mock_destroy_calls == 1);
    assert(memcmp(&output, &before, sizeof(output)) == 0);
}

static void test_valid_ipv6_reply_is_copied(void)
{
    struct sockaddr_storage output;
    struct sockaddr_in6 *actual = (struct sockaddr_in6 *)&output;
    struct in6_addr expected;
    struct data_cb_s data;
    struct nlmsghdr header;

    assert(inet_pton(AF_INET6, "2001:db8::42", &expected) == 1);
    reset_mocks();
    mock_record.has_ipv6 = 1;
    mock_record.ipv6 = expected;
    mock_record.has_port = 1;
    mock_record.port = htons(54321);
    init_output(&output, &data, AF_INET6);

    assert(data_cb(&header, &data) == MNL_CB_OK);
    assert(data.found == 1 && mock_destroy_calls == 1);
    assert(output.ss_family == AF_INET6);
    assert(memcmp(&actual->sin6_addr, &expected, sizeof(expected)) == 0);
    assert(actual->sin6_port == htons(54321));
}

static void test_missing_ipv6_address_attribute_fails_without_writes(void)
{
    struct sockaddr_storage output;
    struct sockaddr_storage before;
    struct data_cb_s data;
    struct nlmsghdr header;

    reset_mocks();
    mock_record.has_port = 1;
    mock_record.port = htons(54321);
    init_output(&output, &data, AF_INET6);
    before = output;
    errno = 0;
    assert(data_cb(&header, &data) == MNL_CB_ERROR);
    assert(errno == ENODATA && data.found == 0);
    assert(mock_destroy_calls == 1);
    assert(memcmp(&output, &before, sizeof(output)) == 0);
}

static void test_missing_ipv6_port_attribute_fails_without_writes(void)
{
    struct sockaddr_storage output;
    struct sockaddr_storage before;
    struct data_cb_s data;
    struct nlmsghdr header;

    reset_mocks();
    mock_record.has_ipv6 = 1;
    assert(inet_pton(AF_INET6, "2001:db8::42", &mock_record.ipv6) == 1);
    init_output(&output, &data, AF_INET6);
    before = output;
    errno = 0;
    assert(data_cb(&header, &data) == MNL_CB_ERROR);
    assert(errno == ENODATA && data.found == 0);
    assert(mock_destroy_calls == 1);
    assert(memcmp(&output, &before, sizeof(output)) == 0);
}

static void test_malformed_reply_preserves_parse_error(void)
{
    struct sockaddr_storage output;
    struct sockaddr_storage before;
    struct data_cb_s data;
    struct nlmsghdr header;

    reset_mocks();
    mock_parse_result = -1;
    mock_parse_errno = ENOBUFS;
    init_output(&output, &data, AF_INET);
    before = output;
    errno = 0;
    assert(data_cb(&header, &data) == MNL_CB_ERROR);
    assert(errno == ENOBUFS && data.found == 0);
    assert(mock_destroy_calls == 1);
    assert(memcmp(&output, &before, sizeof(output)) == 0);
}

static void test_unsupported_family_is_rejected(void)
{
    struct sockaddr_storage output;
    struct sockaddr_storage before;
    struct data_cb_s data;
    struct nlmsghdr header;

    reset_mocks();
    init_output(&output, &data, AF_UNIX);
    before = output;
    errno = 0;
    assert(data_cb(&header, &data) == MNL_CB_ERROR);
    assert(errno == EAFNOSUPPORT && data.found == 0);
    assert(mock_destroy_calls == 1);
    assert(memcmp(&output, &before, sizeof(output)) == 0);
}

int main(void)
{
    test_valid_ipv4_reply_is_copied();
    test_missing_ipv4_address_attribute_fails_without_writes();
    test_missing_ipv4_port_attribute_fails_without_writes();
    test_valid_ipv6_reply_is_copied();
    test_missing_ipv6_address_attribute_fails_without_writes();
    test_missing_ipv6_port_attribute_fails_without_writes();
    test_malformed_reply_preserves_parse_error();
    test_unsupported_family_is_rejected();
    puts("MiniUPnP production conntrack reply attribute callback: PASS");
    return 0;
}
'''


def main() -> None:
    for relative in ("netfilter/nfct_get.c", "netfilter_nft/nfct_get.c"):
        source = (BASE / relative).read_text()
        callback = extract_function(source, "static int data_cb(")
        with tempfile.TemporaryDirectory(prefix="miniupnpd-nfct-reply-") as directory:
            temp = Path(directory)
            c_file = temp / "nfct_reply_callback_test.c"
            executable = temp / "nfct_reply_callback_test"
            c_file.write_text(C_PRELUDE + "\n" + callback + "\n" + C_TESTS)
            subprocess.run([
                "cc", "-std=gnu89", "-Wall", "-Wextra", "-Werror",
                "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
                str(c_file), "-o", str(executable),
            ], check=True, cwd=ROOT)
            environment = os.environ.copy()
            environment["ASAN_OPTIONS"] = "detect_leaks=1:halt_on_error=1"
            environment["UBSAN_OPTIONS"] = "halt_on_error=1:print_stacktrace=1"
            subprocess.run([str(executable)], check=True, cwd=ROOT, env=environment)
        print("validated production source: " + relative)


if __name__ == "__main__":
    main()
