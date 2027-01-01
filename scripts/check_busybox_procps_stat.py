#!/usr/bin/env python3
"""Source contract for bounded BusyBox /proc/PID/stat parsing."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/busybox/busybox-1.24.x/libbb/procps.c"
HEADER = ROOT / "trunk/user/busybox/busybox-1.24.x/libbb/procps_stat_policy.h"
TEST = ROOT / "trunk/user/busybox/busybox-1.24.x/libbb/tests/procps_stat_policy.c"
API = ROOT / "trunk/user/busybox/busybox-1.24.x/include/libbb.h"
SMAPS_POLICY = ROOT / "trunk/user/busybox/busybox-1.24.x/libbb/procps_smaps_policy.h"
SMAPS_TEST = ROOT / "trunk/user/busybox/busybox-1.24.x/libbb/tests/procps_smaps_policy.c"
PGREP_POLICY = ROOT / "trunk/user/busybox/busybox-1.24.x/include/pgrep_pid_policy.h"
PGREP_TEST = ROOT / "trunk/user/busybox/busybox-1.24.x/libbb/tests/pgrep_pid_policy.c"


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"BusyBox procps stat contract: FAIL: {message}")


source = SOURCE.read_text()
header = HEADER.read_text()
test = TEST.read_text()
api = API.read_text()
smaps_policy = SMAPS_POLICY.read_text()
smaps_test = SMAPS_TEST.read_text()
pgrep_policy = PGREP_POLICY.read_text()
pgrep_test = PGREP_TEST.read_text()

require('#include "procps_stat_policy.h"' in source,
        "production procps scanner must include the shared stat parser")
require('#include "procps_io_policy.h"' in source,
        "production procps scanner must include the bounded read retry policy")
read_to_buf_start = source.index("static int read_to_buf(")
read_to_buf_end = source.index("\nstatic procps_status_t*", read_to_buf_start)
read_to_buf = source[read_to_buf_start:read_to_buf_end]
require("procps_read_bounded_record_with(fd, buf, PROCPS_BUFSIZE" in read_to_buf and
        "procps_system_read" in read_to_buf,
        "procfs stat reads must collect short fragments and reject truncated records")
argv_read_start = source.index("static int read_to_alloc_buf(")
argv_read_end = source.index(chr(10) + "static procps_status_t*", argv_read_start)
argv_read_buf = source[argv_read_start:argv_read_end]
require("procps_read_bounded_record_alloc_with" in argv_read_buf and
        "UINT16_MAX" in argv_read_buf and
        "procps_system_read" in argv_read_buf,
        "procfs argv reads must grow dynamically and reject unrepresentable command lengths")
io_header = (ROOT / "trunk/user/busybox/busybox-1.24.x/libbb/procps_io_policy.h").read_text()
io_test = (ROOT / "trunk/user/busybox/busybox-1.24.x/libbb/tests/procps_io_policy.c").read_text()
require("PROCPS_READ_MAX_INTERRUPTS 8U" in io_header and
        "interruptions >= PROCPS_READ_MAX_INTERRUPTS" in io_header,
        "procfs read retries must remain bounded under a signal storm")
stat_reader_start = io_header.index("procps_read_bounded_record_with(")
argv_reader_start = io_header.index("procps_read_bounded_record_alloc_with(", stat_reader_start)
stat_reader_policy = io_header[stat_reader_start:argv_reader_start]
argv_reader_policy = io_header[argv_reader_start:io_header.index("static inline ssize_t" + chr(10) + "procps_system_read", argv_reader_start)]
require("procps_read_with_retry_cb(" in stat_reader_policy and
        "procps_read_with_retry_cb(" in argv_reader_policy,
        "both complete-record helpers must use the bounded EINTR retry wrapper")
for token in ("test_retries_after_interrupted_reads",
              "test_interrupt_retries_are_bounded",
              "test_non_interrupted_errors_are_not_retried",
              "test_eof_is_returned_without_retry"):
    require(token in io_test, f"interrupted-read regression must retain {token}")
scan_start = source.index("procps_status_t* FAST_FUNC procps_scan")
read_start = source.index("n = read_to_buf(filename, buf);", scan_start)
parse_end = source.index("#if !ENABLE_FEATURE_FAST_TOP", read_start)
read_block = source[read_start:parse_end]

require("if (n < 0)" in read_block and
        "procps_scan_error_is_gone(read_error)" in read_block and
        "return procps_scan_fail(sp, read_error);" in read_block and
        "if (n == 0)" in read_block and
        "return procps_scan_fail(sp, EPROTO);" in read_block and
        "procps_stat_comm_bounds(buf, (size_t)n, &comm1, &cp)" in read_block,
        "only vanished proc entries may be skipped; unreadable or malformed stat records must fail the scan")
require(read_block.index("procps_stat_comm_bounds") <
        read_block.index("*cp = '\\0';") <
        read_block.index("safe_strncpy(sp->comm, comm1, sizeof(sp->comm));") and
        "safe_strncpy(sp->comm, comm1 + 1" not in read_block,
        "scanner must copy the exact parser-returned comm bytes without skipping the first character")
require("/*if (!cp" not in read_block and "/*if (comm1)" not in read_block,
        "disabled NULL checks must not return to the procps parser")

require(read_block.index("procps_stat_comm_bounds") <
        read_block.index("procps_stat_pid_start_time(buf, (size_t)n, sp->pid,") <
        read_block.index("*cp = '\\0';"),
        "the scanner must validate the full 64-bit start_time before tokenizing the stat tail")
strict_reader_start = source.index("int FAST_FUNC procps_read_pid_start_time(")
strict_reader_end = source.index("\nint FAST_FUNC procps_pid_generation_is_current", strict_reader_start)
strict_reader = source[strict_reader_start:strict_reader_end]
require("procps_stat_start_time_is_valid_generation(*start_time)" in strict_reader and
        "return start_time != 0ULL;" in header and
        "generic procps scanning preserves a syntactically valid zero start_time" in test,
        "signal-authorizing PID generations must reject zero without narrowing generic procps enumeration")
pgrep_parse_start = pgrep_policy.index("pgrep_stat_identity_parse(")
pgrep_parse_end = pgrep_policy.index("\n/*\n * A candidate is signalable", pgrep_parse_start)
pgrep_parse = pgrep_policy[pgrep_parse_start:pgrep_parse_end]
require("*start_time == 0ULL" in pgrep_parse and
        "pkill must reject a token the generic process listing parser can decode" in pgrep_test,
        "pkill stat identity parsing must fail closed for zero process generations")
require("unsigned long long value = 0;" in header and
        "ULLONG_MAX / 10ULL" in header and
        "unsigned long long *start_time" in header and
        "unsigned long value" not in header and
        "4294967297ULL" in test and
        "start_time equal to ULLONG_MAX is accepted" in test and
        "start_time values above ULLONG_MAX are rejected" in test and
        "unsigned long long start_time;" in api,
        "procfs start_time parsing, storage and public APIs must preserve the complete unsigned 64-bit kernel field")
require("%llu " in source and
        "start_time already parsed as unsigned long long" in source,
        "slow and FAST_TOP procps paths must not narrow field 22")

fast_guard_start = source.index("#if ENABLE_FEATURE_FAST_TOP", read_start)
fast_guard_end = source.index("\n#endif /* FEATURE_FAST_TOP */", fast_guard_start)
fast_guard = source[fast_guard_start:fast_guard_end]
for token in (
    "procps_stat_tail_fields_valid(cp + 4",
    "21U",
    "36U",
    "return procps_scan_fail(sp, EPROTO); /* malformed stat tail */",
):
    require(token in fast_guard,
            f"FAST_TOP must bound its numeric tail before pointer walks: {token}")
require("procps_stat_tail_fields_valid" in header and
        "cursor >= end" in header and "cursor == digits" in header,
        "tail validation must bound every numeric field access")

scan_body_end = source.index(chr(10) + "void FAST_FUNC read_cmdline", scan_start)
scan_body = source[scan_start:scan_body_end]
fail_start = source.index("static procps_status_t *procps_scan_fail(")
fail_end = source.index(chr(10) + "#if ENABLE_FEATURE_TOPMEM", fail_start)
fail_helper = source[fail_start:fail_end]
require("if (sp->dir)" in source[source.index("void FAST_FUNC free_procps_scan("):
                              source.index("/* Abort an incomplete snapshot")],
        "common scan teardown must tolerate an already-closed root iterator")
require("free_procps_scan(sp);" in fail_helper and
        "errno = error;" in fail_helper and "return NULL;" in fail_helper,
        "scan failure must release both procfs iterators and preserve its primary error")

uid_start = scan_body.index("if (flags & PSSCAN_UIDGID)")
uid_end = scan_body.index("/* These are all retrieved", uid_start)
uid_block = scan_body[uid_start:uid_end]
require("procps_scan_error_is_gone(stat_error)" in uid_block and
        "return procps_scan_fail(sp, stat_error);" in uid_block,
        "UID/GID stat may skip only a vanished process")

stat_start = scan_body.index('strcpy(filename_tail, "stat");')
stat_end = scan_body.index("#if ENABLE_FEATURE_TOPMEM", stat_start)
stat_block = scan_body[stat_start:stat_end]
require("if (n < 0)" in stat_block and
        "procps_scan_error_is_gone(read_error)" in stat_block and
        "if (n == 0)" in stat_block and
        "return procps_scan_fail(sp, EPROTO);" in stat_block and
        "if (n < 11)" in stat_block,
        "stat I/O errors, empty records and malformed slow-parser data must fail closed")

scan_loop_start = scan_body.index("for (;;) {")
argv_reset_pos = scan_body.index(
    "procps_scan_reset_argv(&sp->argv0, &sp->argv_len);", scan_loop_start
)
exe_reset_pos = scan_body.index("free(sp->exe);", argv_reset_pos)
context_reset_pos = scan_body.index("free(sp->context);", exe_reset_pos)
first_readdir_pos = scan_body.index("procps_readdir_with_retry(", scan_loop_start)
cmdline_start = scan_body.rindex('strcpy(filename_tail, "cmdline");')
cmdline_block = scan_body[cmdline_start:]
argv_scan_start = scan_body.rindex("if (flags & (PSSCAN_ARGV0|PSSCAN_ARGVN))")
argv_scan_block = scan_body[argv_scan_start:]
require(scan_loop_start < argv_reset_pos < exe_reset_pos < context_reset_pos <
        first_readdir_pos < argv_scan_start and
        "sp->argv_len = 0;" not in argv_scan_block and
        "sp->argv_len = (uint16_t)cmdline_length;" in argv_scan_block,
        "per-PID argv, executable and context state must be reset before any early continue path")
require("read_to_alloc_buf(filename, &cmdline" in cmdline_block and
        "if (read_to_alloc_buf" in cmdline_block and
        "procps_scan_error_is_gone(read_error)" in cmdline_block and
        "return procps_scan_fail(sp, read_error);" in cmdline_block and
        "if (cmdline_length == 0)" in cmdline_block and
        "Empty cmdline is valid for kernel threads" in cmdline_block and
        "sp->argv_len = (uint16_t)cmdline_length;" in cmdline_block,
        "cmdline must separate vanish races from valid empty data and retain complete argv length")
require(cmdline_block.index("free(cmdline);") < cmdline_block.index("break;") and
        "sp->argv0 = cmdline;" in cmdline_block and
        "sp->argv0 = xstrdup(cmdline);" in cmdline_block,
        "cmdline allocations must be released on the empty/ARGV0 paths and retained for ARGVN")

require("procps_scan_error_is_gone" in io_header and
        "error == ENOENT" in io_header and "error == ESRCH" in io_header and
        "test_only_vanished_process_errors_are_skippable" in io_test and
        "!procps_scan_error_is_gone(EACCES)" in io_test and
        "!procps_scan_error_is_gone(EIO)" in io_test and
        "!procps_scan_error_is_gone(EINTR)" in io_test,
        "host regression must allow only ENOENT/ESRCH process disappearance")

task_eof = scan_body.index("closedir(sp->task_dir)", scan_body.index("if (sp->task_dir)"))
require("if (closedir(sp->task_dir) != 0)" in scan_body and
        "procps_scan_error_is_gone(close_error)" in scan_body and
        "return procps_scan_fail(sp, close_error);" in scan_body,
        "thread iterator close failures must not silently truncate the task list")
proc_eof = scan_body.index("if (entry == NULL)", scan_body.index("procps_readdir_with_retry(sp->dir)"))
proc_eof_end = scan_body.index("pid = bb_strtou", proc_eof)
proc_eof_block = scan_body[proc_eof:proc_eof_end]
require("closedir(sp->dir) != 0" in proc_eof_block and
        "scan_error == 0" in proc_eof_block and
        "sp->dir = NULL;" in proc_eof_block,
        "top-level proc iterator close errors must be returned at EOF")

task_start = scan_body.index("if ((flags & PSSCAN_TASKS) && !sp->task_dir)")
task_end = scan_body.index("#endif", task_start)
task_scan = scan_body[task_start:task_end]
require("sp->task_dir = opendir(filename);" in task_scan and
        "if (!sp->task_dir)" in task_scan and
        "procps_scan_error_is_gone(task_error)" in task_scan and
        "return procps_scan_fail(sp, task_error);" in task_scan,
        "thread enumeration must fail closed on task-directory permission/I/O errors")

context_start = scan_body.index("if (flags & PSSCAN_CONTEXT)")
context_end = scan_body.index("#endif", context_start)
context_scan = scan_body[context_start:context_end]
require(context_reset_pos < context_start <
        scan_body.index("getpidcon(sp->pid, &sp->context)", context_start) and
        "sp->context = NULL;" in scan_body[context_reset_pos:first_readdir_pos] and
        "sp->context = NULL;" in context_scan,
        "the reusable process iterator must reset SELinux context at loop entry and clear it when lookup fails")

smaps_start = source.index("int FAST_FUNC procps_read_smaps(")
smaps_end = source.index(chr(10) + "void BUG_comm_size", smaps_start)
smaps_reader = source[smaps_start:smaps_end]
smaps_scan_start = scan_body.index("if (flags & PSSCAN_SMAPS)")
smaps_scan_end = scan_body.index("#endif /* TOPMEM */", smaps_scan_start)
smaps_scan = scan_body[smaps_scan_start:smaps_scan_end]
read_error_pos = smaps_reader.index("if (ferror(file))")
read_error_free = smaps_reader.index("free(currec.smap_name);", read_error_pos)
read_error_return = smaps_reader.index("return 1;", read_error_pos)
close_error_pos = smaps_reader.index("if (fclose(file) != 0)")
close_error_free = smaps_reader.index("free(currec.smap_name);", close_error_pos)
close_error_return = smaps_reader.index("return 1;", close_error_pos)
require(read_error_pos < read_error_free < read_error_return and
        close_error_pos < close_error_free < close_error_return,
        "smaps stream/close failures must release the current callback-owned mapping name")
require("ferror(file)" in smaps_reader and "fclose(file) != 0" in smaps_reader and
        "procps_read_smaps(pid" in smaps_scan and
        "smaps_error == ENOENT" in smaps_scan and
        "stat(filename, &sb)" in smaps_scan and
        "return procps_scan_fail(sp, smaps_error);" in smaps_scan,
        "smaps read/close errors must be checked while a genuinely absent mapping file remains valid")

status_start = scan_body.index("if (flags & PSSCAN_RUIDGID)")
status_end = scan_body.index("#endif /* PS_ADDITIONAL_COLUMNS */", status_start)
status_scan = scan_body[status_start:status_end]
require("if (!file)" in status_scan and "ferror(file)" in status_scan and
        "fclose(file) != 0" in status_scan and
        'sscanf(tp, "%u", &sp->ruid) != 1' in status_scan and
        'sscanf(tp, "%u", &sp->rgid) != 1' in status_scan and
        "!uid_seen || !gid_seen" in status_scan and
        "procps_scan_error_is_gone(status_error)" in status_scan,
        "status UID/GID parsing must detect missing, malformed and failed procfs reads")

exe_start = scan_body.index("if (flags & PSSCAN_EXE)")
exe_end = scan_body.index("/* Note: if /proc/PID/cmdline is empty", exe_start)
exe_scan = scan_body[exe_start:exe_end]
require("xmalloc_readlink(filename)" in exe_scan and
        "if (!sp->exe)" in exe_scan and "exe_error == ENOENT" in exe_scan and
        "stat(filename, &sb)" in exe_scan and
        "return procps_scan_fail(sp, exe_error);" in exe_scan,
        "executable-link errors must be classified without dropping permission/I/O failures")
for token in (
    "test_fast_parser_requires_complete_numeric_tail",
    "FAST_TOP rejects a tail truncated before its 21st delimiter",
    "SMP FAST_TOP rejects a tail truncated before field 39 delimiter",
    "FAST_TOP rejects nonnumeric stat fields",
    "FAST_TOP rejects an unterminated final field",
):
    require(token in test, f"FAST_TOP regression must retain {token}")

for token in (
    "memchr(buffer, '\\0', length)",
    "open_paren[-1] != ' '",
    "cursor < open_paren - 1",
    "(size_t)(end - close_paren) < 4U",
    "close_paren[3] != ' '",
):
    require(token in header, f"bounded stat parsing must retain {token}")

for token in (
    "normal /proc stat record",
    "comm containing nested and unmatched right parentheses",
    "empty read is rejected",
    "missing closing parenthesis",
    "non-decimal PID prefix",
    "embedded NUL in proc stat read",
    "NULL input clears outputs and is rejected",
):
    require(token in test, f"host regression must retain {token}")


require("buffer[length]" not in header and "tail[length]" not in header,
        "bounded procfs helpers must not read a sentinel byte past the supplied length")
require("test_exact_length_inputs_need_no_sentinel_byte" in test and
        "exact-length stat record is parsed without a NUL sentinel" in test and
        "exact-length numeric tail is validated without a NUL sentinel" in test,
        "exact-length non-NUL-terminated inputs must be covered by the host regression")


lsof_source = (ROOT / "trunk/user/busybox/busybox-1.24.x/procps/lsof.c").read_text()
lsof_body_start = lsof_source.index("int lsof_main(")
lsof_body = lsof_source[lsof_body_start:]
require("lsof_proc_error_is_gone" in lsof_body and
        "return error == ENOENT || error == ESRCH;" in lsof_source and
        "if (!d_fd)" in lsof_body and "lsof_proc_error_is_gone(open_error)" in lsof_body and
        lsof_body.index("errno = 0;", lsof_body.index("for (;;) {")) <
        lsof_body.index("entry = readdir(d_fd);", lsof_body.index("for (;;) {")) and
        lsof_body.index("errno = 0;", lsof_body.index("entry = readdir(d_fd);")) <
        lsof_body.index("fdlink = xmalloc_readlink(name);") and
        "PSSCAN_PID|PSSCAN_EXE|PSSCAN_COMM" in lsof_body and
        "proc->exe ? proc->exe : proc->comm" in lsof_body and
        "if (errno != 0)" in lsof_body and
        "lsof_proc_error_is_gone(link_error)" in lsof_body and
        "closedir(d_fd) != 0" in lsof_body and
        "free_procps_scan(proc);" in lsof_body and
        "errno = scan_error;" in lsof_body,
        "lsof must report incomplete fd inventories while skipping only vanished tasks/descriptors")

print("BusyBox procps stat source contract: PASS")


smaps_start = source.index("int FAST_FUNC procps_read_smaps(")
smaps_end = source.index("void BUG_comm_size", smaps_start)
smaps = source[smaps_start:smaps_end]
smaps_loop = smaps.index("while (fgets(buf, PROCPS_BUFSIZE, file))")
smaps_drain = smaps.index(
    "procps_smaps_line_needs_drain(buf, strlen(buf))", smaps_loop
)
smaps_drain_read = smaps.index("fgetc(file)", smaps_drain)
smaps_mapping = smaps.index("tp = strchr(buf, '-');", smaps_drain_read)
smaps_fields = smaps.index(
    "procps_smaps_skip_fields(tp, strlen(tp), 4U)", smaps_mapping
)
smaps_malformed = smaps.index("parse_error = EPROTO;", smaps_fields)
smaps_error_return = smaps.index("errno = parse_error;", smaps_malformed)
require('#include "procps_smaps_policy.h"' in source and
        smaps_loop < smaps_drain < smaps_drain_read < smaps_mapping <
        smaps_fields < smaps_malformed < smaps_error_return and
        "if (ch == EOF && ferror(file))" in smaps,
        "smaps reader must drain long-line continuations and reject truncated mapping headers before unbounded parsing")
require("memchr(text, ' ', length)" in smaps_policy and
        "if (!separator)" in smaps_policy and
        "procps_smaps_line_needs_drain" in smaps_policy and
        "test_rejects_short_or_unterminated_field_regions" in smaps_test and
        "test_complete_and_fragmented_lines" in smaps_test and
        "BusyBox procps smaps line-boundary policy regression: PASS" in smaps_test,
        "smaps line parsing policy must have bounded memory access and direct regression coverage")


# Keep user-facing protocol tokens separate from lowercase kernel procfs basenames.
fuser_source = (ROOT / "trunk/user/busybox/busybox-1.24.x/procps/fuser.c").read_text()
fuser_policy = (ROOT / "trunk/user/busybox/busybox-1.24.x/include/fuser_scan_policy.h").read_text()
fuser_test = (ROOT / "trunk/user/busybox/busybox-1.24.x/libbb/tests/fuser_scan_policy.c").read_text()
fuser_main_start = fuser_source.index("int fuser_main(")
fuser_main_body = fuser_source[fuser_main_start:]
require("fuser_scan_network_protocol_name(protocol)" in fuser_main_body and
        'snprintf(path, sizeof(path), "/proc/net/%s", protocol_name)' in fuser_main_body and
        "access(path, R_OK) == 0" in fuser_main_body and
        "scan_proc_net_or_maps(path, port)" in fuser_main_body,
        "fuser port targets must probe and scan the procfs table selected by the protocol mapper")
fuser_map_start = fuser_policy.index("fuser_scan_network_protocol_name(")
fuser_map_end = fuser_policy.index("/* Accept only a complete decimal port", fuser_map_start)
fuser_map = fuser_policy[fuser_map_start:fuser_map_end]
for enum_name, path_name in (
    ("FUSER_NETWORK_TCP", "tcp"),
    ("FUSER_NETWORK_UDP", "udp"),
    ("FUSER_NETWORK_TCP6", "tcp6"),
    ("FUSER_NETWORK_UDP6", "udp6"),
):
    require("case " + enum_name + ":" in fuser_map and
            'return "' + path_name + '";' in fuser_map,
            "fuser protocol mapper must return lowercase procfs basename " + path_name)
require("test_network_protocol_names_match_procfs_table_paths" in fuser_test,
        "fuser policy regression must pin all four procfs path basenames")
print("BusyBox fuser procfs network-table path contract: PASS")


# killall5 must not undo a process stop that this invocation did not establish.
kill_source = (ROOT / "trunk/user/busybox/busybox-1.24.x/procps/kill.c").read_text()
kill_main_start = kill_source.index("int kill_main(")
killall5_start = kill_source.index("if (killall5) {", kill_main_start)
killall5_end = kill_source.index("/* Pid or name is required for kill/killall */", killall5_start)
killall5_body = kill_source[killall5_start:killall5_end]
stop_gate = killall5_body.index("if (stop_requested) {")
stop_success = killall5_body.index("if (kill(-1, SIGSTOP) == 0)", stop_gate)
stop_success_end = killall5_body.index("else if (errno != ESRCH)", stop_success)
resume_label = killall5_body.index("resume:")
resume_gate = killall5_body.index(
    "killall5_should_resume_cohort(stop_requested, cohort_stopped)", resume_label
)
require("int stop_requested = signo != SIGSTOP && signo != SIGCONT;" in killall5_body and
        "int cohort_stopped = 0;" in killall5_body and
        stop_gate < stop_success < killall5_body.index("cohort_stopped = 1;", stop_success) <
        stop_success_end < resume_label < resume_gate and
        "kill(-1, SIGCONT)" in killall5_body[resume_gate:],
        "killall5 may broadcast SIGCONT only after its own SIGSTOP broadcast succeeded")
killall5_policy = (ROOT / "trunk/user/busybox/busybox-1.24.x/include/killall5_scan_policy.h").read_text()
killall5_test = (ROOT / "trunk/user/busybox/busybox-1.24.x/libbb/tests/killall5_scan_policy.c").read_text()
require("return stop_requested != 0 && stop_succeeded != 0;" in killall5_policy and
        "test_resume_requires_a_successful_requested_stop" in killall5_test,
        "killall5 resume gating must have a focused policy regression")
print("BusyBox killall5 cohort resume source contract: PASS")


# sestatus -v must be safe when invoked without a controlling terminal.
sestatus = (ROOT / "trunk/user/busybox/busybox-1.24.x/selinux/sestatus.c").read_text()
sestatus_policy = (ROOT / "trunk/user/busybox/busybox-1.24.x/include/sestatus_tty_policy.h").read_text()
sestatus_test = (ROOT / "trunk/user/busybox/busybox-1.24.x/selinux/tests/sestatus_tty_policy.c").read_text()
sestatus_tty_start = sestatus.index("cterm = xmalloc_ttyname(0);")
sestatus_tty_end = sestatus.index("for (i = 0; fc[i] != NULL; i++)", sestatus_tty_start)
sestatus_tty = sestatus[sestatus_tty_start:sestatus_tty_end]
require('#include "sestatus_tty_policy.h"' in sestatus and
        "puts(sestatus_tty_display_path(cterm));" in sestatus_tty and
        "puts(cterm);" not in sestatus_tty and
        "if (cterm && lgetfilecon(cterm, &con) >= 0)" in sestatus_tty,
        "sestatus -v must render an absent tty safely and query a context only for a real path")
require('return tty_path && tty_path[0] ? tty_path : "(none)";' in sestatus_policy and
        "test_missing_tty_uses_safe_placeholder" in sestatus_test and
        "test_empty_tty_uses_safe_placeholder" in sestatus_test and
        "test_present_tty_path_is_preserved" in sestatus_test,
        "sestatus tty display policy must cover NULL, empty and present paths")
print("BusyBox sestatus controlling-terminal source contract: PASS")
