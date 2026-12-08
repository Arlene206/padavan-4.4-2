#!/usr/bin/env python3
"""Pin BusyBox's generic PID-file write and removal lifecycle."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BB = ROOT / "trunk/user/busybox/busybox-1.24.x"
SOURCE = (BB / "libbb/pidfile.c").read_text(encoding="utf-8")
API = (BB / "include/libbb.h").read_text(encoding="utf-8")
POLICY = (BB / "include/pidfile_policy.h").read_text(encoding="utf-8")
TEST = (BB / "libbb/tests/pidfile_policy.c").read_text(encoding="utf-8")
WORKFLOW = (ROOT / ".github/workflows/busybox-procps-stat-regression.yml").read_text(encoding="utf-8")
DHCPD = (BB / "networking/udhcp/dhcpd.c").read_text(encoding="utf-8")
DHCP_CONFIG = (BB / "networking/udhcp/files.c").read_text(encoding="utf-8")
D6_DHCPC = (BB / "networking/udhcp/d6_dhcpc.c").read_text(encoding="utf-8")

start = SOURCE.index("int FAST_FUNC write_pidfile(const char *path)")
end = SOURCE.index("\nvoid FAST_FUNC remove_pidfile_safe", start)
writer = SOURCE[start:end]
assert "bb_pidfile_open_flags()" in writer
assert "wrote_pidfile = 0;" not in writer
empty_path = writer.index("if (!path || !path[0])")
assert writer.index("return 0;", empty_path) > empty_path
open_failure = writer.index("if (pid_fd < 0)")
assert writer.index("return -1;", open_failure) > open_failure
successful_publication = writer.index("wrote_pidfile = 1;")
assert writer.index("return 0;", successful_publication) > successful_publication
failure_cleanup = writer.index("errno = saved_errno;")
assert writer.index("return -1;", failure_cleanup) > failure_cleanup
assert "O_TRUNC" not in writer
assert "fstat(pid_fd, &sb)" in writer
assert "bb_pidfile_stat_is_safe(&sb, geteuid())" in writer
assert writer.index("fstat(pid_fd, &sb)") < writer.index("bb_pidfile_path_is_same") < writer.index("ftruncate(pid_fd, 0)") < writer.index("bb_pidfile_write_all")
assert "created_by_us || did_truncate" in writer
assert "bb_pidfile_unlink_if_same" in writer
assert "close(pid_fd)" in writer
assert "int write_pidfile(const char *path) FAST_FUNC;" in API
assert "#define write_pidfile(path)  (0)" in API
assert "if (wrote_pidfile)" in SOURCE and "remove_pidfile_safe(path)" in API
assert "bb_pidfile_unlink_if_same(path, wrote_pidfile_dev," in SOURCE and "wrote_pidfile_ino);" in SOURCE
assert "O_NOFOLLOW" in POLICY and "O_NONBLOCK" in POLICY
assert "O_NOCTTY" in POLICY and "O_CLOEXEC" in POLICY
assert "st->st_uid != owner" in POLICY and "st->st_nlink != 1" in POLICY
assert "test_open_flags" in TEST and "test_target_validation" in TEST
assert "test_path_identity_cleanup" in TEST and "test_complete_write" in TEST
assert "test_write_failure_propagation" in TEST
assert "if (write_pidfile(server_config.pidfile) != 0)" in DHCPD
assert "bb_perror_msg_and_die" in DHCPD
dhcp_pidfile_check = DHCPD.index("if (write_pidfile(server_config.pidfile) != 0)")
dhcp_started_message = DHCPD.index("started", dhcp_pidfile_check)
dhcp_loop_setup = DHCPD.index("option = udhcp_find_option", dhcp_started_message)
assert dhcp_pidfile_check < dhcp_started_message < dhcp_loop_setup
assert '"/var/run/udhcpd.pid"' in DHCP_CONFIG
assert "if (!..)" not in DHCPD
assert "static int client_background(void)" in D6_DHCPC
assert "if (write_pidfile(client_config.pidfile) != 0)" in D6_DHCPC
d6_start_check = D6_DHCPC.index("if (write_pidfile(client_config.pidfile) != 0)")
d6_started = D6_DHCPC.index("started", d6_start_check)
d6_signal_pipe = D6_DHCPC.index("udhcp_sp_setup", d6_started)
assert d6_start_check < d6_started < d6_signal_pipe
background_helper = D6_DHCPC.index("static int client_background(void)")
background_publish = D6_DHCPC.index("write_pidfile(client_config.pidfile)", background_helper)
background_return = D6_DHCPC.index("return -1;", background_publish)
assert background_publish < background_return
assert "if (client_background() != 0)" in D6_DHCPC
assert "after backgrounding without a lease" in D6_DHCPC
assert "after binding; deconfiguring active lease" in D6_DHCPC
assert "d6_schedule_deconfig_retry(RELEASED);" in D6_DHCPC

for path in (
    "trunk/user/busybox/busybox-1.24.x/libbb/pidfile.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcpd.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/files.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/d6_dhcpc.c",
    "trunk/user/busybox/busybox-1.24.x/include/pidfile_policy.h",
    "trunk/user/busybox/busybox-1.24.x/libbb/tests/pidfile_policy.c",
    "scripts/check_busybox_pidfile.py",
):
    assert path in WORKFLOW, f"workflow must run when {path} changes"
assert "busybox-pidfile-regression" in WORKFLOW
assert "python3 scripts/check_busybox_pidfile.py" in WORKFLOW

print("BusyBox generic PID-file target and lifecycle source contract: PASS")
