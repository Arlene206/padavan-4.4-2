#!/usr/bin/env python3
"""Compile and exercise the production getifaddr() USE_GETIFADDRS branch."""

from __future__ import annotations

import os
from pathlib import Path
import shlex
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/getifaddr.c").read_text()


def extract_function() -> str:
    signature = "int\ngetifaddr("
    start = SOURCE.find(signature)
    end_marker = "\n#ifdef ENABLE_PCP\n\nint getifaddr_in6("
    end = SOURCE.find(end_marker, start)
    if start < 0 or end < 0:
        raise RuntimeError("could not isolate production getifaddr()")
    return SOURCE[start:end]


C_PRELUDE = r"""
#include <arpa/inet.h>
#include <assert.h>
#include <errno.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <syslog.h>

#define getifaddrs test_getifaddrs
#define freeifaddrs test_freeifaddrs

static struct ifaddrs *fake_ifaddrs;
static int fake_getifaddrs_error;
static unsigned int free_calls;

static int test_getifaddrs(struct ifaddrs **ifap)
{
    if (fake_getifaddrs_error) {
        errno = EIO;
        return -1;
    }
    *ifap = fake_ifaddrs;
    return 0;
}

static void test_freeifaddrs(struct ifaddrs *ifap)
{
    assert(ifap == fake_ifaddrs);
    ++free_calls;
}

"""


C_TESTS = r"""
static struct ifaddrs entries[3];
static struct sockaddr_in addresses[3];
static struct sockaddr_in masks[3];
static struct sockaddr_in6 address6;

static void reset_fixture(void)
{
    memset(entries, 0, sizeof(entries));
    memset(addresses, 0, sizeof(addresses));
    memset(masks, 0, sizeof(masks));
    memset(&address6, 0, sizeof(address6));
    fake_ifaddrs = NULL;
    fake_getifaddrs_error = 0;
    free_calls = 0;
}

static void set_ipv4_entry(unsigned int index, const char *name,
                           const char *address, const char *mask)
{
    entries[index].ifa_name = (char *)name;
    addresses[index].sin_family = AF_INET;
    assert(inet_pton(AF_INET, address, &addresses[index].sin_addr) == 1);
    entries[index].ifa_addr = (struct sockaddr *)&addresses[index];
    if (mask != NULL) {
        masks[index].sin_family = AF_INET;
        assert(inet_pton(AF_INET, mask, &masks[index].sin_addr) == 1);
        entries[index].ifa_netmask = (struct sockaddr *)&masks[index];
    }
}

static void test_matching_ipv4_address_populates_all_outputs(void)
{
    struct in_addr address;
    struct in_addr mask;
    char text[INET_ADDRSTRLEN];

    reset_fixture();
    set_ipv4_entry(0, "ppp0", "203.0.113.9", "255.255.255.0");
    fake_ifaddrs = &entries[0];

    assert(getifaddr("ppp0", text, sizeof(text), &address, &mask) == 0);
    assert(strcmp(text, "203.0.113.9") == 0);
    assert(strcmp(inet_ntoa(address), "203.0.113.9") == 0);
    assert(strcmp(inet_ntoa(mask), "255.255.255.0") == 0);
    assert(free_calls == 1);
}

static void test_last_matching_ipv4_address_is_preserved(void)
{
    struct in_addr address;
    struct in_addr mask;
    char text[INET_ADDRSTRLEN];

    reset_fixture();
    set_ipv4_entry(0, "ppp0", "203.0.113.9", "255.255.255.0");
    set_ipv4_entry(1, "ppp0", "203.0.113.10", "255.255.255.128");
    entries[0].ifa_next = &entries[1];
    fake_ifaddrs = &entries[0];

    assert(getifaddr("ppp0", text, sizeof(text), &address, &mask) == 0);
    assert(strcmp(text, "203.0.113.10") == 0);
    assert(strcmp(inet_ntoa(address), "203.0.113.10") == 0);
    assert(strcmp(inet_ntoa(mask), "255.255.255.128") == 0);
}

static void test_missing_ipv4_or_interface_returns_failure(void)
{
    struct in_addr address;
    char text[INET_ADDRSTRLEN];

    reset_fixture();
    entries[0].ifa_name = "ppp0";
    address6.sin6_family = AF_INET6;
    assert(inet_pton(AF_INET6, "2001:db8::9", &address6.sin6_addr) == 1);
    entries[0].ifa_addr = (struct sockaddr *)&address6;
    fake_ifaddrs = &entries[0];

    memset(&address, 0x5a, sizeof(address));
    assert(getifaddr("ppp0", text, sizeof(text), &address, NULL) == -1);
    assert(address.s_addr == 0x5a5a5a5aU);
    assert(free_calls == 1);

    assert(getifaddr("ppp1", text, sizeof(text), NULL, NULL) == -1);
    assert(free_calls == 2);
}

static void test_missing_netmask_and_conversion_failure_return_error(void)
{
    struct in_addr mask;
    char too_small[1];

    reset_fixture();
    set_ipv4_entry(0, "ppp0", "203.0.113.9", NULL);
    fake_ifaddrs = &entries[0];
    memset(&mask, 0x5a, sizeof(mask));
    assert(getifaddr("ppp0", NULL, 0, NULL, &mask) == -1);
    assert(mask.s_addr == 0x5a5a5a5aU);

    entries[0].ifa_netmask = (struct sockaddr *)&masks[0];
    masks[0].sin_family = AF_INET;
    assert(getifaddr("ppp0", too_small, sizeof(too_small), NULL, NULL) == -1);
}

static void test_getifaddrs_failure_propagates(void)
{
    reset_fixture();
    fake_getifaddrs_error = 1;
    assert(getifaddr("ppp0", NULL, 0, NULL, NULL) == -1);
    assert(free_calls == 0);
}

int main(void)
{
    test_matching_ipv4_address_populates_all_outputs();
    test_last_matching_ipv4_address_is_preserved();
    test_missing_ipv4_or_interface_returns_failure();
    test_missing_netmask_and_conversion_failure_return_error();
    test_getifaddrs_failure_propagates();
    puts("MiniUPnP getifaddr IPv4 discovery regression: PASS");
    return 0;
}
"""


def main() -> None:
    production = extract_function()
    with tempfile.TemporaryDirectory(prefix="miniupnpd-getifaddr-") as directory:
        c_file = Path(directory) / "getifaddr_test.c"
        binary = Path(directory) / "getifaddr_test"
        c_file.write_text(C_PRELUDE + "\n" + production + "\n" + C_TESTS)
        compiler = shlex.split(os.environ.get("CC", "cc"))
        subprocess.run(
            compiler + [
                "-DUSE_GETIFADDRS=1", "-std=gnu89", "-Wall", "-Wextra", "-Werror",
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


if __name__ == "__main__":
    main()
