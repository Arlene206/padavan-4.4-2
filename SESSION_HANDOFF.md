## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main parent for this slice: `953f4501df18840f5d21a4d9e796ee4b2f2b00f9`; this change preserves the checked crond timezone setup error across the diagnostic log.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit are complete; do not repeat.
- XUPnPD process-group isolation fix: `1b67d60e4831ad9b9b34d7f79c70a89f48707d1c`; exact XUPnPD #52465838636, Process #52465838422, NVRAM #52465838471 and AI handoff #52465838587 PASS.
- Infosvr restart stale-errno fix: `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`; exact Infosvr packet/lifecycle #52465604210 and AI handoff #52465604266 PASS.
- LAN readiness errno restoration #`f8bdac52be4c810354d6869a6ebcbf206a051f65`; listener/UPnP authorization errno restoration #`ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b`; checked NVRAM selector errno restoration #`000ade6212ae6abcc5f796f4ab28a7a6c0693978`; RStats errno restoration #`f0be6159bd31aed78128bce0459f4374b8dd0d9a`; klogd errno restoration #`953f4501df18840f5d21a4d9e796ee4b2f2b00f9`. Their exact-SHA checks are pending where not already recorded.
- On `953f4501df18840f5d21a4d9e796ee4b2f2b00f9`, Process #52466992141 was pending; Crond #52466992054, Logger #52466992257, XY-C1 #52466992306 and AI handoff #52466992135 were queued.
- The last fully recorded XY-C1 L3 pass was #52462359324 on the older production SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`; later source commits require fresh Build, TRX and artifact success on one exact SHA.
- Frozen branch must not be changed. Main-only work uses one complete Git tree and one atomic main commit per logical task, then a non-forced expected-SHA ref update. Never force push or create a work branch/PR.

## Active task

Preserve crond timezone failure errno across diagnostics.

- `crond_prepare_timezone_unlocked()` set the concrete `crond_timezone_setup_status()` failure in errno, logged it, and returned without restoring it. Syslog may replace errno before PID 1 and restart callers capture it.
- Restore errno after `logmessage()`. The dedicated crond lifecycle checker now requires log → restore → return ordering, and the existing timezone policy test still verifies failed setup blocks startup.

## Verification boundary

- Exact-SHA Process, Crond, Logger, AI handoff and XY-C1 Actions for parent `953f4501df18840f5d21a4d9e796ee4b2f2b00f9` were pending/queued at the last poll. They do not verify this newer source SHA.
- This change modifies firmware production source. Inspect the exact-head Crond and Process regression results plus same-SHA XY-C1 Build, TRX verification and artifact upload. L3 requires all three firmware steps to PASS on one identical SHA.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Poll exact-SHA Actions for the new main SHA, especially Crond lifecycle and Process inventory/lifecycle. Verify the timezone errno source assertion and then inspect same-SHA XY-C1 Build, TRX verification and artifact upload. Diagnose any failures from job logs. While Actions remain pending, continue another concrete caller-backed lifecycle/status fix. Do not repeat startup recovery or closed storage, wireless, firewall, IPv6, PPP and Optware audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect exact-SHA Actions. Continue across GPT conversations: recover once, then execute without repeating completed audits. Use one atomic main commit per logical task: create all blobs, one complete tree and one commit, then update `main` non-forced with `expected_sha`. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
