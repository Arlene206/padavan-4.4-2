# Cross-session execution mandate

Recover once, then execute. An audit is a means, not the default endpoint. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected parent SHA. Do not create development branches or PRs, and never alter the immutable backup. Before context exhaustion, finish a safe slice and leave this record accurate.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent main SHA: `6f98381226c7032a3053fc65ae8a168f95c2afc0`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 remains closed/unmerged.
- No full local checkout is available. Do not claim local builds/ASan, MIPS/uClibc, TRX, firmware artifacts or hardware verification.

## Active task

One stale PID 1 source-contract assertion remains after the daemon stop wrappers adopted dedicated errno finishers:

- Exact PID 1 run #52135813182 on `ef0302af9ccb179d702a08b0ac94be4cb44d44a3` passed all compiled GNU89/ASan policy regressions, then failed the final checker because its generic entry-point loop still expected `telnetd_lifecycle_lock_finish()` for `stop_telnetd()`. Production deliberately uses `telnetd_stop_lifecycle_lock_finish()`; this commit removes only the stop wrapper from the generic start/run loop and adds a dedicated ordering/normalizer/lock-release contract.
- SSH stop checker repair `6f98381226c7032a3053fc65ae8a168f95c2afc0` separates `stop_sshd()` from the generic start/restart loop in `scripts/check_sshd_firewall_status.py`. Its Process inventory Actions were queued at last inspection.
- Crond checker repair `d20f33020451f6d255e9b90d9b6d2f92f8ed086c` passed exact Crond run #52135355028; Logger checker repair `0e7d03bc0afa14eabf61b68f34bd5c69781c0f1c` passed #52134666163.
- AI handoff checkpoint correction is in `44178d60a90f15cda21acff5467558701a97799f`; its exact docs run #52135956798 was in progress at last check.
- Earlier on 91c, Crond and PID 1 source-checker failures were both obsolete shared-finisher assertions; fixed by d20 and ef030. Process inventory failed the stale SSH checker, fixed by 6f983.
- Never count queued, pending, in-progress, cancelled or another SHA's PASS as current validation.

## Recent production milestones

- `72b37795680d438c34eb1693f4e3d89ff60a54bb`: infosvr stop errno normalized.
- `39da8551762facc026f8d2f8119c73b715595afa`: networkmap stop errno normalized.
- `9ed39602b2c1d699b7d28d0120e501ef519f7421`: syslogd/klogd stop errno normalized.
- `100e9cb1bd913348ea9040ce9bab6e0d912d1898`: crond stop errno normalized.
- `8536ab10583fb8533e174a17742288022f2c0f4e`: SSH stop errno normalized.
- `91c034391e91fb1821d6610ccebc4249d9c70876`: telnetd stop errno normalized.
- `d20f33020451f6d255e9b90d9b6d2f92f8ed086c`: Crond checker corrected.
- `ef0302af9ccb179d702a08b0ac94be4cb44d44a3`: PID 1 SSH checker corrected.
- `44178d60a90f15cda21acff5467558701a97799f`: mandatory handoff checkpoint restored.
- `6f98381226c7032a3053fc65ae8a168f95c2afc0`: SSH stop checker corrected for Process inventory.
- Earlier storage and Samba errno fixes remain in main; see newest-first `dev_log.md`.

## Exact first action for the next GPT

1. Poll this commit's PID 1 notification queue workflow and the exact Process inventory workflow triggered by 6f983; inspect any new assertion failure.
2. Poll AI handoff docs for 44178 and the latest docs-triggering commit; retain the mandatory checkpoint sections/phrases.
3. Poll telnetd, SSH, Crond, Logger, infosvr and networkmap Actions on their relevant exact SHAs. Pending is not PASS.
4. Resume RStats/LLTD stop and shutdown aggregation review only with concrete evidence; the central stop aggregator and reviewed RStats/LLTD paths currently appear sound.
5. Use source/test → one atomic commit → exact-SHA Actions, with full blob/tree/commit and non-forced expected-SHA CAS.

## Verification boundary

- Production firmware L3 is NOT VERIFIED; physical router L4 is NOT VERIFIED.
- No full local checkout or local tests are claimed.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending and record current task, commit SHA, tests, exact-SHA CI states and the exact first action for the next GPT. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If these facts and the first action remain accurate, leave the handoff untouched and do not create a no-op commit.
