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
- Main parent for THIS COMMIT: `21695d56127e9076d8abba8b126032a3d7c6eb0a` (`test(nfsd): rebuild stop-race lifecycle coverage`).
- Frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only).
- Exact-head NFS lifecycle #46561274610 failed during execution (shell syntax passed). The rpc_pipefs race fixture wrote `rmtab-recovery\\n` and `xtab-recovery\\n` as literal backslash-n text because the reconstructed shell file had over-escaped printf format strings; the failure was in test setup, not the production stop path. THIS COMMIT corrects all five over-escaped literals (one mount mock row and both export-state fixtures in each race case) to real newline escapes.
- Exact-head AI docs #46561274599 PASS; Process inventory #46561274561 PASS; MiniUPnP, USB and 802.1x checks shown in the exact-head run list have independent statuses. No NFS pass is claimed until the new SHA passes both shell syntax and all lifecycle scenarios.
- XY-C1 production validation #46559599628 on runtime-source SHA `c59d57b9b6371cc0ee872fde58cf8ae766a8ae92` PASS: Build XY-C1, TRX verification and artifact upload succeeded; artifact `XY-C1-firmware-c59d57b9b6371cc0ee872fde58cf8ae766a8ae92` (12,879,614 bytes). This validates the NFS production input on that SHA, not this test-only repair or router L4.

## Exact first action for the next GPT
1. Refresh `main`; inspect the NFS lifecycle and AI handoff Actions whose `head_sha` exactly equals THIS COMMIT. Confirm shell syntax, both mount-race regressions, existing failure cases and static source contract pass.
2. The firmware source SHA `c59d57b9b6371cc0ee872fde58cf8ae766a8ae92` already has Build/TRX/artifact PASS (#46559599628); no need to rerun unless production firmware inputs change. Router L4 remains NOT VERIFIED.
3. Continue one independent stability/security source slice while Actions run; do not repeat the NFS startup preflight or MTK rollback audits.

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


