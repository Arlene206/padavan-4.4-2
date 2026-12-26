## 2026-12-26 — Handoff after SSH errno propagation

- Live main at handoff preparation: `11b05b534f5527ae583e0c3f7645b9ed7804a835`. Compare `4b72d60e` to live `main`: status=ahead, ahead_by=4, behind_by=0.
- Backup refs last read: refs/heads/backup/pre-plugin-overhaul-2026-11-14=72f4f157a084f8184b9597ca5bf334b8080e5807. No backup branch was modified.
- This session's final source commit: `4b72d60e54e1e702637c1f1aa416d11a1175e139` — `fix(sshd): preserve inventory errno across diagnostics` (parent `6ae8152fbfa03747e1b7aca6ff695e7e189e20ea`). It changes `trunk/user/rc/src/services.c` to restore saved process-inventory, stop-verification and timeout errno after diagnostics in SSH start/mode-switch/restart paths; `scripts/check_sshd_start_rollback.py` adds ordered source assertions; `dev_log.md` records the change.
- Exact push Actions queried for `4b72d60e54e1e702637c1f1aa416d11a1175e139`: 50 run(s); states {"queued":40,"cancelled":10}. This session did not confirm a complete all-green exact-SHA Actions set. Re-query the current live main SHA before deciding whether the SSH/Process inventory checks passed.
- Earlier same-session implementation commits include `05fb4bad` (RC timezone command result propagation), `c26032f` (errno-aware boot status helper), `edf6b78` (protected listener/VPN boot errno), `e52641b` (LLTD unlock errno), `bb8a589` (RStats unlock errno), `92fbdeb` (VPN lease/timeout errno), `41da7fe` (networkmap errno), `e6a30f0` (Crond/infosvr launch errno), and `4b72d60` (SSH process-inventory errno). Checker-only followups include `9bcdcf9`, `2594035`, `8edbc3a`, `5b31eb4`, `fea3c84`, and `e33f412`. These are commits on this multi-session development line; verify ancestry on live main if another session has rebased or moved the branch.
- Regression coverage added/updated: GNU89 service-start result policy tests, timezone result policy tests, and source-level integration contracts for Crond, networkmap, VPN, LLTD, RStats, SSH, and HTTPD/LAN boot paths. The recorded GNU89/ASan/UBSan policy binaries passed in earlier ancestor runs, but those results are not a substitute for exact live-head CI.
- No physical-router firmware boot, service lifecycle, or hardware acceptance test was performed by this session. An older XY-C1 ancestor build passed, but it does not validate these later source changes.

### Next task

1. Poll exact-SHA Actions for live main `11b05b534f5527ae583e0c3f7645b9ed7804a835`, especially SSH daemon rollback, Process lifecycle inventory, VPN, Crond/networkmap and XY-C1 firmware build. Inspect and fix any failing checker rather than assuming ancestor results apply.
2. Continue targeted errno-preservation review of RC lifecycle wrappers and their inner launch/rollback paths. The last broad text scan was heuristic and did not produce a verified additional defect; inspect candidate functions before changing code.
3. After each source fix, run regression(s), create one complete tree/commit, update main with `expected_sha` and `force:false`, then inspect Actions for that exact commit.

# Cross-session execution mandate

Continue as the same autonomous maintainer on live `main`. Recover repository state once per conversation, then implement concrete defects. Each logical task is one atomic main commit: create all blobs, one complete Git tree and one commit, then update `main` with `force=false` and `expected_sha`. Never force-push, create development branches or PRs, publish partial multi-file changes, or modify the frozen backup.

## Current repository state

### 2026-12-26 continuation checkpoint

- Current `main` parent before this documentation checkpoint: `c40234346d5bd7fce5bd1e0791259f3c20a52c2f`. Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not write to it.
- This session completed the WireGuard policy-routing and packet-mark cleanup fail-closed path. `wg_route_cleanup_mark()` now distinguishes grep no-match (status 1) from inspection errors (>1), and preserves route/rule/fwmark state when rule enumeration, ownership validation, or default-route inspection is inconclusive. Candidate selection likewise propagates route/rule probe errors. Regressions cover probe failures and retryable teardown.
- The follow-on WireGuard orphan-state regression initially exposed a test-fixture issue: the grep shim’s diagnostic event logging polluted the command-event fixture. The shim was reordered and diagnostic logging removed; the subsequent `main` descendant `c40234346d5bd7fce5bd1e0791259f3c20a52c2f` was observed with the WireGuard lifecycle workflow passing.
- Other implementation slices already in this branch include cgroup-v1 one-PID-per-write migration with error retention; strict service process snapshot shape validation (RUNNING requires a non-empty identity array; ABSENT requires no identities); and PID 1 SIGCHLD mask-restore fallback with workflow contract updated to match the helper.
- Exact-SHA CI still needs a fresh status read for the current head before the next code change. At the last observed poll, the Process lifecycle aggregate and XY-C1 firmware build were still running; do not report either as PASS based on an older SHA. Earlier relevant runs did pass: WireGuard lifecycle at `0fa08c06783fd30b6930c04567ac38793560d5eb`, Process lifecycle at `3890c6b303830753489e5afb36c2f3e50155dccc`, and wireless radio state at `4a1689f805b163457af7aa0a3a5ba92f4a609566`.
- No physical-router validation was performed. A successful XY-C1 Actions build is firmware/build validation only, not L4 hardware verification.


- Repository: `Arlene206/padavan-4.4-2`; development ref: `main`.
- The parent of this implementation/checkpoint is `964b9ed86b25839817f94be64f0ed5eea5d033b1`; fetch live `main` before any operation.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, recreate, rename, delete or develop from it.
- Legacy `work/*` refs are not workspaces. Closed PR #1 remains closed/unmerged; its valid AliDDNS work is already on main.
- Work loop: modify source, add focused regression, commit one complete Git tree, inspect Actions attached to that exact SHA. A PENDING run does not block independent work. Keep L3 (target firmware build, TRX verification and artifact) separate from L4 (physical router).

## Active task

The previous atomic implementation slices on cgroup-v1 task migration, WireGuard policy/packet-mark cleanup, process-snapshot shape validation, and PID 1 SIGCHLD mask-restore fallback are in the current branch ancestry. Do not repeat those audits. The most recent observed WireGuard lifecycle run passed on descendant `c40234346d5bd7fce5bd1e0791259f3c20a52c2f`; the Process aggregate and XY-C1 build were still pending at the last observed poll and must be checked against the current exact main SHA before further changes.

Next code task: resume the distinct P1 RC service-start result-propagation item from the roadmap. Trace one concrete `services.c` / `net_wan.c` startup caller through its helper, identify a status/error that can be lost or misclassified, then implement one narrow source fix and regression. Do not broaden into unrelated WAN/network review without a demonstrated caller-backed defect.

## Verification boundary

- Optware hook confinement: exact-8b1bd8 Process fail-closed #51958057743 and Storage Hotplug #51958057771 — SUCCESS.
- iNIC LAN/switch isolation: exact-4d5170 LAN bridge/wireless settle #51959169012 and RTL8367C VLAN apply #51959168946 — SUCCESS.
- Deferred callback marker product/test SHA `9bb7954149078c4619763e2985a92e8d507344bc`:
  - WAN interface teardown #51959493448 — SUCCESS; GNU89 ASan/UBSan marker policy regression and embedded contract passed.
  - WAN DHCP callback #51959493574 — SUCCESS.
  - Process inventory #51959493366, DNSMasq lifecycle #51959493357, router-mode NVRAM #51959493658, NVRAM transaction audit #51959493416, workflow-size #51959493553 and AI handoff #51959493362 — SUCCESS.
  - WAN route operation source-contract follow-up #51960318175 on descendant `a8b5d9a40a36e2c4b30343daeb7fe8a5579b42fa` — SUCCESS; both the standalone checker and embedded workflow contract now validate the managed callback identity.
  - Process inventory/lifecycle fail-closed #51960110031 on `a6519ada5b908e4906ce38310f39d1e198798b2a` — SUCCESS; this closes the stale iNIC failure-message assertion.
- Exact `a8b5d9a` push Actions: WAN route #51960318175, HTTPD #51960318151, AI handoff #51960318185, MiniUPnP select #51960318184, M-SEARCH #51960318166, UDP #51960318191, NFQUEUE #51960318334, options #51960318402, network/lease #51960318223, 802.1x #51960318219 and workflow-size #51960318196 — SUCCESS.
- XY-C1 firmware L3: Build XY-C1, TRX verification and artifact upload all completed SUCCESS on exact production-source SHA `9bb7954149078c4619763e2985a92e8d507344bc` in run #51959493608. Artifact #17916881445, `XY-C1-firmware-9bb7954149078c4619763e2985a92e8d507344bc`, 13,043,215 bytes. The run was still completing post-build ccache cleanup at last poll; all three required firmware steps had already succeeded. Descendant commits through `a8b5d9a` changed only checker/workflow/handoff/log files, not firmware production inputs; the exact-a8 XY run #51960318143 correctly skipped Build/TRX/artifact after its detector reported no firmware production input changed. Thus L3 is validated for the unchanged production tree; no physical-router L4 claim.
- No local firmware toolchain or physical router was available. GitHub Actions are the only claimed test execution evidence.


## Exact first action for the next GPT

1. Read the live `main` ref and frozen backup ref once; the backup must remain `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Check GitHub Actions for the exact live `main` SHA, especially Process lifecycle and XY-C1. Resolve any failure before relying on its result; do not infer status from an ancestor SHA.
3. Continue the P1 RC service-start result-propagation slice described above. Make one atomic source+test commit, verify local/CI checks, then continue.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, complete this check and leave an accurate first action for the next GPT. Before ending, compare live `main`, source/test baseline, exact-head Actions, validation boundary, unresolved blockers and the precise first action with this file. Inspect live repository state and record the meaningful engineering baseline, active task progress, exact-head CI state and validation boundary. If any next-session-critical fact is stale or changed, update this handoff in the same source/test milestone when possible. If every fact and the first action remain accurate, explicitly conclude the checkpoint with no file change and no commit. Keep `dev_log.md` newest-first, and update `REFACTOR_ROADMAP.md` only when module status, evidence or priority materially changes. Never create a docs-only commit merely to synchronize a SHA.
