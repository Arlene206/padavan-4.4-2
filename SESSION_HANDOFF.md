# Cross-session developer handoff

## Current repository state

- Main product/source baseline: e4cb2d9d734f03b53d045614aa785dff8eaab0d9 — test: align Process lifecycle WAN selector contract. Live main at this checkpoint; bounded IPv6 sysctl read retry is the active next source fix.
- Selector-generation production change: ancestor 94b67d48d376821128277780738ca660022a2549. Later commits corrected WAN route, LAN bridge-wait, modem-start and Process-integration source contracts for the new switch selector API.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807. Preserve unchanged. PR #1 remains closed and unmerged.
- WAN isolation convergence fix in 66d325c98d49bd450616b494064763fd47c8ad34: WAN route #53016574063, bridge membership/teardown #53016574201, AI handoff #53016574041 and NVRAM transaction #53016574060 PASS. Its Process run #53016573959 failed on the earlier stale LAN selector locator, corrected at 74ba4ae2134272590a70e6618d632c9844de3969.
- On exact 74ba4ae2134272590a70e6618d632c9844de3969, Process lifecycle #53017538695 exposed a stale selector-snapshot locator, corrected in 412e6ec.
- Exact 412e6ecdbddf2a543af64e58b3d30ac6c4cce803: 10/11 push workflows PASS; Process lifecycle #53018332602 advanced past the LAN identity check but failed at the next stale source-body locator.
- Exact a3a6e4d818727b2c8ca3da15d240114172f3d60d checker-only commit redirects the VLAN contract to `switch_config_vlan_internal()` and verifies both wrapper delegations. Its Process run #53019103742 later completed CANCELLED (not failed); its remaining listed workflows completed PASS.
- Parent SHA 66d325c cross-build validation: XY-C1 #53016574028 PASS and Wireless DBDC #53016573961 PASS.

## Active task

1. Complete the bounded EINTR fix in `bridge_ipv6_read_disable_state()`: the `/proc/sys/net/ipv6/conf/<if>/disable_ipv6` reader currently retries `read()` indefinitely when every call is interrupted.
2. The selected slice adds an eight-retry policy helper in `bridge_ipv6_policy.h`, GNU89 regression cases for the retry limit and non-EINTR errors, and a production source-contract check. Keep the firmware reader fail-closed when the retry budget is exhausted.
3. Inspect the replacement-SHA WAN route, WAN teardown, Process lifecycle, XY-C1 and Wireless DBDC runs. Pending Actions do not block independent work; exact-SHA MIPS build evidence is required for L3.

## Verification boundary

- Older exact-SHA 94b runs: WAN DHCP callback #53013260804 PASS; WAN route #53013260825 FAIL on the pre-wrapper switch function locator; LAN bridge waits #53013260470 FAIL on the pre-wrapper locator; WAN teardown #53013260480 FAIL on the old zero-argument config_soft_bridge_lan call.
- Route and bridge-wait locators were corrected in 8d0d283941c026aa20c19354ccf560f3b2d66c84; additional modem/Process checker signatures were corrected in 16828850ab2c2b5a7fac9e4bb7e8387f60c6e1a2; route selector/PHY order was corrected in a71431558557ae9083f0f0ab75647fc47074c53e.
- Selector hand-off validation: WAN route #53014174175 PASS; WAN teardown #53014340429 PASS; workflow-size #53014340277 PASS. Exact eaf122 actions #53014562916, #53014562917, #53014562946, #53014562978, #53014562980, #53014563016, #53014563024 and #53014563042 all PASS.
- Exact 1fbd5f1 results: Bridge port teardown #53015413244 PASS; AI handoff #53015413018 PASS; WAN route and WAN teardown checker failures were corrected in f8081f72f2c191574e4124ffa48a8882d0b71b0f.
- Exact f8081f7 results: all 12 push-triggered workflows completed PASS, including WAN route #53015772781, WAN teardown #53015772821, AI handoff #53015772902 and workflow-size #53015772805.
- Exact 66d325c results: WAN route #53016574063 PASS; bridge membership/teardown #53016574201 PASS with GNU89/ASan/UBSan; AI handoff #53016574041 PASS; NVRAM transaction #53016574060 PASS. Process lifecycle #53016573959 failed at an obsolete LAN selector locator, corrected in 74ba4ae2134272590a70e6618d632c9844de3969; XY-C1 #53016574028 and Wireless DBDC #53016573961 remained IN_PROGRESS at last inspection.
- Exact 74ba4ae2134272590a70e6618d632c9844de3969: 10/11 push workflows PASS; Process lifecycle #53017538695 exposed a stale LAN bridge selector locator.
- Exact 412e6ecdbddf2a543af64e58b3d30ac6c4cce803: 10/11 push workflows PASS; Process lifecycle #53018332602 failed at its stale switch VLAN wrapper-body assertion.
- Exact a3a6e4d818727b2c8ca3da15d240114172f3d60d: switch VLAN checker now reads the internal apply function, with explicit legacy/result wrapper delegation contracts. Process lifecycle #53019103742 was still in progress at the last query; follow up on its exact-head result.
- Exact dde3df374fcc444af6bb4340cc30042a40b35c88: WAN teardown #53019548535 PASS, including sanitizer compile/run and final LAN IPv6 rollback contract. WAN route #53019548076 failed only on stale old test names.
- Exact fb618da7a3faf5824fd1c6fce0d2b79793fcc9d2: WAN route #53019883920 failed at the final LAN rollback locator because it searched `goto rollback;` in a whitespace-free string.
- Exact a7783208d5c2bef0960e1f047c7c0191ee1cd9b7: all 10 push-triggered workflows PASS, including WAN route #53020176070 and AI handoff #53020176090.
- Exact 31c638cf10cf77372fed82579f7a11e5be83225f: 38 push runs observed; 35 completed PASS, Process lifecycle #53021012909 FAILED only at its stale `switch_config_vlan(0)` source locator, then the correction landed in e4cb2d9. WAN route #53021012984, WAN teardown #53021012479 and AI handoff #53021012917 PASS; XY-C1 #53021012828 and Wireless DBDC #53021012798 subsequently completed PASS on exact 31c638.
- WAN teardown source check and GNU89/ASan/UBSan policy test are confirmed PASS on dde3df.
- Parent-SHA 66d325c XY-C1 #53016574028: completed/success; Wireless DBDC #53016573961: completed/success. Do not attribute those run states to the current docs/checker SHA.
- The source fix compiled and passed the shared bridge-membership regression under GNU89 -Wall -Wextra -Werror -fsanitize=address,undefined in Actions. No local checkout is mounted; no local Python run is claimed. Firmware artifact/TRX L3 and hardware L4 remain NOT VERIFIED.
- Firmware TRX/artifact L3 and physical-router L4 are NOT VERIFIED.

## Completed work to avoid repeating

- The Process lifecycle LAN/WAN restart contract now asserts the result-returning `switch_config_vlan_with_result(0, &switch_bridge_mode)` call and verifies that the selector is passed to `config_soft_bridge_lan()`. It landed in e4cb2d9; exact Process run #53022722816 was IN_PROGRESS at the last check.

- switch_config_vlan_with_result() returns the bridge selector applied by the hardware. The full WAN restart checks its status and passes the same selector to config_soft_bridge_lan().
- config_soft_bridge_lan() reads a coherent later NVRAM snapshot and rejects selector mismatch before interface probe or topology mutation.
- WAN PHY remains quiesced through switch VLAN and software-bridge topology setup; WAN PHY restore is checked before WAN startup.
- Existing WAN bridge setup rollback restores an already-existing bridge UP only when both attempted member detaches are confirmed safe; otherwise it explicitly keeps the bridge down. The GNU89 ASan/UBSan bridge-membership regression passed on 1fbd5f1.
- Existing source contracts cover selector function signatures and the switch/bridge/PHY execution order. The new bridge policy tests cover unsafe existing-bridge reactivation after failed WAN/VLAN detach.
- WAN bridge setup derives desired `isolate_mode` from the current isolation selector and writes it to both WAN and WAN-side VLAN bridge ports, clearing stale mode when BETWEEN is disabled.
- WAN bridge IPv6 rollback now snapshots prior member and secondary-bridge `disable_ipv6` values; local and batch rollback restore only existing interfaces with confirmed safe detach/membership, skip removed VLANs/new bridges, and leave ambiguous members disabled. The GNU89/ASan/UBSan policy test is covered by exact-SHA WAN teardown Actions #53021012479.

## Exact first action for the next GPT

1. Check exact-head WAN route and WAN teardown GNU89/ASan/UBSan regression runs for the bounded IPv6 sysctl reader; also resolve Process #53022722816 and inspect the same source SHA's XY-C1 / Wireless DBDC runs.
2. If any relevant run fails, inspect its first causal log and repair the checker/source as appropriate. Continue a separate safe stability slice rather than waiting on PENDING jobs.
3. No local checkout or local C/Python execution is available. Firmware artifact/TRX L3 and physical-router L4 remain NOT VERIFIED until exact-source Build + TRX + artifact and hardware evidence exist.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Inspect live main, exact-head Actions and the frozen backup marker before ending; record material state changes and the next first action.

Before context exhaustion, every session MUST inspect live main, exact-head Actions and the frozen backup marker, then record material status changes and the next concrete source task. Finish the current safe slice and publish one atomic main commit before exhaustion. Every logical task lands as one atomic main commit. A handoff document edit is conditional on material change; do not create no-op commits.

# Cross-session execution mandate

Continue implementation across conversations. Pending Actions do not block independent work. For multi-file tasks, create one complete Git tree and one commit; advance main non-forced with expected_sha. Never force-push or mutate the frozen backup.
