# Cross-session execution mandate

Recover once, then execute. An audit is a means, not the default endpoint. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected parent SHA. Do not create development branches, PRs, or modify the immutable backup. Before context exhaustion, finish a safe slice and leave this record accurate.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent main SHA for this checkpoint: `ef0302af9ccb179d702a08b0ac94be4cb44d44a3`.
- Immutable branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, never move, delete, rename, merge, or update.
- PR #1 remains closed/unmerged.
- No full local checkout is available. Do not claim local compiler/ASan, MIPS/uClibc, TRX, firmware artifact, or hardware verification.

## Active task

The latest exact-SHA regressions exposed three stale source-contract assertions; all are test/documentation issues rather than C compile/runtime failures:

- Crond: run #52134875060 on `8536ab10583fb8533e174a17742288022f2c0f4e` expected the old generic `crond_lifecycle_lock_finish()` on `stop_crond()`, while stop correctly uses `crond_stop_lifecycle_lock_finish()`. Checker-only repair `d20f33020451f6d255e9b90d9b6d2f92f8ed086c`; exact Crond run #52135355028 PASS, all seven test/source-contract steps passed.
- PID 1 notification queue: run #52134875323 on 8536 passed all compiled GNU89/ASan tests and failed only because the SSH stop assertion expected the old shared finisher. The public SSH stop now clears errno, captures it immediately and uses `sshd_stop_lifecycle_lock_finish()`. Checker-only repair `ef0302af9ccb179d702a08b0ac94be4cb44d44a3`; PID 1 run #52135813182 was queued at last inspection.
- AI handoff docs: run #52135354981 on d20 failed because the condensed handoff had omitted the mandatory end-of-session checkpoint phrase and canonical required section headings. This checkpoint restores both; exact docs run #52135813167 was queued at last inspection.

Additional exact-SHA evidence:
- Logger run #52134666163 on `0e7d03bc0afa14eabf61b68f34bd5c69781c0f1c`: PASS.
- On SHA 8536, Process inventory #52134875215, networkmap #52134875233, infosvr #52134875476, SSH rollback #52134875454 and AI docs #52134875464: PASS.
- Telnetd stale-errno fix `91c034391e91fb1821d6610ccebc4249d9c70876` clears errno before the public stop helper and preserves the normalized error across lock release. Its PID1 run #52135185987 failed the same now-corrected SSH source assertion; Crond #52135185826 failed the old Crond assertion. Process inventory #52135185771 also failed on 91c and its log remains to be inspected before classifying it.
- Never count queued, pending, in-progress, cancelled or a different SHA's PASS as validation of current main.

## Recent production milestones

- `72b37795680d438c34eb1693f4e3d89ff60a54bb`: infosvr stop errno normalized.
- `39da8551762facc026f8d2f8119c73b715595afa`: networkmap stop errno normalized.
- `9ed39602b2c1d699b7d28d0120e501ef519f7421`: syslogd/klogd stop errno normalized.
- `100e9cb1bd913348ea9040ce9bab6e0d912d1898`: crond stop errno normalized.
- `0e7d03bc0afa14eabf61b68f34bd5c69781c0f1c`: Logger checker aligned with start-vs-stop finishers.
- `8536ab10583fb8533e174a17742288022f2c0f4e`: public SSH stop errno normalized.
- `91c034391e91fb1821d6610ccebc4249d9c70876`: public telnetd stop errno normalized.
- `d20f33020451f6d255e9b90d9b6d2f92f8ed086c`: Crond source-contract checker corrected.
- `ef0302af9ccb179d702a08b0ac94be4cb44d44a3`: PID 1 SSH stop source-contract checker corrected.
- Earlier storage and Samba errno fixes remain in main; detailed records are in newest-first `dev_log.md`.

## Exact first action for the next GPT

1. Poll this checkpoint's exact-head AI docs run #52135813167 and PID 1 notification run #52135813182. Fix the first actual failure if either is red.
2. Inspect Process inventory failure #52135185771 on SHA 91c from its exact job log; determine whether it is a real regression or stale checker before acting.
3. Verify exact-head Logger/Crond/telnetd/SSH/infosvr/networkmap actions on their triggering SHAs; continue independently while queues are pending.
4. Continue caller-backed RC stop-path review at RStats/LLTD and shutdown aggregation. The common stop aggregator clears errno for each hook and keeps the first normalized failure; change it only on concrete counterevidence.
5. Follow source/test → one atomic commit → exact-SHA Actions. Create all blobs and one complete tree/commit, then update main using `force=false` and expected parent SHA. If main moved, refresh and rebuild.

## Verification boundary

- Current production firmware L3 is NOT VERIFIED.
- Physical router L4 is NOT VERIFIED.
- No local complete checkout or local test execution is claimed. Only completed exact-SHA Actions count.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state before ending and record the current task, resulting commit SHA, tests, exact-SHA CI states and the exact first action for the next GPT. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, leave the handoff untouched and do not create a no-op commit.
