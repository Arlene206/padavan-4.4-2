# Cross-session execution mandate

## Current repository state

- Live `main`: `879d64e403638632c0129e06e14b90741bff732d` (parent `c3e70006baf629a0c7cedc05fd7b74809bea4ce3`). Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not write to it.
- The production source tree at `879d64e` is identical to the production tree at `2f1e7eecdf46186d52ec8be9311c4bd42f919b64`: the compare from `2f1e7e` to `879d64e` contains only workflow, checker, roadmap, handoff and dev-log changes; no production C source changed. The four `notify_rc.h` changes in `2f1e7e` only add token-separating spaces to event macro definitions.
- L3 evidence: exact production-source SHA `2f1e7e` passed XY-C1 Build, TRX verification and artifact upload in run #53185931321. Artifact #18419853368, 13,099,245 bytes. Exact-head `879d64e` run #53187013720 succeeded as a host-only validation because no firmware production input changed; Build/TRX/artifact steps were skipped. The older full-build result applies because the production source tree is unchanged, but do not claim an artifact produced for `879d64e`. Physical-router L4 is NOT VERIFIED.
- Exact `879d64e` Actions: Wireless radio state #53187013703 PASS (including all manual radio/guest dispatch contracts); AI handoff docs #53187013780 PASS; workflow file-size guard #53187013705 PASS; HTTPD security #53187013745 PASS; XY-C1 host-only #53187013720 SUCCESS. No failing exact-head run was observed.
- Parent `c3e7000` results: WAN DHCP callback #53186862598 PASS; NVRAM transaction audit #53186862543 PASS; process inventory #53186862092 PASS; runtime NVRAM reset #53186862147 PASS; LAN bridge/wireless wait #53186862483 PASS; manual LAN resolver route #53186862073 PASS; WAN route #53186862139 PASS; DNSMasq #53186862556 PASS; Firewall Startup #53186862617 PASS; Samba share #53186862535 PASS; the remaining listed core regressions also passed. Wireless #53186862458 failed only at the stale GPIO callback source assertion, corrected on `879d64e`. DBDC builds #53186862417 completed successfully for both JCG-836PRO and JCG-Q10Pro. XY-C1 #53186862541 was still in progress at the last poll; recheck only if it matters to the current task.
- MiniDLNA notification-header dependency was added to its push/PR filters in `e0db48ee0ead74bbc328b079bd32bff5f8da3ce3`; MiniDLNA configuration snapshot run #53186344385 PASS on that exact workflow-change SHA.
- A stricter AP gateway cleanup experiment in `97b25d3` was fully reverted by `c3e7000`: legacy cleanup deliberately accepts historical abbreviated IPv4 route strings so older persisted routes remain removable. Do not reintroduce that gate without a compatibility-preserving design. Dedicated LAN route-failure and bridge/wireless checks passed on `c3e7000`.
- No local checkout/toolchain or physical router is available. GitHub-hosted tests and Actions are the available verification surface; never claim local compilation or L4 hardware testing.

## Active task

### Manual wireless controls are serialized through PID 1

- The production implementation routes radio power, radio enable and guest-enable controls from the short-lived `rc` applets and all six GPIO button callbacks through named `notify_rc_status()` events. PID 1 executes the checked operations and merges the result into its notification status. The old direct per-process driver restart/bridge mutation path is removed from those entry points.
- `2f1e7e` fixed four malformed macro separators; `4b2df87` aligned the guest-isolation checker with the queued guest aliases; `7d0e041` aligned the CLI operation/status checker; `879d64e` aligned the six GPIO callback checker. The latest exact wireless run #53187013703 passed. The corresponding contracts cover all 18 manual event definitions, 14 CLI aliases and six GPIO callback mappings.
- The next implementation slice is a caller-backed WAN DHCP/ZeroConf callback generation review, starting at `wan_interface_callback_status()`, `udhcpc_bound()`, `udhcpc_renew()` and `wan_dhcp_renew_state_snapshot()`. Determine whether a WAN configuration change between identity verification and lease-state snapshot can still allow a stale callback to mutate the active interface or NVRAM. Reproduce the interleaving with a deterministic policy/host regression before changing production code; do not presume a race from the separate helper calls alone.

## Verification boundary

- The exact current wireless checker and its full workflow PASS on `879d64e` (#53187013703). MiniDLNA header-trigger coverage PASS on `e0db48e` (#53186344385).
- The full XY-C1 Build/TRX/artifact proof is run #53185931321 on production source SHA `2f1e7e`, artifact #18419853368. Current `879d64e` adds no production source changes relative to that source tree. The `879d64e` XY-C1 run #53187013720 was host-only and did not produce a new firmware artifact.
- WAN DHCP callback failure #53186563545 from the older, reverted `97b25d3` attempt is superseded: the corresponding callback regression passed on `c3e7000` in #53186862598. Do not keep triaging the obsolete failure.
- No physical router L4 test has been performed. Keep the frozen backup unchanged.

## Exact first action for the next GPT

1. Read the current live `main` ref once and inspect only Actions relevant to the active callback slice; the last known head is `879d64e403638632c0129e06e14b90741bff732d`.
2. Trace `wan_interface_callback_status()` through `udhcpc_bound()` and `udhcpc_renew()`, including the lease snapshot and the transaction boundaries. Establish whether a stale callback can pass the identity gate and still apply/publish lease state from a later WAN configuration generation.
3. If a concrete interleaving is proven, add a deterministic regression, implement the smallest safe source fix, run focused host/Actions tests, atomically commit one complete tree and check the exact commit SHA. If not proven, record the negative result and move to another independent P1 caller.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, finish the active safe slice, verify its exact commit SHA and relevant Actions, inspect live `main` and the frozen backup ref, and leave the next task explicit. If no material fact changes, do not create a no-op documentation commit.

## Continuous execution rules

- One logical slice, one atomic main commit: create every changed blob, one complete Git tree, and one commit using the current main parent; then update `main` with the expected SHA and a non-forced compare-and-swap. Never publish per-file partial commits or force-push.
- A PENDING Action never blocks independent work. Diagnose FAIL from its job logs; use exact-head PASS only for the SHA that actually ran.
- Preserve the frozen backup and historical handoff archives byte-for-byte. Do not claim tests, commits, firmware artifacts or hardware checks that were not actually performed.
- Before context exhaustion, finish the current safe slice and leave the next GPT the exact first task, commit SHA, tests and CI state.
