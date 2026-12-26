#!/usr/bin/env python3
"""Compile and exercise the production MULTIPLE_EXTERNAL_IP LAN parser."""

from __future__ import annotations

import os
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd.c").read_text()


def extract_function() -> str:
    signature = "parselanaddr(struct lan_addr_s * lan_addr, const char * str)"
    marker = SOURCE.find(signature)
    if marker < 0:
        raise RuntimeError("could not find production parselanaddr()")
    start = SOURCE.rfind("static int", 0, marker)
    brace = SOURCE.find("{", marker)
    if start < 0 or brace < 0:
        raise RuntimeError("could not find parselanaddr() body")

    depth = 0
    state = "code"
    escaped = False
    index = brace
    while index < len(SOURCE):
        char = SOURCE[index]
        nxt = SOURCE[index + 1] if index + 1 < len(SOURCE) else ""
        if state == "line":
            if char == "\n":
                state = "code"
        elif state == "block":
            if char == "*" and nxt == "/":
                state = "code"
                index += 1
        elif state in ("string", "char"):
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif (state == "string" and char == '"') or (state == "char" and char == "'"):
                state = "code"
        else:
            if char == "/" and nxt == "/":
                state = "line"
                index += 1
            elif char == "/" and nxt == "*":
                state = "block"
                index += 1
            elif char == '"':
                state = "string"
            elif char == "'":
                state = "char"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return SOURCE[start:index + 1]
        index += 1
    raise RuntimeError("unterminated production parselanaddr()")


C_PRELUDE = r"""
#include <arpa/inet.h>
#include <assert.h>
#include <ctype.h>
#include <net/if.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MULTIPLE_EXTERNAL_IP 1

struct lan_addr_s {
    char ifname[IFNAMSIZ];
    char str[16];
    struct in_addr addr;
    struct in_addr mask;
    char ext_ip_str[16];
    struct in_addr ext_ip_addr;
};

static int getifaddr(const char *ifname, char *buf, int len,
                     struct in_addr *addr, struct in_addr *mask)
{
    (void)ifname;
    (void)buf;
    (void)len;
    (void)addr;
    (void)mask;
    return -1;
}
"""


C_TESTS = r"""
static void test_valid_external_ipv4_is_parsed(void)
{
    struct lan_addr_s lan;
    struct in_addr expected;

    memset(&lan, 0xa5, sizeof(lan));
    assert(inet_aton("198.51.100.9", &expected) != 0);
    assert(parselanaddr(&lan, "192.0.2.1/24 198.51.100.9") == 0);
    assert(strcmp(lan.ext_ip_str, "198.51.100.9") == 0);
    assert(lan.ext_ip_addr.s_addr == expected.s_addr);
    assert(lan.addr.s_addr != 0);
    assert(lan.mask.s_addr != 0);
}

static void test_missing_optional_external_ipv4_remains_empty(void)
{
    struct lan_addr_s lan;

    memset(&lan, 0xa5, sizeof(lan));
    assert(parselanaddr(&lan, "192.0.2.1/24") == 0);
    assert(lan.ext_ip_str[0] == '\0');
    assert(lan.ext_ip_addr.s_addr == INADDR_ANY);
}

static void test_invalid_external_ipv4_is_rejected(void)
{
    struct lan_addr_s lan;

    assert(parselanaddr(&lan, "192.0.2.1/24 not-an-ip") == -1);
}

static void test_oversized_external_ipv4_is_rejected(void)
{
    struct lan_addr_s lan;

    assert(parselanaddr(&lan, "192.0.2.1/24 1234567890123456") == -1);
}

static void test_unexpected_trailing_token_is_rejected(void)
{
    struct lan_addr_s lan;

    assert(parselanaddr(&lan, "192.0.2.1/24 198.51.100.9 extra") == -1);
}

static void test_high_bit_lan_prefix_byte_is_safe_for_ctype(void)
{
    struct lan_addr_s lan;

    assert(parselanaddr(&lan, "\377lan/24 198.51.100.9") == -1);
}

static void test_high_bit_mask_byte_is_safe_for_ctype(void)
{
    struct lan_addr_s lan;

    assert(parselanaddr(&lan, "192.0.2.1/255.255.\377.0 198.51.100.9") == -1);
}

static void test_high_bit_external_byte_is_safe_for_ctype(void)
{
    struct lan_addr_s lan;

    assert(parselanaddr(&lan, "192.0.2.1/24 \377") == -1);
}

int main(void)
{
    test_valid_external_ipv4_is_parsed();
    test_missing_optional_external_ipv4_remains_empty();
    test_invalid_external_ipv4_is_rejected();
    test_oversized_external_ipv4_is_rejected();
    test_unexpected_trailing_token_is_rejected();
    test_high_bit_lan_prefix_byte_is_safe_for_ctype();
    test_high_bit_mask_byte_is_safe_for_ctype();
    test_high_bit_external_byte_is_safe_for_ctype();
    puts("MiniUPnP multi-external LAN address parser regression: PASS");
    return 0;
}
"""


NO_MULTI_C_TESTS = r"""
static void test_valid_cidr_and_dotted_masks_are_preserved(void)
{
    struct lan_addr_s lan;

    assert(parselanaddr(&lan, "192.0.2.1/0") == 0);
    assert(lan.mask.s_addr == htonl(0));
    assert(parselanaddr(&lan, "192.0.2.1/24") == 0);
    assert(lan.mask.s_addr == htonl(0xffffff00u));
    assert(parselanaddr(&lan, "192.0.2.1/32") == 0);
    assert(lan.mask.s_addr == htonl(0xffffffffu));
    assert(parselanaddr(&lan, "192.0.2.1/255.255.255.0") == 0);
    assert(lan.mask.s_addr == htonl(0xffffff00u));
}

static void test_malformed_cidr_prefixes_and_suffixes_are_rejected(void)
{
    struct lan_addr_s lan;
    static const char *invalid[] = {
        "192.0.2.1/",
        "192.0.2.1/abc",
        "192.0.2.1/-1",
        "192.0.2.1/+24",
        "192.0.2.1/24junk",
        "192.0.2.1/24 junk",
        "192.0.2.1 junk",
        "192.0.2.1/33",
        "192.0.2.1/999999999999999999999999999999",
        "192.0.2.1/255.255.255.0junk"
    };
    unsigned int i;

    for (i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
        assert(parselanaddr(&lan, invalid[i]) == -1);
}

int main(void)
{
    test_valid_cidr_and_dotted_masks_are_preserved();
    test_malformed_cidr_prefixes_and_suffixes_are_rejected();
    puts("MiniUPnP legacy LAN mask parser regression: PASS");
    return 0;
}
"""


def main() -> None:
    c_source = C_PRELUDE + "\n" + extract_function() + "\n" + C_TESTS
    with tempfile.TemporaryDirectory(prefix="miniupnpd-lanaddr-") as directory:
        source_path = Path(directory) / "lanaddr_parser_test.c"
        binary_path = Path(directory) / "lanaddr_parser_test"
        source_path.write_text(c_source)
        subprocess.run(
            [
                "cc",
                "-D_DEFAULT_SOURCE",
                "-std=gnu89",
                "-Wall",
                "-Wextra",
                "-Werror",
                "-fsanitize=address,undefined",
                "-fno-omit-frame-pointer",
                str(source_path),
                "-o",
                str(binary_path),
            ],
            cwd=ROOT,
            check=True,
        )
        environment = os.environ.copy()
        environment["ASAN_OPTIONS"] = "detect_leaks=1:abort_on_error=1"
        environment["UBSAN_OPTIONS"] = "halt_on_error=1"
        subprocess.run([str(binary_path)], cwd=ROOT, env=environment, check=True)

        # The legacy non-MULTIPLE_EXTERNAL_IP build has a separate suffix
        # validation path; exercise it using the same extracted production body.
        legacy_c_source = (
            C_PRELUDE.replace("#define MULTIPLE_EXTERNAL_IP 1\n", "")
            + "\n" + extract_function() + "\n" + NO_MULTI_C_TESTS
        )
        legacy_source_path = Path(directory) / "lanaddr_legacy_parser_test.c"
        legacy_binary_path = Path(directory) / "lanaddr_legacy_parser_test"
        legacy_source_path.write_text(legacy_c_source)
        subprocess.run(
            [
                "cc", "-D_DEFAULT_SOURCE", "-std=gnu89", "-Wall", "-Wextra", "-Werror",
                "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
                str(legacy_source_path), "-o", str(legacy_binary_path),
            ],
            cwd=ROOT,
            check=True,
        )
        subprocess.run([str(legacy_binary_path)], cwd=ROOT, env=environment, check=True)


if __name__ == "__main__":
    main()
