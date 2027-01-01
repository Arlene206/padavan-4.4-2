# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical task must use a small atomic commit, tests before commit and exact-SHA Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state — 2026-12-31

- Main parent for the WAN teardown consistency change: `ee3f23faa764286e6cc83713c48e41da7040a203`. Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- LAN mode consistency fixes remain in `net_lan.c`: `d315c3ad0a6b4815119c22800b180ab49c596856` adds multicast bridge snapshot guarding; `b05864daaa9701a9f2af5d5fdf5965e280bf3cd3` validates `wan_route_x` in the same transaction before router-only switch VLAN programming.
- Firmware-update KMS DNS convergence is in `ff9aa2055773178f00c3d6d48f55bfa3807902e8`; DNSMasq is refreshed after VLMCSD stop and after abort restoration to prevent stale `_VLMCS._tcp` advertisement.
- Workflow bridge-policy shared include correction is `67d27ded67657a276ce5db9c70773c792d9570c5`; the optional-app checker alignment is `ee3f23faa764286e6cc83713c48e41da7040a203`.
- A race was confirmed in `stop_wan_locked()`: modem identity, modem transport type, manual WAN interface, transport interface, IPTV DHCP interface and WAN protocol were separate NVRAM reads. The NVRAM lock is released between calls, so a concurrent config writer could interleave and make a teardown combine interface, PPP/NDIS and DHCP PID identities from different generations.
- This commit adds a six-field transactional snapshot and a GNU89 regression for successful cache-backed copies, each field-read failure, missing modem_type default, and transaction-close failure. The WAN DHCP inline checker now rejects the old independent reads and requires snapshot-before-pause ordering.
- No local checkout or host compiler/test runner is available. The C regression has NOT been run locally; exact-SHA GitHub Actions are the next verification.
- Source-bearing XY-C1 and DBDC firmware validation remained pending on prior poll (b058 source SHA): XY-C1 #53091910056 at Build XY-C1; DBDC #53091910060 at cross-build. Do not claim firmware L3 until Build, TRX verification and artifact upload all pass on the same production source tree. Physical-router L4 remains NOT VERIFIED.

## Active task

1. Inspect exact-SHA WAN DHCP callback Action for the six-field snapshot GNU89/ASan/UBSan regression and static source contract. Fix the first failure before continuing.
2. Check exact-SHA Process Lifecycle after the optional-app checker update; confirm all bridge regressions and optional-app contracts pass.
3. Poll source-bearing XY-C1 and DBDC build → TRX → artifact jobs; record only completed results and artifact IDs.
4. Continue WAN teardown review only after the snapshot test and exact-SHA CI pass.

## Verification boundary

- WAN teardown snapshot code and regression were committed; local execution was NOT RUN. Exact-SHA Actions are pending.
- The earlier exact 67d bridge workflow results passed: WAN route #53092339799, LAN bridge #53092339702, WAN DHCP callback #53092339635, Firewall Startup #53092339637 and workflow size #53092339661. Process Lifecycle #53092339641 failed only at the old optional-app source checker; that checker has been updated in ee3f23f.
- XY-C1 #53091910056 and DBDC #53091910060 were last observed pending at source-bearing Build/cross-build steps. No firmware L3 claim; physical-router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and the frozen backup, then inspect the exact current SHA's WAN DHCP callback and Process Lifecycle Actions. For WAN teardown, verify the new six-field snapshot C test and inline static checker. If either fails, inspect its first failing log/step before editing.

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
