# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Each session resumes the same development effort rather than starting a new audit. Recover once, then execute. Every complete logical change must land as one atomic main commit; for a multi-file change, create all blobs, one Git tree and one commit before advancing main with a non-forced compare-and-swap against the expected SHA. Before context exhaustion, finish and commit the current safe slice, record verified tests and exact-head Actions, and leave the next actionable task. Do not stop at analysis or planning, and do not ask the user what to do next.

## Latest checkpoint — 2026-12-31

## Current repository state

- Live `main` base for the current validation-contract correction: `9ff9928264581887d5de820d82edc0ef343714cd`; re-fetch immediately before each ref update.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and must not be modified.
- Exact 9ff DNSMasq lifecycle #53059470452 failed only in the embedded source checker: the helper locator encoded a literal backslash-n, so `net_lan.rindex()` could not find the function definition. This commit anchors on the actual helper signature instead.
- Exact 9ff AI documentation #53059470496 failed because `REFACTOR_ROADMAP.md` was 131185 bytes against the 131072-byte limit. The roadmap matrix/history is compacted while retaining current status, exact evidence references and L4 boundaries.
- Exact source `a0b7eaaadf854975118b29bbffe2479a29fb5cf4` added strict DNSMasq WINS selector parsing (only 0/1) and tests for 2, -1 and malformed values. Its GNU89/ASan/UBSan C regression passed in DNSMasq run #53059128333; that run later failed on the stale resolver checker corrected here.
- PPPoE-MWAN source commit `44492edefcd491baa9a1dd6b3d0715a5553f14f1` replaced eight scalar startup reads with one checked snapshot and regressions for individual key failures plus malformed framing/base64/empty/extra fields. Exact PPPoE lifecycle #53059352105 PASS. Its XY-C1 run #53059352055 passed the shell/policy/test portions, then failed in the stale static checker because it expected scalar `nvram get_checked` calls and omitted the new `base64` preflight dependency; Build/TRX/artifact were skipped. The checker now validates the ordered eight-key snapshot, its decode order and base64 preflight.
- Exact 9ff Workflow File Size Guard #53059470424 PASS. No Build/TRX/artifact result exists for 44492; no firmware L3 or physical-router L4 is claimed. No local checkout/compiler execution is available.

## Active task

1. Inspect replacement-SHA DNSMasq lifecycle and AI handoff documentation Actions. Confirm resolver wrapper/helper source contract passes and roadmap is below 128 KiB.
2. Inspect replacement-SHA PPPoE host/WAN checker and XY-C1 Actions. The snapshot runtime tests already passed on 44492; verify the updated source checker and require Build XY-C1, TRX and artifact upload on the same production source SHA before claiming L3.
3. Continue P1 multi-key WAN/LAN/service startup and rollback review from `REFACTOR_ROADMAP.md`; do not repeat closed AliyunDrive or strict-WINS selector slices.

## Verification boundary

- DNSMasq/WINS exact source `a0b7eaa`: checked-option C regression passed; overall DNSMasq job failed later at stale manual-LAN resolver locator.
- PPPoE-MWAN exact source `44492e`: dedicated lifecycle #53059352105 PASS; XY host regressions passed through the PPPoE/MWAN snapshot cases, then stale source checker failed. Build/TRX/artifact skipped.
- Exact 9ff docs #53059470496 failed at roadmap size; workflow-size guard #53059470424 PASS.
- New validation-contract commit has no result yet. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main`; inspect exact-head DNSMasq and AI docs push runs. Fix any first new failing assertion, not unrelated production code.
2. Inspect exact-head XY-C1 and PPPoE/MWAN runs. Require source checks and lifecycle tests PASS; claim L3 only if Build, TRX verification and artifact upload all pass for the same source SHA.
3. Resume the next distinct P1 consistency defect, with regression, atomic commit and exact-SHA Actions.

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
