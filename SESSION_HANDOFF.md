# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Main parent before this iperf3 slice: e85ec2f285a0cb18dd8fd4ba550204ee3c9d6b0d. The prior main includes full-scan PID identity fixes for AliyunDrive WebDAV, AdGuardHome, AliDDNS, DNS Forwarder, DDNSTO, Aria2, Transmission, Dropbear and FRP.
- Develop on main only. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable. PR #1 remains closed/unmerged and requires target OpenSSL/API compatibility review before any port.
- No local checkout is available in this session; do not claim local shell tests, target builds or physical-router validation.

## Active task

Continue the add-on process-inventory audit: an early PID accepted during procfs enumeration must be rechecked after later entries are inspected, before any public snapshot is trusted.

Completed relevant slices:
- AliyunDrive WebDAV: c35b308288592d75de2711989f9cd02e706c9e6b, tests through 55d6e76f88ba18c9888f1b831852658f1130bd19.
- AdGuardHome: 88f6afd0787c78ce9ff26c061fc8d3833c245fb3.
- AliDDNS: 133e316735504dbfb540200dabb8828ad18ebb44, checker/test follow-up 296e05573b32ec6be8a7b0d93f917ed657c9089a.
- DNS Forwarder: 46d83b8d3f6e1ee5b47e04359c35d127f9fea8f1 plus checker/fixture follow-ups; launch run #48013849430 passed on 2dc0442cf207e0f1e3216e77601cc53c8f9bb914.
- DDNSTO: 2907b3800bcd52cce65ad26877c7524038db47bf; exact DDNSTO run #48013252889 passed.
- Aria2: 8bab74ad328665c37a6ca66d387c35d13f1220c7; private candidates, after-scan PID generation checks, final executable fence and PID 123/124 race test.
- Transmission: 42e8e6a89532fd302146f92c6d5ddaa7b1f61b8b; private candidates, full-scan revalidation, final executable inode check and deterministic late-PID reuse test.
- Dropbear: 862d1c9711659c8192749af7dcc42f2e0b6e7243; full-scan identity and installed binary checks plus late-PID regression.
- FRP source fix: 4a7e7e8025ecb98e91ce27ef3b12192a0d39af01 buffers and revalidates all PID:start_time matches before emitting output. Its first exact lifecycle run #48016213763 failed because the prior signal-stage test injected its race on second executable lookup; the newly added post-scan revalidation intentionally consumes that lookup. Commit e85ec2f285a0cb18dd8fd4ba550204ee3c9d6b0d moves that distinct signal-time injection to call 3. On exact e85, FRP lifecycle #48016634234, AI docs #48016633907 and Process inventory #48016633842 all passed.
- iperf3: THIS COMMIT adds private first-pass candidates and a second complete PID:start_time identity pass in `trunk/user/iperf3/iperf3.sh:iperf3_scan_once()`. A vanished proc directory is dropped; extant changed or unreadable identities return UNKNOWN; public `IPERF3_MATCHES`/count remain empty until every candidate passes. The resolved configured binary path is also rechecked before publishing. Regression in `trunk/user/iperf3/tests/iperf3_process_lifecycle.sh` changes PID 330's start_time while PID 331's exe link is inspected and requires UNKNOWN with no public prefix. Existing `.github/workflows/iperf3-process-lifecycle.yml` already has matching source/test push and pull_request filters.

After iperf3, use the Process lifecycle inventory artifact on the newest source commit to select another remaining add-on daemon whose PID inventory lacks a post-scan generation recheck. Avoid repeating the completed scanners.

## Verification boundary

- FRP exact lifecycle #48016634234 passed on exact SHA e85ec2f285a0cb18dd8fd4ba550204ee3c9d6b0d after adjusting the older signal-stage fixture to call 3. AI docs #48016633907 and Process inventory #48016633842 also passed on e85.
- Exact iperf3 lifecycle, Process inventory/umbrella, AI docs and (if production-input detector classifies these source edits as firmware production input) XY-C1 checks are pending for THIS COMMIT.
- XY-C1 #48016213721 was still in progress on earlier product source SHA 4a7e7e8025ecb98e91ce27ef3b12192a0d39af01. It does not validate this iperf3 source change. Do not claim L3 unless Build XY-C1, TRX verification and artifact upload all pass on the exact current product SHA.
- No local iperf3 shell execution, firmware build, target BusyBox/MIPS runtime or physical-router L4 was performed in this session.

## Exact first action for the next GPT

1. Fetch live main and inspect push Actions for THIS iperf3 commit: iperf3 process lifecycle, Process lifecycle inventory/umbrella and AI docs; inspect exact-head job logs if any fail. Check XY-C1 only if the workflow detects the changed source as a firmware production input.
2. If iperf3 lifecycle passes, continue with the next proven add-on procfs inventory race from the Process lifecycle artifact, adding a deterministic late-PID reuse regression.
3. Keep backup immutable and preserve UNKNOWN/fail-closed semantics.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify the source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If all facts remain accurate, leave this file untouched and make no no-op commit.

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions; continue independent tasks while checks are pending. Before context exhaustion, finish a safe slice and leave an accurate handoff. Do not ask the user what to do next.
