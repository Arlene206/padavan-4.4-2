#!/usr/bin/env python3
"""Check HTTPD listener descriptors before they enter select() fd_sets."""
from pathlib import Path

root = Path("trunk/user/httpd/src")
source = (root / "httpd.c").read_text()
policy = (root / "httpd_select_fd_policy.h").read_text()
test = (root / "tests/httpd_select_fd_policy.c").read_text()
makefile = (root / "Makefile").read_text()
workflow = Path(".github/workflows/httpd-select-fd-stability.yml").read_text()


def body(text, signature):
    start = text.index(signature)
    brace = text.index("{", start)
    depth = 0
    for pos in range(brace, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


listener = body(source, "initialize_listen_socket(usockaddr* usaP, int http_port)")
socket_create = listener.index("listen_fd = socket(")
fd_guard = listener.index("if (!httpd_select_fd_valid(listen_fd))")
fcntl = listener.index("fcntl( listen_fd, F_SETFD, FD_CLOEXEC );")
assert socket_create < fd_guard < fcntl
reject = listener[fd_guard:fcntl]
assert "saved_errno = EINVAL;" in reject
assert reject.index("close(listen_fd)") < reject.index("errno = saved_errno;")
assert "return -1;" in reject

main = body(source, "main(int argc, char **argv)")
assert "FD_SET(listen_fd[i], &rfds);" in main
assert "FD_ISSET(listen_fd[i], &rfds)" in main
assert "if (item->fd >= FD_SETSIZE || pool.count >= MAX_HTTP_CLIENTS)" in main

for token in (
    '#include "httpd_select_fd_policy.h"',
    "httpd_select_fd_valid(listen_fd)",
    "FD_SETSIZE",
):
    assert token in source or token in policy, token
assert "return fd >= 0 && fd < FD_SETSIZE;" in policy
assert "httpd.o: httpd_select_fd_policy.h" in makefile
assert makefile.splitlines()[0] == ".DEFAULT_GOAL := all"
assert "all: $(OBJS) Makefile" in makefile
assert "$(CC) -o $(EXEC) $(OBJS) $(LDFLAGS)" in makefile

for token in (
    "httpd_select_fd_valid(-1)",
    "httpd_select_fd_valid(0)",
    "httpd_select_fd_valid(FD_SETSIZE - 1)",
    "httpd_select_fd_valid(FD_SETSIZE)",
    "httpd_select_fd_valid(INT_MAX)",
):
    assert token in test, token

for path in (
    "trunk/user/httpd/src/httpd.c",
    "trunk/user/httpd/src/Makefile",
    "trunk/user/httpd/src/httpd_select_fd_policy.h",
    "trunk/user/httpd/src/tests/httpd_select_fd_policy.c",
    "scripts/check_httpd_select_fd.py",
    ".github/workflows/httpd-select-fd-stability.yml",
):
    assert workflow.count('"' + path + '"') >= 2, path
assert "httpd_select_fd_policy.c" in workflow
assert "check_httpd_select_fd.py" in workflow

print("HTTPD listener select-descriptor bounds source contract: PASS")
