#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/LPRng/src/src/common/getqueue.c"
POLICY = ROOT / "trunk/user/LPRng/src/src/include/lpd_pid_probe_policy.h"
TEST = ROOT / "trunk/user/LPRng/src/src/tests/lpd_pid_probe_policy.c"


def require(condition, message):
    if not condition:
        raise SystemExit("LPRng PID liveness contract: FAIL: " + message)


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
    raise SystemExit("LPRng PID liveness contract: incomplete function " + signature)


source = SOURCE.read_text()
policy = POLICY.read_text()
test = TEST.read_text()

require('#include "lpd_pid_probe_policy.h"' in source,
        "getqueue.c must use the tested PID probe decision")
probe = body(source, "lpd_server_pid_is_alive(pid_t pid)")
guard = probe.index("if (pid <= 0)")
kill = probe.index("kill(pid, 0)")
capture = probe.index("probe_errno = errno", kill)
restore = probe.index("errno = saved_errno", capture)
decision = probe.index("lpd_pid_probe_is_alive(pid, status, probe_errno)", restore)
require(guard < kill < capture < restore < decision,
        "PID probing must reject process-group IDs, capture kill errno and preserve caller errno")

job_printable = body(source, "void Job_printable(")
require(job_printable.count("lpd_server_job_pid_is_alive(") == 2 and
        "lpd_server_pid_is_alive(" not in job_printable and
        "kill(" not in job_printable,
        "job and destination status must use generation-aware owner checks, with legacy PID probing isolated in the helper")
server_active = body(source, "int Server_active(")
require("lpd_server_pid_is_alive((pid_t)serverpid)" in server_active and
        "kill(" not in server_active,
        "server PID-file status must use the same positive-PID probe")

for token in ("pid <= 0",
              "probe_status < 0 && probe_errno == ESRCH",
              "return 1;"):
    require(token in policy, "shared fail-closed liveness policy must retain " + token)
for marker in ("test_success_means_alive_even_with_stale_errno",
               "test_permission_denied_still_means_alive",
               "test_only_esrch_proves_disappearance",
               "test_unexpected_probe_errors_fail_closed",
               "test_only_positive_pid_values_are_accepted"):
    require(marker in test, "PID probe regression must retain " + marker)

print("LPRng PID liveness integration contract: PASS")


# Queue job state must use the recorded PID generation when available.
getqueue_source = Path("trunk/user/LPRng/src/src/common/getqueue.c").read_text()
jobs_source = Path("trunk/user/LPRng/src/src/common/lpd_jobs.c").read_text()
jobs_header = Path("trunk/user/LPRng/src/src/include/lpd_jobs.h").read_text()
getqueue_header = Path("trunk/user/LPRng/src/src/include/getqueue.h").read_text()
owner_policy = Path("trunk/user/LPRng/src/src/include/lpd_queue_owner_policy.h").read_text()
owner_test = Path("trunk/user/LPRng/src/src/tests/lpd_queue_owner_policy.c").read_text()
require('#include "lpd_jobs.h"' in getqueue_source and
        '#include "lpd_queue_owner_policy.h"' in getqueue_source,
        "getqueue.c must include the job-owner generation API and status policy")
owner_probe = body(getqueue_source,
                   "lpd_server_job_pid_is_alive(struct line_list *job_info)")
server_presence = owner_probe.index(
    "Find_first_key(job_info, SERVER, Value_sep, 0) == 0")
server_lookup = owner_probe.index("Find_str_value(job_info, SERVER, Value_sep)")
server_parse = owner_probe.index(
    "lpd_queue_owner_parse_legacy_pid(server_pid_text, &server_pid)")
identity_presence = owner_probe.index(
    'Find_first_key(job_info, "SERVER_IDENTITY", Value_sep, 0) == 0')
identity_lookup = owner_probe.index('Find_str_value(job_info, "SERVER_IDENTITY", Value_sep)')
identity_validation = owner_probe.index('lpd_job_server_identity_status(server_pid, identity)')
require(server_presence < server_lookup < server_parse < identity_presence < identity_lookup <
        identity_validation and
        "identity_state = identity && server_pid_valid ?" in owner_probe and
        ": -1;" in owner_probe,
        "job-owner metadata must strictly parse SERVER before generation validation")
for required in (
    "lpd_queue_owner_record_is_active(1, server_pid,",
    "lpd_queue_owner_legacy_record_is_active(",
    "server_field_present, server_pid_valid, server_pid,",
    "server_pid_valid && server_pid > 1 ?",
):
    require(required in owner_probe,
            "generation-aware job liveness must retain " + required)
job_printable = body(getqueue_source, "void Job_printable(")
require(job_printable.count("lpd_server_job_pid_is_alive(&job->info)") == 1 and
        job_printable.count("lpd_server_job_pid_is_alive(&job->destination)") == 1 and
        "lpd_server_pid_is_alive(" not in job_printable,
        "job and destination status must use generation-aware owner checks")
identity_status = body(jobs_source,
                       "lpd_job_server_identity_status(pid_t expected_pid, const char *record)")
require("process_inventory_scan(\"lpd\", &snapshot)" in identity_status and
        "PROCESS_PRESENCE_UNKNOWN" in identity_status and
        "lpd_queue_owner_generation_matches(" in identity_status and
        "process_identity_validate(\"lpd\"" in identity_status,
        "exported LPD owner check must preserve procfs tri-state and exact-generation validation")
remove_done = body(jobs_source, "int Remove_done_jobs( void )")
require("lpd_server_job_pid_is_alive(&job.info)" in remove_done and
        "kill(" not in remove_done and
        "lpd_job_server_identity_status(" not in remove_done,
        "done-job retention must share generation-aware fail-closed PID probing with queue scheduling")
require("lpd_job_server_identity_status(pid_t expected_pid, const char *record);" in jobs_header,
        "job-owner generation check must be declared for getqueue.c")
require("int lpd_server_job_pid_is_alive(struct line_list *job_info);" in getqueue_header and
        "lpd_server_job_pid_is_alive(struct line_list *job_info)" in getqueue_source,
        "the generation-aware job owner probe must be shared with the queue scheduler")
queue_scheduler = body(jobs_source, "int Do_queue_jobs(")
job_owner_start = queue_scheduler.index("/* Check the recorded owner generation")
job_owner_end = queue_scheduler.index("/* get printable status */", job_owner_start)
require("lpd_server_job_pid_is_alive(&job.info)" in
        queue_scheduler[job_owner_start:job_owner_end],
        "queue scheduling must not skip jobs solely because SERVER contains a stale nonzero PID")
destination_start = queue_scheduler.index("for( j = 0; !new_dest && j < destinations; ++j )")
destination_end = queue_scheduler.index("if( !new_dest )", destination_start)
destination_owner = queue_scheduler[destination_start:destination_end]
require("lpd_server_job_pid_is_alive(&job.destination)" in destination_owner and
        "Find_flag_value(&job.destination,SERVER,Value_sep)" not in destination_owner,
        "multi-destination scheduling must validate destination PID generations too")
legacy_pid_parser = body(owner_policy, "lpd_queue_owner_parse_legacy_pid(")
require("strtol(value, &end, 10)" in legacy_pid_parser and
        "strtol(value, &end, 0)" not in legacy_pid_parser and
        "if (*digit < '0' || *digit > '9')" in legacy_pid_parser,
        "legacy SERVER PID parser must accept decimal digits only, not octal/hex/sign aliases")
for required in ("return generation_state != 0;",
                 "return legacy_pid_alive != 0;",
                 "if (server_pid <= 1)",
                 "return 1;",
                 "lpd_queue_owner_parse_legacy_pid(",
                 "lpd_queue_owner_legacy_record_is_active("):
    require(required in owner_policy,
            "queue-owner status policy must retain " + required)
for marker in ("test_generation_status_overrides_reused_numeric_pid_liveness",
               "test_inconsistent_generation_pair_fails_closed",
               "test_unparseable_generation_value_remains_active",
               "test_legacy_records_keep_numeric_pid_fallback",
               "test_legacy_server_pid_parser_rejects_malformed_fields",
               "test_malformed_legacy_owner_fields_fail_closed",
               "lpd_queue_owner_is_active(1, -1, 0) == 1",
               "lpd_queue_owner_record_is_active(1, (pid_t)0, -1, 0) == 1"):
    require(marker in owner_test, "queue-owner liveness regression must retain " + marker)
require("strtol(value, &end, 10)" in owner_policy and
        "strtol(value, &end, 0)" not in owner_policy,
        "legacy SERVER PID parser must use strict decimal conversion")

# A restarted queue master must not erase a worker that survived its parent.
queue_startup = queue_scheduler.index("/* remove junk fields from job information */")
queue_startup_end = queue_scheduler.index("\n\tFree_job(&job);", queue_startup)
startup_cleanup = queue_scheduler[queue_startup:queue_startup_end]
require('Find_first_key(&job.info,"SERVER_IDENTITY",Value_sep,0) == 0' in startup_cleanup and
        '!lpd_server_job_pid_is_alive(&job.info)' in startup_cleanup,
        "queue startup must preserve live or UNKNOWN job-owner generations")
require('Find_first_key(&job.destination,"SERVER_IDENTITY",Value_sep,0) == 0' in startup_cleanup and
        '!lpd_server_job_pid_is_alive(&job.destination)' in startup_cleanup and
        'Find_flag_value(&job.destination,SERVER,Value_sep) ){' not in startup_cleanup,
        "queue startup must use generation-aware checks before clearing destination owners")
require("test_queue_restart_cleanup_preserves_live_and_unknown_owners" in owner_test,
        "queue restart cleanup must have live, stale, UNKNOWN and legacy owner coverage")
