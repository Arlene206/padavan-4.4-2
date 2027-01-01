# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Each session resumes the same development effort rather than starting a new audit. Recover once, then execute. Every complete logical change must land as one atomic main commit; for a multi-file change, create all blobs, one Git tree and one commit before advancing main with a non-forced compare-and-swap against the expected SHA. Before context exhaustion, finish and commit the current safe slice, record verified tests and exact-head Actions, and leave the next actionable task. Do not stop at analysis or planning, and do not ask the user what to do next.

## Latest checkpoint — 2026-12-31

## Current repository state

- Live `main` base for this DNSMasq workflow-contract correction: `44492edefcd491baa9a1dd6b3d0715a5553f14f1`. Re-fetch immediately before every ref update.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserved and unchanged.
- AliyunDrive disabled-selector race hardening and malformed snapshot regression are complete. Exact-main AliyunDrive run #53058760437 PASS; AI docs #53058760399 PASS. Exact-main XY-C1 #53058760384 passed host checks but skipped Build/TRX/artifact because that descendant changed no firmware inputs.
- Source commit `a0b7eaaadf854975118b29bbffe2479a29fb5cf4` aligns DNSMasq `wins_enable` parsing with Samba's strict boolean domain. DNSMasq retains the legacy generic integer-truth helper and uses a dedicated selector parser accepting only 0/1. Tests cover 2, -1 and malformed text, transaction closure, zeroed snapshots and output preservation.
- Exact SHA `a0b7eaa` DNSMasq run #53059128333 passed the checked-option NVRAM C regression (including the new WINS tests) and earlier workflow checks, then failed in the later static checker: it still expected resolver locking/publication inside `lan_up_manual()`. The current wrapper validates and snapshots `lan_gateway/lan_dns1/lan_dns2`, then delegates to `lan_up_manual_with_snapshot()`; this workflow correction updates the contract to inspect both functions without weakening the lock/rollback assertions.
- Concurrent source commit `44492edefcd491baa9a1dd6b3d0715a5553f14f1` adds the PPPoE-MWAN eight-key startup snapshot and failure regressions. Its exact PPPoE-MWAN lifecycle run #53059352105 and XY-C1 run #53059352055 were IN_PROGRESS at last poll; do not overwrite/revert that work.
- Process lifecycle inventory #53059128331 PASS on `a0b7eaa`. No firmware L3 or physical-router L4 claim is made for the newer main. No local checkout/compiler execution is available; hardware L4 remains NOT VERIFIED.

## Active task

1. Inspect exact-head DNSMasq lifecycle Actions after this resolver-checker correction. Confirm the WINS policy C test, wrapper/delegate source contract, delegated lock/rollback contract and every remaining job step PASS; inspect the first causal log if it fails.
2. Poll exact-head PPPoE-MWAN #53059352105 and XY-C1 #53059352055 for `44492e`; require the lifecycle tests and Build XY-C1/TRX/artifact to finish before claiming L3.
3. Continue the P1 network/service review from `REFACTOR_ROADMAP.md`, especially remaining multi-key startup decisions and rollback paths; do not repeat the closed AliyunDrive or WINS selector slices.

## Verification boundary

- WINS source/test/checker commit `a0b7eaaadf854975118b29bbffe2479a29fb5cf4`: the dedicated GNU89/ASan/UBSan NVRAM regression passed in DNSMasq run #53059128333; overall workflow failed later at the stale manual-LAN resolver source locator. Exact replacement-SHA DNSMasq validation is pending.
- PPPoE-MWAN `44492e`: lifecycle #53059352105 and XY-C1 #53059352055 were IN_PROGRESS at last poll.
- AliyunDrive exact SHA `07e52b9934210005bb2c774971d781e00586c296`: lifecycle PASS; the XY-C1 workflow passed host validation only and skipped Build/TRX/artifact.
- No local test execution or physical-router L4 claim.

## Exact first action for the next GPT

1. Fetch current `main`, then inspect the exact-head DNSMasq lifecycle run for this workflow correction. Require the wrapper snapshot/delegate contract and delegated helper lock/rollback assertions to pass, followed by a fully green job.
2. Inspect the exact-head PPPoE-MWAN and XY-C1 Actions for `44492e`; no L3 claim unless Build, TRX and artifact upload all pass on the same production SHA.
3. Resume the highest-priority unfinished P1 slice in `REFACTOR_ROADMAP.md` and keep each source/test change atomic.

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
