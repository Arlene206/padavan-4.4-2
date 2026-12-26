#!/usr/bin/env python3
"""Pin HTTPD shared-/tmp lease readers to no-follow regular-file streams."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/httpd/src/ralink.c"
WEBEX = ROOT / "trunk/user/httpd/src/web_ex.c"
POLICY = ROOT / "trunk/user/httpd/src/httpd_dnsmasq_lease_file_policy.h"
TEST = ROOT / "trunk/user/httpd/src/tests/httpd_dnsmasq_lease_file.c"

source = SOURCE.read_text(encoding="utf-8")
webex = WEBEX.read_text(encoding="utf-8")
policy = POLICY.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")

for token in (
    "O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC",
    "fstat(fd, &st)",
    "S_ISREG(st.st_mode)",
    "fcntl(fd, F_SETFL, flags & ~O_NONBLOCK)",
    "errno = EINVAL;",
    "httpd_open_regular_file_stream(const char *path)",
    'fdopen(fd, "r")',
    "(void)close(fd);",
):
    assert token in policy, token

assert '#include "httpd_dnsmasq_lease_file_policy.h"' in source
assert '#include "httpd_dnsmasq_lease_file_policy.h"' in webex

start = source.index("ej_lan_leases(int eid, webs_t wp, int argc, char **argv)")
end = source.index("\nint\nej_vpns_leases", start)
lan_leases = source[start:end]
assert lan_leases.count('httpd_open_regular_file_stream("/tmp/dnsmasq.leases")') == 2
assert 'fopen("/tmp/dnsmasq.leases"' not in lan_leases

vpn_start = source.index("ej_vpns_leases(int eid")
vpn_end = source.index("\nint is_hwnat_loaded", vpn_start)
vpn_leases = source[vpn_start:vpn_end]
assert 'httpd_open_regular_file_stream("/tmp/vpns.leases")' in vpn_leases
assert 'fopen("/tmp/vpns.leases"' not in vpn_leases

json_start = webex.index("static int ej_get_vpns_client(int eid, webs_t wp, int argc, char **argv)")
json_end = webex.index("\nstruct cpu_stats", json_start)
json_vpn_leases = webex[json_start:json_end]
assert 'httpd_open_regular_file_stream("/tmp/vpns.leases")' in json_vpn_leases
assert 'fopen("/tmp/vpns.leases"' not in json_vpn_leases

for token in (
    "httpd_open_regular_file_nofollow",
    "httpd_open_regular_file_stream",
    "expect_stream_rejected",
    "ELOOP",
    "mkfifo(fifo_path",
    "mkdir(dir_path",
    "missing_path",
):
    assert token in test, token
assert "/* Regular files remain readable" in test

print("HTTPD DNSMasq and VPN lease readers use no-follow regular-file streams: PASS")
