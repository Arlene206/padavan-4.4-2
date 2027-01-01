# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Every logical change must be published as one atomic main commit, followed by exact-SHA push Actions validation. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2026-12-31

## Current repository state

- Parent main SHA for this MTU checker repair: `23c6683f046f204861dff9f9f3e4ae6879c29023`. Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- WAN IPv4 startup reads one coherent unit-0 snapshot before global WAN side effects, rejects read errors and stale AP/bridge mode, and parses that same cached snapshot at the top of the unit loop before interface identity/setup.
- Exact 23c6683 WAN route #53067532660 passed the earlier WAN/VLAN, PPP, DNS, DHCP, NAT, bridge and gateway ARP checks, then failed at `scripts/check_wan_initial_mtu_status.py:151`. Its contract still expected the removed per-unit `wan_ipv4_startup_snapshot_read(unit, ...)`; this commit updates it to require the unit-0 preflight read and prove read-error/AP-mode rejection precede global setup.
- Exact 23c6683 WAN DHCP callback #53067532642 PASS; AI handoff #53067532560 PASS; HTTPD #53067532538, 802.1x #53067532525, workflow-size guard #53067532536 and the triggered MiniUPnP regression suite PASS.
- Exact 23c6683 XY-C1 #53067532504 was still in progress at the last poll, with its cross-build job running. Its final Build/TRX/artifact status must be checked; no L3 result is claimed yet.
- No local compiler execution or physical-router validation is claimed.

## Active task

1. Validate this MTU checker repair on its exact successor SHA through WAN route Actions.
2. Poll the exact 23c6683 XY-C1 run #53067532504 independently and inspect its Build, TRX verification and artifact upload steps on that same SHA.
3. Inspect first causal failures only; do not use older-SHA runs as validation for the successor.
4. Once current WAN source contracts are green, continue the delayed boot-service and custom startup-script AP/router mode review.

## Verification boundary

- Exact 23c6683 WAN route #53067532660: all earlier checks passed through gateway ARP; the first failure was the stale per-unit snapshot reference in the initial MTU checker. No production C failure was reported by that assertion.
- Exact 23c6683 WAN DHCP #53067532642 and AI handoff #53067532560 PASS.
- Exact 23c6683 HTTPD, 802.1x, workflow-size guard and triggered MiniUPnP regressions PASS.
- Exact 23c6683 XY-C1 #53067532504 was in progress at last poll. Build/TRX/artifact completion is not established.
- No local L2 test/compile, L3 firmware/TRX/artifact or L4 physical-router test is claimed.

## Exact first action for the next GPT

1. Fetch live `main`, frozen backup and exact-head Actions for this MTU checker repair. Inspect its WAN route run first.
2. Poll XY-C1 #53067532504 and confirm the Build, TRX validation and artifact upload outcomes on its exact SHA; do not infer success from an in-progress cross-build job.
3. Fix any remaining first-cause checker failure without weakening the preflight snapshot ordering or MTU failure-propagation assertions.
4. Continue delayed boot-service/custom startup-script AP/router mode review after the current WAN checks pass.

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
