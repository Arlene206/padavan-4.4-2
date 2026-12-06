# SESSION HANDOFF

## Cross-session execution mandate

Recover once, then execute. One logical slice uses one atomic main commit: create all blobs, one full tree and one commit; update `main` only with `force:false` and `expected_sha` equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice and leave an accurate first action. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; current base for this Samba-contract correction is `783371c62270bb90ea4db7706af0a596b83ec44b`. Re-fetch live main before further writes.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- XUPnPD product SHA `adfbb1dbad8fe14d1c4b7d36f0d6dd5666e63bef` has exact XY-C1 #47699988342 SUCCESS for Build, TRX and artifact. Host regressions passed on source-equivalent checker-only SHA `f9735d4e39a182eaa05861103a8b98e84779bc13`, WAN route #47700165843.
- Shared account publisher lock is implemented in `783371c62270bb90ea4db7706af0a596b83ec44b`; exact-head shared file-lock #47702114355 SUCCESS and AI docs #47702114177 SUCCESS. Its Samba workflow contract required updating four old snapshot-entry markers after the intentional switch to `recreate_passwd_unix_snapshot_locked()`.
- Root `dev_log.md` had 33 records before this entry; now 34, below the 120-record rotation threshold.
- Startup protocol and branch/backup audit are complete; do not repeat broad recovery.

## Active task

1. **P0 — Verify account-publisher lock after Samba contract adjustment.** Shared file-lock Actions passed on parent `783371c62270bb90ea4db7706af0a596b83ec44b`, including the new source contract and GNU89/ASan passwd temp-file regression. Samba #47702114294 failed only in its inline source contract after its C config regression passed; this commit updates four stale markers and checks that outer account-lock acquisition precedes journal/NVRAM snapshot work and release occurs after the Samba lock. Inspect the new exact-head Samba workflow.
2. **P0 — Exact firmware validation.** XY-C1 #47702114348 for parent `783371c62270bb90ea4db7706af0a596b83ec44b` was IN_PROGRESS at cross-build; this workflow-only commit does not alter product source. Fetch its Build/TRX/artifact status.
3. **P1 — Process lifecycle.** Process #47702114383 was IN_PROGRESS at the inventory step on parent `783371c62270bb90ea4db7706af0a596b83ec44b`. Inspect final status and fix only the first causal failure.
4. XUPnPD host L2 and firmware L3 are verified on the source hashes below. Hardware L4 remains NOT VERIFIED.

## Verification boundary

- Parent `783371c62270bb90ea4db7706af0a596b83ec44b`: shared POSIX file-lock #47702114355 SUCCESS; AI handoff docs #47702114177 SUCCESS; Samba config #47702114294 FAILED at stale inline snapshot markers after its C regression passed; Process #47702114383 and XY-C1 #47702114348 IN_PROGRESS at last observation.
- THIS COMMIT updates only `.github/workflows/samba-share-stability.yml`, `dev_log.md` and this handoff. Its exact-head Samba and docs Actions must run independently.
- Shared account source SHA `783371c62270bb90ea4db7706af0a596b83ec44b` was not compiled locally; no local checkout is available.
- XUPnPD L3: exact product SHA `adfbb1dbad8fe14d1c4b7d36f0d6dd5666e63bef`, XY-C1 #47699988342 Build/TRX/artifact SUCCESS. XUPnPD host L2: source-equivalent `f9735d4e39a182eaa05861103a8b98e84779bc13`, WAN route #47700165843 SUCCESS.
- Hardware validation remains **L4 NOT VERIFIED**.

## Exact first action for the next GPT

Fetch live main and exact push runs. Inspect Samba share config to ensure all four snapshot call markers and lock-order assertions pass; inspect XY-C1 on the account-lock source tree and require Build/TRX/artifact success; inspect Process lifecycle once. Fix the first causal failure if any. Continue an independent issue while queued workflows run.

## Verification discipline

Host Actions are L2; exact-source Build/TRX/artifact is L3; physical router validation is L4. Never transfer a result across a different production-source SHA or claim hardware verification from CI.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-SHA Actions, root dev-log record count and frozen-backup SHA. Update the handoff/log only when facts or the first task materially change. If unchanged, do not create a no-op commit.
