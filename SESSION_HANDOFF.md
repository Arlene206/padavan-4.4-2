# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main` before this slice: `855f04b79706231d988baff9e23fd24c817d4b43` (`fix(dogcom): guard config parser token access`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- Dogcom CLI path safety patch is in SHA 457dbc9efb1af94c7b67bf065f9dd2b7950c4e9e; its exact-head host workflow #52171229394 PASS. It fixes uninitialized `file_path`, bogus array-vs-NULL checks and unchecked `realpath/strdup`.
- Exact 2fa XY-C1 #52171523675 and DBDC #52171523639 were queued/in progress at the last poll after dogcom path triggers were added. Those jobs include the 457 main.c patch but predate the config parser follow-up; require final TRX/RC validation and artifacts before credit.
- Config parser warnings in older firmware logs identified NULL/uninitialized token use in upstream `configparse.c` for both DHCP and PPPoE modes. SHA 855 adds early checks in both parser functions and a host C harness for blank lines and missing values, but a review found the generated patch had over-escaped the C delimiter literals in its context lines. This follow-up corrects those two context lines to exactly match pinned upstream source; the config parser patch has not yet been applied or tested by Actions.
- Dogcom CLI workflow #52171999189 and exact 855 firmware runs were queued at the last poll; these runs may fail on the malformed patch in 855 and must not be treated as final validation. Exact-head workflows after the patch-context fix are required.
- No physical router L4 validation is claimed.

## Verification boundary

- Only Actions whose `head_sha` exactly matches the code under test count as evidence.
- Exact 457 dogcom CLI tests PASS; exact 2fa XY-C1/DBDC workflows were in progress before config-parser hardening.
- SHA 855 parser hardening is not validated: the patch context had incorrect escaping and is corrected in this follow-up. Exact-head Actions after the correction are required.
- No local MIPS build or physical router validation is claimed; router L4 remains NOT VERIFIED.
## Exact first action for the next GPT

1. Check exact-head Dogcom host regression after the patch-context correction. Require the main.c and configparse.c warning gate, blank/whitespace/missing-value parser tests in both DHCP and PPPoE modes, and all CLI invalid-path checks to pass.
2. Check exact-head XY-C1 and both JCG DBDC firmware builds; require patch application, firmware Build, TRX/RC validation and artifact upload all PASS on the same SHA.
3. Continue from any remaining real compiler/runtime failure. Keep main-only atomic Git trees, non-forced expected-SHA ref updates and immutable backup.
