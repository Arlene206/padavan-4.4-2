#!/usr/bin/env python3
"""Compile and exercise the production UPnP permission-line parser."""

from __future__ import annotations

import os
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/upnppermissions.c").read_text()


def extract_function(source: str, marker: str, declaration: str) -> str:
    start = source.find(marker)
    if start < 0:
        raise RuntimeError(f"missing production parser fragment: {marker}")
    brace = source.find("{", start + len(declaration))
    if brace < 0:
        raise RuntimeError(f"missing body: {marker}")
    depth = 0
    state = "code"
    escaped = False
    index = brace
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
                    return source[start:index + 1]
        index += 1
    raise RuntimeError(f"unterminated function: {marker}")


HELPER_MARKER = "static char *\npermission_skip_space(char *text)"
PARSER_MARKER = "read_permission_line(struct upnpperm *perm, char *line)"
HELPER_START = SOURCE.find(HELPER_MARKER)
PARSER_START = SOURCE.find("int\n" + PARSER_MARKER, HELPER_START)
if HELPER_START < 0 or PARSER_START < 0:
    raise RuntimeError("could not locate production permission parser helpers")
HELPERS = SOURCE[HELPER_START:PARSER_START]
PARSER = extract_function(
    SOURCE,
    "int\n" + PARSER_MARKER,
    "int\n" + PARSER_MARKER,
)


C_PRELUDE = r"""
#include <arpa/inet.h>
#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

enum { UPNPPERM_ALLOW = 1, UPNPPERM_DENY = 2 };
struct upnpperm {
    int type;
    u_short eport_min;
    u_short eport_max;
    struct in_addr address;
    struct in_addr mask;
    u_short iport_min;
    u_short iport_max;
};
"""


C_TESTS = r"""
static void expect_invalid(const char *input)
{
    char line[256];
    struct upnpperm permission;

    assert(strlen(input) < sizeof(line));
    strcpy(line, input);
    memset(&permission, 0xa5, sizeof(permission));
    assert(read_permission_line(&permission, line) == -1);
}

static void test_documented_permission_rules(void)
{
    char allow_range[] = "allow 1024-65535 192.168.3.0/24 1024-65535";
    char allow_host[] = "allow 22 192.168.4.33/32 22";
    char deny_any[] = "deny 0-65535 0.0.0.0/0 0-65535";
    struct upnpperm permission;
    struct in_addr expected;

    assert(read_permission_line(&permission, allow_range) == 0);
    assert(permission.type == UPNPPERM_ALLOW);
    assert(permission.eport_min == 1024 && permission.eport_max == 65535);
    assert(permission.iport_min == 1024 && permission.iport_max == 65535);
    assert(inet_aton("192.168.3.0", &expected) != 0);
    assert(permission.address.s_addr == expected.s_addr);
    assert(inet_aton("255.255.255.0", &expected) != 0);
    assert(permission.mask.s_addr == expected.s_addr);

    assert(read_permission_line(&permission, allow_host) == 0);
    assert(permission.eport_min == 22 && permission.eport_max == 22);
    assert(permission.iport_min == 22 && permission.iport_max == 22);
    assert(inet_aton("255.255.255.255", &expected) != 0);
    assert(permission.mask.s_addr == expected.s_addr);

    assert(read_permission_line(&permission, deny_any) == 0);
    assert(permission.type == UPNPPERM_DENY);
    assert(permission.eport_min == 0 && permission.eport_max == 65535);
    assert(permission.iport_min == 0 && permission.iport_max == 65535);
    assert(permission.mask.s_addr == 0);
}

static void test_dotted_mask_and_whitespace(void)
{
    char line[] = "  allow  80  192.0.2.7/255.255.255.0  8080  ";
    struct upnpperm permission;
    struct in_addr expected;

    assert(read_permission_line(&permission, line) == 0);
    assert(permission.eport_min == 80 && permission.eport_max == 80);
    assert(permission.iport_min == 8080 && permission.iport_max == 8080);
    assert(inet_aton("255.255.255.0", &expected) != 0);
    assert(permission.mask.s_addr == expected.s_addr);
}

static void test_rejects_overflow_and_out_of_range_fields(void)
{
    expect_invalid("allow 65536 192.0.2.1 80");
    expect_invalid("allow 999999999999999999999999999999999999999 192.0.2.1 80");
    expect_invalid("allow 80-999999999999999999999999999999 192.0.2.1 80");
    expect_invalid("allow 80 192.0.2.1/33 80");
    expect_invalid("allow 80 192.0.2.1/999999999999999999999999 80");
    expect_invalid("allow 80 192.0.2.1 999999999999999999999999");
}

static void test_rejects_malformed_ranges_and_tokens(void)
{
    expect_invalid("allow 80- 192.0.2.1 80");
    expect_invalid("allow -80 192.0.2.1 80");
    expect_invalid("allow 80--90 192.0.2.1 80");
    expect_invalid("allow 90-80 192.0.2.1 80");
    expect_invalid("allow 80x 192.0.2.1 80");
    expect_invalid("allow 80 192.0.2.1 80 extra");
    expect_invalid("allow-extra 80 192.0.2.1 80");
    expect_invalid("allow 80 192.0.2.1/ 80");
    expect_invalid("allow 80 999.0.2.1 80");
    expect_invalid("allow 80 192.0.2.1/255.255.255.999 80");
}

static void test_non_ascii_bytes_are_safe_for_ctype(void)
{
    static char action[] = "\377llow 80 192.0.2.1 80";
    static char port[] = "allow \3770 192.0.2.1 80";
    static char address[] = "allow 80 \37792.0.2.1 80";
    static char mask[] = "allow 80 192.0.2.1/255.255.\377.0 80";
    static char iport[] = "allow 80 192.0.2.1 \3770";

    expect_invalid(action);
    expect_invalid(port);
    expect_invalid(address);
    expect_invalid(mask);
    expect_invalid(iport);
}

static void test_rejects_null_arguments_and_trailing_garbage(void)
{
    char line[] = "allow 80 192.0.2.1 80";
    struct upnpperm permission;

    assert(read_permission_line(NULL, line) == -1);
    assert(read_permission_line(&permission, NULL) == -1);
    expect_invalid("allow 80 192.0.2.1 80 # comment");
    expect_invalid("allow 80 192.0.2.1 80\tdeny 1 0.0.0.0/0 1");
}

int main(void)
{
    test_documented_permission_rules();
    test_dotted_mask_and_whitespace();
    test_rejects_overflow_and_out_of_range_fields();
    test_rejects_malformed_ranges_and_tokens();
    test_non_ascii_bytes_are_safe_for_ctype();
    test_rejects_null_arguments_and_trailing_garbage();
    puts("MiniUPnP UPnP permission parser regression: PASS");
    return 0;
}
"""


def main() -> None:
    c_source = C_PRELUDE + "\n" + HELPERS + PARSER + "\n" + C_TESTS
    with tempfile.TemporaryDirectory(prefix="miniupnpd-permission-parser-") as directory:
        source_path = Path(directory) / "permission_parser_test.c"
        binary_path = Path(directory) / "permission_parser_test"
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


if __name__ == "__main__":
    main()
