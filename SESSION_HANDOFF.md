# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Every logical change must be published as one atomic main commit, followed by exact-SHA push Actions validation. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2027-01-01

## Current repository state

- Pre-wireless-checker-fix main `d02976cf453d0e4c401a118d33ac3a8823b1e3a9`; frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched.
- PID 1 delayed protected-listener dispatch, Shadowsocks/SmartDNS checkers and optional-listener shell regression are aligned; step 87 passed on prior exact-head runs.
- The WAN AP-mode staged header include fix `7d0a143c` and guest AP radio/mode transactional snapshot fix `be34b165` are present on main.
- Process workflow inline checker for LAN field indexing was corrected in `d02976cf453d0e4c401a118d33ac3a8823b1e3a9`: `start_lan()` indexes 2/3/4 are `wan_route_x`, `lan_domain`, and `lan_proto_x`. Earlier a610/be34 runs failed at step 134 only due the stale indices.
- Be34 Wireless radio state run `#53070855666` failed at step 4 because its static checker still demanded separate scalar mode reads in guest control functions. Production code now uses an atomic band-aware NVRAM snapshot; AP startup still uses scalar checked reads. This commit updates the workflow contract to distinguish those call paths and require guest snapshot regressions.
- At last inspection, Be34 XY-C1 `#53070855778` was IN_PROGRESS at Build step 60; TRX and artifact upload pending. Be34 Process lifecycle `#53070855647` failed at the stale LAN field contract, now fixed on d029. Exact descendant CI evidence must be checked after this commit.
- Legacy PR #1 is closed/unmerged; do not transplant historical patches over current main.

## Active tasks

1. Verify this wireless checker correction's exact-head Wireless radio state and Process inventory/lifecycle runs.
2. Verify the d029 Process workflow passes the corrected LAN field contract.
3. Continue the exact-head XY-C1 job through Build, TRX and artifact upload; keep the L3 boundary unless all succeed on the same SHA.
4. Continue P1 service-lifecycle and wireless consistency work with new caller-backed defects only.

## Verification boundary

- Be34 Wireless radio state `#53070855666`: FAILED at step 4 solely because the test expected old separate guest mode reads; fixed in this commit.
- Be34 Process lifecycle `#53070855647`: FAILED at LAN field-index assertion, corrected on d029.
- d029 exact Process and XY-C1 runs must be polled. No local compile/test is claimed; no L3/TRX/artifact or physical-router/L4 success is claimed.

## Exact first action for the next GPT

1. Fetch the exact-head Wireless radio state and Process workflow results after this checker fix; inspect their first failure if any.
2. Confirm d029 Process passes step 134.
3. Check exact-descendant XY-C1 Build/TRX/artifact stages on one SHA.
4. Continue a distinct P1 source defect from the roadmap.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, reconcile live main, frozen backup, exact-head Actions, validation boundary, active task and first next action. Only update if materially stale; never create a no-op SHA synchronization commit.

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
