# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: THIS COMMIT, parent `f2ab3f1b85d60982a24a8ba46552b176aadc60dd`. The previous commit adds first-errno propagation to the RC service-stop aggregators; this follow-up synchronizes affected source-contract assertions and rotates the root development log.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local checkout/compiler is available. Local C compilation/execution is NOT RUN. Physical-router boot/flash L4 is NOT VERIFIED.
- Legacy PR #1 is closed/unmerged; do not port its superseded CA/HMAC work.

## Active task — verify first-errno aggregate and repair CI contracts

- Parent `f2ab3f1b85d60982a24a8ba46552b176aadc60dd` changed `record_service_stop_status()` to preserve first failing errno through `stop_services()`, `stop_services_lan_wan()` and `stop_misc()`. Stop groups now pass `&stop_errno` and restore that errno before returning.
- Exact-head f2 CI failed in dependent source-contract checks because assertions still expected the old recorder call. The failures and fixes in THIS COMMIT are:
  - networkmap #47748802646 and detect_link #47748802521;
  - GPIO/SkipDBv2 #47748802573 and detect_internet #47748802666;
  - ZeroTier #47748802671 and VPN server #47748802444;
  - Process lifecycle #47748802610 (DNS Forwarder optional-app source contract);
  - HTTPD security #47748802606;
  - AliyunDrive WebDAV #47748802440 and USB storage hotplug #47748802683.
  The failed job logs point to stale source-string assertions, not compiler errors in the failing checker steps.
- AI handoff #47748802669 failed because `dev_log.md` reached 120 entries. THIS COMMIT archives the oldest 100 complete records to `docs/dev-log/2026/12/part-064.md`, retains the newest 20 and adds the current checkpoint (21 root entries); the archive index records exact blob SHA and size.
- Exact-head Process lifecycle, AI handoff, networkmap, detect_link, detect_internet, GPIO, ZeroTier, VPN, HTTPD, AliyunDrive, storage-hotplug and XY-C1 runs for THIS COMMIT must now be checked. On FAIL fetch the exact job log and repair; on PENDING continue an independent source-backed task.

## Previous engineering slices

- `676158f07f64c09472e335691104244f6ae8586e`: shared procfs identity returns UNKNOWN/EPROTO for matching-comm empty `/proc/PID/cmdline` or empty argv[0], while nonmatching comm remains ABSENT; two injected C regressions added. Exact C compile/runtime and Process inventory passed.
- `3f6dacbe1931f81a3d9bf97f875ff563ea95034d`: fixed the Process workflow Python function-boundary matcher. Process lifecycle #47747623529, AI #47747623496 and file-size #47747623457 passed.
- `40a73d556c5dcc846d64587b10303583b353e063`: `kill_services()` and `kill_services_with_pidfiles()` preserve errno across diagnostic scans/logging/snapshot cleanup. Its AI #47748397382 and Process inventory #47748397315 passed; umbrella Process #47748397564 and XY-C1 #47748397325 were pending at last check.
- `0d89221b6c1dbed5faa98bbb4c70bf8ad42dba01`: docs-only handoff update on top of `40a73d...`.
- `f2ab3f1b85d60982a24a8ba46552b176aadc60dd`: first-errno accumulator propagated through `record_service_stop_status()`, `stop_services()`, `stop_services_lan_wan()` and `stop_misc()`. Process inventory #47748802363 passed; the dependent checker failures are listed above.
- Earlier exact XY-C1 for production SHA `676158f...`, run #47747249534: Build, TRX verification and artifact upload all PASS; artifact ID `16027994133`, 12,960,861 bytes. This L3 evidence applies only to SHA `676158f...`, not later source commits.
- Shadowsocks `a832177...`: lifecycle #47746074028, AI #47746074030, Process inventory #47746074072 and XY-C1 #47746074134 Build/TRX/artifact passed.
- ZeroTier `74331e5...`: lifecycle #47745252733, AI #47745252741 and Process inventory #47745252726 passed.
- AdGuardHome `5e54be9...`: config-security #47744575891, process-identity #47744575787 and AI #47744575785 passed.

## Verification boundary

- THIS COMMIT: checker and log-archive changes committed atomically; exact-head Actions are pending. No local C compile/runtime, current-SHA firmware Build/TRX/artifact or hardware L4 is claimed.
- On `f2ab3f1b85d60982a24a8ba46552b176aadc60dd`, Process inventory #47748802363 passed. The dependent Process/source workflows recorded checker-only failures for stale call strings; XY-C1 #47748802488 was last observed with Build in progress and TRX/artifact pending. Re-poll the parent run, but never transfer its result to THIS COMMIT.
- Preserve the exact source SHA for all Build/TRX/artifact claims. Physical-router L4 remains NOT VERIFIED.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit for each logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent tasks. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head push Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice, commit atomically and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Confirm the new main SHA and unchanged frozen backup; fetch exact-head runs for Process lifecycle, AI handoff, networkmap, detect_link, detect_internet, GPIO, ZeroTier, VPN, HTTPD, AliyunDrive, storage-hotplug and XY-C1.
2. Inspect every failed job's final traceback; correct remaining stale source assertions or genuine C/test regressions.
3. Re-poll the parent `f2ab3f1b85d60982a24a8ba46552b176aadc60dd` XY-C1 run #47748802488. Build, TRX verification and artifact upload must all pass on the same production-source SHA before claiming L3.
4. After these contracts pass, continue a distinct source-backed service lifecycle error-path review or the pending AliDDNS keeper argv/same-PID execve slice; inspect current main before acting to avoid duplicate work.
5. Keep the frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` read-only. Use complete-tree commits with non-forced expected-SHA updates only.
