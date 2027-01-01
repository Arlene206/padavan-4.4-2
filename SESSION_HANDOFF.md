# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Each session resumes the same development effort rather than starting a new audit. Recover once, then execute. Every complete logical change must land as one atomic main commit; for a multi-file change, create all blobs, one Git tree and one commit before advancing main with a non-forced compare-and-swap against the expected SHA. Before context exhaustion, finish and commit the current safe slice, record verified tests and exact-head Actions, and leave the next actionable task. Do not stop at analysis or planning, and do not ask the user what to do next.

## Latest checkpoint — 2026-12-31

## Current repository state

- Main parent for the WAN startup snapshot ownership correction: d237e8c442d04d2266214e0eb73be87f31c5eeff. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged.
- LAN and DNSMasq AP/router generation fences are implemented and had prior host policy/source-contract PASS on exact 8678ecf.
- WAN AP-mode startup guard was added in d237e8c: wan_route_x is captured in the WAN IPv4 snapshot before global WAN side effects and AP mode fails closed with EAGAIN. Immediate source review found its per-unit loop still declared a same-named block-local snapshot, shadowing the function-scope preflight result. The current correction removes that declaration so the early captured tuple is the one parsed inside the loop.
- Two newly added WAN snapshot C tests also contained double-backslash null character constants; corrected to standard '\0'.
- Exact d237e8c WAN route #53065319712 failed a stale source contract in scripts/check_wan_dns_read_status.py, which expected a now-hoisted per-unit read. VPN lifecycle #53065319463 also failed a stale two-argument launch_wan_pppd signature expectation; Firewall Startup #53065319697 and USB modem identity #53065319728 failed their source regressions and need first-cause triage.
- Exact d237e8c XY-C1 #53065319630 was in progress at last poll; Build/TRX/artifact state not yet confirmed. No local compiler/test, no L3 or hardware L4 claim.

## Active task

1. Validate the corrected function-scope WAN snapshot, null literals and both startup checkers on exact-head WAN IPv4/WAN callback/WAN route Actions.
2. Fix the demonstrated stale VPN/Firewall/USB source-check contracts or product defects on the newest main SHA, one atomic task at a time.
3. Poll XY-C1 #53065319630 for Build, TRX and artifact outcomes on d237e8c; production code has changed again so validate latest SHA separately.

## Verification boundary

- Exact d237e8c WAN route #53065319712 failed the WAN DNS-read checker because it still searched for wan_ipv4_startup_snapshot_read(unit, ...); the new design reads once before the WAN loop. Current commit aligns that checker with the hoisted snapshot.
- Exact d237e8c WAN IPv4 startup policy compile/test result was not yet confirmed; current test file has two incorrect C null constants corrected here.
- Exact d237e8c VPN lifecycle #53065319463 failed only at stale checker signature launch_wan_pppd(int unit, int wan_proto). Firewall Startup #53065319697 and USB modem identity #53065319728 also failed and remain to be triaged from their first assertion/compile cause.
- Exact d237e8c XY-C1 #53065319630 was pending at checkpoint; no verified Build/TRX/artifact chain or L3 claim.
- No local compile or hardware L4 test is claimed.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head WAN IPv4, WAN DNS, WAN callback and WAN route runs for the snapshot ownership fix.
2. Triage VPN lifecycle, Firewall Startup and USB modem identity failures by their first causal assertions; update source checks only when they demonstrably lag production APIs.
3. Confirm exact-head XY-C1 Build, TRX and artifacts. Keep L3 unverified unless every stage passes on the same SHA.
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
