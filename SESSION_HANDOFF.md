# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. Each logical slice must create all required blobs, one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, every session MUST inspect the live repository state, exact-head Actions, current active task, validation limits, blockers and the precise first action for the next session.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent SHA for this PATH/optional environment refinement and checker repair: `cab3bc25abc851ae57ba55248c2faa966518e32e`. Fetch live main before every further write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and untouched.
- Legacy PR #1 remains closed and unmerged.
- Exact product-source XY-C1 run #47160989028 was building `cab3bc25abc851ae57ba55248c2faa966518e32e`; Build was in progress and TRX/artifact steps pending at last inspection. Do not claim L3 until exact-head Build, TRX and artifact all pass. Physical-router L4 remains NOT VERIFIED.

## Active task

### Keep PATH required while optional PID 1 identity variables degrade gracefully

- uClibc-ng 1.0.51 `putenv()` can return -1 on allocation failure without setting errno. The helper `init_router_result_from_putenv()` captures the first reported error and uses ENOMEM when errno is unset.
- The preceding cab3 implementation incorrectly treated PATH, SHELL, USER and HOME as equally fatal. PATH is required for child command lookup. SHELL/USER/HOME are optional context because the recovery shell supplies its own explicit envp.
- This slice keeps PATH as the only required entry, attempts every environment assignment, records optional errors separately, allows router initialization when PATH succeeds, and merges optional failures into DEGRADED without preventing ready-state/event processing.
- Exact cab3 MDEV #47160988887 failed at duplicate readiness assertion `check_dev_init_boot.py:401`; HTTPD #47160988852 failed its separate inline source checker in `.github/workflows/httpd-security.yml`. Both checker sets are synchronized in this commit.
- Exact cab3 NVRAM transaction-boundary #47160989043: SUCCESS. Exact cab3 AI handoff #47160988780, DNS forwarder #47160989161, NFQUEUE #47160988766, select #47160988855, UDP #47160989038, 802.1x #47160988765, watchdog #47160988874, emergency shutdown #47160988982, firewall #47160988896, timezone #47160988723, AP/router mode #47160988859, DNSMasq #47160988826, notification queue #47160989191 and process lifecycle inventory #47160988858: SUCCESS.
- At last poll Process fail-closed #47160988937 and AliyunDrive #47160989030/USB storage #47160989138 were still in progress; verify their final status for the prior SHA but prioritize the new exact-head workflow results.

## Verification boundary

- The host regression is compiled in the MDEV and Process workflows under GNU89 + ASan/UBSan; no local checkout was available in this execution.
- This changes product-source `init.c`; old d90 L3 evidence is not transferable. Require this exact new-head XY-C1 Build, TRX and artifact verification before claiming L3. Physical L4 remains NOT VERIFIED.
- Exact cab3 NVRAM boundary audit passed; reopen only if a later exact-head run fails.

## Exact first action for the next GPT

Fetch live main and exact-head Actions for this change. Confirm MDEV and HTTPD duplicate assertions accept the required-PATH gate and optional-environment DEGRADED merge; inspect any first failure in its actual job log. Also verify Process and AliyunDrive/USB outcomes. Check the exact-head XY-C1 Build, TRX and artifact steps before assigning L3. Then continue the next concrete PID 1 startup-result/error-propagation defect without repeating completed audits. Keep the backup frozen and L4 NOT VERIFIED.