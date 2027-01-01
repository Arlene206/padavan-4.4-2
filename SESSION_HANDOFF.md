# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical slice uses one atomic main commit, tests before commit and exact-SHA push Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state

- Live main parent for this workflow/test-harness correction: `d5c2212f1b52215de693225dfb0949821c0c52a4`. Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- LAN mode consistency production changes are in `net_lan.c`: `d315c3ad0a6b4815119c22800b180ab49c596856` adds the multicast bridge snapshot guard, and `b05864daaa9701a9f2af5d5fdf5965e280bf3cd3` adds same-transaction `wan_route_x` validation to router-only switch VLAN programming. Both reject stale AP/router mode before topology/VLAN writes.
- Firmware-update KMS/DNS convergence is committed at `ff9aa2055773178f00c3d6d48f55bfa3807902e8`; firmware stop/rollback refreshes DNSMasq from live VLMCSD process state. The checker-only alignment and storage checker follow-ups are in descendants.
- Exact b058 LAN bridge regression #53091910452 passed. Exact b058 detect-internet #53091910406 and AI handoff #53091910042 passed.
- A previous bridge-policy compile failure was traced to the new shared header include `ap_mode_read_policy.h`: `bridge_init_policy.c` now includes `trunk/user/shared/src`, but several workflow compile commands passed only the RC include directory. Firewall's compile command was corrected in `d5c2212f1b52215de693225dfb0949821c0c52a4`; this slice corrects the remaining Process Lifecycle, WAN DHCP callback and WAN route compile commands and makes all related workflows watch the shared header.
- Exact b058 failures were harness-only preprocessing failures at `bridge_init_policy.c:6`, not C regression failures: Process Lifecycle #53091909953, WAN DHCP callback #53091910287, and WAN route status #53091910041. Firewall Startup #53091910094 is being rerun after its include-path correction. The exact b058 LAN test passed.
- Firmware validation remains pending: XY-C1 #53091910056 was last observed at the Build XY-C1 step (59/66); DBDC #53091910060 was at cross-build (8/14 for both boards). Do not claim firmware L3 until the same production-source tree completes Build, TRX verification and artifact upload. Physical-router L4 remains NOT VERIFIED.
- No local checkout or host test runner is available in this session; no local GNU89/ASan/UBSan run is claimed.

## Active task

1. Inspect exact-head Process Lifecycle, WAN DHCP callback, WAN route and Firewall Startup runs after this compile include correction; confirm the bridge policy GNU89/ASan/UBSan binary builds and executes.
2. Poll the source-bearing b058 XY-C1 and both DBDC build/TRX/artifact jobs; record board results and artifact IDs only after completion.
3. Fix any new exact-head failure at its earliest failing step, separating workflow/source-contract failures from production compile or runtime failures.

## Verification boundary

- LAN bridge policy passed on b058, including the router-mode guard. The earlier d315 multicast bridge check also passed.
- Process Lifecycle #53091909953, WAN DHCP #53091910287 and WAN route #53091910041 failed only because their bridge policy test compile omitted `-I trunk/user/shared/src`; the firewall equivalent was corrected in d5c2212. This commit fixes the remaining compile commands and adds path-trigger coverage.
- XY-C1 #53091910056 and DBDC #53091910060 were still in progress at last poll. No firmware L3 claim; physical router L4 NOT VERIFIED.
- Local GNU89/ASan/UBSan execution was NOT RUN.

## Exact first action for the next GPT

Fetch live main and the frozen backup; inspect exact-SHA Process Lifecycle, WAN DHCP callback, WAN route and Firewall Startup compile steps, then poll the existing b058 XY-C1/DBDC firmware jobs. If any bridge regression still fails, inspect the compiler log before changing source.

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
