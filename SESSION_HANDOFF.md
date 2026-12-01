# Current handoff — 2026-11-30

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`; live main at this checkpoint parent: `c99668eb1b8de3482604501dbf1efdce35d01fd2` (`test(rc): accept captured NAT helper status in source contract`).
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Keep it read-only.
- Startup recovery and bootstrap/protocol/handoff reading were completed once in this continuing project. Do not repeat those completed audits.
- The netfilter conntrack gate is implemented in `e1d82bf5ad4bd1a3251473fd02148fd79ddf3a48`; `6f053e714e7c6e62b23c2854afeb4ad0af920200` repaired the notification path list, router-mode source contract and initial handoff structure. `c99668e` updated the stale NAT-helper call-count contract.

## Active task
- The production conntrack gate and checker corrections are committed. The latest AI handoff run #46552794991 failed for one exact-string governance requirement: the active handoff described a single full-tree commit but did not contain the validator's literal phrase `one atomic main commit`. Add that phrase in the cross-session mandate; do not weaken the validator.
- The checker correction in `c99668eb1b8de3482604501dbf1efdce35d01fd2` recognizes the two valid NAT status aggregation forms: one direct standalone-firewall merge and one captured netfilter status merged into the action result.

## Verification boundary
- On parent SHA `6f053e714e7c6e62b23c2854afeb4ad0af920200`: PID 1 notification #46552362699, AI handoff #46552362378 and router-mode update #46552362479 PASS. Firewall #46552362475, USB modem #46552362481, Process inventory #46552362372 and XY-C1 #46552362493 FAIL at the same stale assertion in `check_modem_wan_start_status.py`; preceding C/runtime tests passed, and XY Build/TRX/artifact steps were skipped.
- On current parent SHA `c99668eb1b8de3482604501dbf1efdce35d01fd2`: MiniUPnP select #46552794734, NFQUEUE/SSDP #46552794802 and UDP #46552794874 PASS. AI handoff #46552794991 FAIL only because the handoff omitted the exact phrase `one atomic main commit`. Firewall #46552794746, USB modem #46552794824, XY-C1 #46552794858, WAN route #46552794984, Process inventory #46552794691 and 802.1x #46552794758 were IN_PROGRESS at the last poll.
- Exact XY-C1 validation of `c99668e` is running; do not claim Build/TRX/artifact PASS until all three corresponding steps complete successfully.
- No local checkout, local C compilation or local firmware build is claimed. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT
1. Refresh main and check the exact-SHA AI handoff rerun after adding the required cross-session phrase. If it fails, inspect the validator's specific missing string; do not weaken the checker.
2. Check exact-SHA Firewall Startup, USB modem identity, Process inventory, WAN route and XY-C1 runs for `c99668e`. Diagnose any remaining failure in its first failing step.
3. For the exact current source SHA, require XY-C1 Build, TRX verification and artifact upload all PASS before claiming firmware L3.
4. Continue into the next clear userland stability/security defect; pending unrelated Actions do not block independent work.

## Mandatory handoff checkpoint
The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Constraints
- Do not modify the frozen backup branch.
- Do not force-push, publish partial multi-file commits or infer PASS from PENDING/CANCELLED runs.
- Prefer source fixes and regression tests over repeated analysis, audits or documentation-only churn.

# Cross-session execution mandate
Continue the same implementation stream across GPT conversations. For each logical source/test/workflow slice, publish one atomic main commit after creating all blobs, one complete Git tree and one commit parented to live main; update main with `force:false` and `expected_sha`. Before context exhaustion, finish the safe slice, verify exact-SHA Actions and leave the next GPT a precise first action. Do not ask the user what to do next.
