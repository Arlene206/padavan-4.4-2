# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main` before this slice: `1d65a8398f87da55b46646b78d57e4a54574ef9f` (`fix(dogcom): correct parser patch context`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- Dogcom CLI path safety patch remains in main and passed exact SHA 457 host workflow #52171229394.
- Exact 855 Dogcom run #52171999189 built main.c but failed patch application at `configparse.c` hunk #1. Exact 1d65 run #52172152042 reproduced the same hunk failure after delimiter context escaping was corrected. Root cause found: hunk headers undercounted old/new lines, and the PPPoE hunk omitted the original blank line before its first key comparison. This follow-up fixes both hunk counts and includes the blank context line.
- Exact 1d65 XY-C1 #52172152074 and DBDC #52172152046 were still running at last poll; those jobs include the main.c patch but fail early on configparse patch application, so their firmware results do not validate the parser fix.
- The parser source change is intended to skip empty/whitespace lines and reject a key with no value in both DHCP and PPPoE readers; the C regression harness covers both modes. Need a new exact-head run to prove patch applies, warning gate clears and harness passes.
- No physical router L4 validation is claimed.

## Verification boundary

- Exact 457 dogcom CLI host regression PASS.
- Exact 855 and 1d65 dogcom jobs FAILED during `configparse.c` patch application; 1d65 fixed string escaping but hunk counts/blank context were still wrong.
- This follow-up repairs the patch structure but is not yet validated until exact-head Actions run.
- Exact 1d65 XY-C1/DBDC jobs were still active but use the broken parser patch; do not count as dogcom firmware validation.
- No local firmware or physical router L4 validation is claimed.
## Exact first action for the next GPT

1. Check exact-head dogcom CLI regression after this hunk-count/blank-context repair. Confirm patch applies to both `main.c` and `configparse.c`, no uninitialized/address warnings remain, CLI invalid-path tests pass, and DHCP/PPPoE parser harness succeeds.
2. Check exact-head XY-C1 and both JCG DBDC MIPS jobs; require the parser patch, firmware Build, TRX/RC verification and artifacts to PASS on the same SHA.
3. Continue from any remaining actual build/runtime issue. Keep main-only complete-tree commits and non-forced expected-SHA updates; backup immutable.
