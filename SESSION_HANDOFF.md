# Session handoff — Crond checker and RC stop review

## Repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent main SHA: `91c034391e91fb1821d6610ccebc4249d9c70876`. This atomic commit changes the crond source checker and handoff records only.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Read-only; never update, rename, delete, or merge.
- PR #1 remains closed/unmerged. Do not create branches or PRs.
- No complete local checkout is available. Do not claim local GNU89/ASan, MIPS/uClibc, TRX, firmware artifact, or hardware verification.

## Active task and exact evidence

Crond source-checker correction is the immediate task. Exact-SHA Crond run #52134875060 on `8536ab10583fb8533e174a17742288022f2c0f4e` passed its three GNU89/ASan C regressions and crontab shell checks, then failed at `scripts/check_crond_lifecycle.py:112`. The generic wrapper loop still required `crond_lifecycle_lock_finish()` for `stop_crond()`; production stop now uses the dedicated `crond_stop_lifecycle_lock_finish()`. The checker already has a separate stop-specific block validating errno reset/capture and the dedicated finisher. This commit removes only stop_crond from the legacy start/restart loop.

On parent SHA `8536ab10583fb8533e174a17742288022f2c0f4e`, AI handoff docs #52134875464, infosvr #52134875476, networkmap #52134875233, process inventory #52134875215, and SSH detached rollback #52134875454 passed. Crond #52134875060 failed as above. Logger #52134875433 was queued at last inspection. A separate telnetd stop errno fix landed after 8536 in `91c034391e91fb1821d6610ccebc4249d9c70876`; its exact-head Actions were queued at last inspection. Queued/pending/in-progress are never PASS.

## Recent source milestones

- `72b37795680d438c34eb1693f4e3d89ff60a54bb`: infosvr stop errno normalized through lifecycle lock cleanup.
- `39da8551762facc026f8d2f8119c73b715595afa`: networkmap stop errno normalized.
- `9ed39602b2c1d699b7d28d0120e501ef519f7421`: syslogd/klogd stop errno normalized.
- `100e9cb1bd913348ea9040ce9bab6e0d912d1898`: crond stop errno normalized before lock cleanup and restart inventory scan.
- `0e7d03bc0afa14eabf61b68f34bd5c69781c0f1c`: Logger checker generic loop scoped to start wrappers.
- `8536ab10583fb8533e174a17742288022f2c0f4e`: public SSH stop errno normalized.
- `91c034391e91fb1821d6610ccebc4249d9c70876`: telnetd public stop now clears stale errno before its optional-stop helper.
- Earlier storage-wrapper and Samba nmbd restart errno fixes remain in main; details are in newest-first `dev_log.md`.

## Next actions

1. Verify exact-head Crond Actions for this checker correction; inspect the first failing step if any.
2. Poll exact-head Logger, Crond, telnetd-related/Process inventory, SSH, infosvr and networkmap workflows. Count only completed exact-SHA success.
3. Continue the caller-backed teardown review around `stop_services()`, `stop_services_lan_wan()`, and RStats/LLTD lock wrappers. `RC_SERVICE_STOP_INVOKE` explicitly clears errno for every independent hook, and `record_service_stop_status()` preserves the first failure with EIO fallback. Confirm there is no gap before changing it.
4. Continue source/test → one atomic commit → exact-SHA Actions. Build complete changed blobs/tree/commit and update main with `force=false` plus expected parent SHA. If main moves, refresh and rebuild.

## Verification boundary

- Current production-tree firmware L3 is NOT VERIFIED; physical-router L4 is NOT VERIFIED.
- No local build or test execution is claimed. Only exact-head completed GitHub Actions count.
- The frozen backup remains immutable.
