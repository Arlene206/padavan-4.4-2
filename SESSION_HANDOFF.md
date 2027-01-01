# Cross-session developer handoff

# Cross-session execution mandate

Recover the live repository once, then execute. Every logical change is one atomic commit on `main`, followed by exact-SHA push Actions inspection. Do not stop at analysis or ask the user for another task.

## Latest checkpoint — 2027-01-01 10:44:55 UTC+8

## Current repository state

- Parent `main` before this checker commit: `7889ab5f66e054b55b017ab39dac9840114284e7`; this commit contains two checker fixes, the log entry and this checkpoint. Fetch live `main` on takeover to get its resulting exact SHA.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable. Existing `work/*` refs are legacy inventory only: do not switch to, update or delete them. `main` is the only development branch. No PRs.
- APCLI startup carries the already-validated RT/WL mode from `init_bridge()` through `mode_snapshot_valid/mode_snapshot`. Snapshot-aware bridge wrappers forward `(radio_on,1,mode_x,...)`; legacy public/cleanup wrappers forward `(radio_on,0,0,...)` and retain their independent checked snapshot. Remaining SSID/WISP/AutoConnect/AP-mode reads stay in the APCLI transaction and fail closed.
- This commit updates `scripts/check_guest_lan_isolation_status.py` (normalizes the multiline RT AP call; aligns all three APCLI internal function-body locators, snapshot call, wrapper delegation and mode-snapshot validation) and `scripts/check_modem_wan_start_status.py` (same API/transaction contract and legacy/new wrapper delegation). Production C and workflow files are unchanged.
- Bridge wireless selector capture and AP/WDS/APCLI snapshot forwarding are already implemented in the current source tree; see the root `dev_log.md` and preceding implementation/checker commits through `e6735eb`.

## Validation state

- Exact parent Wireless radio-state run #53077259021 on `e6735eb43880cc5da43c5b1a62d628d89397d38e` failed at `scripts/check_guest_lan_isolation_status.py:827`. Guest policy binaries, bridge membership test and earlier source checks printed PASS; the causal failure was the multiline RT AP wrapper assertion. This commit normalizes the assertion and updates the remaining stale APCLI checks in that checker.
- Exact parent XY-C1 run #53077258985 failed at `scripts/check_modem_wan_start_status.py:3112` on the removed APCLI internal signature. GNU89/Werror/ASan/UBSan policy tests and prior WAN/firewall contracts printed PASS. Build XY-C1, TRX and artifact were skipped; this commit aligns the checker with the new mode-snapshot API.
- Parent `main` `7889ab5f66e054b55b017ab39dac9840114284e7` exact push Actions for MiniUPnP M-SEARCH, UDP framing, select bounds, options parser, NFQUEUE, lease/network text, 802.1x and AI handoff were completed SUCCESS at last poll. They do not exercise the changed wireless/WAN checker blocks.
- New checker assertions were cross-checked against current `net_wifi.c`; local Python/host execution NOT RUN (no local checkout). Exact-head push Actions for THIS COMMIT must be fetched next.
- Firmware L3 NOT VERIFIED: no same-SHA Build + TRX verification + artifact upload pass. Physical-router L4 NOT VERIFIED.

## Active task and exact first action

1. Fetch live `main` and exact `push` Actions for this checker commit. Inspect Wireless radio-state and XY-C1 first-failing steps, plus any WAN/Process jobs running the same checkers.
2. Repair the first causal mismatch without weakening the contract; continue to a fresh exact-head push run.
3. Verify the APCLI checks pass and XY-C1 reaches firmware detection. Only claim L3 if Build, TRX verification and artifact upload all pass on one exact production-source SHA.
4. When this slice is green, resume a distinct unfinished priority task in `REFACTOR_ROADMAP.md`; do not repeat bridge/APCLI mode snapshot review without new evidence.

## Mandatory handoff checkpoint

Before stopping, reconcile live `main`, frozen backup, exact current-head Actions, validation boundary and first next action. Keep `dev_log.md` newest-first and rotate only at its documented threshold. Update the roadmap only for material module status/priority changes. No side branches, force push or PR.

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
