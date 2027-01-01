# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Every logical change must be published as one atomic main commit, followed by exact-SHA push Actions validation. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2027-01-01

## Current repository state

- Pre-correction main: `df12b7b77ad7e6371b031f839a57176e36c05bb4`, the PID 1 listener-fixture correction. Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged. Source baseline with the listener dispatch is `2a5bfb04f9595567a542d1e4e5ddbda0d62f5f66`.
- Delayed protected listeners dispatch through PID 1 using `notify_protected_listener`; the unconditional helper-scope correction is complete. Six call sites are standalone; do not repeat that audit.
- Exact source-SHA Firewall Startup #53068761808 PASS. Exact Process lifecycle #53068761971 first failed because the old fixture expected direct AdGuardHome start; the test was corrected in `df12b7b77ad7e6371b031f839a57176e36c05bb4`.
- On `df12b7b77ad7e6371b031f839a57176e36c05bb4`, Process inventory #53069634336 PASS, but Process inventory/lifecycle #53069634308 FAILED at step 5: `scripts/check_smartdns_lifecycle.py:138` still expected obsolete `SmartDNS autostart failed (status=45)`. The SmartDNS lifecycle test itself passed; the new checker commit updates this stale static assertion. Step 87's optional-start shell test was SKIPPED behind the early checker failure and remains unverified.
- XY-C1 #53068761827 on source SHA `2a5bfb04` has now FAILED at Build XY-C1 (step 60); TRX validation and artifact upload were skipped. Cause: `wan_ipv4_startup_snapshot_policy.h` uses `../../shared/src/ap_mode_read_policy.h`, which is not resolvable from the copied build tree. Logs confirm `ap_mode_read_policy.h` is installed in `trunk/stage/include/shared` and the RC compiler has that include directory. Fix include form to `<ap_mode_read_policy.h>`, and add `-I trunk/user/shared/src` to the host regression compile invocation.
- Legacy PR #1 is closed/unmerged. Do not overwrite evolved main files with old PR patches; finish any semantic parity audit read-only if needed.

## Active tasks

1. Correct `scripts/check_smartdns_lifecycle.py` to assert the PID 1 SmartDNS notification path and its new failure diagnostic. This commit also documents the current CI boundary.
2. Fix the independent XY-C1 compile failure by using the staged shared header include and adding the shared source include path to the host regression compile. Update the checker if any source-contract assertion needs to follow the include change.
3. Verify this commit's exact-head Process inventory/lifecycle run; confirm step 5 passes and that step 87 now executes and passes.
4. Trigger and inspect XY-C1 on the compile-fix commit; only claim L3 if Build, TRX and artifact upload all succeed on that same SHA.
5. Continue the roadmap P1 service-lifecycle/rollback review after these failures are corrected.

## Verification boundary

- `df12b7b77ad7e6371b031f839a57176e36c05bb4` Process inventory #53069634336 PASS; Process inventory/lifecycle #53069634308 FAIL at step 5 due stale static checker assertion. The corrected checker commit's exact-head runs are PENDING.
- Source SHA `2a5bfb04`: Firewall Startup #53068761808 PASS; Process lifecycle #53068761971 FAIL at prior fixture contract; XY-C1 #53068761827 FAIL at Build due missing shared-header include path. TRX/artifact steps skipped.
- Local shell syntax/tests and local compile are NOT RUN. No L3 TRX/artifact or physical-router L4 PASS is claimed.

## Exact first action for the next GPT

1. Fetch the corrected checker's exact-head Actions; inspect Process inventory/lifecycle first and verify step 5 and step 87.
2. Correct the staged AP-mode header include and host-test include flags, then check exact-head XY-C1 Build/TRX/artifact results.
3. Continue P1 lifecycle/rollback review using current exact source, without redoing the already-completed PID 1 listener dispatch work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, reconcile live main, frozen backup, exact-head Actions, validation boundaries and the first next task. Only update when materially stale; never create a no-op SHA synchronization commit.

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
