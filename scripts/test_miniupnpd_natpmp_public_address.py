#!/usr/bin/env python3
"""Compile and exercise the production NAT-PMP public-address response helper."""

from __future__ import annotations

import os
from pathlib import Path
import shlex
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/natpmp.c").read_text()


def extract_function() -> str:
    signature = "static void FillPublicAddressResponse("
    start = SOURCE.find(signature)
    end_marker = "\n}\n\n/*\n * Receives NATPMP and PCP packets"
    end = SOURCE.find(end_marker, start)
    if start < 0 or end < 0:
        raise RuntimeError("could not isolate production FillPublicAddressResponse()")
    return SOURCE[start:end + 2]


C_PRELUDE = r"""
#include <arpa/inet.h>
#include <assert.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <syslog.h>

#define UNUSED(value) ((void)(value))

static const char *use_ext_ip_addr;
static const char *ext_if_name;
static int lookup_result;
static int lookup_leave_address_unchanged;
static unsigned int lookup_calls;
static struct in_addr detected_address;

static int getifaddr(const char *ifname, char *buf, int len,
                     struct in_addr *addr, struct in_addr *mask)
{
    (void)buf;
    (void)len;
    (void)mask;
    ++lookup_calls;
    if (ifname == NULL || strcmp(ifname, "ppp0") != 0)
        return -1;
    if (lookup_result != 0)
        return lookup_result;
    if (addr != NULL && !lookup_leave_address_unchanged)
        *addr = detected_address;
    return 0;
}

"""


C_TESTS = r"""
static unsigned char response[12];

static void reset_response(void)
{
    memset(response, 0xa5, sizeof(response));
    response[3] = 0;
}

static void expect_zero_external_address(void)
{
    static const unsigned char zero[4] = { 0, 0, 0, 0 };
    assert(memcmp(response + 8, zero, sizeof(zero)) == 0);
}

static void test_valid_configured_ipv4_address(void)
{
    struct in_addr expected;

    assert(inet_pton(AF_INET, "198.51.100.10", &expected) == 1);
    use_ext_ip_addr = "198.51.100.10";
    ext_if_name = NULL;
    lookup_calls = 0;
    reset_response();

    FillPublicAddressResponse(response, 0);

    assert(response[3] == 0);
    assert(memcmp(response + 8, &expected, sizeof(expected)) == 0);
    assert(lookup_calls == 0);
}

static void test_invalid_or_wrong_family_override_fails_closed(void)
{
    static const char *invalid_values[] = {
        "2001:db8::1", "not-an-ip", "0.0.0.0"
    };
    unsigned int i;

    ext_if_name = "ppp0";
    lookup_result = 0;
    lookup_calls = 0;
    for (i = 0; i < sizeof(invalid_values) / sizeof(invalid_values[0]); ++i) {
        use_ext_ip_addr = invalid_values[i];
        reset_response();
        FillPublicAddressResponse(response, 0);
        assert(response[3] == 3);
        expect_zero_external_address();
    }
    assert(lookup_calls == 0);
}

static void test_missing_override_falls_back_to_interface_ipv4(void)
{
    struct in_addr expected;

    assert(inet_pton(AF_INET, "203.0.113.7", &detected_address) == 1);
    expected = detected_address;
    use_ext_ip_addr = NULL;
    ext_if_name = "ppp0";
    lookup_result = 0;
    lookup_calls = 0;
    reset_response();

    FillPublicAddressResponse(response, 0);

    assert(response[3] == 0);
    assert(memcmp(response + 8, &expected, sizeof(expected)) == 0);
    assert(lookup_calls == 1);
}

static void test_missing_or_failed_interface_reports_network_failure(void)
{
    use_ext_ip_addr = NULL;
    lookup_calls = 0;
    ext_if_name = NULL;
    reset_response();
    FillPublicAddressResponse(response, 0);
    assert(response[3] == 3);
    expect_zero_external_address();
    assert(lookup_calls == 0);

    ext_if_name = "ppp0";
    lookup_result = -1;
    reset_response();
    FillPublicAddressResponse(response, 0);
    assert(response[3] == 3);
    expect_zero_external_address();
    assert(lookup_calls == 1);
}

static void test_successful_lookup_without_ipv4_output_fails_closed(void)
{
    use_ext_ip_addr = NULL;
    ext_if_name = "ppp0";
    lookup_result = 0;
    lookup_leave_address_unchanged = 1;
    lookup_calls = 0;
    reset_response();

    FillPublicAddressResponse(response, 0);

    assert(response[3] == 3);
    expect_zero_external_address();
    assert(lookup_calls == 1);
    lookup_leave_address_unchanged = 0;
}

static void test_zero_interface_address_reports_network_failure(void)
{
    memset(&detected_address, 0, sizeof(detected_address));
    use_ext_ip_addr = NULL;
    ext_if_name = "ppp0";
    lookup_result = 0;
    lookup_calls = 0;
    reset_response();

    FillPublicAddressResponse(response, 0);

    assert(response[3] == 3);
    expect_zero_external_address();
    assert(lookup_calls == 1);
}

int main(void)
{
    test_valid_configured_ipv4_address();
    test_invalid_or_wrong_family_override_fails_closed();
    test_missing_override_falls_back_to_interface_ipv4();
    test_missing_or_failed_interface_reports_network_failure();
    test_successful_lookup_without_ipv4_output_fails_closed();
    test_zero_interface_address_reports_network_failure();
    puts("MiniUPnP NAT-PMP public-address response regression: PASS");
    return 0;
}
"""


MULTI_EXTERNAL_PRELUDE = r"""
#include <arpa/inet.h>
#include <assert.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <syslog.h>

struct lan_addr_s {
    struct in_addr addr;
    struct in_addr mask;
    struct in_addr ext_ip_addr;
    struct {
        struct lan_addr_s *le_next;
    } list;
};

static struct {
    struct lan_addr_s *lh_first;
} lan_addrs;
""" 


MULTI_EXTERNAL_TESTS = r"""
static unsigned char response[12];

static void set_address(struct in_addr *address, const char *text)
{
    assert(inet_pton(AF_INET, text, address) == 1);
}

static void test_matching_lan_subnet_returns_its_external_address(void)
{
    struct lan_addr_s first;
    struct in_addr sender;
    struct in_addr expected;

    memset(&first, 0, sizeof(first));
    set_address(&first.addr, "192.0.2.1");
    set_address(&first.mask, "255.255.255.0");
    set_address(&first.ext_ip_addr, "198.51.100.11");
    set_address(&sender, "192.0.2.77");
    expected = first.ext_ip_addr;
    first.list.le_next = NULL;
    lan_addrs.lh_first = &first;
    memset(response, 0, sizeof(response));

    FillPublicAddressResponse(response, sender.s_addr);

    assert(response[3] == 0);
    assert(memcmp(response + 8, &expected, sizeof(expected)) == 0);
}

static void test_matching_lan_subnet_without_external_address_reports_network_failure(void)
{
    struct lan_addr_s first;
    struct in_addr sender;
    static const unsigned char zero[4] = { 0, 0, 0, 0 };

    memset(&first, 0, sizeof(first));
    set_address(&first.addr, "192.0.2.1");
    set_address(&first.mask, "255.255.255.0");
    set_address(&sender, "192.0.2.77");
    first.list.le_next = NULL;
    lan_addrs.lh_first = &first;
    memset(response, 0xa5, sizeof(response));

    FillPublicAddressResponse(response, sender.s_addr);

    assert(response[3] == 3);
    assert(memcmp(response + 8, zero, sizeof(zero)) == 0);
}

static void test_successful_response_clears_previous_lan_failure(void)
{
    struct lan_addr_s first;
    struct in_addr sender;
    struct in_addr expected;

    memset(&first, 0, sizeof(first));
    set_address(&first.addr, "192.0.2.1");
    set_address(&first.mask, "255.255.255.0");
    set_address(&sender, "192.0.2.77");
    first.list.le_next = NULL;
    lan_addrs.lh_first = &first;
    memset(response, 0, sizeof(response));

    /* First LAN has no external address, so its notification reports failure. */
    FillPublicAddressResponse(response, sender.s_addr);
    assert(response[3] == 3);

    /* The next LAN now has a valid address; reusing the packet must clear status. */
    set_address(&first.ext_ip_addr, "198.51.100.22");
    expected = first.ext_ip_addr;
    FillPublicAddressResponse(response, sender.s_addr);
    assert(response[3] == 0);
    assert(memcmp(response + 8, &expected, sizeof(expected)) == 0);
}

static void test_unmatched_sender_reports_network_failure(void)
{
    struct lan_addr_s first;
    struct in_addr sender;
    static const unsigned char zero[4] = { 0, 0, 0, 0 };

    memset(&first, 0, sizeof(first));
    set_address(&first.addr, "192.0.2.1");
    set_address(&first.mask, "255.255.255.0");
    set_address(&first.ext_ip_addr, "198.51.100.11");
    set_address(&sender, "192.0.3.77");
    first.list.le_next = NULL;
    lan_addrs.lh_first = &first;
    memset(response, 0xa5, sizeof(response));

    FillPublicAddressResponse(response, sender.s_addr);

    assert(response[3] == 3);
    assert(memcmp(response + 8, zero, sizeof(zero)) == 0);
}

static void test_empty_lan_table_reports_network_failure(void)
{
    struct in_addr sender;
    static const unsigned char zero[4] = { 0, 0, 0, 0 };

    set_address(&sender, "192.0.3.77");
    lan_addrs.lh_first = NULL;
    memset(response, 0xa5, sizeof(response));

    FillPublicAddressResponse(response, sender.s_addr);

    assert(response[3] == 3);
    assert(memcmp(response + 8, zero, sizeof(zero)) == 0);
}

int main(void)
{
    test_matching_lan_subnet_returns_its_external_address();
    test_matching_lan_subnet_without_external_address_reports_network_failure();
    test_successful_response_clears_previous_lan_failure();
    test_unmatched_sender_reports_network_failure();
    test_empty_lan_table_reports_network_failure();
    puts("MiniUPnP NAT-PMP multi-external address regression: PASS");
    return 0;
}
"""


def main() -> None:
    production = extract_function()
    with tempfile.TemporaryDirectory(prefix="natpmp-public-address-") as directory:
        c_file = Path(directory) / "natpmp_public_address_test.c"
        binary = Path(directory) / "natpmp_public_address_test"
        c_file.write_text(C_PRELUDE + "\n" + production + "\n" + C_TESTS)
        compiler = shlex.split(os.environ.get("CC", "cc"))
        subprocess.run(
            compiler + [
                "-std=gnu89", "-Wall", "-Wextra", "-Werror",
                "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
                str(c_file), "-o", str(binary),
            ],
            check=True,
            cwd=ROOT,
        )
        environment = os.environ.copy()
        environment["ASAN_OPTIONS"] = "detect_leaks=1:abort_on_error=1"
        environment["UBSAN_OPTIONS"] = "halt_on_error=1"
        subprocess.run([str(binary)], check=True, env=environment, cwd=ROOT)

        multi_c_file = Path(directory) / "natpmp_multi_external_address_test.c"
        multi_binary = Path(directory) / "natpmp_multi_external_address_test"
        multi_c_file.write_text(
            MULTI_EXTERNAL_PRELUDE + "\n" + production + "\n" + MULTI_EXTERNAL_TESTS
        )
        subprocess.run(
            compiler + [
                "-DMULTIPLE_EXTERNAL_IP=1", "-std=gnu89", "-Wall", "-Wextra", "-Werror",
                "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
                str(multi_c_file), "-o", str(multi_binary),
            ],
            check=True,
            cwd=ROOT,
        )
        subprocess.run([str(multi_binary)], check=True, env=environment, cwd=ROOT)


if __name__ == "__main__":
    main()
