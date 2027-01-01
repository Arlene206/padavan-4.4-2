# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Every logical change must be published as one atomic main commit, followed by exact-SHA push Actions validation. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2026-12-31

## Current repository state

- Parent main SHA for this checker and handoff repair: `35634509b41f3017a35085be1dfc9c316ddced4a`. Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- WAN startup uses one checked function-scope snapshot, captured before the unit loop and before WAN side effects. The shared AP-mode policy include is relative to `wan_ipv4_startup_snapshot_policy.h`.
- Exact 0030190 WAN DHCP callback #53066604808 passed the GNU89 snapshot policy executable, then failed `check_wan_ipv4_startup_snapshot.py` because its source contract expected the obsolete direct include `ap_mode_read_policy.h`. This commit updates that assertion to the committed relative include.
- Exact 0030190 AI handoff #53066605037 failed because the handoff lacked the validator's exact sentence `The checkpoint is mandatory; a document edit is conditional.`; this sentence and the `Before context exhaustion` checkpoint rule are included here.
- Exact 0030190 Process inventory #53066604904 and AP/router mode checked-consumer #53066604823 passed. HTTPD #53066604832 and observed MiniUPnP/802.1x regressions also passed.
- Exact 3563450 parent Actions at checkpoint: WAN route #53066908260 and AI handoff #53066908203 were in progress; HTTPD and MiniUPnP runs were also queued/in progress. These are parent evidence, not validation for this successor.
- No local compilation, exact-current-SHA L3 firmware/TRX/artifact validation, or physical-router L4 result is claimed.

## Active task

1. Inspect exact-`push` Actions for this checker/handoff repair SHA: WAN DHCP callback, AI handoff, XY-C1 and any triggered WAN route check.
2. Retrieve the first failing step/log for any failure; the expected WAN snapshot include contract is now aligned with the actual header.
3. Verify XY-C1 build, TRX and artifact stages on one exact production SHA before claiming L3.
4. After these checks pass, continue review of delayed services and arbitrary startup scripts that can run after `init_router()` caches AP/router mode.

## Verification boundary

- Exact 0030190 WAN DHCP #53066604808: host policy binary PASS; source checker failed solely on the stale direct include literal.
- Exact 0030190 AI handoff #53066605037: failed the mandatory end-of-session checkpoint sentence check; corrected here.
- Exact 0030190 Process #53066604904 and AP/router checked-consumer #53066604823 passed. Pending older-SHA XY-C1 #53066604778, Wireless DBDC #53066604792 and NVRAM #53066605075 are not current-SHA verification.
- Exact 3563450 WAN route #53066908260 and AI handoff #53066908203 were still in progress at last poll.
- No local L2 compile/test, L3 target build/TRX/artifact verification or L4 physical-router test claimed.

## Exact first action for the next GPT

1. Fetch live `main`, frozen backup and exact-head push runs for this commit. Inspect WAN DHCP and AI handoff first; then follow XY-C1 through Build, TRX verification and artifact upload on the same SHA.
2. Fix any first causal failure without weakening the one-snapshot-before-side-effects invariant.
3. Continue the delayed boot-service/custom startup-script AP/router mode audit once the current WAN and handoff checks are green.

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
