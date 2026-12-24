#!/usr/bin/env python3
"""Compile and exercise the production PCP MAP NAT response-port contract."""

from __future__ import annotations

import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PCP_SOURCE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/pcpserver.c"
REDIRECT_SOURCE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/upnpredirect.c"
REDIRECT_HEADER = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/upnpredirect.h"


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
#include <errno.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <syslog.h>

#define CHECK_PORTINUSE
#include "portinuse.h"
#include "miniupnpd_redirect_query_policy.h"

#define PCP_SUCCESS 0
#define PCP_ERR_NO_RESOURCES 8
#define PCP_ERR_NOT_AUTHORIZED 9
#define PCP_ERR_CANNOT_PROVIDE_EXTERNAL 10
#define PCP_ERR_MALFORMED_REQUEST 11
#define PCP_ERR_UNSUPP_PROTOCOL 12
#define UPNP_REDIRECTION_INFO_CLOCK_ERROR (-2)
#define UPNP_REDIRECTION_INFO_BUFFER_ERROR (-3)
#define UPNP_REDIRECTION_INFO_BACKEND_ERROR (-4)

typedef struct pcp_info {
    const struct in6_addr *mapped_ip;
    uint8_t protocol;
    uint16_t int_port;
    uint16_t ext_port;
    uint32_t lifetime;
    int pfailure_present;
    char mapped_str[64];
    char desc[64];
} pcp_info_t;

static int CreatePCPMap_NAT(pcp_info_t *pcp_msg_info);


static void *upnppermlist;
static int num_upnpperm;
static const char *ext_if_name = "eth0";

static int mock_lookup_mode;
static int mock_lookup_calls;
static int mock_permission_result = 1;
static int mock_mapping_scan_mode;
static int mock_mapping_scan_calls;
static unsigned short mock_mapping_external_port;
static unsigned short mock_mapping_internal_port;
static char mock_mapping_internal_address[64];
static char mock_mapping_protocol[8];
static char mock_mapping_description[64];
static char mock_mapping_remote_host[64];
static int mock_candidate_remote_host_once;
static unsigned int mock_mapping_lifetime;
static unsigned int mock_mapping_expiry;
static unsigned int mock_lookup_expiry;
static int mock_delete_calls;
static int mock_add_calls;
static int mock_added_external_port;
static int mock_add_result;
static int mock_add_call_results[4];
static int mock_add_call_errnos[4];
static int mock_add_call_result_count;
static unsigned int mock_add_timestamps[4];
static unsigned short mock_add_external_ports[4];
static char mock_add_descriptions[4][64];
static unsigned int mock_lease_durations[4];
static int mock_lease_expiry_calls;
static int mock_port_probe_results[4];
static int mock_port_probe_result_count;
static int mock_port_probe_calls;
static unsigned short mock_internal_port;
static char mock_internal_address[64];

static int miniupnpd_lease_expiry_now(uint32_t lifetime,
                                      unsigned int *timestamp)
{
    int call_index = mock_lease_expiry_calls++;

    if (timestamp == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (lifetime == 0) {
        *timestamp = 0;
        return 0;
    }
    if (call_index < 4)
        mock_lease_durations[call_index] = lifetime;
    *timestamp = 100000U + lifetime;
    return 0;
}

int port_in_use(const char *if_name, unsigned external_port,
                int protocol, const char *internal_address,
                unsigned internal_port)
{
    int call_index = mock_port_probe_calls++;

    assert(if_name != NULL);
    assert(external_port != 0);
    assert(protocol == IPPROTO_TCP || protocol == IPPROTO_UDP);
    assert(internal_address != NULL);
    assert(internal_port != 0);
    if (call_index < mock_port_probe_result_count)
        return mock_port_probe_results[call_index];
    return 0;
}

static int check_upnp_rule_against_permissions(
    void *permissions, int count, unsigned short external_port,
    struct in_addr internal_address, unsigned short internal_port)
{
    (void)permissions;
    (void)count;
    (void)external_port;
    (void)internal_address;
    (void)internal_port;
    return mock_permission_result;
}

static int get_redirect_rule(
    const char *ifname, unsigned short external_port, int protocol,
    char *internal_address, size_t internal_address_size,
    unsigned short *internal_port, char *description, int description_length,
    char *remote_host, int remote_host_length,
    unsigned int *timestamp, uint64_t *packets, uint64_t *bytes)
{
    (void)ifname;
    (void)protocol;
    if (remote_host != NULL && remote_host_length > 0)
        (void)snprintf(remote_host, (size_t)remote_host_length, "%s",
                       mock_mapping_remote_host);
    if (timestamp != NULL)
        *timestamp = mock_lookup_expiry;
    (void)packets;
    (void)bytes;
    ++mock_lookup_calls;
    if (mock_candidate_remote_host_once && mock_lookup_calls == 1) {
        if (remote_host != NULL && remote_host_length > 0)
            (void)snprintf(remote_host, (size_t)remote_host_length, "%s",
                           "198.51.100.24");
        return 0;
    }

    if (mock_lookup_mode != 0 && mock_lookup_calls == 1) {
        const char *existing_address =
            mock_lookup_mode == 1 ? "198.51.100.99" : "192.0.2.10";
        size_t length = strlen(existing_address) + 1U;
        assert(length <= internal_address_size);
        memcpy(internal_address, existing_address, length);
        *internal_port = mock_lookup_mode == 1
            ? (unsigned short)65000
            : (unsigned short)8080;
        if (description != NULL && description_length > 0) {
            const char *existing_description =
                mock_lookup_mode == 2
                    ? "PCP MAP response-port regression"
                    : mock_lookup_mode == 3
                        ? "PCP MAP different-nonce"
                        : mock_lookup_mode == 4
                            ? "miniupnpd"
                            : mock_lookup_mode == 6
                                ? "PCP MAP other-permanent-nonce"
                                : "UPnP camera mapping";
            (void)snprintf(description, (size_t)description_length, "%s",
                           existing_description);
        }
        return 0;
    }
    (void)external_port;
    return 1;
}

int upnp_get_redirection_infos_by_index(
    int index, unsigned short *external_port, char *protocol,
    size_t protocol_size, unsigned short *internal_port,
    char *internal_address, int internal_address_length,
    char *description, int description_length,
    char *remote_host, int remote_host_length,
    unsigned int *lease_duration,
    unsigned int *lease_expiry)
{
    size_t address_length;
    int scan_mode = mock_mapping_scan_mode;

    ++mock_mapping_scan_calls;
    if (scan_mode == 6) {
        errno = EIO;
        return UPNP_REDIRECTION_INFO_BACKEND_ERROR;
    }
    if (scan_mode == 0 || index > 0) {
        errno = ENOENT;
        return -1;
    }

    assert(external_port != NULL);
    assert(protocol != NULL && protocol_size >= sizeof("TCP"));
    assert(internal_port != NULL);
    assert(internal_address != NULL && internal_address_length > 0);
    assert(description != NULL && description_length > 0);
    if (remote_host != NULL && remote_host_length > 0)
        (void)snprintf(remote_host, (size_t)remote_host_length, "%s",
                       mock_mapping_remote_host);

    *external_port = mock_mapping_external_port;
    (void)snprintf(protocol, protocol_size, "%s", mock_mapping_protocol);
    *internal_port = mock_mapping_internal_port;
    address_length = strlen(mock_mapping_internal_address) + 1U;
    assert(address_length <= (size_t)internal_address_length);
    memcpy(internal_address, mock_mapping_internal_address, address_length);
    (void)snprintf(description, (size_t)description_length, "%s",
                   mock_mapping_description);
    if (lease_duration != NULL)
        *lease_duration = mock_mapping_lifetime;
    if (lease_expiry != NULL)
        *lease_expiry = mock_mapping_expiry;
    return 0;
}

static int _upnp_delete_redir(unsigned short external_port, int protocol)
{
    (void)external_port;
    (void)protocol;
    ++mock_delete_calls;
    return 0;
}

static int upnp_redirect_internal(
    const char *remote_host, unsigned short external_port,
    const char *internal_address, unsigned short internal_port,
    int protocol, const char *description, unsigned int timestamp)
{
    int call_index = mock_add_calls++;

    assert(remote_host == NULL);
    assert(internal_address != NULL);
    assert(description != NULL);
    assert(call_index < 4);
    (void)protocol;
    mock_add_timestamps[call_index] = timestamp;
    mock_add_external_ports[call_index] = external_port;
    (void)snprintf(mock_add_descriptions[call_index],
                   sizeof(mock_add_descriptions[call_index]), "%s",
                   description);
    mock_added_external_port = external_port;
    mock_internal_port = internal_port;
    (void)snprintf(mock_internal_address, sizeof(mock_internal_address),
                   "%s", internal_address);
    if (call_index < mock_add_call_result_count) {
        if (mock_add_call_errnos[call_index] != 0)
            errno = mock_add_call_errnos[call_index];
        return mock_add_call_results[call_index];
    }
    return mock_add_result;
}

static struct in6_addr mapped_client;

static void reset_mocks(int lookup_mode)
{
    mock_lookup_mode = lookup_mode;
    mock_lookup_calls = 0;
    mock_permission_result = 1;
    mock_mapping_scan_mode = 0;
    mock_mapping_scan_calls = 0;
    mock_mapping_external_port = 50000;
    mock_mapping_internal_port = 8080;
    strcpy(mock_mapping_internal_address, "192.0.2.10");
    strcpy(mock_mapping_protocol, "TCP");
    mock_mapping_description[0] = '\0';
    mock_mapping_remote_host[0] = '\0';
    mock_candidate_remote_host_once = 0;
    mock_mapping_lifetime = 77;
    mock_mapping_expiry = 100077;
    mock_lookup_expiry = 100077;
    mock_delete_calls = 0;
    mock_add_calls = 0;
    memset(mock_add_call_results, 0, sizeof(mock_add_call_results));
    memset(mock_add_call_errnos, 0, sizeof(mock_add_call_errnos));
    memset(mock_add_timestamps, 0, sizeof(mock_add_timestamps));
    memset(mock_add_external_ports, 0, sizeof(mock_add_external_ports));
    memset(mock_add_descriptions, 0, sizeof(mock_add_descriptions));
    mock_add_call_result_count = 0;
    memset(mock_lease_durations, 0, sizeof(mock_lease_durations));
    mock_lease_expiry_calls = 0;
    mock_added_external_port = 0;
    mock_add_result = 0;
    mock_port_probe_result_count = 0;
    mock_port_probe_calls = 0;
    mock_internal_port = 0;
    mock_internal_address[0] = '\0';
}

static void init_info(pcp_info_t *info, unsigned short external_port,
                      int pfailure)
{
    memset(info, 0, sizeof(*info));
    memset(&mapped_client, 0, sizeof(mapped_client));
    mapped_client.s6_addr[10] = 0xff;
    mapped_client.s6_addr[11] = 0xff;
    assert(inet_pton(AF_INET, "192.0.2.10",
                     &mapped_client.s6_addr[12]) == 1);
    info->mapped_ip = &mapped_client;
    info->protocol = IPPROTO_TCP;
    info->int_port = 8080;
    info->ext_port = external_port;
    info->lifetime = 3600;
    info->pfailure_present = pfailure;
    strcpy(info->mapped_str, "192.0.2.10");
    strcpy(info->desc, "PCP MAP response-port regression");
}

#ifdef IPPROTO_UDPLITE
static void test_udplite_is_rejected_before_nat_mutation(void)
{
    pcp_info_t info;

    init_info(&info, 42000, 0);
    info.protocol = IPPROTO_UDPLITE;
    reset_mocks(0);
    errno = 0;

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_UNSUPP_PROTOCOL);
    assert(errno == EPROTONOSUPPORT);
    assert(info.ext_port == 42000);
    assert(mock_mapping_scan_calls == 0);
    assert(mock_lookup_calls == 0);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
    assert(mock_lease_expiry_calls == 0);
    assert(mock_port_probe_calls == 0);
}
#endif

static void test_redirect_remote_host_wildcard_normalization(void)
{
    assert(miniupnpd_redirect_remote_host_is_unrestricted(NULL));
    assert(miniupnpd_redirect_remote_host_is_unrestricted(""));
    assert(miniupnpd_redirect_remote_host_is_unrestricted("0.0.0.0"));
    assert(miniupnpd_redirect_remote_host_is_unrestricted("*"));
    assert(!miniupnpd_redirect_remote_host_is_unrestricted("198.51.100.24"));
}

static void test_nft_zero_address_wildcard_reuses_existing_pcp_tuple(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);
    mock_mapping_scan_mode = 2;
    mock_mapping_external_port = 50000;
    mock_mapping_internal_port = 8080;
    strcpy(mock_mapping_internal_address, "192.0.2.10");
    strcpy(mock_mapping_protocol, "TCP");
    strcpy(mock_mapping_description, "PCP MAP response-port regression");
    /* netfilter_nft represents an unrestricted remote source as 0.0.0.0. */
    strcpy(mock_mapping_remote_host, "0.0.0.0");

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(info.ext_port == 50000);
    assert(mock_mapping_scan_calls == 1);
    assert(mock_lookup_calls == 0);
    assert(mock_delete_calls == 1);
    assert(mock_add_calls == 1);
    assert(mock_added_external_port == 50000);
}

static void test_remote_host_filtered_existing_tuple_is_not_reused(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);
    mock_mapping_scan_mode = 5;
    mock_mapping_external_port = 50000;
    strcpy(mock_mapping_internal_address, "192.0.2.10");
    strcpy(mock_mapping_protocol, "TCP");
    strcpy(mock_mapping_description, "miniupnpd");
    strcpy(mock_mapping_remote_host, "198.51.100.24");

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(info.ext_port == 42000);
    assert(mock_mapping_scan_calls == 2);
    assert(mock_lookup_calls == 1);
    assert(mock_add_calls == 1);
    assert(mock_added_external_port == 42000);
}

static void test_remote_host_filtered_requested_port_is_a_collision(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);
    mock_candidate_remote_host_once = 1;

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(info.ext_port == 42001);
    assert(mock_lookup_calls == 2);
    assert(mock_add_calls == 1);
    assert(mock_added_external_port == 42001);
}

static void test_static_mapping_is_found_by_internal_tuple(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);
    mock_mapping_scan_mode = 1;
    mock_mapping_external_port = 50000;
    strcpy(mock_mapping_description, "miniupnpd");
    mock_mapping_expiry = 0;

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(info.ext_port == 50000);
    assert(info.lifetime == 0xffffffffU);
    assert(mock_mapping_scan_calls == 1);
    assert(mock_lookup_calls == 0);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_static_mapping_with_zero_port_and_pfailure_reuses_mapping(void)
{
    pcp_info_t info;
    init_info(&info, 0, 1);
    reset_mocks(0);
    mock_mapping_scan_mode = 1;
    mock_mapping_external_port = 50000;
    strcpy(mock_mapping_description, "miniupnpd");
    mock_mapping_expiry = 0;

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(info.ext_port == 50000);
    assert(info.lifetime == 0xffffffffU);
    assert(mock_mapping_scan_calls == 1);
    assert(mock_lookup_calls == 0);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_dynamic_mapping_with_zero_port_and_pfailure_refreshes_existing_port(void)
{
    pcp_info_t info;
    init_info(&info, 0, 1);
    reset_mocks(0);
    mock_mapping_scan_mode = 2;
    mock_mapping_external_port = 50000;
    strcpy(mock_mapping_description, "PCP MAP response-port regression");

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(info.ext_port == 50000);
    assert(mock_mapping_scan_calls == 1);
    assert(mock_lookup_calls == 0);
    assert(mock_delete_calls == 1);
    assert(mock_add_calls == 1);
    assert(mock_added_external_port == 50000);
}

static void test_static_mapping_with_pfailure_requires_exact_port(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 1);
    reset_mocks(0);
    mock_mapping_scan_mode = 1;
    mock_mapping_external_port = 50000;
    strcpy(mock_mapping_description, "miniupnpd");
    mock_mapping_expiry = 0;

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_CANNOT_PROVIDE_EXTERNAL);
    assert(info.ext_port == 42000);
    assert(mock_mapping_scan_calls == 1);
    assert(mock_lookup_calls == 0);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_existing_tuple_respects_port_permissions(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);
    mock_mapping_scan_mode = 1;
    mock_mapping_external_port = 50000;
    strcpy(mock_mapping_description, "miniupnpd");
    mock_mapping_expiry = 0;
    mock_permission_result = 0;

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_NOT_AUTHORIZED);
    assert(info.ext_port == 42000);
    assert(info.lifetime == 3600);
    assert(mock_mapping_scan_calls == 1);
    assert(mock_lookup_calls == 0);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_pfailure_existing_tuple_respects_port_permissions(void)
{
    pcp_info_t info;
    init_info(&info, 50000, 1);
    reset_mocks(0);
    mock_mapping_scan_mode = 1;
    mock_mapping_external_port = 50000;
    strcpy(mock_mapping_description, "miniupnpd");
    mock_mapping_expiry = 0;
    mock_permission_result = 0;

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_CANNOT_PROVIDE_EXTERNAL);
    assert(info.ext_port == 50000);
    assert(mock_mapping_scan_calls == 1);
    assert(mock_lookup_calls == 0);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_static_mapping_with_pfailure_accepts_exact_port(void)
{
    pcp_info_t info;
    init_info(&info, 50000, 1);
    reset_mocks(0);
    mock_mapping_scan_mode = 1;
    mock_mapping_external_port = 50000;
    strcpy(mock_mapping_description, "miniupnpd");
    mock_mapping_expiry = 0;

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(info.ext_port == 50000);
    assert(info.lifetime == 0xffffffffU);
    assert(mock_lookup_calls == 0);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_dynamic_mapping_nonce_mismatch_is_checked_by_internal_tuple(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);
    mock_mapping_scan_mode = 3;
    mock_mapping_external_port = 50000;
    strcpy(mock_mapping_description, "PCP MAP different-nonce");

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_NOT_AUTHORIZED);
    assert(info.ext_port == 42000);
    assert(info.lifetime == 77);
    assert(mock_mapping_scan_calls == 1);
    assert(mock_lookup_calls == 0);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_dynamic_mapping_with_pfailure_requires_exact_port(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 1);
    reset_mocks(0);
    mock_mapping_scan_mode = 2;
    mock_mapping_external_port = 50000;
    strcpy(mock_mapping_description, "PCP MAP response-port regression");

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_CANNOT_PROVIDE_EXTERNAL);
    assert(info.ext_port == 42000);
    assert(mock_mapping_scan_calls == 1);
    assert(mock_lookup_calls == 0);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_dynamic_mapping_refresh_failure_restores_previous_mapping(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);
    mock_mapping_scan_mode = 2;
    mock_mapping_external_port = 50000;
    mock_mapping_expiry = 0xf1234567U;
    strcpy(mock_mapping_description, "PCP MAP response-port regression");
    mock_add_call_result_count = 2;
    mock_add_call_results[0] = -1;
    mock_add_call_errnos[0] = ENOSPC;
    mock_add_call_results[1] = 0;

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_NO_RESOURCES);
    assert(info.ext_port == 42000);
    assert(mock_mapping_scan_calls == 1);
    assert(mock_delete_calls == 1);
    assert(mock_add_calls == 2);
    assert(mock_add_external_ports[0] == 50000);
    assert(mock_add_external_ports[1] == 50000);
    assert(mock_add_timestamps[0] == 103600U);
    assert(mock_add_timestamps[1] == 0xf1234567U);
    assert(strcmp(mock_add_descriptions[1],
                  "PCP MAP response-port regression") == 0);
    assert(mock_internal_port == 8080);
    assert(strcmp(mock_internal_address, "192.0.2.10") == 0);
    assert(mock_lease_expiry_calls == 1);
    assert(mock_lease_durations[0] == 3600U);
}

static void test_dynamic_mapping_refresh_rollback_failure_preserves_primary_errno(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);
    mock_mapping_scan_mode = 2;
    mock_mapping_external_port = 50000;
    strcpy(mock_mapping_description, "PCP MAP response-port regression");
    mock_add_call_result_count = 2;
    mock_add_call_results[0] = -1;
    mock_add_call_errnos[0] = ENOSPC;
    mock_add_call_results[1] = -1;
    mock_add_call_errnos[1] = EIO;
    errno = 0;

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_NO_RESOURCES);
    assert(errno == ENOSPC);
    assert(info.ext_port == 42000);
    assert(mock_delete_calls == 1);
    assert(mock_add_calls == 2);
    assert(mock_add_external_ports[1] == 50000);
}

static void test_dynamic_mapping_refreshes_original_external_port(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);
    mock_mapping_scan_mode = 2;
    mock_mapping_external_port = 50000;
    strcpy(mock_mapping_description, "PCP MAP response-port regression");

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(info.ext_port == 50000);
    assert(mock_mapping_scan_calls == 1);
    assert(mock_lookup_calls == 0);
    assert(mock_delete_calls == 1);
    assert(mock_add_calls == 1);
    assert(mock_added_external_port == 50000);
}

static void test_mapping_scan_backend_error_fails_closed(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);
    mock_mapping_scan_mode = 6;

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_NO_RESOURCES);
    assert(mock_mapping_scan_calls == 1);
    assert(mock_lookup_calls == 0);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_unrelated_internal_tuple_does_not_block_requested_mapping(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);
    mock_mapping_scan_mode = 5;
    mock_mapping_external_port = 50000;
    strcpy(mock_mapping_internal_address, "192.0.2.11");
    strcpy(mock_mapping_description, "miniupnpd");

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(info.ext_port == 42000);
    assert(mock_mapping_scan_calls == 2);
    assert(mock_lookup_calls == 1);
    assert(mock_add_calls == 1);
    assert(mock_added_external_port == 42000);
}

static void test_selected_external_port_is_returned_without_collision(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(mock_lookup_calls == 1);
    assert(mock_add_calls == 1);
    assert(mock_added_external_port == 42000);
    assert(mock_added_external_port != info.int_port);
    assert(info.ext_port == mock_added_external_port);
}

static void test_collision_scan_returns_the_installed_external_port(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(1);

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(mock_lookup_calls == 2);
    assert(mock_add_calls == 1);
    assert(mock_added_external_port == 42001);
    assert(info.ext_port == mock_added_external_port);
}

static void test_replacing_same_mapping_preserves_external_port(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(2);

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(mock_lookup_calls == 1);
    assert(mock_delete_calls == 1);
    assert(mock_add_calls == 1);
    assert(mock_added_external_port == 42000);
    assert(info.ext_port == mock_added_external_port);
}

static void test_different_pcp_nonce_cannot_replace_existing_mapping(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(3);

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_NOT_AUTHORIZED);
    assert(mock_lookup_calls == 1);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
    assert(info.ext_port == 42000);
}

static void test_matching_static_mapping_is_returned_without_replacement(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(4);
    mock_lookup_expiry = 0;

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(info.lifetime == 0xffffffffU);
    assert(info.ext_port == 42000);
    assert(mock_lookup_calls == 1);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
}


static void test_permanent_pcp_owned_mapping_keeps_nonce_authorization(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);
    mock_mapping_scan_mode = 1;
    mock_mapping_external_port = 50000;
    mock_mapping_expiry = 0;
    mock_mapping_lifetime = 0;
    strcpy(mock_mapping_description, "PCP MAP another-nonce");

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_NOT_AUTHORIZED);
    assert(info.lifetime == 0xffffffffU);
    assert(mock_mapping_scan_calls == 1);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
}


static void test_permanent_pcp_owned_mapping_with_matching_nonce_can_refresh(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);
    mock_mapping_scan_mode = 1;
    mock_mapping_external_port = 50000;
    mock_mapping_expiry = 0;
    mock_mapping_lifetime = 0;
    strcpy(mock_mapping_description, "PCP MAP response-port regression");

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(info.ext_port == 50000);
    assert(info.lifetime == 3600);
    assert(mock_mapping_scan_calls == 1);
    assert(mock_delete_calls == 1);
    assert(mock_add_calls == 1);
    assert(mock_added_external_port == 50000);
}


static void test_permanent_pcp_mapping_is_restored_after_refresh_failure(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);
    mock_mapping_scan_mode = 1;
    mock_mapping_external_port = 50000;
    mock_mapping_expiry = 0;
    mock_mapping_lifetime = 0;
    strcpy(mock_mapping_description, "PCP MAP response-port regression");
    mock_add_call_result_count = 1;
    mock_add_call_results[0] = -1;
    mock_add_call_errnos[0] = EIO;

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_NO_RESOURCES);
    assert(info.ext_port == 42000);
    assert(mock_delete_calls == 1);
    assert(mock_add_calls == 2);
    assert(mock_add_external_ports[0] == 50000);
    assert(mock_add_external_ports[1] == 50000);
    assert(mock_add_timestamps[1] == 0);
    assert(strcmp(mock_add_descriptions[1], "PCP MAP response-port regression") == 0);
}

static void test_permanent_pcp_candidate_keeps_nonce_authorization(void)
{
    pcp_info_t info;
    init_info(&info, 50000, 0);
    reset_mocks(6);
    mock_lookup_expiry = 0;

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_NOT_AUTHORIZED);
    assert(info.lifetime == 0xffffffffU);
    assert(mock_lookup_calls == 1);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_permanent_pcp_candidate_with_matching_nonce_can_refresh(void)
{
    pcp_info_t info;
    init_info(&info, 50000, 0);
    reset_mocks(2);
    mock_lookup_expiry = 0;

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(mock_lookup_calls == 1);
    assert(mock_delete_calls == 1);
    assert(mock_add_calls == 1);
    assert(mock_added_external_port == 50000);
}

static void test_non_pcp_dynamic_mapping_cannot_be_replaced(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(5);

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_NOT_AUTHORIZED);
    assert(mock_lookup_calls == 1);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
}


static void test_finite_mapping_with_legacy_static_description_is_not_static(void)
{
    pcp_info_t info;
    int description_case;

    for (description_case = 0; description_case < 2; ++description_case) {
        init_info(&info, 42000, 0);
        reset_mocks(0);
        mock_mapping_scan_mode = 1;
        mock_mapping_external_port = 50000;
        mock_mapping_lifetime = 77;
        mock_mapping_expiry = 100077;
        if (description_case == 0)
            strcpy(mock_mapping_description, "miniupnpd");
        else
            mock_mapping_description[0] = '\0';

        assert(CreatePCPMap_NAT(&info) == PCP_ERR_NOT_AUTHORIZED);
        assert(info.lifetime == 77);
        assert(mock_mapping_scan_calls == 1);
        assert(mock_lookup_calls == 0);
        assert(mock_delete_calls == 0);
        assert(mock_add_calls == 0);
    }
}

static void test_finite_candidate_with_legacy_static_description_is_not_static(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(4);
    mock_lookup_expiry = 100077;

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_NOT_AUTHORIZED);
    assert(mock_lookup_calls == 1);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
}

static void test_zero_external_port_uses_internal_port(void)
{
    pcp_info_t info;
    init_info(&info, 0, 0);
    reset_mocks(0);

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(mock_add_calls == 1);
    assert(mock_added_external_port == 8080);
    assert(info.ext_port == 8080);
}

static void test_occupied_socket_scans_next_port_without_pfailure(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 0);
    reset_mocks(0);
    mock_port_probe_results[0] = 1; /* First candidate is occupied. */
    mock_port_probe_results[1] = 0; /* The next candidate is available. */
    mock_port_probe_result_count = 2;

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(mock_port_probe_calls == 2);
    assert(mock_lookup_calls == 1);
    assert(mock_add_calls == 1);
    assert(mock_added_external_port == 42001);
    assert(info.ext_port == 42001);
}

static void test_zero_port_pfailure_scans_past_occupied_internal_port(void)
{
    pcp_info_t info;
    init_info(&info, 0, 1);
    reset_mocks(0);
    mock_port_probe_results[0] = 1; /* Internal-port-derived candidate occupied. */
    mock_port_probe_results[1] = 0; /* Next dynamically selected port is free. */
    mock_port_probe_result_count = 2;

    assert(CreatePCPMap_NAT(&info) == PCP_SUCCESS);
    assert(mock_port_probe_calls == 2);
    assert(mock_lookup_calls == 1);
    assert(mock_add_calls == 1);
    assert(mock_added_external_port == info.ext_port);
    assert(info.ext_port == 8081);
}

static void test_pfailure_occupied_socket_fails_without_port_scan(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 1);
    reset_mocks(0);
    mock_port_probe_results[0] = 1; /* Requested port is occupied. */
    mock_port_probe_result_count = 1;

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_CANNOT_PROVIDE_EXTERNAL);
    assert(mock_port_probe_calls == 1);
    assert(mock_lookup_calls == 0);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
    assert(info.ext_port == 42000);
}

static void test_pfailure_collision_does_not_install_another_port(void)
{
    pcp_info_t info;
    init_info(&info, 42000, 1);
    reset_mocks(1);

    assert(CreatePCPMap_NAT(&info) == PCP_ERR_CANNOT_PROVIDE_EXTERNAL);
    assert(mock_lookup_calls == 1);
    assert(mock_delete_calls == 0);
    assert(mock_add_calls == 0);
    assert(info.ext_port == 42000);
}

int main(void)
{
#ifdef IPPROTO_UDPLITE
    test_udplite_is_rejected_before_nat_mutation();
#endif
    test_redirect_remote_host_wildcard_normalization();
    test_nft_zero_address_wildcard_reuses_existing_pcp_tuple();
    test_remote_host_filtered_existing_tuple_is_not_reused();
    test_remote_host_filtered_requested_port_is_a_collision();
    test_static_mapping_is_found_by_internal_tuple();
    test_static_mapping_with_zero_port_and_pfailure_reuses_mapping();
    test_dynamic_mapping_with_zero_port_and_pfailure_refreshes_existing_port();
    test_static_mapping_with_pfailure_requires_exact_port();
    test_existing_tuple_respects_port_permissions();
    test_pfailure_existing_tuple_respects_port_permissions();
    test_static_mapping_with_pfailure_accepts_exact_port();
    test_dynamic_mapping_nonce_mismatch_is_checked_by_internal_tuple();
    test_dynamic_mapping_with_pfailure_requires_exact_port();
    test_dynamic_mapping_refreshes_original_external_port();
    test_dynamic_mapping_refresh_failure_restores_previous_mapping();
    test_dynamic_mapping_refresh_rollback_failure_preserves_primary_errno();
    test_mapping_scan_backend_error_fails_closed();
    test_unrelated_internal_tuple_does_not_block_requested_mapping();
    test_selected_external_port_is_returned_without_collision();
    test_collision_scan_returns_the_installed_external_port();
    test_replacing_same_mapping_preserves_external_port();
    test_different_pcp_nonce_cannot_replace_existing_mapping();
    test_matching_static_mapping_is_returned_without_replacement();
    test_finite_mapping_with_legacy_static_description_is_not_static();
    test_finite_candidate_with_legacy_static_description_is_not_static();
    test_permanent_pcp_owned_mapping_keeps_nonce_authorization();
    test_permanent_pcp_owned_mapping_with_matching_nonce_can_refresh();
    test_permanent_pcp_mapping_is_restored_after_refresh_failure();
    test_permanent_pcp_candidate_keeps_nonce_authorization();
    test_permanent_pcp_candidate_with_matching_nonce_can_refresh();
    test_non_pcp_dynamic_mapping_cannot_be_replaced();
    test_zero_external_port_uses_internal_port();
    test_occupied_socket_scans_next_port_without_pfailure();
    test_pfailure_occupied_socket_fails_without_port_scan();
    test_zero_port_pfailure_scans_past_occupied_internal_port();
    test_pfailure_collision_does_not_install_another_port();
    puts("MiniUPnP PCP MAP NAT response-port integration: PASS");
    return 0;
}
"""



REDIRECT_API_PRELUDE = r"""
#include <assert.h>
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <syslog.h>

#include "miniupnpd_redirect_query_policy.h"

#define UPNP_REDIRECTION_INFO_CLOCK_ERROR (-2)
#define UPNP_REDIRECTION_INFO_BUFFER_ERROR (-3)
#define UPNP_REDIRECTION_INFO_BACKEND_ERROR (-4)

int upnp_get_redirection_infos_by_index(
    int index, unsigned short *external_port, char *protocol,
    size_t protocol_size, unsigned short *internal_port,
    char *internal_address, int internal_address_length,
    char *description, int description_length,
    char *remote_host, int remote_host_length,
    unsigned int *lease_duration, unsigned int *lease_expiry);

static int mock_backend_result;
static int mock_backend_errno;
static int mock_backend_calls;
static unsigned int mock_backend_expiry;
static unsigned int mock_remaining = 77;
static int mock_clock_error;
static int mock_protocol_error;

int get_redirect_rule_by_index(
    int index, char *ifname, unsigned short *external_port,
    char *internal_address, int internal_address_length,
    unsigned short *internal_port, int *protocol, char *description,
    int description_length, char *remote_host, int remote_host_length,
    unsigned int *timestamp, uint64_t *packets, uint64_t *bytes)
{
    ++mock_backend_calls;
    (void)index;
    (void)ifname;
    (void)internal_address;
    (void)internal_address_length;
    (void)description;
    (void)description_length;
    (void)remote_host;
    (void)remote_host_length;
    (void)packets;
    (void)bytes;

    if (mock_backend_result < 0) {
        errno = mock_backend_errno;
        return mock_backend_result;
    }
    if (external_port != NULL)
        *external_port = 50000;
    if (internal_port != NULL)
        *internal_port = 8080;
    if (protocol != NULL)
        *protocol = IPPROTO_TCP;
    if (timestamp != NULL)
        *timestamp = mock_backend_expiry;
    return mock_backend_result;
}

static int miniupnpd_get_lease_remaining(
    unsigned int timestamp, unsigned int *lease_duration)
{
    if (lease_duration == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (mock_clock_error) {
        errno = EOVERFLOW;
        return -1;
    }
    *lease_duration = timestamp == 0 ? 0 : mock_remaining;
    return 0;
}

static int miniupnpd_redirect_protocol_copy(
    int protocol, char *destination, size_t capacity)
{
    const char *name;

    if (mock_protocol_error) {
        errno = ENOSPC;
        return -1;
    }
    name = protocol == IPPROTO_TCP ? "TCP" : "UDP";
    if (destination == NULL || capacity < strlen(name) + 1U) {
        errno = ENOSPC;
        return -1;
    }
    memcpy(destination, name, strlen(name) + 1U);
    return 0;
}

static void reset_redirect_mocks(void)
{
    mock_backend_result = 0;
    mock_backend_errno = 0;
    mock_backend_calls = 0;
    mock_backend_expiry = 100077U;
    mock_remaining = 77U;
    mock_clock_error = 0;
    mock_protocol_error = 0;
}

static void test_finite_redirect_returns_raw_expiry(void)
{
    unsigned short external_port = 0;
    unsigned short internal_port = 0;
    unsigned int duration = 0;
    unsigned int expiry = 0;
    char protocol[8];

    reset_redirect_mocks();
    assert(upnp_get_redirection_infos_by_index(
        0, &external_port, protocol, sizeof(protocol), &internal_port,
        NULL, 0, NULL, 0, NULL, 0, &duration, &expiry) == 0);
    assert(expiry == 100077U);
    assert(duration == 77U);
    assert(external_port == 50000);
    assert(internal_port == 8080);
    assert(strcmp(protocol, "TCP") == 0);
    assert(mock_backend_calls == 1);
}

static void test_permanent_redirect_returns_zero_expiry(void)
{
    unsigned int duration = 99U;
    unsigned int expiry = 123U;
    char protocol[8];

    reset_redirect_mocks();
    mock_backend_expiry = 0;

    assert(upnp_get_redirection_infos_by_index(
        0, NULL, protocol, sizeof(protocol), NULL, NULL, 0,
        NULL, 0, NULL, 0, &duration, &expiry) == 0);
    assert(expiry == 0);
    assert(duration == 0);
    assert(strcmp(protocol, "TCP") == 0);
}

static void test_backend_error_keeps_expiry_output_zero(void)
{
    unsigned int expiry = 123U;
    unsigned int duration = 55U;
    char protocol[8];

    reset_redirect_mocks();
    mock_backend_result = -1;
    mock_backend_errno = EIO;

    assert(upnp_get_redirection_infos_by_index(
        0, NULL, protocol, sizeof(protocol), NULL, NULL, 0,
        NULL, 0, NULL, 0, &duration, &expiry) ==
        UPNP_REDIRECTION_INFO_BACKEND_ERROR);
    assert(expiry == 0);
    assert(duration == 55U);
    assert(errno == EIO);
    assert(mock_backend_calls == 1);
}

static void test_missing_redirect_is_not_backend_error(void)
{
    unsigned int expiry = 123U;
    char protocol[8];

    reset_redirect_mocks();
    mock_backend_result = -1;
    mock_backend_errno = ENOENT;

    assert(upnp_get_redirection_infos_by_index(
        0, NULL, protocol, sizeof(protocol), NULL, NULL, 0,
        NULL, 0, NULL, 0, NULL, &expiry) == -1);
    assert(expiry == 0);
    assert(errno == ENOENT);
}

static void test_invalid_protocol_output_clears_expiry_before_return(void)
{
    unsigned int expiry = 123U;

    reset_redirect_mocks();
    assert(upnp_get_redirection_infos_by_index(
        0, NULL, NULL, 0, NULL, NULL, 0, NULL, 0,
        NULL, 0, NULL, &expiry) == UPNP_REDIRECTION_INFO_BUFFER_ERROR);
    assert(expiry == 0);
    assert(mock_backend_calls == 0);
}

static void test_clock_error_still_preserves_raw_expiry(void)
{
    unsigned int expiry = 0;
    unsigned int duration = 55U;
    char protocol[8];

    reset_redirect_mocks();
    mock_clock_error = 1;

    assert(upnp_get_redirection_infos_by_index(
        0, NULL, protocol, sizeof(protocol), NULL, NULL, 0,
        NULL, 0, NULL, 0, &duration, &expiry) ==
        UPNP_REDIRECTION_INFO_CLOCK_ERROR);
    assert(expiry == 100077U);
    assert(duration == 55U);
    assert(errno == EOVERFLOW);
}

static void test_protocol_copy_error_preserves_raw_expiry(void)
{
    unsigned int expiry = 0;
    unsigned int duration = 0;
    char protocol[8];

    reset_redirect_mocks();
    mock_protocol_error = 1;

    assert(upnp_get_redirection_infos_by_index(
        0, NULL, protocol, sizeof(protocol), NULL, NULL, 0,
        NULL, 0, NULL, 0, &duration, &expiry) ==
        UPNP_REDIRECTION_INFO_BUFFER_ERROR);
    assert(expiry == 100077U);
    assert(duration == 77U);
    assert(errno == ENOSPC);
}

int main(void)
{
    test_finite_redirect_returns_raw_expiry();
    test_permanent_redirect_returns_zero_expiry();
    test_backend_error_keeps_expiry_output_zero();
    test_missing_redirect_is_not_backend_error();
    test_invalid_protocol_output_clears_expiry_before_return();
    test_clock_error_still_preserves_raw_expiry();
    test_protocol_copy_error_preserves_raw_expiry();
    puts("MiniUPnP indexed redirect raw-expiry API regression: PASS");
    return 0;
}
"""

def main() -> None:
    source = PCP_SOURCE.read_text()
    redirect_source = REDIRECT_SOURCE.read_text()
    redirect_header = REDIRECT_HEADER.read_text()
    redirect_api = extract_function(
        redirect_source,
        "int\nupnp_get_redirection_infos_by_index(",
    )
    assert "unsigned int * lease_expiry" in redirect_header
    assert "unsigned int * lease_expiry" in redirect_api
    assert "if (lease_expiry != NULL)" in redirect_api
    assert "*lease_expiry = 0;" in redirect_api
    assert "*lease_expiry = timestamp;" in redirect_api
    production = extract_function(
        source,
        "static int CreatePCPMap_NAT(",
    )
    compact = " ".join(production.split())
    assert "iport_old, desc_old, sizeof(desc_old), rhost_old, sizeof(rhost_old)," in compact
    assert "strcmp(desc_old, pcp_msg_info->desc) == 0" in compact
    assert compact.index("strcmp(desc_old, pcp_msg_info->desc)") < compact.index(
        "_upnp_delete_redir(pcp_msg_info->ext_port")
    assert "PCP_ERR_NOT_AUTHORIZED" in compact
    assert "upnp_get_redirection_infos_by_index(" in compact
    assert "iport_old != pcp_msg_info->int_port" in compact
    assert "strcmp(iaddr_old, pcp_msg_info->mapped_str) != 0" in compact
    assert compact.count("miniupnpd_redirect_remote_host_is_unrestricted(rhost_old)") == 2
    assert "rhost_old[0] != '\\\\0'" not in compact
    assert "sizeof(rhost_old)" in compact
    assert "existing_lifetime" in compact
    assert "existing_lifetime > 0" in compact
    assert "rollback_timestamp" in compact
    assert "restore_existing_mapping" in compact
    assert "upnp_redirect_internal(NULL, eport_old, iaddr_old, iport_old" in compact
    assert "errno = saved_errno;" in compact
    occupied = production.index(
        "if (port_status == MINIUPNPD_PORT_PROBE_OCCUPIED)"
    )
    next_port = production.index("pcp_msg_info->ext_port++;", occupied)
    prefer_failure_guard = production.index(
        "if (pcp_msg_info->pfailure_present && suggested_eport != 0)", occupied, next_port
    )
    assert occupied < prefer_failure_guard < next_port
    with tempfile.TemporaryDirectory(prefix="miniupnpd-pcp-map-nat-port-") as directory:
        temp = Path(directory)
        c_file = temp / "pcp_map_nat_port.c"
        executable = temp / "pcp_map_nat_port"
        c_file.write_text(C_PRELUDE + "\n" + production)
        command = [
            "cc",
            "-std=gnu89",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-fsanitize=address,undefined",
            "-fno-omit-frame-pointer",
            "-I",
            str(PCP_SOURCE.parent),
            str(c_file),
            "-o",
            str(executable),
        ]
        subprocess.run(command, check=True, cwd=ROOT)
        environment = os.environ.copy()
        environment["ASAN_OPTIONS"] = "detect_leaks=1:halt_on_error=1"
        environment["UBSAN_OPTIONS"] = "halt_on_error=1:print_stacktrace=1"
        subprocess.run([str(executable)], check=True, cwd=ROOT, env=environment)

    with tempfile.TemporaryDirectory(prefix="miniupnpd-redirect-expiry-api-") as directory:
        temp = Path(directory)
        c_file = temp / "redirect_expiry_api.c"
        executable = temp / "redirect_expiry_api"
        c_file.write_text(REDIRECT_API_PRELUDE + "\n" + redirect_api)
        command = [
            "cc",
            "-std=gnu89",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-fsanitize=address,undefined",
            "-fno-omit-frame-pointer",
            "-I",
            str(PCP_SOURCE.parent),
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
