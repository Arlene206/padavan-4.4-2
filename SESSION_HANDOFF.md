# Cross-session developer handoff

## Current repository state

- Product/source baseline: `d1642d22ea9932d22c9a7d82aaf087e3e09a9fc4` — live-nmbd WINS DHCP option gate. Latest main checkpoint `98391499c19e90cb46f68fd902bf800e538903a4` adds the iperf3 locked-restart checker; exact USB storage/XY-C1 Actions remain pending.
- Selector-generation production change: ancestor 94b67d48d376821128277780738ca660022a2549. Later commits corrected WAN route, LAN bridge-wait, modem-start and Process-integration source contracts for the new switch selector API.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807. Preserve unchanged. PR #1 remains closed and unmerged.
- WAN isolation convergence fix in 66d325c98d49bd450616b494064763fd47c8ad34: WAN route #53016574063, bridge membership/teardown #53016574201, AI handoff #53016574041 and NVRAM transaction #53016574060 PASS. Its Process run #53016573959 failed on the earlier stale LAN selector locator, corrected at 74ba4ae2134272590a70e6618d632c9844de3969.
- On exact 74ba4ae2134272590a70e6618d632c9844de3969, Process lifecycle #53017538695 exposed a stale selector-snapshot locator, corrected in 412e6ec.
- Exact 412e6ecdbddf2a543af64e58b3d30ac6c4cce803: 10/11 push workflows PASS; Process lifecycle #53018332602 advanced past the LAN identity check but failed at the next stale source-body locator.
- Exact a3a6e4d818727b2c8ca3da15d240114172f3d60d checker-only commit redirects the VLAN contract to `switch_config_vlan_internal()` and verifies both wrapper delegations. Its Process run #53019103742 later completed CANCELLED (not failed); its remaining listed workflows completed PASS.
- Parent SHA 66d325c cross-build validation: XY-C1 #53016574028 PASS and Wireless DBDC #53016573961 PASS.

## Active task

1. Resolve exact-main USB storage hotplug #53027189046, still running at the latest check. It now includes the dedicated iperf3 source contract validating the C preflight and shell's ABSENT-only recovery under one lifecycle lock.
2. Fix the AI handoff documentation guard: run #53027189151 on `98391499c19e90cb46f68fd902bf800e538903a4` failed only because `REFACTOR_ROADMAP.md` measured 131,366 bytes against a 131,072-byte limit. Compact redundant historical prose without dropping source SHAs, artifact evidence, or task decisions; re-run AI handoff on the replacement SHA.
3. Inspect XY-C1 #53027189043 and the dedicated iperf3 workflow status; continue independent source review while Actions are pending.

## Verification boundary

- Exact main `6c90decd46171df6a53c83428f5f01fcd826c0ad`: all 11 push-triggered workflows PASS, including DNSMasq #53026909983.
- Exact main `98391499c19e90cb46f68fd902bf800e538903a4`: HTTPD, workflow-size, storage-workflow syntax and all listed MiniUPnP/802.1x host Actions PASS. USB storage hotplug #53027189046 and XY-C1 #53027189043 were IN_PROGRESS at last query.
- AI handoff #53027189151 on `98391499c19e90cb46f68fd902bf800e538903a4` failed only at the size guard: `REFACTOR_ROADMAP.md` is 131,366 bytes, 294 bytes above the hard limit (131,072). Current commit compacts redundant prose while retaining exact-source evidence.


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
- Exact 71ac52e2adc109a33fb380ec59119dd5b7d5effd: Firewall Startup #53024432435 PASS; AI handoff #53024432361 PASS; DNSMasq lifecycle #53024432761 FAIL only at the source-checker locator for `start_services_once(` after the GNU89 ASan/UBSan policy test compiled and passed. XY-C1 #53024432864 and Process inventory fail-closed #53024432366 were still IN_PROGRESS; later Process/Wireless runs were not all observed complete.
- Exact a71f7288bb7ff4cf2e06fc788a29ef72a8b87f0b at last query: DNSMasq #53024795093 IN_PROGRESS; Process lifecycle #53024795376 QUEUED; Firewall Startup #53024795403 QUEUED; Wireless DBDC #53024795538 QUEUED; AI handoff #53024795380 was CANCELLED by the next push. Exact f15ebdff DNSMasq lifecycle #53024975776 then completed PASS, validating the corrected checker locator and current KMS/runtime source contracts.
- Exact fec90050261a341e5d6e0911f6681bb03fc3c2b4: WAN route #53023067827, WAN teardown #53023067674 (including bridge IPv6 GNU89/ASan/UBSan), DNSMasq lifecycle #53023067882, Process inventory/lifecycle #53023067665 and #53023067632, NVRAM transaction audit #53023067832 and AI handoff #53023067825 completed PASS. XY-C1 #53023067743 and Wireless DBDC #53023067735 remained IN_PROGRESS at the last exact-SHA query; all pending stays NOT PASS.
- WAN teardown source check and GNU89/ASan/UBSan policy test are confirmed PASS on dde3df.
- Parent-SHA 66d325c XY-C1 #53016574028: completed/success; Wireless DBDC #53016573961: completed/success. Do not attribute those run states to the current docs/checker SHA.
- The source fix compiled and passed the shared bridge-membership regression under GNU89 -Wall -Wextra -Werror -fsanitize=address,undefined in Actions. No local checkout is mounted; no local Python run is claimed. Firmware artifact/TRX L3 and hardware L4 remain NOT VERIFIED.
- Firmware TRX/artifact L3 and physical-router L4 are NOT VERIFIED.

## Completed work to avoid repeating

- Exact d164 USB storage hotplug #53025450949 failed in `check_storage_safe_remove.py` at the generic iperf3 wrapper assertion, not in the production daemon. `restart_iperf3()` validates selector/listener policy and delegates to the already serialized `iperf3.sh` launcher, whose restart path performs complete tri-state process inventory before recovery. The current task updates this stale checker contract.

- Exact d164 DNSMasq #53025451274 and replacement 7fd DNSMasq #53026219939 each passed the GNU89 DNSMasq policy and startup regressions before a stale inline source assertion at line 498 required the old `else if (wins_enabled)` form. The live-nmbd DHCP option helper is the intended replacement; update the checker, not the production code.

- d1642d2 gates local WINS DHCP option 44 on a positive nmbd process inventory result, preserves explicit external WINS IPv4, and refreshes DNSMasq after boot WINS startup and `RCN_RESTART_NMBD`. Its GNU89 policy regression passed before a later stale workflow call-count assertion failed; see the active task.
- Exact d1642d22 Actions: Samba share config #53025451333 PASS; Firewall Startup #53025451269 PASS; Process lifecycle inventory #53025450838 PASS. DNSMasq #53025451274 failed only at the old five-refresh-notification count; earlier policy and lifecycle regressions, including the WINS policy unit, passed. Process inventory fail-closed #53025451214 and XY-C1 #53025450947 were IN_PROGRESS; Wireless DBDC #53025451281 and AI handoff #53025451301 QUEUED at last check.

- KMS `_VLMCS._tcp` advertisement is gated on a positive live `vlmcsd` process scan; DNSMasq refreshes after boot daemon gating and runtime firewall revocation. The exact checker-locator correction was validated by DNSMasq lifecycle #53024975776 PASS on f15ebdff.

- The runtime DNSMasq refresh after protected-listener revocation is committed in a71f728; the first exact prior-head DNSMasq run exposed a test-harness locator issue, not a C regression: the checker matched the earlier `start_services_once()` comment rather than its definition. Correct the locator to the full function signature and re-run.

- DNSMasq KMS SRV publication is now tied to a positive live VLMCSD process-inventory result, not merely `vlmcsd_enable`; `start_services_once()` refreshes DNSMasq after the protected-listener-gated daemon start/skip. Exact commit 71ac52e.
- Runtime protected-listener firewall revocation now refreshes DNSMasq after denied policy transitions so a daemon stopped by centralized containment cannot leave a stale `_VLMCS._tcp` SRV record. Refresh failure is propagated independently of containment state; exact replacement-SHA Actions still required.

- The Process lifecycle LAN/WAN restart contract now asserts the result-returning `switch_config_vlan_with_result(0, &switch_bridge_mode)` call and verifies that the selector is passed to `config_soft_bridge_lan()`. It landed in e4cb2d9; its exact Process run #53022722816 was later CANCELLED by the following main push, not PASS.
- The IPv6 sysctl read loop now uses an eight-retry EINTR budget with GNU89 regression coverage and a source contract. Commit fec900 passed exact-SHA WAN teardown #53023067674 and WAN route #53023067827.

- switch_config_vlan_with_result() returns the bridge selector applied by the hardware. The full WAN restart checks its status and passes the same selector to config_soft_bridge_lan().
- config_soft_bridge_lan() reads a coherent later NVRAM snapshot and rejects selector mismatch before interface probe or topology mutation.
- WAN PHY remains quiesced through switch VLAN and software-bridge topology setup; WAN PHY restore is checked before WAN startup.
- Existing WAN bridge setup rollback restores an already-existing bridge UP only when both attempted member detaches are confirmed safe; otherwise it explicitly keeps the bridge down. The GNU89 ASan/UBSan bridge-membership regression passed on 1fbd5f1.
- Existing source contracts cover selector function signatures and the switch/bridge/PHY execution order. The new bridge policy tests cover unsafe existing-bridge reactivation after failed WAN/VLAN detach.
- WAN bridge setup derives desired `isolate_mode` from the current isolation selector and writes it to both WAN and WAN-side VLAN bridge ports, clearing stale mode when BETWEEN is disabled.
- WAN bridge IPv6 rollback now snapshots prior member and secondary-bridge `disable_ipv6` values; local and batch rollback restore only existing interfaces with confirmed safe detach/membership, skip removed VLANs/new bridges, and leave ambiguous members disabled. The GNU89/ASan/UBSan policy test is covered by exact-SHA WAN teardown Actions #53021012479.

## Exact first action for the next GPT

1. Query exact-SHA USB storage hotplug, AI handoff, XY-C1 and iperf3 Actions for the current main head; inspect any failure at its first causal step.
2. Preserve the live-nmbd WINS gate and iperf3 ABSENT-only locked restart contracts. Continue source fixes independently of pending build jobs.
3. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. Firmware L3 applies only to a proven exact-source build; physical-router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Inspect live main, exact-head Actions and the frozen backup marker before ending; record material state changes and the next first action.

Before context exhaustion, every session MUST inspect live main, exact-head Actions and the frozen backup marker, then record material status changes and the next concrete source task. Finish the current safe slice and publish one atomic main commit before exhaustion. Every logical task lands as one atomic main commit. A handoff document edit is conditional on material change; do not create no-op commits.

# Cross-session execution mandate

Continue implementation across conversations. Pending Actions do not block independent work. For multi-file tasks, create one complete Git tree and one commit; advance main non-forced with expected_sha. Never force-push or mutate the frozen backup.
