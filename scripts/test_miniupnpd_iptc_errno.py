#!/usr/bin/env python3
"""Compile production IPTC helpers against both handle APIs with errno-clobbering mocks."""

from pathlib import Path
import os
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
MINIUPNPD = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
SOURCE = (MINIUPNPD / "netfilter/iptcrdr.c").read_text()


def extract_function(signature: str, declaration: str = "static int") -> str:
    signature_at = SOURCE.index(signature)
    declaration_at = SOURCE.rfind(declaration, 0, signature_at)
    if declaration_at < 0 or SOURCE[declaration_at:signature_at].strip() != declaration:
        raise AssertionError("could not locate " + declaration + " declaration: " + signature)

    brace_at = SOURCE.index("{", signature_at)
    depth = 0
    state = "code"
    index = brace_at
    while index < len(SOURCE):
        char = SOURCE[index]
        next_char = SOURCE[index + 1] if index + 1 < len(SOURCE) else ""
        if state == "code":
            if char == '"':
                state = "string"
            elif char == "'":
                state = "char"
            elif char == "/" and next_char == "*":
                state = "block_comment"
                index += 1
            elif char == "/" and next_char == "/":
                state = "line_comment"
                index += 1
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return SOURCE[declaration_at:index + 1]
        elif state in ("string", "char"):
            if char == "\\":
                index += 1
            elif state == "string" and char == '"':
                state = "code"
            elif state == "char" and char == "'":
                state = "code"
        elif state == "block_comment":
            if char == "*" and next_char == "/":
                state = "code"
                index += 1
        elif state == "line_comment" and char == "\n":
            state = "code"
        index += 1
    raise AssertionError("unterminated function: " + signature)


DELETE_HELPER = extract_function(
    "delete_rule_and_commit(unsigned int index, IPTC_HANDLE h,"
)
INSERT_HELPER = extract_function(
    "insert_rule_and_commit(unsigned int index, const struct ipt_entry *entry,"
)
APPEND_HELPER = extract_function(
    "iptc_init_verify_and_append(const char * table,"
)

INDEXED_GETTER = extract_function(
    "get_redirect_rule_by_index(int index,", "int"
)
INDEXED_PEER_GETTER = extract_function(
    "get_peer_rule_by_index(int index,", "int"
)

INDEXED_PREAMBLE = r"""
#include <arpa/inet.h>
#include <assert.h>
#include <errno.h>
#include <netinet/in.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <syslog.h>
#include "miniupnpd_peer_rule_policy.h"
#include "miniupnpd_peer_metadata_policy.h"
#include "netfilter/miniupnpd_redirect_desc_policy.h"
static struct miniupnpd_peer_metadata *peer_metadata_list;
/*
 * Standalone test unit: mirror the public prototype from commonrdr.h without
 * including generated config.h (which is created only by the firmware build).
 */
int get_redirect_rule_by_index(int index,
                               char *ifname, unsigned short *eport,
                               char *iaddr, int iaddrlen,
                               unsigned short *iport, int *proto,
                               char *desc, int desclen,
                               char *rhost, int rhostlen,
                               unsigned int *timestamp,
                               u_int64_t *packets, u_int64_t *bytes);
int get_peer_rule_by_index(int index,
                           char *ifname, unsigned short *eport,
                           char *iaddr, int iaddrlen, unsigned short *iport,
                           int *proto, char *desc, int desclen,
                           char *rhost, int rhostlen, unsigned short *rport,
                           unsigned int *timestamp,
                           u_int64_t *packets, u_int64_t *bytes,
                           struct miniupnpd_peer_rule_key *peer_key);

#define IPT_FUNCTION_MAXNAMELEN 29
#define UNUSED(value) ((void)(value))

struct mock_iptc_handle { int marker; };
typedef struct mock_iptc_handle *IPTC_HANDLE;
struct ipt_tcp {
    uint16_t spts[2], dpts[2];
    uint8_t option, flg_mask, flg_cmp, invflags;
};
struct ipt_udp {
    uint16_t spts[2], dpts[2];
    uint8_t invflags;
};
struct ipt_entry_match {
    union {
        struct {
            uint16_t match_size;
            char name[IPT_FUNCTION_MAXNAMELEN];
            uint8_t revision;
        } user;
        struct { uint16_t match_size; } kernel;
    } u;
    unsigned char data[0];
};
struct ip_nat_multi_range {
    unsigned int rangesize;
    struct {
        uint32_t min_ip, max_ip;
        union { uint16_t all; } min, max;
    } range[1];
};
struct ipt_entry_target {
    union {
        struct {
            uint16_t target_size;
            char name[IPT_FUNCTION_MAXNAMELEN];
            uint8_t revision;
        } user;
        struct { uint16_t target_size; } kernel;
    } u;
    unsigned char data[0];
};
struct ipt_entry {
    struct {
        uint8_t proto;
        struct in_addr src, dst, smsk, dmsk;
        uint8_t flags, invflags;
    } ip;
    unsigned int target_offset, next_offset;
    struct { uint64_t pcnt, bcnt; } counters;
    unsigned char elems[sizeof(struct ipt_entry_match) + sizeof(struct ipt_tcp)];
    unsigned char target_storage[sizeof(struct ipt_entry_target) +
                                 sizeof(struct ip_nat_multi_range) + 4];
};

static struct mock_iptc_handle mock_handle;
static struct ipt_entry mock_rules[4];
static int mock_rule_count;
static int mock_init_ok, mock_init_errno;
static int mock_chain_ok, mock_chain_errno;
static int mock_first_errno, mock_next_errno;
static int mock_init_calls, mock_chain_calls, mock_first_calls, mock_next_calls;
static int mock_free_calls, mock_log_calls;
const char *miniupnpd_nat_chain = "miniupnpd";
const char *miniupnpd_nat_postrouting_chain = "miniupnpd-postrouting";

#ifdef IPTABLES_143
const struct ipt_entry *iptc_first_rule(const char *, IPTC_HANDLE);
const struct ipt_entry *iptc_next_rule(const struct ipt_entry *, IPTC_HANDLE);
void iptc_free(IPTC_HANDLE);
#else
const struct ipt_entry *iptc_first_rule(const char *, IPTC_HANDLE *);
const struct ipt_entry *iptc_next_rule(const struct ipt_entry *, IPTC_HANDLE *);
void iptc_free(IPTC_HANDLE *);
#endif
IPTC_HANDLE iptc_init(const char *);
int iptc_is_chain(const char *, IPTC_HANDLE);
const char *iptc_strerror(int);
void syslog(int, const char *, ...);
void snprintip(char *, int, unsigned int);
void get_redirect_desc(unsigned short, int, char *, int, unsigned int *);

static void reset_indexed_mocks(void)
{
    miniupnpd_peer_metadata_clear(&peer_metadata_list);
    mock_handle.marker = 0x49505443;
    memset(mock_rules, 0, sizeof(mock_rules));
    mock_rule_count = 0;
    mock_init_ok = 1;
    mock_init_errno = 0;
    mock_chain_ok = 1;
    mock_chain_errno = 0;
    mock_first_errno = 0;
    mock_next_errno = 0;
    mock_init_calls = 0;
    mock_chain_calls = 0;
    mock_first_calls = 0;
    mock_next_calls = 0;
    mock_free_calls = 0;
    mock_log_calls = 0;
}

static void set_redirect_rule(int index, unsigned short external_port,
                              unsigned short internal_port, int protocol)
{
    struct ipt_entry *entry = &mock_rules[index];
    struct ipt_entry_match *match;
    struct ipt_entry_target *target;
    struct ip_nat_multi_range *range;

    memset(entry, 0, sizeof(*entry));
    entry->ip.proto = (uint8_t)protocol;
    entry->target_offset = (unsigned int)offsetof(struct ipt_entry, target_storage);
    match = (struct ipt_entry_match *)&entry->elems;
    strcpy(match->u.user.name, protocol == IPPROTO_TCP ? "tcp" : "udp");
    if (protocol == IPPROTO_TCP)
        ((struct ipt_tcp *)match->data)->dpts[0] = external_port;
    else
        ((struct ipt_udp *)match->data)->dpts[0] = external_port;
    target = (struct ipt_entry_target *)entry->target_storage;
    range = (struct ip_nat_multi_range *)&target->data[0];
    range->range[0].min_ip = htonl(0xc0000201U);
    range->range[0].min.all = htons(internal_port);
    entry->counters.pcnt = 17;
    entry->counters.bcnt = 1234;
}

static int lookup_indexed_rule(int index, unsigned short *external_port,
                               char *internal_address,
                               unsigned short *internal_port, int *protocol)
{
    char description[64] = { 0 };
    char remote_host[16] = { 0 };
    unsigned int timestamp = 0;

    return get_redirect_rule_by_index(index, NULL, external_port,
                                      internal_address, 16, internal_port,
                                      protocol, description, sizeof(description),
                                      remote_host, sizeof(remote_host),
                                      &timestamp, NULL, NULL);
}

static void set_peer_rule(int index, unsigned short external_port,
                          unsigned short internal_port,
                          unsigned short remote_port, int protocol)
{
    struct ipt_entry *entry = &mock_rules[index];
    struct ipt_entry_match *match;
    struct ipt_entry_target *target;
    struct ip_nat_multi_range *range;

    memset(entry, 0, sizeof(*entry));
    entry->ip.proto = (uint8_t)protocol;
    entry->ip.src.s_addr = inet_addr("192.0.2.10");
    entry->ip.dst.s_addr = inet_addr("198.51.100.20");
    entry->ip.smsk.s_addr = INADDR_NONE;
    entry->ip.dmsk.s_addr = INADDR_NONE;
    entry->target_offset = (unsigned int)offsetof(struct ipt_entry, target_storage);
    match = (struct ipt_entry_match *)&entry->elems;
    match->u.user.match_size = sizeof(*match) +
        (protocol == IPPROTO_TCP ? sizeof(struct ipt_tcp) : sizeof(struct ipt_udp));
    strcpy(match->u.user.name, protocol == IPPROTO_TCP ? "tcp" : "udp");
    if (protocol == IPPROTO_TCP) {
        struct ipt_tcp *info = (struct ipt_tcp *)match->data;
        info->spts[0] = info->spts[1] = internal_port;
        info->dpts[0] = info->dpts[1] = remote_port;
    } else {
        struct ipt_udp *info = (struct ipt_udp *)match->data;
        info->spts[0] = info->spts[1] = internal_port;
        info->dpts[0] = info->dpts[1] = remote_port;
    }
    target = (struct ipt_entry_target *)entry->target_storage;
    target->u.user.target_size = sizeof(*target) + sizeof(struct ip_nat_multi_range);
    strcpy(target->u.user.name, "SNAT");
    range = (struct ip_nat_multi_range *)&target->data[0];
    range->rangesize = 1;
    range->range[0].min_ip = inet_addr("203.0.113.9");
    range->range[0].max_ip = inet_addr("203.0.113.9");
    range->range[0].min.all = htons(external_port);
    range->range[0].max.all = htons(external_port);
    entry->next_offset = entry->target_offset + target->u.user.target_size;
    entry->counters.pcnt = 23;
    entry->counters.bcnt = 4567;
}

/*
 * Model an otherwise exact SNAT rule with an additional xtables match between
 * the protocol match and SNAT target. The PEER reader must not treat it as its
 * single-match rule shape.
 */
static void add_unrecognized_match_padding(int index)
{
    struct ipt_entry *entry = &mock_rules[index];
    struct ipt_entry_target *target =
        (struct ipt_entry_target *)entry->target_storage;
    size_t target_size = target->u.user.target_size;

    memmove(entry->target_storage + 4, entry->target_storage, target_size);
    memset(entry->target_storage, 0, 4);
    entry->target_offset += 4;
    entry->next_offset += 4;
}


IPTC_HANDLE iptc_init(const char *table)
{
    assert(table != NULL && strcmp(table, "nat") == 0);
    ++mock_init_calls;
    if (!mock_init_ok) {
        errno = mock_init_errno;
        return NULL;
    }
    return &mock_handle;
}

int iptc_is_chain(const char *chain, IPTC_HANDLE handle)
{
    assert(chain != NULL &&
           (strcmp(chain, miniupnpd_nat_chain) == 0 ||
            strcmp(chain, miniupnpd_nat_postrouting_chain) == 0));
    assert(handle == &mock_handle);
    ++mock_chain_calls;
    if (!mock_chain_ok) {
        errno = mock_chain_errno;
        return 0;
    }
    return 1;
}

#ifdef IPTABLES_143
const struct ipt_entry *iptc_first_rule(const char *chain, IPTC_HANDLE handle)
#else
const struct ipt_entry *iptc_first_rule(const char *chain, IPTC_HANDLE *handle)
#endif
{
    assert(chain != NULL &&
           (strcmp(chain, miniupnpd_nat_chain) == 0 ||
            strcmp(chain, miniupnpd_nat_postrouting_chain) == 0));
#ifdef IPTABLES_143
    assert(handle == &mock_handle);
#else
    assert(handle != NULL && *handle == &mock_handle);
#endif
    ++mock_first_calls;
    if (mock_first_errno != 0) {
        errno = mock_first_errno;
        return NULL;
    }
    return mock_rule_count > 0 ? &mock_rules[0] : NULL;
}

#ifdef IPTABLES_143
const struct ipt_entry *iptc_next_rule(const struct ipt_entry *entry, IPTC_HANDLE handle)
#else
const struct ipt_entry *iptc_next_rule(const struct ipt_entry *entry, IPTC_HANDLE *handle)
#endif
{
    int index;
    assert(entry >= &mock_rules[0] && entry < &mock_rules[mock_rule_count]);
#ifdef IPTABLES_143
    assert(handle == &mock_handle);
#else
    assert(handle != NULL && *handle == &mock_handle);
#endif
    ++mock_next_calls;
    if (mock_next_errno != 0) {
        errno = mock_next_errno;
        return NULL;
    }
    index = (int)(entry - mock_rules);
    return index + 1 < mock_rule_count ? &mock_rules[index + 1] : NULL;
}

void iptc_free(
#ifdef IPTABLES_143
    IPTC_HANDLE handle
#else
    IPTC_HANDLE *handle
#endif
)
{
#ifdef IPTABLES_143
    assert(handle == &mock_handle);
#else
    assert(handle != NULL && *handle == &mock_handle);
    *handle = NULL;
#endif
    ++mock_free_calls;
    errno = EBUSY;
}

const char *iptc_strerror(int error)
{
    (void)error;
    errno = ECHILD;
    return "mock IPTC error";
}

void syslog(int priority, const char *format, ...)
{
    (void)priority;
    (void)format;
    ++mock_log_calls;
    errno = ECHILD;
}

void snprintip(char *destination, int length, unsigned int address)
{
    if (destination == NULL || length <= 0)
        return;
    snprintf(destination, (size_t)length, "%u.%u.%u.%u",
             (address >> 24) & 255U, (address >> 16) & 255U,
             (address >> 8) & 255U, address & 255U);
}

void get_redirect_desc(unsigned short external_port, int protocol,
                       char *description, int description_length,
                       unsigned int *timestamp)
{
    (void)external_port;
    (void)protocol;
    if (description != NULL && description_length > 0)
        snprintf(description, (size_t)description_length, "test mapping");
    if (timestamp != NULL)
        *timestamp = 456U;
    /* Simulate a helper that leaves errno unrelated to iterator status. */
    errno = ECHILD;
}
"""

INDEXED_TESTS = r"""
int main(void)
{
    int result, protocol;
    unsigned short external_port, internal_port, remote_port;
    char internal_address[16], remote_host[16], description[64];
    unsigned int timestamp;
    struct miniupnpd_peer_rule_key peer_key;
    struct miniupnpd_peer_metadata *peer_metadata;

    /* Init errors must survive strerror/syslog without becoming clean misses. */
    reset_indexed_mocks();
    mock_init_ok = 0;
    mock_init_errno = EACCES;
    errno = 0;
    result = lookup_indexed_rule(0, &external_port, internal_address,
                                 &internal_port, &protocol);
    assert(result < 0 && errno == EACCES);
    assert(mock_init_calls == 1 && mock_free_calls == 0);
    assert(mock_log_calls == 1 && mock_first_calls == 0);

    /* A failed chain query must survive logging and handle release. */
    reset_indexed_mocks();
    mock_chain_ok = 0;
    mock_chain_errno = EIO;
    errno = 0;
    result = lookup_indexed_rule(0, &external_port, internal_address,
                                 &internal_port, &protocol);
    assert(result < 0 && errno == EIO);
    assert(mock_chain_calls == 1 && mock_free_calls == 1);
    assert(mock_log_calls == 1 && mock_first_calls == 0);

    /* A genuinely absent chain is an ordinary ENOENT result. */
    reset_indexed_mocks();
    mock_chain_ok = 0;
    mock_chain_errno = 0;
    errno = 0;
    result = lookup_indexed_rule(0, &external_port, internal_address,
                                 &internal_port, &protocol);
    assert(result < 0 && errno == ENOENT);
    assert(mock_free_calls == 1);

    /* An initial iterator backend error must not become ENOENT. */
    reset_indexed_mocks();
    mock_first_errno = ENOBUFS;
    errno = 0;
    result = lookup_indexed_rule(0, &external_port, internal_address,
                                 &internal_port, &protocol);
    assert(result < 0 && errno == ENOBUFS);
    assert(mock_first_calls == 1 && mock_free_calls == 1);

    /* Empty chain enumeration is the only first-rule clean miss. */
    reset_indexed_mocks();
    errno = 0;
    result = lookup_indexed_rule(0, &external_port, internal_address,
                                 &internal_port, &protocol);
    assert(result < 0 && errno == ENOENT);
    assert(mock_first_calls == 1 && mock_free_calls == 1);

    /* A later iterator error must survive the final iptc_free() call. */
    reset_indexed_mocks();
    mock_rule_count = 1;
    set_redirect_rule(0, 45000, 32000, IPPROTO_TCP);
    mock_next_errno = ENOSPC;
    errno = 0;
    result = lookup_indexed_rule(1, &external_port, internal_address,
                                 &internal_port, &protocol);
    assert(result < 0 && errno == ENOSPC);
    assert(mock_first_calls == 1 && mock_next_calls == 1);
    assert(mock_free_calls == 1);

    /* A completed walk that reaches the end is a clean ENOENT. */
    reset_indexed_mocks();
    mock_rule_count = 1;
    set_redirect_rule(0, 45000, 32000, IPPROTO_TCP);
    errno = 0;
    result = lookup_indexed_rule(1, &external_port, internal_address,
                                 &internal_port, &protocol);
    assert(result < 0 && errno == ENOENT);
    assert(mock_free_calls == 1);

    /* Found entries retain the original mapped tuple. */
    reset_indexed_mocks();
    mock_rule_count = 1;
    set_redirect_rule(0, 45000, 32000, IPPROTO_TCP);
    errno = 0;
    result = lookup_indexed_rule(0, &external_port, internal_address,
                                 &internal_port, &protocol);
    assert(result == 0);
    assert(external_port == 45000 && internal_port == 32000);
    assert(protocol == IPPROTO_TCP);
    assert(strcmp(internal_address, "192.0.2.1") == 0);
    assert(mock_free_calls == 1 && mock_next_calls == 0);

    /*
     * PCP peer iteration must discard errno left by get_redirect_desc()
     * before asking libiptc whether another rule exists.
     */
    reset_indexed_mocks();
    mock_rule_count = 1;
    set_peer_rule(0, 45678, 8080, 443, IPPROTO_TCP);
    errno = 0;
    result = get_peer_rule_by_index(1, NULL, &external_port,
                                    internal_address, sizeof(internal_address),
                                    &internal_port, &protocol,
                                    description, sizeof(description),
                                    remote_host, sizeof(remote_host),
                                    &remote_port, &timestamp, NULL, NULL, NULL);
    assert(result < 0 && errno == ENOENT);
    assert(mock_first_calls == 1 && mock_next_calls == 1);
    assert(mock_free_calls == 1);

    /* A real next-rule backend failure survives the errno reset and free. */
    reset_indexed_mocks();
    mock_rule_count = 1;
    set_peer_rule(0, 45678, 8080, 443, IPPROTO_TCP);
    mock_next_errno = ENOSPC;
    errno = 0;
    result = get_peer_rule_by_index(1, NULL, &external_port,
                                    internal_address, sizeof(internal_address),
                                    &internal_port, &protocol,
                                    description, sizeof(description),
                                    remote_host, sizeof(remote_host),
                                    &remote_port, &timestamp, NULL, NULL, NULL);
    assert(result < 0 && errno == ENOSPC);
    assert(mock_next_calls == 1 && mock_free_calls == 1);

    /* Initial PEER iterator errors must also survive iptc_free(). */
    reset_indexed_mocks();
    mock_first_errno = ENOBUFS;
    errno = 0;
    result = get_peer_rule_by_index(0, NULL, &external_port,
                                    internal_address, sizeof(internal_address),
                                    &internal_port, &protocol,
                                    description, sizeof(description),
                                    remote_host, sizeof(remote_host),
                                    &remote_port, &timestamp, NULL, NULL, NULL);
    assert(result < 0 && errno == ENOBUFS);
    assert(mock_first_calls == 1 && mock_free_calls == 1);

    /* Empty PEER chains are ordinary ENOENT misses. */
    reset_indexed_mocks();
    errno = 0;
    result = get_peer_rule_by_index(0, NULL, &external_port,
                                    internal_address, sizeof(internal_address),
                                    &internal_port, &protocol,
                                    description, sizeof(description),
                                    remote_host, sizeof(remote_host),
                                    &remote_port, &timestamp, NULL, NULL, NULL);
    assert(result < 0 && errno == ENOENT);
    assert(mock_first_calls == 1 && mock_free_calls == 1);

    /*
     * The postrouting chain may contain unrelated MASQUERADE rules before
     * peer SNAT entries. PEER enumeration indexes only exact SNAT mappings.
     */
    reset_indexed_mocks();
    mock_rule_count = 4;
    set_peer_rule(0, 45678, 8080, 443, IPPROTO_TCP);
    strcpy(((struct ipt_entry_target *)mock_rules[0].target_storage)->u.user.name,
           "MASQUERADE");
    set_peer_rule(1, 45679, 8081, 8443, IPPROTO_TCP);
    /* A broad SNAT source/destination must not be mistaken for a PEER. */
    mock_rules[1].ip.smsk.s_addr = 0;
    mock_rules[1].ip.dmsk.s_addr = 0;
    set_peer_rule(2, 45680, 8082, 8444, IPPROTO_TCP);
    add_unrecognized_match_padding(2);
    set_peer_rule(3, 45681, 8083, 8445, IPPROTO_TCP);
    {
        const struct ipt_entry *entry = &mock_rules[3];
        const struct ipt_entry_match *match =
            (const struct ipt_entry_match *)&entry->elems;
        const struct ipt_entry_target *target =
            (const struct ipt_entry_target *)entry->target_storage;
        const struct ip_nat_multi_range *range =
            (const struct ip_nat_multi_range *)target->data;
        const struct ipt_tcp *tcp = (const struct ipt_tcp *)match->data;
        fprintf(stderr,
                "PEER fixture: proto=%u flags=%u/%u masks=%08x/%08x "
                "match=%u span=%lu target=%u span=%lu name=%s/%s "
                "ranges=%u addr=%08x/%08x ports=%u/%u internal=%u/%u "
                "remote=%u/%u\\n",
                entry->ip.proto, entry->ip.flags, entry->ip.invflags,
                ntohl(entry->ip.smsk.s_addr), ntohl(entry->ip.dmsk.s_addr),
                match->u.user.match_size,
                (unsigned long)(entry->target_offset - offsetof(struct ipt_entry, elems)),
                target->u.user.target_size,
                (unsigned long)(entry->next_offset - entry->target_offset),
                match->u.user.name, target->u.user.name, range->rangesize,
                ntohl(range->range[0].min_ip), ntohl(range->range[0].max_ip),
                ntohs(range->range[0].min.all), ntohs(range->range[0].max.all),
                ntohs(tcp->spts[0]), ntohs(tcp->spts[1]),
                ntohs(tcp->dpts[0]), ntohs(tcp->dpts[1]));
    }
    errno = 0;
    result = get_peer_rule_by_index(0, NULL, &external_port,
                                    internal_address, sizeof(internal_address),
                                    &internal_port, &protocol,
                                    description, sizeof(description),
                                    remote_host, sizeof(remote_host),
                                    &remote_port, &timestamp, NULL, NULL, &peer_key);
    assert(result == 0);
    assert(external_port == 45681 && internal_port == 8083);
    assert(remote_port == 8445 && protocol == IPPROTO_TCP);
    assert(mock_first_calls == 1 && mock_next_calls == 3);
    assert(mock_free_calls == 1);

    /* Found PEER entries preserve the translated tuple and endpoint fields. */
    reset_indexed_mocks();
    mock_rule_count = 1;
    set_peer_rule(0, 45678, 8080, 443, IPPROTO_TCP);
    peer_key.eaddr = inet_addr("203.0.113.9");
    peer_key.iaddr = inet_addr("192.0.2.10");
    peer_key.rhost = inet_addr("198.51.100.20");
    peer_key.eport = 45678;
    peer_key.iport = 8080;
    peer_key.rport = 443;
    peer_key.proto = IPPROTO_TCP;
    peer_metadata = miniupnpd_peer_metadata_prepare(
        &peer_key, "test mapping", 456U);
    assert(peer_metadata != NULL);
    miniupnpd_peer_metadata_publish(&peer_metadata_list, peer_metadata);
    errno = 0;
    result = get_peer_rule_by_index(0, NULL, &external_port,
                                    internal_address, sizeof(internal_address),
                                    &internal_port, &protocol,
                                    description, sizeof(description),
                                    remote_host, sizeof(remote_host),
                                    &remote_port, &timestamp, NULL, NULL, &peer_key);
    assert(result == 0);
    assert(external_port == 45678 && internal_port == 8080);
    assert(remote_port == 443 && protocol == IPPROTO_TCP);
    assert(strcmp(internal_address, "192.0.2.10") == 0);
    assert(strcmp(remote_host, "198.51.100.20") == 0);
    assert(strcmp(description, "test mapping") == 0 && timestamp == 456U);
    assert(peer_key.eaddr == inet_addr("203.0.113.9"));
    assert(peer_key.iaddr == inet_addr("192.0.2.10"));
    assert(peer_key.rhost == inet_addr("198.51.100.20"));
    assert(peer_key.eport == 45678 && peer_key.iport == 8080);
    assert(peer_key.rport == 443 && peer_key.proto == IPPROTO_TCP);
    assert(mock_free_calls == 1 && mock_next_calls == 0);

    miniupnpd_peer_metadata_clear(&peer_metadata_list);
    assert(peer_metadata_list == NULL);
    puts("MiniUPnP indexed iptables lookup errno regression: PASS");
    puts("MiniUPnP indexed PCP peer lookup errno regression: PASS");
    return 0;
}
"""
UPDATE_HELPER = extract_function(
    "update_rule_and_commit(const char * table, const char * chain,"
)

PREAMBLE = r"""
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <syslog.h>
#include <string.h>

#include "miniupnpd_redirect_cleanup_policy.h"

struct mock_iptc_handle {
    int marker;
};
typedef struct mock_iptc_handle *IPTC_HANDLE;

struct ipt_entry {
    unsigned int marker;
};

static struct mock_iptc_handle mock_handle;
static int mock_delete_ok;
static int mock_delete_errno;
static int mock_insert_ok;
static int mock_insert_errno;
static int mock_commit_ok;
static int mock_commit_errno;
static int mock_init_ok;
static int mock_init_errno;
static int mock_chain_ok;
static int mock_chain_errno;
static int mock_append_ok;
static int mock_append_errno;
static int mock_replace_ok;
static int mock_replace_errno;
static int chain_calls;
static int replace_calls;
static int append_calls;
static int delete_calls;
static int insert_calls;
static int commit_calls;
static int init_calls;
static int free_calls;
static int log_calls;

#ifdef IPTABLES_143
int iptc_delete_num_entry(const char *, unsigned int, IPTC_HANDLE);
int iptc_insert_entry(const char *, const struct ipt_entry *, unsigned int,
                      IPTC_HANDLE);
int iptc_commit(IPTC_HANDLE);
int iptc_replace_entry(const char *, const struct ipt_entry *, unsigned int, IPTC_HANDLE);
int iptc_is_chain(const char *, IPTC_HANDLE);
int iptc_append_entry(const char *, const struct ipt_entry *, IPTC_HANDLE);
void iptc_free(IPTC_HANDLE);
#else
int iptc_delete_num_entry(const char *, unsigned int, IPTC_HANDLE *);
int iptc_insert_entry(const char *, const struct ipt_entry *, unsigned int,
                      IPTC_HANDLE *);
int iptc_commit(IPTC_HANDLE *);
int iptc_replace_entry(const char *, const struct ipt_entry *, unsigned int, IPTC_HANDLE *);
int iptc_is_chain(const char *, IPTC_HANDLE);
int iptc_append_entry(const char *, const struct ipt_entry *, IPTC_HANDLE *);
void iptc_free(IPTC_HANDLE *);
#endif

IPTC_HANDLE iptc_init(const char *);
const char *iptc_strerror(int);
void syslog(int, const char *, ...);

static void reset_mocks(void)
{
    mock_handle.marker = 0x49505443;
    mock_delete_ok = 1;
    mock_delete_errno = 0;
    mock_insert_ok = 1;
    mock_insert_errno = 0;
    mock_commit_ok = 1;
    mock_commit_errno = 0;
    mock_init_ok = 1;
    mock_init_errno = 0;
    mock_chain_ok = 1;
    mock_chain_errno = 0;
    mock_append_ok = 1;
    mock_append_errno = 0;
    mock_replace_ok = 1;
    mock_replace_errno = 0;
    chain_calls = 0;
    replace_calls = 0;
    append_calls = 0;
    delete_calls = 0;
    insert_calls = 0;
    commit_calls = 0;
    init_calls = 0;
    free_calls = 0;
    log_calls = 0;
}

#ifdef IPTABLES_143
int iptc_delete_num_entry(const char *chain, unsigned int index,
                          IPTC_HANDLE handle)
{
    assert(chain != NULL);
    assert(index == 7);
    assert(handle == &mock_handle);
    ++delete_calls;
    if (!mock_delete_ok) {
        errno = mock_delete_errno;
        return 0;
    }
    return 1;
}

int iptc_insert_entry(const char *chain, const struct ipt_entry *entry,
                      unsigned int index, IPTC_HANDLE handle)
{
    assert(chain != NULL);
    assert(entry != NULL);
    assert(index == 9);
    assert(handle == &mock_handle);
    ++insert_calls;
    if (!mock_insert_ok) {
        errno = mock_insert_errno;
        return 0;
    }
    return 1;
}

int iptc_commit(IPTC_HANDLE handle)
{
    assert(handle == &mock_handle);
    ++commit_calls;
    if (!mock_commit_ok) {
        errno = mock_commit_errno;
        return 0;
    }
    return 1;
}

int iptc_replace_entry(const char *chain, const struct ipt_entry *entry,
                      unsigned int index, IPTC_HANDLE handle)
{
    assert(chain != NULL && strcmp(chain, "miniupnpd") == 0);
    assert(entry != NULL && index == 7 && handle == &mock_handle);
    ++replace_calls;
    if (!mock_replace_ok) {
        errno = mock_replace_errno;
        return 0;
    }
    return 1;
}

int iptc_is_chain(const char *chain, IPTC_HANDLE handle)
{
    assert(chain != NULL && strcmp(chain, "miniupnpd") == 0);
    assert(handle == &mock_handle);
    ++chain_calls;
    if (!mock_chain_ok) {
        errno = mock_chain_errno;
        return 0;
    }
    return 1;
}

int iptc_append_entry(const char *chain, const struct ipt_entry *entry,
                      IPTC_HANDLE handle)
{
    assert(chain != NULL && strcmp(chain, "miniupnpd") == 0);
    assert(entry != NULL && handle == &mock_handle);
    ++append_calls;
    if (!mock_append_ok) {
        errno = mock_append_errno;
        return 0;
    }
    return 1;
}

void iptc_free(IPTC_HANDLE handle)
{
    assert(handle == &mock_handle);
    ++free_calls;
    errno = EBUSY;
}
#else
int iptc_delete_num_entry(const char *chain, unsigned int index,
                          IPTC_HANDLE *handle)
{
    assert(chain != NULL);
    assert(index == 7);
    assert(handle != NULL && *handle == &mock_handle);
    ++delete_calls;
    if (!mock_delete_ok) {
        errno = mock_delete_errno;
        return 0;
    }
    return 1;
}

int iptc_insert_entry(const char *chain, const struct ipt_entry *entry,
                      unsigned int index, IPTC_HANDLE *handle)
{
    assert(chain != NULL);
    assert(entry != NULL);
    assert(index == 9);
    assert(handle != NULL && *handle == &mock_handle);
    ++insert_calls;
    if (!mock_insert_ok) {
        errno = mock_insert_errno;
        return 0;
    }
    return 1;
}

int iptc_commit(IPTC_HANDLE *handle)
{
    assert(handle != NULL && *handle == &mock_handle);
    ++commit_calls;
    if (!mock_commit_ok) {
        errno = mock_commit_errno;
        return 0;
    }
    return 1;
}

int iptc_replace_entry(const char *chain, const struct ipt_entry *entry,
                      unsigned int index, IPTC_HANDLE *handle)
{
    assert(chain != NULL && strcmp(chain, "miniupnpd") == 0);
    assert(entry != NULL && index == 7);
    assert(handle != NULL && *handle == &mock_handle);
    ++replace_calls;
    if (!mock_replace_ok) {
        errno = mock_replace_errno;
        return 0;
    }
    return 1;
}

int iptc_is_chain(const char *chain, IPTC_HANDLE handle)
{
    assert(chain != NULL && strcmp(chain, "miniupnpd") == 0);
    assert(handle == &mock_handle);
    ++chain_calls;
    if (!mock_chain_ok) {
        errno = mock_chain_errno;
        return 0;
    }
    return 1;
}

int iptc_append_entry(const char *chain, const struct ipt_entry *entry,
                      IPTC_HANDLE *handle)
{
    assert(chain != NULL && strcmp(chain, "miniupnpd") == 0);
    assert(entry != NULL && handle != NULL && *handle == &mock_handle);
    ++append_calls;
    if (!mock_append_ok) {
        errno = mock_append_errno;
        return 0;
    }
    return 1;
}

void iptc_free(IPTC_HANDLE *handle)
{
    assert(handle != NULL && *handle == &mock_handle);
    ++free_calls;
    *handle = NULL;
    errno = EBUSY;
}
#endif

IPTC_HANDLE iptc_init(const char *table)
{
    assert(table != NULL);
    assert(strcmp(table, "filter") == 0);
    ++init_calls;
    if (!mock_init_ok) {
        errno = mock_init_errno;
        return NULL;
    }
    return &mock_handle;
}

const char *iptc_strerror(int error)
{
    (void)error;
    errno = ECHILD;
    return "mock IPTC error";
}

void syslog(int priority, const char *format, ...)
{
    (void)priority;
    (void)format;
    ++log_calls;
    errno = ECHILD;
}
"""

TESTS = r"""
int main(void)
{
    int result;
    struct ipt_entry entry;

    /* IPTC update initialization failure must survive strerror/syslog. */
    reset_mocks();
    mock_init_ok = 0;
    mock_init_errno = EACCES;
    errno = 0;
    result = update_rule_and_commit("filter", "miniupnpd", 7, &entry);
    assert(result == -1 && errno == EACCES);
    assert(init_calls == 1 && replace_calls == 0 && free_calls == 0);
    assert(log_calls == 1);

    /* Replace failure preserves its errno across logging and iptc_free. */
    reset_mocks();
    mock_replace_ok = 0;
    mock_replace_errno = ENOSPC;
    errno = 0;
    result = update_rule_and_commit("filter", "miniupnpd", 7, &entry);
    assert(result == -1 && errno == ENOSPC);
    assert(replace_calls == 1 && commit_calls == 0 && free_calls == 1);
    assert(log_calls == 1);

    /* Commit failure also survives errno-clobbering cleanup. */
    reset_mocks();
    mock_commit_ok = 0;
    mock_commit_errno = EROFS;
    errno = 0;
    result = update_rule_and_commit("filter", "miniupnpd", 7, &entry);
    assert(result == -1 && errno == EROFS);
    assert(replace_calls == 1 && commit_calls == 1 && free_calls == 1);
    assert(log_calls == 1);

    /* A backend replace failure without errno is normalized to EIO. */
    reset_mocks();
    mock_replace_ok = 0;
    mock_replace_errno = 0;
    errno = 0;
    result = update_rule_and_commit("filter", "miniupnpd", 7, &entry);
    assert(result == -1 && errno == EIO);

    /* Successful updates still commit and free exactly one handle. */
    reset_mocks();
    errno = 0;
    result = update_rule_and_commit("filter", "miniupnpd", 7, &entry);
    assert(result == 0);
    assert(replace_calls == 1 && commit_calls == 1 && free_calls == 1);

    /* Delete operation failure: strerror, syslog and free clobber errno. */
    reset_mocks();
    mock_delete_ok = 0;
    mock_delete_errno = ENOSPC;
    errno = 0;
    result = delete_rule_and_commit(7, &mock_handle, "test", "delete");
    assert(result == -1);
    assert(errno == ENOSPC);
    assert(delete_calls == 1 && commit_calls == 0 && free_calls == 1);
    assert(log_calls == 1);

    /* Commit failure survives the same logging and handle-release path. */
    reset_mocks();
    mock_commit_ok = 0;
    mock_commit_errno = EROFS;
    errno = 0;
    result = delete_rule_and_commit(7, &mock_handle, "test", "delete");
    assert(result == -1);
    assert(errno == EROFS);
    assert(delete_calls == 1 && commit_calls == 1 && free_calls == 1);

    /* A failed backend operation with no errno deterministically becomes EIO. */
    reset_mocks();
    mock_delete_ok = 0;
    mock_delete_errno = 0;
    errno = 0;
    result = delete_rule_and_commit(7, &mock_handle, "test", "delete");
    assert(result == -1);
    assert(errno == EIO);

    /* Initialization failure is captured before strerror and syslog clobber. */
    reset_mocks();
    mock_init_ok = 0;
    mock_init_errno = EACCES;
    errno = 0;
    result = insert_rule_and_commit(9, &entry, "filter", "test", "insert");
    assert(result == -1);
    assert(errno == EACCES);
    assert(init_calls == 1 && insert_calls == 0 && free_calls == 0);
    assert(log_calls == 1);

    /* Insert failure survives logging and freeing the successful handle. */
    reset_mocks();
    mock_insert_ok = 0;
    mock_insert_errno = EINVAL;
    errno = 0;
    result = insert_rule_and_commit(9, &entry, "filter", "test", "insert");
    assert(result == -1);
    assert(errno == EINVAL);
    assert(init_calls == 1 && insert_calls == 1 && commit_calls == 0);
    assert(free_calls == 1 && log_calls == 1);

    /* Restore/rollback commit failure must preserve the commit errno too. */
    reset_mocks();
    mock_commit_ok = 0;
    mock_commit_errno = EROFS;
    errno = 0;
    result = insert_rule_and_commit(9, &entry, "filter", "test", "insert");
    assert(result == -1);
    assert(errno == EROFS);
    assert(init_calls == 1 && insert_calls == 1 && commit_calls == 1);
    assert(free_calls == 1);

    /* The public add path must preserve init errors across strerror/syslog. */
    reset_mocks();
    mock_init_ok = 0;
    mock_init_errno = EACCES;
    errno = 0;
    result = iptc_init_verify_and_append("filter", "miniupnpd", &entry, "append");
    assert(result == -1 && errno == EACCES);
    assert(init_calls == 1 && chain_calls == 0 && append_calls == 0);
    assert(free_calls == 0 && log_calls == 1);

    /* Missing chains are an explicit ENOENT even after logging and free. */
    reset_mocks();
    mock_chain_ok = 0;
    mock_chain_errno = 0;
    errno = 0;
    result = iptc_init_verify_and_append("filter", "miniupnpd", &entry, "append");
    assert(result == -1 && errno == ENOENT);
    assert(init_calls == 1 && chain_calls == 1 && append_calls == 0);
    assert(free_calls == 1 && log_calls == 1);

    /* Append failures survive strerror, syslog and handle release. */
    reset_mocks();
    mock_append_ok = 0;
    mock_append_errno = ENOSPC;
    errno = 0;
    result = iptc_init_verify_and_append("filter", "miniupnpd", &entry, "append");
    assert(result == -1 && errno == ENOSPC);
    assert(init_calls == 1 && chain_calls == 1 && append_calls == 1);
    assert(commit_calls == 0 && free_calls == 1 && log_calls == 1);

    /* A backend failure without errno receives deterministic EIO. */
    reset_mocks();
    mock_append_ok = 0;
    mock_append_errno = 0;
    errno = 0;
    result = iptc_init_verify_and_append("filter", "miniupnpd", &entry, "append");
    assert(result == -1 && errno == EIO);

    /* Commit failure preserves the error after the handle has been freed. */
    reset_mocks();
    mock_commit_ok = 0;
    mock_commit_errno = EROFS;
    errno = 0;
    result = iptc_init_verify_and_append("filter", "miniupnpd", &entry, "append");
    assert(result == -1 && errno == EROFS);
    assert(init_calls == 1 && chain_calls == 1 && append_calls == 1);
    assert(commit_calls == 1 && free_calls == 1 && log_calls == 1);

    /* The successful path still commits and releases exactly one handle. */
    reset_mocks();
    errno = 0;
    result = iptc_init_verify_and_append("filter", "miniupnpd", &entry, "append");
    assert(result == 0);
    assert(init_calls == 1 && chain_calls == 1 && append_calls == 1);
    assert(commit_calls == 1 && free_calls == 1 && log_calls == 0);

    puts("MiniUPnP production IPTC errno helpers (legacy + IPTABLES_143): PASS");
    return 0;
}
"""


def main() -> None:
    translation_unit = (PREAMBLE + "\n" + DELETE_HELPER + "\n" +
                        INSERT_HELPER + "\n" + UPDATE_HELPER + "\n" +
                        APPEND_HELPER + "\n" + TESTS)
    with tempfile.TemporaryDirectory(prefix="miniupnp-iptc-errno-") as temp:
        temp_path = Path(temp)
        c_path = temp_path / "iptc_errno_test.c"
        c_path.write_text(translation_unit)
        for variant, flags in (
            ("legacy", []),
            ("iptables-1.4.3", ["-DIPTABLES_143"]),
        ):
            binary = temp_path / ("iptc_errno_" + variant.replace("-", "_"))
            command = [
                os.environ.get("CC", "cc"),
                "-std=gnu89",
                "-Wall",
                "-Wextra",
                "-Werror",
                "-fsanitize=address,undefined",
                "-fno-omit-frame-pointer",
                "-I",
                str(MINIUPNPD),
                *flags,
                str(c_path),
                "-o",
                str(binary),
            ]
            subprocess.run(command, check=True, cwd=ROOT)
            environment = os.environ.copy()
            environment["ASAN_OPTIONS"] = "detect_leaks=1"
            subprocess.run([str(binary)], check=True, cwd=ROOT, env=environment)

            indexed_c_path = temp_path / ("indexed_lookup_" + variant.replace("-", "_") + ".c")
            indexed_c_path.write_text(
                INDEXED_PREAMBLE + "\n" + INDEXED_GETTER + "\n" +
                INDEXED_PEER_GETTER + "\n" + INDEXED_TESTS
            )
            indexed_binary = temp_path / ("indexed_lookup_" + variant.replace("-", "_"))
            indexed_command = command.copy()
            indexed_command[indexed_command.index(str(c_path))] = str(indexed_c_path)
            indexed_command[-1] = str(indexed_binary)
            subprocess.run(indexed_command, check=True, cwd=ROOT)
            subprocess.run([str(indexed_binary)], check=True, cwd=ROOT, env=environment)


if __name__ == "__main__":
    main()
