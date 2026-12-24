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

#define ENABLE_UPNPPINHOLE 1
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

static int mock_pinhole_uid = -1;
static int mock_pinhole_info_result;
static int mock_pinhole_delete_result;
static int mock_pinhole_uid_calls;
static int mock_pinhole_info_calls;
static int mock_pinhole_delete_calls;
static unsigned short mock_pinhole_internal_port = 8080;
static char mock_pinhole_desc[64] = "PCP MAP nonce";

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
    test_map_delete_preserves_zero_external_address();
    test_map_delete_echoes_ignored_nonzero_external_address();
    test_ipv6_map_delete_preserves_ignored_external_address();
    test_nonzero_lifetime_map_still_resolves_external_address();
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



def assert_firewall_delete_log_port_is_initialized() -> None:
    """The shared MAP deletion log must not read an unset IPv6 external port."""
    source = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/pcpserver.c").read_text()
    signature = "static void DeletePCPMap("
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    state = "code"
    quote = ""
    escaped = False
    end = opening
    while end < len(source):
        char = source[end]
        next_char = source[end + 1] if end + 1 < len(source) else ""
        if state == "line":
            if char == "\\n":
                state = "code"
        elif state == "block":
            if char == "*" and next_char == "/":
                state = "code"
                end += 1
        elif state == "string":
            if escaped:
                escaped = False
            elif char == "\\\\":
                escaped = True
            elif char == quote:
                state = "code"
        elif char == "/" and next_char == "/":
            state = "line"
            end += 1
        elif char == "/" and next_char == "*":
            state = "block"
            end += 1
        elif char in ("'", '"'):
            state = "string"
            quote = char
        elif char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                break
        end += 1
    body = source[start:end + 1]
    lookup = body.index("upnp_get_pinhole_info(")
    delete_call = body.index("r = upnp_delete_inboundpinhole(uid);", lookup)
    assignment = body.rfind("eport2 = iport2;", lookup, delete_call)
    assert assignment >= lookup, (
        "IPv6 PCP MAP deletion must initialize the port used by the shared success log"
    )

def main() -> None:
    production = "\n\n".join(
        (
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
