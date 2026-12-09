#!/usr/bin/env python3
from pathlib import Path

BASE = Path("trunk/user/miniupnpd/miniupnpd-2.x")
POLICY = (BASE / "miniupnpd_select_fd_policy.h").read_text()
TEST = (BASE / "tests/miniupnpd_select_fd_policy_test.c").read_text()
MAIN = (BASE / "miniupnpd.c").read_text()
EVENTS = (BASE / "upnpevents.c").read_text()
ASYNC = (BASE / "asyncsendto.c").read_text()
CONTROL_POLICY = (BASE / "miniupnpd_control_accept_policy.h").read_text()
CONTROL_TEST = (BASE / "tests/miniupnpd_control_accept_policy_test.c").read_text()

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

control_start = MAIN.index(
    "if((sctl >= 0) && miniupnpd_select_fd_is_set(&readset, sctl))"
)
control_end = MAIN.index("#endif", control_start)
control_accept = MAIN[control_start:control_end]
accept_call = control_accept.index("accept(sctl, NULL, NULL)")
accept_error = control_accept.index("if (s < 0)", accept_call)
error_policy = control_accept.index("miniupnpd_control_accept_error_should_log(errno)", accept_error)
accept_log = control_accept.index('syslog(LOG_DEBUG, "sctl! : accepted control connection fd=%d", s)')
allocation = control_accept.index("tmp = malloc(sizeof(struct ctlelem))")
assert accept_call < accept_error < error_policy < accept_log < allocation
assert "clientname.sun_path" not in control_accept
assert "accept(sctl, (struct sockaddr *)&clientname" not in control_accept
assert "error != EINTR" in CONTROL_POLICY
assert "error != EAGAIN" in CONTROL_POLICY
assert "error != EWOULDBLOCK" in CONTROL_POLICY
assert "PASS: MiniUPnP control socket accept error policy" in CONTROL_TEST
print("PASS: MiniUPnP control socket accept and peer-address logging contract")
for marker in (
    "test_valid_boundaries",
    "test_invalid_boundaries_do_not_change_fdset_maximum",
    "test_invalid_helper_arguments_fail_closed",
):
    assert marker in TEST
for name in ("Makefile.linux", "Makefile.linux_nft"):
    assert (BASE / name).read_text().count("miniupnpd_select_fd_policy.h") == 3
print("PASS: MiniUPnP select descriptor bounds source contract")
