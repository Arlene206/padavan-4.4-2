# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical task uses one atomic main commit, tests before commit, and exact-SHA Actions after commit. Pending Actions do not block independent work.

## Current repository state — 2027-01-01

- Main was 3af18a1dd21efdf7cce4c4929569903d86bf10c4 immediately before this LAN startup identity fix. Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- WAN checker alignment is complete: exact WAN route #53098496633 PASS on SHA 3af18a1dd21efdf7cce4c4929569903d86bf10c4. AI handoff docs #53098496573 and 802.1x #53098496602 PASS. Recheck other exact 3af workflows rather than relying on an earlier PENDING snapshot.
- Exact XY-C1 #53098496607 on SHA 3af was SUCCESS, but Build XY-C1, TRX verification and artifact upload were all SKIPPED; no artifacts were produced. It is not firmware L3 evidence. Production source `4c51c6ac750b4f7335a1bf43005d61e3f728e44b` has DBDC #53095400263 PASS on both JCG boards, but XY-C1 L3 for 4c51 remains NOT VERIFIED until same-source Build/TRX/artifact pass. Older 72803 pass does not validate 4c51; hardware L4 NOT VERIFIED.
- New product defect addressed in this slice: `start_lan()` applies br0 address/netmask/route mode from one NVRAM transaction, then AP DHCP, AP manual and router paths refresh published metadata from a second transaction. An intervening config write could leave physical br0 on the old tuple while runtime `lan_ipaddr_t`/`lan_netmask_t` describes a new tuple. Startup-aware refresh now compares address/netmask/route mode; mismatch returns EAGAIN, marks `lan_interface_start_status` failed and blocks dependent LAN services. Public non-startup `update_lan_status()` and `lan_up_manual()` wrappers preserve their unpinned compatibility behavior.
- Added pure policy tests for exact match, address/netmask/route-mode mismatch, partial expected tuple, empty runtime tuple and legacy all-NULL behavior. `lan-bridge-init-waits.yml` now runs GNU89/-Werror/ASan/UBSan policy regression and `check_lan_runtime_snapshot.py` for the new files.
- Legacy PR #1 is closed/unmerged; OpenSSL3 EVP_MAC/OSSL_PARAM HMAC work needs target OpenSSL/uClibc and secret-handling verification before any port.

## Active task

1. Verify this commit's exact `lan-bridge-init-waits` and dependent Actions. Diagnose first exact failing step; don't claim C/Python success until that step passes.
2. Continue distinct P1 source-level startup/service lifecycle work after LAN snapshot consistency is validated; one reproducible defect and focused regression per atomic commit.
3. Keep XY-C1 L3 for production source 4c51 marked NOT VERIFIED until an exact-source Build, TRX verification and artifact upload pass; DBDC is already PASS both boards.
4. Review PR #1 only for independently verified target-compatible AliDDNS CA/HMAC changes.

## Verification boundary

- This commit changes `net_lan.c`, `lan_dhcp_callback_policy.h`, its C regression, `check_lan_runtime_snapshot.py`, `lan-bridge-init-waits.yml`, handoff and dev log in one complete Git tree/commit.
- In-memory preflight verifies coherent runtime snapshot → exact expected br0 address/netmask/route comparison → mismatch readiness failure → later runtime-mode/gateway metadata publication. Direct AP-DHCP/router refreshes and AP-manual resolver helper receive the original startup tuple. Local C/Python tests are unavailable without a working checkout/toolchain; exact-head Actions are the execution gate.
- WAN route #53098496633 PASS. DBDC L3 on source 4c51 PASS both boards. XY-C1 L3 for 4c51 and physical hardware L4 remain NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and frozen backup. Inspect exact push Actions for this LAN startup identity regression, especially GNU89/-Werror/ASan/UBSan and `check_lan_runtime_snapshot.py`. Fix the first exact failure, then continue another distinct P1 source defect. XY-C1 #53098496607 was host-only (Build/TRX/artifact skipped); do not call it a firmware build.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, every session MUST inspect live main, the frozen backup branch, exact-head Actions, the firmware/hardware validation boundary and the precise first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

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
