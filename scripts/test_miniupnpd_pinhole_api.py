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

BACKEND_TEXT = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/netfilter/iptpinhole.c").read_text()
INFO_BODY = function_body(BACKEND_TEXT, "get_pinhole_info(unsigned short uid,")
INFO_COMPACT = " ".join(INFO_BODY.split())
assert "if (rem_host && rem_hostlen <= 0) { errno = EINVAL; return -1; }" in INFO_COMPACT
assert INFO_COMPACT.index("if (rem_host && rem_hostlen <= 0)") < INFO_COMPACT.index("rem_host[0]")

SOAP_TEXT = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/upnpsoap.c").read_text()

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

C = r"""
#include <assert.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <syslog.h>
#define USE_NETFILTER 1
const char *ext_if_name = "wan0";
static int finds, updates, adds, expiries;
static int find_result, update_result, add_result, expiry_result;
static unsigned int lease_seen, expiry_seen;
static unsigned short port_seen;
static int proto_seen;
static int update_backend_calls;
static int update_backend_result;
static unsigned short update_uid_seen;
static unsigned int update_timestamp_seen;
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
int upnp_update_inboundpinhole(unsigned short uid, unsigned int lease)
{
    (void)uid; (void)lease; ++updates; return update_result;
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

static void reset(void)
{
    finds = updates = adds = expiries = 0;
    find_result = -2; update_result = 0; add_result = 77; expiry_result = 0;
    lease_seen = expiry_seen = 0; port_seen = 0; proto_seen = 0;
    memset(iface_seen, 0, sizeof(iface_seen));
    nonnull_remote_log_seen = 0;
    wildcard_remote_log_seen = 0;
    update_backend_calls = 0;
    update_backend_result = -2;
    update_uid_seen = 0;
    update_timestamp_seen = 0;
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
    assert(upnp_add_inboundpinhole(NULL, 1234, "2001:db8::2", 80,
                                   IPPROTO_TCP, "test", 90, &uid) == 1);
    assert(uid == 15 && finds == 1 && updates == 1 && adds == 0);
    assert(nonnull_remote_log_seen == 1 && wildcard_remote_log_seen == 1);
    reset();
    find_result = 15;
    assert(upnp_add_inboundpinhole("::1", 1234, "2001:db8::2", 80,
                                   IPPROTO_TCP, "test", 90, &uid) == 1);
    assert(uid == 15 && finds == 1 && updates == 1 && adds == 0);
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
    puts("MiniUPnP IPv6 pinhole API argument and update-status regression: PASS");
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


if __name__ == "__main__":
    main()
