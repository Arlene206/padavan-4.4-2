# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical task uses one atomic main commit, with tests before commit and exact-SHA Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state — 2027-01-01

- Live main at this checkpoint: bb8fb90acf76f03a99c5698b4435899925571a82; the WAN callback checker correction is committed, and this follow-up fixes its indentation and restores the precise cross-session atomic-main-commit rule. The previous Process checker alignment is 58282abe5d60f18490ca7f7ba88e4403dbafd697. Frozen archive backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; do not modify it.
- WAN teardown production/test implementation remains in 72803a83e30ef8bda8dfc418b61379c7e1a34586: stop_wan_locked() captures modem identity/type, manual/transport/IPTV interfaces and WAN protocol in one NVRAM transaction before teardown side effects. The exact WAN callback workflow #53093319710 on that SHA failed at step 36 after earlier regression checks passed.
- WAN callback run #53093702269 on 87a failed at step 36 with IndentationError in the newly inserted source-check assertions: the first assertion inherited the replaced line's indentation and added another ten spaces. This follow-up normalizes all four lines to the surrounding Python block level. The source contract itself matches net_wan.c's single six-field snapshot and rejects independent getter reads.
- Process checker KMS diagnostic/source-order alignment is committed at 58282abe5d60f18490ca7f7ba88e4403dbafd697. Exact Process Lifecycle #53093575137 failed at step 132 because a second, older assertion still required only `upnp_stop_status || service_stop_status`; production now also gates `vlmcsd_dns_stop_refresh_status`. Earlier source-contract and functional regressions ran through the IPTV proxy and firmware snapshot checks successfully. This commit updates the remaining gate and stop_gate locator. AI handoff docs #53093785149 on bb8 failed because the exact wording 'one atomic main commit' was missing; that phrase is present on current main.
- On the 72803 production tree, XY-C1 #53093319521 reached the source-bearing 'Build XY-C1' step and was still IN_PROGRESS; TRX verification and artifact upload remained pending. DBDC #53093319725 had both board cross-build jobs IN_PROGRESS after dependency and preflight checks; TRX verification and artifacts remained pending. No firmware L3 claim.
- b058 source validation: XY-C1 #53091910056 completed host-only with Build/TRX SKIPPED; DBDC #53091910060 completed successfully on both boards. Those results do not validate the newer WAN teardown source.

## Active task

1. Inspect exact-head Process Lifecycle after this final two-term → three-term gate assertion update; repair the first further failure if present.
2. Verify exact-head WAN DHCP callback after the indentation correction included in 2c7bfb7; check for an Action run on that exact commit and inspect its first failure if any.
3. Verify exact-head AI handoff documentation after the atomic-main-commit phrase was restored in 2c7bfb7; the exact bb8 run failed on that missing literal.
4. Inspect XY-C1 #53093319521 Build → TRX verification → artifact upload and DBDC #53093319725 on production tree 72803a83e30ef8bda8dfc418b61379c7e1a34586.
5. Continue the roadmap P1 startup-result/service-lifecycle queue after these independent CI gates are reconciled.

## Verification boundary

- The WAN checker correction changes workflow assertions only; production RC and GNU89 regression sources are unchanged. Targeted in-memory checks confirm stop_wan_locked() now reads IPTV/protocol from the transaction snapshot and contains no removed independent getter. No local C compile/ASan/UBSan execution is claimed.
- WAN DHCP callback #53093319710 on 72803 failed due stale viptv getter assertion. The 87a run #53093702269 then failed with IndentationError in the new four-line snapshot assertion block; 2c7bfb7 normalized the indentation, but no exact-head result after that fix was available at the last poll.
- Process Lifecycle exact-head #53093575137 on 58282 completed FAIL at step 132 (`scripts/check_process_lifecycle_integration.py`, line 2330): stale two-term stop condition. The new KMS-specific source-order contract and many earlier process/service regressions passed, including `IPTV proxy failed-start rollback` and firmware snapshot errno-preservation. Later workflow steps were skipped. This commit fixes the remaining stale condition; no Process PASS claim yet.
- XY-C1 source-bearing build #53093319521 and DBDC builds #53093319725 remain IN_PROGRESS on SHA 72803; TRX/artifact results not yet verified. No firmware L3 claim. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and the frozen backup. Then inspect the exact-head WAN DHCP callback and AI handoff documentation runs triggered by the recent checker/handoff fixes. Diagnose the first failure before editing. Follow with Process Lifecycle #53093575137 and the source-bearing XY-C1/DBDC build/TRX/artifact results.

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
