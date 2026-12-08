#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = (ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpd.c").read_text()
HDR = (ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpd_pidfile_policy.h").read_text()
TEST = (ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/pptpd_pidfile_policy_test.c").read_text()

def body(text, signature):
    start = text.rindex(signature)
    opening = text.index("{", start + len(signature))
    depth = 0
    for pos in range(opening, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[opening + 1:pos]
    raise AssertionError(signature)

main = body(SRC, "int main(int argc, char **argv)")
d = main[main.index("if (daemon(0, 0) == -1)"):main.index('openlog("pptpd"', main.index("if (daemon(0, 0) == -1)"))]
assert 'syslog_perror("daemon")' in d and "return 1;" in d
assert main.index("if (log_pid(pid_file) != 0)") < main.index("pptp_manager(argc, argv)")
assert "return 1;" in main[main.index("if (log_pid(pid_file) != 0)"):main.index("pptp_manager(argc, argv)")]

writer = body(SRC, "static int log_pid(const char *pid_file)")
assert "O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC" in writer
assert "pptpd_pidfile_fd_is_safe(fd, geteuid())" in writer
assert "pptpd_pidfile_write_record(fd, getpid())" in writer
assert "fopen(" not in writer and "fprintf(" not in writer
assert "PPTPD_PIDFILE_MAX_EINTR 8U" in HDR
assert "st.st_nlink != 1" in HDR and "S_IWGRP | S_IWOTH" in HDR
assert "if (n == 0" in HDR and "errno == EINTR" in HDR
for test in ("test_fd_policy", "test_partial_and_interrupted_writes",
             "test_bounded_eintr_and_truncate_failure"):
    assert test in TEST
print("PoPToP daemon and pidfile fail-closed source contract: PASS")
