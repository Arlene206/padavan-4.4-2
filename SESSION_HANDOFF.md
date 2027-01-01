# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Every logical change must be published as one atomic main commit, followed by exact-SHA push Actions validation. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2027-01-01

## Current repository state

- Pre-checker-fix main: `7d0a143c835da805554ae4e6fd7d2101847341e7`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- PID 1 delayed protected-listener dispatch is in place. The fixture correction in `df12b7b` is now exercised by Process workflow #53069984599: step 5 passed; step 87 shell syntax and `autostart_optional_start_status.sh` passed.
- Process workflow #53069984599 then FAILED at step 91 in `scripts/check_optional_app_start_status.py:55`: its Shadowsocks autostart source checker still expects direct `/usr/bin/shadowsocks.sh start`, while source intentionally calls `run_optional_protected_listener_start "Shadowsocks" "shadowsocks"` for PID 1 queue dispatch. This commit updates the stale checker contract, explicitly rejecting direct launch and requiring queue regression assertions.
- WAN staged-header fix `7d0a143c835da805554ae4e6fd7d2101847341e7` changes the shared header include to `<ap_mode_read_policy.h>`, adds the host-test include path and strengthens source contracts. Exact XY-C1 #53069984681 passed steps 55–59 and was in Build step 60 at last poll; final Build/TRX/artifact state must be captured. Its replacement exact-head run is pending.
- Earlier XY-C1 #53068761827 on `2a5bfb04` failed due the original invalid relative include; it is superseded by the staged-header fix and must not be cited as current-source evidence.
- Legacy PR #1 is closed/unmerged; do not overwrite evolved main with older patches.

## Active tasks

1. Verify this checker commit's exact-head Process workflow. It must advance beyond step 91 and complete all relevant lifecycle checks.
2. Capture final exact-SHA XY-C1 run #53069984681. The staged-header source commit only earns L3 if Build, TRX verification and artifact upload all pass on the same SHA; if run is cancelled by descendant push, inspect descendant exact-SHA XY instead.
3. Continue P1 RC/PID 1 startup-result and service lifecycle/rollback review, using distinct reproducible defects; do not repeat the completed PID 1 listener dispatch or header include fix.

## Verification boundary

- Parent `7d0a143c835da805554ae4e6fd7d2101847341e7`: Process step 5 PASS and optional-listener shell step 87 PASS; Process stopped at step 91 due only to stale direct-Shadowsocks checker locator.
- XY-C1 #53069984681 on `7d0a143c835da805554ae4e6fd7d2101847341e7`: prerequisites 55–59 PASS; Build step 60 IN_PROGRESS at last poll; TRX/artifact pending.
- This checker fix's Actions are PENDING. No local test, L3 TRX/artifact or physical-router L4 PASS is claimed.

## Exact first action for the next GPT

1. Check exact-head Actions after this commit; inspect Process inventory/lifecycle beyond step 91.
2. Fetch final XY-C1 state for #53069984681 and the exact descendant run if cancelled. Confirm Build, TRX and artifact on one SHA.
3. Continue P1 service lifecycle/rollback work only after reconciling the CI results.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, reconcile live main, frozen backup, exact-head Actions, validation limits, active task and first next action. Only update if materially stale; never create a no-op SHA synchronization commit.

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
