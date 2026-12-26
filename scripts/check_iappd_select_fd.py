#!/usr/bin/env python3
"""Verify IAPP descriptor, receive, and event-log persistence safety."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/ralinkiappd/src/rtmpiapp.c"
POLICY = ROOT / "trunk/user/ralinkiappd/src/iapp_select_fd_policy.h"
DEADLINE_POLICY = ROOT / "trunk/user/ralinkiappd/src/iapp_tcp_deadline_policy.h"
DEADLINE_TEST = ROOT / "trunk/user/ralinkiappd/tests/iapp_select_fd_policy.c"
EVENT_LOG_POLL_POLICY = ROOT / "trunk/user/ralinkiappd/src/iapp_event_log_poll_policy.h"
IAPPD_SCRIPT = ROOT / "trunk/user/ralinkiappd/iappd.sh"
IAPPD_LIFECYCLE_TEST = ROOT / "trunk/user/ralinkiappd/tests/iappd_lifecycle.sh"
DEV_INIT_SCRIPT = ROOT / "trunk/user/scripts/files/sbin/dev_init.sh"
DEV_INIT_BOOT_TEST = ROOT / "trunk/user/scripts/tests/dev_init_boot_policy.sh"


def extract_function(source: str, name: str) -> str:
    matches = list(re.finditer(r"\b(?:static\s+)?VOID\s+" + re.escape(name) + r"\s*\(", source))
    if not matches:
        raise SystemExit("FAIL: missing " + name + " definition")
    start = matches[-1].start()
    opening = source.find("{", matches[-1].end())
    if opening < 0:
        raise SystemExit("FAIL: missing " + name + " body")

    depth = 0
    state = "code"
    i = opening
    while i < len(source):
        ch = source[i]
        nxt = source[i + 1] if i + 1 < len(source) else ""
        if state == "code":
            if ch == "\"":
                state = "string"
            elif ch == "'":
                state = "char"
            elif ch == "/" and nxt == "*":
                state = "block_comment"
                i += 1
            elif ch == "/" and nxt == "/":
                state = "line_comment"
                i += 1
            elif ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return source[start:i + 1]
        elif state == "string":
            if ch == "\\":
                i += 1
            elif ch == "\"":
                state = "code"
        elif state == "char":
            if ch == "\\":
                i += 1
            elif ch == "'":
                state = "code"
        elif state == "block_comment":
            if ch == "*" and nxt == "/":
                state = "code"
                i += 1
        elif state == "line_comment":
            if ch == "\n":
                state = "code"
        i += 1

    raise SystemExit("FAIL: unterminated " + name + " body")


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit("FAIL: " + message)


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    policy = POLICY.read_text(encoding="utf-8")
    iappd_script = IAPPD_SCRIPT.read_text(encoding="utf-8")
    iappd_lifecycle_test = IAPPD_LIFECYCLE_TEST.read_text(encoding="utf-8")
    dev_init = DEV_INIT_SCRIPT.read_text(encoding="utf-8")
    dev_init_boot_test = DEV_INIT_BOOT_TEST.read_text(encoding="utf-8")
    require('#include "iapp_select_fd_policy.h"' in source,
            "Linux event loop must include the checked select descriptor policy")
    require("fd >= FD_SETSIZE" in policy,
            "policy must reject descriptors at and above FD_SETSIZE")
    require("umask 077" in iappd_script and "iappd_lifecycle_lock_path" in iappd_script,
            "IAPP lifecycle lock directory must be created under a private umask")
    require("stat -c '%u %a' \"$iappd_lifecycle_lock_path\"" in iappd_script and
            "stat -c '%u %h %a' \"$iappd_lifecycle_lock_path/pid\"" in iappd_script and
            '[ "$2" != "700" ]' in iappd_script and
            '[ "$3" != "600" ]' in iappd_script,
            "existing IAPP lifecycle locks must have trusted owner and exact private modes")
    require("zero-umask-iappd-lock" in iappd_lifecycle_test and
            "umask 0000" in iappd_lifecycle_test and
            '"700"' in iappd_lifecycle_test and
            "insecure-iappd-lock" in iappd_lifecycle_test and
            "insecure-owner-iappd-lock" in iappd_lifecycle_test and
            "pid-link" in iappd_lifecycle_test,
            "IAPP lifecycle regression must enforce a private lock under PID 1 umask")
    require("iappd_lifecycle_lock_path=${IAPPD_LIFECYCLE_LOCK_DIR:-/var/lock/ralinkiappd/lifecycle.lock}" in iappd_script,
            "IAPP lifecycle lock must live below the protected /var/lock namespace")
    sticky_lock_parent = "required_dir 1777 /var/lock || exit 1"
    private_iapp_lock_dir = "required_dir 700 /var/lock/ralinkiappd || exit 1"
    coldplug_start = "mdev -s || exit 1"
    require(sticky_lock_parent in dev_init and private_iapp_lock_dir in dev_init and
            dev_init.index(sticky_lock_parent) < dev_init.index(private_iapp_lock_dir) < dev_init.index(coldplug_start),
            "PID1 must provision the private IAPP lock directory under sticky /var/lock before mdev coldplug")
    require("required_dir 700 /var/lock/ralinkiappd" in dev_init_boot_test and
            '"-p /var/lock/ralinkiappd"' in dev_init_boot_test and
            '"700 /var/lock/ralinkiappd"' in dev_init_boot_test,
            "dev_init boot regression must cover private IAPP lock namespace provisioning")

    body = extract_function(source, "IAPP_RcvHandler")
    loop_start = body.find("while(1)")
    require(loop_start >= 0, "IAPP receive event loop is missing")
    linux_start = body.find("#ifdef IAPP_OS_LINUX", loop_start)
    linux_else_marker = "#else\n\t\tFD_SET(pCtrlBK->SocketUdpSend, &FdSet);"
    linux_else = body.find(linux_else_marker, linux_start)
    require(linux_start >= 0 and linux_else > linux_start,
            "Linux event loop must have a checked registration branch")
    linux_branch = body[linux_start:linux_else]

    required_fds = (
        "pCtrlBK->SocketUdpSend",
        "pCtrlBK->SocketTcpRcv",
        "pCtrlBK->SocketRawRRB",
        "pCtrlBK->SocketRawDrv",
        "pCtrlBK->PipeRawDrv[FT_KDP_PIPE_ID_READ]",
    )
    for descriptor in required_fds:
        call = "iapp_select_fd_add(&FdSet, " + descriptor + ", &SockMax)"
        require(call in linux_branch,
                "Linux FD_SET registration bypasses the guard for " + descriptor)

    require("FD_SET(" not in linux_branch,
            "Linux branch must not call FD_SET outside the checked helper")
    require("SockMax = -1;" in linux_branch,
            "Linux select maximum must be rebuilt from validated descriptors")
    require("DBGPRINT(RT_DEBUG_ERROR" in linux_branch and "break;" in linux_branch,
            "invalid select descriptors must abort the event loop before select")
    require(body.find("select(SockMax+1") > linux_else,
            "select must run only after the Linux descriptor validation branch")
    require(body.find("FD_ISSET(pCtrlBK->SocketUdpSend") > body.find("select(SockMax+1"),
            "event dispatch must remain after select")

    datagram_handlers = (
        ("IAPP_RcvHandlerUdp", "SocketUdpSend", "pIappHdr = (RT_IAPP_HEADER *)(pPktBuf);"),
        ("IAPP_RcvHandlerRawDrv", "SocketRawDrv", "NdisCopyMemory(WifiMAC, pPktBuf, ETH_ALEN);"),
        ("IAPP_RcvHandlerRawRRB", "SocketRawRRB", "pFrameRRB = (FT_RRB_FRAME *)pPktBuf;"),
    )
    for name, socket_name, parse_marker in datagram_handlers:
        handler = extract_function(source, name)
        receive = handler.find("recvfrom(pCtrlBK->" + socket_name)
        trunc_flag = handler.find("MSG_TRUNC", receive)
        length_guard = handler.find("iapp_rx_length_within_capacity", trunc_flag)
        parse = handler.find(parse_marker, length_guard)
        require(receive >= 0 and trunc_flag > receive,
                name + " must request the original datagram length with MSG_TRUNC")
        require(length_guard > trunc_flag and
                "IAPP_MAX_RCV_PKT_SIZE" in handler[length_guard:length_guard + 140],
                name + " must reject datagrams larger than the receive buffer")
        require(parse > length_guard,
                name + " must reject oversized datagrams before reading the frame")

    association_start = source.index("case FT_KDP_SIG_FT_ASSOCIATION:")
    reassociation_start = source.index("case FT_KDP_SIG_FT_REASSOCIATION:", association_start)
    timeout_start = source.index("case FT_KDP_SIG_KEY_TIMEOUT:", reassociation_start)
    association_branch = source[association_start:reassociation_start]
    reassociation_branch = source[reassociation_start:timeout_start]
    for name, branch, notify_token in (
        ("association", association_branch, "IAPP_UDP_PACKET_SEND("),
        ("reassociation", reassociation_branch, "IAPP_TCP_PACKET_SEND("),
    ):
        insert_guard = branch.find("if (mt_iapp_ft_client_insert(")
        null_check = branch.find(") == NULL)", insert_guard)
        failed_return = branch.find("return FALSE;", null_check)
        notify_send = branch.find(notify_token, insert_guard)
        l2_update = branch.find("IAPP_L2UpdateFrameSend(", insert_guard)
        require(insert_guard >= 0 and null_check > insert_guard and
                failed_return > null_check and notify_send > failed_return and
                l2_update > failed_return,
                "FT " + name + " must suppress peer and L2 notifications when client-cache insertion fails")
        require("suppressing notifications" in branch[insert_guard:failed_return],
                "FT " + name + " cache-insertion failure must be diagnosed")
    hash_test = (ROOT / "trunk/user/ralinkiappd/tests/ft_client_hash_policy.c").read_text(encoding="utf-8")
    lifecycle_test = (ROOT / "trunk/user/ralinkiappd/tests/iappd_lifecycle.sh").read_text(encoding="utf-8")
    require("test_full_table_is_not_reusable" in hash_test and
            "test_reused_slot_loses_stale_chain_link" in hash_test and
            "test_chain_operations_are_bounded_and_reversible" in hash_test and
            "test_cyclic_chain_is_bounded" in hash_test,
            "FT client hash policy regression must cover full tables, stale links, and bounded unlink")
    require("tests/ft_client_hash_policy.c" in lifecycle_test and
            "FT client hash-slot regression failed" in lifecycle_test,
            "IAPP lifecycle workflow must compile and execute the FT hash regression")

    require('#include "iapp_event_log_poll_policy.h"' in source,
            "IAPP event loop must include the event-log poll policy")
    start_handler = extract_function(source, "IAPP_Start")
    require("struct timespec now, backuptime;" in start_handler,
            "event-log interval must use monotonic timespec samples")
    require("clock_gettime(CLOCK_MONOTONIC, &backuptime)" in start_handler and
            "clock_gettime(CLOCK_MONOTONIC, &now)" in start_handler,
            "event-log timer must initialize and sample CLOCK_MONOTONIC")
    require("gettimeofday(" not in start_handler and "timersub(" not in start_handler,
            "event-log polling must not depend on adjustable wall-clock time")
    poll_gate = start_handler.find("iapp_event_log_poll_due(&now, &backuptime)")
    query_call = start_handler.find("IAPP_EventLog_Query(pCtrlBK)", poll_gate)
    update_sample = start_handler.find("backuptime = now;", poll_gate)
    require(poll_gate >= 0 and update_sample > poll_gate and query_call > update_sample,
            "event-log query must be gated by a monotonic one-second deadline")
    require("!event_log_clock_ready" in start_handler and
            "event_log_clock_ready = 1;" in start_handler,
            "event-log polling must recover after a transient monotonic-clock error")
    event_log_poll_policy = EVENT_LOG_POLL_POLICY.read_text(encoding="utf-8")
    require("iapp_event_log_poll_due(const struct timespec *now" in
            event_log_poll_policy and "now->tv_sec < 0" in event_log_poll_policy and
            "last->tv_sec < 0" in event_log_poll_policy and
            "now->tv_nsec" in event_log_poll_policy and
            "last->tv_nsec" in event_log_poll_policy,
            "event-log polling helper must validate monotonic timespec samples")
    require("msgrcv(" not in start_handler and "rtmpiapp.MsgId" not in start_handler and
            "MsgSubType msg" not in start_handler,
            "event-log loop must not read the obsolete, never-initialized 802.1X message queue")
    require(re.search(
                r"static\s+VOID\s+IAPP_EventLog_Query\s*\(\s*IAPP_IN\s+RTMP_IAPP\s*\*\s*pCtrlBK\s*\)\s*;",
                source) is not None,
            "event-log query prototype must accept the IAPP control block")
    query_handler = extract_function(source, "IAPP_EventLog_Query")
    require('#define EVENT_LOG_FILE "/etc/Wireless/RT61AP/RT61APEvt.dat"' in source,
            "event-log path must be defined when the optional logger is enabled")
    require("RT_802_11_EVENT_TABLE EventTab;" in query_handler and
            "EventTabLen = sizeof(EventTab)" in query_handler,
            "event-log query must use a fully sized event-table output buffer")
    require("IAPP_IOCTL_TO_WLAN(pCtrlBK, RT_IOCTL_IAPP" in query_handler and
            "RT_QUERY_EVENT_TABLE" in query_handler,
            "event-log query must issue the real driver ioctl, not the no-op legacy message subtype")
    require("IAPP_EventLogHandle(&EventTab)" in query_handler and
            "if_idx < pCtrlBK->IfNameWlanCount" in query_handler,
            "event-log query must persist every configured radio's returned event table")
    require("pCtrlBK->MsgId" not in query_handler and "IAPP_MsgProcess" not in query_handler,
            "event-log query must not depend on the uninitialized legacy message queue")
    require("IAPP_EventLog_Query();" not in start_handler,
            "event-log query must not be called with a missing control block")

    require("iapp_event_log_table_fits" in query_handler and
            "EventTabLen < (INT32)offsetof(RT_802_11_EVENT_TABLE, Log)" in query_handler and
            "EventTabLen > (INT32)sizeof(EventTab)" in query_handler,
            "driver event-table results must be bounded by returned length and output capacity")
    event_dispatch_start = source.index("case IAPP_CMD_SECURITY_MONITOR:")
    event_dispatch_end = source.index("case IAPP_CMD_MOVE_NOTIFY:", event_dispatch_start)
    event_dispatch = source[event_dispatch_start:event_dispatch_end]
    require("memcpy(&EventTab" in event_dispatch and
            "offsetof(RT_IAPP_SECURITY_MONITOR, EvtTab)" in event_dispatch and
            "IAPP_EventLogHandle(&SM_p->EvtTab)" not in event_dispatch,
            "packed security-monitor event tables must be copied to aligned storage before access")

    write_start = source.index("static BOOLEAN IAPP_TCP_WriteFrame(")
    write_end = source.index("\n}\n", write_start) + 3
    write_handler = source[write_start:write_end]
    connect_start = source.index("static BOOLEAN IAPP_TCP_Connect(")
    connect_end = source.index("\n}\n", connect_start) + 3
    connect_handler = source[connect_start:connect_end]
    for name, handler in (("write", write_handler), ("connect", connect_handler)):
        require("struct timespec Deadline;" in handler and
                "clock_gettime(CLOCK_MONOTONIC, &Deadline)" in handler and
                "Deadline.tv_sec += IAPP_TCP_FRAME_TIMEOUT_SEC;" in handler and
                "IAPP_TCP_Wait(Socket, &Deadline, TRUE)" in handler and
                "time_t Deadline" not in handler,
                "Linux TCP " + name + " must pass one absolute monotonic timespec deadline by address")

    require('#include "iapp_event_log_policy.h"' in source,
            "IAPP event log must include the append transaction policy")
    event_policy = (ROOT / "trunk/user/ralinkiappd/src/iapp_event_log_policy.h").read_text(encoding="utf-8")
    event_test = (ROOT / "trunk/user/ralinkiappd/tests/iapp_event_log_policy.c").read_text(encoding="utf-8")
    require("#include <errno.h>" in event_policy and
            "#include <sys/types.h>" in event_policy,
            "event-log policy header must declare its errno and POSIX type dependencies")
    require("iapp_event_log_append_transaction(" in event_policy and
            "truncate_callback" in event_policy and "rollback_succeeded" in event_policy and
            "errno = saved_errno" in event_policy,
            "event-log append policy must roll back partial batches and preserve the primary errno")
    require("EINTR" in event_policy and "written == 0" in event_policy,
            "event-log append policy must retry EINTR and reject zero-byte writes")

    event_start = source.rfind("static BOOLEAN IAPP_EventLogHandle(")
    event_end = source.find("} /* End of IAPP_EventLogHandle */", event_start)
    require(event_start >= 0 and event_end > event_start,
            "IAPP event-log append function is missing")
    event_body = source[event_start:event_end]
    require("open(EVENT_LOG_FILE" in event_body and "O_NOFOLLOW" in event_body and
            "O_NONBLOCK" in event_body and "fstat(FileFd, &FileStatus)" in event_body and
            "S_ISREG(FileStatus.st_mode)" in event_body,
            "event-log append must reject symlink leaves and non-regular files without blocking")
    require("iapp_event_log_append_fits(" in event_body and
            event_body.find("iapp_event_log_append_fits(") < event_body.find("iapp_event_log_append_transaction("),
            "event-log append must preflight capacity before writing")
    require("iapp_event_log_append_transaction(" in event_body and
            "IAPP_EventLogWrite" in event_body and "IAPP_EventLogTruncate" in event_body,
            "event-log append must use the rollback-capable direct-write transaction")
    require("fwrite(" not in event_body and "fflush(" not in event_body and
            "fopen(" not in event_body,
            "event-log append must not leave unrollbackable stdio-buffered partial records")

    clean_start = source.rfind("static BOOLEAN IAPP_EventLogClean(")
    clean_end = source.find("} /* End of IAPP_EventLogClean */", clean_start)
    require(clean_start >= 0 and clean_end > clean_start,
            "IAPP event-log cleanup function is missing")
    clean_body = source[clean_start:clean_end]
    require("open(EVENT_LOG_FILE" in clean_body and "O_NOFOLLOW" in clean_body and
            "O_NONBLOCK" in clean_body and "fstat(FileFd, &FileStatus)" in clean_body and
            "S_ISREG(FileStatus.st_mode)" in clean_body,
            "event-log cleanup must reject symlink leaves and non-regular files")
    require("ftruncate(FileFd, 0)" in clean_body and "close(FileFd)" in clean_body,
            "event-log cleanup must check truncate and descriptor close errors")
    for token in (
        "test_transaction_handles_short_writes_and_eintr",
        "test_partial_record_write_rolls_back_entire_batch",
        "test_failed_rollback_does_not_mask_write_error",
        "test_zero_write_rolls_back_with_eio",
        "test_invalid_arguments_and_size_overflow",
        "Ralink IAPP event-log policy and append transaction: PASS",
    ):
        require(token in event_test,
                "missing event-log append transaction regression: " + token)

    deadline_policy = DEADLINE_POLICY.read_text(encoding="utf-8")
    deadline_test = DEADLINE_TEST.read_text(encoding="utf-8")
    require('#include "iapp_tcp_deadline_policy.h"' in source,
            "Linux TCP receive path must include the monotonic deadline policy")
    wait_start = source.find("static INT32 IAPP_TCP_Wait(")
    wait_end = source.find("\n}\n\n/*\n * Each TCP connection", wait_start)
    require(wait_start >= 0 and wait_end > wait_start,
            "IAPP TCP wait helper is missing")
    wait_body = source[wait_start:wait_end]
    require("clock_gettime(CLOCK_MONOTONIC, &Now)" in wait_body and
            "iapp_tcp_deadline_remaining(&Now, Deadline, &Timeout)" in wait_body,
            "Linux TCP select waits must recompute the same absolute monotonic deadline")
    require("time(NULL)" in wait_body and "#else" in wait_body,
            "non-Linux TCP wait fallback must remain available")
    read_start = source.find("static INT32 IAPP_TCP_ReadFrame(")
    read_end = source.find("\n}\n\nstatic VOID IAPP_RcvHandlerTcp", read_start)
    require(read_start >= 0 and read_end > read_start,
            "IAPP TCP frame reader is missing")
    read_body = source[read_start:read_end]
    require("clock_gettime(CLOCK_MONOTONIC, &Deadline)" in read_body and
            "Deadline.tv_sec += IAPP_TCP_FRAME_TIMEOUT_SEC" in read_body,
            "Linux TCP frame reader must establish one absolute monotonic deadline")
    require(read_body.count("IAPP_TCP_Wait(Socket, &Deadline, FALSE)") >= 3,
            "all TCP frame reads and overflow retries must share the same absolute deadline")
    overflow_start = read_body.find("/* The peer must close after this single frame")
    overflow_body = read_body[overflow_start:]
    require(overflow_start >= 0 and
            "iapp_tcp_read_retry_eintr(&OverflowReadInterruptions, errno)" in overflow_body and
            "IAPP_TCP_Wait(Socket, &Deadline, FALSE)" in overflow_body and
            "for (;;)" in overflow_body and "do {" not in overflow_body and
            "while (BytesRead < 0 && errno == EINTR)" not in overflow_body,
            "overflow-byte EINTR retries must be bounded and recheck the frame deadline")
    require("#define IAPP_TCP_MAX_READ_EINTR_RETRIES 8U" in deadline_policy and
            "interruptions >= IAPP_TCP_MAX_READ_EINTR_RETRIES" in deadline_policy,
            "TCP overflow probe must have a finite consecutive-EINTR budget")
    require("time_t Deadline = time(NULL) + IAPP_TCP_FRAME_TIMEOUT_SEC" in read_body and
            "#else" in read_body,
            "non-Linux TCP frame reader fallback must remain available")
    for token in (
        "iapp_tcp_deadline_remaining",
        "iapp_tcp_read_retry_eintr(unsigned int *interruptions, int error)",
        "IAPP_TCP_MAX_READ_EINTR_RETRIES",
        "error != EINTR",
        "now->tv_nsec >= 1000000000L",
        "deadline->tv_nsec >= 1000000000L",
        "(nanoseconds + 999L) / 1000L",
        "remaining->tv_usec = 0",
    ):
        require(token in deadline_policy,
                "monotonic deadline conversion lost required boundary handling: " + token)
    for token in (
        "test_tcp_deadline_fractional_remaining_time",
        "test_tcp_deadline_rounds_sub_microsecond_up",
        "test_tcp_deadline_expiry_and_second_borrow",
        "test_tcp_deadline_invalid_inputs",
        "test_tcp_read_retry_eintr_is_bounded",
        "test_tcp_read_retry_eintr_rejects_other_errors_and_null_counter",
        "Ralink IAPP monotonic TCP deadline policy: PASS",
        "Ralink IAPP TCP overflow-read EINTR bound: PASS",
    ):
        require(token in deadline_test,
                "missing IAPP monotonic deadline regression: " + token)
    workflow_text = (ROOT / ".github/workflows/iappd-lifecycle.yml").read_text(encoding="utf-8")

    rt_config_text = (ROOT / "trunk/user/ralinkiappd/src/rt_config.h").read_text(encoding="utf-8")
    iapp_header_text = (ROOT / "trunk/user/ralinkiappd/src/rtmpiapp.h").read_text(encoding="utf-8")
    require("#ifndef __BYTE_ORDER" in rt_config_text and
            "#define __BYTE_ORDER" in rt_config_text and
            "#endif /* __BYTE_ORDER */" in rt_config_text and
            rt_config_text.index("#ifndef __BYTE_ORDER") <
            rt_config_text.index("#define __BYTE_ORDER") <
            rt_config_text.index("#endif /* __BYTE_ORDER */"),
            "Ralink byte-order fallback must not overwrite the platform libc definition")
    require("#ifndef IAPP_OS_LINUX" in iapp_header_text and
            "#define IAPP_OS_LINUX" in iapp_header_text and
            "#endif /* IAPP_OS_LINUX */" in iapp_header_text and
            iapp_header_text.index("#ifndef IAPP_OS_LINUX") <
            iapp_header_text.index("#define IAPP_OS_LINUX") <
            iapp_header_text.index("#endif /* IAPP_OS_LINUX */"),
            "IAPP Linux platform default must coexist with a build-system definition")
    for header_path in (
        "trunk/user/ralinkiappd/src/rt_config.h",
        "trunk/user/ralinkiappd/src/rtmpiapp.h",
    ):
        require(workflow_text.count('      - "' + header_path + '"') == 2,
                "both IAPP workflow path filters must include " + header_path)
    deadline_path = "trunk/user/ralinkiappd/src/iapp_tcp_deadline_policy.h"
    require(workflow_text.count('      - "' + deadline_path + '"') == 2,
            "both IAPP workflow path filters must include the deadline policy")


    target_job_marker = "  iappd-event-log-xy-c1-target-compile:"
    target_job_start = workflow_text.find(target_job_marker)
    require(target_job_start >= 0,
            "IAPP workflow must compile the optional branch with the XY-C1 MIPS toolchain")
    target_job = workflow_text[target_job_start:]
    download_step = target_job.find("- name: Download and verify the XY-C1 MIPS musl toolchain")
    compile_step = target_job.find("- name: Compile optional IAPP event-log sources for XY-C1")
    require(download_step >= 0 and compile_step > download_step,
            "target compiler must be downloaded and verified before compiling optional sources")
    for token in (
        "7c1dc5c5ed6c3b86fa5baf7e2832309e1ce21434e1e6dae491f838c95f3a6863",
        "sha256sum --check",
        "printf '%s  %s\\n'",
        "mipsel-linux-musl/bin/mipsel-linux-musl-gcc",
        '"$("$compiler" -dumpmachine)" = "mipsel-linux-musl"',
        "-std=gnu89",
        "-march=mips32r2",
        "-mtune=1004kc",
        "-Werror=int-conversion",
        "-Werror=incompatible-pointer-types",
        "-Werror=address-of-packed-member",
        "-fsyntax-only",
        "-DIAPP_EVENT_LOG -DIAPP_OS_LINUX",
        "trunk/user/ralinkiappd/src/rtmpiapp.c",
        "trunk/user/ralinkiappd/src/mt_iapp_util.c",
    ):
        require(token in target_job,
                "XY-C1 optional event-log target compile lost required contract: " + token)
    require("cc -std=" not in target_job,
            "optional event-log target job must not silently use the host compiler")


    # POSIX socket() can return fd 0 when stdin is closed. Use -1 as the
    # not-created sentinel, then close all successful descriptors including 0.
    socket_cleanup_functions = (
        "FT_KDP_SecurityBlockSend",
        "FT_KDP_SecurityBlockAck",
        "FT_KDP_InformationResponseSend",
    )
    for name in socket_cleanup_functions:
        function = extract_function(source, name)
        require("INT32 SocketPeer = -1;" in function,
                name + " must initialize its unallocated socket sentinel to -1")
        require("SocketPeer = socket(" in function and
                "if (SocketPeer < 0)" in function,
                name + " must treat only negative socket() results as failures")
        close_gate = function.find("if (SocketPeer >= 0)")
        close_call = function.find("close(SocketPeer)", close_gate)
        require(close_gate >= 0 and close_call > close_gate,
                name + " must close valid SocketPeer descriptors including fd 0")
        require("SocketPeer > 0" not in function,
                name + " must not skip cleanup when socket() returns fd 0")
    require("SocketPeer > 0" not in source,
            "IAPP must not use positive-only SocketPeer cleanup anywhere")

    print("Ralink IAPP descriptor, receive, and event-log source contracts: PASS")


if __name__ == "__main__":
    main()
