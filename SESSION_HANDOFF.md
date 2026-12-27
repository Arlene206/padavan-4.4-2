# Session handoff — PID 1 and daemon lifecycle checker repairs

## Repository state
- Repository: `Arlene206/padavan-4.4-2`; parent main SHA `d20f33020451f6d255e9b90d9b6d2f92f8ed086c`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never update, rename, delete or merge.
- PR #1 is closed/unmerged. Do not create branches or PRs.
- No complete local checkout. Do not claim local build/ASan, MIPS/uClibc, TRX/artifact or physical-router results.

## Active work and evidence
1. Crond checker correction commit `d20f33020451f6d255e9b90d9b6d2f92f8ed086c` removes `stop_crond()` from the legacy generic lock-finish loop; its dedicated stop contract stays covered. Crond #52135355028 and AI docs #52135354981 were in progress at last inspection.
2. This commit corrects the PID 1 workflow's stale SSH stop assertion. Exact run #52134875323 on `8536ab10583fb8533e174a17742288022f2c0f4e` passed all compiled GNU89/ASan regressions, then failed only because its final source checker expected `sshd_lifecycle_lock_finish(..., "stop")`. Public `stop_sshd()` now clears errno, captures it immediately after `stop_sshd_unlocked()`, and uses `sshd_stop_lifecycle_lock_finish()`. The updated checker validates this ordering and the dedicated finish helper.
3. Crond #52134875060 on 8536 failed only at its stale generic assertion for `crond_stop_lifecycle_lock_finish()`; d20 contains the checker repair.
4. On 8536, exact PASS: Process inventory #52134875215, networkmap #52134875233, infosvr #52134875476, SSH rollback #52134875454 and AI docs #52134875464. Logger #52134875433 was queued then. PID 1 #52134875323 failed its stale SSH assertion. Telnetd source fix `91c034391e91fb1821d6610ccebc4249d9c70876` clears stale errno before stop; its PID 1 run #52135185987 was queued at last inspection.

## Production milestones in main
- `72b37795680d438c34eb1693f4e3d89ff60a54bb`: infosvr stop errno normalized.
- `39da8551762facc026f8d2f8119c73b715595afa`: networkmap stop errno normalized.
- `9ed39602b2c1d699b7d28d0120e501ef519f7421`: syslogd/klogd stop errno normalized.
- `100e9cb1bd913348ea9040ce9bab6e0d912d1898`: crond stop errno normalized.
- `0e7d03bc0afa14eabf61b68f34bd5c69781c0f1c`: logger checker scoped old finisher assertion to start wrappers.
- `8536ab10583fb8533e174a17742288022f2c0f4e`: public SSH stop errno normalized.
- `91c034391e91fb1821d6610ccebc4249d9c70876`: telnetd public stop errno normalized.
- `d20f33020451f6d255e9b90d9b6d2f92f8ed086c`: crond checker contract corrected.
- Older storage and Samba errno fixes remain in main; details live in newest-first `dev_log.md`.

## Exact first actions
1. Poll this commit's PID 1 notification queue and AI handoff docs workflows; fix any concrete next failure from exact-head logs.
2. Poll Crond #52135355028 on d20, Logger #52134666163 on 0e, and PID 1 #52135185987 on 91c. Pending/queued/in-progress is not PASS.
3. Resume caller-backed teardown review around `stop_services()`, RStats and LLTD lock wrappers. The common stop aggregator already clears errno per hook and preserves the first normalized failure; change only if a concrete uncovered defect is demonstrated.
4. Keep source/test → one atomic commit → exact-SHA Actions. Create all blobs, one tree and one commit; advance main with `force=false` and expected SHA. Rebuild if main moves.

## Verification boundary
- Current firmware L3 is NOT VERIFIED; physical hardware L4 is NOT VERIFIED.
- No local build or test execution is claimed.
- Backup remains read-only.
