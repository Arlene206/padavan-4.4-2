# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Parent main before this FRP regression correction: 4a7e7e8025ecb98e91ce27ef3b12192a0d39af01. It includes FRP post-scan revalidation and deterministic later-PID reuse coverage.
- Develop on main only. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable. PR #1 remains closed/unmerged and requires target OpenSSL/API compatibility review before any port.
- No local checkout is available; do not claim local execution, target build or physical-router validation.

## Active task

Continue auditing add-on process inventories for PID reuse during full procfs scans. Completed fixes include AliyunDrive WebDAV, AdGuardHome, AliDDNS, DNS Forwarder, DDNSTO, Aria2, Transmission, Dropbear and FRP. Do not repeat those audits.

FRP:
- Commit 4a7e7e8025ecb98e91ce27ef3b12192a0d39af01 changed `frp_service_pids()` to buffer candidates, revalidate the original PID:start_time pairs after all procfs entries are inspected, drop only vanished processes, return UNKNOWN for an extant changed/unreadable candidate, and emit no partial stdout.
- The deterministic dedicated test changes PID 123's start_time while PID 124's executable is inspected and requires UNKNOWN plus empty output.
- Exact FRP workflow #48016213763 failed only because an older signal-stage fixture still injected PID reuse on executable inspection call 2. The new post-scan verification intentionally uses call 2; update the old fixture to call 3 to continue reaching the separate immediate-before-signal validation. THIS correction does so and pins the expected count in the source checker. The exact rerun is required.

Next source audit candidate: `trunk/user/iperf3/iperf3.sh:iperf3_scan_once()`. It accumulates matching PID:start_time records directly in public `IPERF3_MATCHES` during the first procfs iteration and never revisits them after later PIDs are inspected. Add a private candidate list, a full post-enumeration identity pass, vanished-only drop, UNKNOWN on extant changed/unreadable candidates and delayed public snapshot publication. Recheck canonical `IPERF3_BIN` path before publishing. Extend `trunk/user/iperf3/tests/iperf3_process_lifecycle.sh` with a deterministic race: mutate PID 330's start_time while PID 331's executable link is inspected; require UNKNOWN, trigger marker and empty `IPERF3_MATCHES`. Existing `.github/workflows/iperf3-process-lifecycle.yml` already covers source and test on push/pull_request; no extra checker exists.

## Verification boundary

- Aria2 exact identity lifecycle #48014349140 passed on 8bab74ad328665c37a6ca66d387c35d13f1220c7.
- Transmission exact identity lifecycle #48014765047 and Process inventory #48014764980 passed on 42e8e6a89532fd302146f92c6d5ddaa7b1f61b8b.
- Dropbear exact lifecycle #48015587691, Process inventory #48015587668 and Process fail-closed #48015587604 passed on 862d1c9711659c8192749af7dcc42f2e0b6e7243.
- FRP AI handoff #48016213725 and Process inventory #48016213735 passed on 4a7e7e8025ecb98e91ce27ef3b12192a0d39af01. FRP lifecycle #48016213763 failed at the old signal-time reuse fixture because the added second-pass identity read shifted the injected call; this commit corrects the fixture. Exact rerun pending.
- XY-C1 #48016213721 was in progress on 4a7e7e8025ecb98e91ce27ef3b12192a0d39af01. Do not report L3 unless Build XY-C1, TRX verification and artifact upload pass on one exact source SHA.
- No local shell test, firmware build, MIPS/uClibc runtime or physical-router L4 has been performed in this session.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head FRP lifecycle, AI docs, Process inventory/fail-closed and XY-C1 Actions for this correction commit. Diagnose any new failure from its causal job log.
2. If FRP passes, continue with the iperf3 full-scan PID-generation race and deterministic regression described above.
3. Keep the backup immutable and preserve UNKNOWN/fail-closed semantics.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify the source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If all facts remain accurate, leave the file untouched and make no no-op commit.

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions; continue independent work while checks are pending. Before context exhaustion, finish a safe slice and leave an accurate handoff. Do not ask the user what to do next.
