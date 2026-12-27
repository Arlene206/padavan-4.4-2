# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Base main before the PID 1 monitor-start fix: `4e6a44e460a418e69e31d4184512ba9b1ffea064`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 remains closed/unmerged. This session uses GitHub Git object APIs; no complete local checkout was used.

## Active task

Preserve the real launch errno for PID 1's required `detect_link` and `detect_internet` startup:

- In `init_router()`, both launch blocks captured `errno` immediately after the launcher call and included it in diagnostics, but merged only the returned status through `rc_first_service_start_status()`.
- `start_detect_link()` and `start_detect_internet()` can return `-1` after exec/readiness failure while preserving the actual positive errno. Their rollback helpers restore the captured error after diagnostics.
- The old merge discarded an available errno and degraded causes such as `ENOENT` to raw `-1` in `boot_services_status`.
- This slice changes both merges to `rc_service_start_status_with_errno()`, adds regression coverage for ENOENT/EACCES, diagnostic errno clobber, first-failure precedence and EIO fallback, and extends `check_dev_init_boot.py` to assert both exact call sites.
- Source parent: `4e6a44e460a418e69e31d4184512ba9b1ffea064`. Fetch the resulting commit SHA and exact Actions before claiming validation.

## Verification boundary

- No local compiler or test execution is claimed; files were read and modified through GitHub APIs.
- `.github/workflows/process-lifecycle-regression.yml` already watches `rc.c`, `service_start_status.c`, and `check_dev_init_boot.py`, compiles the policy test and runs the source checker.
- Require exact-SHA Process inventory/lifecycle regression and XY-C1 Firmware Validation to pass before claiming compiled/target validation. Physical router L4 remains NOT VERIFIED.
- Do not repeat the already traced `try_start_stor_apps()` hotplug errno audit or storage-daemon lock errno audit.

## Exact first action for the next GPT

1. Fetch live `main` and query every push Action for this PID 1 monitor-start fix SHA. Require `Process inventory and lifecycle fail-closed regression`, `XY-C1 Firmware Validation`, `AI handoff documentation contract`, and affected dependent workflows to pass; inspect full job logs for any failure.
2. Confirm the exact checker binds both monitor launchers to the errno-aware aggregator, and the `service_start_status.c` regression compiles and passes.
3. Continue the next distinct caller-backed P1 RC/PID 1 startup or service-lifecycle rollback defect from `REFACTOR_ROADMAP.md`. Do not change policy speculatively.
4. Continue source/test → one complete Git tree/commit → exact-SHA Actions. Pending CI does not block independent work; no force push, PR, or development branch.

## Prior completed verification

- `4e57daaaed334794e46d0f018e68c7c81da87bfe`: storage-daemon lock errno regression PASS.
- `314dd7d646c6ce90fed08bf7b821bdb8c38875fb`: AI handoff documentation contract PASS.
- `5ac71981e4ac616052ff455f113ebf9aafb078a`: XY-C1 Build, TRX verification, and artifact upload PASS.
- Immutable backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged.
