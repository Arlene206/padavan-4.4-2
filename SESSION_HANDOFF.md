# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical slice uses one atomic main commit, tests before commit and exact-SHA push Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state

- Parent main before this LAN bridge consistency slice: ff9aa2055773178f00c3d6d48f55bfa3807902e8. Frozen archive branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; do not modify it.
- Main also contains the firmware-update rollback KMS/DNS convergence slice committed as ff9aa2055773178f00c3d6d48f55bfa3807902e8. Its exact-head CI matrix was queued/in progress at handoff; the current commit's Actions are not yet all green.
- DHCPv6 IA timer correction is committed at b4a48dfd77a013311a36006051d84e17fbce6465: RFC 8415 invalid nonzero T1>T2 discards only that IA_NA/IA_PD option. Updated exact-head DHCPv6 IA publication workflow #53090141615 on checker child a8592cd95f38eb905891ab8a2e46ca5662cc0206 PASS. XY-C1 source build #53090035735 on the earlier source head was still IN_PROGRESS at last observation.
- New LAN bridge consistency slice: config_bridge() previously accepted caller-selected AP/router mode, then opened a separate NVRAM transaction for bridge selectors without verifying wan_route_x still matched. Boot initialization and RCN_RESTART_SWITCH_CFG can therefore pair a stale mode with the opposite mode's selector generation during concurrent updates. The current atomic slice captures wan_route_x in the same transaction as ether_igmp/ether_m2u and rejects stale caller mode with EAGAIN before bridge operations. It adds GNU89 policy coverage and a source-order contract.
- The LAN source change requires exact-head LAN bridge regression and fresh XY-C1 Build/TRX/artifact validation; check DBDC board builds if the workflow matrix launches them. Earlier wireless L3 evidence on source SHA 11891a9598396e496bd30b7ade246ca0a44e0ea8 does not validate the later DHCPv6 or LAN source. No physical-router L4 result is claimed.
- Local checkout/host execution is unavailable in this session; do not claim local GNU89/ASan/UBSan execution.

## Active task

1. Inspect the exact-head LAN bridge regression first. Fix any checker or GNU89/ASan/UBSan failure without weakening the stale-mode guard.
2. Query exact-head XY-C1 build/TRX/artifact and applicable DBDC Actions. Check the earlier XY-C1 run #53090035735 too, but it does not include this LAN source change.
3. Check the firmware-update rollback checker/build Actions introduced by ff9aa2055773178f00c3d6d48f55bfa3807902e8. After validations pass, continue to a distinct P1 source-backed network/service issue; do not repeat the completed wireless snapshot or DHCPv6 IA slices.

## Verification boundary

- This LAN child commit changes net_lan.c, bridge_init_policy.c and check_bridge_init_waits.py; its exact-head LAN bridge Actions and firmware L3 are pending until checked.
- DHCPv6 IA publication #53090141615 passed on a8592cd95f38eb905891ab8a2e46ca5662cc0206; the production behavior is from b4a48dfd77a013311a36006051d84e17fbce6465. XY-C1 #53090035735 was still building when last checked.
- The wireless firmware L3 result remains limited to exact production source SHA 11891a9598396e496bd30b7ade246ca0a44e0ea8: XY-C1 #53086714796 and both DBDC boards #53086715121 passed. This does not validate later DHCPv6, LAN, or firmware-update source changes.
- Local GNU89/ASan/UBSan execution was NOT RUN in this session; physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main, immutable backup and exact-head push Actions. Inspect the LAN bridge regression, XY-C1 firmware/TRX and any DBDC build first; then inspect the firmware-update rollback source checks. Fix the earliest failing contract without weakening the associated safety invariant.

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
