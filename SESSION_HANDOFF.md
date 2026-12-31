# Cross-session developer handoff

# Cross-session execution mandate

Continue the same authorized maintainer work from live GitHub state; do not ask the user to repeat repository rules or select a task already specified here. Work and validate only on `main`. Each coherent multi-file change must land as one atomic main commit built from all blobs and one tree, then published with a non-forced expected-SHA update. Do not create development branches or PRs, and never modify the preserved backup branch.

Before context exhaustion, complete the active safe slice, inspect exact-head `push` Actions, record truthful test/build boundaries, and leave this file with one precise first action. A pending independent workflow does not stop other engineering work; a failed exact-head workflow must be triaged before its slice is called validated.

## Current repository state

- Live parent main: `3d2c1e31170784338f1427dffc32b7927fce016c`. The preceding source commit `fix(wan): preserve legacy address snapshots during route cleanup` restores supported legacy `inet_aton()`-style values only for cleanup/rollback paths; new DHCP leases and newly configured IPv4 endpoints continue to use strict canonical validation.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve it unchanged. PR #1 remains closed and unmerged.
- On parent SHA `cf4de355631efc4221954b99e7cbecc4cb39fa70`, WAN route #53046906092, WAN DHCP callback #53046906332 and HTTPD security #53046906167 failed only at stale Python source assertions. Their preceding compiled policy/regression steps passed. This checker-only commit updates the three assertions to match the combined static MAN host tuple and DHCP lease host/netmask validators.
- The latest source commit `3d2c1e31170784338f1427dffc32b7927fce016c` had 31 exact-head push workflows queued/in progress when observed, including WAN route #53047276926, WAN DHCP callback #53047276911, HTTPD security #53047277034 and XY-C1 #53047276874. These statuses must not be represented as PASS.
- This commit changes only the three workflow contracts, this handoff and the development log; it does not modify production firmware code. The exact-head Actions triggered by this commit are the validation authority for these checker/doc changes.

## Active task

1. Inspect the exact-head `push` Actions for this checker/doc commit. Confirm `head_sha` and event for WAN route, WAN DHCP callback, HTTPD security and AI handoff docs. Diagnose any first failing assertion or actual test failure; do not treat parent-SHA results as this commit's result.
2. Inspect XY-C1 run #53047276874 for source SHA `3d2c1e31170784338f1427dffc32b7927fce016c`. L3 is established only when Build XY-C1, Verify TRX output and artifact upload all PASS on that same source SHA. If it fails, diagnose the build/artifact failure. The checker/doc-only descendant does not change the product source tree.
3. After the CI repair slice is closed, continue the bounded LAN DHCPv4/Multi-WAN callback integration review. Avoid repeating completed static LAN/MAN/WAN host-tuple checks, MAN MTU snapshot, bridge-VLAN, DHCPv6 IA publication and multicast snapshot work. Implement only a concrete defect with a regression.

## Verification boundary

- The checker parent `cf4de355631efc4221954b99e7cbecc4cb39fa70` had 3 exact push workflow failures: the assertions named above. WAN DHCP's compiled interface-name, LAN DHCP deconfig, WAN startup snapshot and earlier callback policy regressions passed before the stale source-contract failure; HTTPD's DHCP lease policy executable passed before its stale assertion. The WAN route job passed all preceding compiled policy tests before the stale MAN tuple assertion.
- Parent main `3d2c1e31170784338f1427dffc32b7927fce016c` adds the legacy-snapshot cleanup/rollback compatibility implementation and GNU89 regression cases. Its exact-head workflow set was queued/in progress at last observation; no L2/L3 claim is made from that status.
- Replacement Actions for this checker/doc commit are pending creation by the push. Exact SHA must be checked before claiming PASS.
- No local checkout, compiler, host test, firmware build, TRX or artifact upload was executed in this session. Physical-router L4 remains NOT VERIFIED.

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

1. Poll XY-C1 #53035982010 (job #164223623919) on production SHA `1c050b7c01299eaf815dd51ef8874e06d59e457f`; inspect Build XY-C1 result/log, then require Verify TRX output and upload-artifact to pass on that same run before marking L3.
2. Continue the open LAN DHCPv4/Multi-WAN integration gap with a focused source-level defect hunt and executable regression; skip already completed MAN/MTU, bridge VLAN, DHCPv6 IA publication and multicast snapshot work.
3. Preserve backup `72f4f157a084f8184b9597ca5bf334b8080e5807`; use atomic tree/commit and expected-SHA non-force update for every change.

## Exact first action for the next GPT

1. Fetch the live `main` ref and confirm this commit is its ancestor/head; then list the exact-head `push` Actions for this commit. Start with WAN route, WAN DHCP callback, HTTPD security and AI handoff docs; inspect any failed job's first failing step and fix it before calling the slice validated.
2. Check XY-C1 run #53047276874 on source SHA `3d2c1e31170784338f1427dffc32b7927fce016c`; require Build XY-C1, TRX verification and artifact upload all PASS before recording firmware L3.
3. Continue the LAN DHCPv4/Multi-WAN integration review only after the CI repair, preserving backup `72f4f157a084f8184b9597ca5bf334b8080e5807` and using an atomic Git tree/commit plus expected-SHA non-force ref update for every change.
