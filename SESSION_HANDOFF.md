# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Each session resumes the same development effort rather than starting a new audit. Recover once, then execute. Every complete logical change must land as one atomic main commit; for a multi-file change, create all blobs, one Git tree and one commit before advancing main with a non-forced compare-and-swap against the expected SHA. Before context exhaustion, finish and commit the current safe slice, record verified tests and exact-head Actions, and leave the next actionable task. Do not stop at analysis or planning, and do not ask the user what to do next.

## Latest checkpoint — 2026-12-31

## Current repository state

- Main parent for the current checker repair: `0d4bf34821dbec485efe0b4393d4318f10ce03e9`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- PPP startup generation guard is committed: it compares `wanN_proto` and `wanN_ifname` inside the later PPP option transaction before option reads/session side effects. The corrected regression now expects both identity fields to be read and zero integer option reads on either mismatch.
- WAN DHCP startup captures hostname, vendor class and `dr_enable_x` from one NVRAM transaction using `rc_wan_udhcpc_option_snapshot_read_with()`. The helper preserves legacy empty defaults, clears the full tuple on read/close failure, and the test covers success, each missing key, each read failure and transaction-close failure.
- Exact-head Actions on `0d4bf`: WAN DHCP callback #53061882117 FAILED in the embedded source checker because its expected order placed the vendor-class check before hostname sanitization; the actual launch path sanitizes hostname before testing vendor class. HTTPD Authentication #53061882261 also FAILED and still requires first-cause triage. AI handoff docs #53061882099 PASS; MiniUPnP and 802.1x suites in this push were PASS.
- The previous exact-head WAN route run #53061365481 (commit `65949769c235500ae856fd226d06d4716d616c82`) FAILED in `check_wan_vlan_setup.py` because it still expected the former direct `dr_enable_x` getter in `start_udhcpc_wan()`. Its checker will be updated to assert the current transactional option snapshot while retaining direct error checks for route-add and IPTV paths.
- Earlier exact `659497` XY-C1 Firmware Validation #53061365504 FAILED in a host regression/source-check step; inspect its first cause before any target-build claim. No local checkout/compiler execution. No L3 claim; physical-router L4 remains NOT VERIFIED.

## Active task

1. Verify the exact-head WAN DHCP callback source-contract repair and the WAN route transactional-snapshot checker repair on their new `main` push SHA.
2. Triage HTTPD Authentication #53061882261 at exact `0d4bf` and the earlier XY-C1 host regression #53061365504 at `659497`; fix only demonstrated stale contracts or genuine defects.
3. Inspect any XY-C1 Build/TRX/artifact results on one exact SHA. L3 requires all relevant build, TRX and artifact stages PASS on that same SHA.
4. Resume a distinct P1 WAN/service startup or rollback cross-generation consistency defect after the failed exact-head checks are closed.

## Verification boundary

- PPP WAN route regression #53061350319 on 83a compiled, then failed only because its protocol-mismatch test expected one text read. Commit `65949769c235500ae856fd226d06d4716d616c82` corrected it to two reads/zero integer reads and tightened the checker.
- WAN DHCP option snapshot policy test exists and covers coherent reads, missing values, all three read-failure positions and transaction-close failure. Those are repository test cases; no local execution is claimed.
- Exact `0d4bf` WAN DHCP callback #53061882117 FAILED at a stale source-order assertion; exact `659497` WAN route #53061365481 FAILED at a stale direct-getter assertion. The present commit updates those contracts only; exact new-SHA Actions are the validation gate.
- Exact `0d4bf` AI handoff docs #53061882099 PASS; HTTPD Authentication #53061882261 FAILED and needs triage. Exact `659497` XY-C1 Firmware Validation #53061365504 FAILED in an RC LAN restart regression step; target build/TRX/artifact not demonstrated on that SHA.
- No local test/compiler execution. Firmware L3 and hardware L4 are NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and inspect the exact-head push runs for the current DHCP snapshot checker repair; require WAN DHCP callback and WAN route checks to PASS on that same SHA.
2. Inspect the first causal failures in HTTPD Authentication #53061882261 and XY-C1 host regression #53061365504, then repair any still-relevant contracts/defects on the latest `main`.
3. Do not claim L3 until Build, TRX verification and artifact validation all PASS on one exact SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending, compare the live main SHA, frozen backup, exact-head Actions, validation boundary, active task and first action against this file. Update only if materially stale; do not create a no-op or SHA-synchronization commit.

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
