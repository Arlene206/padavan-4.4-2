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
- Main parent for THIS COMMIT: `4517b590a62f461e8be0854d9e8916c0a3a00962` (`test(nfsd): cover rpc_pipefs stop signal race`).
- Frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only).
- NFS exact-head checks on earlier test revisions exposed, in order: shell syntax failures #46559599684 (`c59d57...`), #46559884689 (`b358ad...`); an obsolete rpc_pipefs race expectation #46560289613 (`a85468...`); and another syntax failure from accumulated duplicate blocks #46560589582 (`4517b590...`). This commit reconstructs the test file from clean baseline blob `643f40fb924308d70bebe6e43d5e19d475175cba`, reapplies the existing lifecycle tests once, and adds one TERM-time nfsd race regression while changing the existing rpc_pipefs race to assert fail-closed behavior.
- XY-C1 production validation #46559599628 on exact runtime-source SHA `c59d57b9b6371cc0ee872fde58cf8ae766a8ae92` is PASS: cross-build job, Build XY-C1, TRX verification and artifact upload all succeeded; artifact `XY-C1-firmware-c59d57b9b6371cc0ee872fde58cf8ae766a8ae92` (12,879,614 bytes) is available. This validates firmware inputs at `c59d57...`; it does not validate this later test-only commit or router L4 behavior.
- Exact-head NFS lifecycle and AI handoff checks for THIS COMMIT are pending at commit creation. No local shell test, no firmware build on this test-only SHA, and no physical-router L4 validation are claimed.

## Exact first action for the next GPT
1. Refresh `main`; inspect the NFS lifecycle and AI handoff Actions whose `head_sha` exactly equals THIS COMMIT. Require shell syntax, both mid-stop mount-race regressions, all existing failure scenarios, and the NFS static source contract to pass.
2. The NFS runtime source SHA `c59d57b9b6371cc0ee872fde58cf8ae766a8ae92` already has XY-C1 Build/TRX/artifact PASS (#46559599628); do not rerun it unless production firmware inputs change. L4 router validation remains NOT VERIFIED.
3. Continue a separate repository-wide stability/security source slice while Actions are pending; do not repeat the NFS preflight or MTK rollback audits.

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


