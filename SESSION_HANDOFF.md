# SESSION HANDOFF

## Cross-session execution mandate

Recover once, then execute. One logical slice uses one atomic main commit: create all blobs, one full tree and one commit; update `main` only with `force:false` and `expected_sha` equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice and leave an accurate first action. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; current base for this Process-contract correction is `b5b818031b44ee54444bf9c228293aa80683fe69`. Re-fetch live main before further writes.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- XUPnPD product SHA `adfbb1dbad8fe14d1c4b7d36f0d6dd5666e63bef`: XY-C1 #47699988342 SUCCESS for Build, TRX and artifact. Host regressions: source-equivalent checker-only SHA `f9735d4e39a182eaa05861103a8b98e84779bc13`, WAN route #47700165843 SUCCESS.
- Account-publisher outer-lock source commit `783371c62270bb90ea4db7706af0a596b83ec44b`: shared file-lock run #47702114355 SUCCESS; AI handoff docs run #47702114177 SUCCESS. A subsequent Samba workflow checker correction is in `b5b818031b44ee54444bf9c228293aa80683fe69`.
- Root `dev_log.md` had 34 records before THIS COMMIT; now 35, below the 120-record rotation threshold.

## Active task

1. **P0 — Verify Samba share source contract correction.** Parent `b5b8180` updated four stale snapshot markers in `.github/workflows/samba-share-stability.yml` and added outer-lock ordering checks. Fetch its Samba share run and ensure it passes.
2. **P0 — Verify Process lifecycle account contract correction.** Parent `783371c6` Process run #47702114383 failed because the workflow still parsed the public snapshot wrapper as the implementation body and expected Samba to call that re-locking wrapper. THIS COMMIT points it to `recreate_passwd_unix_snapshot_locked()`, adds boot/Samba lock-order checks, and ensures the changed account source files trigger Process CI. Inspect this new exact-head run first.
3. **P0 — L3 firmware validation.** XY-C1 run #47702114348 on account-lock source SHA `783371c62270bb90ea4db7706af0a596b83ec44b` was in progress at last observation. It is the source-tree firmware gate; later workflow/docs-only descendants are source-equivalent. Require Build/TRX/artifact success on that tree.
4. The shared file-lock workflow #47702114355 already passed the GNU89/ASan passwd temporary-file regression and account-publisher source contract. XUPnPD L2/L3 remain verified on separate hashes. Hardware L4 remains NOT VERIFIED.

## Verification boundary

- Parent `783371c6`: shared POSIX lock #47702114355 SUCCESS; AI docs #47702114177 SUCCESS; Samba run #47702114294 FAILED in its stale inline caller markers (its config C regression passed); Process #47702114383 FAILED in its stale account-function extraction/call marker; XY-C1 #47702114348 was IN_PROGRESS.
- Parent `b5b8180` corrects the Samba inline markers and adds its order assertions; THIS COMMIT corrects Process workflow assertions and path triggers. New exact-head runs must be inspected independently.
- Shared account source changes in `783371c6` were not compiled locally; no local checkout is available.
- XUPnPD L3 on exact product SHA `adfbb1db`: Build/TRX/artifact SUCCESS. XUPnPD host L2 on source-equivalent `f9735d4`: WAN route SUCCESS.
- Hardware validation remains **L4 NOT VERIFIED**.

## Exact first action for the next GPT

Fetch live main and exact push runs. Check Process lifecycle and Samba share workflows for the locked snapshot helper and lock-order assertions; check XY-C1 on source SHA `783371c6` for Build, TRX and artifact. If any fails, inspect the first causal step. Continue independent work while builds are pending.

## Verification discipline

Host Actions are L2; exact-source Build/TRX/artifact is L3; physical router validation is L4. Never transfer a result across a different production-source SHA or claim hardware verification from CI.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-SHA Actions, root dev-log record count and frozen-backup SHA. Update the handoff/log only when facts or the first task materially change. If unchanged, do not create a no-op commit.
