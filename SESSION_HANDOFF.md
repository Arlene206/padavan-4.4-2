# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical slice uses one atomic main commit, tests before commit and exact-SHA push Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state

- Parent main before this checker correction: 6ded678c6029eb507562c2c48ae3e8a55550fd2c. Frozen archive branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; do not modify it.
- LAN bridge mode-snapshot source fix d315c3ad0a6b4815119c22800b180ab49c596856 has passed the exact bridge policy workflow after checker correction: LAN bridge run #53091213749 SUCCESS; GNU89/ASan/UBSan bridge initialization policy, EINTR wait, stop-stage, error provenance, rollback-wait and source-check steps all passed. The checker-variable correction is in 8c1c82de4241f4cb449b62d960501bc41bd8e48b.
- Exact current head 6ded678c6029eb507562c2c48ae3e8a55550fd2c contains the firmware stop-gate checker correction: `check_storage_safe_remove.py` now asserts that both printer/IPTV stop failure and optional VLMCSD DNS refresh failure block firmware flash. The first storage-hotplug run #53090951936 failed at that now-corrected stale assertion; its source/storage regression steps had passed. Exact-head storage rerun #53091376902 is IN_PROGRESS.
- A separate exact run #53090952028 (from ff9aa2055773178f00c3d6d48f55bfa3807902e8) failed only in the detect-internet workflow's embedded firmware-stop-order checker: `flash.index()` matched the preflight-failure VPN-lock-release occurrence, not the success-path release; the success-path `release_status` errno capture is after the VPN stop calls. The checker also omitted the conditional `vlmcsd_dns_stop_refresh_status = restart_dhcpd()` error-capture operation from its stop-call list. This commit fixes the source-order walk by advancing a cursor after each capture and adds the DNS refresh call to the list; production C is unchanged.
- Exact LAN source validation still needs firmware L3: XY-C1 #53091050181 and both DBDC board jobs #53091050069 were IN_PROGRESS at the last check. Current XY-C1 run #53091376877 is also IN_PROGRESS. Older wireless product verification remains only for exact source SHA 11891a9598396e496bd30b7ade246ca0a44e0ea8 and cannot be transferred to newer DHCPv6/LAN source changes.
- DHCPv6 IA publication #53090141615 passed on checker child a8592cd95f38eb905891ab8a2e46ca5662cc0206; the production per-IA invalid T1>T2 discard fix is in b4a48dfd77a013311a36006051d84e17fbce6465. XY-C1 on that earlier source #53090035735 was still in progress when last checked.
- Local checkout/host execution is unavailable in this session; do not claim local GNU89/ASan/UBSan execution. Physical-router L4 remains NOT VERIFIED.

## Active task

1. Check the exact-head detect-internet signal workflow rerun after the embedded checker correction. Confirm VPN-lock-release occurrence pairing and DNS-refresh error capture are both validated.
2. Check storage-hotplug #53091376902 and exact-head XY-C1 Build/TRX/artifact. Also inspect earlier DBDC board runs; do not claim firmware L3 until the exact production-source SHA is covered.
3. If a workflow fails, inspect the first failing assertion/step and fix only the real stale contract or a reproduced source defect. Continue to a separate P1 source-backed bug after these validations.

## Verification boundary

- LAN bridge regression #53091213749 PASS on source commit d315c3ad0a6b4815119c22800b180ab49c596856; checker-only follow-up 8c1c82de4241f4cb449b62d960501bc41bd8e48b does not change LAN production source.
- Storage-hotplug #53090951936 failed only on the stale firmware stop-gate assertion, corrected at 6ded678c6029eb507562c2c48ae3e8a55550fd2c; exact-head rerun #53091376902 is pending.
- Detect-internet run #53090952028 failed on the embedded source-order checker for duplicate VPN-lock-release call site and missing conditional KMS DNS refresh entry. The current commit corrects that checker only; exact-head rerun is pending.
- The LAN source still requires a fresh XY-C1 Build/TRX/artifact and applicable DBDC builds. Previous wireless L3 is only for exact SHA 11891a9598396e496bd30b7ade246ca0a44e0ea8. No physical-router L4 result.
- Local GNU89/ASan/UBSan execution was NOT RUN in this session.

## Exact first action for the next GPT

Fetch live main, immutable backup and exact-head Actions for the checker-correction commit. Inspect detect-internet, storage-hotplug and XY-C1 first; fix the first failure or record PASS, then continue with a new source-backed P1 task.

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
