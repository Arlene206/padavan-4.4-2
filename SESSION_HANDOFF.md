# Cross-session developer handoff

# Cross-session execution mandate

Continue the same authorized maintainer work from live GitHub state; do not ask the user to repeat repository rules or select a task already specified here. Work and validate only on `main`. Each coherent multi-file change must land as one atomic main commit built from all blobs and one tree, then be published with a non-forced expected-SHA update. Do not create development branches or PRs, and never modify the preserved backup branch.

Before context exhaustion, complete the active safe slice, inspect exact-head `push` Actions, record truthful test/build boundaries, and leave this file with one precise first action. A pending independent workflow does not stop other engineering work; a failed exact-head workflow must be triaged before its slice is called validated.

## Current repository state

- Parent main: `009faa367313d60dcf6c24cc85b05d38781bc4b1`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- The prior LAN DHCP default-route renewal fix on `009faa367313d60dcf6c24cc85b05d38781bc4b1` has its WAN DHCP callback source and compiled regression job PASS; exact production firmware validation is being run on the same source SHA because `net_lan.c` changed.
- The bounded Network/Router-state P1 review found an AP static-startup generation gap: `start_lan()` snapshots LAN address/mask/domain/protocol together, but then `lan_up_manual()` independently snapshots gateway/DNS before route/resolver side effects. A concurrent configuration commit could combine the interface tuple from one generation with default-route/resolver values from another.
- This commit extends the AP startup transaction to seven fields (IP, mask, domain, protocol, gateway, DNS1 and DNS2) and passes resolver values to a snapshot-consuming helper. The public two-argument `lan_up_manual()` wrapper remains available. A GNU89 NVRAM snapshot regression injects failures at all seven tuple positions, and the source checker asserts the combined read and no second snapshot.
- Exact-head Actions for this commit are required to validate the new source/test tree; no firmware/router runtime result is presumed.

## Active task

1. Inspect this commit's exact-head WAN DHCP callback, AI handoff docs and XY-C1 Actions. Confirm the seven-field C regression and source checker pass. XY-C1 must detect `net_lan.c` as a firmware input and Build XY-C1, Verify TRX output and artifact upload must all PASS on this exact SHA before recording L3.
2. Continue the bounded Network/Router-state P1 review for other startup decisions whose values are sampled in separate transactions. Avoid repeating completed LAN DHCP route, WAN protocol and bridge mode snapshot work.
3. Physical-router L4 remains NOT VERIFIED.

## Verification boundary

- Parent `009faa367313d60dcf6c24cc85b05d38781bc4b1` had the LAN DHCP default-route unchanged-RENEW repair committed; its WAN DHCP callback regression/source job passed. Build XY-C1 and DBDC firmware jobs were in progress at the previous poll.
- This commit changes AP-mode LAN startup and its static resolver handoff, adds a seven-field GNU89 snapshot test and strengthens the existing source checker. No local compiler or test runner was available.
- Exact-head Actions must validate the new source/test tree. No Build/TRX/artifact or physical-router L4 outcome is claimed until their exact SHA jobs complete.
- The full completed-work archive below is retained. Exactly one current `## Exact first action for the next GPT` section appears at the end.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session must inspect live main, the frozen backup, exact-head Actions and the current first action. Record only facts that changed. If the handoff remains accurate, leave it untouched and do not create a no-op commit.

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

## Exact first action for the next GPT

1. Fetch live `main` and inspect this commit's exact-head WAN DHCP callback, AI handoff docs and XY-C1 Actions. Ensure the seven-field NVRAM regression and source contract pass.
2. Verify XY-C1 detects the modified `net_lan.c`, then Build XY-C1, TRX verification and artifact upload must all PASS on this exact SHA before claiming L3.
3. Continue the P1 Network/Router-state startup-generation review for another concrete split-snapshot decision, preserving backup `72f4f157a084f8184b9597ca5bf334b8080e5807` and publishing each logical change as one complete tree/commit with expected-SHA non-forced main update.
