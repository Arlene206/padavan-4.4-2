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
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <syslog.h>
#include <sys/types.h>
#include "miniupnpd_peer_rule_policy.h"
#include "miniupnpd_pinhole_policy.h"
#define miniupnpd_redirect_query_is_backend_error miniupnpd_test_redirect_query_is_backend_error
#include "miniupnpd_redirect_query_policy.h"
#undef miniupnpd_redirect_query_is_backend_error

#define ENABLE_UPNPPINHOLE 1
#define PCP_PEER 1
#define PCP_SUCCESS 0
#define PCP_ERR_NO_RESOURCES 8
#define PCP_ERR_NOT_AUTHORIZED 2
#define PCP_ERR_CANNOT_PROVIDE_EXTERNAL 9
#define PCP_ERR_NETWORK_FAILURE 10
#define PCP_OPCODE_MAP 1
#define PCP_OPCODE_PEER 2
#define UPNP_REDIRECTION_INFO_BACKEND_ERROR (-4)

typedef struct pcp_info {
    uint16_t int_port;
    uint8_t protocol;
    uint8_t opcode;
    uint32_t lifetime;
    int is_fw;
    int pfailure_present;
    const struct in6_addr *mapped_ip;
    const struct in6_addr *ext_ip;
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
static char mock_redirect_remote_host[INET_ADDRSTRLEN];
static int mock_redirect_omit_remote_host;
static int mock_redirect_second_result = -1;
static unsigned short mock_redirect_second_internal_port = 8080;
static unsigned short mock_redirect_second_external_port = 40001;
static char mock_redirect_second_desc[64] = "PCP MAP nonce";
static char mock_redirect_second_remote_host[INET_ADDRSTRLEN];
static unsigned short mock_redirect_deleted_port;

static int mock_peer_result = -1;
static int mock_peer_errno = ENOENT;
static int mock_peer_lookup_calls;
static unsigned short mock_peer_external_port = 43000;
static unsigned short mock_peer_internal_port = 8080;
static unsigned short mock_peer_remote_port = 443;
static int mock_peer_protocol = IPPROTO_TCP;
static char mock_peer_internal_address[INET_ADDRSTRLEN] = "192.0.2.10";
static char mock_peer_remote_address[INET_ADDRSTRLEN] = "198.51.100.9";
static char mock_peer_description[64] = "PCP PEER nonce";

static int mock_pinhole_uid = -1;
static int mock_pinhole_second_uid = -1;
static int mock_pinhole_info_result;
static int mock_pinhole_delete_result;
static int mock_pinhole_uid_calls;
static int mock_pinhole_info_calls;
static int mock_pinhole_delete_calls;
static unsigned short mock_pinhole_internal_port = 8080;
static char mock_pinhole_desc[64] = "PCP MAP nonce";
static char mock_pinhole_remote_address[INET6_ADDRSTRLEN] = "::";
static unsigned short mock_pinhole_remote_port;
static unsigned short mock_pinhole_second_internal_port = 8080;
static char mock_pinhole_second_desc[64] = "PCP MAP nonce";
static char mock_pinhole_second_remote_address[INET6_ADDRSTRLEN] = "::";
static unsigned short mock_pinhole_second_remote_port;
static unsigned short mock_pinhole_deleted_uid;

static const char *use_ext_ip_addr;
static const char *ext_if_name;
static int mock_getifaddr_calls;

int getifaddr_in6(const char *ifname, int af, struct in6_addr *address)
{
    assert(ifname != NULL);
    assert(af == AF_INET || af == AF_INET6);
    assert(address != NULL);
    ++mock_getifaddr_calls;
    errno = ENODEV;
    return -1;
}

int miniupnpd_pcp_external_address_mismatch_requires_failure(
    int prefer_failure_present, int is_peer_opcode)
{
    return prefer_failure_present || is_peer_opcode;
}

static void set_v4_mapped(struct in6_addr *address, const char *ipv4)
{
    memset(address, 0, sizeof(*address));
    address->s6_addr[10] = 0xff;
    address->s6_addr[11] = 0xff;
    assert(inet_pton(AF_INET, ipv4, &address->s6_addr[12]) == 1);
}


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
    int result;
    const char *row_remote_host;
    (void)flags; (void)arg1; (void)arg2;
    ++mock_redirect_lookup_calls;
    if (index > 1) return -1;
    result = index == 0 ? mock_redirect_result : mock_redirect_second_result;
    row_remote_host = index == 0 ? mock_redirect_remote_host : mock_redirect_second_remote_host;
    if (result < 0) {
        errno = index == 0 ? mock_redirect_errno : 0;
        return result;
    }
    *external_port = index == 0 ? 40000 : mock_redirect_second_external_port;
    *internal_port = index == 0 ? mock_redirect_internal_port : mock_redirect_second_internal_port;
    snprintf(description, (size_t)description_len, "%s",
             index == 0 ? mock_redirect_desc : mock_redirect_second_desc);
    snprintf(internal_address, (size_t)internal_address_len, "192.0.2.10");
    *protocol = IPPROTO_TCP;
    if (remote_host && remote_host_len > 0 && !mock_redirect_omit_remote_host)
        snprintf(remote_host, (size_t)remote_host_len, "%s", row_remote_host);
    *timestamp = 123;
    return result;
}


int get_peer_rule_by_index(int index,
                           char *ifname, unsigned short *external_port,
                           char *internal_address, int internal_address_len,
                           unsigned short *internal_port, int *protocol,
                           char *description, int description_len,
                           char *remote_host, int remote_host_len,
                           unsigned short *remote_port,
                           unsigned int *timestamp,
                           u_int64_t *packets, u_int64_t *bytes,
                           struct miniupnpd_peer_rule_key *peer_key)
{
    (void)ifname; (void)packets; (void)bytes;
    ++mock_peer_lookup_calls;
    if (index > 0) {
        errno = ENOENT;
        return -1;
    }
    if (mock_peer_result < 0) {
        errno = mock_peer_errno;
        return mock_peer_result;
    }
    if (external_port) *external_port = mock_peer_external_port;
    if (internal_port) *internal_port = mock_peer_internal_port;
    if (protocol) *protocol = mock_peer_protocol;
    if (internal_address && internal_address_len > 0)
        snprintf(internal_address, (size_t)internal_address_len, "%s",
                 mock_peer_internal_address);
    if (description && description_len > 0)
        snprintf(description, (size_t)description_len, "%s",
                 mock_peer_description);
    if (remote_host && remote_host_len > 0)
        snprintf(remote_host, (size_t)remote_host_len, "%s",
                 mock_peer_remote_address);
    if (remote_port) *remote_port = mock_peer_remote_port;
    if (timestamp) *timestamp = 321;
    if (peer_key != NULL) {
        peer_key->eaddr = inet_addr("203.0.113.20");
        peer_key->iaddr = inet_addr(mock_peer_internal_address);
        peer_key->rhost = inet_addr(mock_peer_remote_address);
        peer_key->eport = mock_peer_external_port;
        peer_key->iport = mock_peer_internal_port;
        peer_key->rport = mock_peer_remote_port;
        peer_key->proto = (uint8_t)mock_peer_protocol;
    }
    return mock_peer_result;
}

int _upnp_delete_redir(unsigned short external_port, int protocol)
{
    assert(external_port == 40000 || external_port == 40001);
    assert(protocol == IPPROTO_TCP);
    ++mock_redirect_delete_calls;
    mock_redirect_deleted_port = external_port;
    return mock_redirect_delete_result;
}

int upnp_get_pinhole_uid_by_index(int index)
{
    ++mock_pinhole_uid_calls;
    if (index == 0) return mock_pinhole_uid;
    if (index == 1) return mock_pinhole_second_uid;
    return -1;
}

int upnp_get_pinhole_info(unsigned short uid,
                          char *remote_address, int remote_address_len,
                          unsigned short *remote_port,
                          char *internal_address, int internal_address_len,
                          unsigned short *internal_port, int *protocol,
                          char *description, int description_len,
                          unsigned int *lease_time, unsigned int *packets)
{
    const char *row_remote_address = uid == 7 ? mock_pinhole_remote_address : mock_pinhole_second_remote_address;
    const char *row_description = uid == 7 ? mock_pinhole_desc : mock_pinhole_second_desc;
    unsigned short row_remote_port = uid == 7 ? mock_pinhole_remote_port : mock_pinhole_second_remote_port;
    unsigned short row_internal_port = uid == 7 ? mock_pinhole_internal_port : mock_pinhole_second_internal_port;
    (void)packets;
    assert(uid == 7 || uid == 8);
    ++mock_pinhole_info_calls;
    if (mock_pinhole_info_result < 0) return mock_pinhole_info_result;
    if (remote_address && remote_address_len > 0 && remote_address[0] != '\0')
        snprintf(remote_address, (size_t)remote_address_len, "%s", row_remote_address);
    if (remote_port) *remote_port = row_remote_port;
    snprintf(internal_address, (size_t)internal_address_len, "192.0.2.10");
    *internal_port = row_internal_port;
    *protocol = IPPROTO_TCP;
    snprintf(description, (size_t)description_len, "%s", row_description);
    *lease_time = 123;
    return mock_pinhole_info_result;
}

int upnp_delete_inboundpinhole(unsigned short uid)
{
    assert(uid == 7 || uid == 8);
    ++mock_pinhole_delete_calls;
    mock_pinhole_deleted_uid = uid;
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
    mock_redirect_remote_host[0] = '\0';
    mock_redirect_omit_remote_host = 0;
    mock_redirect_second_result = -1;
    mock_redirect_second_internal_port = 8080;
    mock_redirect_second_external_port = 40001;
    strcpy(mock_redirect_second_desc, "PCP MAP nonce");
    mock_redirect_second_remote_host[0] = '\0';
    mock_redirect_deleted_port = 0;
    mock_peer_result = -1;
    mock_peer_errno = ENOENT;
    mock_peer_lookup_calls = 0;
    mock_peer_external_port = 43000;
    mock_peer_internal_port = 8080;
    mock_peer_remote_port = 443;
    mock_peer_protocol = IPPROTO_TCP;
    strcpy(mock_peer_internal_address, "192.0.2.10");
    strcpy(mock_peer_remote_address, "198.51.100.9");
    strcpy(mock_peer_description, "PCP PEER nonce");
    mock_pinhole_uid = -1;
    mock_pinhole_second_uid = -1;
    mock_pinhole_info_result = 0;
    mock_pinhole_delete_result = 0;
    mock_pinhole_uid_calls = 0;
    mock_pinhole_info_calls = 0;
    mock_pinhole_delete_calls = 0;
    mock_pinhole_internal_port = 8080;
    strcpy(mock_pinhole_desc, "PCP MAP nonce");
    strcpy(mock_pinhole_remote_address, "::");
    mock_pinhole_remote_port = 0;
    mock_pinhole_second_internal_port = 8080;
    strcpy(mock_pinhole_second_desc, "PCP MAP nonce");
    strcpy(mock_pinhole_second_remote_address, "::");
    mock_pinhole_second_remote_port = 0;
    mock_pinhole_deleted_uid = 0;
    use_ext_ip_addr = NULL;
    ext_if_name = NULL;
    mock_getifaddr_calls = 0;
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
static void test_map_delete_preserves_zero_external_address(void)
{
    struct in6_addr mapped, suggested = IN6ADDR_ANY_INIT;
    pcp_info_t info = {0};

    set_v4_mapped(&mapped, "192.0.2.10");
    info.opcode = PCP_OPCODE_MAP;
    info.lifetime = 0;
    info.mapped_ip = &mapped;
    info.ext_ip = &suggested;
    ext_if_name = "wan0";

    assert(CheckExternalAddress(&info) == 0);
    assert(info.is_fw == 0);
    assert(info.ext_ip == &suggested);
    assert(IN6_IS_ADDR_UNSPECIFIED(info.ext_ip));
    assert(mock_getifaddr_calls == 0);
}

static void test_map_delete_echoes_ignored_nonzero_external_address(void)
{
    struct in6_addr mapped, suggested;
    pcp_info_t info = {0};

    set_v4_mapped(&mapped, "192.0.2.10");
    set_v4_mapped(&suggested, "198.51.100.77");
    info.opcode = PCP_OPCODE_MAP;
    info.lifetime = 0;
    info.mapped_ip = &mapped;
    info.ext_ip = &suggested;
    use_ext_ip_addr = "203.0.113.9";

    assert(CheckExternalAddress(&info) == 0);
    assert(info.is_fw == 0);
    assert(info.ext_ip == &suggested);
    assert(memcmp(info.ext_ip, &suggested, sizeof(suggested)) == 0);
    assert(mock_getifaddr_calls == 0);
}

static void test_ipv6_map_delete_preserves_ignored_external_address(void)
{
    struct in6_addr mapped, suggested;
    pcp_info_t info = {0};

    assert(inet_pton(AF_INET6, "2001:db8::10", &mapped) == 1);
    assert(inet_pton(AF_INET6, "2001:db8::99", &suggested) == 1);
    info.opcode = PCP_OPCODE_MAP;
    info.lifetime = 0;
    info.mapped_ip = &mapped;
    info.ext_ip = &suggested;
    ext_if_name = "wan0";

    assert(CheckExternalAddress(&info) == 0);
    assert(info.is_fw == 1);
    assert(info.ext_ip == &suggested);
    assert(memcmp(info.ext_ip, &suggested, sizeof(suggested)) == 0);
    assert(mock_getifaddr_calls == 0);
}

static void test_nonzero_lifetime_map_still_resolves_external_address(void)
{
    struct in6_addr mapped, suggested = IN6ADDR_ANY_INIT;
    pcp_info_t info = {0};

    reset_mocks();
    set_v4_mapped(&mapped, "192.0.2.10");
    info.opcode = PCP_OPCODE_MAP;
    info.lifetime = 120;
    info.mapped_ip = &mapped;
    info.ext_ip = &suggested;
    ext_if_name = "wan0";

    assert(CheckExternalAddress(&info) == -1);
    assert(info.result_code == PCP_ERR_NETWORK_FAILURE);
    assert(info.is_fw == 0);
    assert(mock_getifaddr_calls == 1);
}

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

static void test_nat_delete_fails_closed_when_backend_omits_remote_host(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 0);
    mock_redirect_result = 0;
    mock_redirect_omit_remote_host = 1;

    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_redirect_lookup_calls == 2);
    assert(mock_redirect_delete_calls == 0);
}

static void test_nat_filtered_mapping_is_not_a_pcp_delete_candidate(void)
{
    pcp_info_t info;
    reset_mocks(); init_info(&info, 0);
    mock_redirect_result = 0;
    strcpy(mock_redirect_remote_host, "198.51.100.24");
    strcpy(mock_redirect_desc, "IGD filtered mapping");
    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_redirect_lookup_calls == 2);
    assert(mock_redirect_delete_calls == 0);
}

static void test_nat_filtered_mapping_does_not_block_later_owned_wildcard(void)
{
    pcp_info_t info;
    reset_mocks(); init_info(&info, 0);
    mock_redirect_result = 0;
    strcpy(mock_redirect_remote_host, "198.51.100.24");
    strcpy(mock_redirect_desc, "IGD filtered mapping");
    mock_redirect_second_result = 0;
    strcpy(mock_redirect_second_remote_host, "0.0.0.0");
    strcpy(mock_redirect_second_desc, "PCP MAP nonce");
    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_redirect_lookup_calls == 2);
    assert(mock_redirect_delete_calls == 1);
    assert(mock_redirect_deleted_port == 40001);
}


static void test_nat_peer_mapping_is_not_authorized_for_map_delete(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 0);
    mock_peer_result = 0;
    DeletePCPMap(&info);
    assert(info.result_code == PCP_ERR_NOT_AUTHORIZED);
    assert(mock_redirect_delete_calls == 0);
    assert(mock_peer_lookup_calls == 1);
}

static void test_nat_peer_mapping_with_different_local_tuple_is_absent(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 0);
    mock_peer_result = 0;
    mock_peer_internal_port = 8081;
    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_redirect_delete_calls == 0);
    assert(mock_peer_lookup_calls == 2);
}

static void test_nat_peer_mapping_with_different_internal_address_is_absent(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 0);
    mock_peer_result = 0;
    strcpy(mock_peer_internal_address, "192.0.2.11");
    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_redirect_delete_calls == 0);
    assert(mock_peer_lookup_calls == 2);
}

static void test_nat_peer_mapping_with_different_protocol_is_absent(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 0);
    mock_peer_result = 0;
    mock_peer_protocol = IPPROTO_UDP;
    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_redirect_delete_calls == 0);
    assert(mock_peer_lookup_calls == 2);
}

static void test_nat_peer_enumeration_backend_error_stays_failure(void)
{
    pcp_info_t info;
    reset_mocks();
    init_info(&info, 0);
    mock_peer_result = UPNP_REDIRECTION_INFO_BACKEND_ERROR;
    mock_peer_errno = ENOBUFS;
    DeletePCPMap(&info);
    assert(info.result_code == PCP_ERR_NO_RESOURCES);
    assert(errno == ENOBUFS);
    assert(mock_redirect_delete_calls == 0);
    assert(mock_peer_lookup_calls == 1);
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


static void test_firewall_unsupported_enumeration_is_failure(void)
{
    pcp_info_t info;

    reset_mocks();
    init_info(&info, 1);
    mock_pinhole_uid = -42; /* upnppinhole.c: backend enumeration not implemented. */
    errno = 0;

    DeletePCPMap(&info);
    assert(info.result_code == PCP_ERR_NO_RESOURCES);
    assert(errno == ENOSYS);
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

static void test_pinhole_remote_endpoint_wildcard_policy(void)
{
    assert(miniupnpd_pinhole_remote_endpoint_is_unrestricted(NULL, 0));
    assert(miniupnpd_pinhole_remote_endpoint_is_unrestricted("", 0));
    assert(miniupnpd_pinhole_remote_endpoint_is_unrestricted("*", 0));
    assert(miniupnpd_pinhole_remote_endpoint_is_unrestricted("::", 0));
    assert(miniupnpd_pinhole_remote_endpoint_is_unrestricted("0:0:0:0:0:0:0:0", 0));
    assert(!miniupnpd_pinhole_remote_endpoint_is_unrestricted("2001:db8::24", 0));
    assert(!miniupnpd_pinhole_remote_endpoint_is_unrestricted("::", 53));
    assert(!miniupnpd_pinhole_remote_endpoint_is_unrestricted("not-ipv6", 0));
}

static void test_firewall_filtered_pinhole_does_not_block_later_owned_wildcard(void)
{
    pcp_info_t info;
    reset_mocks(); init_info(&info, 1);
    mock_pinhole_uid = 7;
    strcpy(mock_pinhole_remote_address, "2001:db8::24");
    strcpy(mock_pinhole_desc, "IGD filtered pinhole");
    mock_pinhole_second_uid = 8;
    strcpy(mock_pinhole_second_remote_address, "::");
    strcpy(mock_pinhole_second_desc, "PCP MAP nonce");
    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_pinhole_uid_calls == 2);
    assert(mock_pinhole_info_calls == 2);
    assert(mock_pinhole_delete_calls == 1);
    assert(mock_pinhole_deleted_uid == 8);
}

static void test_firewall_remote_port_filtered_pinhole_is_not_deleted(void)
{
    pcp_info_t info;
    reset_mocks(); init_info(&info, 1);
    mock_pinhole_uid = 7;
    strcpy(mock_pinhole_remote_address, "::");
    mock_pinhole_remote_port = 53;
    strcpy(mock_pinhole_desc, "PCP MAP nonce");
    DeletePCPMap(&info);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_pinhole_info_calls == 1);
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
    test_map_delete_preserves_zero_external_address();
    test_map_delete_echoes_ignored_nonzero_external_address();
    test_ipv6_map_delete_preserves_ignored_external_address();
    test_nonzero_lifetime_map_still_resolves_external_address();
    test_nat_missing_mapping_is_success();
    test_nat_peer_mapping_is_not_authorized_for_map_delete();
    test_nat_peer_mapping_with_different_local_tuple_is_absent();
    test_nat_peer_mapping_with_different_internal_address_is_absent();
    test_nat_peer_mapping_with_different_protocol_is_absent();
    test_nat_peer_enumeration_backend_error_stays_failure();
    test_nat_wildcard_delete_missing_mapping_is_success();
    test_nat_wildcard_delete_does_not_match_single_port_mapping();
    test_nat_wildcard_delete_matches_only_wildcard_mapping();
    test_nat_wildcard_delete_ignores_other_mapping_nonce();
    test_nat_backend_error_stays_failure();
    test_nat_wrong_nonce_stays_not_authorized();
    test_nat_delete_fails_closed_when_backend_omits_remote_host();
    test_nat_filtered_mapping_is_not_a_pcp_delete_candidate();
    test_nat_filtered_mapping_does_not_block_later_owned_wildcard();
    test_nat_delete_failure_stays_failure();
    test_nat_existing_mapping_is_deleted();
    test_firewall_missing_mapping_is_success();
    test_firewall_unsupported_enumeration_is_failure();
    test_firewall_wildcard_delete_missing_mapping_is_success();
    test_firewall_wildcard_delete_does_not_match_single_port_pinhole();
    test_firewall_wildcard_delete_matches_only_wildcard_pinhole();
    test_firewall_wildcard_delete_ignores_other_pinhole_nonce();
    test_firewall_info_error_stays_failure();
    test_pinhole_remote_endpoint_wildcard_policy();
    test_firewall_filtered_pinhole_does_not_block_later_owned_wildcard();
    test_firewall_remote_port_filtered_pinhole_is_not_deleted();
    test_firewall_wrong_nonce_stays_not_authorized();
    test_firewall_delete_failure_stays_failure();
    test_firewall_delete_missing_rule_is_success();
    test_firewall_existing_mapping_is_deleted();
    puts("MiniUPnP production PCP MAP idempotent deletion integration: PASS");
    return 0;
}
"""



def assert_firewall_delete_log_port_is_initialized() -> None:
    """Ensure IPv6 PCP MAP deletion initializes the shared success-log port."""
    source = (BASE / "pcpserver.c").read_text()
    signature = "static void DeletePCPMap("
    start = source.index(signature)
    opening = source.index("{", start)
    end = source.index("\n}\n", opening)
    body = source[start:end + 2]
    lookup = body.index("upnp_get_pinhole_info(")
    delete_call = body.index("r = upnp_delete_inboundpinhole(uid);", lookup)
    assignment = body.rfind("eport2 = iport2;", lookup, delete_call)
    unavailable = body.index("uid == -42")
    exhausted = body.index("if (uid < 0)", unavailable)
    assert body.index("upnp_get_pinhole_uid_by_index(index)") < unavailable < exhausted
    assert body.index("pcp_msg_info->result_code = PCP_ERR_NO_RESOURCES", unavailable) < exhausted
    assert assignment >= lookup, (
        "IPv6 PCP MAP deletion must initialize eport2 before the shared success log"
    )
    nat_lookup = body.index("get_redirect_rule_by_index(")
    nat_filter = body.index("miniupnpd_redirect_remote_host_is_unrestricted(rhost2)")
    nat_tuple = body.index("strcmp(iaddr2, pcp_msg_info->mapped_str)", nat_filter)
    assert nat_lookup < nat_filter < nat_tuple
    fw_lookup = body.index("upnp_get_pinhole_info(")
    fw_filter = body.index("miniupnpd_pinhole_remote_endpoint_is_unrestricted(")
    fw_tuple = body.index("strcmp(iaddr2, pcp_msg_info->mapped_str)", fw_filter)
    assert fw_lookup < fw_filter < fw_tuple

    peer_scan = body.index("get_peer_rule_by_index(")
    peer_tuple = body.index(
        "if (0 == strcmp(peer_iaddr, pcp_msg_info->mapped_str) &&", peer_scan
    )
    assert "peer_proto == proto && peer_iport == iport" in body[peer_tuple:]
    assert "test_nat_peer_mapping_with_different_internal_address_is_absent();" in C_TESTS
    assert "test_nat_peer_mapping_with_different_protocol_is_absent();" in C_TESTS
    assert "remote_address[0] = '?';" in body
    assert "unsigned short remote_port = 0xffff;" in body


def main() -> None:
    production = "\n\n".join(
        (
            extract_function("static const char *\npcp_map_protocol_name("),
            extract_function("static int CheckExternalAddress("),
            extract_function("static void DeletePCPMap("),
        )
    )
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
    assert_firewall_delete_log_port_is_initialized()
    main()
