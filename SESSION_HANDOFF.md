# Cross-session execution mandate

Recover once, then execute. An audit is a means, not the default endpoint. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected parent SHA. Do not create development branches or PRs, and never alter the immutable backup. Before context exhaustion, finish a safe slice and leave this record accurate.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent main SHA: `44178d60a90f15cda21acff5467558701a97799f`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 remains closed/unmerged.
- No complete local checkout is available. Do not claim local build/ASan, MIPS/uClibc, TRX, firmware artifact or hardware verification.

## Active task

Repair stale source-contract checks exposed after the public SSH stop gained a dedicated finisher; production code and compiled tests passed:

- PID 1 run #52134875323 on SHA 8536 passed all GNU89/ASan binaries and failed only because its integration checker expected the old SSH stop finisher. Its contract fix landed in `ef0302af9ccb179d702a08b0ac94be4cb44d44a3`.
- Process inventory run #52135185771 on `91c034391e91fb1821d6610ccebc4249d9c70876` passed its first 38 regression/check steps and then failed only at `scripts/check_sshd_firewall_status.py:303`, which had the same obsolete generic assertion. This commit separates stop from start/restart checks and verifies errno reset/capture plus `sshd_stop_lifecycle_lock_finish()`.
- Crond checker repair `d20f33020451f6d255e9b90d9b6d2f92f8ed086c`: exact Crond run #52135355028 PASS.
- Logger checker repair `0e7d03bc0afa14eabf61b68f34bd5c69781c0f1c`: exact Logger run #52134666163 PASS.
- AI handoff docs had failed on d20 due missing mandatory checkpoint wording; corrected handoff is on `44178d60a90f15cda21acff5467558701a97799f`; exact docs run was not yet returned by the commit-runs query.
- PID 1 checker repair `ef0302af9ccb179d702a08b0ac94be4cb44d44a3`: PID 1 #52135813182 was queued at last inspection; docs #52135813167 was queued before the handoff was corrected again.
- Telnetd source fix `91c034391e91fb1821d6610ccebc4249d9c70876` clears stale errno before public stop and preserves stop failure across lock release. Its PID 1 and Crond failures were stale checker expectations, now separately fixed.
- Never count queued, pending, in-progress, cancelled or another SHA's result as current PASS.

## Production milestones already on main

- `72b37795680d438c34eb1693f4e3d89ff60a54bb`: infosvr stop errno normalized.
- `39da8551762facc026f8d2f8119c73b715595afa`: networkmap stop errno normalized.
- `9ed39602b2c1d699b7d28d0120e501ef519f7421`: syslogd/klogd stop errno normalized.
- `100e9cb1bd913348ea9040ce9bab6e0d912d1898`: crond stop errno normalized.
- `8536ab10583fb8533e174a17742288022f2c0f4e`: public SSH stop errno normalized.
- `91c034391e91fb1821d6610ccebc4249d9c70876`: public telnetd stop errno normalized.
- `d20f33020451f6d255e9b90d9b6d2f92f8ed086c`: Crond checker corrected.
- `ef0302af9ccb179d702a08b0ac94be4cb44d44a3`: PID 1 SSH source-contract checker corrected.
- `44178d60a90f15cda21acff5467558701a97799f`: mandatory handoff checkpoint sections restored.
- Earlier storage and Samba errno fixes remain present; detail is in newest-first `dev_log.md`.

## Exact first action for the next GPT

1. Poll this commit's exact Process inventory workflow and inspect any remaining failure step. The known 91c failure is a stale SSH stop checker, addressed here.
2. Poll exact AI handoff docs, PID 1 notification queue, Crond and Logger runs for the latest triggering SHA; queued/pending is not PASS.
3. Resume caller-backed review around RStats/LLTD stop wrappers and shutdown aggregation only after the test-contract queue is resolved; previous code review found those normalizers internally consistent.
4. Continue source/test → one atomic commit → exact-SHA Actions. Use full blob/tree/commit creation and non-forced expected-SHA compare-and-swap; refresh/rebuild if main moves.

## Verification boundary

- Production firmware L3 is NOT VERIFIED; physical router L4 is NOT VERIFIED.
- No local checkout or local test execution is claimed.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state before ending and record the current task, commit SHA, tests, exact-SHA CI states and the exact first action for the next GPT. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If the current facts and first action remain accurate, leave the handoff untouched and do not create a no-op commit.
