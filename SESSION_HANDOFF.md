# Cross-session developer handoff

## Current repository state

- Main parent before this slice: eaf122aed3e2e031a3a50cf7fe320feb89e7e995 — docs: require accurate end-of-session handoff checkpoint.
- Selector-generation production change: ancestor 94b67d48d376821128277780738ca660022a2549. Later commits corrected WAN route, LAN bridge-wait, modem-start and Process-integration source contracts for the new switch selector API.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807. Preserve unchanged. PR #1 remains closed and unmerged.
- Latest completed parent SHA eaf122aed3e2e031a3a50cf7fe320feb89e7e995 passed its eight push-triggered Actions, including AI handoff #53014563016. The current slice adds a fail-closed guard to existing WAN bridge rollback and source-backed regressions.

## Active task

1. Verify exact-head Actions for the new existing-bridge rollback fix: bridge membership policy regression, WAN teardown source contract, AI handoff and workflow-size guard. Diagnose failures from logs; do not record PENDING as PASS.
2. Continue the WAN rollback audit for any other partial topology mutation that can reactivate forwarding after cleanup becomes uncertain.
3. Follow with another bounded source fix only when its failure path is supported by code and a regression.

## Verification boundary

- Older exact-SHA 94b runs: WAN DHCP callback #53013260804 PASS; WAN route #53013260825 FAIL on the pre-wrapper switch function locator; LAN bridge waits #53013260470 FAIL on the pre-wrapper locator; WAN teardown #53013260480 FAIL on the old zero-argument config_soft_bridge_lan call.
- Route and bridge-wait locators were corrected in 8d0d283941c026aa20c19354ccf560f3b2d66c84; additional modem/Process checker signatures were corrected in 16828850ab2c2b5a7fac9e4bb7e8387f60c6e1a2; route selector/PHY order was corrected in a71431558557ae9083f0f0ab75647fc47074c53e.
- Selector hand-off validation: WAN route #53014174175 PASS; WAN teardown #53014340429 PASS; workflow-size #53014340277 PASS. Exact eaf122 actions #53014562916, #53014562917, #53014562946, #53014562978, #53014562980, #53014563016, #53014563024 and #53014563042 all PASS.
- This slice changes WAN rollback source, shared bridge-membership policy and regression tests, plus the WAN teardown integration contract and continuity records. No local checkout is mounted; no local compile, C unit test or Python checker run is claimed. The new exact-head CI must verify the change.
- Firmware TRX/artifact L3 and physical-router L4 are NOT VERIFIED.

## Completed work to avoid repeating

- switch_config_vlan_with_result() returns the bridge selector applied by the hardware. The full WAN restart checks its status and passes the same selector to config_soft_bridge_lan().
- config_soft_bridge_lan() reads a coherent later NVRAM snapshot and rejects selector mismatch before interface probe or topology mutation.
- WAN PHY remains quiesced through switch VLAN and software-bridge topology setup; WAN PHY restore is checked before WAN startup.
- Existing WAN bridge setup rollback now restores an already-existing bridge UP only when both attempted member detaches are confirmed safe; otherwise the bridge remains down.
- Existing source contracts cover selector function signatures and the switch/bridge/PHY execution order. The new bridge policy tests cover unsafe existing-bridge reactivation after failed WAN/VLAN detach.

## Exact first action for the next GPT

1. Query current main and push-triggered Actions by the exact new main SHA. Inspect bridge-cleanup-hotplug and WAN teardown logs first.
2. Keep any failed pre-existing bridge down when detach ownership is uncertain; do not weaken the test or checker.
3. Continue the source-backed WAN teardown/rollback review and ship the next independent regression-backed fix.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Inspect live main, exact-head Actions and the frozen backup marker before ending; record material state changes and the next first action.

Before context exhaustion, every session MUST inspect live main, exact-head Actions and the frozen backup marker, then record material status changes and the next concrete source task. Finish the current safe slice and publish one atomic main commit before exhaustion. Every logical task lands as one atomic main commit. A handoff document edit is conditional on material change; do not create no-op commits.

# Cross-session execution mandate

Continue implementation across conversations. Pending Actions do not block independent work. For multi-file tasks, create one complete Git tree and one commit; advance main non-forced with expected_sha. Never force-push or mutate the frozen backup.
