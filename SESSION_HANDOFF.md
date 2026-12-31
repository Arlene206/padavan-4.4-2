# Cross-session developer handoff

# Cross-session execution mandate

Continue the same authorized maintainer work from live GitHub state; do not ask the user to repeat repository rules or select a task already specified here. Work and validate only on `main`. Each coherent multi-file change must land as one atomic main commit built from all blobs and one tree, then be published with a non-forced expected-SHA update. Do not create development branches or PRs, and never modify the preserved backup branch.

Before context exhaustion, complete the active safe slice, inspect exact-head `push` Actions, record truthful test/build boundaries, and leave this file with one precise first action. A pending independent workflow does not stop other engineering work; a failed exact-head workflow must be triaged before its slice is called validated.

## Current repository state

- Parent main before the current checker repair: `957854878b8a1579bf32796b910f88a293c26648`. The immediately preceding source commit `3d2c1e31170784338f1427dffc32b7927fce016c` restores legacy `inet_aton()`-style IPv4 snapshots only for cleanup/rollback; fresh DHCP/configuration inputs remain strictly canonical.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and must remain untouched. PR #1 remains closed and unmerged.
- Exact-head `push` Actions on checker commit `957854878b8a1579bf32796b910f88a293c26648` exposed three stale source-contract failures:
  - WAN route #53047411363 / job #164261290595: `check_wan_firewall_status.py` incorrectly required the strict canonical gateway parser in WAN-down, even though teardown must parse legacy persisted values to remove previously-installed routes. WAN route compiled policy tests passed before this checker step.
  - WAN DHCP callback #53047411243 / job #164261290047: `check_wan_dhcp_retry_intent.py` had two stale MAN teardown assertions for the same legacy cleanup compatibility. The earlier WAN/DHCP, IPv6, LAN callback and PPPoE-MWAN regression steps passed.
  - HTTPD security #53047411339 / job #164261337218: the IPTV callback now uses `dhcp_lease_ipv4_host_is_valid(ip, nm)`, so its two old separate IPv4/netmask assertions failed. The DHCP lease policy executable and preceding LAN DHCP callback contract passed.
- AI handoff docs #53047411334, workflow-size guard #53047411371, MiniUPnP NFQUEUE #53047411281, UDP framing #53047411300, SSDP #53047411296, select-bounds #53047411730, 802.1x #53047411320 and MiniUPnP text-input #53047411325 passed on `957854878b8a1579bf32796b910f88a293c26648`.
- XY-C1 run #53047411343 on `957854878b8a1579bf32796b910f88a293c26648` reached the WAN firewall source-contract step and failed before firmware-input detection/build; Build XY-C1, TRX verification and artifact upload were skipped. Its parent-source run #53047276874 on `3d2c1e31170784338f1427dffc32b7927fce016c` failed at the same obsolete firewall assertion. Firmware L3 is NOT established.
- The current checker repair changes only two Python contracts, one workflow source assertion block, this handoff and the dev log. It does not change production firmware C or claim local tests. Exact-head replacement Actions are required.

## Active task

1. Validate the replacement exact-head Actions after this checker repair. Start with WAN route, WAN DHCP callback, HTTPD security and AI handoff docs; inspect the first failing step of any remaining failure and reconcile only assertions that demonstrably no longer match live behavior.
2. Check the new exact-head XY-C1 workflow. Its product-source parent is `3d2c1e31170784338f1427dffc32b7927fce016c`; require Build XY-C1, TRX verification and artifact upload to all PASS on the same production-input SHA before recording L3. A checker-only descendant with no production-input changes is not firmware validation.
3. After this CI slice is closed, continue the bounded LAN DHCPv4/Multi-WAN callback integration review. Prior source inspection found the AP callback validates host/netmask, mode and DHCP state from coherent snapshots and applies rollback-capable lease/route transactions; no new production defect is confirmed yet. Implement only a concrete defect with a regression.

## Verification boundary

- Exact SHA `957854878b8a1579bf32796b910f88a293c26648`: 3 completed source-checker failures described above; compiled policy regressions before those assertions passed. Several independent workflows passed as listed.
- Parent product-source commit `3d2c1e31170784338f1427dffc32b7927fce016c` has legacy snapshot teardown/rollback compatibility and GNU89 regression additions. Its XY-C1 validation did not reach the firmware build because an unrelated stale source checker stopped the job.
- No local checkout, compiler, host test, firmware build, TRX verification, artifact upload or physical-router test was executed in this session. Hardware L4 remains NOT VERIFIED.
- This handoff repair removes the duplicated obsolete `Exact first action` block. There must be exactly one current first-action section at the end of this file.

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

1. Fetch the live `main` ref and verify the parent/commit chain, then list exact-head `push` Actions for the current commit. Start with WAN route, WAN DHCP callback, HTTPD security and AI handoff docs; diagnose any new failure before treating the slice as validated.
2. Inspect the current XY-C1 run and its `head_sha`. The product-source target remains `3d2c1e31170784338f1427dffc32b7927fce016c`; the previous validation stopped before firmware-input detection/build, so no L3 evidence exists yet.
3. Resume the bounded LAN DHCPv4/Multi-WAN callback review after CI repairs, preserving backup `72f4f157a084f8184b9597ca5bf334b8080e5807` and using complete Git blobs → one tree → one commit → expected-SHA non-forced main update for every logical slice.
