#!/usr/bin/env python3
from pathlib import Path

BASE = Path("trunk/user/miniupnpd/miniupnpd-2.x")
POLICY = (BASE / "miniupnpd_select_fd_policy.h").read_text()
TEST = (BASE / "tests/miniupnpd_select_fd_policy_test.c").read_text()
MAIN = (BASE / "miniupnpd.c").read_text()
EVENTS = (BASE / "upnpevents.c").read_text()
ASYNC = (BASE / "asyncsendto.c").read_text()

assert "fd < 0" in POLICY and "fd >= FD_SETSIZE" in POLICY
assert "FD_SET(fd, set);" in POLICY and "FD_ISSET(fd, set)" in POLICY
for source in (MAIN, EVENTS, ASYNC):
    assert "FD_SET(" not in source, "unchecked FD_SET remains"
    assert "FD_ISSET(" not in source, "unchecked FD_ISSET remains"
assert "miniupnpd_add_select_fd(&readset" in MAIN
assert "miniupnpd_add_select_fd(&writeset" in MAIN
assert "closing HTTP client socket" in MAIN
assert "e->state = EToDelete;" in MAIN
assert "miniupnpd_select_fd_is_valid(e->socket)" in MAIN
assert "if(i < 0)" in MAIN and "get_sendto_fds(&writeset" in MAIN
assert "miniupnpd_select_fd_is_valid(obj->s)" in EVENTS
assert "miniupnpd_select_fd_add(writeset, obj->s, max_fd)" in EVENTS
assert "miniupnpd_select_fd_add(readset, obj->s, max_fd)" in EVENTS
assert "miniupnpd_select_fd_is_set(readset, obj->s)" in EVENTS
assert "miniupnpd_select_fd_add(writefds, elt->sockfd, max_fd)" in ASYNC
assert "miniupnpd_select_fd_is_set(writefds, elt->sockfd)" in ASYNC
assert "finalize_sendto: dropping socket" in ASYNC
for marker in (
    "test_valid_boundaries",
    "test_invalid_boundaries_do_not_change_fdset_maximum",
    "test_invalid_helper_arguments_fail_closed",
):
    assert marker in TEST
for name in ("Makefile.linux", "Makefile.linux_nft"):
    assert (BASE / name).read_text().count("miniupnpd_select_fd_policy.h") == 3
print("PASS: MiniUPnP select descriptor bounds source contract")
