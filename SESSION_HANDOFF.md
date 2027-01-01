# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Every logical change must be published as one atomic main commit, followed by exact-SHA push Actions validation. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2026-12-31

## Current repository state

- Parent main SHA for this WAN source-checker parser repair: `49b5031fc066d118f90cffed2e29eccf4eecf303`. Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- WAN IPv4 startup uses one checked pre-loop snapshot and the AP-mode policy header has a self-contained relative include. The WAN snapshot checker was updated to match that include in `49b5031`.
- Exact 49b5031 AI handoff #53067002504 PASS. WAN DHCP callback #53067002544 and XY-C1 #53067002493 were in progress at last poll; they are not final results yet.
- Exact 3563450 WAN route #53066908260 failed in `check_wan_dns_read_status.py` at the USB-modem DNS identity assertion. The immediately preceding parser rewrite used `text.find("{")` after the first matching signature and mishandled escaped newline/backslash literals; it could select a forward-declaration successor or count braces in line comments/literals, returning a truncated or incorrect function body. Restored the C-aware extractor that skips prototypes via semicolon detection, ignores comments/quoted literals, and retains parser regression probes for forward declarations and escaped strings.
- Exact 3563450 HTTPD and observed MiniUPnP/802.1x tests passed; its WAN route and AI handoff jobs failed. 3563450 AI handoff #53066908203 failed the missing mandatory-checkpoint sentence, corrected in `49b5031`; exact 49b5031 AI handoff is now PASS.
- The root `dev_log.md` rotation to `part-100.md` was completed in `49b5031`: 100 oldest records preserved verbatim and indexed, with 21 newest/current records remaining in root.
- No local compilation, exact-SHA L3 firmware/TRX/artifact validation, or physical-router L4 result is claimed.

## Active task

1. Validate this parser repair on its exact push SHA, primarily WAN route operation status. Inspect the first causal failure from the exact job log.
2. Poll exact 49b5031 WAN DHCP #53067002544 and XY-C1 #53067002493; do not substitute older-SHA results.
3. Verify XY-C1 build, TRX validation and artifact upload on one exact production SHA before any L3 claim.
4. When current WAN source contracts are green, resume review of delayed services and custom startup scripts that can run after `init_router()` caches AP/router mode.

## Verification boundary

- Exact 3563450 WAN route #53066908260: failed `get_wan_dns_static_status()` source extraction/USB modem DNS mode contract at checker line 176. No production C failure was reported by that assertion.
- Exact 3563450 AI handoff #53066908203: failed the mandatory checkpoint sentence contract. Exact 49b5031 AI handoff #53067002504 PASS.
- Exact 49b5031 WAN DHCP #53067002544 and XY-C1 #53067002493 were still in progress at last poll.
- No local L2 build/test, L3 MIPS firmware/TRX/artifact verification or L4 router test claimed.

## Exact first action for the next GPT

1. Fetch live `main`, frozen backup and exact-head push Actions. Inspect WAN route first, then WAN DHCP and XY-C1; verify the exact same-SHA firmware build/TRX/artifact chain.
2. If a test fails, fix the first causal source/parser assertion without weakening checked modem identity or startup snapshot invariants.
3. Continue the delayed-service/custom startup-script AP/router mode audit after the WAN source checks pass.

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
