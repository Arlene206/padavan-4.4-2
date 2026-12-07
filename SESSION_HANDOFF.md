# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: THIS COMMIT, parent `3f6dacbe1931f81a3d9bf97f875ff563ea95034d`. It preserves the primary errno across post-stop diagnostics and snapshot cleanup in `kill_services()` and `kill_services_with_pidfiles()`, with a source-contract regression in the Process lifecycle integration checker.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local checkout/compiler is available. Local C compilation/execution is NOT RUN. Physical-router boot/flash L4 is NOT VERIFIED.
- Legacy PR #1 is closed/unmerged; do not port its superseded CA/HMAC work.

## Active task — primary errno preservation in service-stop wrappers

- `kill_services()` called `service_lifecycle_stop()` and then performed additional `process_inventory_scan()` calls for diagnostics. Those scans and snapshot release could overwrite errno from the original stop transaction, misleading callers even while the service-lifecycle result code stayed unchanged.
- `kill_services_with_pidfiles()` likewise logged and released allocated targets after `service_lifecycle_stop_targets()` without restoring the original errno.
- THIS COMMIT snapshots errno immediately after each stop transaction and restores it after diagnostics/cleanup. The Process integration checker pins the ordering. Exact-head Process lifecycle, AI handoff, file-size and XY-C1 runs must be inspected; repair any checker regression from its job log. A firmware L3 claim requires Build, TRX verification and artifact upload all PASS on this exact production-source SHA.

## Completed engineering slices in this development session

- Empty procfs argv identity hardening: commit `676158f07f64c09472e335691104244f6ae8586e` makes matching-comm empty `/proc/PID/cmdline` and empty argv[0] UNKNOWN/EPROTO, while nonmatching comm remains ABSENT. Two injected GNU89 regressions were added.
- The first broad Process workflow on `676158f...` passed the GNU89/ASan/UBSan production compile and scanner C regressions but exposed a Python source-contract bug: a substring boundary used a literal escaped newline and raised ValueError. Commit `3f6dacbe1931f81a3d9bf97f875ff563ea95034d` changed the source boundary to brace/function matching.
- Exact `3f6dac...` Process lifecycle umbrella #47747623529 **PASS** (141 steps, zero failed/skipped), AI handoff #47747623496 **PASS**, workflow-size guard #47747623457 **PASS**. MiniUPnP, HTTPD auth/security and 802.1x validation workflows on the same checker-fix SHA also **PASS**.
- Exact XY-C1 for the product-source commit `676158f...`, run #47747249534/job #146391775078: input detection and prerequisites passed; at the last poll Build XY-C1 was IN_PROGRESS and TRX/artifact steps were PENDING. Re-poll this run before stating its final result. It is NOT L3 until Build, TRX and artifact all pass on the same source SHA.
- Shadowsocks procfs completeness guard at `a832177c57532bed2a44c047866f58573b944dbb`: exact-head lifecycle #47746074028, AI #47746074030 and Process inventory #47746074072 **PASS**.
- ZeroTier exact-byte argv matching and hexdump execve race coverage: lifecycle #47745252733, AI #47745252741 and Process inventory #47745252726 **PASS**.
- AdGuardHome exact NUL-byte argv matching and embedded-newline rejection: config-security #47744575891, process identity #47744575787 and AI #47744575785 **PASS**.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## Verification boundary

- THIS COMMIT: source/checker/docs are pushed atomically; exact-head Actions are pending. No local C test, firmware/TRX/artifact result or hardware L4 is claimed.
- Commit `676158f...`: the process host C compile/runtime and Process inventory/AI contracts passed; Process lifecycle's first run failed only in the Python checker and was corrected on the following commit. Its XY-C1 #47747249534 last known state was Build IN_PROGRESS, TRX/artifact PENDING.
- Commit `3f6dac...`: Process lifecycle/AI/size checks all PASS; this commit does not itself prove the production source's firmware build.
- Do not transfer CI evidence between SHAs or claim L3 from host-only checks. Physical-router L4 remains NOT VERIFIED.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit for each logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent tasks. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head push Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice, commit atomically and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Fetch THIS COMMIT's exact-head Actions and inspect Process lifecycle, AI handoff, file-size guard and XY-C1. Check whether the old XY-C1 run #47747249534 for `676158f...` eventually completed; separate Build, TRX and artifact outcomes.
2. If the Process source-contract regression fails, fetch the failing job log and repair it; otherwise continue caller-backed service lifecycle error-path review.
3. Keep incomplete procfs identity UNKNOWN and preserve stop errno across all diagnostic/cleanup code.
4. Use one complete Git tree and one parented commit per logical slice; update main only with non-forced expected-SHA protection.
