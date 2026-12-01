# Current handoff — 2026-12-01

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Main parent for this handoff refresh: `a85468d1c47c2ef67a3223f593b307284ee213d3` (`test(nfsd): finish mid-stop mount race regression`).
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify.
- Startup protocol/handoff recovery was completed once. Do not repeat broad completed audits.

## Active task
- **NFS daemon stop safety.** The parent preflights reserved pseudo-filesystem mountpoints at stop entry and before export withdrawal. THIS COMMIT adds ownership checks after PID snapshots, between TERM/SIGINT and TERM/KILL calls, inside PID-bound signal iteration, and before export withdrawal. UNKNOWN or conflicting inventory blocks subsequent daemon signals and export/unmount mutations.
- The lifecycle regression replaces the nfsd mount during the first TERM while both daemon identities remain live; it checks no later signal occurs and export/client state remains untouched.
- The XY-C1 firmware push path filter now explicitly includes production runtime script `trunk/user/nfs-utils/nfsd.sh`, with a detector regression.

## Verification boundary
- Main parent for THIS COMMIT: `bf16aced7e16a77c4d0e74a5d4a31cad9e467333` (`test(nfsd): correct mount-race fixture newlines`).
- Frozen backup branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807` (unchanged).
- NFS lifecycle exact-head run(s) for `bf16aced7e16a77c4d0e74a5d4a31cad9e467333`: #46561512284 success.
- AI handoff documentation exact-head run(s) for `bf16aced7e16a77c4d0e74a5d4a31cad9e467333`: #46561512349 success.
- XY-C1 production validation #46559599628 PASS on exact runtime-source SHA `c59d57b9b6371cc0ee872fde58cf8ae766a8ae92`; Build XY-C1, TRX verification and artifact upload succeeded. Artifact `XY-C1-firmware-c59d57b9b6371cc0ee872fde58cf8ae766a8ae92` (12,879,614 bytes). This is not hardware L4 validation.
- Current NFS stop-race scope: tri-state inventory revalidation before/between daemon signal groups and per PID; both rpc_pipefs and nfsd mount replacement regressions; fixture printf newline escapes corrected. The relevant exact-head NFS and AI documentation checks are PASS. No local shell test or target hardware run is claimed.

## Exact first action for the next GPT
1. Continue from live `main`; no need to re-audit NFS start preflight, signal-boundary fix or MTK rollback work.
2. Investigate FRP paired config publication only for a concrete uncovered failure mode; source already has staged pair publication/rollback and bounded daemon stop logic. Add a narrowly scoped regression with a deterministic injected failure before changing production code.
3. Continue to another independent userland stability/security slice if FRP review finds no concrete defect. Keep atomic source/test commits and exact-SHA Actions checks.

## Mandatory handoff checkpoint
The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. Relevant exact-head Actions changing from PENDING to PASS/FAIL are checkpoint facts. If all facts and the next action remain accurate, explicitly conclude the check with no file change and no commit.

## Constraints
- Keep the frozen backup branch read-only.
- Never force-push or publish a partial multi-file commit.
- Use all blobs, one complete Git tree and one atomic main commit parented to refreshed main; update with `force:false` and `expected_sha`.
- Never infer PASS from PENDING/CANCELLED. Do not claim local tests/builds not run.

# Cross-session execution mandate
Continue the same implementation stream across GPT conversations. For every logical change, create all blobs, one complete Git tree and one atomic main commit parented to live main; update main using `force:false` with `expected_sha`. Before context exhaustion, finish a safe slice, verify exact-SHA Actions, and leave the next GPT a precise first action. Do not ask the user what to do next.


 "$COMMAND_LOG"` test line. Diagnose any remaining shell/test/source-contract failures.
2. Inspect XY-C1 #46559599628 on production source SHA `c59d57b9b6371cc0ee872fde58cf8ae766a8ae92`; its NFS runtime script trigger was added there. Build, TRX verification and artifact upload must all pass on that same production SHA before L3 is claimed.
3. Continue an independent stability/security slice if any workflow is pending; do not repeat NFS startup preflight or MTK rollback review.

## Mandatory handoff checkpoint
The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. Relevant exact-head Actions changing from PENDING to PASS/FAIL are checkpoint facts. If all facts and the next action remain accurate, explicitly conclude the check with no file change and no commit.

## Constraints
- Keep the frozen backup branch read-only.
- Never force-push or publish a partial multi-file commit.
- Use all blobs, one complete Git tree and one atomic main commit parented to refreshed main; update with `force:false` and `expected_sha`.
- Never infer PASS from PENDING/CANCELLED. Do not claim local tests/builds not run.

# Cross-session execution mandate
Continue the same implementation stream across GPT conversations. For every logical change, create all blobs, one complete Git tree and one atomic main commit parented to live main; update main using `force:false` with `expected_sha`. Before context exhaustion, finish a safe slice, verify exact-SHA Actions, and leave the next GPT a precise first action. Do not ask the user what to do next.


