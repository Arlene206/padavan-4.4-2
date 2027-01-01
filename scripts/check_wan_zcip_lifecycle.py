#!/usr/bin/env python3
"""Guard WAN ZeroConf monitor shutdown/callback lifetime contracts."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]


def read(path):
    return (ROOT / path).read_text(encoding="utf-8")


def require(condition, message):
    if not condition:
        raise SystemExit(message)


zcip = read("trunk/user/busybox/busybox-1.24.x/networking/zcip.c")
policy = read("trunk/user/busybox/busybox-1.24.x/networking/zcip_shutdown_policy.h")
test = read("trunk/user/busybox/busybox-1.24.x/networking/tests/zcip_shutdown_policy.c")
wan = read("trunk/user/rc/src/net_wan.c")
workflow = read(".github/workflows/wan-dhcp-callback-stability.yml")

require('#include "zcip_shutdown_policy.h"' in zcip,
        "zcip must use the shared shutdown signal policy")
require("spawn_and_wait(argv + 1)" in zcip,
        "zcip must continue waiting for the callback child")
require("sigaction(SIGTERM, &shutdown_action, NULL)" in zcip,
        "zcip must install its graceful SIGTERM handler")
require(zcip.index("sigaction(SIGTERM, &shutdown_action, NULL)") <
        zcip.index('run(script_argv, "init", 0)'),
        "install SIGTERM handling before the first callback")
require("FD_CLOEXEC" in zcip and "O_NONBLOCK" in zcip,
        "the shutdown self-pipe must be close-on-exec and nonblocking")
require("zcip_shutdown_pipe_init()" in zcip and
        zcip.index("zcip_shutdown_pipe_init()") < zcip.index("while (1)"),
        "initialize the self-pipe before entering the ARP monitor")
require("poll(fds, 2, timeout_ms)" in zcip and
        "fds[1].revents" in zcip,
        "the ARP monitor must poll its shutdown self-pipe")
require("n = safe_poll(fds, 1, timeout_ms)" not in zcip,
        "safe_poll retries EINTR and can swallow graceful stop requests")

for callback in (
    'run(script_argv, "init", 0)',
    'config_status = run(script_argv, "config", chosen_nip)',
    'run(script_argv, "deconfig", chosen_nip)',
    'cleanup_status = run(script_argv, "deconfig", chosen_nip)',
):
    pos = zcip.index(callback)
    require("zcip_shutdown_is_requested(zcip_stop_requested)" in zcip[pos:pos + 420],
            "check shutdown after callback: " + callback)

stop_pos = wan.index("stop_wan_locked(void)")
lock_pos = wan.index("iptv_lock_fd = iptv_proxy_lifecycle_lock_acquire();", stop_pos)
zcip_stop_pos = wan.index("kill_services(svcs_zcip, 30, 0)", stop_pos)
require(zcip_stop_pos < lock_pos,
        "drain ZeroConf callbacks before taking IPTV lifecycle lock")
zcip_list = re.search(r'char\s*\*\s*svcs_zcip\[\]\s*=\s*\{(.*?)\};',
                      wan[stop_pos:], re.S)
wan_list = re.search(r'char\s*\*\s*svcs_wan\[\]\s*=\s*\{(.*?)\};',
                     wan[stop_pos:], re.S)
require(zcip_list is not None and '"zcip-viptv"' in zcip_list.group(1) and
        '"zcip"' in zcip_list.group(1),
        "both ZeroConf monitors must use the graceful pre-lock barrier")
require(wan_list is not None and '"zcip-viptv"' not in wan_list.group(1) and
        re.search(r'"zcip"', wan_list.group(1)) is None,
        "do not stop ZeroConf after taking IPTV lifecycle lock")
dyn_pos = wan.index("wan_viptv_dynamic_stop_callback(void *opaque)")
require("kill_services(services, 30, 0)" in wan[dyn_pos:dyn_pos + 600],
        "IPTV ZeroConf rollback must not force-kill an active callback")

require("zcip_shutdown_record_signal" in policy and
        "signal_number == SIGTERM" in policy,
        "only SIGTERM should latch shutdown")
require("SIGTERM" in test and "poll(" in test and "waitpid(" in test and
        "kill(supervisor_pid, SIGTERM)" in test,
        "host regression must cover wakeup and in-flight callback draining")


def workflow_paths(trigger, end_marker):
    start = workflow.index("  " + trigger + ":")
    path_start = workflow.index("    paths:", start)
    if end_marker == "jobs":
        end = workflow.index("\njobs:", path_start)
    else:
        end = workflow.index("  " + end_marker + ":", path_start)
    return set(re.findall(r'^\s*-\s+"([^"]+)"\s*$',
                          workflow[path_start:end], re.M))


push_paths = workflow_paths("push", "pull_request")
pr_paths = workflow_paths("pull_request", "jobs")
required_paths = {
    "scripts/check_wan_zcip_lifecycle.py",
    "trunk/user/busybox/busybox-1.24.x/networking/zcip.c",
    "trunk/user/busybox/busybox-1.24.x/networking/zcip_shutdown_policy.h",
    "trunk/user/busybox/busybox-1.24.x/networking/tests/zcip_shutdown_policy.c",
    "trunk/user/rc/src/net_wan.c",
}
require(required_paths.issubset(push_paths),
        "WAN ZeroConf source/test paths missing from push trigger")
require(required_paths.issubset(pr_paths),
        "WAN ZeroConf source/test paths missing from pull_request trigger")
require("Compile and run WAN ZeroConf callback drain-on-stop regression" in workflow and
        "python3 scripts/check_wan_zcip_lifecycle.py" in workflow,
        "WAN workflow must compile the regression and run source checks")

print("WAN ZeroConf callback lifecycle contract: PASS")
