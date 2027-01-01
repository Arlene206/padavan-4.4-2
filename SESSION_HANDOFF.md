# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Each session resumes the same development effort rather than starting a new audit. Recover once, then execute. Every complete logical change must land as one atomic main commit; for a multi-file change, create all blobs, one Git tree and one commit before advancing main with a non-forced compare-and-swap against the expected SHA. Before context exhaustion, finish and commit the current safe slice, record verified tests and exact-head Actions, and leave the next actionable task. Do not stop at analysis or planning, and do not ask the user what to do next.

## Latest checkpoint — 2026-12-31

## Current repository state

- Main parent for this WAN callback source-contract correction: 6ac21ce24cf51b081b31250ca8e2d91d40344dc3. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged.
- LAN startup snapshots wan_route_x with LAN IP/netmask and AP-specific resolver values, then rejects mismatch with caller-selected AP/router mode before br0 address configuration. AP fields are indexes 3–7 after selector index 2.
- DNSMasq startup independently validates wan_route_x in the same DHCPv4/DHCPv6/static-host transaction; exact 8678ecf DNSMasq lifecycle #53064353122 PASS, AP-mode checked-consumer #53064353086 PASS, AI docs #53064353063 PASS, process inventory #53064353068 PASS; NVRAM transaction audit #53064353217 PASS; HTTPD security #53064353309 PASS.
- Exact 6ac21ce WAN DHCP callback #53064559020 compiled and passed policy binaries but failed embedded source checker at an obsolete AP-domain index (expected index 2, actual index 3). Current workflow correction updates it to selector/domain fields [2]/[3], and explicitly checks mode-parse/match ordering before bridge IP setup. New exact-head run pending.
- Exact 6ac21ce HTTPD Security #53064559014 PASS and AI handoff #53064559025 PASS; 802.1x #53064558975 was still in progress at last poll.
- XY-C1 #53064353255 on production SHA 8678ecf was in progress with Build XY-C1 active, TRX/artifact pending. New checker-only SHA 6ac21ce XY-C1 #53064559039 was also in progress at last poll; because only workflow/docs changed there, check whether detector runs host-only. No L3 claim.
- No local checkout/compiler execution or hardware L4 test claimed.

## Active task

1. Verify new exact-head WAN DHCP callback after embedded AP-domain index/order fix; resolve the next actual stale assertion if any.
2. Inspect production XY-C1 #53064353255 on 8678ecf through Build, TRX and artifact. L3 only when all are PASS on this exact production SHA.
3. Continue AP/router mode generation audit for WAN startup: init_router caches is_ap_mode before LAN/DNSMasq and only enters WAN startup through that cached branch; inspect if WAN internal start revalidates wan_route_x before side effects.

## Verification boundary

- Exact 8678ecf DNSMasq lifecycle PASS; AP-mode checked-consumer PASS; AI handoff PASS; process inventory PASS; NVRAM transaction audit PASS; HTTPD security PASS.
- Exact 6ac21ce WAN DHCP callback #53064559020: compiled DHCP and LAN runtime/deconfig policy binaries passed; embedded source checker failed on stale lan_domain index 2. The current workflow correction has not run yet.
- Exact 8678ecf XY-C1 #53064353255 and exact 6ac21ce XY-C1 #53064559039 were in progress at last poll; no confirmed TRX/artifact outcome yet.
- No local compilation or L4 validation claimed.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head WAN DHCP callback for the workflow source-contract correction; retrieve logs if it fails again.
2. Verify XY-C1 Build/TRX/artifact on production SHA 8678ecf, not merely the checker-only 6ac21ce.
3. Inspect WAN start mode gating and transaction snapshots to ensure cached router mode cannot start WAN after concurrent switch to AP mode.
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
