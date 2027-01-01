# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical slice uses one atomic main commit, tests before commit and exact-SHA push Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state

- Parent main before this CI include-path correction: b05864daaa9701a9f2af5d5fdf5965e280bf3cd3. Frozen archive branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; do not modify it.
- LAN mode consistency production changes in `net_lan.c` are committed at d315c3ad0a6b4815119c22800b180ab49c596856 (multicast bridge snapshot) and b05864daaa9701a9f2af5d5fdf5965e280bf3cd3 (router-only switch VLAN snapshot). Both fail closed on stale AP/router selector state before bridge/VLAN writes; b058 adds same-transaction `wan_route_x` validation plus GNU89 regression and source-order assertions.
- Exact b058 Actions: LAN bridge #53091910452 is running; XY-C1 firmware build #53091910056 is running; DBDC builds #53091910060 (both board jobs) are running; process inventory #53091910588 is running. Several other regression checks passed, including detect-internet #53091910406, AI handoff #53091910042, router-mode checked-consumer #53091909928, and wireless radio state #53091910361.
- One exact-head regression failed: Firewall Startup #53091910094 reached the bridge policy compile step after its firewall-specific contracts passed, then failed because `bridge_init_policy.c` now includes shared header `ap_mode_read_policy.h`, but this workflow compile command supplied only `-I trunk/user/rc/src`. The LAN bridge workflow already supplies both `-I trunk/user/rc/src` and `-I trunk/user/shared/src`. This commit adds the missing shared include path; production source and tests are unchanged.
- Exact b058 firmware L3 is NOT yet verified: XY-C1 and both DBDC builds remain in progress at last observation. Earlier XY-C1 #53091376877 / DBDC #53091050069 are on older source heads and cannot validate b058. Physical-router L4 remains NOT VERIFIED.
- DHCPv6 IA publication #53090141615 passed on checker child a8592cd95f38eb905891ab8a2e46ca5662cc0206; the production RFC 8415 per-IA invalid-T1>T2 discard is in b4a48dfd77a013311a36006051d84e17fbce6465. Current XY-C1 build will include the later production source changes if it completes on b058.
- Firmware-update KMS/DNS convergence and its checker were aligned; detect-internet regression #53091910406 passed on exact b058.
- Local checkout/host execution is unavailable; do not claim local GNU89/ASan/UBSan execution.

## Active task

1. Inspect the new exact-head Firewall Startup run triggered by this include-path correction. Confirm bridge GNU89/ASan/UBSan tests execute instead of failing at preprocessing.
2. Poll exact b058 LAN bridge #53091910452, XY-C1 #53091910056 and both DBDC jobs in #53091910060. Record artifact IDs and board/trx results before any firmware L3 claim.
3. Continue investigating independent exact-head CI failures; fix real build/test issues, then return to source development only when the current slice is fully validated.

## Verification boundary

- LAN workflow on b058 is pending; the previous LAN workflow #53091213749 passed the earlier multicast snapshot change but does not cover the new switch-VLAN snapshot guard.
- Firewall Startup #53091910094 failed only because its bridge policy test compile lacked `-I trunk/user/shared/src`. This commit changes that workflow command only; exact-head rerun is pending.
- XY-C1 #53091910056 and DBDC #53091910060 are in progress for b058; no exact-source firmware L3 claim yet. Physical-router L4 remains NOT VERIFIED.
- Exact b058 detect-internet #53091910406 and AI handoff #53091910042 passed. Several other checks are still queued/in progress.
- Local GNU89/ASan/UBSan execution was NOT RUN.

## Exact first action for the next GPT

Fetch live main, immutable backup and exact-head Actions for the include-path correction. Inspect Firewall Startup and LAN bridge regressions, then poll XY-C1/DDBC build/TRX/artifact jobs. Fix the earliest failing exact-head check.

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
