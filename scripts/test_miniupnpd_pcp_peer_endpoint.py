#!/usr/bin/env python3
"""Compile and exercise the production PCP PEER conntrack endpoint selector."""

from __future__ import annotations

import os
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
PCP_SOURCE = (BASE / "pcpserver.c").read_text()


def extract_function(signature: str, next_signature: str = "") -> str:
    """Return one production C function, optionally bounded by its next declaration."""
    start = PCP_SOURCE.find(signature)
    if start < 0:
        raise RuntimeError("missing production function: " + signature)

    brace = PCP_SOURCE.find("{", start)
    if brace < 0:
        raise RuntimeError("missing function body: " + signature)

    if next_signature:
        next_start = PCP_SOURCE.find(next_signature, brace + 1)
        if next_start < 0:
            raise RuntimeError("missing function boundary after: " + signature)
        end = PCP_SOURCE.rfind("}", brace, next_start)
        if end < brace or PCP_SOURCE[end + 1:next_start].strip():
            raise RuntimeError("could not isolate production function: " + signature)
        return PCP_SOURCE[start:end + 1]

    depth = 0
    quote = ""
    escaped = False
    line_comment = False
    block_comment = False

    for index in range(brace, len(PCP_SOURCE)):
        char = PCP_SOURCE[index]
        following = PCP_SOURCE[index + 1] if index + 1 < len(PCP_SOURCE) else ""

        if line_comment:
            if char == "\n":
                line_comment = False
            continue
        if block_comment:
            if char == "*" and following == "/":
                block_comment = False
            continue
        if quote:
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == quote:
                quote = ""
            continue
        if char == "/" and following == "/":
            line_comment = True
            continue
        if char == "/" and following == "*":
            block_comment = True
            continue
        if char in ('"', "'"):
            quote = char
            continue
        if char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return PCP_SOURCE[start:index + 1]

    raise RuntimeError("unterminated production function: " + signature)


C_PRELUDE = r"""
#include <arpa/inet.h>
#include <assert.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <syslog.h>

#include "pcp_peer_endpoint_policy.h"
#include "pcp_packet_policy.h"

#define PCP_SUCCESS 0
#define PCP_ERR_NO_RESOURCES 4
#define PCP_ERR_UNSUPP_PROTOCOL 16
#define PCP_ERR_NETWORK_FAILURE 8
#define PCP_ERR_CANNOT_PROVIDE_EXTERNAL 11
#define PCP_ERR_MALFORMED_REQUEST 12
#define PCP_ERR_MALFORMED_OPTION 13
#define PCP_ERR_ADDRESS_MISMATCH 14
#define PCP_ERR_UNSUPP_OPTION 15
#define PCP_OPCODE_MAP 1
#define PCP_OPCODE_PEER 2
#define PCP_PEER 1
#define PCP_FLOWP 1
#define PCP_ALLOWTHIRDPARTYMASK 0
#define GETFLAG(flag) 0

typedef struct pcp_info {
    uint8_t version;
    uint8_t opcode;
    uint8_t result_code;
    uint32_t lifetime;
    uint32_t epochtime;
    uint32_t nonce[3];
    uint8_t protocol;
    uint16_t int_port;
    const struct in6_addr *int_ip;
    uint16_t ext_port;
    const struct in6_addr *ext_ip;
    struct in6_addr ext_ip_storage;
    uint16_t peer_port;
    const struct in6_addr *peer_ip;
    uint8_t is_map_op;
    uint8_t is_peer_op;
    const struct in6_addr *thirdp_ip;
    const struct in6_addr *mapped_ip;
    char mapped_str[INET6_ADDRSTRLEN];
    int pfailure_present;
    int flowp_present;
    uint8_t dscp_up;
    uint8_t dscp_down;
    struct in6_addr sender_ip;
    int is_fw;
    char desc[64];
} pcp_info_t;

static int mock_external_address_checks;

static int CheckExternalAddress(pcp_info_t *info)
{
    (void)info;
    ++mock_external_address_checks;
    return 0;
}

static const char *inet_n46top(const struct in6_addr *address,
                               char *buffer, size_t buffer_size)
{
    return inet_ntop(AF_INET6, address, buffer, buffer_size);
}

static const char *getPCPOpCodeStr(int opcode)
{
    (void)opcode;
    return "PEER";
}

const char *ext_if_name = "wan-test";

static int mock_conntrack_result;
static int mock_conntrack_errno;
static int mock_conntrack_calls;
static struct sockaddr_storage mock_conntrack_endpoint;
static int mock_add_result;
static int mock_add_calls;
static char mock_external_ip[INET6_ADDRSTRLEN];
static char mock_remote_ip[INET6_ADDRSTRLEN];
static unsigned short mock_external_port;
static unsigned short mock_remote_port;
static unsigned short mock_internal_port;
static int mock_protocol;
static int mock_dscp_add_calls;
static int mock_dscp_fail_on_call;
static int mock_dscp_errno;
static int mock_rollback_calls;
static int mock_rollback_result;
static int mock_rollback_errno;
static int mock_rollback_upstream;
static int mock_rollback_downstream;
static unsigned char mock_rollback_dscp_up;
static unsigned char mock_rollback_dscp_down;
static int mock_add_errno;
static char mock_dscp_source_ip[2][INET_ADDRSTRLEN];
static char mock_dscp_destination_ip[2][INET_ADDRSTRLEN];
static unsigned short mock_dscp_source_port[2];
static unsigned short mock_dscp_destination_port[2];
static unsigned char mock_dscp_values[2];
static char mock_rollback_internal_ip[INET_ADDRSTRLEN];
static char mock_rollback_peer_ip[INET_ADDRSTRLEN];
static unsigned short mock_rollback_internal_port;
static unsigned short mock_rollback_peer_port;
static int mock_rollback_protocol;

int miniupnpd_lease_expiry_now(unsigned int duration, unsigned int *expiry)
{
    if (expiry == NULL || duration == 0) {
        errno = EINVAL;
        return -1;
    }
    *expiry = 123456U;
    return 0;
}

int get_nat_ext_addr(struct sockaddr *source, struct sockaddr *peer,
                     uint8_t protocol, struct sockaddr *external);

int add_peer_redirect_rule2(const char *ifname, const char *rhost,
                            unsigned short rport, const char *eaddr,
                            unsigned short eport, const char *iaddr,
                            unsigned short iport, int proto,
                            const char *desc, unsigned int timestamp);
int add_peer_dscp_rule2(const char *ifname, const char *rhost,
                        unsigned short rport, unsigned char dscp,
                        const char *iaddr, unsigned short iport, int proto,
                        const char *desc, unsigned int timestamp);
int rollback_peer_dscp_rules2(const char *iaddr, unsigned short iport,
                              const char *rhost, unsigned short rport, int proto,
                              unsigned char dscp_up, unsigned char dscp_down,
                              int remove_upstream, int remove_downstream);

static void reset_mocks(void)
{
    mock_conntrack_result = 0;
    mock_conntrack_errno = 0;
    mock_conntrack_calls = 0;
    memset(&mock_conntrack_endpoint, 0, sizeof(mock_conntrack_endpoint));
    mock_add_result = 0;
    mock_add_calls = 0;
    mock_external_ip[0] = '\0';
    mock_remote_ip[0] = '\0';
    mock_external_port = 0;
    mock_remote_port = 0;
    mock_internal_port = 0;
    mock_protocol = 0;
    mock_dscp_add_calls = 0;
    mock_dscp_fail_on_call = 0;
    mock_dscp_errno = 0;
    mock_rollback_calls = 0;
    mock_rollback_result = 0;
    mock_rollback_errno = 0;
    mock_rollback_upstream = 0;
    mock_rollback_downstream = 0;
    mock_rollback_dscp_up = 0;
    mock_rollback_dscp_down = 0;
    mock_add_errno = 0;
    memset(mock_dscp_source_ip, 0, sizeof(mock_dscp_source_ip));
    memset(mock_dscp_destination_ip, 0, sizeof(mock_dscp_destination_ip));
    memset(mock_dscp_source_port, 0, sizeof(mock_dscp_source_port));
    memset(mock_dscp_destination_port, 0, sizeof(mock_dscp_destination_port));
    memset(mock_dscp_values, 0, sizeof(mock_dscp_values));
    mock_rollback_internal_ip[0] = '\0';
    mock_rollback_peer_ip[0] = '\0';
    mock_rollback_internal_port = 0;
    mock_rollback_peer_port = 0;
    mock_rollback_protocol = 0;
}

static void set_v4mapped(struct in6_addr *address, const char *text)
{
    memset(address, 0, sizeof(*address));
    address->s6_addr[10] = 0xff;
    address->s6_addr[11] = 0xff;
    assert(inet_pton(AF_INET, text, &address->s6_addr[12]) == 1);
}

static void init_info(pcp_info_t *info, const struct in6_addr *internal,
                      const struct in6_addr *peer,
                      const struct in6_addr *suggested, unsigned short eport)
{
    memset(info, 0, sizeof(*info));
    info->protocol = IPPROTO_TCP;
    info->ext_port = eport;
    info->lifetime = 3600;
    info->mapped_ip = internal;
    info->int_port = 8080;
    info->peer_ip = peer;
    info->peer_port = 443;
    info->ext_ip = suggested;
    strcpy(info->mapped_str, "192.0.2.10");
    strcpy(info->desc, "PCP PEER endpoint test");
}

int get_nat_ext_addr(struct sockaddr *source, struct sockaddr *peer,
                     uint8_t protocol, struct sockaddr *external)
{
    assert(source != NULL && peer != NULL && external != NULL);
    assert(protocol == IPPROTO_TCP || protocol == IPPROTO_UDP);
    ++mock_conntrack_calls;
    if (mock_conntrack_result < 0) {
        errno = mock_conntrack_errno ? mock_conntrack_errno : EIO;
        return mock_conntrack_result;
    }
    if (mock_conntrack_result == 1)
        memcpy(external, &mock_conntrack_endpoint,
               sizeof(mock_conntrack_endpoint));
    return mock_conntrack_result;
}

int add_peer_redirect_rule2(const char *ifname, const char *rhost,
                            unsigned short rport, const char *eaddr,
                            unsigned short eport, const char *iaddr,
                            unsigned short iport, int proto,
                            const char *desc, unsigned int timestamp)
{
    assert(strcmp(ifname, ext_if_name) == 0);
    assert(rhost != NULL && eaddr != NULL && iaddr != NULL && desc != NULL);
    assert(timestamp == 123456U);
    ++mock_add_calls;
    snprintf(mock_remote_ip, sizeof(mock_remote_ip), "%s", rhost);
    snprintf(mock_external_ip, sizeof(mock_external_ip), "%s", eaddr);
    mock_remote_port = rport;
    mock_external_port = eport;
    mock_internal_port = iport;
    mock_protocol = proto;
    if (mock_add_result < 0)
        errno = mock_add_errno ? mock_add_errno : EIO;
    return mock_add_result;
}

int add_peer_dscp_rule2(const char *ifname, const char *rhost,
                        unsigned short rport, unsigned char dscp,
                        const char *iaddr, unsigned short iport, int proto,
                        const char *desc, unsigned int timestamp)
{
    int call_index = mock_dscp_add_calls++;
    assert(strcmp(ifname, ext_if_name) == 0);
    assert(rhost != NULL && iaddr != NULL && desc != NULL);
    assert(timestamp == 123456U);
    assert(proto == IPPROTO_TCP || proto == IPPROTO_UDP);
    if (call_index < 2) {
        snprintf(mock_dscp_source_ip[call_index], INET_ADDRSTRLEN, "%s", iaddr);
        snprintf(mock_dscp_destination_ip[call_index], INET_ADDRSTRLEN, "%s", rhost);
        mock_dscp_source_port[call_index] = iport;
        mock_dscp_destination_port[call_index] = rport;
        mock_dscp_values[call_index] = dscp;
    }
    if (mock_dscp_fail_on_call == call_index + 1) {
        errno = mock_dscp_errno ? mock_dscp_errno : EIO;
        return -1;
    }
    return 0;
}

int rollback_peer_dscp_rules2(const char *iaddr, unsigned short iport,
                              const char *rhost, unsigned short rport, int proto,
                              unsigned char dscp_up, unsigned char dscp_down,
                              int remove_upstream, int remove_downstream)
{
    ++mock_rollback_calls;
    snprintf(mock_rollback_internal_ip, sizeof(mock_rollback_internal_ip), "%s", iaddr);
    snprintf(mock_rollback_peer_ip, sizeof(mock_rollback_peer_ip), "%s", rhost);
    mock_rollback_internal_port = iport;
    mock_rollback_peer_port = rport;
    mock_rollback_protocol = proto;
    mock_rollback_dscp_up = dscp_up;
    mock_rollback_dscp_down = dscp_down;
    mock_rollback_upstream = remove_upstream;
    mock_rollback_downstream = remove_downstream;
    if (mock_rollback_result < 0)
        errno = mock_rollback_errno ? mock_rollback_errno : EIO;
    return mock_rollback_result;
}
"""


C_TESTS = r"""
static void init_validation_info(pcp_info_t *info,
                                  const struct in6_addr *internal,
                                  const struct in6_addr *suggested)
{
    memset(info, 0, sizeof(*info));
    info->opcode = PCP_OPCODE_PEER;
    info->protocol = IPPROTO_TCP;
    info->int_port = 8080;
    info->peer_port = 443;
    info->lifetime = 3600;
    info->int_ip = internal;
    info->sender_ip = *internal;
    info->mapped_ip = internal;
    info->ext_ip = suggested;
}

static void
test_non_unicast_internal_address_is_rejected_before_nat_mutation(void)
{
	static const char *const invalid_addresses[] = {
		"0.0.0.0",
		"0.1.2.3",
		"127.0.0.1",
		"224.0.0.1",
		"255.255.255.255",
		"240.0.0.1"
	};
	struct in6_addr internal, peer, suggested;
	pcp_info_t info;
	size_t i;

	set_v4mapped(&peer, "198.51.100.6");
	set_v4mapped(&suggested, "203.0.113.77");
	for (i = 0; i < sizeof(invalid_addresses) / sizeof(invalid_addresses[0]); i++) {
		set_v4mapped(&internal, invalid_addresses[i]);
		init_info(&info, &internal, &peer, &suggested, 32081);
		info.flowp_present = 1;
		info.dscp_up = 24;
		info.dscp_down = 46;
		reset_mocks();
		errno = 0;
		assert(CreatePCPPeer_NAT(&info) == PCP_ERR_MALFORMED_REQUEST);
		assert(errno == EINVAL);
		assert(mock_conntrack_calls == 0);
		assert(mock_dscp_add_calls == 0);
		assert(mock_add_calls == 0);
		assert(mock_rollback_calls == 0);
	}
}

static void
test_non_unicast_remote_peer_is_rejected_before_nat_mutation(void)
{
	static const char *const invalid_peers[] = {
		"0.0.0.0",
		"0.1.2.3",
		"127.0.0.1",
		"224.0.0.1",
		"255.255.255.255",
		"240.0.0.1"
	};
	struct in6_addr internal, peer, suggested;
	pcp_info_t info;
	size_t i;

	set_v4mapped(&internal, "192.0.2.10");
	set_v4mapped(&suggested, "203.0.113.77");
	for (i = 0; i < sizeof(invalid_peers) / sizeof(invalid_peers[0]); i++) {
		set_v4mapped(&peer, invalid_peers[i]);
		init_info(&info, &internal, &peer, &suggested, 32080);
		info.flowp_present = 1;
		info.dscp_up = 24;
		info.dscp_down = 46;
		reset_mocks();
		errno = 0;
		assert(CreatePCPPeer_NAT(&info) == PCP_ERR_MALFORMED_REQUEST);
		assert(errno == EINVAL);
		assert(mock_conntrack_calls == 0);
		assert(mock_dscp_add_calls == 0);
		assert(mock_add_calls == 0);
		assert(mock_rollback_calls == 0);
	}
}

static void test_peer_zero_lifetime_rejects_before_flowp_mutation(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 32029);
    info.lifetime = 0;
    info.flowp_present = 1;
    info.dscp_up = 24;
    info.dscp_down = 46;

    reset_mocks();
    errno = 0;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_NO_RESOURCES);
    assert(errno == EINVAL);
    assert(mock_conntrack_calls == 0);
    assert(mock_dscp_add_calls == 0);
    assert(mock_add_calls == 0);
    assert(mock_rollback_calls == 0);
}


static void test_flowp_state_does_not_leak_between_requests(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");

    init_info(&info, &internal, &peer, &suggested, 32030);
    info.flowp_present = 1;
    info.dscp_up = 24;
    reset_mocks();
    assert(CreatePCPPeer_NAT(&info) == PCP_SUCCESS);
    assert(mock_dscp_add_calls == 1);
    assert(mock_rollback_calls == 0);

    init_info(&info, &internal, &peer, &suggested, 32031);
    reset_mocks();
    mock_add_result = -1;
    mock_add_errno = ENOSPC;
    errno = 0;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_NO_RESOURCES);
    assert(errno == ENOSPC);
    assert(mock_dscp_add_calls == 0);
    assert(mock_rollback_calls == 0);
}


static void test_peer_zero_lifetime_is_rejected_without_mapping_checks(void)
{
    struct in6_addr internal, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&suggested, "203.0.113.77");
    init_validation_info(&info, &internal, &suggested);
    info.lifetime = 0;
    mock_external_address_checks = 0;

    errno = 0;
    assert(ValidatePCPMsg(&info) == 0);
    assert(info.result_code == PCP_ERR_MALFORMED_REQUEST);
    assert(errno == EINVAL);
    assert(mock_external_address_checks == 0);
}

static void test_peer_remote_port_zero_is_rejected(void)
{
    struct in6_addr internal, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&suggested, "203.0.113.77");
    init_validation_info(&info, &internal, &suggested);
    info.peer_port = 0;

    errno = 0;
    assert(ValidatePCPMsg(&info) == 0);
    assert(info.result_code == PCP_ERR_MALFORMED_REQUEST);
    assert(errno == EINVAL);
}

static void test_peer_zero_protocol_and_internal_port_are_rejected(void)
{
    struct in6_addr internal, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&suggested, "203.0.113.77");
    init_validation_info(&info, &internal, &suggested);
    info.protocol = 0;
    info.int_port = 0;

    errno = 0;
    assert(ValidatePCPMsg(&info) == 0);
    assert(info.result_code == PCP_ERR_MALFORMED_REQUEST);
    assert(errno == EINVAL);
}

static void test_peer_zero_internal_port_is_rejected(void)
{
    struct in6_addr internal, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&suggested, "203.0.113.77");
    init_validation_info(&info, &internal, &suggested);
    info.int_port = 0;

    errno = 0;
    assert(ValidatePCPMsg(&info) == 0);
    assert(info.result_code == PCP_ERR_MALFORMED_REQUEST);
    assert(errno == EINVAL);
}

static void test_peer_nonzero_remote_port_is_accepted(void)
{
    struct in6_addr internal, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&suggested, "203.0.113.77");
    init_validation_info(&info, &internal, &suggested);

    errno = 0;
    assert(ValidatePCPMsg(&info) == 1);
    assert(info.result_code == PCP_SUCCESS);
    assert(info.peer_port == 443);
    assert(info.desc[0] != 0);
}


static void test_map_prefer_failure_zero_lifetime_is_rejected(void)
{
    struct in6_addr internal, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&suggested, "203.0.113.77");
    init_validation_info(&info, &internal, &suggested);
    info.opcode = PCP_OPCODE_MAP;
    info.pfailure_present = 1;
    info.ext_port = 443;
    info.lifetime = 0;
    mock_external_address_checks = 0;

    assert(ValidatePCPMsg(&info) == 0);
    assert(info.result_code == PCP_ERR_MALFORMED_OPTION);
    assert(mock_external_address_checks == 0);
}

static void test_map_prefer_failure_zero_external_port_is_rejected(void)
{
    struct in6_addr internal, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&suggested, "203.0.113.77");
    init_validation_info(&info, &internal, &suggested);
    info.opcode = PCP_OPCODE_MAP;
    info.pfailure_present = 1;
    info.ext_port = 0;
    info.lifetime = 3600;
    mock_external_address_checks = 0;

    assert(ValidatePCPMsg(&info) == 0);
    assert(info.result_code == PCP_ERR_MALFORMED_OPTION);
    assert(mock_external_address_checks == 0);
}

static void test_map_prefer_failure_nonzero_suggestion_remains_valid(void)
{
    struct in6_addr internal, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&suggested, "203.0.113.77");
    init_validation_info(&info, &internal, &suggested);
    info.opcode = PCP_OPCODE_MAP;
    info.pfailure_present = 1;
    info.ext_port = 443;

    mock_external_address_checks = 0;
    assert(ValidatePCPMsg(&info) == 1);
    assert(info.result_code == PCP_SUCCESS);
    assert(mock_external_address_checks == 1);
}

static void test_map_all_protocols_with_zero_internal_port_remains_valid(void)
{
    struct in6_addr internal, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&suggested, "203.0.113.77");
    init_validation_info(&info, &internal, &suggested);
    info.opcode = PCP_OPCODE_MAP;
    info.protocol = 0;
    info.int_port = 0;

    assert(ValidatePCPMsg(&info) == 1);
    assert(info.result_code == PCP_SUCCESS);
}

static void test_map_zero_peer_port_is_not_rejected(void)
{
    struct in6_addr internal, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&suggested, "203.0.113.77");
    init_validation_info(&info, &internal, &suggested);
    info.opcode = PCP_OPCODE_MAP;
    info.peer_port = 0;

    assert(ValidatePCPMsg(&info) == 1);
    assert(info.result_code == PCP_SUCCESS);
}

static void test_unsupported_peer_protocol_fails_before_nat_mutation(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 32010);
    info.protocol = 132; /* SCTP: this NAT backend only supports TCP/UDP. */

    reset_mocks();
    errno = 0;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_UNSUPP_PROTOCOL);
    assert(errno == EPROTONOSUPPORT);
    assert(mock_conntrack_calls == 0);
    assert(mock_add_calls == 0);
}

#ifdef IPPROTO_UDPLITE
static void test_udplite_peer_protocol_is_rejected_before_nat_mutation(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 32012);
    info.protocol = IPPROTO_UDPLITE;

    reset_mocks();
    errno = 0;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_UNSUPP_PROTOCOL);
    assert(errno == EPROTONOSUPPORT);
    assert(mock_conntrack_calls == 0);
    assert(mock_dscp_add_calls == 0);
    assert(mock_rollback_calls == 0);
    assert(mock_add_calls == 0);
}
#endif

static void test_udp_peer_protocol_remains_supported(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 32011);
    info.protocol = IPPROTO_UDP;

    reset_mocks();
    mock_conntrack_result = 0;
    assert(CreatePCPPeer_NAT(&info) == PCP_SUCCESS);
    assert(mock_conntrack_calls == 1);
    assert(mock_add_calls == 1);
    assert(mock_protocol == IPPROTO_UDP);
}

static void test_ipv4_conntrack_hit_uses_translated_port_when_no_port_suggested(void)
{
    struct in6_addr internal, peer, suggested;
    struct sockaddr_in *external4;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 0);

    reset_mocks();
    mock_conntrack_result = 1;
    external4 = (struct sockaddr_in *)&mock_conntrack_endpoint;
    external4->sin_family = AF_INET;
    assert(inet_pton(AF_INET, "198.51.100.27", &external4->sin_addr) == 1);
    external4->sin_port = htons(45678);

    assert(CreatePCPPeer_NAT(&info) == PCP_SUCCESS);
    assert(mock_add_calls == 1);
    assert(strcmp(mock_external_ip, "198.51.100.27") == 0);
    assert(mock_external_port == 45678);
    assert(mock_remote_port == 443 && mock_internal_port == 8080);
    assert(mock_protocol == IPPROTO_TCP);
    assert(info.ext_port == 45678);
    assert(info.ext_ip == &info.ext_ip_storage);
    assert(IN6_IS_ADDR_V4MAPPED(info.ext_ip));
    assert(info.ext_ip->s6_addr[10] == 0xff);
    assert(info.ext_ip->s6_addr[11] == 0xff);
    assert(memcmp(&info.ext_ip->s6_addr[12], &external4->sin_addr,
                  sizeof(external4->sin_addr)) == 0);
}



static void test_ipv4_conntrack_hit_accepts_matching_suggested_port(void)
{
    struct in6_addr internal, peer, suggested;
    struct sockaddr_in *external4;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 45678);

    reset_mocks();
    mock_conntrack_result = 1;
    external4 = (struct sockaddr_in *)&mock_conntrack_endpoint;
    external4->sin_family = AF_INET;
    assert(inet_pton(AF_INET, "198.51.100.27", &external4->sin_addr) == 1);
    external4->sin_port = htons(45678);

    assert(CreatePCPPeer_NAT(&info) == PCP_SUCCESS);
    assert(mock_add_calls == 1);
    assert(mock_external_port == 45678);
    assert(info.ext_port == 45678);
}

static void test_ipv4_conntrack_hit_rejects_different_suggested_port(void)
{
    struct in6_addr internal, peer, suggested;
    struct sockaddr_in *external4;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 32000);

    reset_mocks();
    mock_conntrack_result = 1;
    external4 = (struct sockaddr_in *)&mock_conntrack_endpoint;
    external4->sin_family = AF_INET;
    assert(inet_pton(AF_INET, "198.51.100.27", &external4->sin_addr) == 1);
    external4->sin_port = htons(45678);

    errno = 0;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_CANNOT_PROVIDE_EXTERNAL);
    assert(errno == EADDRNOTAVAIL);
    assert(mock_conntrack_calls == 1);
    assert(mock_add_calls == 0);
    assert(info.ext_port == 32000);
    assert(info.ext_ip == &suggested);
}

static void test_ipv6_internal_nat_backend_is_rejected(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    assert(inet_pton(AF_INET6, "2001:db8::10", &internal) == 1);
    assert(inet_pton(AF_INET6, "2001:db8::20", &peer) == 1);
    assert(inet_pton(AF_INET6, "2001:db8::30", &suggested) == 1);
    init_info(&info, &internal, &peer, &suggested, 33000);

    reset_mocks();
    errno = 0;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_CANNOT_PROVIDE_EXTERNAL);
    assert(errno == EAFNOSUPPORT);
    assert(mock_conntrack_calls == 0 && mock_add_calls == 0);
    assert(info.ext_ip == &suggested && info.ext_port == 33000);
}

static void test_mixed_ipv4_internal_ipv6_peer_is_rejected(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    assert(inet_pton(AF_INET6, "2001:db8::20", &peer) == 1);
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 33001);

    reset_mocks();
    errno = 0;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_CANNOT_PROVIDE_EXTERNAL);
    assert(errno == EAFNOSUPPORT);
    assert(mock_conntrack_calls == 0 && mock_add_calls == 0);
    assert(info.ext_ip == &suggested && info.ext_port == 33001);
}

static void test_ipv6_external_suggestion_on_conntrack_miss_is_rejected(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    assert(inet_pton(AF_INET6, "2001:db8::30", &suggested) == 1);
    init_info(&info, &internal, &peer, &suggested, 33002);

    reset_mocks();
    mock_conntrack_result = 0;
    errno = 0;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_CANNOT_PROVIDE_EXTERNAL);
    assert(errno == EAFNOSUPPORT);
    assert(mock_conntrack_calls == 1 && mock_add_calls == 0);
    assert(info.ext_ip == &suggested && info.ext_port == 33002);
}

static void test_ipv6_conntrack_endpoint_is_rejected_without_mutation(void)
{
    struct in6_addr internal, peer, suggested, external;
    struct sockaddr_in6 *external6;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    assert(inet_pton(AF_INET6, "2001:db8::42", &external) == 1);
    init_info(&info, &internal, &peer, &suggested, 33003);

    reset_mocks();
    mock_conntrack_result = 1;
    external6 = (struct sockaddr_in6 *)&mock_conntrack_endpoint;
    external6->sin6_family = AF_INET6;
    external6->sin6_addr = external;
    external6->sin6_port = htons(54321);

    errno = 0;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_CANNOT_PROVIDE_EXTERNAL);
    assert(errno == EAFNOSUPPORT);
    assert(mock_conntrack_calls == 1 && mock_add_calls == 0);
    assert(info.ext_ip == &suggested && info.ext_port == 33003);
}

static void test_conntrack_miss_preserves_request_suggestion(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 32001);

    reset_mocks();
    mock_conntrack_result = 0;

    assert(CreatePCPPeer_NAT(&info) == PCP_SUCCESS);
    assert(mock_add_calls == 1);
    assert(strcmp(mock_external_ip, "203.0.113.77") == 0);
    assert(mock_external_port == 32001);
    assert(info.ext_port == 32001);
    assert(info.ext_ip == &suggested);
}

static void test_conntrack_error_and_invalid_results_fail_closed(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");

    init_info(&info, &internal, &peer, &suggested, 32002);
    reset_mocks();
    mock_conntrack_result = -1;
    mock_conntrack_errno = ENOBUFS;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_NETWORK_FAILURE);
    assert(errno == ENOBUFS && mock_add_calls == 0);
    assert(info.ext_ip == &suggested && info.ext_port == 32002);

    init_info(&info, &internal, &peer, &suggested, 32002);
    reset_mocks();
    mock_conntrack_result = 2;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_NETWORK_FAILURE);
    assert(errno == EPROTO && mock_add_calls == 0);
    assert(info.ext_ip == &suggested && info.ext_port == 32002);
}

static void test_unsupported_conntrack_family_is_rejected(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 32003);

    reset_mocks();
    mock_conntrack_result = 1;
    mock_conntrack_endpoint.ss_family = AF_UNIX;

    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_CANNOT_PROVIDE_EXTERNAL);
    assert(errno == EAFNOSUPPORT);
    assert(mock_add_calls == 0);
    assert(info.ext_ip == &suggested && info.ext_port == 32003);
}

static void test_zero_conntrack_external_port_fails_closed(void)
{
    struct in6_addr internal, peer, suggested;
    struct sockaddr_in *external4;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 32004);

    reset_mocks();
    mock_conntrack_result = 1;
    external4 = (struct sockaddr_in *)&mock_conntrack_endpoint;
    external4->sin_family = AF_INET;
    assert(inet_pton(AF_INET, "198.51.100.27", &external4->sin_addr) == 1);
    external4->sin_port = 0;

    errno = 0;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_CANNOT_PROVIDE_EXTERNAL);
    assert(errno == EINVAL);
    assert(mock_conntrack_calls == 1 && mock_add_calls == 0);
    assert(info.ext_ip == &suggested && info.ext_port == 32004);
}

static void test_unspecified_conntrack_external_address_fails_closed(void)
{
    struct in6_addr internal, peer, suggested;
    struct sockaddr_in *external4;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 32005);

    reset_mocks();
    mock_conntrack_result = 1;
    external4 = (struct sockaddr_in *)&mock_conntrack_endpoint;
    external4->sin_family = AF_INET;
    assert(inet_pton(AF_INET, "0.0.0.0", &external4->sin_addr) == 1);
    external4->sin_port = htons(45678);

    errno = 0;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_CANNOT_PROVIDE_EXTERNAL);
    assert(errno == EADDRNOTAVAIL);
    assert(mock_conntrack_calls == 1 && mock_add_calls == 0);
    assert(info.ext_ip == &suggested);
    assert(info.ext_port == 32005);
    assert(memcmp(info.ext_ip, &suggested, sizeof(suggested)) == 0);
}

static void test_non_unicast_conntrack_external_address_is_rejected_before_flowp_mutation(void)
{
    static const char *const invalid_addresses[] = {
        "0.0.0.1",
        "127.0.0.1",
        "224.0.0.1",
        "240.0.0.1",
        "255.255.255.255",
    };
    struct in6_addr internal, peer, suggested;
    struct sockaddr_in *external4;
    pcp_info_t info;
    unsigned int i;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");

    for (i = 0; i < sizeof(invalid_addresses) / sizeof(invalid_addresses[0]); i++) {
        init_info(&info, &internal, &peer, &suggested, 32051);
        info.flowp_present = 1;
        info.dscp_up = 24;
        info.dscp_down = 46;

        reset_mocks();
        mock_conntrack_result = 1;
        external4 = (struct sockaddr_in *)&mock_conntrack_endpoint;
        external4->sin_family = AF_INET;
        assert(inet_pton(AF_INET, invalid_addresses[i], &external4->sin_addr) == 1);
        external4->sin_port = htons(45678);

        errno = 0;
        assert(CreatePCPPeer_NAT(&info) == PCP_ERR_CANNOT_PROVIDE_EXTERNAL);
        assert(errno == EADDRNOTAVAIL);
        assert(mock_conntrack_calls == 1);
        assert(mock_dscp_add_calls == 0);
        assert(mock_add_calls == 0);
        assert(mock_rollback_calls == 0);
    }
}

static void test_zero_suggested_port_uses_internal_port_on_clean_miss(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 0);

    reset_mocks();
    mock_conntrack_result = 0;

    assert(CreatePCPPeer_NAT(&info) == PCP_SUCCESS);
    assert(mock_add_calls == 1);
    assert(mock_external_port == 8080);
    assert(info.ext_port == 8080);
}


static void test_flowp_success_installs_both_directions(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 32020);
    info.flowp_present = 1;
    info.dscp_up = 24;
    info.dscp_down = 46;

    reset_mocks();
    assert(CreatePCPPeer_NAT(&info) == PCP_SUCCESS);
    assert(mock_dscp_add_calls == 2);
    assert(strcmp(mock_dscp_source_ip[0], "192.0.2.10") == 0);
    assert(strcmp(mock_dscp_destination_ip[0], "198.51.100.6") == 0);
    assert(mock_dscp_source_port[0] == 8080);
    assert(mock_dscp_destination_port[0] == 443);
    assert(mock_dscp_values[0] == 24);
    assert(strcmp(mock_dscp_source_ip[1], "198.51.100.6") == 0);
    assert(strcmp(mock_dscp_destination_ip[1], "192.0.2.10") == 0);
    assert(mock_dscp_source_port[1] == 443);
    assert(mock_dscp_destination_port[1] == 8080);
    assert(mock_dscp_values[1] == 46);
    assert(mock_rollback_calls == 0);
    assert(mock_add_calls == 1);
}

static void test_flowp_downstream_failure_rolls_back_only_upstream(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 32021);
    info.flowp_present = 1;
    info.dscp_up = 24;
    info.dscp_down = 46;

    reset_mocks();
    mock_dscp_fail_on_call = 2;
    mock_dscp_errno = ENOSPC;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_NO_RESOURCES);
    assert(mock_dscp_add_calls == 2);
    assert(mock_rollback_calls == 1);
    assert(mock_rollback_upstream == 1);
    assert(mock_rollback_downstream == 0);
    assert(mock_rollback_dscp_up == 24);
    assert(mock_rollback_dscp_down == 46);
    assert(strcmp(mock_rollback_internal_ip, "192.0.2.10") == 0);
    assert(strcmp(mock_rollback_peer_ip, "198.51.100.6") == 0);
    assert(mock_rollback_internal_port == 8080);
    assert(mock_rollback_peer_port == 443);
    assert(mock_rollback_protocol == IPPROTO_TCP);
    assert(mock_add_calls == 0);
    assert(errno == ENOSPC);
}

static void test_flowp_upstream_failure_does_not_remove_preexisting_rules(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 32022);
    info.flowp_present = 1;
    info.dscp_up = 24;

    reset_mocks();
    mock_dscp_fail_on_call = 1;
    mock_dscp_errno = EIO;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_NO_RESOURCES);
    assert(mock_dscp_add_calls == 1);
    assert(mock_rollback_calls == 0);
    assert(mock_add_calls == 0);
    assert(errno == EIO);
}

static void test_flowp_snat_failure_rolls_back_both_directions(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 32023);
    info.flowp_present = 1;
    info.dscp_up = 24;
    info.dscp_down = 46;

    reset_mocks();
    mock_add_result = -1;
    mock_add_errno = EADDRINUSE;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_NO_RESOURCES);
    assert(mock_dscp_add_calls == 2);
    assert(mock_add_calls == 1);
    assert(mock_rollback_calls == 1);
    assert(mock_rollback_upstream == 1);
    assert(mock_rollback_downstream == 1);
    assert(errno == EADDRINUSE);
}

static void test_flowp_rollback_failure_preserves_original_errno(void)
{
    struct in6_addr internal, peer, suggested;
    pcp_info_t info;

    set_v4mapped(&internal, "192.0.2.10");
    set_v4mapped(&peer, "198.51.100.6");
    set_v4mapped(&suggested, "203.0.113.77");
    init_info(&info, &internal, &peer, &suggested, 32024);
    info.flowp_present = 1;
    info.dscp_up = 24;
    info.dscp_down = 46;

    reset_mocks();
    mock_dscp_fail_on_call = 2;
    mock_dscp_errno = ENOSPC;
    mock_rollback_result = -1;
    mock_rollback_errno = EIO;
    assert(CreatePCPPeer_NAT(&info) == PCP_ERR_NO_RESOURCES);
    assert(mock_rollback_calls == 1);
    assert(errno == ENOSPC);
}

int main(void)
{
    test_flowp_success_installs_both_directions();
    test_flowp_downstream_failure_rolls_back_only_upstream();
    test_flowp_upstream_failure_does_not_remove_preexisting_rules();
    test_flowp_snat_failure_rolls_back_both_directions();
    test_flowp_rollback_failure_preserves_original_errno();
    test_non_unicast_internal_address_is_rejected_before_nat_mutation();
    test_non_unicast_remote_peer_is_rejected_before_nat_mutation();
    test_peer_zero_lifetime_rejects_before_flowp_mutation();
    test_flowp_state_does_not_leak_between_requests();
    test_peer_zero_lifetime_is_rejected_without_mapping_checks();
    test_peer_remote_port_zero_is_rejected();
    test_peer_zero_protocol_and_internal_port_are_rejected();
    test_peer_zero_internal_port_is_rejected();
    test_peer_nonzero_remote_port_is_accepted();
    test_map_prefer_failure_zero_lifetime_is_rejected();
    test_map_prefer_failure_zero_external_port_is_rejected();
    test_map_prefer_failure_nonzero_suggestion_remains_valid();
    test_map_all_protocols_with_zero_internal_port_remains_valid();
    test_map_zero_peer_port_is_not_rejected();
    test_unsupported_peer_protocol_fails_before_nat_mutation();
#ifdef IPPROTO_UDPLITE
    test_udplite_peer_protocol_is_rejected_before_nat_mutation();
#endif
    test_udp_peer_protocol_remains_supported();
    test_ipv4_conntrack_hit_uses_translated_port_when_no_port_suggested();
    test_ipv4_conntrack_hit_accepts_matching_suggested_port();
    test_ipv4_conntrack_hit_rejects_different_suggested_port();
    test_ipv6_internal_nat_backend_is_rejected();
    test_mixed_ipv4_internal_ipv6_peer_is_rejected();
    test_ipv6_external_suggestion_on_conntrack_miss_is_rejected();
    test_ipv6_conntrack_endpoint_is_rejected_without_mutation();
    test_conntrack_miss_preserves_request_suggestion();
    test_conntrack_error_and_invalid_results_fail_closed();
    test_unsupported_conntrack_family_is_rejected();
    test_zero_conntrack_external_port_fails_closed();
    test_unspecified_conntrack_external_address_fails_closed();
    test_non_unicast_conntrack_external_address_is_rejected_before_flowp_mutation();
    test_zero_suggested_port_uses_internal_port_on_clean_miss();
    puts("MiniUPnP production PCP PEER conntrack endpoint integration: PASS");
    return 0;
}
"""


def main() -> None:
    functions = "\n\n".join(
        (
            extract_function("static void FillSA("),
            extract_function("static const char* inet_satop("),
            extract_function(
                "static int CreatePCPPeer_NAT(",
                "static void CreatePCPPeer(",
            ),
            extract_function("static int ValidatePCPMsg("),
        )
    )
    with tempfile.TemporaryDirectory(prefix="miniupnpd-pcp-peer-endpoint-") as directory:
        temp = Path(directory)
        c_file = temp / "pcp_peer_endpoint_integration.c"
        executable = temp / "pcp_peer_endpoint_integration"
        c_file.write_text(C_PRELUDE + "\n" + functions + "\n" + C_TESTS)
        command = [
            "cc",
            "-std=gnu89",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-Wno-incompatible-pointer-types",
            "-fsanitize=address,undefined",
            "-fno-omit-frame-pointer",
            "-I",
            str(BASE),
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
