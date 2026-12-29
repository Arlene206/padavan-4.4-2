## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main parent for this slice: `ba751b91c4d7600fd100496e56c385dddf512bd0`; this change preserves ttyd shell startup transaction errno after the failure diagnostic.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit are complete; do not repeat.
- Recent errno fixes:
  - Infosvr restart stale stop errno: `f131520b48de6ad5be5345cbdeeb550f5ad3dca8` (Infosvr #52465604210 PASS; AI handoff #52465604266 PASS).
  - LAN readiness: `f8bdac52be4c810354d6869a6ebcbf206a051f65`.
  - Protected/remote/UPnP listener authorization: `ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b`.
  - Checked enable selector: `000ade6212ae6abcc5f796f4ab28a7a6c0693978`.
  - RStats readiness and lifecycle locks: `f0be6159bd31aed78128bce0459f4374b8dd0d9a`.
  - klogd readiness: `953f4501df18840f5d21a4d9e796ee4b2f2b00f9`.
  - crond timezone: `39ea6bf8db3ffe66c5814fb43a080ac823907467`.
  - LLTD readiness and lock failures: `c13d68bc8bc3f14f3fe0f667d0f6b89e0e6713cb`.
  - Logger lock acquisition failures: `ba751b91c4d7600fd100496e56c385dddf512bd0`.
  Exact validations for later production SHAs remain pending unless stated.
- On parent `ba751b91c4d7600fd100496e56c385dddf512bd0`, Process #52467472202, LLTD #52467472311, XY-C1 #52467472500 and Logger #52467472462 were queued; AI handoff #52467472039 was pending.
- Last recorded full XY-C1 L3 pass remains #52462359324 on older production SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. Each later production SHA needs Build, TRX verification and artifact upload PASS on that identical SHA.
- Frozen branch remains untouched. Main-only work uses complete Git trees, one atomic commit per task and non-forced expected-parent updates. Never force push or create a work branch/PR.

## Active task

Preserve ttyd startup transaction errno after logging.

- `start_ttyd_with_mode()` had captured the shell helper failure errno, logged it and returned without restoring it. Syslog may replace errno before PID 1/callers capture it.
- Restore saved `start_errno` after the log. The process-integration source contract now checks capture → log → restore → return; shell-owned lifecycle serialization and rollback remain unchanged.

## Verification boundary

- Exact parent-SHA Process #52467472202, LLTD #52467472311, XY-C1 #52467472500 and Logger #52467472462 were queued; AI handoff #52467472039 was pending. These are not verification of this new source SHA.
- This production-source change needs exact-head Process regression and same-SHA XY-C1 Build, TRX verification and artifact upload. L3 requires all three firmware stages PASS on one SHA.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Poll exact-SHA Process, XY-C1 and AI handoff workflows for the new main SHA. Verify the ttyd capture → log → restore → return source assertion, then inspect Build XY-C1, TRX verification and artifact upload for that same SHA. Diagnose failures from logs. Continue a separate caller-backed status/lifecycle fix while unrelated Actions are pending. Do not repeat startup recovery or closed storage, wireless, firewall, IPv6, PPP and Optware audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect exact-SHA Actions. Continue across GPT conversations: recover once, then execute without repeating completed audits. Use one atomic main commit per logical task: create all blobs, one complete tree and one commit, then update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
