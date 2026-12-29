## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main parent for this slice: `c13d68bc8bc3f14f3fe0f667d0f6b89e0e6713cb`; this change preserves logger lifecycle lock-acquisition errno after the startup/stop refusal diagnostics.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit are complete; do not repeat.
- XUPnPD process-group isolation: `1b67d60e4831ad9b9b34d7f79c70a89f48707d1c`; exact XUPnPD #52465838636, Process #52465838422, NVRAM #52465838471 and AI handoff #52465838587 PASS.
- Infosvr restart stale-errno: `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`; exact Infosvr #52465604210 and AI handoff #52465604266 PASS.
- Shared LAN readiness fix #`f8bdac52be4c810354d6869a6ebcbf206a051f65`; listener/UPnP authorization #`ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b`; checked selector #`000ade6212ae6abcc5f796f4ab28a7a6c0693978`; RStats #`f0be6159bd31aed78128bce0459f4374b8dd0d9a`; klogd #`953f4501df18840f5d21a4d9e796ee4b2f2b00f9`; crond #`39ea6bf8db3ffe66c5814fb43a080ac823907467`; LLTD #`c13d68bc8bc3f14f3fe0f667d0f6b89e0e6713cb`. Exact-SHA validations for the latest changes remain pending where not already explicitly reported.
- On `c13d68bc8bc3f14f3fe0f667d0f6b89e0e6713cb`, LLTD #52467358260, Process #52467358337, XY-C1 #52467358262, Crond #52467357749, Logger #52467358300 and AI handoff #52467357489 were queued at last poll.
- The last recorded full XY-C1 L3 pass remains #52462359324 on older production SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`; every subsequent production change needs fresh Build, TRX and artifact PASS on one exact SHA.
- Frozen branch stays untouched. Main-only work uses complete Git trees, one atomic commit per task, and non-forced expected-parent ref updates. Never force push or create a work branch/PR.

## Active task

Preserve logger lifecycle-lock errno after diagnostics.

- `start_logger()` and `stop_logger()` captured lock-acquisition errno, logged a refusal and returned without restoring it. Syslog may clobber errno.
- Restore the saved lock status after each diagnostic. The dedicated logger lifecycle checker verifies both log → restore → return branches. The syslogd/klogd child wrappers have no logging on their lock-failure branch and need no change.

## Verification boundary

- Exact parent-SHA LLTD #52467358260, Process #52467358337, XY-C1 #52467358262, Crond #52467357749, Logger #52467358300 and AI handoff #52467357489 were queued at last poll. These do not validate this new source SHA.
- This slice changes firmware production source. Inspect exact-head Logger and Process checks, then same-SHA XY-C1 Build, TRX verification and artifact upload. L3 requires all three firmware stages to PASS on one identical SHA.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Poll exact-SHA Logger, Process, LLTD and XY-C1 Actions on the new main SHA. Confirm the logger source checker asserts both public lock-failure errno paths and inspect the GNU89 ASan/UBSan lock regression. Confirm Build XY-C1, TRX verification and artifact upload all refer to that same SHA. Diagnose any failures. While unrelated workflows are pending, continue another concrete caller-backed lifecycle/status repair. Do not repeat startup recovery or closed storage, wireless, firewall, IPv6, PPP and Optware audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect exact-SHA Actions. Continue across GPT conversations: recover once, then execute without repeating completed audits. Use one atomic main commit per logical task: create all blobs, one complete tree and one commit, then update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
