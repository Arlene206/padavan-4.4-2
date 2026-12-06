# SESSION HANDOFF

## Cross-session execution mandate

Recover once, then execute. One logical slice uses one atomic main commit: create all blobs, one full tree and one commit; update `main` only with `force:false` and `expected_sha` equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice and leave an accurate first action. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; current base for this account-lock slice is `f5586540692a64f075c139c2da5dfab2caa170c8` on `main`. Re-fetch live main before further writes.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; still read-only.
- XUPnPD product input baseline `adfbb1dbad8fe14d1c4b7d36f0d6dd5666e63bef` has exact XY-C1 run #47699988342 SUCCESS: Build, TRX verification and artifact upload passed. Host regression passed on source-equivalent checker-only SHA `f9735d4e39a182eaa05861103a8b98e84779bc13` in WAN route #47700165843.
- Latest main before this slice `f5586540692a64f075c139c2da5dfab2caa170c8` includes IGMP/IPTV/UDPXY checker normalization and the Process Lifecycle checker adjustment. The AI handoff docs check on this base failed because the handoff omitted the exact mandatory-checkpoint phrase; THIS COMMIT restores that explicit required wording.
- Root `dev_log.md` had 32 records; THIS COMMIT adds record 33, below the 120-record rotation threshold.
- Startup protocol, branch inventory, frozen backup and legacy PR #1 were restored/audited once. Do not repeat the broad startup audit.

## Active task

1. **P0 — Verify the shared passwd/account outer lock.** THIS COMMIT serializes boot-time `recreate_passwd_unix(1)` against Samba's account/passdb/config transaction using `file_lock(PASSWD_ACCOUNT_TRANSACTION_LOCK_TAG)`. Boot acquires before reading its NVRAM account generation. Samba acquires before creating its rollback journal and holds through transaction recovery/commit. The public snapshot API also locks; Samba calls the documented already-locked helper to avoid same-process reentrancy.
2. **P0 — Exact-head L2.** The shared file-lock workflow now compiles/runs `passwd_temp_file_policy.c` with GNU89/ASan/UBSan and executes `scripts/check_passwd_account_transaction.py`. It also runs the existing cross-process `file_lock` fork regression. Check the new SHA's shared-file-lock workflow; no local compilation was run.
3. **P0 — Restore AI handoff docs gate.** Exact run #47701844417 on `f5586540692a64f075c139c2da5dfab2caa170c8` failed because the handoff omitted `## Mandatory handoff checkpoint` and the required sentence `The checkpoint is mandatory; a document edit is conditional.`. THIS COMMIT includes both; verify the new exact-head AI docs run.
4. **P1 — Process lifecycle.** On parent `d27b977e0e94d42105139d67e2d759ddceb79445`, Process run #47701522274 was IN_PROGRESS. Re-fetch current exact-head result. HTTPD #47701522270 and LLTD #47701522267 passed on that parent.
5. XUPnPD host L2 and product L3 are verified as described below. Physical router L4 remains NOT VERIFIED.

## Verification boundary

- THIS COMMIT changes account-publisher locking in `shutils.c`, lock tag/prototype in `shutils.h`, Samba orchestration in `services_stor.c`, the shared-file-lock workflow, new static integration checker, `dev_log.md` and this handoff. It has not yet been validated by exact-head Actions.
- Existing `bin_sem_asus.c` file-lock implementation is reused unchanged. Its regression checks cross-process blocking, same-process reentry refusal and descriptor safety; the new source contract checks account-publisher lock order and release paths.
- No local checkout is available; local compilation was NOT RUN.
- XUPnPD L3: run #47699988342 on exact product SHA `adfbb1dbad8fe14d1c4b7d36f0d6dd5666e63bef` SUCCESS for Build, TRX and artifact. Host tests: run #47700165843 on source-equivalent checker-only SHA `f9735d4e39a182eaa05861103a8b98e84779bc13` SUCCESS.
- Latest previous main runs: AI docs #47701844417 FAILED only on the missing mandatory-checkpoint wording; HTTPD #47701522270 SUCCESS; LLTD #47701522267 SUCCESS; Process #47701522274 was IN_PROGRESS at last observation.
- Physical router/hardware validation remains **L4 NOT VERIFIED**.

## Exact first action for the next GPT

Fetch live `main` and its exact `push` Actions. Check the shared file-lock run for the passwd temporary-file regression and source contract, then check the AI handoff docs run for the restored checkpoint requirement. Check the Process lifecycle result once. If a gate fails, inspect its first failing step and fix the cause; if pending, continue an independent caller-backed issue rather than idling. Never transfer test results between SHAs.

## Verification discipline

Report only exact-SHA evidence. Host Actions are L2; firmware Build/TRX/artifact on the exact production source SHA is L3; physical router testing is L4. Never infer L4 from CI.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-SHA Actions, root dev-log record count and frozen-backup SHA. Update this handoff/log only when facts or the first task materially change. If unchanged, do not create a no-op commit. Preserve truthful commit/test/artifact/hardware boundaries.
