## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main parent for this slice: `f8bdac52be4c810354d6869a6ebcbf206a051f65`; the change restores the primary errno after syslog diagnostics in the three shared listener/UPnP authorization gates. The prior LAN readiness errno fix is in `f8bdac52be4c810354d6869a6ebcbf206a051f65`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit are complete; do not repeat.
- XUPnPD process-group isolation: `1b67d60e4831ad9b9b34d7f79c70a89f48707d1c`; exact XUPnPD #52465838636, Process inventory/lifecycle #52465838422, NVRAM transaction audit #52465838471 and AI handoff #52465838587 PASS.
- Infosvr restart stale-errno fix: `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`; exact Infosvr packet/lifecycle #52465604210 and AI handoff #52465604266 PASS.
- Prior LAN bridge readiness errno fix: `f8bdac52be4c810354d6869a6ebcbf206a051f65`; its Process, Infosvr and XY-C1 exact-SHA workflows were pending/queued at the last poll. Its AI handoff workflow was also queued.
- XY-C1 #52465838584 on `1b67d60e4831ad9b9b34d7f79c70a89f48707d1c` had passed host regressions and was executing Build XY-C1 at the last poll; TRX verification and artifact upload remained pending. This is not evidence for later production source.
- Frozen branch must not be changed. Main-only work uses a complete Git tree and one atomic main commit per logical task, then a non-forced expected-SHA ref update. Never force push or create a work branch/PR.

## Active task

Restore errno after syslog in the common startup authorization gates.

- `services_protected_listener_start_status()`, `services_remote_listener_start_status()` and `services_upnp_start_authorization_status()` set `errno = status` before logging, but did not restore it afterward. Syslog may alter errno, so callers lose the primary firewall/mode authorization rejection reason.
- Restore the same status after `logmessage()`. The Process workflow source regression now checks exactly two status assignments and log → restore → return order for these three helpers plus the LAN bridge readiness helper fixed in the preceding commit.

## Verification boundary

- The preceding LAN helper change at `f8bdac52be4c810354d6869a6ebcbf206a051f65` had Infosvr packet/lifecycle #52466369419 IN_PROGRESS; Process #52466369788, XY-C1 #52466369874 and AI handoff #52466369833 were queued at last observation. Check any completed run, but these do not verify this follow-up SHA.
- This slice changes firmware production source. Its exact-head Process workflow, Infosvr and XY-C1 must be inspected after commit. L3 requires Build XY-C1, TRX verification and artifact upload all PASS on one identical production SHA.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Poll every push Action on the new main SHA, especially Process inventory/lifecycle and XY-C1. Verify that the source contract executes for all four errno-restoring authorization gates, and inspect exact-SHA Build XY-C1, TRX verification and artifact upload. Diagnose failures from logs. While independent Actions are pending, continue another separate caller-backed reliability defect. Do not repeat startup recovery or closed storage, wireless, firewall, IPv6, PPP and Optware audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect exact-SHA Actions. Continue across GPT conversations: recover once, then execute without repeating completed audits. Use one atomic main commit per logical source/test task: create all blobs, one complete tree and one commit, then update `main` non-forced with `expected_sha`. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
