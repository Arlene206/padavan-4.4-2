# Cross-session developer handoff

## Current repository state

- Main parent before this slice: 66d325c98d49bd450616b494064763fd47c8ad34 — fix(wan): clear stale bridge port isolation mode.
- Selector-generation production change: ancestor 94b67d48d376821128277780738ca660022a2549. Later commits corrected WAN route, LAN bridge-wait, modem-start and Process-integration source contracts for the new switch selector API.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807. Preserve unchanged. PR #1 remains closed and unmerged.
- The WAN isolation convergence fix is committed in 66d325c98d49bd450616b494064763fd47c8ad34. Exact-head WAN route #53016574063, bridge membership/teardown #53016574201 and AI handoff #53016574041 all PASS; 36/40 total workflows were PASS with four independent runs still IN_PROGRESS at last inspection.

## Active task

1. Recheck exact SHA 66d325c98d49bd450616b494064763fd47c8ad34 for the four remaining IN_PROGRESS runs: XY-C1 #53016574028, Process inventory #53016573959, NVRAM transaction audit #53016574060 and Wireless DBDC cross-build #53016573961. Inspect logs if any fails.
2. Continue source review of LAN bridge activation/rollback and remaining VLAN transition paths; do not wait idly on those runs.
3. Keep firmware artifact/TRX L3 and physical-router L4 claims scoped to actual completed evidence.

## Verification boundary

- Older exact-SHA 94b runs: WAN DHCP callback #53013260804 PASS; WAN route #53013260825 FAIL on the pre-wrapper switch function locator; LAN bridge waits #53013260470 FAIL on the pre-wrapper locator; WAN teardown #53013260480 FAIL on the old zero-argument config_soft_bridge_lan call.
- Route and bridge-wait locators were corrected in 8d0d283941c026aa20c19354ccf560f3b2d66c84; additional modem/Process checker signatures were corrected in 16828850ab2c2b5a7fac9e4bb7e8387f60c6e1a2; route selector/PHY order was corrected in a71431558557ae9083f0f0ab75647fc47074c53e.
- Selector hand-off validation: WAN route #53014174175 PASS; WAN teardown #53014340429 PASS; workflow-size #53014340277 PASS. Exact eaf122 actions #53014562916, #53014562917, #53014562946, #53014562978, #53014562980, #53014563016, #53014563024 and #53014563042 all PASS.
- Exact 1fbd5f1 results: Bridge port teardown #53015413244 PASS; AI handoff #53015413018 PASS; WAN route and WAN teardown checker failures were corrected in f8081f72f2c191574e4124ffa48a8882d0b71b0f.
- Exact f8081f7 results: all 12 push-triggered workflows completed PASS, including WAN route #53015772781, WAN teardown #53015772821, AI handoff #53015772902 and workflow-size #53015772805.
- Exact 66d325c results: WAN route #53016574063 PASS; bridge membership/teardown #53016574201 PASS with GNU89/ASan/UBSan; AI handoff #53016574041 PASS. Overall 36/40 workflows completed PASS, zero failed, and four remain IN_PROGRESS: XY-C1 #53016574028, Process inventory #53016573959, NVRAM transaction audit #53016574060 and Wireless DBDC cross-build #53016573961.
- The source fix compiled and passed the shared bridge-membership regression under GNU89 -Wall -Wextra -Werror -fsanitize=address,undefined in Actions. No local checkout is mounted; no local Python run is claimed. Firmware artifact/TRX L3 and hardware L4 remain NOT VERIFIED.
- Firmware TRX/artifact L3 and physical-router L4 are NOT VERIFIED.

## Completed work to avoid repeating

- switch_config_vlan_with_result() returns the bridge selector applied by the hardware. The full WAN restart checks its status and passes the same selector to config_soft_bridge_lan().
- config_soft_bridge_lan() reads a coherent later NVRAM snapshot and rejects selector mismatch before interface probe or topology mutation.
- WAN PHY remains quiesced through switch VLAN and software-bridge topology setup; WAN PHY restore is checked before WAN startup.
- Existing WAN bridge setup rollback restores an already-existing bridge UP only when both attempted member detaches are confirmed safe; otherwise it explicitly keeps the bridge down. The GNU89 ASan/UBSan bridge-membership regression passed on 1fbd5f1.
- Existing source contracts cover selector function signatures and the switch/bridge/PHY execution order. The new bridge policy tests cover unsafe existing-bridge reactivation after failed WAN/VLAN detach.
- WAN bridge setup derives desired `isolate_mode` from the current isolation selector and writes it to both WAN and WAN-side VLAN bridge ports, clearing stale mode when BETWEEN is disabled.

## Exact first action for the next GPT

1. Query current main and exact-head runs; first resolve any FAIL among XY-C1, Process inventory, NVRAM transaction and DBDC cross-build.
2. Continue the LAN bridge activation/rollback and VLAN transition source audit while unrelated runs are pending.
3. Preserve the bridge-port fail-closed behavior and verify new source changes against the exact replacement SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Inspect live main, exact-head Actions and the frozen backup marker before ending; record material state changes and the next first action.

Before context exhaustion, every session MUST inspect live main, exact-head Actions and the frozen backup marker, then record material status changes and the next concrete source task. Finish the current safe slice and publish one atomic main commit before exhaustion. Every logical task lands as one atomic main commit. A handoff document edit is conditional on material change; do not create no-op commits.

# Cross-session execution mandate

Continue implementation across conversations. Pending Actions do not block independent work. For multi-file tasks, create one complete Git tree and one commit; advance main non-forced with expected_sha. Never force-push or mutate the frozen backup.
