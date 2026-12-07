# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: THIS COMMIT, parent `0d89221b6c1dbed5faa98bbb4c70bf8ad42dba01`. It extends first-errno preservation from the individual `kill_services()` wrappers to aggregate service shutdown: `record_service_stop_status()`, `stop_services()`, `stop_services_lan_wan()` and `stop_misc()`.
- Parent `0d89221...` was a docs-only handoff refresh on top of production-source commit `40a73d556c5dcc846d64587b10303583b353e063`; it did not change source files.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local checkout/compiler is available. Local C compilation/execution is NOT RUN. Physical-router boot/flash L4 is NOT VERIFIED.
- Legacy PR #1 is closed/unmerged; do not port its superseded CA/HMAC work.

## Active task — preserve first errno during aggregate stop

- Firmware update clears errno, invokes `stop_services(0)`, and then explicitly records the first failing errno. Before this slice, `record_service_stop_status()` retained only the first status; later stop operations and logging could overwrite errno. The firmware-update abort could therefore report the right first status with the wrong failure cause.
- THIS COMMIT adds a `first_errno` accumulator to the status recorder and all aggregate call sites. The first nonzero status captures errno (or EIO if the failed stop supplied none); every later operation/log restores that original errno. The public aggregates restore it at return. `stop_misc()` also retains the errno of its initial grouped stop before the optional SkipDBv2 attempt.
- Process source-contract regression asserts first failure capture and ordering through the aggregate return. Exact-head Process lifecycle, AI handoff, workflow-size and XY-C1 Actions must be checked after push. Firmware L3 requires Build, TRX verification and artifact upload all PASS for one production-source SHA.

## Previous source fixes in this session

- Commit `676158f07f64c09472e335691104244f6ae8586e`: matching-comm empty `/proc/PID/cmdline` and empty argv[0] now return UNKNOWN/EPROTO; nonmatching comm remains ABSENT. Two GNU89 injected regression cases were added. Exact Process C compile/runtime and Process inventory passed.
- Commit `3f6dacbe1931f81a3d9bf97f875ff563ea95034d`: corrected the Process workflow's Python function-boundary matcher. Exact Process lifecycle #47747623529, AI #47747623496 and workflow-size #47747623457 all PASS.
- Commit `40a73d556c5dcc846d64587b10303583b353e063`: `kill_services()` and `kill_services_with_pidfiles()` preserve errno from the stop transaction across post-stop diagnostic scans, logging and snapshot cleanup. Its AI handoff #47748397382 and Process inventory #47748397315 PASS. At the last poll, umbrella Process #47748397564 remained in progress and XY-C1 #47748397325 was building.
- Docs-only commit `0d89221b6c1dbed5faa98bbb4c70bf8ad42dba01` refreshed the AliDDNS continuation record; it did not change production source.
- Exact XY-C1 for production SHA `676158f...`, run #47747249534/job #146391775078: Build, TRX verification and artifact upload all **PASS**. Artifact `XY-C1-firmware-676158f07f64c09472e335691104244f6ae8586e`, ID `16027994133`, size 12,960,861 bytes. This L3 evidence applies only to `676158f...`, not later source SHAs.
- Shadowsocks `a832177...`: lifecycle #47746074028, AI #47746074030, Process inventory #47746074072 and XY-C1 #47746074134 Build/TRX/artifact **PASS**.
- ZeroTier `74331e5...`: lifecycle #47745252733, AI #47745252741 and Process inventory #47745252726 **PASS**.
- AdGuardHome `5e54be9...`: config-security #47744575891, process-identity #47744575787 and AI #47744575785 **PASS**.
- Separate AliDDNS work was marked as the next slice in the parallel handoff: exact-byte keeper argv comparison and same-PID execve validation. At parent `0d89221...`, that handoff still reported its bytewise base/final-read/final-compare/regression/checker markers missing; re-check current source before duplicating that work.

## Verification boundary

- THIS COMMIT: source/checker/docs pushed atomically; exact-head Actions are pending. No local C compile/runtime, current-SHA firmware build, artifact or hardware L4 is claimed.
- Production SHA `40a73d...`: AI handoff and Process inventory PASS; umbrella Process #47748397564 was still in progress; XY-C1 #47748397325 Build was in progress with TRX/artifact pending at last check. Re-poll it for final results, but do not transfer its outcome to THIS COMMIT.
- Production SHA `676158f...`: exact XY-C1 Build/TRX/artifact all PASS as recorded above. Physical-router L4 remains NOT VERIFIED.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit for each logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent tasks. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head push Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice, commit atomically and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Inspect THIS COMMIT's exact-head Process lifecycle, AI handoff, workflow-size and XY-C1 Actions. Record Process and firmware Build/TRX/artifact separately.
2. If source checks pass, continue a distinct caller-backed lifecycle/RC startup error-path defect. Keep first errno paired with first status through all teardown aggregation.
3. Re-check the separate AliDDNS exact-byte keeper work noted above; do not duplicate a patch already merged by a parallel session.
4. Keep frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` read-only. Use one complete Git tree, one parented commit, and non-forced expected-SHA ref updates.
