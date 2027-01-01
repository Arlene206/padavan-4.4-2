# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Every logical change must be published as one atomic main commit, followed by exact-SHA push Actions validation. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2027-01-01

## Current repository state

- Pre-checker-fix main `be34b16545d4530955bfd8878adac5f36d55dd56`; frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and untouched.
- PID 1 delayed protected-listener dispatch and its regression/checkers are aligned: Process step 5 and optional-listener regression step 87 passed on the corrected source. Shadowsocks direct-launch checker was corrected in `a610aab6604820f94f5afbb61ff1a79775a284c6`.
- WAN staged-header include fix `7d0a143c835da805554ae4e6fd7d2101847341e7` is included in current main; Build/TRX/artifact still needs exact-SHA confirmation.
- Guest wireless activation consistency fix `be34b16545d4530955bfd8878adac5f36d55dd56` replaces separate `*_radio_x`/`*_mode_x` reads with one NVRAM transaction for 5GHz/2.4GHz guest AP control, rejects invalid selectors, and adds failure-path regressions.
- The a610 Process lifecycle run `#53070293671` failed at step 134 due stale source checker expectations for LAN identity snapshot field indices: actual current `start_lan()` uses index 2 `wan_route_x`, 3 `lan_domain`, 4 `lan_proto_x`. This commit updates the workflow contract, including ordering; no production-source change is needed for that failure.
- Parent be34 exact Process inventory `#53070855869` PASS; Process lifecycle `#53070855647` IN_PROGRESS at last poll; XY-C1 `#53070855778` IN_PROGRESS (job `164337759111`); Wireless radio state regression `#53070855666` FAILED and must be diagnosed from its logs. Several other exact-head workflow checks have already passed.
- Legacy PR #1 is closed/unmerged. Do not transplant old patches over current main.

## Active tasks

1. Verify this workflow source-contract correction's exact-head Process run. It must pass step 134 and continue to later checks.
2. Diagnose and fix Wireless radio state regression `#53070855666` on be34, preserving production policy.
3. Follow be34 exact-head XY-C1 `#53070855778` through Build, TRX verification and artifact upload; retain the L3 boundary unless all pass on one SHA.
4. Continue P1 service lifecycle / wireless consistency audit with new caller-backed defects only; do not repeat completed PID 1 dispatch, LAN identity snapshot or WAN include checks.

## Verification boundary

- Parent `be34b16545d4530955bfd8878adac5f36d55dd56`: Process inventory `#53070855869` PASS; Process lifecycle `#53070855647` IN_PROGRESS at last poll; XY-C1 `#53070855778` IN_PROGRESS; Wireless radio state regression `#53070855666` FAILED.
- Older a610 Process `#53070293671`: FAILED at step 134 due stale LAN snapshot field index checker. Its source failure is now corrected in the workflow.
- Local tests/compile not run. No Build/TRX/artifact/L3 or physical-router/L4 success claimed unless exact-head checks show it.

## Exact first action for the next GPT

1. Fetch this commit's exact-head Process workflow and ensure step 134 now passes.
2. Fetch the log and steps for Wireless radio state regression `#53070855666`; correct its first causal failure.
3. Check exact be34 XY-C1 Build/TRX/artifact steps. Do not wait passively; progress independent failures.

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
