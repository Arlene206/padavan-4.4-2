# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main before this boot-module checker correction: `d4e664a6650c81285b0a8a72f9d274718bf639ac`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 remains closed/unmerged. No local checkout was used.

## Active task

- `450d0ddb03ef70aff64cc301bda33## Active task

- `450d0ddb03ef70aff64cc301bda33d2a581b3f8f` fixed the errno-aware boot aggregation of required `detect_link` and `detect_internet` monitor launches.
- `a4d5f93c7bcf16676c891d14310fe316e240cf77` fixed errno propagation from PID 1's optional `started_script.sh` and `/usr/bin/autostart.sh` launchers.
- Exact `a4d5f93c...` Process inventory run #52152889223 PASS; detect_link #52152886989 PASS; detect_internet #52152887374 PASS; USB storage hotplug #52152887187 PASS.
- The exact a4d5 XY-C1 run #52152887009 failed at `scripts/check_rc_boot_module_loads.py:102`: its old source assertion still required `rc_first_service_start_status()` for `detect_link_start_status`, despite the intentional errno-aware aggregator from `450d0ddb...`. This was a source-checker failure before target firmware validation; preceding host C policy tests passed.
- The same a4d5 mdev config run #52152887434 failed on stale optional-script assertions in `check_dev_init_boot.py`. Concurrent main commits `fe6e56de5d4b01a6a04dfb4e8a51fced95fb231e` and `d4e664a6650c81285b0a8a72f9d274718bf639ac` removed those stale expectations; mdev C regressions had passed before the checker failed.
- Handoff validator issue is repaired: exact AI handoff documentation Action #52153350576 on descendant `52976175435f1d599117e0f4c2310db4f794e528` PASS.
- This change updates the remaining XY-C1 module source checker to require captured errno and the errno-aware aggregator for both monitor launches. Exact current Actions are pending; no firmware Build/TRX/artifact PASS, local compile or hardware validation is claimed.

 test execution is claimed; files were read and modified through GitHub APIs.
- `.github/workflows/process-lifecycle-regression.yml` already watches `rc.c`, `service_start_status.c`, and `check_dev_init_boot.py`, compiles the policy test and runs the source checker.
- Require exact-SHA Process inventory/lifecycle regression and XY-C1 Firmware Validation to pass before claiming compiled/target validation. Physical router L4 remains NOT VERIFIED.
- Do not repeat the already traced `try_start_stor_apps()` hotplug errno audit or storage-daemon lock errno audit.

## Exact first action for the next GPT

1. Fetch live `main`; inspect the AI documentation workflow triggered by this checkpoint commit and require `AI handoff documentation contract` to pass. If it fails, inspect the exact job log; do not repeat the previous stale missing-checkpoint failure blindly.
2. Reconcile the exact `a4d5f93c7bcf16676c891d14310fe316e240cf77` Actions: Process## Exact first action for the next GPT

1. Check every push Action for this checker correction SHA. Require XY-C1 Firmware Validation, Process inventory and lifecycle regression, and AI handoff documentation to pass; inspect logs for any failure.
2. Confirm `check_rc_boot_module_loads.py` now distinguishes the errno-aware detect_link/detect_internet merge from simple dnsmasq/WINS status aggregation.
3. The a4d5 mdev checker failure was addressed by `fe6e56de...` and `d4e664a...`; inspect a current exact-head mdev action rather than changing that C source.
4. After CI is clean, continue a distinct caller-backed P1 PID 1 or service-start result path from `REFACTOR_ROADMAP.md`. Do not repeat the already fixed monitor and optional-script caller audits.
5. Continue source/test → one complete Git tree/commit → exact-SHA Actions. Use non-forced expected-SHA updates only; no branches, PRs or force push.

anged.
