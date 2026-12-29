## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main parent for this slice: `ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b`; this change preserves checked NVRAM enable-selector errno after the shared helper logs the failure.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit are complete; do not repeat.
- XUPnPD process-group isolation fix: `1b67d60e4831ad9b9b34d7f79c70a89f48707d1c`; exact XUPnPD #52465838636, Process inventory/lifecycle #52465838422, NVRAM transaction audit #52465838471 and AI handoff #52465838587 PASS.
- Infosvr restart stale-errno fix: `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`; exact Infosvr packet/lifecycle #52465604210 and AI handoff #52465604266 PASS.
- LAN readiness errno restoration: `f8bdac52be4c810354d6869a6ebcbf206a051f65`; three shared authorization errno restorations: `ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b`. At the latest exact-SHA poll for ba27, Process #52466515286, XY-C1 #52466514953, Infosvr #52466515134 and AI handoff #52466515168 were queued.
- XY-C1 #52465838584 on `1b67d60e4831ad9b9b34d7f79c70a89f48707d1c` had passed host regressions and was executing Build XY-C1; TRX verification and artifact upload were pending at last poll. This is not evidence for later production source.
- Frozen branch must not be changed. Main-only work uses a complete Git tree and one atomic main commit per logical task, then a non-forced expected-SHA ref update. Never force push or create a work branch/PR.

## Active task

Preserve errno in the shared checked service-selector preflight.

- `service_enabled_mode_status()` returns a concrete checked-NVRAM failure and sets errno, then calls `logmessage()` without restoring it. Syslog may overwrite errno, so callers lose the original enable-setting read failure.
- Restore errno after the diagnostic via `rc_service_lifecycle_restore_errno(status)`. The process integration checker now verifies the required order, and the existing GNU89 helper regression covers errno restoration.

## Verification boundary

- Exact-head Process, Infosvr and XY-C1 workflows for `ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b` were queued at the last poll; the AI handoff workflow was also queued. Recheck them, but none validate this newer source SHA.
- This slice changes firmware production source. Its exact-head Process workflow and XY-C1 must be inspected after commit. L3 requires Build XY-C1, TRX verification and artifact upload all PASS on the same production SHA.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Poll the exact-SHA Actions for the new main commit, especially Process inventory/lifecycle and XY-C1. Confirm the integration checker exercises `service_enabled_mode_status()` and the existing status regression passes. Inspect same-SHA Build XY-C1, TRX verification and artifact upload; diagnose failures from logs. While unrelated Actions are pending, continue another concrete caller-backed lifecycle/status fix. Do not repeat startup recovery or closed storage, wireless, firewall, IPv6, PPP and Optware audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect exact-SHA Actions. Continue across GPT conversations: recover once, then execute without repeating completed audits. Use one atomic main commit per logical source/test task: create all blobs, one complete tree and one commit, then update `main` non-forced with `expected_sha`. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
