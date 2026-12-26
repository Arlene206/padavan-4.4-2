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

The deferred WAN DHCP callback-marker defect and iNIC switch-isolation result-loss defect are closed and exact-host-validated:

- `deferred_wan_connect()` now recognizes an active `SCRIPT_UDHCPC_WAN` callback only when the object is the exact effective-UID-owned `/sbin/rc` symlink. Missing path permits reconnect; a regular file, foreign symlink or lookup error cannot silently suppress deferred WAN startup or consume its retry deadline. The GNU89 regression covers absent, planted regular file, exact symlink, wrong target, invalid state and null output.
- When the iNIC isolation reset is required, its backend failure is returned (positive errno preserved, negative errno-style result normalized to `EIO`) and WAN forwarding restoration remains fail-closed.
- The WAN route workflow's embedded source contract and standalone checker now both validate the managed callback identity/order; the process-lifecycle workflow expects the required iNIC reset failure diagnostic.
- Earlier verified areas remain closed absent new evidence: Optware hook target confinement/revoke lifecycle, PID-file/procfs identity, WireGuard connmark ownership.

The next development slice is a distinct P1 RC/PID 1 startup-result or network/wireless/router-state defect. Recent review of `init_router()`, `start_services_once()` and the PID 1 readiness aggregation did not establish a new defect; do not change those paths without a reproducible missing status gate or contradictory state transition.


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

1. Fetch live `main` and verify the completed exact-head runs above remain the latest relevant results. Do not rerun closed Optware, iNIC isolation, deferred callback-marker or checker-only fixes absent fresh evidence.
2. Start a distinct caller-backed P1 investigation from `REFACTOR_ROADMAP.md`, prioritizing RC/PID 1 startup-result propagation or network/wireless/router-state consistency. Trace producer → caller → state transition and add a focused regression before changing source; avoid repeating the already reviewed `init_router()` aggregation unless a concrete missing gate is found.
3. Preserve the L3 baseline: production tree `9bb7954149078c4619763e2985a92e8d507344bc` has Build/TRX/artifact PASS (artifact #17916881445). Any new firmware-input modification requires a new same-SHA L3 cycle; router L4 remains unverified.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, complete this check and leave an accurate first action for the next GPT. Before ending, compare live `main`, source/test baseline, exact-head Actions, validation boundary, unresolved blockers and the precise first action with this file. Inspect live repository state and record the meaningful engineering baseline, active task progress, exact-head CI state and validation boundary. If any next-session-critical fact is stale or changed, update this handoff in the same source/test milestone when possible. If every fact and the first action remain accurate, explicitly conclude the checkpoint with no file change and no commit. Keep `dev_log.md` newest-first, and update `REFACTOR_ROADMAP.md` only when module status, evidence or priority materially changes. Never create a docs-only commit merely to synchronize a SHA.
