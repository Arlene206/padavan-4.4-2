## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main parent for this source slice: `1173da5346be1dfeec1da77e7c0c9ec68ad8aa12`; the change restores the bridge-readiness errno after syslog logging in the common LAN-bound service start gate.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit are complete; do not repeat.
- Infosvr restart stale-errno fix: `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`; exact Infosvr packet/lifecycle #52465604210 and AI handoff #52465604266 PASS. Process run #52465604379 was cancelled after the next main commit superseded it.
- XUPnPD process-group isolation fix: `1b67d60e4831ad9b9b34d7f79c70a89f48707d1c`. On that exact SHA, XUPnPD restart/PID generation #52465838636, Process inventory/lifecycle #52465838422 (job completed successfully), NVRAM transaction audit #52465838471 and AI handoff #52465838587 all PASSed.
- XY-C1 #52465838584 on `1b67d60e4831ad9b9b34d7f79c70a89f48707d1c` passed host regressions and was executing Build XY-C1 at the latest poll; TRX verification and artifact upload remained pending. This does not validate a later production SHA.
- Frozen branch must not be changed. Main-only work uses a complete Git tree and one atomic main commit per logical task, then a non-forced expected-SHA ref update. Never force push or create a work branch/PR.

## Active task

Preserve the errno contract in the common LAN-bound service start gate.

- `services_lan_bound_service_start_status()` computes a fail-closed `br0` readiness status and stores it in errno, but then calls `logmessage()` and returns without restoring errno. Syslog may alter errno, causing callers that capture errno to lose the exact readiness failure.
- Restore `errno = status` after logging and before return. The Process workflow's existing LAN start-status source contract now verifies both assignments and the log → restore → return ordering.

## Verification boundary

- The exact predecessor XUPnPD workflow on `1b67d60e4831ad9b9b34d7f79c70a89f48707d1c` passed XUPnPD, Process, NVRAM and AI handoff checks listed above.
- XY-C1 #52465838584 was at Build XY-C1 after firmware input detection, header staging and all host regression steps completed successfully; TRX verification and artifact upload were still pending.
- This slice changes firmware production source. Its exact-head Process workflow and XY-C1 must be inspected after commit. L3 requires Build XY-C1, TRX verification and artifact upload all PASS on the same production SHA.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Poll every push Action attached to the new main SHA, especially Process inventory/lifecycle, the common LAN startup source contract and XY-C1. Verify the new log → errno restore → return assertion. Inspect the Build XY-C1, TRX verification and artifact-upload steps on that exact SHA; diagnose failures from logs. While independent Actions remain pending, continue a separate caller-backed lifecycle or status-propagation defect. Do not repeat startup recovery or closed storage, wireless, firewall, IPv6, PPP or Optware audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect exact-SHA Actions. Continue across GPT conversations: recover once, then execute without repeating completed audits. Use one atomic main commit per logical source/test task: create all blobs, one complete tree and one commit, then update `main` non-forced with `expected_sha`. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
