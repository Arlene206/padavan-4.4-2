# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical slice uses one atomic main commit, tests before commit and exact-SHA push Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state

- Parent main before this firmware-stop checker correction: e813b910da169b7e75b5ba367ca3e9a33a2af6ad. Frozen archive branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; do not modify it.
- LAN bridge stale-mode guard source commit d315c3ad0a6b4815119c22800b180ab49c596856 passed the exact LAN bridge regression #53091213749 after checker correction; GNU89/ASan/UBSan bridge policy, EINTR wait, stop-stage, error-provenance, rollback-wait and source-check steps all passed. The checker fix is 8c1c82de4241f4cb449b62d960501bc41bd8e48b.
- Firmware-update rollback source change ff9aa2055773178f00c3d6d48f55bfa3807902e8 adds checked `restart_dhcpd()` convergence after VLMCSD stop. `check_storage_safe_remove.py` was aligned at 6ded678c6029eb507562c2c48ae3e8a55550fd2c to require this optional DNS failure in the firmware abort gate. Its storage-hotplug rerun #53091376902 was IN_PROGRESS at last check.
- Detect-internet exact run #53091477763 (on e813b910da169b7e75b5ba367ca3e9a33a2af6ad) passed GNU89/ASan/UBSan signal deferral, probe endpoint, EINTR fresh-socket, detached readiness, and NVRAM retry regressions, then failed only in embedded source checker line 554: it still expected the old `if (upnp_stop_status != 0 || service_stop_status != 0)` abort condition and omitted the conditional VLMCSD DNS refresh call/capture. This commit aligns that embedded gate and the dedicated `check_firmware_update_notification.py` stop-call loop with the actual DNS convergence branch and sequential duplicate call sites. Production C is unchanged.
- LAN production source still needs exact XY-C1 Build/TRX/artifact and applicable DBDC board builds. XY-C1 #53091376877 and DBDC #53091050069 were IN_PROGRESS at last check; older wireless L3 applies only to source SHA 11891a9598396e496bd30b7ade246ca0a44e0ea8.
- DHCPv6 IA publication #53090141615 passed on checker child a8592cd95f38eb905891ab8a2e46ca5662cc0206; per-IA invalid-T1>T2 discard behavior is in b4a48dfd77a013311a36006051d84e17fbce6465. That source also requires its own firmware-build result before claiming L3.
- Local checkout/host execution is unavailable; do not claim local GNU89/ASan/UBSan execution. Physical-router L4 remains NOT VERIFIED.

## Active task

1. Check exact-head detect-internet and firmware-update source-check Actions after this checker correction. Confirm both the VPN lock-release duplicate call sites and conditional KMS DNS refresh failure gate are covered.
2. Check storage-hotplug #53091376902 and XY-C1/DDBC firmware build/TRX/artifact results for the current production source. Do not transfer older L3 evidence across production source changes.
3. Once validations pass, continue a separate P1 source-backed runtime issue. If a check fails, fix its first real assertion rather than weakening the required fail-closed gate.

## Verification boundary

- LAN bridge regression #53091213749 PASS on production source d315c3ad0a6b4815119c22800b180ab49c596856; later checker/docs changes do not alter that production slice.
- Detect-internet #53091477763 failed only at the stale embedded firmware abort predicate after five earlier policy regressions passed; this commit updates that assertion and the duplicate-call site iteration in the dedicated checker.
- Storage-hotplug #53091376902 was running with the updated KMS DNS abort-gate contract. Exact XY-C1 #53091376877 and earlier DBDC #53091050069 were in progress. No new firmware L3 or physical-router L4 is claimed.
- Local GNU89/ASan/UBSan execution was NOT RUN in this session.

## Exact first action for the next GPT

Fetch live main, immutable backup and exact-head Actions for the checker-correction commit. Inspect detect-internet source checks, storage-hotplug and XY-C1/DDBC first; resolve the first remaining failure or record PASS before continuing.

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
