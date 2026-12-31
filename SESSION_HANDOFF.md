# Cross-session developer handoff

## Current repository state

- Main parent before this slice: a71431558557ae9083f0f0ab75647fc47074c53e — test(wan): assert bridge setup before PHY restore.
- Selector-generation production change: ancestor 94b67d48d376821128277780738ca660022a2549. Later commits corrected WAN route, LAN bridge-wait, modem-start and Process-integration source contracts for the new switch selector API.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807. Preserve unchanged. PR #1 remains closed and unmerged.
- This slice updates the remaining WAN teardown workflow contract. The workflow is path-triggered by its own file, so its new exact-head run should validate the corrected call and order.

## Active task

1. Verify the new main SHA and inspect exact-head WAN teardown, AI handoff and workflow-size Actions; diagnose every failure from its job log.
2. Confirm the switch VLAN status gate precedes WAN bridge disassembly, and the same switch-applied selector is passed to the soft-bridge builder.
3. Continue reviewing WAN bridge teardown and rollback ownership for concrete failure paths; do not repeat completed selector call-site corrections.

## Verification boundary

- Older exact-SHA 94b runs: WAN DHCP callback #53013260804 PASS; WAN route #53013260825 FAIL on the pre-wrapper switch function locator; LAN bridge waits #53013260470 FAIL on the pre-wrapper locator; WAN teardown #53013260480 FAIL on the old zero-argument config_soft_bridge_lan call.
- Route and bridge-wait locators were corrected in 8d0d283941c026aa20c19354ccf560f3b2d66c84; additional modem/Process checker signatures were corrected in 16828850ab2c2b5a7fac9e4bb7e8387f60c6e1a2; route selector/PHY order was corrected in a71431558557ae9083f0f0ab75647fc47074c53e.
- Parent a71431558557ae9083f0f0ab75647fc47074c53e exact-head Actions #53014174088 AI docs, #53014174196 HTTPD, #53014174198 XY-C1, #53014174090 workflow-size and #53014174175 WAN route were IN_PROGRESS at last inspection. These are not PASS and do not validate this new SHA.
- This slice changes one workflow source contract plus dev_log.md and SESSION_HANDOFF.md. No local checkout is mounted; no local compile, C unit test or Python checker run is claimed.
- Firmware TRX/artifact L3 and physical-router L4 are NOT VERIFIED.

## Completed work to avoid repeating

- switch_config_vlan_with_result() returns the bridge selector applied by the hardware. The full WAN restart checks its status and passes the same selector to config_soft_bridge_lan().
- config_soft_bridge_lan() reads a coherent later NVRAM snapshot and rejects selector mismatch before interface probe or topology mutation.
- WAN PHY remains quiesced through switch VLAN and software-bridge topology setup; WAN PHY restore is checked before WAN startup.
- Existing source contracts now cover the changed selector function signatures and the switch/bridge/PHY execution order. Older WAN VLAN/bridge/IPTV generation snapshots and regressions remain on main.

## Exact first action for the next GPT

1. Fetch live main and query push runs by exact head_sha. Inspect WAN teardown, AI handoff and workflow-size logs; PENDING or IN_PROGRESS is not PASS.
2. Repair any exact-run source-contract or runtime failure without weakening fail-closed/order assertions; rerun against the new SHA.
3. Continue a separate source-backed review of WAN bridge ownership and rollback, and commit the next bounded regression-backed source fix atomically.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Inspect live main, exact-head Actions and the frozen backup marker before ending; record material state changes and the next first action.

Before context exhaustion, every session MUST inspect live main, exact-head Actions and the frozen backup marker, then record material status changes and the next concrete source task. Finish the current safe slice and publish one atomic main commit before exhaustion. Every logical task lands as one atomic main commit. A handoff document edit is conditional on material change; do not create no-op commits.

# Cross-session execution mandate

Continue implementation across conversations. Pending Actions do not block independent work. For multi-file tasks, create one complete Git tree and one commit; advance main non-forced with expected_sha. Never force-push or mutate the frozen backup.
