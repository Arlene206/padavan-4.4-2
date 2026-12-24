#!/usr/bin/env python3
"""ASan/UBSan regression for NULL arguments to the production pinhole API."""
from pathlib import Path
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
TEXT = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/upnppinhole.c").read_text()


def function_body(source, signature):
    pos = source.index(signature)
    brace = source.index("{", pos)
    depth, state, index = 0, "code", brace
    while index < len(source):
        ch = source[index]
        nxt = source[index + 1] if index + 1 < len(source) else ""
        if state == "code":
            if ch == '"': state = "string"
            elif ch == "'": state = "char"
            elif ch == "/" and nxt == "*": state = "block"; index += 1
            elif ch == "/" and nxt == "/": state = "line"; index += 1
            elif ch == "{": depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0: return source[brace:index + 1]
        elif state in ("string", "char"):
            if ch == "\\": index += 1
            elif state == "string" and ch == '"': state = "code"
            elif state == "char" and ch == "'": state = "code"
        elif state == "block" and ch == "*" and nxt == "/": state = "code"; index += 1
        elif state == "line" and ch == "\n": state = "code"
        index += 1
    raise AssertionError("unterminated function")


BODY = function_body(TEXT, "upnp_add_inboundpinhole(const char * raddr,")
COMPACT = " ".join(BODY.split())
assert "if (!iaddr || !uid) return -4;" in COMPACT
assert COMPACT.index("if (!iaddr || !uid)") < COMPACT.index("inet_pton(")
assert COMPACT.index("if (!iaddr || !uid)") < COMPACT.index("*uid = upnp_find_inboundpinhole(")
assert "if (r == -1) return -2;" in COMPACT
assert "return *uid >= 0 ? 1 : *uid;" in COMPACT
assert "if (*uid != -2) return *uid;" in COMPACT
FIND_API_BODY = function_body(TEXT, "upnp_find_inboundpinhole(")
FIND_API_COMPACT = " ".join(FIND_API_BODY.split())
assert "find_pinhole(ext_if_name, raddr, rport, iaddr, iport, proto," in FIND_API_COMPACT
assert COMPACT.index("if (*uid != -2)") < COMPACT.index(
    "miniupnpd_lease_expiry_now(leasetime, &timestamp)")

BACKEND_TEXT = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/netfilter/iptpinhole.c").read_text()
FLUSH_BODY = function_body(BACKEND_TEXT, "static int flush_pinhole_chain(void)")
FLUSH_COMPACT = " ".join(FLUSH_BODY.split())
assert 'ip6tc_init("filter")' in FLUSH_COMPACT
assert "ip6tc_is_chain(miniupnpd_v6_filter_chain, h)" in FLUSH_COMPACT
assert "ip6tc_flush_entries(miniupnpd_v6_filter_chain, h)" in FLUSH_COMPACT
assert "ip6tc_commit(h)" in FLUSH_COMPACT
INIT_BODY = function_body(BACKEND_TEXT, "int init_iptpinhole(void)")
INIT_COMPACT = " ".join(INIT_BODY.split())
assert INIT_COMPACT.index("flush_pinhole_chain()") < INIT_COMPACT.index("LIST_INIT(&pinhole_list)")
SHUTDOWN_BODY = function_body(BACKEND_TEXT, "shutdown_iptpinhole(void)")
SHUTDOWN_COMPACT = " ".join(SHUTDOWN_BODY.split())
assert SHUTDOWN_COMPACT.index("flush_pinhole_chain()") < SHUTDOWN_COMPACT.index("while(pinhole_list.lh_first != NULL)")
DAEMON_TEXT = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd.c").read_text()
assert "if (init_iptpinhole() != 0)" in DAEMON_TEXT
assert DAEMON_TEXT.index("if (init_iptpinhole() != 0)") < DAEMON_TEXT.index("writepidfile(pidfilename, pid)")
shutdown_section = DAEMON_TEXT.split("shutdown:", 1)[1].split("/* send good-bye */", 1)[0]
assert "shutdown_iptpinhole();" in shutdown_section

ADD_PINHOLE_BODY = function_body(BACKEND_TEXT, "int add_pinhole(")
ADD_PINHOLE_COMPACT = " ".join(ADD_PINHOLE_BODY.split())
assert "if (!ifname || ifname[0] == '\\0')" in ADD_PINHOLE_COMPACT
assert ADD_PINHOLE_COMPACT.index("if (!ifname || ifname[0] == '\\0')") < ADD_PINHOLE_COMPACT.index(
    "miniupnpd_pinhole_prepare_input_interface(")
assert "miniupnpd_pinhole_prepare_input_interface(" in ADD_PINHOLE_COMPACT
assert "append_pinhole_rule(record)" in ADD_PINHOLE_COMPACT
assert ADD_PINHOLE_COMPACT.index("miniupnpd_pinhole_prepare_input_interface(") < ADD_PINHOLE_COMPACT.index(
    "append_pinhole_rule(record)")

CLEANUP_BODY = function_body(
    BACKEND_TEXT, "clean_pinhole_list(unsigned int * next_timestamp)")
CLEANUP_COMPACT = " ".join(CLEANUP_BODY.split())
assert "if (next_timestamp) *next_timestamp = 0;" in CLEANUP_COMPACT
assert "miniupnpd_lease_time_to_uint(time(NULL), &current_time)" in CLEANUP_COMPACT
assert CLEANUP_COMPACT.index(
    "miniupnpd_lease_time_to_uint(time(NULL), &current_time)") < CLEANUP_COMPACT.index(
    "p = pinhole_list.lh_first;")
assert "p->timestamp > 0 && p->timestamp <= current_time" in CLEANUP_COMPACT
assert "p->timestamp > 0 && p->timestamp < min_ts" in CLEANUP_COMPACT
assert "delete_result == 0 || delete_result == -2" in CLEANUP_COMPACT
assert "miniupnpd_redirect_cleanup_retry_timestamp(" in CLEANUP_COMPACT
assert "min_ts == UINT_MAX ? 0 : min_ts" in CLEANUP_COMPACT
assert "if (cleanup_failed) errno = cleanup_errno;" in CLEANUP_COMPACT
RELEASE_BODY = function_body(
    BACKEND_TEXT, "miniupnpd_pinhole_release_entry(struct pinhole_t *p)")
RELEASE_COMPACT = " ".join(RELEASE_BODY.split())
assert "LIST_REMOVE(p, entries); free(p);" in RELEASE_COMPACT
DELETE_BODY = function_body(BACKEND_TEXT, "delete_pinhole(unsigned short uid)")
DELETE_COMPACT = " ".join(DELETE_BODY.split())
assert "miniupnpd_pinhole_interface_matches(" in DELETE_COMPACT
assert "p->ifname, p->ifname_mask, sizeof(p->ifname)" in DELETE_COMPACT
INFO_BODY = function_body(BACKEND_TEXT, "get_pinhole_info(unsigned short uid,")
INFO_COMPACT = " ".join(INFO_BODY.split())
assert "miniupnpd_pinhole_interface_matches(" in INFO_COMPACT
assert "p->ifname, p->ifname_mask, sizeof(p->ifname)" in INFO_COMPACT
FIND_PINHOLE_BODY = function_body(BACKEND_TEXT, "find_pinhole(const char * ifname,")
FIND_PINHOLE_COMPACT = " ".join(FIND_PINHOLE_BODY.split())
assert "miniupnpd_pinhole_prepare_input_interface(" in FIND_PINHOLE_COMPACT
assert "miniupnpd_pinhole_interface_matches(" in FIND_PINHOLE_COMPACT
assert "p->ifname, p->ifname_mask, sizeof(p->ifname)" in FIND_PINHOLE_COMPACT

PREPARE_BODY = function_body(BACKEND_TEXT, "prepare_pinhole_list_entry(")
PREPARE_COMPACT = " ".join(PREPARE_BODY.split())
assert "memcpy(p->ifname, ifname, sizeof(p->ifname));" in PREPARE_COMPACT
assert "memcpy(p->ifname_mask, ifname_mask, sizeof(p->ifname_mask));" in PREPARE_COMPACT
SHUTDOWN_BODY = function_body(BACKEND_TEXT, "shutdown_iptpinhole(void)")
assert "miniupnpd_pinhole_release_entry(p);" in " ".join(SHUTDOWN_BODY.split())

BUILD_BODY = function_body(
    BACKEND_TEXT, "build_pinhole_rule_entry(const struct pinhole_t *record)\n{")
BUILD_COMPACT = " ".join(BUILD_BODY.split())
assert "record->ifname, sizeof(record->ifname)" in BUILD_COMPACT
assert "record->ifname_mask, sizeof(record->ifname_mask)" in BUILD_COMPACT
assert "record->sport, record->dport" in BUILD_COMPACT
assert "IN6_IS_ADDR_UNSPECIFIED(&record->saddr)" in BUILD_COMPACT

APPEND_BODY = function_body(
    BACKEND_TEXT, "static int\nappend_pinhole_rule(")
APPEND_COMPACT = " ".join(APPEND_BODY.split())
MATCH_BODY = function_body(BACKEND_TEXT, "new_match(int proto")
MATCH_COMPACT = " ".join(MATCH_BODY.split())
assert "miniupnpd_pinhole_match_data_size(" in MATCH_COMPACT
assert "sizeof(struct ip6t_tcp)" in MATCH_COMPACT
assert "sizeof(struct ip6t_udp)" in MATCH_COMPACT
assert "XT_ALIGN(info_size)" in MATCH_COMPACT
assert "struct ip6t_udp *udp_info;" in MATCH_COMPACT
assert "udp_info = (struct ip6t_udp *)match->data;" in MATCH_COMPACT
assert "tcp_info = (struct ip6t_tcp *)match->data;" in MATCH_COMPACT
assert "if (proto == IPPROTO_TCP)" in MATCH_COMPACT
assert "build_pinhole_rule_entry(record)" in APPEND_COMPACT
assert "ip6tc_init_verify_append(" in APPEND_COMPACT

REFRESH_BODY = function_body(BACKEND_TEXT, "int refresh_iptpinhole(void)")
REFRESH_COMPACT = " ".join(REFRESH_BODY.split())
assert REFRESH_COMPACT.index("miniupnpd_lease_time_to_uint(") < REFRESH_COMPACT.index(
    'ip6tc_init("filter")')
assert REFRESH_COMPACT.index("ip6tc_is_chain(") < REFRESH_COMPACT.index(
    "ip6tc_flush_entries(") < REFRESH_COMPACT.index("for (p =")
assert "p->timestamp > 0 && p->timestamp <= current_time" in REFRESH_COMPACT
assert REFRESH_COMPACT.index("build_pinhole_rule_entry(p)") < REFRESH_COMPACT.index(
    "ip6tc_append_entry(") < REFRESH_COMPACT.index("ip6tc_commit(h)")
assert REFRESH_COMPACT.count("ip6tc_commit(h)") == 1
assert "flush_pinhole_chain()" not in REFRESH_COMPACT
assert "append_pinhole_rule(p)" not in REFRESH_COMPACT
assert "ip6tc_free(h)" in REFRESH_COMPACT

DAEMON_TEXT = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd.c").read_text()
DAEMON_COMPACT = " ".join(DAEMON_TEXT.split())
assert "if (refresh_iptpinhole() != 0)" in DAEMON_COMPACT
assert DAEMON_COMPACT.index("if(should_send_public_address_change_notif)") < DAEMON_COMPACT.index(
    "if (refresh_iptpinhole() != 0)")

SERVICE_TEXT = (ROOT / "trunk/user/rc/src/services_ex.c").read_text()
UPNP_UPDATE_BODY = function_body(SERVICE_TEXT, "update_upnp_locked(int allow_start)")
UPNP_UPDATE_COMPACT = " ".join(UPNP_UPDATE_BODY.split())
assert "miniupnpd_signal_snapshot(&snapshot, SIGUSR1" in UPNP_UPDATE_COMPACT
assert "if (!lease_file_exists) process_snapshot_release(&snapshot); return 0;" not in UPNP_UPDATE_COMPACT
assert UPNP_UPDATE_COMPACT.index("check_if_file_exist_status(") < UPNP_UPDATE_COMPACT.index(
    "miniupnpd_signal_snapshot(&snapshot, SIGUSR1")

INFO_BODY = function_body(BACKEND_TEXT, "get_pinhole_info(unsigned short uid,")
INFO_COMPACT = " ".join(INFO_BODY.split())
assert "if (rem_host && rem_hostlen <= 0) { errno = EINVAL; return -1; }" in INFO_COMPACT
assert INFO_COMPACT.index("if (rem_host && rem_hostlen <= 0)") < INFO_COMPACT.index("rem_host[0]")

SOAP_TEXT = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/upnpsoap.c").read_text()
GATEWAY_BODY = function_body(
    SOAP_TEXT, "miniupnpd_soap_ipv6_is_gateway_address(const struct in6_addr *address)")
GATEWAY_COMPACT = " ".join(GATEWAY_BODY.split())
assert "getifaddrs(&interfaces)" in GATEWAY_COMPACT
assert "interface->ifa_addr->sa_family != AF_INET6" in GATEWAY_COMPACT
assert "memcmp(&local->sin6_addr, address, sizeof(*address)) == 0" in GATEWAY_COMPACT
assert "freeifaddrs(interfaces)" in GATEWAY_COMPACT
VERIFY_BODY = function_body(SOAP_TEXT, "PinholeVerification(struct upnphttp * h,")
VERIFY_COMPACT = " ".join(VERIFY_BODY.split())
gateway_check = VERIFY_COMPACT.index(
    "gateway_address = miniupnpd_soap_ipv6_is_gateway_address(&result_ip);")
assert gateway_check < VERIFY_COMPACT.index(
    "miniupnpd_soap_ipv6_peer_matches(&h->clientaddr_v6, &result_ip)")
assert "if (gateway_address < 0) { syslog(LOG_ERR" in VERIFY_COMPACT
assert "if (gateway_address > 0) { syslog(LOG_INFO" in VERIFY_COMPACT

UPDATE_BODY = function_body(TEXT, "upnp_update_inboundpinhole(unsigned short uid,")
UPDATE_COMPACT = " ".join(UPDATE_BODY.split())
assert "if (miniupnpd_lease_expiry_now(leasetime, &timestamp) != 0)" in UPDATE_COMPACT
assert "result = update_pinhole(uid, timestamp);" in UPDATE_COMPACT
assert "if (result == -2) return -1;" in UPDATE_COMPACT

UPDATE_SOAP_BODY = function_body(SOAP_TEXT, "UpdatePinhole(struct upnphttp * h,")
UPDATE_SOAP_COMPACT = " ".join(UPDATE_SOAP_BODY.split())
assert ('n = upnp_update_inboundpinhole(uid, ltime); '
        'if(n == -1) SoapError(h, 704, "NoSuchEntry"); '
        'else if(n < 0) SoapError(h, 501, "ActionFailed");') in UPDATE_SOAP_COMPACT

# RemotePort is a mandatory AddPinhole IN argument.  Numeric zero is the
# wildcard value, but an omitted element must still fail argument parsing.
ADD_BODY = function_body(SOAP_TEXT, "AddPinhole(struct upnphttp * h,")
ADD_COMPACT = " ".join(ADD_BODY.split())
REMOTE_PORT_BLOCK = ADD_COMPACT[
    ADD_COMPACT.index("rport = 0;") : ADD_COMPACT.index("if(iport == 0)")
]
assert 'rem_port = GetValueFromNameValueList(&data, "RemotePort");' in ADD_COMPACT
assert "miniupnpd_soap_parse_port(rem_port, &rport) != 0" in REMOTE_PORT_BLOCK
assert "rem_port &&" not in REMOTE_PORT_BLOCK
assert "case -1:" in ADD_COMPACT
assert 'SoapError(h, 701, "PinholeSpaceExhausted");' in ADD_COMPACT
assert "default:" in ADD_COMPACT
assert 'SoapError(h, 501, "ActionFailed");' in ADD_COMPACT
assert ADD_COMPACT.index("case -1:") < ADD_COMPACT.index("default:")

C = r"""
#include <assert.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <ifaddrs.h>
#include <errno.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <syslog.h>
#define USE_NETFILTER 1
const char *ext_if_name = "wan0";
static int finds, adds, expiries;
static int find_result, add_result, expiry_result;
static unsigned int lease_seen, expiry_seen;
static unsigned short port_seen;
static int proto_seen;
static int update_backend_calls;
static int update_backend_result;
static unsigned short update_uid_seen;
static unsigned int update_timestamp_seen;
static struct ifaddrs *fake_interfaces;
static int fake_getifaddrs_error;
static int fake_freeifaddrs_calls;
static char iface_seen[32];
static int nonnull_remote_log_seen;
static int wildcard_remote_log_seen;

/* Capture the optional RemoteHost argument passed to the production log. */
void syslog(int priority, const char *format, ...)
{
    va_list arguments;
    const char *remote;
    (void)priority;
    if (strstr(format, "Pinhole for inbound traffic from [%s]") == NULL)
        return;
    va_start(arguments, format);
    remote = va_arg(arguments, const char *);
    assert(remote != NULL);
    nonnull_remote_log_seen++;
    if (strcmp(remote, "*") == 0)
        wildcard_remote_log_seen++;
    va_end(arguments);
}

int getifaddrs(struct ifaddrs **result)
{
    if (fake_getifaddrs_error != 0) {
        errno = fake_getifaddrs_error;
        return -1;
    }
    *result = fake_interfaces;
    return 0;
}
void freeifaddrs(struct ifaddrs *interfaces)
{
    assert(interfaces == fake_interfaces);
    ++fake_freeifaddrs_calls;
}

int upnp_find_inboundpinhole(const char *, unsigned short, const char *,
                             unsigned short, int, char *, int, unsigned int *);
int upnp_update_inboundpinhole(unsigned short, unsigned int);
int miniupnpd_lease_expiry_now(unsigned int, unsigned int *);
int add_pinhole(const char *, const char *, unsigned short, const char *,
                unsigned short, int, const char *, unsigned int);

int upnp_find_inboundpinhole(const char *r, unsigned short rp, const char *i,
                             unsigned short ip, int p, char *d, int dl,
                             unsigned int *lt)
{
    (void)r; (void)rp; (void)i; (void)ip; (void)p; (void)d; (void)dl; (void)lt;
    ++finds; return find_result;
}
int miniupnpd_lease_expiry_now(unsigned int lease, unsigned int *expiry)
{
    ++expiries; lease_seen = lease;
    if (expiry_result) return expiry_result;
    *expiry = 54321; return 0;
}
int update_pinhole(unsigned short uid, unsigned int timestamp)
{
    ++update_backend_calls;
    update_uid_seen = uid;
    update_timestamp_seen = timestamp;
    return update_backend_result;
}
int add_pinhole(const char *ifname, const char *r, unsigned short rp,
                const char *i, unsigned short ip, int proto,
                const char *desc, unsigned int expiry)
{
    (void)r; (void)rp; (void)i; (void)desc; ++adds;
    strncpy(iface_seen, ifname, sizeof(iface_seen)-1);
    iface_seen[sizeof(iface_seen)-1] = '\0';
    port_seen = ip; proto_seen = proto; expiry_seen = expiry;
    return add_result;
}
int upnp_add_inboundpinhole(const char *raddr, unsigned short rport,
                            const char *iaddr, unsigned short iport,
                            int proto, char *desc, unsigned int leasetime,
                            int *uid)
""" + BODY + r"""

int upnp_update_inboundpinhole(unsigned short uid, unsigned int leasetime)
""" + UPDATE_BODY + r"""

int miniupnpd_soap_ipv6_is_gateway_address(const struct in6_addr *address)
""" + GATEWAY_BODY + r"""

static void reset(void)
{
    finds = adds = expiries = 0;
    find_result = -2; add_result = 77; expiry_result = 0;
    lease_seen = expiry_seen = 0; port_seen = 0; proto_seen = 0;
    memset(iface_seen, 0, sizeof(iface_seen));
    nonnull_remote_log_seen = 0;
    wildcard_remote_log_seen = 0;
    update_backend_calls = 0;
    update_backend_result = -2;
    update_uid_seen = 0;
    update_timestamp_seen = 0;
    fake_interfaces = NULL;
    fake_getifaddrs_error = 0;
    fake_freeifaddrs_calls = 0;
}
static void test_update_pinhole_result_normalization(void)
{
    reset();
    update_backend_result = -2; /* netfilter UID disappeared after SOAP preflight */
    assert(upnp_update_inboundpinhole(41, 120) == -1);
    assert(expiries == 1 && lease_seen == 120 && update_backend_calls == 1);
    assert(update_uid_seen == 41 && update_timestamp_seen == 54321);

    reset();
    expiry_result = -1; /* clock failure must remain an internal action error */
    assert(upnp_update_inboundpinhole(41, 120) == -2);
    assert(expiries == 1 && update_backend_calls == 0);

    reset();
    update_backend_result = 0;
    assert(upnp_update_inboundpinhole(42, 300) == 0);
    assert(expiries == 1 && update_backend_calls == 1);
    assert(update_uid_seen == 42 && update_timestamp_seen == 54321);

    reset();
    update_backend_result = -3; /* preserve distinct backend failures */
    assert(upnp_update_inboundpinhole(43, 60) == -3);
    assert(update_backend_calls == 1);
}

static void test_add_pinhole_error_mapping(void)
{
    reset();
    find_result = 15;
    update_backend_result = -2; /* The duplicate disappeared during update. */
    assert(upnp_add_inboundpinhole("::1", 1234, "2001:db8::2", 80,
                                   IPPROTO_TCP, "test", 90, &find_result) == -2);
    assert(update_backend_calls == 1 && adds == 0);

    reset();
    find_result = -1; /* A lookup failure must not fall through to rule creation. */
    {
        int uid = 0;
        assert(upnp_add_inboundpinhole("::1", 1234, "2001:db8::2", 8080,
                                       IPPROTO_UDP, "test", 300, &uid) == -1);
        assert(uid == -1 && finds == 1 && expiries == 0 && adds == 0);
    }

    reset();
    find_result = -42; /* Unsupported enumeration is not an empty registry. */
    {
        int uid = 0;
        assert(upnp_add_inboundpinhole("::1", 1234, "2001:db8::2", 8080,
                                       IPPROTO_UDP, "test", 300, &uid) == -42);
        assert(uid == -42 && finds == 1 && expiries == 0 && adds == 0);
    }

    reset();
    add_result = -4; /* Invalid backend input must not become a 701 capacity error. */
    {
        int uid = -1;
        assert(upnp_add_inboundpinhole("::1", 1234, "2001:db8::2", 8080,
                                       IPPROTO_UDP, "test", 300, &uid) == -4);
        assert(uid == -4 && finds == 1 && adds == 1);
    }

    reset();
    add_result = -1; /* Actual capacity/allocation failure keeps 701 mapping. */
    {
        int uid = -1;
        assert(upnp_add_inboundpinhole("::1", 1234, "2001:db8::2", 8080,
                                       IPPROTO_UDP, "test", 300, &uid) == -1);
        assert(uid == -1 && finds == 1 && adds == 1);
    }
}

static void test_gateway_address_detection(void)
{
    struct ifaddrs ipv4_if, other_ipv6_if, gateway_ipv6_if;
    struct sockaddr_in ipv4_address;
    struct sockaddr_in6 other_ipv6_address, gateway_ipv6_address;
    struct in6_addr requested;

    reset();
    memset(&ipv4_if, 0, sizeof(ipv4_if));
    memset(&other_ipv6_if, 0, sizeof(other_ipv6_if));
    memset(&gateway_ipv6_if, 0, sizeof(gateway_ipv6_if));
    memset(&ipv4_address, 0, sizeof(ipv4_address));
    memset(&other_ipv6_address, 0, sizeof(other_ipv6_address));
    memset(&gateway_ipv6_address, 0, sizeof(gateway_ipv6_address));
    ipv4_address.sin_family = AF_INET;
    other_ipv6_address.sin6_family = AF_INET6;
    gateway_ipv6_address.sin6_family = AF_INET6;
    assert(inet_pton(AF_INET6, "2001:db8::1", &other_ipv6_address.sin6_addr) == 1);
    assert(inet_pton(AF_INET6, "2001:db8::2", &gateway_ipv6_address.sin6_addr) == 1);
    ipv4_if.ifa_addr = (struct sockaddr *)&ipv4_address;
    ipv4_if.ifa_next = &other_ipv6_if;
    other_ipv6_if.ifa_addr = (struct sockaddr *)&other_ipv6_address;
    other_ipv6_if.ifa_next = &gateway_ipv6_if;
    gateway_ipv6_if.ifa_addr = (struct sockaddr *)&gateway_ipv6_address;
    fake_interfaces = &ipv4_if;
    requested = gateway_ipv6_address.sin6_addr;
    assert(miniupnpd_soap_ipv6_is_gateway_address(&requested) == 1);
    assert(fake_freeifaddrs_calls == 1);

    assert(inet_pton(AF_INET6, "2001:db8::3", &requested) == 1);
    assert(miniupnpd_soap_ipv6_is_gateway_address(&requested) == 0);
    assert(fake_freeifaddrs_calls == 2);

    fake_getifaddrs_error = EIO;
    errno = 0;
    assert(miniupnpd_soap_ipv6_is_gateway_address(&requested) == -1);
    assert(errno == EIO);
    assert(fake_freeifaddrs_calls == 2);

    errno = 0;
    assert(miniupnpd_soap_ipv6_is_gateway_address(NULL) == -1);
    assert(errno == EINVAL);
    assert(fake_freeifaddrs_calls == 2);
}

int main(void)
{
    int uid = 0;
    reset();
    assert(upnp_add_inboundpinhole("::1", 0, NULL, 80, IPPROTO_TCP,
                                   "test", 60, &uid) == -4);
    assert(finds == 0 && expiries == 0 && adds == 0);
    reset();
    assert(upnp_add_inboundpinhole("::1", 0, "2001:db8::2", 80,
                                   IPPROTO_TCP, "test", 60, NULL) == -4);
    assert(finds == 0 && expiries == 0 && adds == 0);
    reset();
    find_result = 15;
    update_backend_result = 0;
    assert(upnp_add_inboundpinhole(NULL, 1234, "2001:db8::2", 80,
                                   IPPROTO_TCP, "test", 90, &uid) == 1);
    assert(uid == 15 && finds == 1 && update_backend_calls == 1 && adds == 0);
    assert(nonnull_remote_log_seen == 1 && wildcard_remote_log_seen == 1);
    reset();
    find_result = 15;
    update_backend_result = 0;
    assert(upnp_add_inboundpinhole("::1", 1234, "2001:db8::2", 80,
                                   IPPROTO_TCP, "test", 90, &uid) == 1);
    assert(uid == 15 && finds == 1 && update_backend_calls == 1 && adds == 0);
    reset();
    assert(upnp_add_inboundpinhole("::1", 1234, "2001:db8::2", 8080,
                                   IPPROTO_UDP, "test", 300, &uid) == 1);
    assert(uid == 77 && finds == 1 && expiries == 1 && adds == 1);
    assert(lease_seen == 300 && expiry_seen == 54321);
    assert(port_seen == 8080 && proto_seen == IPPROTO_UDP);
    assert(strcmp(iface_seen, "wan0") == 0);
    reset();
    expiry_result = -1;
    assert(upnp_add_inboundpinhole("::1", 1234, "2001:db8::2", 8080,
                                   IPPROTO_UDP, "test", 300, &uid) == -2);
    assert(finds == 1 && expiries == 1 && adds == 0);
    test_update_pinhole_result_normalization();
    test_add_pinhole_error_mapping();
    test_gateway_address_detection();
    puts("MiniUPnP IPv6 pinhole API and expiry cleanup regression: PASS");
    return 0;
}
"""


REGISTRY_RELEASE_C = r"""
#include <assert.h>
#include <stdlib.h>
#include <sys/queue.h>

struct pinhole_t {
    LIST_ENTRY(pinhole_t) entries;
    char desc[];
};
static LIST_HEAD(pinhole_list_t, pinhole_t) pinhole_list;

static void miniupnpd_pinhole_release_entry(struct pinhole_t *p)
""" + RELEASE_BODY + r"""

int main(void)
{
    struct pinhole_t *entry;

    LIST_INIT(&pinhole_list);
    entry = calloc(1, sizeof(*entry) + 32);
    assert(entry != NULL);
    LIST_INSERT_HEAD(&pinhole_list, entry, entries);
    assert(pinhole_list.lh_first == entry);
    miniupnpd_pinhole_release_entry(entry);
    assert(pinhole_list.lh_first == NULL);
    return 0;
}
"""


def main():
    with tempfile.TemporaryDirectory(prefix="miniupnp-pinhole-api-") as temp:
        cfile = Path(temp) / "test.c"
        binary = Path(temp) / "test"
        cfile.write_text(C)
        subprocess.run(
            [os.environ.get("CC", "cc"), "-std=gnu89", "-Wall", "-Wextra",
             "-Werror", "-fsanitize=address,undefined",
             "-fno-omit-frame-pointer", str(cfile), "-o", str(binary)],
            cwd=ROOT, check=True,
        )
        env = os.environ.copy()
        env["ASAN_OPTIONS"] = "detect_leaks=1:abort_on_error=1"
        env["UBSAN_OPTIONS"] = "halt_on_error=1"
        subprocess.run([str(binary)], cwd=ROOT, env=env, check=True)

        release_cfile = Path(temp) / "registry_release.c"
        release_binary = Path(temp) / "registry_release"
        release_cfile.write_text(REGISTRY_RELEASE_C)
        subprocess.run(
            [os.environ.get("CC", "cc"), "-std=gnu89", "-Wall", "-Wextra",
             "-Werror", "-fsanitize=address,undefined",
             "-fno-omit-frame-pointer", str(release_cfile),
             "-o", str(release_binary)],
            cwd=ROOT, check=True,
        )
        subprocess.run([str(release_binary)], cwd=ROOT, env=env, check=True)
        cleanup_cfile = Path(temp) / "expiry_cleanup.c"
        cleanup_binary = Path(temp) / "expiry_cleanup"
        cleanup_cfile.write_text(CLEANUP_C)
        subprocess.run(
            [os.environ.get("CC", "cc"), "-std=gnu89", "-Wall", "-Wextra",
             "-Werror", "-fsanitize=address,undefined",
             "-fno-omit-frame-pointer", "-I",
             str(ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"),
             str(cleanup_cfile),
             "-o", str(cleanup_binary)],
            cwd=ROOT, check=True,
        )
        subprocess.run([str(cleanup_binary)], cwd=ROOT, env=env, check=True)
        refresh_cfile = Path(temp) / "refresh_transaction.c"
        refresh_binary = Path(temp) / "refresh_transaction"
        refresh_cfile.write_text(REFRESH_C)
        subprocess.run(
            [os.environ.get("CC", "cc"), "-std=gnu89", "-Wall", "-Wextra",
             "-Werror", "-fsanitize=address,undefined",
             "-fno-omit-frame-pointer", "-I",
             str(ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"),
             str(refresh_cfile), "-o", str(refresh_binary)],
            cwd=ROOT, check=True,
        )
        subprocess.run([str(refresh_binary)], cwd=ROOT, env=env, check=True)


CLEANUP_C = r"""
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <syslog.h>
#include <time.h>
#include "miniupnpd_lease_time_policy.h"
#include "miniupnpd_redirect_cleanup_policy.h"

struct pinhole_t {
    unsigned short uid;
    unsigned int timestamp;
    struct { struct pinhole_t *le_next; } entries;
};
static struct { struct pinhole_t *lh_first; } pinhole_list;
static struct pinhole_t permanent, first, second, third;
static time_t fake_now;
static int fail_time;
static unsigned short fail_delete_uid;
static unsigned short missing_delete_uid;
static int delete_calls;
static int error_logs;

time_t time(time_t *value)
{
    if (fail_time) {
        errno = EIO;
        return (time_t)-1;
    }
    if (value != NULL)
        *value = fake_now;
    return fake_now;
}

void syslog(int priority, const char *format, ...)
{
    (void)format;
    if (priority == LOG_ERR)
        ++error_logs;
}

static int delete_pinhole(unsigned short uid)
{
    struct pinhole_t **link = &pinhole_list.lh_first;
    ++delete_calls;
    while (*link != NULL) {
        if ((*link)->uid == uid) {
            if (uid == fail_delete_uid) {
                errno = EACCES;
                return -1;
            }
            *link = (*link)->entries.le_next;
            if (uid == missing_delete_uid)
                return -2;
            return 0;
        }
        link = &(*link)->entries.le_next;
    }
    errno = ENOENT;
    return -1;
}

int clean_pinhole_list(unsigned int * next_timestamp)
""" + CLEANUP_BODY + r"""

static void setup_list(void)
{
    memset(&permanent, 0, sizeof(permanent));
    memset(&first, 0, sizeof(first));
    memset(&second, 0, sizeof(second));
    memset(&third, 0, sizeof(third));
    permanent.uid = 7;
    permanent.timestamp = 0;
    permanent.entries.le_next = &first;
    first.uid = 11;
    first.timestamp = 50;
    first.entries.le_next = &third;
    third.uid = 33;
    third.timestamp = 75;
    third.entries.le_next = &second;
    second.uid = 22;
    second.timestamp = 200;
    pinhole_list.lh_first = &permanent;
    fake_now = 100;
    fail_time = 0;
    fail_delete_uid = 0;
    missing_delete_uid = 0;
    delete_calls = 0;
    error_logs = 0;
}

static void test_clock_failure_preserves_all_pinholes(void)
{
    unsigned int next_timestamp = 999;

    setup_list();
    fail_time = 1;
    errno = 0;
    assert(clean_pinhole_list(&next_timestamp) == -1);
    assert(errno == EIO);
    assert(delete_calls == 0);
    assert(error_logs == 1);
    assert(next_timestamp == 0);
    assert(pinhole_list.lh_first == &permanent);
    assert(permanent.timestamp == 0);
    assert(permanent.entries.le_next == &first);
    assert(first.entries.le_next == &third);
    assert(third.entries.le_next == &second);
}

static void test_negative_clock_value_fails_closed(void)
{
    unsigned int next_timestamp = 999;

    setup_list();
    fake_now = (time_t)-2;
    errno = 0;
    assert(clean_pinhole_list(&next_timestamp) == -1);
    assert(errno == ERANGE);
    assert(delete_calls == 0);
    assert(next_timestamp == 0);
    assert(pinhole_list.lh_first == &permanent);
    assert(permanent.timestamp == 0);
    assert(permanent.entries.le_next == &first);
    assert(first.entries.le_next == &third);
    assert(third.entries.le_next == &second);
}

static void test_unrepresentable_clock_value_fails_closed(void)
{
    unsigned int next_timestamp = 999;

    setup_list();
    if (sizeof(time_t) <= sizeof(unsigned int))
        return;
    fake_now = (time_t)UINT_MAX + (time_t)1;
    errno = 0;
    assert(clean_pinhole_list(&next_timestamp) == -1);
    assert(errno == ERANGE);
    assert(delete_calls == 0);
    assert(next_timestamp == 0);
    assert(pinhole_list.lh_first == &permanent);
    assert(permanent.entries.le_next == &first);
    assert(first.entries.le_next == &third);
    assert(third.entries.le_next == &second);
}

static void test_valid_clock_removes_only_expired_pinholes(void)
{
    unsigned int next_timestamp = 999;

    setup_list();
    fake_now = 100;
    assert(clean_pinhole_list(&next_timestamp) == 2);
    assert(delete_calls == 2);
    assert(pinhole_list.lh_first == &permanent);
    assert(permanent.timestamp == 0);
    assert(permanent.entries.le_next == &second);
    assert(next_timestamp == 200);
}

static void test_failed_delete_continues_and_schedules_retry(void)
{
    unsigned int next_timestamp = 999;

    setup_list();
    fail_delete_uid = 11;
    errno = 0;
    assert(clean_pinhole_list(&next_timestamp) == 1);
    assert(errno == EACCES);
    assert(delete_calls == 2);
    assert(error_logs == 1);
    assert(next_timestamp == 160);
    assert(pinhole_list.lh_first == &permanent);
    assert(permanent.entries.le_next == &first);
    assert(first.entries.le_next == &second);
    assert(second.timestamp == 200);
}

static void test_missing_firewall_rule_is_resolved_without_retry(void)
{
    unsigned int next_timestamp = 999;

    setup_list();
    missing_delete_uid = 11;
    assert(clean_pinhole_list(&next_timestamp) == 2);
    assert(delete_calls == 2);
    assert(error_logs == 0);
    assert(next_timestamp == 200);
    assert(pinhole_list.lh_first == &permanent);
    assert(permanent.entries.le_next == &second);
}

int main(void)
{
    test_clock_failure_preserves_all_pinholes();
    test_negative_clock_value_fails_closed();
    test_unrepresentable_clock_value_fails_closed();
    test_valid_clock_removes_only_expired_pinholes();
    test_failed_delete_continues_and_schedules_retry();
    test_missing_firewall_rule_is_resolved_without_retry();
    puts("MiniUPnP IPv6 pinhole expiry cleanup and retry regression: PASS");
    return 0;
}
"""




REFRESH_C = r"""
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <time.h>
#include "miniupnpd_lease_time_policy.h"

struct pinhole_t {
    unsigned short uid;
    unsigned int timestamp;
    struct { struct pinhole_t *le_next; } entries;
};
static struct { struct pinhole_t *lh_first; } pinhole_list;
static struct pinhole_t permanent, active, expired;
struct ip6t_entry { unsigned short uid; };
struct fake_handle { int staged_count; };
#define IP6TC_HANDLE struct fake_handle *
static const char *miniupnpd_v6_filter_chain = "upnp";
static time_t fake_now;
static int fail_time, fail_init, missing_chain, fail_flush;
static unsigned short fail_build_uid;
static int fail_append_call, fail_commit;
static int kernel_rule_count;
static int init_calls, free_calls, chain_calls, flush_calls;
static int build_calls, append_calls, commit_calls;
static int append_saw_old_kernel;

time_t time(time_t *value)
{
    if (fail_time) {
        errno = EIO;
        return (time_t)-1;
    }
    if (value)
        *value = fake_now;
    return fake_now;
}

void syslog(int priority, const char *format, ...)
{
    (void)priority;
    (void)format;
}

static IP6TC_HANDLE ip6tc_init(const char *table)
{
    struct fake_handle *handle;
    assert(strcmp(table, "filter") == 0);
    ++init_calls;
    if (fail_init) {
        errno = EMFILE;
        return NULL;
    }
    handle = calloc(1, sizeof(*handle));
    assert(handle != NULL);
    handle->staged_count = kernel_rule_count;
    return handle;
}

static int ip6tc_is_chain(const char *chain, IP6TC_HANDLE handle)
{
    assert(handle != NULL);
    assert(strcmp(chain, miniupnpd_v6_filter_chain) == 0);
    ++chain_calls;
    if (missing_chain) {
        errno = ENOENT;
        return 0;
    }
    return 1;
}

static int ip6tc_flush_entries(const char *chain, IP6TC_HANDLE handle)
{
    assert(handle != NULL);
    assert(strcmp(chain, miniupnpd_v6_filter_chain) == 0);
    ++flush_calls;
    if (fail_flush) {
        errno = EACCES;
        return 0;
    }
    handle->staged_count = 0;
    return 1;
}

static struct ip6t_entry *build_pinhole_rule_entry(const struct pinhole_t *record)
{
    struct ip6t_entry *entry;
    ++build_calls;
    if (record->uid == fail_build_uid) {
        errno = ENOMEM;
        return NULL;
    }
    entry = calloc(1, sizeof(*entry));
    assert(entry != NULL);
    entry->uid = record->uid;
    return entry;
}

static int ip6tc_append_entry(const char *chain, const struct ip6t_entry *entry,
                              IP6TC_HANDLE handle)
{
    assert(handle != NULL);
    assert(strcmp(chain, miniupnpd_v6_filter_chain) == 0);
    assert(entry != NULL);
    ++append_calls;
    if (kernel_rule_count == 3)
        append_saw_old_kernel = 1;
    if (fail_append_call == append_calls) {
        errno = ENOSPC;
        return 0;
    }
    ++handle->staged_count;
    return 1;
}

static int ip6tc_commit(IP6TC_HANDLE handle)
{
    assert(handle != NULL);
    ++commit_calls;
    if (fail_commit) {
        errno = EBUSY;
        return 0;
    }
    kernel_rule_count = handle->staged_count;
    return 1;
}

static void ip6tc_free(IP6TC_HANDLE handle)
{
    ++free_calls;
    free(handle);
}

int refresh_iptpinhole(void)
""" + REFRESH_BODY + r"""

static void reset(void)
{
    memset(&permanent, 0, sizeof(permanent));
    memset(&active, 0, sizeof(active));
    memset(&expired, 0, sizeof(expired));
    permanent.uid = 7;
    permanent.timestamp = 0;
    permanent.entries.le_next = &active;
    active.uid = 11;
    active.timestamp = 200;
    active.entries.le_next = &expired;
    expired.uid = 22;
    expired.timestamp = 50;
    pinhole_list.lh_first = &permanent;
    fake_now = 100;
    fail_time = fail_init = missing_chain = fail_flush = 0;
    fail_build_uid = 0;
    fail_append_call = fail_commit = 0;
    kernel_rule_count = 3;
    init_calls = free_calls = chain_calls = flush_calls = 0;
    build_calls = append_calls = commit_calls = 0;
    append_saw_old_kernel = 0;
    errno = 0;
}

static void assert_failure_preserved_old_rules(int expected_errno)
{
    assert(kernel_rule_count == 3);
    assert(commit_calls == 0 || fail_commit);
    assert(errno == expected_errno);
}

static void test_success_is_one_transaction(void)
{
    reset();
    assert(refresh_iptpinhole() == 0);
    assert(kernel_rule_count == 2);
    assert(init_calls == 1 && chain_calls == 1 && flush_calls == 1);
    assert(build_calls == 2 && append_calls == 2);
    assert(commit_calls == 1 && free_calls == 1);
    assert(append_saw_old_kernel);
}

static void test_clock_failure_does_not_open_table(void)
{
    reset();
    fail_time = 1;
    assert(refresh_iptpinhole() == -1);
    assert(errno == EIO);
    assert(init_calls == 0 && commit_calls == 0 && free_calls == 0);
    assert(kernel_rule_count == 3);
}

static void test_table_open_failure_preserves_rules(void)
{
    reset();
    fail_init = 1;
    assert(refresh_iptpinhole() == -1);
    assert(errno == EMFILE);
    assert(init_calls == 1 && free_calls == 0 && commit_calls == 0);
    assert(kernel_rule_count == 3);
}

static void test_missing_chain_preserves_rules(void)
{
    reset();
    missing_chain = 1;
    assert(refresh_iptpinhole() == -1);
    assert_failure_preserved_old_rules(ENOENT);
    assert(chain_calls == 1 && flush_calls == 0 && free_calls == 1);
}

static void test_flush_failure_preserves_rules(void)
{
    reset();
    fail_flush = 1;
    assert(refresh_iptpinhole() == -1);
    assert_failure_preserved_old_rules(EACCES);
    assert(flush_calls == 1 && append_calls == 0 && free_calls == 1);
}

static void test_build_failure_discards_staged_flush_and_rules(void)
{
    reset();
    fail_build_uid = active.uid;
    assert(refresh_iptpinhole() == -1);
    assert_failure_preserved_old_rules(ENOMEM);
    assert(build_calls == 2 && append_calls == 1 && free_calls == 1);
}

static void test_append_failure_discards_staged_flush_and_rules(void)
{
    reset();
    fail_append_call = 2;
    assert(refresh_iptpinhole() == -1);
    assert_failure_preserved_old_rules(ENOSPC);
    assert(append_calls == 2 && commit_calls == 0 && free_calls == 1);
}

static void test_commit_failure_preserves_old_rules_and_errno(void)
{
    reset();
    fail_commit = 1;
    assert(refresh_iptpinhole() == -1);
    assert_failure_preserved_old_rules(EBUSY);
    assert(append_calls == 2 && commit_calls == 1 && free_calls == 1);
}

int main(void)
{
    test_success_is_one_transaction();
    test_clock_failure_does_not_open_table();
    test_table_open_failure_preserves_rules();
    test_missing_chain_preserves_rules();
    test_flush_failure_preserves_rules();
    test_build_failure_discards_staged_flush_and_rules();
    test_append_failure_discards_staged_flush_and_rules();
    test_commit_failure_preserves_old_rules_and_errno();
    puts("MiniUPnP IPv6 pinhole firewall refresh transaction regression: PASS");
    return 0;
}
"""


if __name__ == "__main__":
    main()
