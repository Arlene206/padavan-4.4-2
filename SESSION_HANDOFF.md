# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: THIS COMMIT, parent `0a56ebbf47b6eef7a6993e72fba455d8432a8708`. Parent `0a56ebbf47b6eef7a6993e72fba455d8432a8708` is a documentation-only handoff refresh on top of `9c40aabc626ad118e1aa88dde43d54f2cfb6d42d`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local checkout/compiler is available. Local C compilation/execution is NOT RUN. Physical-router boot/flash L4 is NOT VERIFIED.
- Legacy PR #1 is closed/unmerged; do not port its superseded CA/HMAC work.

## Active task — deterministic errno for service-lifecycle changes/timeouts

- `service_lifecycle_preflight()` and `service_lifecycle_probe_targets()` can detect a newly appearing/replaced PID that was not in the original snapshot. These paths previously returned `SERVICE_LIFECYCLE_CHANGED` after snapshot release without setting a stable errno; now both return `EAGAIN`.
- `service_lifecycle_wait_for_exit()` now sets `ETIMEDOUT` when its bounded deadline expires.
- Public `service_lifecycle_stop()` now saves errno from the stop result and restores it after `service_lifecycle_release_targets()`, ensuring snapshot cleanup cannot overwrite the primary failure cause.
- Added three injected C regressions: new PID during preflight (no signals sent), PID start-time change after TERM (no KILL escalation), and non-forced timeout. They seed errno with `EINTR` and require `EAGAIN` or `ETIMEDOUT` after the public wrapper returns. The Process integration checker asserts the internal errno guards and errno preservation across target release.
- Exact-head Process lifecycle, AI handoff, XY-C1 and any affected host suites for THIS COMMIT must be inspected. No local C build/test or hardware L4 is claimed.

## Previous exact-head verification

- Exact SHA `9c40aabc626ad118e1aa88dde43d54f2cfb6d42d`: Process inventory/lifecycle #47749930239 **PASS**; AI handoff #47749930236 **PASS**. GPIO #47749930950, networkmap #47749930209, detect_link #47749930414, detect_internet #47749930523, HTTPD #47749930242, AliyunDrive #47749930231, ZeroTier #47749930264, VPN #47749930256, USB storage #47749930261, LLTD #47749930215, MiniUPnP UDP #47749930514, MiniUPnP bounds #47749930259, NFQUEUE #47749930285, 802.1x #47749930240 and workflow-size #47749930189 all **PASS**.
- XY-C1 #47749930560 completed **success** as a host-only check. The workflow log explicitly reported no firmware production input changed; Build XY-C1, TRX verification and artifact upload were all **SKIPPED**. This is not L3 firmware evidence.
- Parent `0a56ebbf47b6eef7a6993e72fba455d8432a8708` contains docs-only changes; its AI/host workflows were still running when this source slice began.
- Earlier exact XY-C1 for production SHA `676158f07f64c09472e335691104244f6ae8586e`, run #47747249534: Build, TRX verification and artifact upload all **PASS**, artifact ID `16027994133`, 12,960,861 bytes. This evidence applies only to that SHA.
- Service-stop first-errno propagation: `f2ab3f1b85d60982a24a8ba46552b176aadc60dd`; source-contract fixes and log archive: `9c40aabc626ad118e1aa88dde43d54f2cfb6d42d`.
- Shared procfs identity hardening: `676158f07f64c09472e335691104244f6ae8586e`. Process workflow function-boundary repair: `3f6dacbe1931f81a3d9bf97f875ff563ea95034d`. Individual stop errno preservation: `40a73d556c5dcc846d64587b10303583b353e063`.
- Shadowsocks `a832177...`, ZeroTier `74331e5...` and AdGuardHome `5e54be9...` earlier exact-head host regressions passed; keep their source-boundary claims tied to those SHAs.

## Verification boundary

- THIS COMMIT: source, regression fixtures, checker and handoff documents are pushed atomically; exact-head Actions are pending. No local C build/test, current-SHA firmware Build/TRX/artifact or hardware L4 is claimed.
- SHA `9c40aabc...` host validations passed; XY Build/TRX/artifact were skipped due no production input change in that commit.
- Physical-router L4 remains NOT VERIFIED. Never transfer test or firmware evidence between SHAs.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent tasks. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head push Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Confirm live main and unchanged frozen backup; inspect THIS COMMIT's exact-head Process, AI handoff and XY-C1 Actions.
2. Confirm the three new errno regressions compile/run in the Process workflow; inspect failed job logs rather than inferring from workflow summaries.
3. If host tests pass and XY reports no production-source changes, continue another source-backed caller/lifecycle issue; do not claim firmware L3 without Build, TRX and artifact all passing on the same SHA.
4. Preserve UNKNOWN for incomplete procfs identity and preserve the original errno through cleanup/aggregation.
5. Keep backup `72f4f157a084f8184b9597ca5bf334b8080e5807` read-only; use complete-tree commits with non-forced expected-SHA updates only.
