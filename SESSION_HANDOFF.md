## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main parent for this slice: `f0be6159bd31aed78128bce0459f4374b8dd0d9a`; this change preserves the klogd readiness failure errno after diagnostics for an attached daemon and a daemon launched by the current call.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit are complete; do not repeat.
- XUPnPD process-group isolation fix: `1b67d60e4831ad9b9b34d7f79c70a89f48707d1c`; exact XUPnPD #52465838636, Process #52465838422, NVRAM #52465838471 and AI handoff #52465838587 PASS.
- Infosvr restart stale-errno fix: `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`; exact Infosvr packet/lifecycle #52465604210 and AI handoff #52465604266 PASS.
- LAN readiness errno restoration #`f8bdac52be4c810354d6869a6ebcbf206a051f65`; protected/remote/UPnP authorization errno restoration #`ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b`; checked NVRAM enable-selector errno restoration #`000ade6212ae6abcc5f796f4ab28a7a6c0693978`; RStats lifecycle errno restoration #`f0be6159bd31aed78128bce0459f4374b8dd0d9a`. Exact-head verification for these latest source changes remains pending where not recorded.
- At the last exact-SHA poll on `f0be6159bd31aed78128bce0459f4374b8dd0d9a`, Process #52466877968, Logger #52466878111, XY-C1 #52466878059, AI handoff #52466878255, Infosvr #52466878201 and RStats #52466878006 were queued.
- Earlier XY-C1 #52465838584 on `1b67d60e4831ad9b9b34d7f79c70a89f48707d1c` had passed host tests and was building; later firmware changes require a new same-SHA Build/TRX/artifact pass for L3.
- Frozen branch must not be changed. Main-only work uses a complete Git tree and one atomic main commit per logical task, then a non-forced expected-SHA ref update. Never force push or create a work branch/PR.

## Active task

Preserve klogd readiness errno across syslog.

- `start_klogd_unlocked()` may return a non-retryable PID-identity failure or timeout for an already-running daemon. It logged `start_errno`/`ETIMEDOUT` before returning, without restoring errno; the post-launch timeout also logged before rollback.
- Restore the same error after each diagnostic. The process-integration source checker now verifies the three affected error paths and their order. No probe budget or rollback behavior changed.

## Verification boundary

- The exact parent actions for `f0be6159bd31aed78128bce0459f4374b8dd0d9a` were queued at the last poll. They do not validate this new klogd slice.
- This is a production-source change. Exact-head Process/Logger checks and same-SHA XY-C1 Build, TRX verification and artifact upload must be inspected. L3 requires all firmware steps to PASS on one identical source SHA.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Poll exact-SHA Actions for the new main SHA, especially Process inventory/lifecycle and Logger/klogd. Confirm the three klogd errno-preservation assertions and inspect XY-C1 Build, TRX verification and artifact upload on the same SHA. Diagnose any failures from job logs. While independent Actions remain pending, continue another caller-backed lifecycle/status fix. Do not repeat startup recovery or closed storage, wireless, firewall, IPv6, PPP and Optware audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect exact-SHA Actions. Continue across GPT conversations: recover once, then execute without repeating completed audits. Use one atomic main commit per logical source/test task: create all blobs, one complete tree and one commit, then update `main` non-forced with `expected_sha`. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
