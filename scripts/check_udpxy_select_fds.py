#!/usr/bin/env python3
"""Pin safe descriptor validation before UDPXY select/pselect fd_set use."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "trunk/user/udpxy/src/udpxy_select_fd_policy.h"
TEST = ROOT / "trunk/user/udpxy/src/test/udpxy_select_fd_policy.c"
RETRY_HEADER = ROOT / "trunk/user/udpxy/src/udpxy_select_eintr_policy.h"
SOURCES = (
    ROOT / "trunk/user/udpxy/src/sloop_p.c",
    ROOT / "trunk/user/udpxy/src/sloop_s.c",
)

policy = HEADER.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")
retry_policy = RETRY_HEADER.read_text(encoding="utf-8")
assert "#include <sys/select.h>" in policy
assert "fd >= 0 && fd < FD_SETSIZE" in policy
for token in (
    "FD_SETSIZE - 1",
    "FD_SETSIZE)",
    "INT_MAX",
    "UDPXY select descriptor boundary policy: PASS",
):
    assert token in test

assert "#define UDPXY_SELECT_EINTR_RETRY_LIMIT 8U" in retry_policy
assert "error_code != EINTR" in retry_policy
assert "if (retry_count)" in retry_policy
for token in (
    "EINTR", "EIO", "UDPXY_SELECT_EINTR_RETRY_LIMIT",
    "UDPXY select EINTR bounded retry policy: PASS",
):
    assert token in test

for path in SOURCES:
    source = path.read_text(encoding="utf-8")
    assert '#include "udpxy_select_fd_policy.h"' in source, path
    assert '#include "udpxy_select_eintr_policy.h"' in source, path
    assert "unsigned int        select_eintr_retries = 0;" in source, path
    assert "udpxy_select_retry_progress(&select_eintr_retries)" in source, path
    assert "udpxy_select_retry_on_error(err, &select_eintr_retries)" in source, path
    assert "consecutive EINTR retry limit reached" in source, path
    assert "rc = ERR_INTERNAL;" in source, path

    listener_check = source.index(
        "if (!udpxy_select_fd_is_valid(g_srv.lsockfd) ||")
    listener_fdset = source.index("FD_SET( g_srv.lsockfd", listener_check)
    assert listener_check < listener_fdset, path
    assert "udpxy_select_fd_is_valid(g_srv.cpipe[0])" in source[
        listener_check:listener_fdset
    ], path

    client_check = source.index(
        "if (!udpxy_select_fd_is_valid(asock[i].fd))", listener_check
    )
    compact_count = source.index("nasock = valid_nasock;", client_check)
    client_fdset = source.index("FD_SET (asock[i].fd", compact_count)
    assert listener_check < client_check < compact_count < listener_fdset < client_fdset, path
    assert "if (asock[i].fd >= 0)" in source[client_check:compact_count], path
    compact_prune = source[client_check:compact_count]
    compact_prune_no_space = "".join(compact_prune.split())
    assert "close(asock[i].fd)" in compact_prune_no_space, path
    assert "asock[valid_nasock]=asock[i];" in compact_prune_no_space, path

    # Keep the dropped-client diagnostic readable and prevent double escaping.
    assert '"Dropping accepted fd outside FD_SETSIZE: %d\\n"' in source, path
    assert '"Dropping accepted fd outside FD_SETSIZE: %d\\\\n"' not in source, path

# Pin fail-closed initialization and partial resource cleanup as well.
ctx_source = (ROOT / "trunk/user/udpxy/src/ctx.c").read_text(encoding="utf-8")
ctx_test = (ROOT / "trunk/user/udpxy/src/test/udpxy_server_ctx_init.c").read_text(encoding="utf-8")
init_start = ctx_source.index("int\ninit_server_ctx(")
free_start = ctx_source.index("void\nfree_server_ctx(", init_start)
init_body = ctx_source[init_start:free_start]
free_end = ctx_source.index("/* find index", free_start)
free_body = ctx_source[free_start:free_end]
assert "ctx->lsockfd = -1;" in init_body
assert "ctx->cpipe[0] = -1;" in init_body and "ctx->cpipe[1] = -1;" in init_body
assert "max > ((size_t)-1) / sizeof(struct client_ctx)" in init_body
assert "fcntl(ctx->cpipe[0], F_GETFL)" in init_body
assert "fcntl(ctx->cpipe[1], F_GETFL)" in init_body
assert init_body.count("O_NONBLOCK") >= 2
assert "goto fail;" in init_body and "free_server_ctx(ctx);" in init_body
assert "ctx->cpipe[i] = -1;" in free_body and "ctx->lsockfd = -1;" in free_body
for path in SOURCES:
    source = path.read_text(encoding="utf-8")
    init_call = source.index("rc = init_server_ctx(")
    init_guard = source.index("if (0 != rc)", init_call)
    listener_call = source.index("setup_listener(", init_guard)
    assert init_call < init_guard < listener_call, path
    assert "free(asock);" in source[init_guard:listener_call], path
    listener_cleanup = source.index("free_server_ctx(&g_srv);", listener_call)
    assert listener_cleanup < source.index("return rc;", listener_cleanup), path
for token in (
    "test_successful_init_and_idempotent_free",
    "PIPE_BUF",
    "errno == EAGAIN || errno == EWOULDBLOCK",
    "test_allocation_overflow_fails_closed",
    "test_pipe_failure_releases_client_table_in_child",
    "UDPXY server context initialization cleanup regression: PASS",
):
    assert token in ctx_test


# fd 0 is a valid descriptor; -1 is the explicit absent/unowned sentinel.
FD_POLICY = ROOT / "trunk/user/udpxy/src/udpxy_fd_presence_policy.h"
FD_TEST = ROOT / "trunk/user/udpxy/src/test/udpxy_fd_presence_policy.c"
fd_policy = FD_POLICY.read_text(encoding="utf-8")
fd_test = FD_TEST.read_text(encoding="utf-8")
assert "return fd >= 0;" in fd_policy
for token in (
    "udpxy_fd_is_present(-1)",
    "udpxy_fd_is_present(0)",
    "udpxy_fd_is_present(1)",
    "FD_SETSIZE - 1",
    "INT_MAX",
    "UDPXY fd 0 presence policy: PASS",
):
    assert token in fd_test, token


def function_body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:index]
    raise AssertionError("unterminated function: " + signature)


udpxy = (ROOT / "trunk/user/udpxy/src/udpxy.c").read_text(encoding="utf-8")
ctx = (ROOT / "trunk/user/udpxy/src/ctx.c").read_text(encoding="utf-8")
dpkt = (ROOT / "trunk/user/udpxy/src/dpkt.c").read_text(encoding="utf-8")
netop = (ROOT / "trunk/user/udpxy/src/netop.c").read_text(encoding="utf-8")
sloop_s = (ROOT / "trunk/user/udpxy/src/sloop_s.c").read_text(encoding="utf-8")
sloop_p = (ROOT / "trunk/user/udpxy/src/sloop_p.c").read_text(encoding="utf-8")
udpxrec = (ROOT / "trunk/user/udpxy/src/udpxrec.c").read_text(encoding="utf-8")

for signature in (
    "read_command( int sockfd",
    "send_http_response( int sockfd",
    "check_mcast_refresh( int msockfd",
    "sync_dsockbuf_len( int ssockfd",
    "relay_traffic( int ssockfd",
    "udp_relay( int sockfd",
    "report_status( int sockfd",
    "process_command( int new_sockfd",
):
    body_text = function_body(udpxy, signature)
    assert "udpxy_fd_is_present(" in body_text, signature

relay_body = function_body(udpxy, "relay_traffic( int ssockfd")
for token in (
    "udpxy_fd_is_present(dsockfd)",
    "udpxy_fd_is_present(dfilefd)",
):
    assert token in relay_body, token
udp_relay_body = function_body(udpxy, "udp_relay( int sockfd")
for token in (
    "udpxy_fd_is_present(msockfd)",
    "udpxy_fd_is_present(sfilefd)",
    "udpxy_fd_is_present(dfilefd)",
):
    assert token in udp_relay_body, token

tpstat_body = function_body(ctx, "tpstat_read( struct server_ctx* ctx")
assert "udpxy_fd_is_present(readfd)" in tpstat_body
assert dpkt.count("udpxy_fd_is_present(fd)") >= 8
assert "if( !udpxy_fd_is_present(fd) ) return 0;" in dpkt
assert "if( !udpxy_fd_is_present(msockfd) ) return;" in netop

listener_setup_body = function_body(netop, "setup_listener( const char* ipaddr")
listener_failure_cleanup = listener_setup_body[
    listener_setup_body.index("if( 0 != rc )"):]
assert "if( udpxy_fd_is_present(lsock) )" in listener_failure_cleanup
assert "if( lsock )" not in listener_failure_cleanup
assert "saved_errno = errno;" in listener_failure_cleanup
assert "errno = saved_errno;" in listener_failure_cleanup
assert "(void) close( lsock );" in listener_failure_cleanup

timeouts_body = function_body(netop, "set_timeouts( int rsock, int ssock")
assert "udpxy_fd_is_present(rsock)" in timeouts_body
assert "udpxy_fd_is_present(ssock)" in timeouts_body
sockbuf_body = function_body(netop, "get_sockbuf_size( int sockfd")
assert "udpxy_fd_is_present(sockfd)" in sockbuf_body

for source in (sloop_s, sloop_p):
    assert '#include "udpxy_fd_presence_policy.h"' in source
    assert "if (udpxy_fd_is_present(asock[i].fd))" in source
rec_refresh_body = function_body(udpxrec, "check_mcast_refresh( int msockfd")
assert "udpxy_fd_is_present(msockfd)" in rec_refresh_body

for source in (udpxy, ctx, dpkt, netop, sloop_s, sloop_p, udpxrec):
    for forbidden in (
        "sockfd > 0", "msockfd > 0", "msockfd <= 0",
        "readfd > 0", "fd > 0", "fd <= 0",
        "if( rsock )", "if( ssock )", "asock[i].fd > 0",
    ):
        assert forbidden not in source, forbidden

workflow = (ROOT / ".github/workflows/udpxy-select-fd-stability.yml").read_text(
    encoding="utf-8"
)
push, pr = workflow.split("  pull_request:", 1)[0], workflow.split(
    "  pull_request:", 1
)[1].split("permissions:", 1)[0]
for path in (
    ".github/workflows/udpxy-select-fd-stability.yml",
    "trunk/user/udpxy/src/udpxy.c",
    "trunk/user/udpxy/src/ctx.c",
    "trunk/user/udpxy/src/dpkt.c",
    "trunk/user/udpxy/src/netop.c",
    "trunk/user/udpxy/src/sloop_s.c",
    "trunk/user/udpxy/src/sloop_p.c",
    "trunk/user/udpxy/src/udpxrec.c",
    "trunk/user/udpxy/src/udpxy_fd_presence_policy.h",
    "trunk/user/udpxy/src/test/udpxy_fd_presence_policy.c",
    "scripts/check_udpxy_select_fds.py",
):
    quoted = '"' + path + '"'
    assert push.count(quoted) == 1, ("push path missing/duplicated", path)
    assert pr.count(quoted) == 1, ("pull_request path missing/duplicated", path)

print("UDPXY fd 0/negative-sentinel integration contract: PASS")

print("UDPXY select/pselect and server-context lifecycle source contract: PASS")
