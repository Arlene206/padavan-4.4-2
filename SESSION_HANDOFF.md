# Current authoritative handoff — 2026-12-29 (Wi-Fi shutdown propagation and MiniUPnP transaction)

## Newest authoritative override — 2026-12-29

This state supersedes older branch-head, OpenVPN/PID 1 task, and pending-CI notes retained below. Startup recovery and main/backup audit have already been completed in this development period. Do not repeat them.

### Live main and recent commits

- Exact current main: `528401226ce7946dd80eb54b3ba51e08a6c5fe09`.
- `528401226ce7946dd80eb54b3ba51e08a6c5fe09` — `test(upnp): check LAN snapshot cases in owning suite`. Corrected the process-lifecycle checker to look for MiniUPnP MAC/transaction regression cases in `trunk/user/rc/src/tests/miniupnpd_daemon_policy_test.c`, not the unrelated Samba NVRAM suite.
- `ca5c8eede2151d8437e3d8e27af029c044c01168` — aligned MiniUPnP LAN MAC checker expectations with the formatted preflight call.
- `213d5a746e61aa992e75eaabfd4e6ec2ffb58775` — aligned the WAN/UPnP checker with the transactional LAN identity snapshot call.
- `9f8398f2cfe6d35433eeffc49f508684f351d9af` — refreshed Wi-Fi restart/iNIC lifecycle contracts after errno-preserving shutdown propagation.
- `24b31c64d0d5817a06e01b381c6a5bba8edb258c` — production MiniUPnP LAN identity snapshot: address, mask, hardware address, and interface identity are read as one NVRAM transaction before restart preflight.
- `6ac52f13c0b423d1ed58dc817fd1f6c5d08da80e` — Wi-Fi restart callers preserve concrete stop status/errno across primary-radio and DBDC peer rollback paths, instead of reducing failures to generic `-EIO`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not write it or force-push.

### Exact-head Actions for current main

All four runs completed with conclusion SUCCESS and `head_sha=528401226ce7946dd80eb54b3ba51e08a6c5fe09`:

- LLTD daemon lifecycle stability #52421733016 — PASS.
- HTTPD Authentication and Security #52421733100 — PASS.
- Service lifecycle ESRCH race #52421732966 — PASS.
- Process inventory and lifecycle fail-closed #52421733018 — PASS. This confirms the corrected MiniUPnP test-suite path lookup on exact current head.

Wireless restart marker #52420251085 passed on ancestor `9f8398f2cfe6d35433eeffc49f508684f351d9af`; Wi-Fi radio-state #52419713051 passed on ancestor `88b126b20ce121cda2702d4b892ac176bd7d9b02`. These are ancestor evidence, not runs on current exact head.

No XY-C1 or DBDC firmware build is present for current exact head `528401226ce7946dd80eb54b3ba51e08a6c5fe09`. Do not claim firmware L3 from ancestor builds or checker-only runs. Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Continue P1 service/process lifecycle work with a caller-backed inspection of the IPTV proxy rollback path in `trunk/user/rc/src/net.c`:

1. Trace `iptv_proxy_rollback_failed_start()`, `iptv_proxy_process_stop()`, and `start_udpxy_locked()` / `start_xupnpd_locked()`.
2. Verify startup errno remains primary, stop status/errno remains observable to diagnostics, and grace-window UNKNOWN/scan errors cannot be converted to confirmed absence.
3. Compare production use of `detached_daemon_start_rollback_with_grace_ops()` with its `_and_errno` implementation and regression tests. Add a test or source change only if a concrete caller-level defect is demonstrated; retain the compatibility wrapper if status-only callers legitimately need it.
4. Do not cherry-pick `work/xupnpd-rollback-grace-20261225`: it is 2 commits ahead but 2066 behind main. Current main already has the stronger errno-aware grace implementation and additional UNKNOWN-preservation tests. Rebase only a genuinely missing test/caller change, never the stale file wholesale.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; main-only development.
- Exact engineering baseline before this handoff update: `528401226ce7946dd80eb54b3ba51e08a6c5fe09`.
- Backup ref: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- PR #1 is closed and unmerged; no active PR is used for this workflow.
- Multi-file logical slices must use all blobs, one complete Git tree and one commit, then update main with `force:false` and `expected_sha`. Never create partial commits.

## Active task

The immediate engineering focus is the IPTV proxy rollback caller audit above. Main already includes errno-preserving Wi-Fi restart/stop paths, transactional MiniUPnP LAN identity preflight, bounded detached-daemon readiness/rollback grace, and UNKNOWN-preserving process inventory. The stale xupnpd work branch is not a merge candidate; inspect current-main callers and implement only a proven gap.

## Verification boundary

- Exact current main `528401226ce7946dd80eb54b3ba51e08a6c5fe09`: LLTD #52421733016 PASS; HTTPD #52421733100 PASS; service ESRCH race #52421732966 PASS; process inventory/lifecycle #52421733018 PASS.
- Wi-Fi source change is in current main; restart marker #52420251085 and radio-state #52419713051 passed on their respective ancestor SHAs, not on `528401226ce7946dd80eb54b3ba51e08a6c5fe09`.
- MiniUPnP production identity snapshot is in ancestor `24b31c64d0d5817a06e01b381c6a5bba8edb258c`; the exact-head process-lifecycle run passed the corrected owning-suite lookup.
- No local full firmware build is claimed. Firmware L3 requires Build, TRX verification and artifact upload on one exact production SHA. Physical-router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, immutable backup ref and exact-head Actions relevant to changed source/test commits. Record verified PASS/FAIL/PENDING transitions only. If checkpoint facts and the first action remain accurate, explicitly conclude that no file update or commit was needed. Never create a no-op commit.

# Cross-session execution mandate

Continue the same repository work across GPT conversations: recover once, then execute. Every logical source/test slice is one atomic main commit, built from one complete Git tree and advanced through a non-forced compare-and-swap with `expected_sha`. Before context exhaustion, finish the safe slice and record source/test commit SHA, tests, exact-SHA CI state and next concrete task. Do not ask the user what to do next.

## Continuity constraints

- Do not repeat startup-protocol recovery, branch comparison or completed source/test audits.
- Keep backup branch `72f4f157a084f8184b9597ca5bf334b8080e5807` untouched.
- Preserve first-error semantics, tri-state UNKNOWN handling, bounded rollback waits, process identity validation, fail-closed cleanup and firmware/kernel compatibility.
