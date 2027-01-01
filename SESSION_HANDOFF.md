# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Each session resumes the same development effort rather than starting a new audit. Recover once, then execute. Every complete logical change must land as one atomic main commit; for a multi-file change, create all blobs, one Git tree and one commit before advancing main with a non-forced compare-and-swap against the expected SHA. Before context exhaustion, finish and commit the current safe slice, record verified tests and exact-head Actions, and leave the next actionable task. Do not stop at analysis or planning, and do not ask the user what to do next.

## Latest checkpoint — 2026-12-31

## Current repository state

- Re-fetch `main` at the start of every session and immediately before each ref update; its live SHA is authoritative.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- Use complete Git trees for multi-file logical changes and fast-forward-only expected-SHA main updates.


- Repository: `Arlene206/padavan-4.4-2`.
- Main parent before the PPPoE-MWAN snapshot fix: `a0b7eaaadf854975118b29bbffe2479a29fb5cf4`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserved and unchanged.
- Latest verified NVRAM/Aliyun baseline: `c4024957bcfe23c123b7425f11e4e04896ded3bc` raised the checked CLI snapshot limit to 16 fields so the 13-key AliyunDrive startup transaction fits. AliyunDrive lifecycle run #53056648969 passed all steps; XY-C1 run #53056648907 passed Build XY-C1, TRX verification and artifact upload (L3 for that production source baseline).
- Exact-head push Actions on parent `96b720ced0c7ba61c62ace3593560f6df97128da`: Process lifecycle inventory #53056723604, NVRAM profile file durability #53056723496, HTTPD security #53056723270, XY-C1 validation #53056723378, and NVRAM transaction boundary audit #53056723213 all PASS. On that test-only descendant the XY-C1 Build/TRX/artifact steps were skipped; the preceding `c4024957` production build is the L3 evidence. Physical-router L4 remains NOT VERIFIED.
- Current atomic change: disabled AliyunDrive start/restart now revalidate `aliyundrive_enable` via a one-field checked snapshot immediately before stopping. Snapshot read/decode/format errors or a changed selector preserve the existing service. Regression coverage includes a concurrent re-enable and a failed snapshot for both entry points.
- The follow-up regression now also injects empty, invalid-base64 and extra-field one-key replies; both disabled start and restart assert that no signal is sent for each malformed reply. This follow-up is test/checker-only; production source is unchanged.
- Exact-main AliyunDrive WebDAV workflow #53058760437 PASS on `07e52b9934210005bb2c774971d781e00586c296`: POSIX syntax, bundled MIPSel CLI under QEMU, lifecycle regression, early private lock and source/RC contracts all succeeded. AI docs #53058760399, Process inventory #53058760387, HTTPD #53058760396, 802.1x #53058760411 and the listed MiniUPnP runs also PASS. XY-C1 #53058760384 completed host validation successfully, but Build XY-C1, TRX verification and artifact upload were SKIPPED because this was a test/documentation-only descendant; L3 remains tied to production SHA `c4024957bcfe23c123b7425f11e4e04896ded3bc`.
- AI handoff documentation Actions on `94bb2e38d66d2994d9d84a53d2e026dd2b983699` passed (run #53058445275). The PPPoE-MWAN lifecycle workflow and AliyunDrive malformed-snapshot follow-up must be checked on their exact head SHAs; no result is presumed.

## Active task

1. Verify exact-head `push` Actions for the PPPoE-MWAN snapshot change and the pending AliyunDrive SHA; repair concrete failures from their first causal step. Require shell syntax, bundled MIPSel QEMU CLI, lifecycle regression and source/RC checker to pass. If any failure occurs, inspect its first causal step and repair on main with a new atomic commit.
2. Once this slice passes, continue the repository-wide user-space stability review from `REFACTOR_ROADMAP.md`; avoid repeating the already completed AliyunDrive startup snapshot audit.
3. Keep main fast-forward-only using `force:false` and `expected_sha`; never modify the frozen backup. No local router test or L4 claim is made.

## Verification boundary

- AliyunDrive concurrent-enable, unreadable-snapshot, empty-output, invalid-base64 and multi-field regressions all passed its exact-head lifecycle job #53058760437 on `07e52b9934210005bb2c774971d781e00586c296`.
- XY-C1 Build/TRX/artifact passed on `c4024957bcfe23c123b7425f11e4e04896ded3bc`; that proves L3 for the NVRAM snapshot-bound change, not hardware behavior. The later `96b720c` test-only SHA had host checks pass while firmware build steps were skipped.
- No local checkout or compiler/test execution is available in this session. Physical router L4 is NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and inspect `push` Actions whose `head_sha` exactly matches it. Check PPPoE-MWAN lifecycle first, then ensure the AliyunDrive follow-up run has completed; confirm the PPPoE-MWAN eight-key transaction/failure/malformed-output regressions pass; the AliyunDrive race and malformed-output regressions already passed on `07e52b9`.
2. If that workflow fails, fetch its first failing step log, fix the specific source/test contract, and publish one atomic main commit. If pending, continue an independent P1 stability item rather than waiting.
3. After the AliyunDrive slice is green, resume the highest-priority unfinished user-space stability item in `REFACTOR_ROADMAP.md`. Keep L3/L4 claims tied to the exact source SHA.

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
