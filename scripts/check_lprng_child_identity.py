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
LPD = ROOT / "trunk/user/LPRng/src/src/common/lpd.c"
JOBS = ROOT / "trunk/user/LPRng/src/src/common/lpd_jobs.c"
REMOVE = ROOT / "trunk/user/LPRng/src/src/common/lpd_remove.c"
STATUS = ROOT / "trunk/user/LPRng/src/src/common/lpd_status.c"
GETQUEUE = ROOT / "trunk/user/LPRng/src/src/common/getqueue.c"
DISPATCH = ROOT / "trunk/user/LPRng/src/src/common/lpd_dispatch.c"
QUEUE_POLICY = ROOT / "trunk/user/LPRng/src/src/include/lpd_queue_owner_policy.h"
QUEUE_TEST = ROOT / "trunk/user/LPRng/src/src/tests/lpd_queue_owner_policy.c"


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
lpd = LPD.read_text()
jobs = JOBS.read_text()
remove = REMOVE.read_text()
status = STATUS.read_text()
getqueue = GETQUEUE.read_text()
dispatch = DISPATCH.read_text()
queue_policy = QUEUE_POLICY.read_text()
queue_test = QUEUE_TEST.read_text()

require(lpd.index('#include "lp.h"') < lpd.index('#include "child.h"'),
        "lpd.c must import portable process types before child.h prototypes")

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
identity_target = body(pidfile_source, "process_pidfile_signal_identity_target(")
path_target = body(pidfile_source, "process_pidfile_signal_target(")
require("snapshot.items[i].start_time != start_time" in identity_target and
        "process_identity_validate(process_name, &snapshot.items[i])" in identity_target and
        "process_pidfile_signal_dispatch(" in identity_target,
        "stored process and process-group signals must validate an exact PID generation")
require("process_pidfile_read(path, &pid, &start_time)" in path_target and
        "process_pidfile_signal_identity_target(pid, start_time" in path_target,
        "pidfile and stored-record signal requests must share the same identity gate")
require("test_process_pidfile_signal_dispatch_preserves_target_type" in pidfile_test and
        "fake_group_signal" in pidfile_test and "fake_process_signal" in pidfile_test,
        "process-group dispatch must have deterministic regression coverage")

require('#include <process_pidfile.h>' in control,
        "LPRng queue control must use the shared PID-generation API")
read_owner = body(control, "lpd_queue_owner_read_pid(")
signal_owner = body(control, "static int\nlpd_queue_owner_signal(")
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
job_control = body(control, "int Job_control(")
require("lpd_queue_owner_signal(0, SIGHUP)" in job_control and
        "kill(Server_pid,SIGHUP)" not in job_control and
        "Read_pid(" not in job_control,
        "LPC reread must signal only the process generation from the queue lock")

queue_control = body(control, "void Do_queue_control(")
require("lpd_queue_owner_signal_sequence(signal_server)" in queue_control and
        "Read_pid(" not in queue_control and "killpg(" not in queue_control and
        "kill( serverpid," not in queue_control,
        "Do_queue_control must not signal an unvalidated PID read from disk")


require("process_pidfile_signal_identity" in pidfile_header and
        "test_process_pidfile_identity_signal_rejects_invalid_generation" in pidfile_test,
        "stored-generation signal API must reject invalid tuples with regression coverage")
job_generation = body(jobs, "lpd_get_self_start_time(")
job_writer = body(jobs, "lpd_set_job_server_identity(")
require('process_inventory_scan("lpd", &snapshot)' in job_generation and
        'process_identity_validate("lpd", &snapshot.items[i])' in job_generation and
        "Lpd_identity_pid == getpid()" in job_generation,
        "job PID generation must be obtained from a validated current lpd identity")
require('lpd_queue_owner_record_format(record, sizeof(record)' in job_writer and
        'Set_str_value(job_info, "SERVER_IDENTITY", record)' in job_writer,
        "job status metadata must persist PID and Linux start_time together")
require('lpd_set_job_server_identity(&job.info)' in jobs and
        'Set_str_value(&job->info,"SERVER_IDENTITY",0)' in jobs,
        "job start and completion must publish and clear generation metadata")

job_signal = body(remove, "lpd_signal_job_server_sequence(")
remove_body = body(remove, "void Get_queue_remove(")
require("process_pidfile_parse_record(record" in job_signal and
        'process_pidfile_signal_identity(pid, start_time, "lpd"' in remove and
        "killpg(" not in job_signal and "kill(" not in job_signal,
        "LPRM must signal only a freshly validated job-server generation")
require('"SERVER_IDENTITY"' in remove_body and
        "owner_pid == (pid_t)pid" in remove_body and
        "process_pidfile_parse_record(server_identity" in remove_body and
        "kill( pid, 0 )" not in remove_body,
        "LPRM must reject PID-only and mismatched job-owner metadata")


job_liveness = body(jobs, "static int\nlpd_job_server_identity_status(")
remove_done = body(jobs, "int Remove_done_jobs( void )")
require("process_pidfile_parse_record(record" in job_liveness and
        'process_inventory_scan("lpd", &snapshot)' in job_liveness and
        "lpd_queue_owner_generation_matches(" in job_liveness and
        'process_identity_validate("lpd", &snapshot.items[i])' in job_liveness,
        "done-job cleanup must compare the hold-file PID/start_time with a live lpd identity")
require('Find_str_value(&job.info,"SERVER_IDENTITY",Value_sep)' in remove_done and
        "lpd_job_server_identity_status((pid_t)pid" in remove_done and
        "errno != ESRCH" in remove_done,
        "done-job cleanup must use generation metadata and fail closed for legacy liveness uncertainty")
require("lpd_queue_owner_presence_pid" in queue_policy and
        "test_process_presence_keeps_unknown_distinct_from_absent" in queue_test and
        "PROCESS_PRESENCE_UNKNOWN" in queue_test and
        "errno == EBUSY" in queue_test and "errno == EIO" in queue_test,
        "queue-owner process presence must preserve UNKNOWN separately from ABSENT")
require("lpd_queue_owner_generation_matches" in queue_policy and
        "test_recorded_job_owner_requires_exact_pid_generation" in queue_test and
        "987654322ULL" in queue_test and "EPROTO" in queue_test,
        "queue-owner generation comparison must cover exact, reused and malformed PID records")


unspooler_writer = body(jobs, "void Service_worker(")
identity_writer = body(jobs, "static int\nlpd_write_process_identity(")
queue_status = body(status, "void Get_queue_status(")
require("lpd_write_process_identity(unspooler_fd)" in unspooler_writer and
        "Write_pid( unspooler_fd" not in unspooler_writer,
        "unspooler PID file must carry the same PID+start_time identity record as queue locks")
require("lpd_get_self_start_time(&start_time)" in identity_writer and
        "lpd_queue_owner_record_format(record, sizeof(record)" in identity_writer and
        "Write_pid(fd, 0, record)" in identity_writer,
        "generic process identity writer must persist a validated current lpd generation")
require('process_pidfile_read_identity(path, "lpd"' in queue_status and
        "server_presence == PROCESS_PRESENCE_RUNNING" in queue_status and
        "unspooler_presence == PROCESS_PRESENCE_RUNNING" in queue_status and
        "Read_pid(" not in queue_status and "kill(" not in queue_status,
        "queue status must report only PID+start_time-validated lpd and unspooler processes")

# LPC status used to read a bare PID and trust kill(pid, 0). It also passed
# the printer name instead of the configured queue-lock PID-file name. Resolve
# both daemon records under the spool directory and validate PID/start_time.
server_active = body(getqueue, "int Server_active(")
server_active_compact = "".join(server_active.split())
control_status = body(control, "int Do_control_status(")
control_status_compact = "".join(control_status.split())
require('#include <process_pidfile.h>' in getqueue and
        'Make_pathname(Spool_dir_DYN,file)' in server_active_compact and
        'process_pidfile_read_identity(path,"lpd",&identity)' in server_active_compact and
        'presence==PROCESS_PRESENCE_RUNNING' in server_active_compact and
        'identity.pid' in server_active_compact and
        'kill(' not in server_active_compact and 'Read_pid(' not in server_active_compact,
        "LPC Server_active must validate the PID-file owner generation under the spool directory")
require('Server_active(Queue_lock_file_DYN)' in control_status_compact and
        'Server_active(Queue_unspooler_file_DYN)' in control_status_compact and
        'Server_active(Printer_DYN)' not in control_status_compact and
        'if(serverpid>0)' in control_status_compact and
        'if(serverpid<0)strcpy(server,"unknown")' in control_status_compact and
        'if(unspoolerpid>0)' in control_status_compact and
        'if(unspoolerpid<0)strcpy(spooler,"unknown")' in control_status_compact,
        "LPC status must preserve UNKNOWN and report it separately from absent owners")

# The service supervisor must not trust a PID-only printcap path:
# a reused PID can suppress a needed queue-server restart.
service_all = body(dispatch, "void Service_all(")
service_all_compact = "".join(service_all.split())
require("Server_active(Queue_lock_file_DYN)" in service_all_compact and
        "if(server_pid!=0)" in service_all_compact and
        "queue owner identity is unknown; skipping startup" in service_all and
        "Checkread(" not in service_all and
        "Read_pid(" not in service_all and
        "kill(" not in service_all,
        "Service_all must skip startup for live and unknown queue-owner identities")

print("LPRng child PID-generation and signal-fencing contract: PASS")
