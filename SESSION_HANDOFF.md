# Cross-session developer handoff

# Cross-session execution mandate

Continue the same authorized maintainer work from live GitHub state; do not ask the user to repeat repository rules or select a task already specified here. Work and validate only on `main`. Each coherent multi-file change must land as one atomic main commit built from all blobs and one tree, then published with a non-forced expected-SHA update. Do not create development branches or PRs, and never modify the preserved backup branch.

Before context exhaustion, complete the active safe slice, inspect exact-head `push` Actions, record truthful test/build boundaries, and leave this file with one precise first action. A pending independent workflow does not stop other engineering work; a failed exact-head workflow must be triaged before its slice is called validated.

## Current repository state

- Verified main: `a1d989c5b2680c0e6b39a0e9d01b1edc26f38f3c`. The production change is `1c050b7c01299eaf815dd51ef8874e06d59e457f`; it snapshots `wan0_ifname`, `force_igmp`, and conditional `force_mld` within one checked NVRAM transaction before validating the interface and writing multicast sysctls.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged. PR #1 remains closed and unmerged.
- All 10 exact-head `push` Actions on main `a1d989c5b2680c0e6b39a0e9d01b1edc26f38f3c` completed PASS. WAN route regression #53036526628 / job #164225422998 passed every step, including the GNU89/ASan/UBSan network sysctl policy regression and WAN sysctl source integration contract.
- Production-source XY-C1 run #53035982010 targets exact `net.c` commit `1c050b7c01299eaf815dd51ef8874e06d59e457f`; at the last poll it was still at `Build XY-C1` (in progress), with TRX verification and artifact upload pending. Firmware L3 is not yet established. Physical-router L4 remains NOT VERIFIED.

## Active task

1. Poll XY-C1 workflow #53035982010 and inspect its final job steps/logs. L3 is established only when Build XY-C1, TRX verification, and artifact upload all PASS on the same production source SHA `1c050b7c01299eaf815dd51ef8874e06d59e457f`. If it fails, diagnose the actual build failure and fix the source/build issue; don't treat an unrelated later docs/checker commit as the firmware SHA.
2. While the target build is pending, continue the roadmap's bounded LAN DHCPv4/Multi-WAN callback integration review. Avoid repeating the completed MAN five-field WAN/MTU snapshot, bridge-VLAN, DHCPv6 IA publication, or multicast snapshot tasks. Only implement a concrete defect with a regression.
3. For each source slice, run its existing exact regression via Actions, publish one atomic commit, and inspect the resulting SHA's push workflows. Keep this handoff accurate at the next checkpoint.

## Verification boundary

- Production fix: `1c050b7c01299eaf815dd51ef8874e06d59e457f` atomically snapshots interface identity and multicast selectors. First exact production-source WAN route attempt #53035982376 and checker-only descendants #53036325076 exposed stale assertions in the Python source contract; both were corrected without changing the production source. Exact latest WAN route #53036526628 on main `a1d989c5b2680c0e6b39a0e9d01b1edc26f38f3c` passed the full suite, including the updated `check_network_sysctl_status.py` contract.
- Exact main `a1d989c5b2680c0e6b39a0e9d01b1edc26f38f3c`: 10/10 push workflows PASS — WAN route #53036526628, AI handoff #53036526617, MiniUPnP NFQUEUE #53036526613, select descriptor bounds #53036526630, network/lease input safety #53036526600, 802.1x #53036526567, HTTPD auth/security #53036526652, MiniUPnP options parser #53036526658, SSDP M-SEARCH #53036526590, and UDP framing #53036526705.
- Exact production source SHA `1c050b7c01299eaf815dd51ef8874e06d59e457f`: XY-C1 #53035982010 remains in progress at last poll. Build has not completed; TRX verification and artifact upload are pending. No firmware L3 claim.
- No local checkout/compiler/test execution is claimed. Hardware/router L4 remains NOT VERIFIED.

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

1. Poll XY-C1 #53035982010 (job #164223623919) on production SHA `1c050b7c01299eaf815dd51ef8874e06d59e457f`; inspect Build XY-C1 result/log, then require Verify TRX output and upload-artifact to pass on that same run before marking L3.
2. Continue the open LAN DHCPv4/Multi-WAN integration gap with a focused source-level defect hunt and executable regression; skip already completed MAN/MTU, bridge VLAN, DHCPv6 IA publication and multicast snapshot work.
3. Preserve backup `72f4f157a084f8184b9597ca5bf334b8080e5807`; use atomic tree/commit and expected-SHA non-force update for every change.