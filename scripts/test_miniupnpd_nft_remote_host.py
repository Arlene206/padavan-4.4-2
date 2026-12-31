#!/usr/bin/env python3
"""Compile and exercise the production nftables DNAT RemoteHost matcher."""
from pathlib import Path
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
NFT_SOURCE = (BASE / "netfilter_nft/nftnlrdr.c").read_text()
MISC_SOURCE = (BASE / "netfilter_nft/nftnlrdr_misc.c").read_text()


def function_body(source: str, signature: str) -> str:
    pos = source.index(signature)
    brace = source.index("{", pos)
    depth = 0
    state = "code"
    index = brace
    while index < len(source):
        char = source[index]
        next_char = source[index + 1] if index + 1 < len(source) else ""
        if state == "code":
            if char == '"':
                state = "string"
            elif char == "'":
                state = "char"
            elif char == "/" and next_char == "*":
                state = "block"
                index += 1
            elif char == "/" and next_char == "/":
                state = "line"
                index += 1
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[brace:index + 1]
        elif state in ("string", "char"):
            if char == "\\":
                index += 1
            elif state == "string" and char == '"':
                state = "code"
            elif state == "char" and char == "'":
                state = "code"
        elif state == "block" and char == "*" and next_char == "/":
            state = "code"
            index += 1
        elif state == "line" and char == "\n":
            state = "code"
        index += 1
    raise AssertionError("unterminated function: " + signature)


dnat_body = function_body(MISC_SOURCE, "rule_set_dnat(uint8_t family")
add_body = function_body(NFT_SOURCE, "add_redirect_rule2(const char * ifname")
compact_add = " ".join(add_body.split())
assert "UNUSED(rhost);" not in add_body
assert "inet_pton(AF_INET, rhost, &remote_host) != 1" in compact_add
assert "remote_addr = remote_host.s_addr;" in compact_add
assert "rule_set_dnat(NFPROTO_IPV4, ifname, proto, remote_addr, eport," in compact_add

PREAMBLE = r"""
#include <assert.h>
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <netinet/udp.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NFPROTO_IPV4 2
#define NFT_RULE_ATTR_TABLE 1
#define NFT_RULE_ATTR_CHAIN 2
#define NFT_RULE_ATTR_FAMILY 3
#define NFT_RULE_ATTR_USERDATA 4
#define NFT_RULE_ATTR_HANDLE 5
#define NFT_META_IIF 1
#define NFT_REG_1 1
#define NFT_PAYLOAD_NETWORK_HEADER 1
#define NFT_PAYLOAD_TRANSPORT_HEADER 2
#define NFT_CMP_EQ 0
#define NFT_NAT_DNAT 1
#define NFT_TABLE_NAT "nat"
#define UNUSED(value) ((void)(value))

struct nft_rule { int marker; };
const char *miniupnpd_nft_nat_chain = "miniupnpd";
static int expression_sequence;
static int pending_source_payload;
static int source_match_count;
static int source_match_sequence;
static int nat_sequence;
static in_addr_t observed_source;

static int miniupnpd_nft_family_is_supported(uint8_t family)
{
    return family == NFPROTO_IPV4;
}
static int miniupnpd_nft_protocol_is_supported(uint8_t proto)
{
    return proto == IPPROTO_TCP || proto == IPPROTO_UDP;
}
static int resolve_nft_ifindex(const char *ifname, uint32_t *if_idx)
{
    (void)ifname;
    *if_idx = 1;
    return 0;
}
static struct nft_rule *nft_rule_alloc(void)
{
    return calloc(1, sizeof(struct nft_rule));
}
static struct nft_rule *nft_rule_allocation_failed(void)
{
    errno = ENOMEM;
    return NULL;
}
static struct nft_rule *nft_rule_free_error(struct nft_rule *rule)
{
    free(rule);
    if (errno == 0)
        errno = ENOMEM;
    return NULL;
}
static void nft_rule_attr_set(struct nft_rule *rule, uint16_t attr,
                              const char *value)
{
    (void)rule; (void)attr; (void)value;
}
/* Production builders use libnftnl's typed string setter. Route it to
 * this harness's equivalent attribute sink so both APIs share the mock. */
#define nft_rule_attr_set_str nft_rule_attr_set
static void nft_rule_attr_set_u32(struct nft_rule *rule, uint16_t attr,
                                  uint32_t value)
{
    (void)rule; (void)attr; (void)value;
}
static void nft_rule_attr_set_u64(struct nft_rule *rule, uint16_t attr,
                                  uint64_t value)
{
    (void)rule; (void)attr; (void)value;
}
static void nft_rule_attr_set_data(struct nft_rule *rule, uint16_t attr,
                                   const void *data, uint32_t length)
{
    (void)rule; (void)attr; (void)data; (void)length;
}
static int expr_add_meta(struct nft_rule *rule, uint32_t key, uint32_t reg)
{
    (void)rule; (void)key; (void)reg;
    ++expression_sequence;
    return 0;
}
static int expr_add_payload(struct nft_rule *rule, uint32_t base,
                            uint32_t reg, uint32_t offset, uint32_t length)
{
    (void)rule; (void)reg; (void)length;
    ++expression_sequence;
    pending_source_payload =
        base == NFT_PAYLOAD_NETWORK_HEADER &&
        offset == offsetof(struct iphdr, saddr);
    return 0;
}
static int expr_add_cmp(struct nft_rule *rule, uint32_t reg, uint32_t op,
                        const void *data, uint32_t length)
{
    (void)rule; (void)reg; (void)op;
    ++expression_sequence;
    if (pending_source_payload) {
        assert(length == sizeof(observed_source));
        memcpy(&observed_source, data, sizeof(observed_source));
        ++source_match_count;
        source_match_sequence = expression_sequence;
    }
    pending_source_payload = 0;
    return 0;
}
static int expr_add_nat(struct nft_rule *rule, uint32_t type, uint32_t family,
                        in_addr_t address, uint32_t port, uint32_t flags)
{
    (void)rule; (void)type; (void)family; (void)address; (void)port; (void)flags;
    ++expression_sequence;
    nat_sequence = expression_sequence;
    return 0;
}
"""

C_SOURCE = PREAMBLE + """
struct nft_rule *rule_set_dnat(uint8_t family, const char *ifname,
                               uint8_t proto, in_addr_t rhost,
                               unsigned short eport, in_addr_t ihost,
                               uint32_t iport, const char *descr,
                               const char *handle)
""" + dnat_body + r"""

static void reset_observations(void)
{
    expression_sequence = 0;
    pending_source_payload = 0;
    source_match_count = 0;
    source_match_sequence = 0;
    nat_sequence = 0;
    observed_source = 0;
}

static void test_specific_remote_host_is_matched_before_dnat(void)
{
    struct nft_rule *rule;
    in_addr_t remote = inet_addr("192.0.2.44");
    reset_observations();
    rule = rule_set_dnat(NFPROTO_IPV4, "wan0", IPPROTO_TCP, remote,
                         4567, inet_addr("192.168.1.9"), 8080, "test", NULL);
    assert(rule != NULL);
    assert(source_match_count == 1 && observed_source == remote);
    assert(source_match_sequence > 0 && source_match_sequence < nat_sequence);
    free(rule);
}

static void test_wildcard_remote_host_adds_no_source_match(void)
{
    struct nft_rule *rule;
    reset_observations();
    rule = rule_set_dnat(NFPROTO_IPV4, "wan0", IPPROTO_UDP, 0,
                         4567, inet_addr("192.168.1.9"), 8080, "test", NULL);
    assert(rule != NULL);
    assert(source_match_count == 0);
    assert(nat_sequence > 0);
    free(rule);
}

int main(void)
{
    test_specific_remote_host_is_matched_before_dnat();
    test_wildcard_remote_host_adds_no_source_match();
    puts("MiniUPnP nftables RemoteHost DNAT matcher: PASS");
    return 0;
}
"""


def main() -> None:
    with tempfile.TemporaryDirectory(prefix="miniupnp-nft-remote-host-") as temp:
        c_path = Path(temp) / "nft_remote_host.c"
        binary_path = Path(temp) / "nft_remote_host"
        c_path.write_text(C_SOURCE)
        subprocess.run(
            [
                os.environ.get("CC", "cc"),
                "-std=gnu89",
                "-Wall",
                "-Wextra",
                "-Werror",
                "-fsanitize=address,undefined",
                "-fno-omit-frame-pointer",
                str(c_path),
                "-o",
                str(binary_path),
            ],
            check=True,
            cwd=ROOT,
        )
        env = os.environ.copy()
        env["ASAN_OPTIONS"] = "detect_leaks=1:abort_on_error=1"
        env["UBSAN_OPTIONS"] = "halt_on_error=1"
        subprocess.run([str(binary_path)], check=True, cwd=ROOT, env=env)


if __name__ == "__main__":
    main()
