# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical task must use a small atomic commit, tests before commit and exact-SHA Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state — 2027-01-01

- Main parent for this checker correction: 72803a83e30ef8bda8dfc418b61379c7e1a34586. Frozen archive backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; never modify it.
- LAN mode consistency fixes remain in net_lan.c: d315c3ad0a6b4815119c22800b180ab49c596856 adds multicast bridge snapshot guarding; b05864daaa9701a9f2af5d5fdf5965e280bf3cd3 validates wan_route_x in the same transaction before router-only switch VLAN programming.
- Firmware-update KMS DNS convergence remains in ff9aa2055773178f00c3d6d48f55bfa3807902e8; the DNSMasq refresh after VLMCSD stop and abort restoration is fail-closed.
- The WAN teardown consistency implementation is on main at 72803a83e30ef8bda8dfc418b61379c7e1a34586: stop_wan_locked() snapshots modem identity/type, manual and transport interfaces, IPTV interface and WAN protocol in one NVRAM transaction before side effects. Its GNU89 regression covers cache-backed copies, all field-read failures, missing modem type and transaction-close failure. No local compiler/test runner is available.
- Exact prior Process Lifecycle push run #53092635675 (head ee3f23faa764286e6cc83713c48e41da7040a203) passed the preceding functional C/process regressions, then failed at step 132 in scripts/check_process_lifecycle_integration.py: the checker still expected the pre-KMS diagnostic UPnP or checked services did not stop, while production now reports the three-term KMS convergence failure. This is a stale source-contract failure, not a product-code test failure.
- The 72803 exact-head runs were last observed as follows: Process Lifecycle #53093319649 IN_PROGRESS before this checker correction; WAN DHCP callback #53093319710 QUEUED; XY-C1 #53093319521 IN_PROGRESS in dependency setup; DBDC #53093319725 IN_PROGRESS for JCG-Q10Pro with JCG-836PRO queued. A new Process Lifecycle push run is expected for this checker commit.
- Older b058 validation: XY-C1 #53091910056 completed successfully through the host-only path with Build XY-C1 and TRX steps SKIPPED; DBDC #53091910060 completed successfully on both board jobs. This does not establish XY-C1 firmware L3 for the WAN snapshot change.

## Active task

1. Verify the new exact-head Process Lifecycle run after this checker correction. If it fails, inspect its first failed step and job log before editing.
2. Inspect WAN DHCP callback #53093319710 for the six-field GNU89/ASan/UBSan regression and the inline source contract; fix any first failure before proceeding.
3. Inspect XY-C1 #53093319521 Build → TRX verification → artifact upload and DBDC #53093319725 both-board results on the 72803 production tree. Record only completed evidence; do not infer L3 from a workflow's overall status.
4. Resume the roadmap P1 queue with a distinct RC/PID 1 startup-result or service-lifecycle defect after the above gates are reconciled.

## Verification boundary

- This checker correction changes no product C or unit-test implementation. The targeted in-memory source-contract regression against current rc.c passed; the full Python integration checker and GNU89/ASan/UBSan suite were not run locally.
- Exact ee3 Process Lifecycle #53092635675 failed only at the stale KMS diagnostic assertion, after all preceding C regression steps completed successfully. New exact-head Process Lifecycle validation is pending.
- The WAN teardown six-field source/test slice is committed at parent 72803a83e30ef8bda8dfc418b61379c7e1a34586; its exact WAN callback Action was queued at last observation. No local test pass is claimed for that C test.
- XY-C1 source build/TRX/artifact on the 72803 production tree is pending (#53093319521); DBDC both-board cross-build is pending (#53093319725). No new firmware L3 claim. Physical-router L4 remains NOT VERIFIED.
- The completed b058 DBDC run is evidence for its exact source only; the b058 XY-C1 run followed the host-only path and skipped firmware Build/TRX.

## Exact first action for the next GPT

Fetch live main and the frozen backup, then inspect the new exact-head Process Lifecycle run produced by this checker commit. Confirm the KMS gate source-order contract passes and all preceding regressions execute. Next inspect WAN DHCP callback #53093319710 for the six-field snapshot regression; keep XY-C1/DBDC validation tied to their exact source SHA.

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
