#!/usr/bin/env python3
"""Compile and exercise production PCP option and ANNOUNCE request paths."""

from __future__ import annotations

import os
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
PCP_DIR = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
PCP_SOURCE = PCP_DIR / "pcpserver.c"


def extract_function(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    state = "code"
    quote = ""
    escaped = False
    index = opening
    while index < len(source):
        char = source[index]
        next_char = source[index + 1] if index + 1 < len(source) else ""
        if state == "line_comment":
            if char == "\n":
                state = "code"
        elif state == "block_comment":
            if char == "*" and next_char == "/":
                state = "code"
                index += 1
        elif state == "string":
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == quote:
                state = "code"
        else:
            if char == "/" and next_char == "/":
                state = "line_comment"
                index += 1
            elif char == "/" and next_char == "*":
                state = "block_comment"
                index += 1
            elif char in ("'", '"'):
                state = "string"
                quote = char
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[start:index + 1]
        index += 1
    raise ValueError(f"unterminated C function: {signature}")


C_PRELUDE = r"""
#include <assert.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <syslog.h>

#include "pcp_msg_struct.h"
#include "pcp_packet_policy.h"

#define READNU16(p) ((uint16_t)((((const unsigned char *)(p))[0] << 8) | \
                                ((const unsigned char *)(p))[1]))

typedef struct pcp_info {
    uint8_t opcode;
    int result_code;
    uint32_t lifetime;
    const struct in6_addr *int_ip;
    struct in6_addr sender_ip;
    struct in6_addr *thirdp_ip;
    struct in6_addr *mapped_ip;
    int pfailure_present;
} pcp_info_t;
"""


def main() -> None:
    source = PCP_SOURCE.read_text()
    parser = extract_function(source, "static int parsePCPOption(")
    options = extract_function(source, "static void parsePCPOptions(")
    announce = extract_function(source, "static int processPCPAnnounce(")
    response_length = extract_function(source, "static int miniupnpd_pcp_response_length(")
    validation = extract_function(source, "static int ValidatePCPMsg(")
    assert "len = miniupnpd_pcp_response_length(len, &pcp_msg_info);" in source
    validation_compact = " ".join(validation.split())
    assert ("miniupnpd_pcp_prefer_failure_invalid(pcp_msg_info->lifetime, "
            "pcp_msg_info->ext_port)") in validation_compact
    assert "pcp_msg_info->result_code = PCP_ERR_MALFORMED_OPTION;" in validation_compact
    harness = C_PRELUDE + "\n" + parser + "\n" + options + "\n" + announce + "\n" + response_length + r"""

static void initialize_filter(uint8_t *option)
{
    memset(option, 0, PCP_FILTER_OPTION_SIZE);
    option[0] = PCP_OPTION_FILTER;
    option[2] = 0;
    option[3] = PCP_FILTER_OPTION_SIZE - PCP_OPTION_HDR_SIZE;
}

static void test_announce_success_response_omits_ignored_options(void)
{
    pcp_info_t info = {0};

    info.opcode = PCP_OPCODE_ANNOUNCE;
    info.result_code = PCP_SUCCESS;
    assert(miniupnpd_pcp_response_length(28, &info) ==
           PCP_COMMON_RESPONSE_SIZE);
}

static void test_announce_error_response_preserves_request_options(void)
{
    pcp_info_t info = {0};

    info.opcode = PCP_OPCODE_ANNOUNCE;
    info.result_code = PCP_ERR_UNSUPP_OPTION;
    assert(miniupnpd_pcp_response_length(28, &info) == 28);
}

static void test_non_announce_response_length_is_unchanged(void)
{
    pcp_info_t info = {0};

    info.opcode = PCP_OPCODE_MAP;
    info.result_code = PCP_SUCCESS;
    assert(miniupnpd_pcp_response_length(28, &info) == 28);
    assert(miniupnpd_pcp_response_length(20, &info) ==
           PCP_COMMON_RESPONSE_SIZE);
    assert(miniupnpd_pcp_response_length(25, &info) == 28);
}

static void test_announce_accepts_matching_client_address_and_ignores_lifetime(void)
{
    struct in6_addr client = IN6ADDR_ANY_INIT;
    pcp_info_t info = {0};

    client.s6_addr[0] = 0x20;
    client.s6_addr[15] = 0x42;
    info.int_ip = &client;
    info.sender_ip = client;
    info.lifetime = 3600; /* ANNOUNCE lifetime is ignored on reception. */

    assert(processPCPAnnounce(NULL, 0, &info) == 1);
    assert(info.result_code == PCP_SUCCESS);
}

static void test_announce_rejects_client_address_mismatch(void)
{
    struct in6_addr client = IN6ADDR_ANY_INIT;
    pcp_info_t info = {0};

    client.s6_addr[15] = 1;
    info.int_ip = &client;
    info.sender_ip.s6_addr[15] = 2;

    assert(processPCPAnnounce(NULL, 0, &info) == 0);
    assert(info.result_code == PCP_ERR_ADDRESS_MISMATCH);
}

static void test_announce_processes_future_optional_options(void)
{
    uint8_t options[PCP_OPTION_HDR_SIZE] = { 0x80, 0, 0, 0 };
    struct in6_addr client = IN6ADDR_ANY_INIT;
    pcp_info_t info = {0};

    client.s6_addr[15] = 7;
    info.int_ip = &client;
    info.sender_ip = client;

    assert(processPCPAnnounce(options, sizeof(options), &info) == 1);
    assert(info.result_code == PCP_SUCCESS);
}

static void test_announce_rejects_unknown_mandatory_options(void)
{
    uint8_t options[PCP_OPTION_HDR_SIZE] = { 0x7f, 0, 0, 0 };
    struct in6_addr client = IN6ADDR_ANY_INIT;
    pcp_info_t info = {0};

    client.s6_addr[15] = 9;
    info.int_ip = &client;
    info.sender_ip = client;

    assert(processPCPAnnounce(options, sizeof(options), &info) == 0);
    assert(info.result_code == PCP_ERR_UNSUPP_OPTION);
}

static void test_third_party_is_invalid_for_announce(void)
{
    uint8_t options[PCP_3RD_PARTY_OPTION_SIZE] = {0};
    struct in6_addr client = IN6ADDR_ANY_INIT;
    pcp_info_t info = {0};

    options[0] = PCP_OPTION_3RD_PARTY;
    options[3] = PCP_3RD_PARTY_OPTION_SIZE - PCP_OPTION_HDR_SIZE;
    client.s6_addr[15] = 11;
    info.int_ip = &client;
    info.sender_ip = client;
    info.opcode = PCP_OPCODE_ANNOUNCE;

    assert(processPCPAnnounce(options, sizeof(options), &info) == 0);
    assert(info.result_code == PCP_ERR_MALFORMED_OPTION);
    assert(info.thirdp_ip == NULL);
}

static void test_valid_map_filter_is_rejected_as_unsupported(void)
{
    uint8_t option[PCP_FILTER_OPTION_SIZE];
    pcp_info_t info = {0};

    initialize_filter(option);
    info.opcode = PCP_OPCODE_MAP;
    info.lifetime = 120;
    assert(parsePCPOption(option, sizeof(option), &info) == 0);
    assert(info.result_code == PCP_ERR_UNSUPP_OPTION);
    assert(info.thirdp_ip == NULL);
    assert(info.mapped_ip == NULL);
    assert(info.pfailure_present == 0);
}

static void test_filter_rejection_stops_later_option_processing(void)
{
    uint8_t options[PCP_FILTER_OPTION_SIZE + PCP_3RD_PARTY_OPTION_SIZE];
    pcp_info_t info = {0};

    initialize_filter(options);
    options[PCP_FILTER_OPTION_SIZE] = PCP_OPTION_3RD_PARTY;
    options[PCP_FILTER_OPTION_SIZE + 2] = 0;
    options[PCP_FILTER_OPTION_SIZE + 3] =
        PCP_3RD_PARTY_OPTION_SIZE - PCP_OPTION_HDR_SIZE;
    info.opcode = PCP_OPCODE_MAP;
    info.lifetime = 120;

    parsePCPOptions(options, sizeof(options), &info);
    assert(info.result_code == PCP_ERR_UNSUPP_OPTION);
    assert(info.thirdp_ip == NULL);
    assert(info.mapped_ip == NULL);
}

static void test_unknown_mandatory_option_stops_later_option_processing(void)
{
    uint8_t options[PCP_OPTION_HDR_SIZE + PCP_3RD_PARTY_OPTION_SIZE];
    pcp_info_t info = {0};

    memset(options, 0, sizeof(options));
    options[0] = 127; /* Unrecognized mandatory option. */
    options[PCP_OPTION_HDR_SIZE] = PCP_OPTION_3RD_PARTY;
    options[PCP_OPTION_HDR_SIZE + 2] = 0;
    options[PCP_OPTION_HDR_SIZE + 3] =
        PCP_3RD_PARTY_OPTION_SIZE - PCP_OPTION_HDR_SIZE;
    info.opcode = PCP_OPCODE_MAP;

    parsePCPOptions(options, sizeof(options), &info);
    assert(info.result_code == PCP_ERR_UNSUPP_OPTION);
    assert(info.thirdp_ip == NULL);
    assert(info.mapped_ip == NULL);
}

static void test_option_lengths_include_zero_padding(void)
{
    unsigned int total_length = 0;

    assert(miniupnpd_pcp_option_total_length(0, PCP_OPTION_HDR_SIZE,
                                            &total_length) == 0);
    assert(total_length == PCP_OPTION_HDR_SIZE);
    assert(miniupnpd_pcp_option_total_length(1, PCP_OPTION_HDR_SIZE,
                                            &total_length) == 0);
    assert(total_length == 8U);
    assert(miniupnpd_pcp_option_total_length(2, PCP_OPTION_HDR_SIZE,
                                            &total_length) == 0);
    assert(total_length == 8U);
    assert(miniupnpd_pcp_option_total_length(3, PCP_OPTION_HDR_SIZE,
                                            &total_length) == 0);
    assert(total_length == 8U);
    assert(miniupnpd_pcp_option_total_length(4, PCP_OPTION_HDR_SIZE,
                                            &total_length) == 0);
    assert(total_length == 8U);
}

static void test_unknown_optional_option_is_skipped(void)
{
    uint8_t options[PCP_OPTION_HDR_SIZE + 4U + PCP_3RD_PARTY_OPTION_SIZE];
    pcp_info_t info = {0};
    const unsigned int next_option = PCP_OPTION_HDR_SIZE + 4U;

    memset(options, 0, sizeof(options));
    options[0] = 128; /* Unrecognized optional option. */
    options[2] = 0;
    options[3] = 1; /* One semantic data octet and three zero pad octets. */
    options[PCP_OPTION_HDR_SIZE] = 0x5a;
    options[next_option] = PCP_OPTION_3RD_PARTY;
    options[next_option + 2] = 0;
    options[next_option + 3] =
        PCP_3RD_PARTY_OPTION_SIZE - PCP_OPTION_HDR_SIZE;
    info.opcode = PCP_OPCODE_MAP;

    parsePCPOptions(options, sizeof(options), &info);
    assert(info.result_code == PCP_SUCCESS);
    assert(info.thirdp_ip != NULL);
    assert(info.mapped_ip == info.thirdp_ip);
}

static void test_nonzero_option_padding_is_malformed(void)
{
    uint8_t options[PCP_OPTION_HDR_SIZE + 4U + PCP_3RD_PARTY_OPTION_SIZE];
    pcp_info_t info = {0};
    const unsigned int next_option = PCP_OPTION_HDR_SIZE + 4U;

    memset(options, 0, sizeof(options));
    options[0] = 128; /* Unrecognized optional option. */
    options[2] = 0;
    options[3] = 1;
    options[PCP_OPTION_HDR_SIZE] = 0x5a;
    options[PCP_OPTION_HDR_SIZE + 3] = 0x01; /* Padding MUST be zero. */
    options[next_option] = PCP_OPTION_3RD_PARTY;
    options[next_option + 2] = 0;
    options[next_option + 3] =
        PCP_3RD_PARTY_OPTION_SIZE - PCP_OPTION_HDR_SIZE;
    info.opcode = PCP_OPCODE_MAP;

    parsePCPOptions(options, sizeof(options), &info);
    assert(info.result_code == PCP_ERR_MALFORMED_OPTION);
    assert(info.thirdp_ip == NULL);
    assert(info.mapped_ip == NULL);
}

static void test_third_party_semantic_length_excludes_padding(void)
{
    uint8_t option[PCP_3RD_PARTY_OPTION_SIZE];
    pcp_info_t info = {0};

    memset(option, 0, sizeof(option));
    option[0] = PCP_OPTION_3RD_PARTY;
    option[2] = 0;
    option[3] = PCP_3RD_PARTY_OPTION_SIZE - PCP_OPTION_HDR_SIZE - 1;
    /* The padded effective length looks valid, but semantic data is short. */
    info.opcode = PCP_OPCODE_MAP;

    assert(parsePCPOption(option, sizeof(option), &info) == 0);
    assert(info.result_code == PCP_ERR_MALFORMED_OPTION);
    assert(info.thirdp_ip == NULL);
    assert(info.mapped_ip == NULL);
}

static void test_filter_wrong_opcode_is_malformed(void)
{
    uint8_t option[PCP_FILTER_OPTION_SIZE];
    pcp_info_t info = {0};

    initialize_filter(option);
    info.opcode = PCP_OPCODE_PEER;
    info.lifetime = 120;
    assert(parsePCPOption(option, sizeof(option), &info) == 0);
    assert(info.result_code == PCP_ERR_MALFORMED_OPTION);
    assert(info.thirdp_ip == NULL);
}

static void test_filter_bad_length_is_malformed(void)
{
    uint8_t option[PCP_FILTER_OPTION_SIZE];
    pcp_info_t info = {0};

    initialize_filter(option);
    option[3] = 16;
    info.opcode = PCP_OPCODE_MAP;
    assert(parsePCPOption(option, sizeof(option), &info) == 0);
    assert(info.result_code == PCP_ERR_MALFORMED_OPTION);

    info.result_code = PCP_SUCCESS;
    assert(parsePCPOption(option, PCP_FILTER_OPTION_SIZE - 1, &info) == 0);
    assert(info.result_code == PCP_ERR_MALFORMED_OPTION);
    /* A short semantic payload must not become valid by zero-padding. */
    option[3] = PCP_FILTER_OPTION_SIZE - PCP_OPTION_HDR_SIZE - 1;
    info.result_code = PCP_SUCCESS;
    info.lifetime = 120;
    assert(parsePCPOption(option, sizeof(option), &info) == 0);
    assert(info.result_code == PCP_ERR_MALFORMED_OPTION);
}


static void initialize_prefer_failure(uint8_t *option)
{
    memset(option, 0, PCP_PREFER_FAIL_OPTION_SIZE);
    option[0] = PCP_OPTION_PREF_FAIL;
    option[2] = 0;
    option[3] = 0;
}

static void test_map_prefer_failure_is_recorded(void)
{
    uint8_t option[PCP_PREFER_FAIL_OPTION_SIZE];
    pcp_info_t info = {0};

    initialize_prefer_failure(option);
    info.opcode = PCP_OPCODE_MAP;
    assert(parsePCPOption(option, sizeof(option), &info) ==
           PCP_PREFER_FAIL_OPTION_SIZE);
    assert(info.result_code == PCP_SUCCESS);
    assert(info.pfailure_present == 1);
}

static void test_peer_prefer_failure_is_malformed_request_and_stops(void)
{
    uint8_t options[PCP_PREFER_FAIL_OPTION_SIZE + PCP_3RD_PARTY_OPTION_SIZE];
    pcp_info_t info = {0};

    initialize_prefer_failure(options);
    options[PCP_PREFER_FAIL_OPTION_SIZE] = PCP_OPTION_3RD_PARTY;
    options[PCP_PREFER_FAIL_OPTION_SIZE + 2] = 0;
    options[PCP_PREFER_FAIL_OPTION_SIZE + 3] =
        PCP_3RD_PARTY_OPTION_SIZE - PCP_OPTION_HDR_SIZE;
    info.opcode = PCP_OPCODE_PEER;

    parsePCPOptions(options, sizeof(options), &info);
    assert(info.result_code == PCP_ERR_MALFORMED_REQUEST);
    assert(info.pfailure_present == 0);
    assert(info.thirdp_ip == NULL);
    assert(info.mapped_ip == NULL);
}

static void test_duplicate_prefer_failure_is_malformed_option(void)
{
    uint8_t options[PCP_PREFER_FAIL_OPTION_SIZE + PCP_3RD_PARTY_OPTION_SIZE];
    pcp_info_t info = {0};

    initialize_prefer_failure(options);
    options[PCP_PREFER_FAIL_OPTION_SIZE] = PCP_OPTION_3RD_PARTY;
    options[PCP_PREFER_FAIL_OPTION_SIZE + 2] = 0;
    options[PCP_PREFER_FAIL_OPTION_SIZE + 3] =
        PCP_3RD_PARTY_OPTION_SIZE - PCP_OPTION_HDR_SIZE;
    info.opcode = PCP_OPCODE_MAP;
    info.pfailure_present = 1;

    parsePCPOptions(options, sizeof(options), &info);
    assert(info.result_code == PCP_ERR_MALFORMED_OPTION);
    assert(info.pfailure_present == 1);
    assert(info.thirdp_ip == NULL);
    assert(info.mapped_ip == NULL);
}

static void test_prefer_failure_bad_length_is_malformed_option(void)
{
    uint8_t option[PCP_PREFER_FAIL_OPTION_SIZE];
    pcp_info_t info = {0};

    initialize_prefer_failure(option);
    option[3] = 1;
    info.opcode = PCP_OPCODE_MAP;
    assert(parsePCPOption(option, sizeof(option), &info) == 0);
    assert(info.result_code == PCP_ERR_MALFORMED_OPTION);
    assert(info.pfailure_present == 0);
}

static void test_prefer_failure_lifetime_and_external_port_policy(void)
{
    assert(miniupnpd_pcp_prefer_failure_invalid(0, 443) == 1);
    assert(miniupnpd_pcp_prefer_failure_invalid(120, 0) == 1);
    assert(miniupnpd_pcp_prefer_failure_invalid(0, 0) == 1);
    assert(miniupnpd_pcp_prefer_failure_invalid(120, 443) == 0);
    assert(miniupnpd_pcp_prefer_failure_invalid(0xffffffffU, 65535) == 0);
}


static void test_filter_is_malformed_for_map_deletion(void)
{
    uint8_t option[PCP_FILTER_OPTION_SIZE];
    pcp_info_t info = {0};

    initialize_filter(option);
    info.opcode = PCP_OPCODE_MAP;
    info.lifetime = 0;
    assert(parsePCPOption(option, sizeof(option), &info) == 0);
    assert(info.result_code == PCP_ERR_MALFORMED_OPTION);
    assert(info.thirdp_ip == NULL);
    assert(info.mapped_ip == NULL);
}

int main(void)
{
    test_announce_success_response_omits_ignored_options();
    test_announce_error_response_preserves_request_options();
    test_non_announce_response_length_is_unchanged();
    test_announce_accepts_matching_client_address_and_ignores_lifetime();
    test_announce_rejects_client_address_mismatch();
    test_announce_processes_future_optional_options();
    test_announce_rejects_unknown_mandatory_options();
    test_third_party_is_invalid_for_announce();
    test_map_prefer_failure_is_recorded();
    test_peer_prefer_failure_is_malformed_request_and_stops();
    test_duplicate_prefer_failure_is_malformed_option();
    test_prefer_failure_bad_length_is_malformed_option();
    test_prefer_failure_lifetime_and_external_port_policy();
    test_valid_map_filter_is_rejected_as_unsupported();
    test_filter_rejection_stops_later_option_processing();
    test_unknown_mandatory_option_stops_later_option_processing();
    test_option_lengths_include_zero_padding();
    test_unknown_optional_option_is_skipped();
    test_nonzero_option_padding_is_malformed();
    test_third_party_semantic_length_excludes_padding();
    test_filter_wrong_opcode_is_malformed();
    test_filter_is_malformed_for_map_deletion();
    test_filter_bad_length_is_malformed();
    puts("MiniUPnP PCP option and ANNOUNCE regression: PASS");
    return 0;
}
"""
    with tempfile.TemporaryDirectory(prefix="miniupnpd-pcp-filter-") as directory:
        temp = Path(directory)
        c_file = temp / "pcp_filter_option.c"
        executable = temp / "pcp_filter_option"
        c_file.write_text(harness)
        command = [
            os.environ.get("CC", "cc"),
            "-std=gnu89",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-fsanitize=address,undefined",
            "-fno-omit-frame-pointer",
            "-I",
            str(PCP_DIR),
            str(c_file),
            "-o",
            str(executable),
        ]
        subprocess.run(command, check=True, cwd=ROOT)
        environment = os.environ.copy()
        environment["ASAN_OPTIONS"] = "detect_leaks=1:halt_on_error=1"
        environment["UBSAN_OPTIONS"] = "halt_on_error=1:print_stacktrace=1"
        subprocess.run([str(executable)], check=True, cwd=ROOT, env=environment)


if __name__ == "__main__":
    main()
