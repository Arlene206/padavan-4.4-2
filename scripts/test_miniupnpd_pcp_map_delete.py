#!/usr/bin/env python3
"""Compile and exercise production PCP MAP deletion result handling."""

from __future__ import annotations

import os
from pathlib import Path
import subprocess
import tempfile

from test_miniupnpd_pcp_peer_endpoint import BASE, extract_function


C_PRELUDE = r"""
#include <assert.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <syslog.h>

#define ENABLE_UPNPPINHOLE 1
#define PCP_SUCCESS 0
#define PCP_ERR_NO_RESOURCES 8
#define PCP_ERR_NOT_AUTHORIZED 2
#define UPNP_REDIRECTION_INFO_BACKEND_ERROR (-4)

typedef struct pcp_info {
    uint16_t int_port;
    uint8_t protocol;
    int is_fw;
    char mapped_str[64];
    char desc[64];
    int result_code;
} pcp_info_t;

static int mock_redirect_result = -1;
static int mock_redirect_errno;
static int mock_redirect_delete_result;
static int mock_redirect_lookup_calls;
static int mock_redirect_delete_calls;
static unsigned short mock_redirect_internal_port = 8080;
static char mock_redirect_desc[64] = "PCP MAP nonce";

static int mock_pinhole_uid = -1;
static int mock_pinhole_info_result;
static int mock_pinhole_delete_result;
static int mock_pinhole_uid_calls;
static int mock_pinhole_info_calls;
static int mock_pinhole_delete_calls;
static unsigned short mock_pinhole_internal_port = 8080;
static char mock_pinhole_desc[64] = "PCP MAP nonce";

int miniupnpd_redirect_query_is_backend_error(int result, int saved_errno)
{
    return result == UPNP_REDIRECTION_INFO_BACKEND_ERROR ||
           saved_errno != 0;
}

int get_redirect_rule_by_index(int index, int flags,
                               unsigned short *external_port,
                               char *internal_address, int internal_address_len,
                               unsigned short *internal_port, int *protocol,
                               char *description, int description_len,
                               char *remote_host, int remote_host_len,
                               unsigned int *timestamp, int arg1, int arg2)
{
    (void)flags;
    (void)remote_host;
    (void)remote_host_len;
    (void)arg1;
    (void)arg2;
    ++mock_redirect_lookup_calls;
    if (index > 0)
        return -1;
    errno = mock_redirect_errno;
    if (mock_redirect_result >= 0) {
        *external_port = 40000;
        snprintf(internal_address, (size_t)internal_address_len, "192.0.2.10");
        *internal_port = mock_redirect_internal_port;
        *protocol = IPPROTO_TCP;
        snprintf(description, (size_t)description_len, "%s", mock_redirect_desc);
        *timestamp = 123;
    }
    return mock_redirect_result;
}

int _upnp_delete_redir(unsigned short external_port, int protocol)
{
    assert(external_port == 40000);
    assert(protocol == IPPROTO_TCP);
    ++mock_redirect_delete_calls;
    return mock_redirect_delete_result;
}

int upnp_get_pinhole_uid_by_index(int index)
{
    ++mock_pinhole_uid_calls;
    if (index > 0)
        return -1;
    return mock_pinhole_uid;
}

int upnp_get_pinhole_info(unsigned short uid,
                          char *remote_address, int remote_address_len,
                          unsigned short *remote_port,
                          char *internal_address, int internal_address_len,
                          unsigned short *internal_port, int *protocol,
                          char *description, int description_len,
                          unsigned int *lease_time, unsigned int *packets)
{
    (void)remote_address;
    (void)remote_address_len;
    (void)remote_port;
    (void)packets;
    assert(uid == 7);
    ++mock_pinhole_info_calls;
    if (mock_pinhole_info_result < 0)
        return mock_pinhole_info_result;
    snprintf(internal_address, (size_t)internal_address_len, "192.0.2.10");
    *internal_port = mock_pinhole_internal_port;
    *protocol = IPPROTO_TCP;
    snprintf(description, (size_t)description_len, "%s", mock_pinhole_desc);
    *lease_time = 123;
    return mock_pinhole_info_result;
}

int upnp_delete_inboundpinhole(unsigned short uid)
{
    assert(uid == 7);
    ++mock_pinhole_delete_calls;
    return mock_pinhole_delete_result;
}

static void reset_mocks(void)
{
    mock_redirect_result = -1;
    mock_redirect_errno = 0;
    mock_redirect_delete_result = 0;
    mock_redirect_lookup_calls = 0;
    mock_redirect_delete_calls = 0;
    mock_redirect_internal_port = 8080;
    strcpy(mock_redirect_desc, "PCP MAP nonce");
    mock_pinhole_uid = -1;
    mock_pinhole_info_result = 0;
    mock_pinhole_delete_result = 0;
    mock_pinhole_uid_calls = 0;
    mock_pinhole_info_calls = 0;
    mock_pinhole_delete_calls = 0;
    mock_pinhole_internal_port = 8080;
    strcpy(mock_pinhole_desc, "PCP MAP nonce");
}

static void init_info(pcp_info_t *info, int is_fw)
{
    memset(info, 0, sizeof(*info));
    info->int_port = 8080;
    info->protocol = IPPROTO_TCP;
    info->is_fw = is_fw;
    strcpy(info->mapped_str, "192.0.2.10");
    strcpy(info->desc, "PCP MAP nonce");
}
"""

C_TESTS = r"""
static void test_nat_missing_mapping_is_success(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 0);
    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_redirect_lookup_calls == 1);
    assert(mock_redirect_delete_calls == 0);
}

static void test_nat_wildcard_delete_missing_mapping_is_success(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 0);
    info.int_port = 0;
    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_redirect_lookup_calls == 1);
    assert(mock_redirect_delete_calls == 0);
}

static void test_nat_wildcard_delete_does_not_match_single_port_mapping(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 0);
    info.int_port = 0;
    mock_redirect_result = 0; /* Ordinary mapping at internal port 8080. */

    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_redirect_lookup_calls == 2);
    assert(mock_redirect_delete_calls == 0);
}

static void test_nat_wildcard_delete_matches_only_wildcard_mapping(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 0);
    info.int_port = 0;
    mock_redirect_result = 0;
    mock_redirect_internal_port = 0;

    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_redirect_lookup_calls == 1);
    assert(mock_redirect_delete_calls == 1);
}

static void test_nat_wildcard_delete_ignores_other_mapping_nonce(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 0);
    info.int_port = 0;
    mock_redirect_result = 0;
    strcpy(mock_redirect_desc, "PCP MAP another-nonce");

    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_redirect_lookup_calls == 2);
    assert(mock_redirect_delete_calls == 0);
}

static void test_nat_backend_error_stays_failure(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 0);
    mock_redirect_result = UPNP_REDIRECTION_INFO_BACKEND_ERROR;
    mock_redirect_errno = EIO;
    DeletePCPMap(&info);
    assert(info.result_code == PCP_ERR_NO_RESOURCES);
    assert(mock_redirect_delete_calls == 0);
}

static void test_nat_wrong_nonce_stays_not_authorized(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 0);
    mock_redirect_result = 0;
    strcpy(mock_redirect_desc, "different nonce");
    DeletePCPMap(&info);
    assert(info.result_code == PCP_ERR_NOT_AUTHORIZED);
    assert(mock_redirect_delete_calls == 0);
}

static void test_nat_delete_failure_stays_failure(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 0);
    mock_redirect_result = 0;
    mock_redirect_delete_result = -1;
    DeletePCPMap(&info);
    assert(info.result_code == PCP_ERR_NO_RESOURCES);
    assert(mock_redirect_delete_calls == 1);
}

static void test_nat_existing_mapping_is_deleted(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 0);
    mock_redirect_result = 0;
    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_redirect_delete_calls == 1);
}

static void test_firewall_missing_mapping_is_success(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 1);
    mock_pinhole_uid = -1;
    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_pinhole_uid_calls == 1);
    assert(mock_pinhole_info_calls == 0);
    assert(mock_pinhole_delete_calls == 0);
}

static void test_firewall_wildcard_delete_missing_mapping_is_success(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 1);
    info.int_port = 0;
    mock_pinhole_uid = -1;
    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_pinhole_delete_calls == 0);
}

static void test_firewall_wildcard_delete_does_not_match_single_port_pinhole(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 1);
    info.int_port = 0;
    mock_pinhole_uid = 7; /* Ordinary pinhole at internal port 8080. */

    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_pinhole_uid_calls == 2);
    assert(mock_pinhole_info_calls == 1);
    assert(mock_pinhole_delete_calls == 0);
}

static void test_firewall_wildcard_delete_matches_only_wildcard_pinhole(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 1);
    info.int_port = 0;
    mock_pinhole_uid = 7;
    mock_pinhole_internal_port = 0;

    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_pinhole_uid_calls == 1);
    assert(mock_pinhole_delete_calls == 1);
}

static void test_firewall_wildcard_delete_ignores_other_pinhole_nonce(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 1);
    info.int_port = 0;
    mock_pinhole_uid = 7;
    strcpy(mock_pinhole_desc, "PCP MAP another-nonce");

    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_pinhole_uid_calls == 2);
    assert(mock_pinhole_info_calls == 1);
    assert(mock_pinhole_delete_calls == 0);
}

static void test_firewall_info_error_stays_failure(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 1);
    mock_pinhole_uid = 7;
    mock_pinhole_info_result = -1;
    errno = EIO;
    DeletePCPMap(&info);
    assert(info.result_code == PCP_ERR_NO_RESOURCES);
    assert(mock_pinhole_delete_calls == 0);
}

static void test_firewall_wrong_nonce_stays_not_authorized(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 1);
    mock_pinhole_uid = 7;
    strcpy(mock_pinhole_desc, "different nonce");
    DeletePCPMap(&info);
    assert(info.result_code == PCP_ERR_NOT_AUTHORIZED);
    assert(mock_pinhole_delete_calls == 0);
}

static void test_firewall_delete_failure_stays_failure(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 1);
    mock_pinhole_uid = 7;
    mock_pinhole_delete_result = -1;
    DeletePCPMap(&info);
    assert(info.result_code == PCP_ERR_NO_RESOURCES);
    assert(mock_pinhole_delete_calls == 1);
}

static void test_firewall_delete_missing_rule_is_success(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 1);
    mock_pinhole_uid = 7;
    mock_pinhole_delete_result = -2;
    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_pinhole_delete_calls == 1);
}

static void test_firewall_existing_mapping_is_deleted(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 1);
    mock_pinhole_uid = 7;
    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_pinhole_delete_calls == 1);
}

int main(void)
{
    test_nat_missing_mapping_is_success();
    test_nat_wildcard_delete_missing_mapping_is_success();
    test_nat_wildcard_delete_does_not_match_single_port_mapping();
    test_nat_wildcard_delete_matches_only_wildcard_mapping();
    test_nat_wildcard_delete_ignores_other_mapping_nonce();
    test_nat_backend_error_stays_failure();
    test_nat_wrong_nonce_stays_not_authorized();
    test_nat_delete_failure_stays_failure();
    test_nat_existing_mapping_is_deleted();
    test_firewall_missing_mapping_is_success();
    test_firewall_wildcard_delete_missing_mapping_is_success();
    test_firewall_wildcard_delete_does_not_match_single_port_pinhole();
    test_firewall_wildcard_delete_matches_only_wildcard_pinhole();
    test_firewall_wildcard_delete_ignores_other_pinhole_nonce();
    test_firewall_info_error_stays_failure();
    test_firewall_wrong_nonce_stays_not_authorized();
    test_firewall_delete_failure_stays_failure();
    test_firewall_delete_missing_rule_is_success();
    test_firewall_existing_mapping_is_deleted();
    puts("MiniUPnP production PCP MAP idempotent deletion integration: PASS");
    return 0;
}
"""


def main() -> None:
    production = extract_function("static void DeletePCPMap(")
    with tempfile.TemporaryDirectory(prefix="miniupnpd-pcp-map-delete-") as directory:
        temp = Path(directory)
        c_file = temp / "pcp_map_delete_integration.c"
        executable = temp / "pcp_map_delete_integration"
        c_file.write_text(C_PRELUDE + "\n" + production + "\n" + C_TESTS)
        command = [
            "cc",
            "-std=gnu89",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-fsanitize=address,undefined",
            "-fno-omit-frame-pointer",
            "-I",
            str(BASE),
            str(c_file),
            "-o",
            str(executable),
        ]
        subprocess.run(command, check=True)
        environment = os.environ.copy()
        environment["ASAN_OPTIONS"] = "detect_leaks=1:halt_on_error=1"
        environment["UBSAN_OPTIONS"] = "halt_on_error=1:print_stacktrace=1"
        subprocess.run([str(executable)], check=True, env=environment)


if __name__ == "__main__":
    main()
