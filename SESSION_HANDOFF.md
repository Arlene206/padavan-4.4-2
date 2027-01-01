# Cross-session execution mandate

## Current repository state

- Live `main` before the stop-probe follow-up: `29a5c177dddfd85f6ff05950785120c4a5292cdf`; this source/policy regression/handoff update is committed as THIS COMMIT. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Exact `29a5c17` Actions PASS: service lifecycle ESRCH race #53191849244 (GNU89 + ASan/UBSan); watchdog signal lifecycle #53191849160; process lifecycle inventory #53191849444; process inventory/fail-closed #53191849199; NVRAM transaction audit #53191849596; MiniUPnP #53191849309/#49334/#49289/#49282/#49253/#49177; 802.1x #53191849263; AP/router mode #53191849295; HTTPD authentication #53191849163; AI handoff docs #53191849469. XY-C1 Firmware Validation #53191849281 completed SUCCESS, but its run uploaded no artifact (artifact list empty), so do not claim a current TRX/artifact or full L3 firmware evidence from that run.
- The notification race is fixed by `12efbf5` with test-harness correction `29a5c17`. New source review found the analogous stop-wait probe window, now addressed in THIS COMMIT: when the first wait scan is absent, all originally captured PIDs are validated absent, but a new same-name PID appears during that validation, the old probe could return STOPPED without a final selector rescan.
- No local checkout/toolchain or physical router is available. Frozen backup remains unchanged. No current-source firmware artifact or physical L4 result is claimed.

## Active task

### Fence same-name process replacement during stop-wait absence validation

- `service_lifecycle_probe_targets()` took a process-name/PID-file inventory; when it was ABSENT, it validated every identity captured at stop start. But after the final original PID returned ABSENT, it did not rescan the selector. A same-name replacement published during those identity validations could therefore be missed and allow `service_lifecycle_wait_for_exit()` to return STOPPED.
- THIS COMMIT performs a fresh tri-state selector scan after all captured identities for a target validate absent. A newly discovered identity outside the original target set returns CHANGED/EAGAIN; a contradictory reappearance of an original identity returns UNKNOWN/EAGAIN; UNKNOWN/malformed inventory remains fail-closed. Targets with zero captured identities are also rechecked before a STOPPED result.
- Added a deterministic fake-ops interleaving: capture PID A, make the wait scan empty, publish PID B during validation of A, and require CHANGED/EAGAIN rather than STOPPED. The GNU89/ASan/UBSan ESRCH workflow now asserts that this regression is registered.
- Next: inspect exact-SHA Actions for THIS COMMIT; if PASS, continue a separate boot/service-result propagation or network-state slice from the roadmap.

## Verification boundary

- Parent `29a5c177dddfd85f6ff05950785120c4a5292cdf` exact Actions PASS: service ESRCH race #53191849244, watchdog #53191849160, process inventory #53191849444, process inventory/fail-closed #53191849199, NVRAM transaction audit #53191849596, MiniUPnP #53191849309/#49334/#49289/#49282/#49253/#49177, 802.1x #53191849263, AP/router #53191849295, HTTPD #53191849163, and AI docs #53191849469.
- XY-C1 Firmware Validation #53191849281 completed SUCCESS, but `fetch_workflow_run_artifacts` returned an empty list. Treat it as a passed CI validation job only; no downloadable current-source TRX/artifact was established, so L3 production-firmware artifact evidence remains unverified.
- THIS COMMIT's source, GNU89 fake-ops regression and static workflow contract have not yet executed on its own exact SHA. No local compiler or physical router is available. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch push Actions for THIS COMMIT and inspect the exact `service-lifecycle-esrch-race` compile/test job. It must pass the new stop-probe replacement regression under GNU89, ASan and UBSan.
2. Confirm process lifecycle inventory/fail-closed and other source-dependent workflows against THIS COMMIT's `head_sha`; diagnose failures from job logs.
3. If all PASS, continue P1 RC/PID 1 startup-result propagation from `REFACTOR_ROADMAP.md`, starting with a concrete caller whose optional/fatal prerequisite or cleanup result may be lost; avoid duplicating already closed work.
4. Keep validation honest: no current-source downloadable XY-C1 TRX/artifact or physical-router L4 result is available.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, finish the active safe slice, verify its exact commit SHA and relevant Actions, inspect live `main` and the frozen backup ref, and leave the next task explicit. If no material fact changes, do not create a no-op documentation commit.

## Continuous execution rules

- One logical slice, one atomic main commit: create every changed blob, one complete Git tree, and one commit using the current main parent; then update `main` with the expected SHA and a non-forced compare-and-swap. Never publish per-file partial commits or force-push.
- A PENDING Action never blocks independent work. Diagnose FAIL from its job logs; use exact-head PASS only for the SHA that actually ran.
- Preserve the frozen backup and historical handoff archives byte-for-byte. Do not claim tests, commits, firmware artifacts or hardware checks that were not actually performed.
- Before context exhaustion, finish the current safe slice and leave the next GPT the exact first task, commit SHA, tests and CI state.
