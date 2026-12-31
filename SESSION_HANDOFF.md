# Cross-session developer handoff

# Cross-session execution mandate

Continue the same authorized maintainer work from live GitHub state; do not ask the user to repeat repository rules or select a task already specified here. Work and validate only on `main`. Each coherent multi-file change must land as one atomic main commit built from all blobs and one tree, then published with a non-forced expected-SHA update. Do not create development branches or PRs, and never modify the preserved backup branch.

Before context exhaustion, complete the active safe slice, inspect exact-head `push` Actions, record truthful test/build boundaries, and leave this file with one precise first action. A pending independent workflow does not stop other engineering work; a failed exact-head workflow must be triaged before its slice is called validated.

## Current repository state

- Product-source baseline: `628acd7b04eec01309a1ff2c7800a550f42b64cc` — `fix(wan): snapshot IPv4 startup configuration atomically`. It captures WAN protocol, interface name, conditional MTU and PPP manual-mode selectors in one checked NVRAM transaction. The independent MAN MTU audit found a generation-mixing defect between the standalone `man_mtu` read and the MAN/LAN IPv4 transaction; this main commit folds `man_mtu` into that same transaction and strictly parses it before allowing the tuple to be consumed.
- Selector-generation production change: ancestor 94b67d48d376821128277780738ca660022a2549. Later commits corrected WAN route, LAN bridge-wait, modem-start and Process-integration source contracts for the new switch selector API.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807. Preserve unchanged. PR #1 remains closed and unmerged.
- WAN isolation convergence fix in 66d325c98d49bd450616b494064763fd47c8ad34: WAN route #53016574063, bridge membership/teardown #53016574201, AI handoff #53016574041 and NVRAM transaction #53016574060 PASS. Its Process run #53016573959 failed on the earlier stale LAN selector locator, corrected at 74ba4ae2134272590a70e6618d632c9844de3969.
- On exact 74ba4ae2134272590a70e6618d632c9844de3969, Process lifecycle #53017538695 exposed a stale selector-snapshot locator, corrected in 412e6ec.
- Exact 412e6ecdbddf2a543af64e58b3d30ac6c4cce803: 10/11 push workflows PASS; Process lifecycle #53018332602 advanced past the LAN identity check but failed at the next stale source-body locator.
- Exact a3a6e4d818727b2c8ca3da15d240114172f3d60d checker-only commit redirects the VLAN contract to `switch_config_vlan_internal()` and verifies both wrapper delegations. Its Process run #53019103742 later completed CANCELLED (not failed); its remaining listed workflows completed PASS.
- Parent SHA 66d325c cross-build validation: XY-C1 #53016574028 PASS and Wireless DBDC #53016573961 PASS.

## Active task

1. Validate the corrected MAN MTU contract in check_wan_dns_read_status.py: launch_wanx() must capture MAN MTU with MAN/LAN IPv4 in one five-field transaction, strictly parse it, invalidate the full tuple on failure, and republish wanx_err=1 before returning.
2. Recheck exact-head WAN route and other impacted Actions after this checker-only correction. The previous exact-head WAN route run reached this check after WAN DNS-mode and PPPoE manual-mode assertions passed; its failure was the obsolete direct-getter expectation, not production C.
3. Confirm the MAN five-field regression continues to execute under GNU89/-Werror/ASan/UBSan in the WAN DHCP job. XY-C1 Build, TRX verification and artifact upload must all PASS on one exact production SHA before claiming L3; physical-router L4 remains NOT VERIFIED.
## Verification boundary

- Exact main cd348bb18c63f9222581a39d160dca9de8a0c229: WAN route failed at scripts/check_wan_dns_read_status.py:517, whose contract still required the removed standalone get_wan_unit_value_int_status(unit,"man_mtu",&man_mtu). The log confirms WAN DNS-mode checked-read and PPPoE manual-mode/demand checks PASSed immediately before this stale assertion. This commit replaces that assertion with the five-field snapshot and fail-closed error-marker contract. Exact-head replacement Actions are required.
- Exact product-source SHA f89e3be5c77949d4a8874c82a5980168a93c2a0b: WAN DHCP #53033204389 PASS, including GNU89/-Werror/ASan/UBSan execution of wan_nvram_status_policy.c and the five-field MAN MTU regression; WAN IPv4 connectivity #53033204431 PASS; USB modem #53033205018 PASS; Firewall Startup #53033204600 PASS; NVRAM transaction audit #53033204350 PASS; Process inventory #53033204613 PASS; AI handoff #53033204374 PASS. Process fail-closed integration #53033204409 later completed SUCCESS on this source SHA. XY-C1 #53033204689 was still IN_PROGRESS at the last status query and must be rechecked.
- On checker-only main 69369fb02454fa2f51f48cf610ea0afc5d077db7, WAN route #53033977025 failed at the line-wrapped MAN MTU argument in check_wan_initial_mtu_status.py; commit cd348bb18c63f9222581a39d160dca9de8a0c229 normalized that argument but exposed the independent stale getter assertion in check_wan_dns_read_status.py. The current commit repairs the latter without changing product C.
- No firmware L3 claim is made until XY-C1 Build, TRX verification and artifact upload all pass on the same exact product-source SHA. Physical-router L4 remains NOT VERIFIED.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; untouched. PR #1 remains closed/unmerged.
## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session must inspect live main, the frozen backup, exact-head Actions and the current first action. Record only facts that changed. If the handoff remains accurate, leave it untouched and do not create a no-op commit.

## Completed work to avoid repeating

- Exact main SHA `e9a7f6385a91637a6ff827dcf187cd0e41928dc1`: storage hotplug #53027855563 success; XY-C1 #53027855530 success; AI handoff #53027855582 success. XY-C1 build/TRX steps: Install build dependencies=success; Verify Firefly configure failures stop the build=success; Build XY-C1=skipped; Verify TRX output=skipped.
- The iperf3 restart source checker now models branch-local RUNNING/UNKNOWN returns correctly: only ABSENT may continue to `func_start`; single lifecycle lock and error preservation remain enforced.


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

1. Inspect exact-head Actions after this checker correction; verify WAN route passes the new five-field MAN MTU snapshot assertions and inspect any newly exposed failure.
2. Confirm WAN DHCP still compiles and executes wan_nvram_status_policy.c with GNU89/-Werror/ASan/UBSan, including test_transactional_man_ipv4_snapshot_includes_mtu().
3. Recheck XY-C1 #53033204689 on the exact product SHA; claim firmware L3 only if Build, TRX and artifact all PASS. Preserve the frozen backup unchanged.