# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Every logical change must be published as one atomic main commit, followed by exact-SHA push Actions validation. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2027-01-01

## Current repository state

- This handoff-sync commit descends from latest main source/checker chain: production fix `a406595b188446fd0d9c2732159c1a4a36f2916a`, followed by checker-only correction `d7cfdade62f91d3b8b1b5ef034643d555b41cd56`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not touch.
- LAN runtime gateway publication previously read `wan_route_x`, `dhcp_enable_x`, and the LAN/runtime tuple in separate operations. A concurrent mode/DHCP change could mix configuration generations. Source commit `a406595b` now includes both selectors in the same 11-field NVRAM snapshot used by `update_lan_status()`; gateway selection is derived only after that snapshot completes.
- Added `lan_dhcp_runtime_mode_resolve()` regressions for exact DHCP-enable matching, AP-mode independence, malformed values, invalid mode values and read failures. Added `scripts/check_lan_runtime_snapshot.py` and wired it into the WAN DHCP callback workflow.
- Exact source-SHA WAN DHCP workflow `#53073720435` on `a406595b` failed at the pre-existing checker `scripts/check_lan_dhcp_deconfig.py:1426`, which still required the removed separate `is_dhcpd_enabled_status()` read. Before that assertion, GNU89/`-Werror`/ASan/UBSan builds and runs for `dhcp_lease_policy.c` and `lan_dhcp_callback_policy.c` passed. This was a stale checker contract, not a regression-test failure.
- Checker-only commit `d7cfdade` updates the old contract to require `wan_route_x` and `dhcp_enable_x` inside the same runtime snapshot and checks snapshot → mode parse → mode resolve → gateway resolve → metadata publish ordering. At last poll, exact-`d7cfdade` push runs had not yet appeared; do not claim those checks PASS until the runs complete.
- On `a406595b`, XY-C1 firmware run `#53073720682` was IN_PROGRESS at the last poll. The `d7cfdade` descendant changes only a checker, so that exact production-source build may validate the source slice if Build, TRX verification and artifact upload all PASS. Physical-router L4 remains unverified.
- Startup recovery and branch/backup checks were completed once. Legacy PR #1 remains closed/unmerged; do not transplant it.

## Active tasks

1. Check exact-`d7cfdade` push Actions, especially WAN DHCP callback workflow `#`; confirm the corrected legacy checker and new runtime-snapshot checker both pass. Investigate and fix any failure.
2. Inspect XY-C1 run `#53073720682` on exact production source `a406595b`; only claim firmware L3 if Build, TRX verification and artifact upload pass on that same SHA.
3. Continue the next distinct P1 source-backed defect; do not repeat the completed PID 1, LAN DHCP callback, WAN sysctl or process-inventory audits without new evidence.

## Verification boundary

- Source change `a406595b`: the two LAN policy binaries passed under GNU89/`-Werror`/ASan/UBSan before the stale checker stopped the WAN DHCP callback job. The job's later checks were skipped.
- Checker correction `d7cfdade`: exact-head Actions were not yet visible at the last poll.
- No local compilation, no confirmed TRX/artifact result for this production SHA, and no physical-router L4 validation are claimed.

## Exact first action for the next GPT

1. Fetch exact push Actions for current main and inspect the WAN DHCP callback run. Verify both `scripts/check_lan_dhcp_deconfig.py` and `scripts/check_lan_runtime_snapshot.py` pass; fix the first actual failure.
2. Check XY-C1 `#53073720682` step-by-step for Build, TRX and uploaded artifact on `a406595b`.
3. Continue a new source-backed P1 fix, preserving atomic commits and exact-SHA Actions checks.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, reconcile live main, frozen backup, exact-head Actions, validation boundary, active task and first next action. Only update if materially stale; never create a no-op SHA synchronization commit.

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
