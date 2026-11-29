#!/usr/bin/env python3
"""Pin safe descriptor validation before UDPXY select/pselect fd_set use."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "trunk/user/udpxy/src/udpxy_select_fd_policy.h"
TEST = ROOT / "trunk/user/udpxy/src/test/udpxy_select_fd_policy.c"
SOURCES = (
    ROOT / "trunk/user/udpxy/src/sloop_p.c",
    ROOT / "trunk/user/udpxy/src/sloop_s.c",
)

policy = HEADER.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")
assert "#include <sys/select.h>" in policy
assert "fd >= 0 && fd < FD_SETSIZE" in policy
for token in (
    "FD_SETSIZE - 1",
    "FD_SETSIZE)",
    "INT_MAX",
    "UDPXY select descriptor boundary policy: PASS",
):
    assert token in test

for path in SOURCES:
    source = path.read_text(encoding="utf-8")
    assert '#include "udpxy_select_fd_policy.h"' in source, path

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

print("UDPXY select/pselect descriptor source contract: PASS")
