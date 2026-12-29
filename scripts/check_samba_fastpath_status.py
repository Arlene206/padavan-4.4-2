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
require("errno=selector_status;returnselector_status;" in compact and
        "errno=presence_status;returnpresence_status;" in compact and
        "errno=address_status;returnaddress_status;" in compact and
        "errno=publish_status;returnpublish_status;" in compact,
        "selector, process, address and publication failures must be returned")
require("samba_fastpath_presence_status(state,scan_error)" in compact,
        "UNKNOWN process inventory must propagate its captured scan error")
require("samba_fastpath_address_status(lookup_errno,lan_ip!=INADDR_ANY,&lan_ip_available)" in compact,
        "LAN address probe must distinguish no address from backend errors")
require("errno=0;lan_ip=get_lan_ip4();" in compact,
        "LAN address probe must clear and capture errno around the checked getter")
require("if(address_status!=0)" in compact and "lan_ip=0;" in compact,
        "failed LAN address probes must publish the safe disabled address")
require('selector_read_status=storage_read_integer_status("st_samba_fp",0,&configured);' in compact,
        "selector must be read through the checked NVRAM API")
require("samba_fastpath_selector_status(selector_read_status,configured,&configured)" in compact,
        "selector read status and boolean value must both be validated")
require("selector_status!=0" in compact and "errno=selector_status;returnselector_status;" in compact,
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
    "samba_fastpath_presence_status(PROCESS_PRESENCE_RUNNING, 0) == 0",
    "samba_fastpath_presence_status(PROCESS_PRESENCE_ABSENT, 0) == 0",
    "samba_fastpath_presence_status(PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES",
    "samba_fastpath_presence_status((enum process_presence)9, 0) == EINVAL",
    "samba_fastpath_address_status(0, 1, &available) == 0",
    "samba_fastpath_address_status(EADDRNOTAVAIL, 0, &available) == 0",
    "samba_fastpath_address_status(EACCES, 0, &available) == EACCES",
    "samba_fastpath_address_status(-1, 0, &available) == EIO",
    "samba_fastpath_address_status(0, 2, &available) == EINVAL",
    "samba_fastpath_address_status(0, 1, NULL) == EINVAL",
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

nmbd_call = run.index('if (samba_ensure_daemon("nmbd", &nmbd_snapshot) != 0)')
nmbd_capture = run.index(
    "operation_errno = rc_first_service_start_errno(", nmbd_call)
smbd_call = run.index('if (samba_ensure_daemon("smbd", &smbd_snapshot) != 0)')
smbd_capture = run.index(
    "operation_errno = rc_first_service_start_errno(", smbd_call)
post_errno_clear = run.rindex("errno = 0;", 0, post)
post_capture = run.index(
    "operation_errno = rc_first_service_start_errno(", post)
out = run.index("\nout:")
out_fallback = run.index(
    "if (result != 0 && operation_errno == 0)", out)
require(run.rindex("errno = 0;", 0, nmbd_call) < nmbd_call < nmbd_capture <
        run.rindex("errno = 0;", 0, smbd_call) < smbd_call < smbd_capture <
        post_errno_clear < post < post_capture < post_result < out_fallback,
        "required daemon and post-fastpath failures must be captured before later work")
require("test_run_samba_daemon_and_fastpath_first_error_survives_logging" in test,
        "Samba required-daemon first-error regression is missing")

restart = body(lan_source, "full_restart_lan(void)")
require('lan_restart_record_status(&restart_status, "update SMB fastpath owner address",' in restart and
        "config_smb_fastpath_status(1)" in restart,
        "LAN restart must aggregate SMB fastpath publication errors")

print("Samba fastpath write status propagation and lifecycle gates: PASS")
