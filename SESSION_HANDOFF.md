# Current handoff — 2026-12-05 UTC (bridge mutator descriptor-cleanup errno)

## Current repository state

- Current main: `5e708565afac5b994e4318e2872d1267b167051a`. Bridge cleanup errno preservation is committed on `c194189617dd45dda94e1992ef70759da3a67193`; retry-scan errno precedence and the compiled bridge policy regression are committed on the current main. Fetch live main before any future write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched and read-only.
- Startup recovery is complete for this continuous-development session. Keep all changes main-only, atomic, and guarded by non-forced exact-SHA CAS.

## Active task

- Current implementation: `5e708565afac5b994e4318e2872d1267b167051a` now preserves errno from a failed bridge membership inventory recheck after an idempotent add/delete race, while keeping the original operation error when a complete recheck shows the target state was not reached.
- The focused exact-head Interface IRQ workflow #47574790891 passed on this SHA, including the GNU89/ASan/UBSan bridge membership and teardown policy regression plus its production source contract.
- Exact-head XY-C1 #47574790920 is still running; its production-input detector, Build XY-C1, TRX verification and artifact upload remain the L3 gate. AI handoff docs #47574790792 failed because the active handoff lacked the cross-session mandate section. The earlier docs run #47574609289 failed for the same missing heading after the previous checkpoint-sentence correction.
- The process-lifecycle workflow on source ancestor `c194189617dd45dda94e1992ef70759da3a67193` (#47574508747) also exposed a stale source-contract assertion: it expected `errno = saved_errno` in the bridge member mutator after that path had been switched to `netutils_errno_after_close(ret, saved_errno)`. The current commit updates the matcher, not product behavior.

## Previous exact-head validation

- Parent `cf42a7b39e85cff01aa78ecdb7c2c9b97b77eb62` passed its exact push validations, including XY-C1 Build/TRX/artifact upload (#47573004735), interface errno regression (#47573004960), documentation contract (#47573004792) and workflow-size guard (#47573004746).
- Bridge cleanup source `c194189617dd45dda94e1992ef70759da3a67193`: focused source/host regression passed (#47574508742). Its docs workflow initially failed for a missing checkpoint sentence (#47574508655); the following docs correction failed for the still-missing cross-session heading (#47574609289). XY-C1 run #47574508596 reached Build XY-C1 but was still running at last poll.
- Current bridge retry source `5e708565afac5b994e4318e2872d1267b167051a`: focused source/host regression, including new bridge policy binary, passed (#47574790891). Its AI docs run #47574790792 failed for the missing cross-session mandate. XY-C1 #47574790920 was in progress before build/detector steps at last poll.
- Process-lifecycle run #47574508747 on `c194189617dd45dda94e1992ef70759da3a67193` failed only at a stale assertion for the bridge member errno restore literal; all earlier steps in that job passed. The process workflow matcher is corrected in this commit.
- Physical router L4 remains NOT VERIFIED.

## Current source slice

- `br_add_del_if_internal()` now preserves the errno from a failed bridge membership recheck after Linux's idempotent duplicate-add/delete ioctl result; a complete but unsatisfied recheck keeps the original operation error. Missing error values normalize to EIO.
- The policy helper and five regression cases are committed with the production source and focused workflow on `5e708565afac5b994e4318e2872d1267b167051a`. The exact Interface IRQ workflow passed (#47574790891), including the standalone bridge membership policy test under GNU89, ASan and UBSan.
- The separate bridge cleanup errno fixes remain in `c194189617dd45dda94e1992ef70759da3a67193`; its focused workflow passed (#47574508742). XY-C1 validation is not yet confirmed on either descendant SHA.
- This commit repairs two integration contracts exposed by the exact-head runs: it adds the mandatory cross-session handoff section required by the docs validator and updates a process-lifecycle source matcher to recognize the shared errno cleanup helper. No firmware C logic is changed by this correction.
- Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Verify the corrective documentation/workflow commit's exact-head AI handoff and process-lifecycle runs. Confirm the handoff validator now accepts the mandatory checkpoint and cross-session execution sections, and that the bridge source-contract matcher recognizes the shared errno helper.
2. Poll exact-head XY-C1 run #47574790920 for `5e708565afac5b994e4318e2872d1267b167051a`; require production-input detection, Build XY-C1, TRX verification and artifact upload all PASS on one exact source SHA. The source-focused workflow #47574790891 already passed.
3. Continue another independent caller-backed defect while any unrelated Actions remain pending; do not repeat already-covered network/bridge errno work without new failure evidence.

## Verification boundary

- The previous parent is exact-head host/ACTIONS and firmware L3 verified; the new bridge changes are not validated until their matching push runs complete.
- Physical router runtime has not been performed; hardware L4 remains **NOT VERIFIED**.

# Cross-session execution mandate

This repository is one continuous development effort across GPT conversations. Work main-only and make one atomic main commit per logical engineering slice. Build every changed blob and the complete tree before creating the commit, then move `main` with a non-forced compare-and-swap update using the exact expected parent SHA. Do not create development branches or pull requests, do not force-push, and do not split multi-file changes into intermediate commits. Continue independent tasks while Actions are pending. Before context exhaustion, leave the exact source SHA, completed tests, exact-head Action state, validation boundary and next concrete action accurate in this handoff.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion and before every normal session end, compare the live main ref, active engineering task, relevant exact-head Actions, validation boundary, blockers and exact first action against this file. When these facts are accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op documentation commit. When a material fact changes, update this file in the same atomic engineering milestone where practical.

For this bridge errno slice, the exact-head production source contract and GNU89/ASan/UBSan steps passed in Interface IRQ run #47574508742 on `c194189617dd45dda94e1992ef70759da3a67193`. The AI handoff docs workflow #47574508655 failed only because this explicit checkpoint sentence was missing from this live file; this docs-only commit repairs the contract. XY-C1 firmware validation #47574508596 was still in progress at the last poll; its Build XY-C1, TRX verification and artifact upload must all pass on one exact production SHA before claiming L3.
