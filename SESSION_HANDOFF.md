# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical task uses one atomic main commit, with tests before commit and exact-SHA Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state — 2027-01-01

- Main was dcac49ba6b0d5a2496d9fb538d73b7575d76c766 immediately before this checker correction. The frozen archive backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; never modify it.
- Exact push results for dcac49ba6b0d5a2496d9fb538d73b7575d76c766: Process Lifecycle #53096851977 PASS; Firewall Startup #53096852065 PASS; AI handoff docs #53096852112 PASS; USB modem identity #53096852153 PASS. WAN route #53096851962 failed at check_wan_dns_read_status.py line 587 because its MAN MTU contract still expected a five-field transaction/slot 4. WAN DHCP callback #53096851939 and XY-C1 #53096851947 both failed at check_wan_ipv4_startup_snapshot.py line 134: the checker searched for a one-line launch_wanx signature while the production signature spans continuation lines. The compiled WAN IPv4 snapshot policy regression passed before those checker failures. XY-C1 Build/TRX/artifact did not execute.
- This correction changes the launch_wanx lookup to anchor on the stable first signature line and aligns the DNS checker to the implementation: seven base WAN/LAN + route/protocol/interface fields, with an optional eighth MAN MTU at slot 7; it requires field_count 7→8, strict slot-7 parsing and read-failure destination clearing.
- Latest product source is 4c51c6ac750b4f7335a1bf43005d61e3f728e44b. DBDC #53095400263 passed both JCG boards. XY-C1 #53095400277 did not reach firmware Build due an older checker failure, so XY-C1 L3 for 4c51 is NOT VERIFIED. Earlier source 72803a83e30ef8bda8dfc418b61379c7e1a34586 passed XY-C1 Build/TRX/artifact #53093319521 and DBDC #53093319725, but does not validate later source.
- Prior checker-only commit dcac49 corrected transactional WAN teardown protocol/modem checks and MAN MTU slot 7 in adjacent checkers. No production C changes are part of this follow-up. Physical hardware L4 remains NOT VERIFIED.
- Legacy PR #1 is closed/unmerged, 17 commits ahead / 16,750 behind from its common ancestor. Its AliDDNS HMAC helper uses OpenSSL 3 EVP_MAC/OSSL_PARAM APIs; verify target OpenSSL/uClibc compatibility before considering any port.

## Active task

1. Verify the exact-head push Actions triggered by this checker correction. WAN DHCP callback, WAN route and XY-C1 are first priority; repair the next causal failure from its exact log.
2. Obtain a source-bearing XY-C1 Build/TRX/artifact result for production source 4c51c6a or a later product-source change. DBDC for 4c51 is already PASS, not a substitute for XY-C1.
3. Continue the roadmap P1 startup-result/service-lifecycle queue after WAN CI reconciles, with focused GNU89/-Werror/ASan/UBSan tests and exact-SHA Actions.
4. Review PR #1 CA/HMAC proposal for target-toolchain compatibility and security before porting individually validated changes directly to main.

## Verification boundary

- This checker correction changes only scripts/check_wan_ipv4_startup_snapshot.py, scripts/check_wan_dns_read_status.py, SESSION_HANDOFF.md and dev_log.md. No production C, compiled C test, or workflow path trigger is changed.
- In-memory source preflight PASS: launch_wanx is located using its multiline signature prefix and its body validates startup_snapshot; wan_static_ipv4_snapshot has an eight-slot array, seven base fields, conditionally adds MAN MTU at field 7, parses index 7 and clears all copied fields on failure.
- Full Python checkers and local GNU89/ASan/UBSan were NOT RUN because no local checkout/test runner is available. Exact-head Actions are pending for this commit.
- DBDC L3 for 4c51 PASS on both JCG boards; XY-C1 L3 for 4c51 NOT VERIFIED because its firmware build was skipped after source-checker failure. Older 72803 TRX does not validate 4c51. Physical-router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and the frozen archive. Inspect exact push Actions on this commit SHA for WAN DHCP callback, WAN route status and XY-C1 firmware first, then any failed Process/Firewall/USB dependent checks. Fix the first causal failure; do not treat a host-only checker pass as firmware success. Then resume P1 startup-result/service-lifecycle work.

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
