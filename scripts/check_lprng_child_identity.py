#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/LPRng/src/src/common/child.c"
HEADER = ROOT / "trunk/user/LPRng/src/src/include/lpd_child_identity_policy.h"
TEST = ROOT / "trunk/user/LPRng/src/src/tests/lpd_child_identity_policy.c"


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

print("LPRng child PID-generation and signal-fencing contract: PASS")
