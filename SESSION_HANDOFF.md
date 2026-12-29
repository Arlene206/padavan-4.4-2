# Cross-session execution mandate

Continue development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent of this checkpoint: `fa57fb93cd1ec59b41d234c484d0798248638391` (`fix(wan): preserve IPTV startup failure errno`). Read the containing checkpoint commit from live `main`; never assume this parent is still HEAD.
- Main is the only development branch. Fetch it before every write, create the complete Git tree/commit atomically, and advance with `force:false` plus the fetched SHA as `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It remains immutable.
- PR #1 is closed; its valid CA trust-store change is present in main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- The WDS first-error startup/rollback slice is implemented for both radio bands. Each configured VIF is attempted, the first normalized interface-UP or bridge-attach failure is retained, cleanup preserves its own first error, and the public result restores the primary errno.
- WDS bridge-only locals are conditionally declared for non-RT3352-MII builds. Host policy/source contracts passed on the current descendants. XY-C1 and DBDC Build/TRX/artifact runs passed for the WDS product-source commit `722edf694c34b7af28f232c0923a3ffe37c58e18`; this is evidence for that firmware source tree, not automatically for later unrelated product-source changes.
- The subsequent WAN slice fixes a real status/errno gap: `start_wan_internal()` now clears errno before `launch_viptv_wan()`, captures a first negative `-1/errno` failure immediately, and still continues independent core-WAN startup work. The regression covers ENETDOWN retention across later errno clobbering and EIO fallback.
- This checkpoint also corrects a source-contract false failure: the IPTV errno-capture call spans multiple source lines. `check_modem_wan_start_status.py` now compares normalized C tokens for call → capture → status merge → diagnostic order. No production source behavior is changed by this checker correction.

## Verification boundary

- Parent SHA `fa57fb93cd1ec59b41d234c484d0798248638391` exact push evidence:
  - WAN DHCP callback #52564395797: PASS.
  - WAN route status #52564395843: PASS.
  - WAN interface teardown #52564395860, WAN IPv4 connectivity #52564396100, AP-client association #52564395990, AP/router checked consumers #52564395793, Wireless radio state #52564395729, and AI handoff documentation #52564395635: PASS.
  - Firewall Startup #52564396051 and USB modem identity #52564395761: FAIL at the same IPTV source-contract line 885, after their earlier policy/source checks passed. The checker correction is in this checkpoint; both must be re-run against its exact SHA.
  - XY-C1 #52564395766 and DBDC #52564396344: IN_PROGRESS at the last poll. Process inventory/lifecycle and NVRAM audits also had in-progress runs. Poll exact-head results; do not wait idly while independent work is available.
- The WDS production source change had exact XY-C1 and DBDC Build/TRX/artifact PASS on SHA `722edf694c34b7af28f232c0923a3ffe37c58e18`. The later IPTV production change at `fa57fb9` requires a fresh same-SHA XY-C1 Build, TRX verification and artifact upload before L3 can be claimed for that combined tree.
- No physical-router L4 validation is claimed. No local full checkout/toolchain was available in the prior pass.

## Exact first action for the next GPT

1. Fetch live `main` and poll all push Actions for the checkpoint's exact SHA. Confirm the Firewall Startup and USB modem checks now pass; inspect any failure logs before editing.
2. Check XY-C1 Build, TRX verification and artifact upload for one identical production SHA; keep L3 separate from host L2 and physical-router L4.
3. Continue the P1 network/WAN/router-state review from the current source. Follow status-returning callers and preserve first errno through independent cleanup/logging; do not repeat closed APCLI/AP/WDS or VPN callback work without new evidence.
4. Continue distinct RC/PID 1 and service-lifecycle defects from the roadmap. Reopen a completed slice only when a new caller-backed defect is demonstrated.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
