## 2026-12-29 continuation checkpoint — MTD Optware stop errno

## Current repository state

- Production fixes already committed: `a5a1481b923a222265fd33bd75d41432bfb7491e` PID 1 LAN caller errno propagation; `d09260ecb80a51c4eb5d9b75eff45f7626c14a3b` watchdog NTP refresh errno preservation; `65364afbb103b91cbb57d007c3def9a24bbf76c7` eight wireless AP startup preflight errno restorations.
- Regression/doc fixes: `8272ca206995dc591e3319eb2b550a023accbb43` fixes LAN checker assert style; `e7faa7ff5c30d560a4215e27bf3577a1690a14b1` keeps roadmap below the unchanged 128 KiB limit; `f3907fe806ced60a2698852c76495f4d95e685b9` restores mandatory checkpoint contract; `453ca4b96ea7b907200ca3531cde3c87df741924` fixes wireless diagnostic normalization and updates Process lifecycle caller checks; `8447e38e856edc373f79e01735edba587cedf98c` fixes the LAN whitespace assertion by stripping the normalized separator.
- Wireless radio state run #52477874665 on `453ca4b` PASS. Process lifecycle run #52477874606 on `453ca4b` failed after the new LAN ordering contract passed, because a strict empty-slice assertion ignored the space inserted by `" ".join(init_body.split())`. The fix is committed at `8447e38`; exact Process run #52478515848 was still in progress at last poll. Other `8447e38` workflows were queued/in progress; poll exact SHA.
- New source defect: `stop_rwfs_optware()` in `trunk/user/rc/src/common_ex.c` loses operation errno across the early SIGCHLD-mask diagnostic and the final worker/group failure diagnostic. This slice captures/restores the early SIG_BLOCK failure and normalizes the final stop result before restoring it after logging. `storage_optware_stop_result_errno()` and GNU89 policy assertions cover success, positive errno and fail-closed negative status.
- `scripts/check_storage_service_stop_errno.py` now checks both source-order restoration paths. `.github/workflows/storage-service-stop-errno.yml` adds path filters for `common_ex.c` and Optware policy/test files and compiles/runs the Optware policy test. The broad storage-hotplug workflow already includes this policy test and source path coverage.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify/delete it or develop on `work/*` refs.

## Active task

Validate this MTD Optware stop errno fix on its exact SHA through the dedicated storage-stop and storage-hotplug Actions. Repair source-checker or GNU89 test failures. Poll the pending Process lifecycle run on `8447e38` and other exact-SHA workflows; continue independent production work while CI is queued.

## Verification boundary

- Wireless radio regression is verified on `453ca4b`; the Process lifecycle workflow on `8447e38` was still in progress at last poll. This Optware fix is new and has no exact-SHA Actions result yet.
- No same-SHA firmware L3 Build/TRX/artifact evidence or physical-router L4 verification is claimed.

## Exact first action for the next GPT

Fetch live `main`, inspect exact-head storage-stop and storage-hotplug workflow runs, then check Process lifecycle on `8447e38`. Fix any failure from its job logs. Continue independent confirmed P1 production work without waiting for queued workflows. Startup recovery has already been done once; do not repeat it or touch the frozen backup branch.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. Record material changes to CI conclusions, the engineering baseline, active task, validation boundary and exact first action. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

One logical task, one atomic main commit: use Git data APIs to create all blobs, one tree and one commit, then update `main` with non-forced compare-and-swap against the expected parent SHA. Before context exhaustion, finish the safe source/test slice, inspect its exact-SHA Actions, and update this handoff when material facts change. Never force-push or expose partial multi-file commits. Do not ask the user what to do next.
