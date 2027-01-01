# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Every logical change must be published as one atomic main commit, followed by exact-SHA push Actions validation. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2027-01-01

## Current repository state

- Pre-indentation-fix main `fc56ffb9b5bbe46264476b7df2a1969812f8718f`; frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched.
- PID 1 delayed protected-listener dispatch, SmartDNS and Shadowsocks checker migrations are aligned; optional-listener regression step 87 passed in prior Process runs.
- WAN AP-mode staged header include fix `7d0a143c` and guest AP radio/mode transactional snapshot fix `be34b165` are in main.
- LAN identity source-checker correction was committed in `d02976cf453d0e4c401a118d33ac3a8823b1e3a9`: field indices are 2 `wan_route_x`, 3 `lan_domain`, 4 `lan_proto_x`; exact Process run must pass step 134.
- Wireless mode checker correction `fc56ffb9b5bbe46264476b7df2a1969812f8718f` distinguished scalar AP mode reads from transactional guest AP selectors. Exact Wireless radio state #53071168731 then passed step 4 but failed step 7 due an indentation error introduced in `scripts/check_guest_lan_isolation_status.py`. This commit corrects that syntax.
- FC56 XY-C1 `#53071168773` was IN_PROGRESS at last poll, before Build/TRX/artifact steps. Parent Process run `#53071071086` remained IN_PROGRESS before step 134. The indentation-fix commit's Actions are pending.
- Legacy PR #1 remains closed/unmerged; do not transplant older patches over current main.

## Active tasks

1. Verify this checker syntax fix's exact-head Wireless radio state and Process lifecycle runs; ensure guest transactional source checks pass.
2. Confirm d029 Process workflow step 134 passes the updated LAN field order check.
3. Follow exact-head XY-C1 through Build, TRX and artifact upload; only claim L3 after all succeed on one SHA.
4. Continue distinct P1 service-lifecycle/wireless consistency work.

## Verification boundary

- Parent `fc56ffb9b5bbe46264476b7df2a1969812f8718f` Wireless radio state #53071168731 failed at step 7 only due Python indentation in guest-isolation checker; step 4 passed.
- FC56 XY-C1 #53071168773 IN_PROGRESS before Build; no TRX/artifact yet.
- d029 Process #53071071086 IN_PROGRESS before step 134.
- Local tests/compilation not run. No firmware/TRX/artifact L3 or physical-router L4 success claimed.

## Exact first action for the next GPT

1. Fetch this commit's exact-head Wireless radio state and Process checks; inspect first failure if any.
2. Confirm d029's LAN checker step 134 passes.
3. Check exact-descendant XY-C1 Build/TRX/artifact.
4. Continue next P1 issue with an atomic code/test commit.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, reconcile live main, frozen backup, exact-head Actions, verification boundary, active task and first next action. Only update if materially stale; never create a no-op SHA synchronization commit.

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
