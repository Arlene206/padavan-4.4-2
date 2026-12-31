# Cross-session developer handoff

## Current repository state

- Main product/source baseline: 66d325c98d49bd450616b494064763fd47c8ad34 — fix(wan): clear stale bridge port isolation mode. Main parent before this checker slice: 412e6ecdbddf2a543af64e58b3d30ac6c4cce803 — test: follow shared LAN bridge VLAN snapshot contract.
- Selector-generation production change: ancestor 94b67d48d376821128277780738ca660022a2549. Later commits corrected WAN route, LAN bridge-wait, modem-start and Process-integration source contracts for the new switch selector API.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807. Preserve unchanged. PR #1 remains closed and unmerged.
- WAN isolation convergence fix in 66d325c98d49bd450616b494064763fd47c8ad34: WAN route #53016574063, bridge membership/teardown #53016574201, AI handoff #53016574041 and NVRAM transaction #53016574060 PASS. Its Process run #53016573959 failed on the earlier stale LAN selector locator, corrected at 74ba4ae2134272590a70e6618d632c9844de3969.
- On exact 74ba4ae2134272590a70e6618d632c9844de3969, 10/11 workflows passed; Process lifecycle #53017538695 first exposed a stale selector-snapshot locator. Commit 412e6ec updated that locator. Its exact-head run #53018332602 then reached the final VLAN implementation contract and failed because the checker searched for implementation details inside the compatibility wrapper rather than switch_config_vlan_internal(). This slice corrects that distinction.

## Active task

1. Check the exact new SHA's Process lifecycle run for the switch VLAN implementation/wrapper source-contract correction; inspect logs if it fails.
2. Recheck parent-SHA XY-C1 #53016574028 (currently completed/success) and Wireless DBDC #53016573961 (currently completed/success); these results do not describe the new checker commit.
3. Continue LAN bridge activation/rollback source review only for a reproducible defect; do not repeat completed WAN selector/isolation work.

## Verification boundary

- Older exact-SHA 94b runs: WAN DHCP callback #53013260804 PASS; WAN route #53013260825 FAIL on the pre-wrapper switch function locator; LAN bridge waits #53013260470 FAIL on the pre-wrapper locator; WAN teardown #53013260480 FAIL on the old zero-argument config_soft_bridge_lan call.
- Route and bridge-wait locators were corrected in 8d0d283941c026aa20c19354ccf560f3b2d66c84; additional modem/Process checker signatures were corrected in 16828850ab2c2b5a7fac9e4bb7e8387f60c6e1a2; route selector/PHY order was corrected in a71431558557ae9083f0f0ab75647fc47074c53e.
- Selector hand-off validation: WAN route #53014174175 PASS; WAN teardown #53014340429 PASS; workflow-size #53014340277 PASS. Exact eaf122 actions #53014562916, #53014562917, #53014562946, #53014562978, #53014562980, #53014563016, #53014563024 and #53014563042 all PASS.
- Exact 1fbd5f1 results: Bridge port teardown #53015413244 PASS; AI handoff #53015413018 PASS; WAN route and WAN teardown checker failures were corrected in f8081f72f2c191574e4124ffa48a8882d0b71b0f.
- Exact f8081f7 results: all 12 push-triggered workflows completed PASS, including WAN route #53015772781, WAN teardown #53015772821, AI handoff #53015772902 and workflow-size #53015772805.
- Exact 66d325c results: WAN route #53016574063 PASS; bridge membership/teardown #53016574201 PASS with GNU89/ASan/UBSan; AI handoff #53016574041 PASS; NVRAM transaction #53016574060 PASS. Process lifecycle #53016573959 failed at an obsolete LAN selector locator, corrected in 74ba4ae2134272590a70e6618d632c9844de3969; XY-C1 #53016574028 and Wireless DBDC #53016573961 remained IN_PROGRESS at last inspection.
- Exact 74ba4ae2134272590a70e6618d632c9844de3969: 10/11 push workflows PASS; Process lifecycle #53017538695 exposed a stale LAN bridge selector locator.
- Exact 412e6ecdbddf2a543af64e58b3d30ac6c4cce803: 10/11 push workflows PASS and one failure, Process lifecycle #53018332602. The snapshot-locator correction passed; the remaining failure was the stale switch VLAN implementation-body binding at embedded Python line 857. This commit redirects the implementation check to switch_config_vlan_internal() and adds wrapper-delegation assertions; its exact-head run is pending.
- Parent-SHA 66d325c XY-C1 #53016574028: completed/success; Wireless DBDC #53016573961: completed/success. Do not attribute those run states to the current docs/checker SHA.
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

1. Query the exact new main SHA's Process lifecycle Actions; diagnose any remaining switch VLAN wrapper/internal contract mismatch from the job log.
2. Recheck the XY-C1 and Wireless DBDC runs on parent SHA 66d325c separately; do not treat their outcomes as validation of the checker child.
3. Continue the unfinished wireless guest fail-closed rollback review for a concrete, code-supported defect.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Inspect live main, exact-head Actions and the frozen backup marker before ending; record material state changes and the next first action.

Before context exhaustion, every session MUST inspect live main, exact-head Actions and the frozen backup marker, then record material status changes and the next concrete source task. Finish the current safe slice and publish one atomic main commit before exhaustion. Every logical task lands as one atomic main commit. A handoff document edit is conditional on material change; do not create no-op commits.

# Cross-session execution mandate

Continue implementation across conversations. Pending Actions do not block independent work. For multi-file tasks, create one complete Git tree and one commit; advance main non-forced with expected_sha. Never force-push or mutate the frozen backup.
