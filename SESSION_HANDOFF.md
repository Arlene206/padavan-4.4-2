## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main parent for this slice: `000ade6212ae6abcc5f796f4ab28a7a6c0693978`; this change restores saved errno in RStats readiness and public lock-acquisition failure paths after syslog diagnostics.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit are complete; do not repeat.
- XUPnPD process-group isolation fix: `1b67d60e4831ad9b9b34d7f79c70a89f48707d1c`; exact XUPnPD #52465838636, Process #52465838422, NVRAM #52465838471 and AI handoff #52465838587 PASS.
- Infosvr restart stale-errno fix: `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`; exact Infosvr packet/lifecycle #52465604210 and AI handoff #52465604266 PASS.
- LAN readiness errno restoration #`f8bdac52be4c810354d6869a6ebcbf206a051f65`; shared protected-listener, remote-listener and UPnP authorization errno restoration #`ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b`; checked NVRAM enable-selector errno restoration #`000ade6212ae6abcc5f796f4ab28a7a6c0693978`. These each require exact-head regression/build verification before any L3 claim.
- On parent `000ade6212ae6abcc5f796f4ab28a7a6c0693978`, Process #52466733061, XY-C1 #52466733231, AI handoff #52466733109 and RStats-specific regression #52466732909 were queued; Infosvr #52466732611 was pending.
- XY-C1 #52465838584 on `1b67d60e4831ad9b9b34d7f79c70a89f48707d1c` was building after host tests; TRX verification and artifact upload were pending at last poll. This does not validate later production-source changes.
- Frozen branch must not be changed. Main-only work uses a complete Git tree and one atomic main commit per logical task, then a non-forced expected-SHA ref update. Never force push or create a work branch/PR.

## Active task

Preserve RStats lifecycle error codes across syslog.

- `start_rstats_enabled_unlocked()` returned a non-retryable PID identity error or readiness timeout for an already-running daemon after logging; `logmessage()` could clobber the errno it had just published.
- `notify_rstats_time()`, `stop_rstats()`, `start_rstats()` and `restart_rstats()` also logged lifecycle-lock acquisition failures and returned the saved status without restoring errno.
- Restore the captured value after diagnostics. The process-integration source checker now asserts all six log → restore → return sequences; RStats process-identity, PID-file and restart behavior is unchanged.

## Verification boundary

- Exact-head Process, RStats-specific, Infosvr and XY-C1 runs for the preceding source SHA `000ade6212ae6abcc5f796f4ab28a7a6c0693978` were queued/pending at the last poll. They do not verify this newer SHA.
- This slice changes production firmware source. Exact-head Process and RStats checks plus same-SHA XY-C1 Build, TRX verification and artifact upload must be inspected. L3 requires all three firmware steps to PASS on one identical source SHA.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Poll all push Actions for the new main SHA, especially Process inventory/lifecycle, RStats-specific regression, Infosvr and XY-C1. Check the source checker for all six RStats errno paths and inspect the corresponding logs if anything fails. Verify Build XY-C1, TRX verification and artifact upload on the same exact SHA. While unrelated Actions remain pending, continue another concrete caller-backed lifecycle/status defect. Do not repeat startup recovery or closed storage, wireless, firewall, IPv6, PPP and Optware audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect exact-SHA Actions. Continue across GPT conversations: recover once, then execute without repeating completed audits. Use one atomic main commit per logical source/test task: create all blobs, one complete tree and one commit, then update `main` non-forced with `expected_sha`. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
