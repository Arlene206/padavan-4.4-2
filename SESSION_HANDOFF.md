# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Every logical change must be published as one atomic main commit, followed by exact-SHA push Actions validation. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2027-01-01

## Current repository state

- Latest pre-fix main checkpoint: `2d21ea4712befd3cb0d59985574a02466d767420` (handoff-only checkpoint commit; exact AI handoff documentation workflow #53069163528 PASS). Product-source baseline: `2a5bfb04f9595567a542d1e4e5ddbda0d62f5f66`. Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- Delayed protected listeners dispatch through PID 1 using `notify_protected_listener`; the helper is unconditional top-level in `autostart.sh`, and all six launch calls are standalone. This audit is complete; do not repeat it.
- Exact source-SHA Firewall Startup #53068761808 PASS. Exact Process inventory/lifecycle #53068761971 FAILED at step 87 because its optional-start fixture still expected a direct AdGuardHome launch. The first causal error was `AdGuardHome start was not attempted`; production authorization code was not implicated.
- Exact source-SHA XY-C1 #53068761827 was IN_PROGRESS in cross-build job 164331070496 at last inspection. Do not claim L3 until Build XY-C1, TRX verification and artifact upload all pass on one exact SHA.
- Legacy PR #1 is already closed/unmerged. Its 17 commits are not in current main ancestry, but its touched AliDDNS/CA/HMAC paths have since evolved on main with session-helper support, bounded HMAC I/O, transactional CA-store publication and expanded source contracts/regression workflows. Do not overwrite current main with old patches; finish any remaining semantic parity spot-check read-only.

## Active task

1. Update `trunk/user/scripts/tests/autostart_optional_start_status.sh` for the PID 1 `notify_protected_listener` interface. This atomic change adds a queue stub, asserts AdGuardHome/SmartDNS/ABSENT Shadowsocks queue behavior, rejects direct protected-listener launches, checks nonzero notification diagnostics, and preserves independent DDNSTO/FRP startup and NVRAM fail-closed behavior.
2. Verify this commit's exact-head Process inventory/lifecycle and Firewall Startup Actions. If Process fails again, inspect the first failed step/log; do not weaken the authorization contract.
3. Recheck XY-C1 on this commit; inspect Build, TRX and artifact-upload steps on the same SHA before any L3 claim.
4. Once this regression is green, continue the roadmap's P1 service-lifecycle/rollback review and inspect other delayed boot launchers without reopening the completed six-listener dispatch change.

## Verification boundary

- Parent source SHA `2a5bfb04f9595567a542d1e4e5ddbda0d62f5f66`: Firewall Startup #53068761808 PASS; Process inventory/lifecycle #53068761971 FAIL at stale fixture step 87; XY-C1 #53068761827 IN_PROGRESS (job 164331070496).
- Documentation-only parent checkpoint `2d21ea4712befd3cb0d59985574a02466d767420`: AI handoff documentation workflow #53069163528 PASS.
- This commit's exact-head Actions remain PENDING until fetched. Local shell syntax and test execution are NOT RUN because no local checkout/runtime is available.
- No local C compile, MIPS firmware/TRX/artifact validation or physical-router L4 test is claimed.

## Exact first action for the next GPT

1. Fetch live main and exact-head push runs for this commit. Inspect Process inventory/lifecycle first; confirm step 87 executes and passes, or repair its first causal failure.
2. Check exact-head XY-C1 and follow the firmware job through Build, TRX and artifact upload; retain the L3 boundary unless all stages pass.
3. Continue the roadmap's next P1 service-lifecycle/rollback item and inspect other delayed launch paths without repeating the completed listener authorization audit.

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
