# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent `main` for the current storage-hotplug checker correction: `06a5e57052664fdc7fa452e5763b6d58ada46189`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 remains closed/unmerged. No complete local checkout was used.

## Active task

Fix MiniUPnP lifecycle-wrapper errno loss on lock-acquisition failure:

- Six public lock-owning operations in `services_ex.c` saved a positive lock errno, logged the failure, then returned without restoring `errno`: `start_upnp()`, `stop_upnp()`, `check_upnp_wanif_changed()`, `restart_firewall_with_upnp_lifecycle_lock_status()`, `update_upnp_with_start_policy()`, and `restart_upnp()`.
- This is observable to actual callers: `start_services_once()` clears errno, calls `start_upnp()`, and captures errno for first-error aggregation; `stop_services_lan_wan()` uses `RECORD_SERVICE_STOP` around `stop_upnp()`; firmware-update stop sequencing also records errno from `stop_upnp()`. A logger-clobbered errno therefore corrupts first-failure provenance.
- This slice adds `miniupnpd_lock_failure_restore_errno()`, which normalizes missing errors to EIO and restores errno after diagnostics. The six public wrappers use it; the policy regression simulates errno clobber; the exact-source checker verifies capture → log → restore.
- Parent main SHA: `bdd54ad044e68b402b186d060975ebaa760bddcd`. Exact Actions for the resulting SHA must be checked.

## Exact first action for the next GPT

1. Query every push Action for the storage-hotplug checker correction commit SHA and require the `USB storage hotplug stability regression` to pass; inspect any failed job log before changing assertions.
2. Reconcile the remaining exact `06a5e57052664fdc7fa452e5763b6d58ada46189` Actions, especially XY-C1 Build/TRX/artifact and Wireless DBDC cross-build. Do not count the parent or a checker-only descendant as firmware validation for a different production SHA.
3. When the exact-head CI state is reconciled, take the next distinct, caller-backed P1 task from `REFACTOR_ROADMAP.md`. Do not repeat `try_start_stor_apps()` errno or the storage lock errno audit.
4. Continue source/test → one atomic full Git tree/commit → exact-SHA Actions. Pending CI does not block independent work; no speculative edits or force push.

## Verification boundary

- The code in this commit is checked by the repository's host policy test and source-contract workflow; exact Actions state is recorded by the next session after querying the commit SHA.
- The production source is distinct from the earlier firmware-validated SIGCHLD fix `5dac71981e4ac616052ff455f113ebf9aafb078a`.
- No local build/test, MIPS/uClibc build, TRX, physical-router or L4 result is claimed for this slice.

## Prior completed verification

- `5dac71981e4ac616052ff455f113ebf9aafb078a`: XY-C1 build, TRX verification, artifact upload and associated host regressions completed SUCCESS.
- `632c1635920b4d0ad9e12b0e9eca8db4faf10ae4`: all listed push Actions completed SUCCESS; XY-C1 Build/TRX steps on that checker/docs-only ## Exact first action for the next GPT

1. Fetch live `main` and inspect push Actions for the MiniUPnP errno-fix SHA. Check `MiniUPnP daemon lifecycle` first, then all other runs on that exact SHA; inspect any failed job log before changing code.
2. Reconcile outstanding validation runs for parent `bdd54ad044e68b402b186d060975ebaa760bddcd`; do not treat PENDING as PASS and continue independent work.
3. After the MiniUPnP fix passes, continue caller-backed HTTPD/service lifecycle errno and rollback review; avoid re-auditing DNSMasq unless fresh evidence appears.
4. Use source/test → one atomic commit → exact-SHA push Actions, with full tree creation and non-forced expected-SHA update only.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending and record the active task, production source baseline, exact-SHA Actions states and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If these facts and the exact first action remain accurate, leave the handoff untouched and do not create a no-op commit.
