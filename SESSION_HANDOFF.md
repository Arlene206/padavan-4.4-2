# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Every logical change must be published as one atomic main commit, followed by exact-SHA push Actions validation. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2026-12-31

## Current repository state

- Parent main SHA for the WAN contract repairs: `8c1e95212ff649dc93c26e1b91b9434e63246e45`. Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- WAN IPv4 startup reads one coherent unit-0 snapshot before WAN side effects, rejects read errors and stale AP/bridge mode immediately, then parses that same snapshot at the top of the per-unit loop before interface identity/setup.
- Exact 8c1 WAN route #53067160244 failed `scripts/check_wan_vlan_setup.py`: its assertion still expected six pre-unit abort-helper calls, but the snapshot-read and AP-mode early exits bring the verified total to eight. This commit updates the count and verifies those early exits precede global setup.
- Exact 49b XY-C1 #53067002493 failed `scripts/check_wan_firewall_status.py`: the checker still required a per-unit `wan_ipv4_startup_snapshot_read(unit, ...)` before parsing. The implementation reads once with unit 0 before global side effects and parses that snapshot at the beginning of the unit loop. Host tests preceding this source check, including WAN IPv4 snapshot policy/source regression, passed; firmware Build/TRX/upload were skipped.
- Exact 49b WAN DHCP callback #53067002544 failed in embedded Python because integer offsets were compared with string variables `start_mode_read` and `start_mode_match`, raising `TypeError: '<' not supported between instances of 'int' and 'str'`. The new contract compares explicit `.index()` offsets.
- Exact 8c1 AI handoff #53067160195 PASS; HTTPD, MiniUPnP and 802.1x workflows on that SHA also PASS.
- No local compilation or physical-router validation is claimed. No XY-C1 L3 firmware/TRX/artifact result is claimed: its source-contract step failed first, and build/upload were skipped.

## Active task

1. Validate these checker/workflow corrections on their exact push SHA: WAN route, WAN DHCP callback, WAN firewall status (XY-C1) and AI handoff.
2. Inspect first causal failures only; do not count 8c1 or 49b runs as validation of the new SHA.
3. If XY-C1 passes host checks, verify Build, TRX and artifact upload all on the same exact SHA before any L3 claim.
4. After these source contracts pass, continue the delayed boot-service/custom startup-script AP/router mode audit.

## Verification boundary

- Exact 8c1 WAN route #53067160244 failed only at the stale six-abort count in `check_wan_vlan_setup.py`; earlier PPP, VLAN, DHCP, NAT, bridge and related regressions in that job passed.
- Exact 49b XY-C1 #53067002493 failed at the stale snapshot placement assertion in `check_wan_firewall_status.py`; the shared AP-mode/WAN snapshot host tests passed. Build XY-C1 and TRX verification were skipped.
- Exact 49b WAN DHCP #53067002544 failed from the checker TypeError, not a C or policy regression. The explicit source-offset comparison fixes the defect.
- Exact 8c1 AI handoff #53067160195 PASS. Its handoff contract remains required.
- No local L2 compile/test, L3 firmware image/TRX/artifact, or L4 hardware test claimed.

## Exact first action for the next GPT

1. Fetch live `main`, frozen backup and exact-head Actions for this repair commit. Inspect WAN route, WAN DHCP, XY-C1 and AI handoff.
2. Fix any remaining first failure without weakening the one-snapshot-before-side-effects / parse-before-interface-setup invariant.
3. Once XY-C1 passes source checks, validate the same SHA through actual Build, TRX and artifact upload; otherwise continue independent source-checker fixes and delayed-service mode review.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, reconcile the live main SHA, frozen backup, exact-head Actions, validation boundary, active task and first action against this file. Update only if materially stale; never create a no-op SHA-synchronization commit.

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
