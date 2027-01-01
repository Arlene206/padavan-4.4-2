# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical slice uses one atomic main commit, tests before commit and exact-SHA push Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state

- Parent `main`: `c59084c116462c1413fa188f0b8b5ce541b13140`; this commit fixes a concrete wireless restart race: one band restarted AP, WDS and AP-client through three public wrappers, each of which independently re-read its own `*_mode_x`; a concurrent NVRAM apply could therefore start one radio from mixed mode generations. DBDC restart had the same issue between its primary and peer sequences. Stop-failure restore also repeated independent mode reads.
- The restart now captures `wl_mode_x`, `rt_mode_x` and the AP/router `wan_route_x` selector in one checked NVRAM transaction before shutdown. The same immutable selector snapshot is passed to AP → WDS → AP-client for primary and peer band startup, and to stop-failure restoration. Transaction begin/read/end and selector validation are covered by GNU89 regression cases; close/read failure clears every output and blocks startup.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; main-only development. PR #1 remains closed/unmerged.
- Prior VPN transactional selector work remains validated; no VPN source changes in this slice.

## Active task

Validate this atomic wireless restart selector-generation fix on its exact SHA. First inspect Wireless radio state regression and Wireless DBDC build/cross-compile. Then run exact SHA XY-C1 Build, TRX verify and artifact upload; reconcile relevant checks for bridge startup, APCLI/WDS snapshots, rollback and mode selector bounds. Repair actual source/test/checker failures without weakening fail-closed startup. After PASS, resume the remaining network/router-state consumer audit from this branch.

## Verification boundary

- The source defect and fix are in THIS COMMIT. Parent `c59084c116462c1413fa188f0b8b5ce541b13140` had no single snapshot shared across the sequential AP/WDS/AP-client restart interfaces; exact parent wireless Action results covered existing bridge init snapshots but did not exercise the restart sequence as a same-generation contract.
- New workflow adds the formerly uncompiled `wireless_restart_policy.c` GNU89 ASan/UBSan regression and source-ordering checks. These local tests are NOT yet run; exact-head Actions will be the executable evidence.
- Last verified production base `64320aad1cf9fd8f40ae116a1d026e423154c53b` had XY-C1 Build, TRX verification and artifact upload PASS (artifact 13,091,565 bytes). This commit changes production `net_wifi.c`, so that prior L3 result does NOT cover this new production SHA; rerun the full XY-C1 workflow.
- Previous wireless radio-state #53078706137 PASS, VPN lifecycle #53080547267 PASS, exact main Firewall Startup #53080690434 PASS, plus exact-main MiniUPnP, HTTPD, 802.1x and AI-handoff passes are recorded in dev_log.md. Local checkout/GNU89/ASan/Python environment remains unavailable; don't claim local test execution. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main` and this commit's push Actions. Inspect the new Wireless radio state source-check and `wireless_restart_policy.c` compile/run first; then inspect Wireless DBDC and XY-C1 Build/TRX/artifact jobs. Confirm restart captures both band modes and `wan_route_x` before the first stop, passes the same mode snapshot to all AP/WDS/APCLI primary/peer steps, and fail-closes rollback when no valid snapshot exists. Fix any causal failures and continue P1 work while independent Actions are pending.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live `main`, frozen backup, exact-head Actions, validation boundary and exact next action. Update this file only when those facts materially change; otherwise leave untouched and create no no-op commit.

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
