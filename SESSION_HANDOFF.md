# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Every logical change must be published as one atomic main commit, followed by exact-SHA push Actions validation. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2027-01-01

## Current repository state

- Pre-build-fix main: `089878a410d54d800cbd3d6cdfd56bf9d0057697`. Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- Delayed protected listeners dispatch through PID 1 using `notify_protected_listener`; the helper-scope correction and fixture migration are complete. Do not repeat their audits.
- Commit `df12b7b77ad7e6371b031f839a57176e36c05bb4` corrected the optional-listener fixture. Its Process workflow failed early at step 5 because the SmartDNS static checker still required the old direct-start diagnostic.
- Commit `089878a410d54d800cbd3d6cdfd56bf9d0057697` updated the checker to expect PID 1 SmartDNS notification. Its exact Process inventory/lifecycle run #53069840399 was IN_PROGRESS at last poll; steps 5 and 87 were still pending. Fetch its final result; step 87 has not yet been verified.
- XY-C1 #53068761827 on source SHA `2a5bfb04f9595567a542d1e4e5ddbda0d62f5f66` FAILED at Build step 60. Root cause: `wan_ipv4_startup_snapshot_policy.h` used a source-relative shared include not present in copied `trunk/build/rc`. The shared header is correctly staged at `trunk/stage/include/shared`, and RC already compiles with that staged include directory.
- This commit replaces the bad include with `<ap_mode_read_policy.h>`, adds `-I trunk/user/shared/src` to the host test compile, and strengthens the source checker to guard both include paths. Exact-head XY-C1 build/TRX/artifact checks remain pending.
- Legacy PR #1 is closed/unmerged. Do not overwrite the evolved main code with its older patches.

## Active tasks

1. Poll exact-head Process workflow #53069840399 (parent `089878a410d54d800cbd3d6cdfd56bf9d0057697`): confirm SmartDNS checker step 5 passes and step 87 executes/passes; repair any first failure without weakening policy.
2. Verify this commit's exact-head Process and XY-C1 workflows. For XY-C1, require Build, TRX and artifact upload to succeed on one exact SHA before recording L3.
3. Continue the roadmap P1 service-lifecycle/rollback review after resolving exact-head failures; do not revisit the completed listener dispatch work.

## Verification boundary

- Exact parent `089878a410d54d800cbd3d6cdfd56bf9d0057697`: Process inventory/lifecycle #53069840399 IN_PROGRESS at last poll (steps 5 and 87 pending).
- Earlier XY-C1 #53068761827 on `2a5bfb04`: FAILED at Build XY-C1 due to the include-path defect; TRX and artifact upload skipped.
- This fix's exact-head Actions are PENDING. Local host test/C compile and MIPS build were NOT RUN here. No TRX/artifact/L3 or physical-router/L4 success claimed.

## Exact first action for the next GPT

1. Fetch exact-head Actions for the staged-header fix commit. Inspect XY-C1 Build, then TRX and artifact steps; inspect Process lifecycle as well.
2. Fetch parent #53069840399's result and verify step 5 and optional-start step 87.
3. Once green, continue the next P1 service-lifecycle/rollback task from the roadmap.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, reconcile live main, frozen backup, exact-head Actions, verification limits, active task and first next action. Only update if materially stale; never create a no-op SHA synchronization commit.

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
