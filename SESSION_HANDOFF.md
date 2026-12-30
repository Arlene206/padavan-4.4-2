# Session Handoff

# Cross-session execution mandate

This repository is one continuous engineering effort across ChatGPT conversations. Continue from the exact live `main` state and the recorded active task; do not restart completed audits. Ship each logical change as one atomic main commit. Before context exhaustion, finish the current safe slice, record its commit and exact validation state, and leave the next GPT one concrete first action. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; all active development and validation target `main`.
- Parent SHA before this checkpoint commit: `ff53aacba9384279ea6a682ad82d72f943c37221`.
- Frozen archival backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It remains immutable; do not modify it.
- Changes are published through Git data APIs: create all changed blobs, construct one complete tree, create one commit, then update `main` non-forcibly with `expected_sha` equal to the parent SHA.
- Each logical source/test/checker task is one atomic main commit. Never create per-file half-commits, force-push, or overwrite a concurrently advanced branch. Re-fetch `main` before every update.
- Preserve GNU89, uClibc/MIPS, existing ABI, and runtime ordering. Source contracts supplement—not replace—runtime regressions.
- No local firmware checkout/build or physical-router verification was performed in this work segment.

## Active task

- Completed the bounded `trunk/user/rc/src/net_ppp.c` `eval()` caller/errno audit.
- Production fix `751e1a1fdd54e2e88a9df21d87ba06716fc7a73c` normalized both RPL2TP launcher outcomes in `start_rpl2tp()` through `rc_service_eval_failure_errno(status, errno)`. A normal positive child exit is a wait status, not errno; absent a captured syscall errno it maps to EIO. The captured errno is restored after diagnostic logging and daemon rollback.
- Audited the remaining direct calls: `safe_start_xl2tpd_locked_with_policy()` clears errno immediately before `eval()` and only stores captured errno/EIO; `launch_wan_pppd_locked()` retains launcher status separately and records only captured errno/EIO; the rollback `mwan.sh --cleanup` call returns a cleanup status to its rollback caller, not an errno side channel. No additional confirmed status-to-errno defect remained in this file.
- RPL2TP checker correction `3c06af777eda34f79cad6b90180206e7029bb6bc` passed exact-head WAN route #52661804127, HTTPD #52661804095, and XY-C1 #52661804064. XY-C1 overall PASS is not counted as firmware L3 unless Build/TRX/artifact steps actually ran.
- Checker commit `ff53aacba9384279ea6a682ad82d72f943c37221` updates the process-lifecycle rstats matcher from the obsolete positive-status-as-errno expression to `rc_service_eval_failure_errno()`.
- The next development task is the caller-backed PID 1 / Optware result and retry state-machine audit in `trunk/user/rc/src/common_ex.c` and `trunk/user/rc/src/init.c`; trace complete callers and state transitions before making any source change.

## Verification boundary

- On production SHA `751e1a1fdd54e2e88a9df21d87ba06716fc7a73c`, VPNC attach #52661508223, Process lifecycle inventory #52661508221, HTTPD #52661508330, IPv6 service type #52661508326, PPP options #52661508301, WAN DHCP callback #52661508332, AP/router #52661508254, VPN server lifecycle #52661508230, NVRAM audit #52661508299, and Wireless DBDC #52661508158 completed successfully.
- WAN route #52661508234 and XY-C1 #52661508188 failed before completion because that SHA's PPPoE-MWAN checker referenced undefined `source` instead of loaded snapshot `PPP`. The runtime checks preceding it passed, but XY-C1 firmware build was not reached. Commit `3c06af777eda34f79cad6b90180206e7029bb6bc` corrected the binding; its exact-head WAN route, HTTPD and XY-C1 runs completed successfully as listed above.
- On parent SHA `025906f28de3684e59a8eed18d8e14bcec5001b4`, HTTPD #52662305637, service lifecycle ESRCH #52662305552, and LLTD lifecycle #52662305548 passed. Process lifecycle #52662305551 failed only at its final source-contract step: the rstats matcher still expected the old positive-status-as-errno expression, while production correctly calls `rc_service_eval_failure_errno()`. Earlier runtime and integration checks in that job passed.
- Follow-up checker commit `ff53aacba9384279ea6a682ad82d72f943c37221`: Service lifecycle ESRCH #52663281795 completed SUCCESS; Process lifecycle #52663281785, LLTD #52663281857, and HTTPD #52663281775 were IN_PROGRESS at the last poll. Do not report them as PASS until rechecked.
- AI handoff #52661026739 on `6c635ba482276fcee3f979c1c77d95d97ec40213` failed because the previous handoff lacked `# Cross-session execution mandate` and `Before context exhaustion`. This checkpoint adds both; the exact-head AI docs run is expected to be triggered and must be checked.
- No local compilation, firmware artifact, or hardware L4 result is claimed.

## Exact first action for the next GPT

1. Fetch the live `main` SHA and inspect all push-triggered Actions for the current checkpoint commit. Recheck Process lifecycle #52663281785, LLTD #52663281857 and HTTPD #52663281775, and inspect the AI handoff run created by this file change. Investigate any failed job at its first causal log.
2. Continue the bounded caller-backed PID 1 / Optware state-machine audit in `trunk/user/rc/src/common_ex.c` and `trunk/user/rc/src/init.c`. Follow startup result propagation, deferred retry/deadline handling, child reaping, signal-mask restoration and teardown paths; implement a regression-backed fix only when a concrete defect is reproduced.
3. Keep the sequence source change → targeted regression → one atomic main commit → exact-SHA Actions. PENDING does not block independent checks.

## Mandatory handoff checkpoint

**The checkpoint is mandatory; a document edit is conditional.** Before ending a session, inspect live `main` and the frozen backup, compare the engineering/source baseline with this file, and recheck relevant exact-head Actions. Verify the active task, validation boundary, blockers, and the exact first action for the next GPT.

If any next-session-critical fact is missing, stale, or changed, update this file and commit the correction. Record relevant Actions that move from PENDING to PASS/FAIL. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not manufacture a documentation-only commit when the checkpoint is already accurate.

## Mandatory execution rules

- Recover once per handoff, then implement; do not loop on completed audits or use documentation as a substitute for source fixes.
- Work in this order: source change → targeted regression → atomic commit → exact-SHA Actions inspection. PENDING workflows do not block independent work.
- One logical task, one atomic commit. Never create partial per-file commits, force-push, or modify the frozen backup.
- Never claim tests, Actions, firmware artifacts, or hardware validation that were not directly observed.
- Keep this handoff complete and update it before the next session ends.
