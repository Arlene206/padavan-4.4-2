<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R24; xTun startup firewall-chain ownership)

# Cross-session execution mandate
- This repository is one continuous development effort across GPT conversations. Recover once, then execute; do not repeat closed audits.
- All engineering changes and commits stay on main. No development branches, pull requests, force-push or changes to the frozen backup.
- Each multi-file logical change uses Git data APIs to create all blobs, one tree, one atomic main commit, followed by a non-forced expected-SHA compare-and-swap of main.
- Before context exhaustion, finish the current safe slice, record exact commit and CI state, and leave the next concrete task. Do not ask the user what to do next.

## Mandatory handoff checkpoint
- Every session must inspect live main, this handoff, the roadmap and relevant exact-head Actions before ending.
- The checkpoint is mandatory; a document edit is conditional.
- If the facts and first action remain accurate, leave the files untouched; do not create no-op commits.

## Current repository state
- Repository: Arlene206/padavan-4.4-2; active development branch: main.
- This checkpoint is the current main commit; fetch live main to obtain its exact SHA before continuing.
- Frozen archival branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807. Owner-designated read-only: never modify, delete, rename, recreate, rebase, merge or prune it.
- Startup recovery and the main/backup comparison were already completed in the preceding takeover. Do not repeat the broad startup audit; inspect this handoff, live main and relevant exact-SHA Actions.
- Legacy PR #1 is closed and unmerged. Do not resume it or create another PR.
- No local checkout/compiler test was performed in this environment. Do not claim local compilation or runtime validation.

## Active task
xTun lifecycle correctness, policy-rule ownership and firewall-chain reuse:
- Exact source SHA 9af4e1caca5cc1eaa34e3f9b4b76ecd57806a260: xTun lifecycle #48767701145 PASS; Process inventory #48767701327 PASS; AI handoff #48767701191 PASS. This confirms the successful-stop subprocess environment isolation and exact xTun/xTun_backup/xTun2 route-table matching.
- A caller-backed start-path defect was found: when iptables -N failed, net_start() treated that as “chain already exists”, ignored parent-hook deletion errors, then flushed/zeroed the chain anyway. A failed detach could mutate an active firewall chain. The new implementation checks the exact chain snapshot, returns the original create error if the chain is absent, propagates inventory/detach errors, and only flushes after every parent hook has been removed. Regressions inject NAT/filter/mangle detach failures (65/66/67) and assert neither -F nor -Z runs.
- XY-C1 path filter now includes trunk/user/xTun/**. Exact-source firmware runs #48766982691 (32f) and #48767523825 (a92) were still building at last poll; TRX verification and artifact upload remain pending. Exact 9af XY run #48767701178 completed successfully as host-only validation, with Build/TRX/artifact correctly skipped for its test-only change.
- The new source SHA from this commit requires fresh exact-head xTun, Process, AI and XY-C1 validation.
- No local shell execution, firmware build, or physical-router test is claimed.

## Verification boundary
- Exact SHA 9af4e1caca5cc1eaa34e3f9b4b76ecd57806a260: xTun lifecycle #48767701145 PASS; Process inventory #48767701327 PASS; AI handoff #48767701191 PASS. xTun run covers network-start failures, exact policy-table identity, ACL, checked-config teardown, first-error/idempotence, CLI status precedence, successful stop and unknown-command rejection.
- XY-C1 #48767701178 for test-only 9af completed successfully. Firmware input detection completed; Build XY-C1, TRX verification and artifact upload were all SKIPPED, and host-only validation PASS. This is the expected non-production-input result.
- XY-C1 #48766982691 for source 32f and #48767523825 for source a92 both detected production inputs and had Build XY-C1 IN_PROGRESS at last poll; TRX and artifact steps were still pending. Neither exact source had completed L3 gates.
- The current net_start firewall-chain reuse source/test slice requires fresh exact-head xTun, Process inventory, AI handoff and XY-C1 runs. The xTun path trigger is now enabled.
- No local shell/compile run or hardware router validation is claimed. Firmware L3 requires exact-source Build, TRX verification and artifact upload all PASS. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT
1. Inspect exact-head xTun lifecycle, Process inventory, AI handoff and XY-C1 runs for the startup firewall-chain ownership fix. Diagnose any failed first-causal job-log step.
2. Confirm Build XY-C1, TRX verification and artifact upload separately for this exact source SHA; older 32f/a92 builds are not substitutes.
3. After validation, address the next caller-backed xTun route issue: DNS route detection currently uses substring grep on "$DNS dev $IFACE", which can confuse address/interface prefixes. Replace with exact destination and dev-token matching plus regression cases only after confirming route data format.
4. Keep one complete Git tree/one atomic commit per logical fix; update main non-forced with expected SHA. Do not force-push or touch the frozen backup. No local/hardware test claims.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
