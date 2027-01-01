# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Every logical change must be published as one atomic main commit, followed by exact-SHA push Actions validation. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2026-12-31

## Current repository state

- Parent main SHA for the protected-autostart helper-scope correction: `c9cdbcd541c0d7ddd958672956702112470b67ce`. Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- Exact c9cdb Firewall Startup #53068549962 PASS, including the expanded `check_firewall_autostart_gate.py` and all compiled policy/lifecycle regressions.
- Exact c9cdb XY-C1 #53068549858 was still in progress at the cross-build job's checkout/setup phase when last polled. RC notification queue #53068550009, AP-mode consumers #53068550055, Process inventory #53068550084, watchdog and WAN DHCP checks were queued/pending; outcomes must be polled by exact SHA.
- Review caught a follow-up shell placement issue before CI completed: the protected-listener helper had been defined inside the Adbyby-enabled branch. When Adbyby was disabled, later AdGuardHome/Shadowsocks/SmartDNS/AliyunDrive/WireGuard calls could encounter an undefined shell function. Move the helper to unconditional top-level scope before the first optional-service gate and call it directly rather than nesting it in the generic launcher.
- The listener dispatch design itself remains: a strict allowlisted `notify_protected_listener` alias queues the six existing PID-1 restart events; the PID-1 handlers recheck current firewall/AP/WAN policy and retain lifecycle locking. WireGuard also requires the separate boot grant and rechecks remote authorization.

## Active task

1. Confirm the helper definition is top-level and appears before any feature-specific optional-service gate; confirm all six launch calls are direct top-level helper calls.
2. Inspect exact-SHA Firewall Startup, XY-C1 and RC notification queue results. If XY-C1 passes, follow Build, TRX and artifact upload on the same SHA.
3. Poll all other queued exact c9cdb workflows and triage first causal failures.
4. Continue delayed startup audit after this scope correction is green.

## Verification boundary

- Exact c9cdb Firewall Startup #53068549962 PASS. Its source/static authorization check and all firewall policy/lifecycle test binaries passed.
- Exact c9cdb XY-C1 #53068549858 was still in progress at last inspection; no firmware/TRX/artifact success claimed.
- Exact c9cdb RC notification queue #53068550009, AP-mode consumers #53068550055, Process inventory #53068550084, watchdog and WAN DHCP jobs were queued/pending at last poll.
- No local shell execution, local C compile, target firmware/TRX/artifact or physical-router L4 test claimed.

## Exact first action for the next GPT

1. Fetch the live main SHA, frozen backup and exact-head Actions. Inspect the helper-scope correction's Firewall Startup, XY-C1 and RC notification queue jobs first.
2. Check that the helper is defined at unconditional top level, all six calls are standalone, and all CI steps pass on one SHA.
3. Complete XY-C1 build/TRX/artifact validation before an L3 claim; then continue reviewing other delayed service paths.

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
