# Cross-session developer handoff

# Cross-session execution mandate

Continue the same authorized maintainer work from live GitHub state; do not ask the user to repeat repository rules or select a task already specified here. Work and validate only on `main`. Each coherent multi-file change must land as one atomic main commit built from all blobs and one tree, then published with a non-forced expected-SHA update. Do not create development branches or PRs, and never modify the preserved backup branch.

Before context exhaustion, complete the active safe slice, inspect exact-head `push` Actions, record truthful test/build boundaries, and leave this file with one precise first action. A pending independent workflow does not stop other engineering work; a failed exact-head workflow must be triaged before its slice is called validated.

## Current repository state

- Current main before the active atomic change: `66f14641e32497ac5d901227710a1ea9dc127b73` (tree `5891361c7b11fa574891b95a8bc8b9e14707e3b1`). It includes the MAN five-field WAN/LAN/MTU snapshot production fix from `f89e3be5c77949d4a8874c82a5980168a93c2a0b`; exact-source WAN DHCP, WAN IPv4, USB modem, firewall, NVRAM transaction, Process inventory/integration and XY-C1 Build/TRX/artifact checks passed. The checker/doc descendant `66f14641e32497ac5d901227710a1ea9dc127b73` has all ten listed push Actions PASS.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve unchanged. PR #1 remains closed and unmerged.
- The former WAN MAN MTU checker task is closed; do not repeat it. Current product WAN baseline has firmware L3 evidence on `f89e3be5c77949d4a8874c82a5980168a93c2a0b`; physical-router L4 remains unverified.

## Active task

1. Close the multicast sysctl generation-mixing gap in `set_igmp_mld_version()`: snapshot `wan0_ifname`, `force_igmp`, and conditional `force_mld` under one checked NVRAM transaction; validate the owned interface after transaction completion and before any sysctl writes.
2. Check exact-head push Actions for the resulting atomic commit. WAN route must compile/run `network_sysctl_policy.c` under GNU89/`-Werror`/ASan/UBSan and pass `check_network_sysctl_status.py`; inspect failures rather than attributing stale assertions to product code.
3. Recheck exact-source XY-C1 Build, TRX verification and artifact upload for the production `net.c` change. Only all three PASS on one exact product SHA establishes firmware L3; router hardware L4 remains open.

## Verification boundary

- The gap was identified on `66f14641e32497ac5d901227710a1ea9dc127b73`: the WAN interface was read through `get_wan_unit_value_copy_status(0, "ifname", ...)` before a separate `rc_wan_nvram_copy_snapshot()` of multicast selectors. Those reads did not share a transaction.
- The current atomic code/checker change groups `wan0_ifname`, `force_igmp`, and optional `force_mld` into one transaction, then validates the interface before policy resolution and sysctl calls. Exact-head Actions have not yet run; the code and source checker are not yet marked validated.
- Exact previous main `66f14641e32497ac5d901227710a1ea9dc127b73`: ten push workflows PASS, including WAN route #53034831947 and AI handoff #53034831920. This is parent evidence only, not evidence for the new commit.
- Exact prior product-source SHA `f89e3be5c77949d4a8874c82a5980168a93c2a0b`: WAN DHCP #53033204389, WAN IPv4 #53033204431, USB modem #53033205018, Firewall Startup #53033204600, NVRAM transaction #53033204350, Process inventory #53033204613, Process lifecycle #53033204409, AI handoff #53033204374 and XY-C1 #53033204689 PASS. XY-C1 included Build, TRX verification and artifact upload on that earlier source SHA only.
- No local checkout/compiler/test execution is claimed. Exact new-SHA Actions and firmware Build/TRX/artifact remain required; physical-router L4 remains NOT VERIFIED.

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

1. Inspect exact-head Actions after this checker correction; verify WAN route passes the new five-field MAN MTU snapshot assertions and inspect any newly exposed failure.
2. Confirm WAN DHCP still compiles and executes wan_nvram_status_policy.c with GNU89/-Werror/ASan/UBSan, including test_transactional_man_ipv4_snapshot_includes_mtu().
3. Recheck XY-C1 #53033204689 on the exact product SHA; claim firmware L3 only if Build, TRX and artifact all PASS. Preserve the frozen backup unchanged.