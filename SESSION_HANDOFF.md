# Current handoff — 2026-12-01

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Main parent for this handoff refresh: `61846867625ead993a005fd9d0751452d5aa90b2` (`fix(switch): propagate cascaded MT7620 VLAN failures`).
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify.
- Startup protocol/handoff recovery was completed once. Do not repeat broad completed audits.

## Active task
- **NFS daemon stop safety.** The parent preflights reserved pseudo-filesystem mountpoints at stop entry and before export withdrawal. THIS COMMIT adds ownership checks after PID snapshots, between TERM/SIGINT and TERM/KILL calls, inside PID-bound signal iteration, and before export withdrawal. UNKNOWN or conflicting inventory blocks subsequent daemon signals and export/unmount mutations.
- The lifecycle regression replaces the nfsd mount during the first TERM while both daemon identities remain live; it checks no later signal occurs and export/client state remains untouched.
- The XY-C1 firmware push path filter now explicitly includes production runtime script `trunk/user/nfs-utils/nfsd.sh`, with a detector regression.

## Verification boundary
- Main parent for THIS COMMIT: `61846867625ead993a005fd9d0751452d5aa90b2` (`fix(switch): propagate cascaded MT7620 VLAN failures`).
- Frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only).
- The unchanged NFS source/test baseline has exact-head NFS lifecycle #46558496779 PASS on `a82dc1898c017efb877fda9ca7f825dd33a77c9d`; no NFS runtime path changed in parent `61846867625ead993a005fd9d0751452d5aa90b2`. Parent AI handoff check #46558877283 PASS on `61846867625ead993a005fd9d0751452d5aa90b2`.
- Parent XY-C1 validation #46558877323 was PENDING on `61846867625ead993a005fd9d0751452d5aa90b2` for MTK source changes; this run is not validation of THIS COMMIT.
- THIS COMMIT changes NFS runtime, its lifecycle checker and XY-C1 push path filter. Exact-head NFS lifecycle, AI handoff and XY-C1 Build/TRX/artifact runs are required; pending at commit creation. No local shell regression, target build, TRX inspection or physical-router L4 validation is claimed.

## Exact first action for the next GPT
1. Refresh live `main`; inspect NFS, AI handoff and XY-C1 Actions whose `head_sha` exactly equals THIS COMMIT. Diagnose failures; require Build, TRX verification and artifact upload to pass on the same SHA before claiming L3.
2. If XY-C1 is pending, continue an independent stability/security implementation slice rather than waiting; revisit its exact-SHA result at the next checkpoint.
3. Continue the stability/security queue without repeating completed NFS startup preflight or MTK rollback review.

## Mandatory handoff checkpoint
The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. Relevant exact-head Actions changing from PENDING to PASS/FAIL are checkpoint facts. If all facts and the next action remain accurate, explicitly conclude the check with no file change and no commit.

## Constraints
- Keep the frozen backup branch read-only.
- Never force-push or publish a partial multi-file commit.
- Use all blobs, one complete Git tree and one atomic main commit parented to refreshed main; update with `force:false` and `expected_sha`.
- Never infer PASS from PENDING/CANCELLED. Do not claim local tests/builds not run.

# Cross-session execution mandate
Continue the same implementation stream across GPT conversations. For every logical change, create all blobs, one complete Git tree and one atomic main commit parented to live main; update main using `force:false` with `expected_sha`. Before context exhaustion, finish a safe slice, verify exact-SHA Actions, and leave the next GPT a precise first action. Do not ask the user what to do next.


