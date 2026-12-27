# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main` before this slice: `457dbc9efb1af94c7b67bf065f9dd2b7950c4e9e` (`fix(dogcom): validate CLI path arguments`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- Dogcom CLI path safety patch is in main SHA `457dbc9efb1af94c7b67bf065f9dd2b7950c4e9e`. It initializes `file_path`, removes bogus array-vs-NULL checks, validates both `realpath()` and `strdup()` results, and uses `mode[0]` for the final required-option gate. Makefile applies the pinned-source patch after archive extraction and before compilation, with an idempotence marker.
- Exact 457 Dogcom CLI regression #52171229394 PASS: patched package built without `main.c` uninitialized/address warnings, and four missing/invalid CLI-path tests passed. Exact 457 Process inventory #52171229361, 802.1x #52171229327, workflow-size guard #52171229342, AI docs #52171229428 and inspected MiniUPnP checks PASS. HTTPD #52171229399 was in progress at the last exact-457 poll.
- Production firmware validation remains exact 80f source SHA: XY-C1 #52169373788 Build/TRX/artifact all PASS; DBDC #52169373805 JCG-836PRO and JCG-Q10Pro Build/RC+TRX/artifact all PASS. Commits 3a, 553 and 457 after 80f are workflow/package refinements, not source changes used by that older firmware build.
- Found missing CI trigger coverage: neither XY-C1 nor DBDC firmware workflow watched `trunk/user/dogcom/**`, so the new dogcom package patch could pass host testing without an automatic MIPS firmware build. This slice adds the package path to XY-C1 push and DBDC push/pull_request path filters; workflow-file changes also trigger the corresponding push workflows. Exact-head firmware Build/TRX/artifacts must be inspected after this commit.
- PVID error path audit found no defect: backend positive errno is normalized to negative in `switch_status_read_vlan_pvid`; read-error precedence and restart-on-unknown-PVID are tested; `rc_first_service_start_status` preserves first nonzero status; notification marker merge is intentionally sticky boolean state, separately tested.
- No physical router L4 validation is claimed.

## Verification boundary

- Only Actions with `head_sha` exactly matching the commit under test count as evidence.
- Do not treat queued, pending, cancelled or superseded workflows as PASS.
- Dogcom host build/CLI regression is PASS on exact SHA 457; exact SHA 457 MIPS build is pending until the firmware path-filter-triggered runs complete.
- No local compiler/test, MIPS firmware build or physical router validation is claimed from this environment.
- Physical router L4 remains NOT VERIFIED.
## Exact first action for the next GPT

1. Inspect exact-head XY-C1 and DBDC firmware workflows triggered by the dogcom path-filter update. Require the dogcom package to compile from patched source, then confirm TRX/binary verification and artifact upload for XY-C1, JCG-836PRO and JCG-Q10Pro on the same SHA.
2. Check exact-head HTTPD and any remaining host workflows after the 457 pass snapshot.
3. Continue with the first actionable source/compiler defect from these builds. Keep main-only complete-tree atomic commits, non-forced expected-SHA updates, and leave the backup branch immutable.
