# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Keep each logical change atomic on `main`, validate the exact pushed SHA, and preserve a precise continuation point. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2026-12-31

## Current repository state

- Current main source baseline before this checker repair: `af2b9ddea09d129ddc6ea86c0f243b83fa1929b2`. The frozen `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve it unchanged.
- WAN startup now reads one function-scope `wan_ipv4_startup_snapshot` before any WAN side effects and rejects stale AP-mode startup with `EAGAIN`. Commit `af2b9dd` removed a shadowing block-local declaration so the later per-unit parsing reuses the validated preflight snapshot, corrected four malformed null character constants in the policy tests, and aligned the WAN DNS snapshot checker.
- Current checker gaps are source-contract drift, not confirmed production defects: `check_wan_ifname_bounds.py` and `check_modem_wan_start_status.py` still expect the removed per-unit `wan_ipv4_startup_snapshot_read(unit, ...)`; the real function reads `wan_ipv4_startup_snapshot_read(0, ...)` before setup. `check_vpn_server_lifecycle.py` still expects the old two-argument public PPP launch and omits the `expected_ifname` argument in its locked-helper call.
- Exact d237e8c runs exposed these stale contracts: WAN DHCP callback #53065319711 (`check_wan_ifname_bounds.py`); USB modem identity #53065319728, Firewall Startup #53065319697, Process inventory #53065319645 and XY-C1 #53065319630 (`check_modem_wan_start_status.py`); VPN server lifecycle #53065319463 (old PPP launch signature); WAN route #53065319712 (the DNS snapshot assertion, corrected in af2b9dd).
- The WAN AP-mode policy/C regression binaries passed in the failed workflows before checker failure. XY-C1 #53065319630 stopped before its firmware-build step; it is not an L3 build failure and provides no L3 evidence.
- Actions for exact `af2b9ddea09d129ddc6ea86c0f243b83fa1929b2` were queued/in progress at last inspection: WAN DHCP callback #53065694436, WAN route #53065694678, VPN server #53065694634, USB modem #53065694729, Firewall Startup #53065694661, Process inventory #53065694639, XY-C1 #53065694656, AI handoff #53065694443, Wireless DBDC #53065694597 and NVRAM audit #53065694731. These do not validate any successor SHA.
- No local checkout/compiler test, actual target firmware build, or physical-router L4 validation is claimed.

## Active task

1. Align the three remaining source checkers with the verified WAN startup snapshot and PPP launch signatures. No production C change is warranted by the observed failures.
2. After commit, inspect exact-`push` Actions on its new main SHA for WAN DHCP callback, WAN route, VPN server, USB modem, Firewall Startup, Process inventory, XY-C1 and AI handoff. Triage any new first-cause failure; leave pending runs explicitly pending and continue independent work.
3. Once these contracts pass, continue reviewing delayed services that use the cached AP/router Boolean from `init_router()`, starting with call sites that can start router-only listeners after LAN/DNSMasq startup.

## Verification boundary

- Exact d237e8c #53065319711, #53065319728, #53065319697, #53065319645, #53065319630 and #53065319463 failed in Python source contracts after preceding relevant C/policy checks passed. The first failure in each log was captured and attributed to the stale references described above.
- Exact d237e8c WAN route #53065319712 failed its PPPoE manual-mode source assertion because it expected a per-unit snapshot read. Commit af2b9dd updated `check_wan_dns_read_status.py` to assert the preflight `read(0, ...)` before the loop.
- Exact af2b9dd Actions had not all completed when this checkpoint was prepared. The new checker repair must be judged only by Actions with its own exact `head_sha`.
- The XY-C1 workflow on d237e8c failed before `Build XY-C1`; no Build/TRX/artifact chain or L3 claim exists. A later firmware-input source commit must trigger full firmware build and TRX/artifact validation under the workflow's existing detector.
- No local compile/test or physical-router L4 validation is claimed.

## Exact first action for the next GPT

1. Fetch live `main` and the frozen backup ref; verify the new checker-repair commit is still the main head.
2. Fetch exact-`push` Actions for that SHA and inspect the first failed step/log for each relevant workflow. Do not count older d237/af2b runs as validation of the new SHA.
3. When the checker workflows pass, resume the delayed-service AP/router mode-consumer review described above; do not repeat completed LAN, DNSMasq or WAN snapshot audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending, compare the live main SHA, frozen backup, exact-head Actions, validation boundary, active task and first action against this file. Update only if materially stale; do not create a no-op or SHA-synchronization commit.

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
