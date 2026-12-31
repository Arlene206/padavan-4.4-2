# Cross-session developer handoff

# Cross-session execution mandate

Continue the same authorized maintainer work from live GitHub state; do not ask the user to repeat repository rules or select a task already specified here. Work and validate only on `main`. Each coherent multi-file change must land as one atomic main commit built from all blobs and one tree, then published with a non-forced expected-SHA update. Do not create development branches or PRs, and never modify the preserved backup branch.

Before context exhaustion, complete the active safe slice, inspect exact-head `push` Actions, record truthful test/build boundaries, and leave this file with one precise first action. A pending independent workflow does not stop other engineering work; a failed exact-head workflow must be triaged before its slice is called validated.

## Current repository state

- Main before this checker-only repair: `2689b22bc813a3798d475edde2b5b8883cf8a0a0` (tree `19cf10c4588a74f610ec670f864aa733e246548d`). Production snapshot change is `1c050b7c01299eaf815dd51ef8874e06d59e457f`; the newer `2689b22bc813a3798d475edde2b5b8883cf8a0a0` only updated checker/docs/roadmap.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched. PR #1 remains closed and unmerged.
- The old MAN five-field snapshot L3 evidence on `f89e3be5c77949d4a8874c82a5980168a93c2a0b` does not validate the new multicast production source. Physical-router L4 remains NOT VERIFIED.

## Active task

1. Fix the second stale assertion in `check_network_sysctl_status.py`: the exact replacement Action revealed it still requires `force_igmp` at `fields[0]` and `force_mld` at `fields[1]`, although `wan0_ifname` now occupies index 0. The correct selector indexes are 1 and 2; the earlier assertions already validate all three field names and destinations.
2. Commit this checker-only correction atomically with updated handoff/log, then verify WAN route on that exact SHA. Its network sysctl C regression compiled and passed; the Python integration checker still failed at the duplicate obsolete assertion.
3. Poll XY-C1 #53035982010 on production SHA `1c050b7c01299eaf815dd51ef8874e06d59e457f`; require Build, TRX verification and artifact upload all PASS before claiming L3. Continue independent tasks while Actions are pending.

## Verification boundary

- Production fix at `1c050b7c01299eaf815dd51ef8874e06d59e457f` snapshots `wan0_ifname`, `force_igmp`, and conditional `force_mld` within one checked NVRAM transaction, then validates the interface before path construction/sysctl writes.
- WAN route #53035982376 on `1c050b7c01299eaf815dd51ef8874e06d59e457f` passed the network sysctl C regression but failed at a stale checker clause that still required the removed standalone getter. First checker repair commit `2689b22bc813a3798d475edde2b5b8883cf8a0a0` removed that clause, but exact WAN route #53036325076 then failed on another duplicate stale index assertion for `force_igmp`/`force_mld`. The current change only corrects those old indexes; new-SHA verification is pending.
- XY-C1 #53035982010 is running on production source SHA `1c050b7c01299eaf815dd51ef8874e06d59e457f`; at last poll, Build XY-C1 was in progress and TRX/artifact steps were pending. No new-source firmware L3 claim yet.
- No local checkout/compiler/test execution is claimed. Router hardware L4 remains NOT VERIFIED.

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

1. Inspect exact-head WAN route Action after this second checker correction. Require the C regression and `check_network_sysctl_status.py` to pass, then investigate any distinct failure.
2. Poll XY-C1 #53035982010 on production SHA `1c050b7c01299eaf815dd51ef8874e06d59e457f`; only Build + TRX verify + artifact upload PASS establishes firmware L3 for this production change.
3. Continue another bounded source task while independent workflows are pending; do not repeat completed MAN MTU work. Preserve the frozen backup unchanged.