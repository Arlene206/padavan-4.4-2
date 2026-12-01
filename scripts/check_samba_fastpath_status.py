#!/usr/bin/env python3
"""Check Samba fastpath sysfs errors are visible to lifecycle callers."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


def require(condition, message):
    if not condition:
        raise SystemExit("Samba fastpath status contract: FAIL: " + message)


rc = ROOT / "trunk/user/rc/src"
services = (rc / "services_stor.c").read_text()
lan_source = (rc / "net_lan.c").read_text()
header = (rc / "rc.h").read_text()
policy = (rc / "samba_fastpath_policy.h").read_text()
test = (rc / "tests/samba_fastpath_policy.c").read_text()

require("int config_smb_fastpath_status(int check_pid);" in header,
        "status-returning API must be public")
require("void config_smb_fastpath(int check_pid);" in header,
        "legacy advisory API must remain available")

config = body(services, "config_smb_fastpath_status(int check_pid)")
compact = "".join(config.split())
require('write_status=fput_int("/proc/net/netfilter/nf_fp_smb",ntohl(lan_ip));' in compact,
        "status API must capture the real sysfs write result")
require("publish_status=samba_fastpath_config_status(write_status);" in compact and
        "if(publish_status!=0)" in compact,
        "sysfs failure must be normalized and exposed")
require("errno=selector_status;return selector_status;" in compact and
        "errno=publish_status;return publish_status;" in compact,
        "selector and publication failures must both be returned")
require('selector_read_status=storage_read_integer_status("st_samba_fp",0,&configured);' in compact,
        "selector must be read through the checked NVRAM API")
require("samba_fastpath_selector_status(selector_read_status,configured,&configured)" in compact,
        "selector read status and boolean value must both be validated")
require("selector_status!=0" in compact and "errno=selector_status;return selector_status;" in compact,
        "selector failures must be returned after attempting a fail-closed disable write")
require("publish_status=samba_fastpath_config_status(write_status);" in compact,
        "optional proc-file write semantics must remain normalized")
require("samba_fastpath_selector_status" in policy,
        "selector read policy is missing")
require("samba_fastpath_config_status" in policy,
        "write-result policy is missing")

for case in (
    "samba_fastpath_selector_status(0, 1, &configured) == 0",
    "samba_fastpath_selector_status(0, 0, &configured) == 0",
    "samba_fastpath_selector_status(EIO, 1, &configured) == EIO",
    "samba_fastpath_selector_status(EACCES, 1, &configured) == EACCES",
    "samba_fastpath_selector_status(-1, 1, &configured) == EIO",
    "samba_fastpath_selector_status(0, 2, &configured) == EINVAL",
    "samba_fastpath_selector_status(0, -1, &configured) == EINVAL",
    "samba_fastpath_selector_status(0, 1, NULL) == EINVAL",
    "samba_fastpath_config_status(0) == 0",
    "samba_fastpath_config_status(ENOENT) == 0",
    "samba_fastpath_config_status(EIO) == EIO",
    "samba_fastpath_config_status(EACCES) == EACCES",
    "samba_fastpath_config_status(-1) == EIO",
):
    require(case in test, "regression test missing " + case)

run = body(services, "int run_samba(void)")
calls = [i for i in range(len(run))
         if run.startswith("fastpath_status = config_smb_fastpath_status(1);", i)]
require(len(calls) == 2, "Samba reload must check fastpath before and after daemon transitions")
pre = calls[0]
post = calls[1]
pre_abort = run.index("goto out;", pre)
daemon_start = run.index('samba_ensure_daemon("nmbd"', pre)
post_result = run.index("if (daemon_failed)", post)
require(pre < pre_abort < daemon_start < post < post_result,
        "stale fastpath must be cleared before any daemon transition")
require("daemon_failed = 1;" in run[post:post_result],
        "failed post-transition fastpath publication must fail the service result")

restart = body(lan_source, "full_restart_lan(void)")
require('lan_restart_record_status(&restart_status, "update SMB fastpath owner address",' in restart and
        "config_smb_fastpath_status(1)" in restart,
        "LAN restart must aggregate SMB fastpath publication errors")

print("Samba fastpath write status propagation and lifecycle gates: PASS")
