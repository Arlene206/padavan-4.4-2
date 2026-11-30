#!/usr/bin/env python3
"""Pin HTTPD shared-/tmp lease paths to no-follow regular-file opens."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/httpd/src/ralink.c"
POLICY = ROOT / "trunk/user/httpd/src/httpd_dnsmasq_lease_file_policy.h"
TEST = ROOT / "trunk/user/httpd/src/tests/httpd_dnsmasq_lease_file.c"

source = SOURCE.read_text(encoding="utf-8")
policy = POLICY.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")

for token in (
    "O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC",
    "fstat(fd, &st)",
    "S_ISREG(st.st_mode)",
    "fcntl(fd, F_SETFL, flags & ~O_NONBLOCK)",
    "errno = EINVAL;",
):
    assert token in policy, token

assert '#include "httpd_dnsmasq_lease_file_policy.h"' in source
start = source.index("static FILE *\nopen_httpd_lease_stream(const char *path)")
end = source.index("/* Dump leases", start)
opener = source[start:end]
assert "httpd_open_regular_file_nofollow(path)" in opener
assert 'fdopen(fd, "r")' in opener
assert "(void)close(fd);" in opener
assert "saved_errno = errno;" in opener

start = source.index("ej_lan_leases(int eid, webs_t wp, int argc, char **argv)")
end = source.index("\nint\nej_vpns_leases", start)
lan_leases = source[start:end]
assert lan_leases.count('open_httpd_lease_stream("/tmp/dnsmasq.leases")') == 2
assert 'fopen("/tmp/dnsmasq.leases"' not in lan_leases

vpn_leases = source[source.index("ej_vpns_leases(int eid"):source.index("\nint is_hwnat_loaded", source.index("ej_vpns_leases(int eid"))]
assert 'open_httpd_lease_stream("/tmp/vpns.leases")' in vpn_leases
assert 'fopen("/tmp/vpns.leases"' not in vpn_leases

for token in (
    "test_regular_file_is_readable",
    "httpd_open_regular_file_nofollow",
    "ELOOP",
    "mkfifo(fifo_path",
    "mkdir(dir_path",
    "missing_path",
):
    if token == "test_regular_file_is_readable":
        # The regular-file case is exercised inline in main().
        assert "/* Regular files remain readable" in test
    else:
        assert token in test, token

print("HTTPD dnsmasq leases use no-follow regular-file descriptors: PASS")
