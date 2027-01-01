# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical slice uses one atomic main commit, tests before commit and exact-SHA push Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state

- Parent main: 20dbe5a1b92c144f2d183bbf14f1bca348a414ae. Frozen archive branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; do not modify it.
- Wireless restart now captures both radio mode selectors, AP/router mode, scheduled radio targets and per-band APCLI selectors in one checked NVRAM transaction before stopping interfaces. Primary and DBDC peer startup consume those snapshots; stop-failure restoration takes a complete snapshot and fails closed if it cannot be read. APCLI selector-generation splitting was addressed by d1bdff146e4fed145071bbca4061e04ad849ddb4; scheduled radio targets were integrated by 11891a9598396e496bd30b7ade246ca0a44e0ea8.
- Exact product-source SHA 11891a9598396e496bd30b7ade246ca0a44e0ea8: XY-C1 #53086714796 PASS (Build XY-C1 + TRX verification + artifact upload; artifact 18381026693, 13,092,316 bytes). DBDC #53086715121 PASS (JCG-836PRO/MT7615 and JCG-Q10Pro/MT7915 cross-build, RC/TRX verification and artifact upload). Physical-router L4 remains NOT VERIFIED.
- Current exact-head Wireless radio-state run #53087986546 on parent d1833e21b9e4f7e2329cf6fc02a2e7c46f596624 failed in scripts/check_wireless_radio_control_error.py:1073. The checker passed a string containing literal escaped \\n\\t to locate a C function whose declaration contains real line breaks; function_body therefore raised missing function. The source has a single definition of wireless_restart_start_snapshot_status( before its call sites. This commit replaces the brittle multiline signature with the stable function-name prefix; production C is unchanged.
- Parent push Actions: MiniUPnP UDP datagram receive framing regression #53088255564: in_progress/pending; AI handoff documentation contract #53088255576: in_progress/pending; MiniUPnP select descriptor bounds regression #53088255607: in_progress/pending; MiniUPnP options parser whitespace and pointer safety #53088255527: in_progress/pending; MiniUPnP network and lease text input safety #53088255571: in_progress/pending; MiniUPnP SSDP M-SEARCH header bounds regression #53088255569: in_progress/pending; 802.1x event-loop, descriptor and RADIUS safety #53088255586: in_progress/pending; MiniUPnP NFQUEUE SSDP packet framing regression #53088255538: in_progress/pending. New exact-head Wireless/HTTPD Actions must validate the checker correction. Local checkout/host execution is unavailable in this session; do not claim local tests. Firmware L3 is verified only for the exact source SHA above; router hardware L4 is not.

## Active task

1. Validate the function locator correction on the new exact main SHA. Triage the first subsequent failing source contract rather than weakening assertions.
2. Reconcile any remaining downstream checks that consume the unified wireless restart snapshot (radio-state, restart-marker, iNIC signal, HTTPD); update only stale contracts to match the actual source boundary.
3. Preserve the product-source verification boundary: if net_wifi.c, restart policy or target-build inputs change again, require fresh exact-SHA XY-C1 Build/TRX/artifact and both DBDC board builds.

## Exact first action for the next GPT

Fetch live main, immutable backup and push Actions for this commit. Inspect the new Wireless radio-state run first, then HTTPD and any other workflow triggered by the checker change. Continue with the first remaining failed contract; do not re-audit the completed XY-C1/DBDC product build unless product inputs change.

## Mandatory handoff checkpoint

Before context exhaustion, inspect live main, frozen backup, exact-head Actions, validation boundary and exact next action. Update this file only when those facts materially change; otherwise leave untouched and create no no-op commit.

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
