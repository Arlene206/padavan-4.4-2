# Cross-session developer handoff

## Current repository state

- Product/source baseline: `d1642d22ea9932d22c9a7d82aaf087e3e09a9fc4` — live-nmbd WINS DHCP option gate. Latest main `ec6c484dee5a58030971bdce21f88f61f4c64c0f` passed AI handoff #53027709513; USB storage's last failure is a checker ordering false positive.
- Selector-generation production change: ancestor 94b67d48d376821128277780738ca660022a2549. Later commits corrected WAN route, LAN bridge-wait, modem-start and Process-integration source contracts for the new switch selector API.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807. Preserve unchanged. PR #1 remains closed and unmerged.
- WAN isolation convergence fix in 66d325c98d49bd450616b494064763fd47c8ad34: WAN route #53016574063, bridge membership/teardown #53016574201, AI handoff #53016574041 and NVRAM transaction #53016574060 PASS. Its Process run #53016573959 failed on the earlier stale LAN selector locator, corrected at 74ba4ae2134272590a70e6618d632c9844de3969.
- On exact 74ba4ae2134272590a70e6618d632c9844de3969, Process lifecycle #53017538695 exposed a stale selector-snapshot locator, corrected in 412e6ec.
- Exact 412e6ecdbddf2a543af64e58b3d30ac6c4cce803: 10/11 push workflows PASS; Process lifecycle #53018332602 advanced past the LAN identity check but failed at the next stale source-body locator.
- Exact a3a6e4d818727b2c8ca3da15d240114172f3d60d checker-only commit redirects the VLAN contract to `switch_config_vlan_internal()` and verifies both wrapper delegations. Its Process run #53019103742 later completed CANCELLED (not failed); its remaining listed workflows completed PASS.
- Parent SHA 66d325c cross-build validation: XY-C1 #53016574028 PASS and Wireless DBDC #53016573961 PASS.

## Active task

1. Fix the remaining iperf3 source-check ordering assertion in `scripts/check_storage_safe_remove.py`. On exact source/checker SHA `98391499c19e90cb46f68fd902bf800e538903a4`, USB storage run #53027189046 passed every preceding compile, shell and C regression but failed at checker line 2420: the contract compared both branch-local `return "$restart_stop_status"` statements against the following `func_start` as though they were one sequential token. Assert each return inside its corresponding RUNNING/UNKNOWN case instead.
2. Re-run exact-head USB storage hotplug; the checker already verifies C enable/listener preflight, ABSENT-only recovery, lifecycle lock and error preservation.
3. AI handoff #53027709513 on `ec6c484dee5a58030971bdce21f88f61f4c64c0f` PASS after roadmap size reduction. XY-C1 #53027189043 on the unchanged product-source tree PASS. Continue independent review after storage is green.

## Verification boundary

- Exact main `ec6c484dee5a58030971bdce21f88f61f4c64c0f`: AI handoff #53027709513 PASS; roadmap byte size is below the 131,072-byte cap. XY-C1 on prior source-identical SHA `98391499c19e90cb46f68fd902bf800e538903a4`, run #53027189043 PASS.
- USB storage #53027189046 on `98391499c19e90cb46f68fd902bf800e538903a4`: all compile/test steps before the final source contract passed. It failed only because the checker treated two branch-local early returns as one ordered token before `func_start`. The corrected assertion checks the RUNNING and UNKNOWN case bodies separately; replacement-SHA Action is pending.
- No product C, iperf3 launcher or shell regression source changed in this checker-only correction. Firmware L3 for the current product source is only what exact-source XY-C1 evidence supports; physical L4 remains NOT VERIFIED.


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

1. Query exact-SHA USB storage hotplug for the iperf3 checker correction and inspect the first failure if any.
2. Confirm the process-inventory ABSENT/RUNNING/UNKNOWN and cross-process lock regressions remain green; then inspect independent lifecycle defects.
3. Preserve backup `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Inspect live main, exact-head Actions and the frozen backup marker before ending; record material state changes and the next first action.

Before context exhaustion, every session MUST inspect live main, exact-head Actions and the frozen backup marker, then record material status changes and the next concrete source task. Finish the current safe slice and publish one atomic main commit before exhaustion. Every logical task lands as one atomic main commit. A handoff document edit is conditional on material change; do not create no-op commits.

# Cross-session execution mandate

Continue implementation across conversations. Pending Actions do not block independent work. For multi-file tasks, create one complete Git tree and one commit; advance main non-forced with expected_sha. Never force-push or mutate the frozen backup.
