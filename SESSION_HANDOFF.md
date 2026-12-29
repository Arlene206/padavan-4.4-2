## 2026-12-29 continuation checkpoint — current

## Current repository state

- Last meaningful source baseline before this slice: `7dc84e03aaf81e4c8a81486a680139795b380101` (`fix(timezone): preserve errno after diagnostics`). The timezone helpers restore errno after all eight syslog diagnostics, with matching source-order assertions in `scripts/check_timezone_env.py`.
- This main-only slice fixes `watchdog_start_probe_wait()`: it now restores the checked `service_wait_seconds()` failure errno after `logmessage()`. Both initial and retry readiness callers capture that preserved errno before rollback or further diagnostics. Added `scripts/check_watchdog_start_probe_errno.py` and integrated it into the watchdog push/pull_request workflow.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and archive preservation are complete; do not repeat them.
- Exact-head timezone #52469366591 on parent SHA `7dc84e03aaf81e4c8a81486a680139795b380101`, watchdog #52469366918, Process lifecycle umbrella #52469366663, Process inventory #52469366897, AI handoff #52469366627, and XY-C1 #52469366651 were queued at last observation. They do not validate the newer watchdog source commit.
- No same-SHA L3 firmware result is recorded for the current production source. The last historical same-SHA XY-C1 Build/TRX/artifact PASS remains #52462359324 on older source SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`; do not generalize it. Physical-router L4 is NOT VERIFIED.

## Active task

Validate the watchdog startup-wait errno fix on the newly pushed main SHA, then continue the P1 RC/PID 1 and service-lifecycle status-propagation queue.

- Regression checker: `scripts/check_watchdog_start_probe_errno.py`.
- Workflow: `.github/workflows/watchdog-signal-stability.yml`; push and pull_request path filters both include the checker.
- The checker verifies errno assignment before the diagnostic, restoration between log and return, and both initial/retry caller capture paths.

## Verification boundary

- The predecessor SHA `7dc84e03aaf81e4c8a81486a680139795b380101` had pending exact-head Actions listed above; timezone run #52469366591 remains relevant to the already-landed timezone fix only.
- Inspect newly triggered push runs by exact current `main` `head_sha`: watchdog signal, Process inventory/lifecycle, AI handoff, and XY-C1. L3 requires Build XY-C1, TRX verification, and artifact upload to PASS on one identical production SHA. Host CI alone is not L3.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, then inspect the new exact-head watchdog, Process inventory/lifecycle, AI handoff, and XY-C1 push runs. Ensure the new startup-wait errno checker actually executes; inspect failed job logs and repair any causal failure on `main`. Separately revisit timezone workflow #52469366591 on its exact parent SHA `7dc84e03aaf81e4c8a81486a680139795b380101`. Verify same-SHA XY-C1 Build, TRX verification, and artifact upload; do not claim L3/L4 without them. Continue a distinct caller-backed P1 RC/PID 1 or service-lifecycle defect while checks are pending.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise leave this file untouched and avoid a no-op commit.

# Cross-session execution mandate

Finish the current safe slice, commit it atomically, and inspect exact-SHA Actions. Startup recovery is once only. Use one complete Git tree and one commit per logical task; update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
