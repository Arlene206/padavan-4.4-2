# Cross-session execution mandate

Recover once, then execute. An audit is a means, not the default endpoint. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected parent SHA. Do not create development branches or PRs, and never alter the immutable backup. Before context exhaustion, finish a safe slice and leave this record accurate.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent main SHA: `38bf9960aa09ee6367a3f4dcc10ab2a52bd82beb`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 remains closed/unmerged.
- No full local checkout is available. Do not claim local build/ASan, MIPS/uClibc, TRX, firmware artifact or hardware validation.

## Active task

The Process inventory suite has one remaining stale integration assertion; production code and its preceding regressions passed:

- Exact run #52136120486 on `6f98381226c7032a3053fc65ae8a168f95c2afc0` passed process inventory/daemon policy checks, the shared shell process regression, and 129 earlier steps. It failed only at step 130, `Verify shared-library and RC integration boundaries`, `scripts/check_process_lifecycle_integration.py:5779`: its generic logger stop assertion expected `logger_lifecycle_lock_finish()` for both `stop_syslogd()` and `stop_klogd()`.
- Production in current main already has a dedicated `logger_lifecycle_stop_lock_finish()`: each public stop clears errno before the unlocked hook, captures errno immediately, and passes it through `rc_service_stop_failure_errno()` before lifecycle-lock cleanup. The separate Logger checker already covers that API. This commit updates only the broad Process inventory integration checker to verify the specific stop contract for both daemons.
- Exact SHA `38bf9960aa09ee6367a3f4dcc10ab2a52bd82beb`: PID 1 notification queue #52136381304 PASS; AI handoff docs #52136381220 PASS; all 11 returned push workflows completed SUCCESS.
- Exact Logger #52134666163 on `0e7d03bc0afa14eabf61b68f34bd5c69781c0f1c` PASS; exact Crond #52135355028 on `d20f33020451f6d255e9b90d9b6d2f92f8ed086c` PASS; exact Process inventory on 6f983 failed at the obsolete logger assertion described above.
- Earlier source-checker repairs: Crond on d20; PID 1 SSH on ef030; PID 1 telnetd on 38bf; Process inventory SSH on 6f983. Never count pending/cancelled/in-progress or a different SHA's PASS as exact-head validation.

## Recent production milestones

- `72b37795680d438c34eb1693f4e3d89ff60a54bb`: infosvr stop errno normalized.
- `39da8551762facc026f8d2f8119c73b715595afa`: networkmap stop errno normalized.
- `9ed39602b2c1d699b7d28d0120e501ef519f7421`: syslogd/klogd stop errno normalized.
- `100e9cb1bd913348ea9040ce9bab6e0d912d1898`: crond stop errno normalized.
- `8536ab10583fb8533e174a17742288022f2c0f4e`: public SSH stop errno normalized.
- `91c034391e91fb1821d6610ccebc4249d9c70876`: public telnetd stop errno normalized.
- `d20f33020451f6d255e9b90d9b6d2f92f8ed086c`: Crond checker corrected.
- `ef0302af9ccb179d702a08b0ac94be4cb44d44a3`: PID 1 SSH checker corrected.
- `44178d60a90f15cda21acff5467558701a97799f`: mandatory handoff checkpoint restored.
- `6f98381226c7032a3053fc65ae8a168f95c2afc0`: SSH stop checker corrected for Process inventory.
- `38bf9960aa09ee6367a3f4dcc10ab2a52bd82beb`: PID 1 telnetd stop checker corrected.
- Earlier storage and Samba errno fixes remain in main; details are in newest-first `dev_log.md`.

## Exact first action for the next GPT

1. Poll the exact Process inventory Actions triggered by this checker commit. Inspect the first non-success step and its job log; do not treat pending as failure or pass.
2. Poll the AI handoff docs Action triggered by the handoff update in this commit.
3. Check PID 1 notification, Logger, Crond, telnetd, SSH, infosvr and networkmap workflows only on their relevant exact SHAs. 38bf PID 1 and docs are already PASS.
4. After Process inventory reaches PASS, resume the next independent source-backed lifecycle area rather than repeating RStats/LLTD and aggregate teardown reviews already completed. The shared stop aggregation preserves first errno; current RStats and LLTD stop wrappers were reviewed and appear consistent.
5. Continue source/test → one atomic commit → exact-SHA Actions. Use full blob/tree/commit and non-forced expected-SHA compare-and-swap.

## Verification boundary

- Production firmware L3 is NOT VERIFIED; physical router L4 is NOT VERIFIED.
- No full local checkout or local test execution is claimed.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending and record the current task, resulting commit SHA, tests, exact-SHA CI states and the exact first action for the next GPT. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.
