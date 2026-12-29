## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main parent for this slice: `39ea6bf8db3ffe66c5814fb43a080ac823907467`; the change preserves LLTD PID-readiness and public lifecycle-lock errno across syslog diagnostics.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit are complete; do not repeat.
- XUPnPD process-group isolation fix: `1b67d60e4831ad9b9b34d7f79c70a89f48707d1c`; exact XUPnPD #52465838636, Process #52465838422, NVRAM #52465838471 and AI handoff #52465838587 PASS.
- Infosvr restart stale-errno fix: `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`; exact Infosvr packet/lifecycle #52465604210 and AI handoff #52465604266 PASS.
- Shared LAN readiness errno restoration #`f8bdac52be4c810354d6869a6ebcbf206a051f65`; protected/remote/UPnP authorization errno restoration #`ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b`; checked selector errno restoration #`000ade6212ae6abcc5f796f4ab28a7a6c0693978`; RStats errno restoration #`f0be6159bd31aed78128bce0459f4374b8dd0d9a`; klogd readiness errno restoration #`953f4501df18840f5d21a4d9e796ee4b2f2b00f9`; crond timezone errno restoration #`39ea6bf8db3ffe66c5814fb43a080ac823907467`. Their exact-SHA validations are pending where not previously recorded.
- On parent `39ea6bf8db3ffe66c5814fb43a080ac823907467`, Crond #52467100396, Logger #52467100624, XY-C1 #52467100712, AI handoff #52467100734 and LLTD #52467100811 were queued; Process inventory/lifecycle #52467100894 was pending; Infosvr #52467100390 was queued.
- Last recorded full XY-C1 L3 pass #52462359324 was on the older production SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`; all later source commits need same-SHA Build, TRX verification and artifact upload to claim L3.
- Frozen branch must not be changed. Main-only work uses complete Git trees and one atomic commit per logical task, followed by non-forced ref update with an expected parent SHA. Never force push or create a work branch/PR.

## Active task

Preserve LLTD readiness and lifecycle-lock errno across diagnostics.

- `start_lltd_enabled_unlocked()` logged non-retryable PID identity errors and PID-publication timeouts before returning/rollback. `start_lltd()`, `stop_lltd()` and `restart_lltd()` similarly logged lock-acquisition failures before returning.
- Restore the captured `start_errno`, `ETIMEDOUT` or `lock_status` after each `logmessage()`. The process-integration checker now verifies three readiness branches and all three public lock-failure paths. No retry budgets, process inventory authority or rollback decisions changed.

## Verification boundary

- Exact parent-SHA Crond #52467100396, Logger #52467100624, XY-C1 #52467100712, AI #52467100734 and LLTD #52467100811 were queued; Process #52467100894 pending; Infosvr #52467100390 queued. These are not validation for this newer source SHA.
- This change modifies production firmware source. The new exact-head LLTD and Process Actions plus XY-C1 Build, TRX verification and artifact upload must be inspected; L3 requires all three firmware steps to PASS on the same SHA.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Poll exact-SHA Actions for the new main SHA, especially LLTD lifecycle, Process inventory/lifecycle and XY-C1. Verify the added errno-order source assertions, inspect their job results, and confirm same-SHA Build XY-C1, TRX verification and artifact upload. Diagnose failures from job logs. While independent Actions remain pending, continue a separate concrete caller-backed lifecycle/status defect. Do not repeat startup recovery or closed storage, wireless, firewall, IPv6, PPP and Optware audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect exact-SHA Actions. Continue across GPT conversations: recover once, then execute without repeating completed audits. Use one atomic main commit per logical task: create all blobs, one complete tree and one commit, then update `main` non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
