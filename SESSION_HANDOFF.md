# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Recover once, then spend effort on product-source fixes, focused regressions and exact-SHA validation. Do not repeat completed audits or stop at analysis.

- Work on main only. One logical task = one complete Git tree and one atomic main commit. Update main with a non-forced expected-SHA compare-and-swap.
- Never force-push, publish partial multi-file commits, or create branches/PRs. A PENDING independent workflow does not block other work.
- Do not claim a test, firmware build, artifact or hardware check unless its exact evidence was inspected.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and record the exact source SHA, relevant Actions evidence, remaining verification boundary, and the first concrete action for the next session. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all facts and the first action remain accurate, leave the file untouched and do not create a no-op commit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; active branch: main.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Preserve permanently; never modify, delete or use it as a workspace.
- Parent main SHA for this slice: 0289d96bdad71e24289059503df9d2fa2ff371f4. This commit treats IPv6 PCP MAP delete result -2 from upnp_delete_inboundpinhole() as success because the pinhole/firewall rule is already absent; backend failures remain failures.
- The prior 8c394c7 commit archived 101 complete log records in docs/dev-log/2026/12/part-077.md and updated the archive index. Commit 0289d96 changed the PEER checker marker to stable comment text.

## Active task

- Production source: trunk/user/miniupnpd/miniupnpd-2.x/pcpserver.c.
- Regression: scripts/test_miniupnpd_pcp_map_delete.py, compiled as GNU89 with -Wall -Wextra -Werror, ASan and UBSan in the MiniUPnP config workflow.
- Contract checker: scripts/check_miniupnpd_pcp_peer_conntrack.py requires the production -2 normalization and the new runtime test. Config path filters already include source, runner and checker.

## Verification boundary

- Parent main SHA 0289d96bdad71e24289059503df9d2fa2ff371f4: exact-head Actions were in progress when inspected. The AI handoff, MiniUPnP config and nft callback runs must be polled; do not infer PASS from PENDING.
- The prior ce12a2d config failure was a stale PEER-checker scope assertion; commits 8c394c7 and 0289d96 repaired it. The prior handoff failure was the overfull 121-entry root log; 8c394c7 archived 101 records and restored the rolling window.
- Exact-head Actions for this source/test commit are not yet observed. Require the new test_firewall_delete_missing_rule_is_success case, all existing PCP MAP cases, the PEER source checker, and AI handoff to pass.
- No local checkout/build or physical-router test was performed here. No firmware L3 or router L4 claim.

## Exact first action for the next GPT

1. Fetch live main and exact-head Actions for this commit. Verify the config workflow passes test_firewall_delete_missing_rule_is_success, all existing PCP MAP cases and the PEER checker; verify AI handoff PASS.
2. Then leave the consecutive MiniUPnP PCP slice. Reconcile current P1 dashboard and newest dev_log.md entries; inspect the still-open network/wireless/router-state work in trunk/user/rc/src/net_wifi.c restart/reload paths. The WDS/APCLI/DBDC startup/rollback review is recorded closed without a new defect; do not repeat it absent new evidence.
3. Continue one caller-backed source defect per atomic commit and keep this handoff tied to live main.

Before context exhaustion, record exact main SHA, relevant Actions status and the first next action; never create a no-op commit.
