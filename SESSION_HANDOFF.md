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
- Main parent for THIS COMMIT: `61846867625ead993a005fd9d0751452d5aa90b2` (`fix(switch): propagate cascaded MT7620 VLAN failures`).
- Frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only).
- The unchanged NFS source/test baseline has exact-head NFS lifecycle #46558496779 PASS on `a82dc1898c017efb877fda9ca7f825dd33a77c9d`; no NFS runtime path changed in parent `61846867625ead993a005fd9d0751452d5aa90b2`. Parent AI handoff check #46558877283 PASS on `61846867625ead993a005fd9d0751452d5aa90b2`.
- Parent XY-C1 validation #46558877323 was PENDING on `61846867625ead993a005fd9d0751452d5aa90b2` for MTK source changes; this run is not validation of THIS COMMIT.
- The NFS runtime/guard and XY-C1 trigger change are on `c59d57b9b6371cc0ee872fde58cf8ae766a8ae92`. Exact-head AI docs #46559600121 PASS; NFS run #46559599684 FAIL because the newly inserted lifecycle regression lost the closing `'$COMMAND_LOG'` portion of its TERM assertion (dash reports syntax error at a later `(` token). The first repair attempt was incomplete and left a truncated TERM grep immediately before the surviving-daemon assertions. THIS COMMIT restores the full grep, verifies no later signal/exportfs/unmount, and restores the original failed-signal fixture setup. Exact-head NFS run #46560289613 on `a85468d1c47c2ef67a3223f593b307284ee213d3` passed shell syntax but failed the existing rpc_pipefs mid-stop case because it still expected both daemons to be terminated after the first TERM had invalidated mount ownership. THIS COMMIT updates that test to require the unsignalled nfsd to remain, disallow later signals, and retain export/client state; exact-head NFS rerun is required. XY-C1 #46559599628 was IN_PROGRESS at last poll; no Build/TRX/artifact PASS is claimed. No local shell regression, target build or physical-router L4 validation is claimed.

## Exact first action for the next GPT
1. Refresh live `main`; inspect NFS lifecycle and AI docs runs for THIS repair SHA. The specific defect is the restored complete `grep -q '^kill -TERM 124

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


