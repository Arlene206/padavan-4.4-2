# Cross-session execution mandate

Continue development on main, one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The backup branch is archival and immutable.

## Current repository state

- Repository: Arlene206/padavan-4.4-2.
- Development branch: main only. Product source/test baseline: 35e4a2530985ed3eb6d5271563999855a7544afc. Main currently also contains checker/continuity-only descendants; fetch the live ref before every write and use its exact SHA as expected_sha.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never write, rename, reset, merge, prune, or delete it.
- Do not create development branches or PRs. Build all changed blobs into one complete Git tree, create one commit, and advance main non-forcibly with compare-and-swap.
- PR #1 is closed; its valid CA trust-store change was ported to main at 74b66ff960457379518d13c723c44a3515e6a228. No PR action remains.

## Completed this session

### Runtime protected-listener revocation errno

Runtime listener stop failures preserve positive errno-style callback statuses. Exact Firewall Startup Stability run 52526373202 passed 33/33 on ac6dd04d08c30c0ad4ee546791d39fdcd4a14565; AI handoff, Process lifecycle/inventory and NVRAM runs 52526373224, 52526373419, 52526373170 and 52526373220 also passed on that source.

### SMB fastpath status propagation

Commit 3aa74558728c5bc8ed5ee61e84e80fd19aba5460 changes restart_all_sysctl() to use config_smb_fastpath_status(), merge failure with the first startup status, and prevent PID 1 from acknowledging an incomplete sysctl refresh. The notification-pending regression and WAN DHCP source contract are included.

### Samba daemon first-error preservation

Commit 35e4a2530985ed3eb6d5271563999855a7544afc captures nmbd and smbd transition errno immediately, captures post-transition SMB fastpath failure before diagnostics, and preserves the first error through the out/cleanup path. It includes a GNU89/Werror policy regression and source-order assertions.

### Samba transaction checker

Commit a3c6fcfe9b36ad7330a0bc4145b62587a034b55c separates start_wins()'s one-time errno snapshot contract from run_samba()'s per-operation first-error capture and conditional fallback. Exact Samba share stability run 52530630989 passed on that SHA, including the durability checker.

## Active task

Correct the final USB hotplug caller-graph checker and leave a clean, validator-compliant handoff:
- Production try_start_stor_apps() uses a multiline rc_first_service_start_status() assignment in the STORAGE_OPTWARE_START_CHILD_FAILURE branch and a separate -1 merge in the storage_optware_start_async() launch-failure branch.
- The prior USB checker asserted the conditional assignment as a single raw source substring. It failed on exact SHA ec1c76bf165fdb4f38f5ed53e0d83709e3471229 at Python line 1136 because the C call is wrapped across lines. The current workflow change normalizes whitespace, scopes the conditional merge to the child-failure branch, and separately verifies the async launch-failure branch returns the assigned result.
- The prior AI handoff run 52530630973 on a3c6fcfe9b36ad7330a0bc4145b62587a034b55c failed because the handoff lacked the exact capitalized phrase Before context exhaustion. This rewrite restores that rule and all required headings. Do not weaken the documentation validator.
- No production source change is indicated by either failure.

After the exact-head USB and AI documentation gates pass, continue the next independent P1 checked service-start caller from REFACTOR_ROADMAP.md. Do not repeat completed branch recovery, protected-listener or bounded service-stop audits without new evidence.

## Verification boundary

- Samba share stability: exact SHA a3c6fcfe9b36ad7330a0bc4145b62587a034b55c, run 52530630989, PASS. The earlier 35e4a2530985ed3eb6d5271563999855a7544afc run 52529606956 failed only because the checker expected the superseded unconditional errno snapshot; the checker-only correction passed on a3c6fcf.
- USB storage hotplug: exact SHA ec1c76bf165fdb4f38f5ed53e0d83709e3471229, run 52530335641, FAIL at inline Python line 1136 on the whitespace-sensitive multiline assignment. This commit corrects that source contract; the new exact-head run is pending.
- AI handoff: exact SHA a3c6fcfe9b36ad7330a0bc4145b62587a034b55c, run 52530630973, FAIL because Before context exhaustion was not present with the required exact capitalization. This rewrite corrects the missing rule; the new exact-head documentation run is pending.
- XY-C1 Firmware Validation run 52529607169 for product SHA 35e4a2530985ed3eb6d5271563999855a7544afc remained IN_PROGRESS at last check. No firmware L3 claim until Build, TRX verification and artifact upload all pass on the same product SHA. Physical-router L4 remains NOT VERIFIED.
- No local repository checkout or MIPS toolchain is available in this connector session. Do not claim a local execution that did not occur.

## Exact first action for the next GPT

1. Inspect exact-head USB storage hotplug, AI handoff documentation, and workflow-size Actions for this commit. Read the first failing step/log if any; do not change production code without a demonstrated defect.
2. Recheck XY-C1 run 52529607169 for product SHA 35e4a2530985ed3eb6d5271563999855a7544afc. Claim firmware L3 only if Build, TRX verification and artifact upload all completed successfully on that exact source SHA.
3. Once those gates are resolved, continue the next distinct P1 service-start/first-error caller from the roadmap. Keep physical-router L4 unverified until actual hardware evidence exists.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect live main, exact-head Actions, blockers and the first actionable next step. Update this file only when one of those facts materially changes.

## Required execution rules

- Every logical fix is one atomic main commit, assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Before context exhaustion, complete the current safe slice, inspect exact-SHA Actions, and leave the precise next action here.
- Modify source, add a meaningful regression, commit atomically, and inspect Actions attached to that exact commit. PENDING does not block independent work.
- Never force-push or write the frozen backup branch. Fetch live main immediately before every write and set expected_sha to that head.
- Do not claim tests, commits, CI, firmware builds, artifacts, or hardware checks that were not actually completed.
