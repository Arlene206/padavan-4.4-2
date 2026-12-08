#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/LPRng/src/src/common/child.c"
HEADER = ROOT / "trunk/user/LPRng/src/src/include/lpd_child_identity_policy.h"
TEST = ROOT / "trunk/user/LPRng/src/src/tests/lpd_child_identity_policy.c"
PIDFILE_HEADER = ROOT / "trunk/user/shared/src/process_pidfile.h"
PIDFILE_SOURCE = ROOT / "trunk/user/shared/src/process_pidfile.c"
PIDFILE_TEST = ROOT / "trunk/user/shared/src/tests/process_pidfile.c"
CONTROL = ROOT / "trunk/user/LPRng/src/src/common/lpd_control.c"


def require(condition, message):
    if not condition:
        raise SystemExit("LPRng child identity contract: FAIL: " + message)


def body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for position in range(opening, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:position]
    raise SystemExit("LPRng child identity contract: incomplete function " + signature)


source = SOURCE.read_text()
header = HEADER.read_text()
test = TEST.read_text()
pidfile_header = PIDFILE_HEADER.read_text()
pidfile_source = PIDFILE_SOURCE.read_text()
pidfile_test = PIDFILE_TEST.read_text()
control = CONTROL.read_text()

require('#include "lpd_child_identity_policy.h"' in source and
        "#include <process_io_retry_policy.h>" in source,
        "child.c must use the shared identity parser and bounded process I/O")

reader = body(source, "lpd_child_read_start_time(pid_t child")
for token in ("process_io_open_with_retry(", "O_RDONLY | O_CLOEXEC",
              "process_io_read(", "process_io_finish_close(",
              "lpd_child_parse_proc_stat(record, used, child, start_time)"):
    require(token in reader, "proc stat reader must retain " + token)
require("EOVERFLOW" in reader and "EPROTO" in reader,
        "proc stat reader must reject oversized and empty records")

current = body(source, "lpd_child_record_is_current(")
require("lpd_child_read_start_time(record->pid" in current and
        "lpd_child_identity_classify(" in current,
        "every tracked child check must compare the captured and current start_time")

signal_one = body(source, "lpd_child_signal_if_current(")
require(signal_one.index("lpd_child_record_is_current(record)") <
        signal_one.index("killpg(") and
        signal_one.index("lpd_child_record_is_current(record)") <
        signal_one.index("kill("),
        "each process/group signal must revalidate PID generation immediately beforehand")
sequence = body(source, "lpd_child_signal_sequence(")
require("lpd_child_signal_if_current(record, signals[i]" in sequence and
        "return lpd_child_record_is_current(record);" in sequence,
        "signal sequence must revalidate every individual signal and final record state")

count = body(source, "int Countpid(void)")
require("lpd_child_record_is_current(record)" in count and
        "free(record);" in count and "return active;" in count and
        "kill(pid, 0)" not in count and "Cast_ptr_to_int" not in count,
        "Countpid must remove only confirmed stale entries and never trust a bare PID")

kill_children = body(source, "void Killchildren( int sig )")
require("lpd_child_signal_sequence(record, sig)" in kill_children and
        "if (current == 0)" in kill_children and "free(record);" in kill_children,
        "Killchildren must not signal replaced PIDs and must release confirmed stale records")
require("Cast_ptr_to_int" not in source and
        "Cast_int_to_voidstar(pid)" not in source,
        "Process_list must contain PID-generation records rather than integer-cast PIDs")

fork_body = body(source, "pid_t dofork( int new_process_group )")
require("lpd_child_read_start_time(pid, &start_time)" in fork_body and
        "record->pid = pid;" in fork_body and
        "record->start_time = start_time;" in fork_body and
        "Process_list.list[Process_list.count++] = (char *)record;" in fork_body,
        "dofork must pin the child generation before publishing its tracking record")
require("lpd_child_abort_untracked(pid, saved_errno)" in fork_body and
        "lpd_child_abort_untracked(pid, ENOMEM)" in fork_body,
        "a child must be terminated and exactly reaped if it cannot be safely tracked")

clear = body(source, "static void\nlpd_child_records_clear(")
require("free(Process_list.list[i]);" in clear and
        "Process_list.count = 0;" in clear,
        "fork-child and cleanup paths must release child-generation records")
require("lpd_child_records_clear();" in fork_body and
        "lpd_child_records_clear();" in body(source, "plp_signal_t cleanup (int passed_signal)"),
        "both child-after-fork and process cleanup must free records")

dump = body(source, "void Dump_pinfo(")
require("record->pid" in dump,
        "debug process listing must decode PID-generation records")

for token in ("strrchr(buffer, ')')", "field = 3; field <= 22", "ULLONG_MAX / 10ULL",
              "memchr(record, '\\0', length)", "expected_pid"):
    require(token in header, "strict proc stat parser must retain " + token)
for token in ("ENOENT", "ESRCH", "EIO", "actual_start_time != expected_start_time"):
    require(token in header, "generation classifier must retain " + token)

for marker in ("test_stat_parser_handles_parentheses_and_binds_pid",
               "test_stat_parser_rejects_truncated_signed_and_invalid_records",
               "test_stat_parser_rejects_overflow_and_embedded_nul",
               "test_identity_classification_is_fail_closed",
               "test_current_proc_stat_is_parseable"):
    require(marker in test, "child PID-generation regression must retain " + marker)


# Queue-control signalling must consume the PID+start_time queue-lock record.
require("process_pidfile_signal_group" in pidfile_header and
        "process_pidfile_signal_dispatch" in pidfile_header,
        "shared PID-file API must expose process-group delivery")
signal_target = body(pidfile_source, "process_pidfile_signal_target(")
require("process_pidfile_read(path, &pid, &start_time)" in signal_target and
        "process_identity_validate(process_name, &snapshot.items[i])" in signal_target and
        "process_pidfile_signal_dispatch(" in signal_target,
        "process and process-group signals must share PID-generation validation")
require("test_process_pidfile_signal_dispatch_preserves_target_type" in pidfile_test and
        "fake_group_signal" in pidfile_test and "fake_process_signal" in pidfile_test,
        "process-group dispatch must have deterministic regression coverage")

require('#include <process_pidfile.h>' in control,
        "LPRng queue control must use the shared PID-generation API")
read_owner = body(control, "lpd_queue_owner_read_pid(")
signal_owner = body(control, "lpd_queue_owner_signal(")
signal_sequence = body(control, "lpd_queue_owner_signal_sequence(")
require('process_pidfile_read_identity(path, "lpd", &identity)' in read_owner and
        "Make_pathname(Spool_dir_DYN, Queue_lock_file_DYN)" in read_owner,
        "queue-control owner lookup must bind the lock file to an lpd identity")
require('process_pidfile_signal_group(path, "lpd", sig)' in signal_owner and
        'process_pidfile_signal(path, "lpd", sig)' in signal_owner,
        "group and process signals must independently revalidate the lock owner")
require("lpd_queue_owner_signal(1, signal_server)" in signal_sequence and
        "lpd_queue_owner_signal(0, SIGHUP)" in signal_sequence and
        "lpd_queue_owner_signal(0, SIGQUIT)" in signal_sequence,
        "queue-control must retain group and process signal sequence")
queue_control = body(control, "void Do_queue_control(")
require("lpd_queue_owner_signal_sequence(signal_server)" in queue_control and
        "Read_pid(" not in queue_control and "killpg(" not in queue_control and
        "kill( serverpid," not in queue_control,
        "Do_queue_control must not signal an unvalidated PID read from disk")

print("LPRng child PID-generation and signal-fencing contract: PASS")
