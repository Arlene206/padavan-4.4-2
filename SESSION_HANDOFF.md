# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical slice uses one atomic main commit, tests before commit and exact-SHA push Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state

- Main is b4a48dfd77a013311a36006051d84e17fbce6465; frozen archive branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; do not modify it.
- The DHCPv6 IA timer behavior fix is committed: RFC 8415 Sections 21.4/21.22 require discarding only an IA_NA/IA_PD option with nonzero T1 > T2, then processing the remaining Reply. The production branch now skips only the malformed IA without adding a global update_ia() first_error. The unit test and source checker were updated.
- Exact DHCPv6 IA publication run #53090035746 failed at scripts/check_dhcp6c_ia_publication.py:274 because an earlier stale checker assertion still expected the removed `timer_status` local. The preceding DHCPv6 rate-limit GNU89/ASan/UBSan regression passed. The IA test binary and remaining checks were skipped because the checker stopped first. This atomic follow-up updates the declaration assertion to the new valid-helper contract.
- Exact XY-C1 firmware run #53090035735 was in progress at last observation; the DHCPv6 and XY-C1 Actions for the checker-correction commit must be checked by exact SHA. Earlier wireless product validation remains limited to source SHA 11891a9598396e496bd30b7ade246ca0a44e0ea8 (XY-C1 #53086714796 and DBDC #53086715121 PASS); it does not validate this DHCPv6 source change.
- Local host execution was not available. No DHCPv6 L3 firmware or router L4 claim is made until the new source SHA passes XY-C1 Build/TRX/artifact; physical-router L4 remains NOT VERIFIED.

## Active task

1. Inspect exact-head DHCPv6 IA publication and XY-C1 Actions for the checker correction. If the source checker passes, verify the GNU89/ASan/UBSan IA regression and subsequent test steps.
2. Investigate any next exact-head failure at its first failing assertion/step; do not weaken the RFC-compliant IA discard contract.
3. After the source validation is green, continue a distinct P1 startup/service path with a new caller-backed reproducible defect.

## Verification boundary

- Commit b4a48dfd77a013311a36006051d84e17fbce6465 changed DHCPv6 IA timer processing, its policy and regression, the checker and handoff/log. Its DHCPv6 publication Action #53090035746 failed only at the stale checker declaration assertion before executing the IA policy test; rate-limit test PASS. Exact XY-C1 result was pending when recorded.
- The checker correction is documentation/test-contract only; production DHCPv6 source SHA remains b4a48dfd77a013311a36006051d84e17fbce6465 and still requires exact XY-C1 firmware Build/TRX/artifact validation. Older wireless L3 evidence is unrelated.
- Local GNU89/ASan/UBSan execution was NOT RUN in this session; physical-router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main, frozen backup, and exact-head push Actions. Inspect the DHCPv6 IA publication run first, then the XY-C1 firmware run; fix the first remaining failure without weakening the RFC 8415 behavior.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, every session MUST inspect live main, the frozen backup branch, exact-head Actions, the firmware/hardware validation boundary and the precise first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.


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
