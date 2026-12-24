#!/usr/bin/env python3
"""Compile and exercise production PCP MAP IPv6 firewall protocol handling."""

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
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <syslog.h>
#include <time.h>
#include "miniupnpd_lease_time_policy.h"

#define ENABLE_UPNPPINHOLE 1
#define PCP_SUCCESS 0
#define PCP_ERR_NOT_AUTHORIZED 2
#define PCP_ERR_NO_RESOURCES 8
#define PCP_ERR_UNSUPP_PROTOCOL 9
#define PCP_ERR_CANNOT_PROVIDE_EXTERNAL 11

typedef struct pcp_info {
    uint8_t protocol;
    uint16_t int_port;
    uint16_t ext_port;
    uint32_t lifetime;
    int pfailure_present;
    int is_fw;
    int result_code;
    char mapped_str[64];
    char desc[64];
} pcp_info_t;

static int CreatePCPMap_NAT(pcp_info_t *info)
{
    (void)info;
    return PCP_ERR_NO_RESOURCES;
}

static int mock_find_result;
static int mock_find_calls;
static char mock_find_description[64];
static int mock_update_result;
static int mock_update_calls;
static int mock_add_result;
static int mock_add_calls;
static int mock_add_uid;
static int mock_protocol;
static unsigned short mock_internal_port;
static unsigned int mock_find_expiry;
static time_t mock_now;
static int mock_time_failure;
static char mock_last_log[512];

void syslog(int priority, const char *format, ...)
{
    va_list arguments;
    (void)priority;
    va_start(arguments, format);
    (void)vsnprintf(mock_last_log, sizeof(mock_last_log), format, arguments);
    va_end(arguments);
}

time_t time(time_t *value)
{
    if (mock_time_failure) {
        errno = EIO;
        return (time_t)-1;
    }
    if (value != NULL)
        *value = mock_now;
    return mock_now;
}

int upnp_find_inboundpinhole(const char *remote_address,
                             unsigned short remote_port,
                             const char *internal_address,
                             unsigned short internal_port,
                             int protocol, char *description,
                             int description_length,
                             unsigned int *lease_time)
{
    assert(remote_address == NULL && remote_port == 0);
    assert(strcmp(internal_address, "2001:db8::10") == 0);
    assert(description != NULL && description_length == 64);
    assert(lease_time != NULL);
    ++mock_find_calls;
    mock_protocol = protocol;
    mock_internal_port = internal_port;
    if (mock_find_result >= 0) {
        (void)snprintf(description, (size_t)description_length, "%s",
                       mock_find_description);
        description[description_length - 1] = '\0';
        *lease_time = mock_find_expiry;
    }
    return mock_find_result;
}

int upnp_update_inboundpinhole(unsigned short uid, unsigned int lease_time)
{
    assert(uid == 7);
    assert(lease_time == 3600);
    ++mock_update_calls;
    return mock_update_result;
}

int upnp_add_inboundpinhole(const char *remote_address,
                            unsigned short remote_port,
                            const char *internal_address,
                            unsigned short internal_port,
                            int protocol, const char *description,
                            unsigned int lease_time, int *uid)
{
    assert(remote_address == NULL && remote_port == 0);
    assert(strcmp(internal_address, "2001:db8::10") == 0);
    assert(description != NULL);
    assert(lease_time == 3600);
    assert(uid != NULL);
    ++mock_add_calls;
    mock_protocol = protocol;
    mock_internal_port = internal_port;
    *uid = mock_add_uid;
    return mock_add_result;
}

static void reset_mocks(void)
{
    mock_find_result = -2;
    mock_find_calls = 0;
    strcpy(mock_find_description, "PCP MAP firewall protocol test");
    mock_update_result = 0;
    mock_update_calls = 0;
    mock_add_result = 7;
    mock_add_calls = 0;
    mock_add_uid = 7;
    mock_protocol = -1;
    mock_internal_port = 0;
    mock_find_expiry = 1300;
    mock_now = 1000;
    mock_time_failure = 0;
    mock_last_log[0] = '\0';
}

static void init_info(pcp_info_t *info, uint8_t protocol,
                      unsigned short internal_port)
{
    memset(info, 0, sizeof(*info));
    info->protocol = protocol;
    info->int_port = internal_port;
    info->lifetime = 3600;
    strcpy(info->mapped_str, "2001:db8::10");
    strcpy(info->desc, "PCP MAP firewall protocol test");
}
"""

C_TESTS = r"""
static void test_unsupported_protocol_is_reported_as_unsupported(void)
{
    pcp_info_t info;
    init_info(&info, 132, 8080); /* SCTP */

    reset_mocks();
    errno = 0;
    assert(CreatePCPMap_FW(&info) == PCP_ERR_UNSUPP_PROTOCOL);
    assert(errno == EPROTONOSUPPORT);
    assert(mock_find_calls == 0);
    assert(mock_update_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_all_protocols_wildcard_is_rejected_before_pinhole_lookup(void)
{
    pcp_info_t info;
    init_info(&info, 0, 0);

    reset_mocks();
    assert(CreatePCPMap_FW(&info) == PCP_ERR_UNSUPP_PROTOCOL);
    assert(mock_find_calls == 0 && mock_add_calls == 0);
}

static void test_tcp_pinhole_creation_is_preserved(void)
{
    pcp_info_t info;
    init_info(&info, IPPROTO_TCP, 8080);

    reset_mocks();
    assert(CreatePCPMap_FW(&info) == PCP_SUCCESS);
    assert(mock_find_calls == 1 && mock_add_calls == 1);
    assert(mock_update_calls == 0);
    assert(mock_protocol == IPPROTO_TCP);
    assert(mock_internal_port == 8080);
    assert(info.ext_port == 8080);
}

static void test_udp_existing_pinhole_refresh_requires_same_nonce(void)
{
    pcp_info_t info;

    init_info(&info, IPPROTO_UDP, 5353);
    reset_mocks();
    mock_find_result = 7;

    assert(CreatePCPMap_FW(&info) == PCP_SUCCESS);
    assert(mock_find_calls == 1 && mock_update_calls == 1);
    assert(mock_add_calls == 0);
    assert(mock_protocol == IPPROTO_UDP);
    assert(mock_internal_port == 5353);
    assert(info.ext_port == 5353);
}

static void test_existing_pinhole_with_different_nonce_is_not_authorized(void)
{
    pcp_info_t info;

    init_info(&info, IPPROTO_TCP, 8080);
    reset_mocks();
    mock_find_result = 7;
    strcpy(mock_find_description, "PCP MAP another-client-nonce");

    assert(CreatePCPMap_FW(&info) == PCP_ERR_NOT_AUTHORIZED);
    assert(mock_find_calls == 1);
    assert(mock_update_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_existing_non_pcp_pinhole_is_not_refreshed(void)
{
    pcp_info_t info;

    init_info(&info, IPPROTO_TCP, 8080);
    reset_mocks();
    mock_find_result = 7;
    strcpy(mock_find_description, "WANIPv6FirewallControl pinhole");

    assert(CreatePCPMap_FW(&info) == PCP_ERR_NOT_AUTHORIZED);
    assert(mock_update_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_pinhole_lookup_error_does_not_create_duplicate(void)
{
    pcp_info_t info;

    init_info(&info, IPPROTO_TCP, 8080);
    reset_mocks();
    mock_find_result = -1;

    assert(CreatePCPMap_FW(&info) == PCP_ERR_NO_RESOURCES);
    assert(mock_find_calls == 1);
    assert(mock_update_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_pinhole_update_failure_does_not_report_success(void)
{
    pcp_info_t info;

    init_info(&info, IPPROTO_TCP, 8080);
    reset_mocks();
    mock_find_result = 7;
    mock_update_result = -2;

    assert(CreatePCPMap_FW(&info) == PCP_ERR_NO_RESOURCES);
    assert(mock_update_calls == 1);
    assert(mock_add_calls == 0);
}

static void test_external_port_is_selected_for_new_and_existing_pinholes(void)
{
    pcp_info_t info;

    init_info(&info, IPPROTO_TCP, 8080);
    info.ext_port = 0;
    reset_mocks();
    mock_find_result = -2;
    assert(CreatePCPMap_FW(&info) == PCP_SUCCESS);
    assert(info.ext_port == 8080);
    assert(mock_add_calls == 1);

    init_info(&info, IPPROTO_TCP, 8080);
    info.ext_port = 0;
    reset_mocks();
    mock_find_result = 7;
    assert(CreatePCPMap_FW(&info) == PCP_SUCCESS);
    assert(info.ext_port == 8080);
    assert(mock_update_calls == 1);
}

static void test_prefer_failure_rejects_unavailable_external_port(void)
{
    pcp_info_t info;

    init_info(&info, IPPROTO_TCP, 8080);
    info.ext_port = 8443;
    info.pfailure_present = 1;
    reset_mocks();

    assert(CreatePCPMap_FW(&info) == PCP_ERR_CANNOT_PROVIDE_EXTERNAL);
    assert(mock_find_calls == 0);
    assert(mock_update_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_without_prefer_failure_returns_internal_port_alternative(void)
{
    pcp_info_t info;

    init_info(&info, IPPROTO_TCP, 8080);
    info.ext_port = 8443;
    reset_mocks();
    mock_find_result = -2;

    assert(CreatePCPMap_FW(&info) == PCP_SUCCESS);
    assert(info.ext_port == 8080);
    assert(mock_add_calls == 1);
}

static void test_wildcard_port_for_supported_protocol_is_rejected(void)
{
    pcp_info_t info;
    init_info(&info, IPPROTO_TCP, 0);

    reset_mocks();
    assert(CreatePCPMap_FW(&info) == PCP_ERR_UNSUPP_PROTOCOL);
    assert(mock_find_calls == 0 && mock_add_calls == 0);
}

#ifdef IPPROTO_UDPLITE
static void test_udplite_pinhole_creation_is_preserved(void)
{
    pcp_info_t info;
    init_info(&info, IPPROTO_UDPLITE, 9000);

    reset_mocks();
    assert(CreatePCPMap_FW(&info) == PCP_SUCCESS);
    assert(mock_find_calls == 1 && mock_add_calls == 1);
    assert(mock_protocol == IPPROTO_UDPLITE);
    assert(mock_internal_port == 9000);
}
static void test_udplite_existing_pinhole_refresh_logs_udp_lite(void)
{
    pcp_info_t info;

    init_info(&info, IPPROTO_UDPLITE, 9000);
    reset_mocks();
    mock_find_result = 7;

    assert(CreatePCPMap_FW(&info) == PCP_SUCCESS);
    assert(mock_find_calls == 1 && mock_update_calls == 1);
    assert(mock_add_calls == 0);
    assert(mock_protocol == IPPROTO_UDPLITE);
    assert(strstr(mock_last_log, "UDP-Lite") != NULL);
}

static void test_udplite_create_summary_logs_udp_lite(void)
{
    pcp_info_t info;

    init_info(&info, IPPROTO_UDPLITE, 9000);
    info.is_fw = 1;
    reset_mocks();
    mock_find_result = 7;

    CreatePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(info.ext_port == 9000);
    assert(strstr(mock_last_log, "UDP-Lite 9000->") != NULL);
}

#endif


static void test_existing_nonce_mismatch_reports_remaining_lifetime(void)
{
    pcp_info_t info;

    init_info(&info, IPPROTO_TCP, 8080);
    reset_mocks();
    mock_find_result = 7;
    mock_find_expiry = 1375;
    mock_now = 1000;
    strcpy(mock_find_description, "IGD2 pinhole");

    assert(CreatePCPMap_FW(&info) == PCP_ERR_NOT_AUTHORIZED);
    assert(info.lifetime == 375);
    assert(mock_find_calls == 1);
    assert(mock_update_calls == 0 && mock_add_calls == 0);
}

static void test_permanent_existing_non_pcp_pinhole_is_static_mapping(void)
{
    pcp_info_t info;

    init_info(&info, IPPROTO_TCP, 8080);
    info.ext_port = 0;
    reset_mocks();
    mock_find_result = 7;
    mock_find_expiry = 0;
    mock_find_description[0] = 0;

    assert(CreatePCPMap_FW(&info) == PCP_SUCCESS);
    assert(info.ext_port == info.int_port);
    assert(info.lifetime == 0xffffffffU);
    assert(mock_find_calls == 1);
    assert(mock_update_calls == 0 && mock_add_calls == 0);
}

static void test_existing_nonce_mismatch_clock_failure_fails_closed(void)
{
    pcp_info_t info;

    init_info(&info, IPPROTO_TCP, 8080);
    reset_mocks();
    mock_find_result = 7;
    mock_find_expiry = 1375;
    mock_now = 1000;
    mock_time_failure = 1;
    strcpy(mock_find_description, "IGD2 pinhole");
    errno = 0;

    assert(CreatePCPMap_FW(&info) == PCP_ERR_NO_RESOURCES);
    assert(errno == EIO);
    assert(mock_find_calls == 1);
    assert(mock_update_calls == 0 && mock_add_calls == 0);
}


static void test_permanent_existing_pcp_pinhole_retains_nonce_ownership(void)
{
    pcp_info_t info;

    init_info(&info, IPPROTO_TCP, 8080);
    reset_mocks();
    mock_find_result = 7;
    mock_find_expiry = 0;
    strcpy(mock_find_description, "PCP MAP 000000010000000200000003");

    assert(CreatePCPMap_FW(&info) == PCP_ERR_NOT_AUTHORIZED);
    assert(info.lifetime == 0xffffffffU);
    assert(mock_find_calls == 1);
    assert(mock_update_calls == 0 && mock_add_calls == 0);
}

int main(void)
{
    test_unsupported_protocol_is_reported_as_unsupported();
    test_all_protocols_wildcard_is_rejected_before_pinhole_lookup();
    test_tcp_pinhole_creation_is_preserved();
    test_udp_existing_pinhole_refresh_requires_same_nonce();
    test_existing_pinhole_with_different_nonce_is_not_authorized();
    test_existing_nonce_mismatch_reports_remaining_lifetime();
    test_permanent_existing_non_pcp_pinhole_is_static_mapping();
    test_permanent_existing_pcp_pinhole_retains_nonce_ownership();
    test_existing_nonce_mismatch_clock_failure_fails_closed();
    test_existing_non_pcp_pinhole_is_not_refreshed();
    test_pinhole_lookup_error_does_not_create_duplicate();
    test_pinhole_update_failure_does_not_report_success();
    test_external_port_is_selected_for_new_and_existing_pinholes();
    test_prefer_failure_rejects_unavailable_external_port();
    test_without_prefer_failure_returns_internal_port_alternative();
    test_wildcard_port_for_supported_protocol_is_rejected();
#ifdef IPPROTO_UDPLITE
    test_udplite_pinhole_creation_is_preserved();
    test_udplite_existing_pinhole_refresh_logs_udp_lite();
    test_udplite_create_summary_logs_udp_lite();
#endif
    puts("MiniUPnP production PCP MAP IPv6 firewall protocol integration: PASS");
    return 0;
}
"""


def main() -> None:
    protocol_name = extract_function("static const char *\\npcp_map_protocol_name(")
    production = extract_function("static int CreatePCPMap_FW(")
    create_map = extract_function("static void CreatePCPMap(")
    delete_map = extract_function("static void DeletePCPMap(")
    delete_compact = " ".join(delete_map.split())
    assert delete_compact.count("pcp_map_protocol_name(pcp_msg_info->protocol)") == 3
    assert "pcp_map_protocol_name(proto2)" in delete_compact
    assert "(pcp_msg_info->protocol == IPPROTO_TCP)" not in delete_compact
    assert "proto2==IPPROTO_TCP" not in delete_compact
    with tempfile.TemporaryDirectory(prefix="miniupnpd-pcp-map-fw-") as directory:
        temp = Path(directory)
        c_file = temp / "pcp_map_firewall_integration.c"
        executable = temp / "pcp_map_firewall_integration"
        c_file.write_text(C_PRELUDE + "\n" + protocol_name + "\n" + production + "\n" + create_map + "\n" + C_TESTS)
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
