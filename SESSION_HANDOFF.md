## 2026-12-24 session checkpoint

- Main at checkpoint creation: `d2c6f2ff6fd4230f88dbb6ff9c7052ecee9fb0c4`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (unchanged; do not write to it).
- Startup recovery and branch-state confirmation were completed earlier in this conversation. Do not repeat the repository-wide startup audit.

### Implemented during this work stream

- `ade56ae318545fbffba88dfe641aa4a974b7daae`: removed the duplicate `bridge_readiness_status` declaration in `restart_iptv_locked()` and added a source-contract regression.
- `2412b9173df7a6bc97c32af663d69090ee641524`: made Aria2/Transmission storage symlink test extraction whitespace-aware and guarded against sourcing command dispatchers.
- `70d3bb154cb4d5e33fa74d17bec528789861dff9`: separated the scoped daemon lifecycle lock from FD 9. Router Aria2/Transmission use the lock on FD 0, preserving FD 9 for their pinned removable-storage paths; daemon launch closes FD 0, not FD 9.
- `0d75ef53235f5c92e8828100ceb7008c0e8106fd`: corrected the expected reverse stop order for the S95 daemon hooks in the lifecycle regression.
- `d6a2d166c5b8edc72409d14fd6a79dfc38cd119c`: added a dispatcher-level Aria2/Transmission lifecycle test covering start, stop failure, restart short-circuit, busy-lock rejection, and inherited K95 lock ownership.
- `345c8bfbc149b7b03bd90b4117f3b07192faffeb`: fixed the Transmission NVRAM fail-closed test to stop extraction at `case "${1:-}" in`, before the argument-validation dispatcher.

### Validation status and honesty notes

- The current CI must be checked against the exact current main SHA after this handoff commit. Do not infer PASS from a queued or in-progress run.
- The `768ede58c2b9f666a39ee517ea65024be0e1209a` head had XY-C1 firmware validation, process-lifecycle, and Aria2-related Actions triggered. Their final outcomes were not conclusively recorded at this checkpoint; query the exact current SHA runs and inspect failed job logs before reporting.
- No local firmware build was run in this environment. Treat GitHub Actions as the firmware/build validation source.
- The FD 0/FD 9 distinction is intentional: FD 9 is reserved by the daemon controllers for pinned storage paths. Do not revert daemon launch redirection to `9>&-` or move the daemon lock back onto FD 9.

### First task for the next session

1. Fetch `main` and the frozen backup once; use the resulting main SHA as the only CI reference.
2. Check Actions for that exact SHA. Prioritize the Transmission `nvram_read_fail_closed.sh` and Aria2 process-identity/dispatcher checks after their extraction-boundary fixes. If any job fails, read its logs and fix the concrete failure; if pending, move to an independent task.
3. Confirm `.github/workflows/gpio-btn-lifecycle.yml` path filters include the GPIO source, signal-policy header, daemon-policy test, checker, and workflow itself for both push and pull request events. Amend only missing paths.
4. Continue the next still-open P1 item in `REFACTOR_ROADMAP.md`; do not re-audit tasks already listed as completed.

# SESSION HANDOFF — 2026-12-25

## Latest checkpoint — Repair exact-SHA lifecycle test harness failures

# Cross-session execution mandate

Continue autonomous work across ChatGPT conversations. Recover once, then execute; an audit is a means, not the default endpoint. Preserve live rotator progress. For each logical source or test fix, create all blobs, one complete tree, and one commit; publish one atomic main commit with a non-forced compare-and-swap against the live main SHA. Never force-push and never modify the frozen backup. Before context exhaustion, finish a safe slice, verify the exact commit SHA, inspect its Actions, and leave an accurate next action. Do not ask the user what to do next.

## Current repository state

- Current main: `768ede58c2b9f666a39ee517ea65024be0e1209a` (`test(aria2): guard NVRAM fixture dispatcher boundary`).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; still read-only and unchanged.
- Startup protocol and handoff recovery were already performed earlier in this continuous workflow; do not repeat completed audits. Refresh refs and inspect this handoff at the next session boundary.
- Current tree includes the test-only follow-ups below; no product firmware source was changed by these latest harness corrections.

## Active task

The latest bounded slice repaired test harnesses that had become stale after launchers added argument validation:

1. `1892e67556fb914026e7fbe376b4f4034ab8bbb5` — rewrote the Optware controller test's sed substitution so it matches the production lock-helper source line including its trailing failure guard.
2. `bc96627ce1ea3018eb73c9e11f9fcdb302c007f7` — removed duplicate Aria2/Transmission source paths from both push and pull-request filters in the Process lifecycle workflow.
3. `db6fbb7b7dac516d354ad685b8e141ea6b976252` — updated the Aria2 NVRAM fixture extraction boundary from the old `case "$1" in` dispatcher to the checked `case "${1:-}" in` dispatcher.
4. `345c8bfbc149b7b03bd90b4117f3b07192faffeb` — same extraction-boundary repair and explicit dispatcher-leak guard for Transmission.
5. `768ede58c2b9f666a39ee517ea65024be0e1209a` — added an explicit guard proving the Aria2 NVRAM function fixture excludes the argument-validation dispatcher.

Exact-SHA verification on current main:

- Process inventory and lifecycle fail-closed regression: run `51727128120`, exact head `768ede58c2b9f666a39ee517ea65024be0e1209a`, completed SUCCESS; all 152 steps passed, including Optware lock/controller regression (step 52), optional daemon status propagation (step 87), Transmission NVRAM fail-closed fixture (step 115), and XUPnPD PID-file generation gate (step 150).
- Process lifecycle inventory: run `51727127936`, exact same head, completed SUCCESS.
- XY-C1 firmware validation: run `51727127995`, exact same head, completed SUCCESS as a host-only run. Build XY-C1, TRX verification, and artifact upload were all SKIPPED; this is not firmware L3.
- Aria2 path-confinement build regression: run `51727128039`, exact same head, was IN_PROGRESS at `Configure and compile patched Aria2` (step 7); steps 1–6 passed and steps 8–9 were still pending. Poll this run before closing that verification item.
- Ancestor `db6fbb7b...` Aria2 path-confinement build run `51726623242` completed SUCCESS (11 successful steps). The current-head run is still needed for exact-SHA bookkeeping.
- The `db6f...` Process run `51726623156` failed only at the old Transmission NVRAM fixture boundary (step 115); `345c8...` corrected that fixture. Its own run `51727010606` was cancelled by the newer push before the relevant tests, so do not claim that run passed. The exact current-main Process run above passed step 115 and the full suite.
- The exact `768ede...` XY-C1 success has no firmware build evidence because the three firmware gates were skipped. No router hardware or physical L4 test is claimed.

## Verification boundary

- Current exact-main host Process regression and process inventory are PASS.
- Current exact-main Aria2 package compile/path-confinement build is still pending at step 7 on the last poll; no failure had been reported.
- Current exact-main XY-C1 workflow was host-only; Build/TRX/artifact did not run. No firmware L3 claim.
- Dedicated Aria2 and Transmission source/controller workflows previously passed on ancestor `0d75ef53235f5c92e8828100ceb7008c0e8106fd` (runs `51725833840` and `51725833825`); do not confuse those ancestor results with the current exact-head run.
- No physical-router L4 has been performed.

## Exact first action for the next GPT

1. Fetch live `main` and the frozen backup and verify this handoff's SHAs before writing.
2. Poll Aria2 path-confinement run `51727128039` for exact head `768ede58c2b9f666a39ee517ea65024be0e1209a`; inspect the job log if compile or link-check fails.
3. Then continue one distinct P1 service-lifecycle caller review, starting with the XUPnPD start/stop/restart path beyond the PID-file generation gate already covered by Process step 150. Reopen no completed Optware lock, Aria2/Transmission fixture, or wireless rollback audit without new evidence.
4. Keep fixes small and atomic, run the targeted regression and Actions attached to the resulting SHA, and update this handoff before context exhaustion.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: Every session MUST inspect live repository state, main and frozen backup refs, exact-head Actions, and the accuracy of this handoff before ending. The checkpoint is mandatory; a document edit is conditional. If the facts and first action remain accurate, do not create a no-op commit. Documentation must reflect observed evidence only.

