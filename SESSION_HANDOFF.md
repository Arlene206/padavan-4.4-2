# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical task uses one atomic main commit, tests before commit, and exact-SHA Actions after commit. Pending Actions do not block independent work.

## Current repository state — 2027-01-01

- Main was c35d96b06c845b56184850977a9316d3f2bf526c immediately before this checker correction. Frozen archive backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; never modify it.
- Exact push CI for c35d96b06c845b56184850977a9316d3f2bf526c: WAN route #53097615366 FAIL at scripts/check_apcli_wait_status.py line 64 because the checker still searched for launch_wanx()'s old one-line signature without the startup-snapshot argument. The production signature is multiline and now ends its first declaration line with `use_zcip,`. AI handoff docs #53097615360 PASS; HTTPD #53097615353 PASS; 802.1x #53097615363 PASS; MiniUPnP select #53097615347, options #53097615411, UDP framing #53097615300, text input #53097615407, NFQUEUE #53097615315, M-SEARCH #53097615392 all PASS.
- This correction changes the AP-client checker anchor to the stable multiline first-line prefix. AP-client policy tests, helper semantics and launch-order assertions remain unchanged.
- Exact XY-C1 run #53097380623 on checker-only SHA 6fba3b762e265a4f6720709c6ed7e0003822a579 completed host validation successfully, but Build XY-C1, TRX verification and artifact upload were all SKIPPED. Thus XY-C1 L3 for product source 4c51c6ac750b4f7335a1bf43005d61e3f728e44b remains NOT VERIFIED. DBDC #53095400263 on 4c51 passed both JCG boards. Older source 72803 had XY-C1 Build/TRX/artifact PASS, but does not cover 4c51.
- c35 was a checker-only commit; its XY-C1 workflow did not trigger because its changed paths did not intersect the workflow's firmware-source paths. The next actual product C change in a watched path must obtain Build → TRX → artifact on the exact source SHA.
- Legacy PR #1 remains closed/unmerged, 17 commits ahead / 16,750 behind common base. Its OpenSSL 3 EVP_MAC/OSSL_PARAM HMAC code needs target OpenSSL/uClibc and secret-handling review before any port.

## Active task

1. Verify exact-SHA WAN route Actions for this AP-client checker correction. If another stale source locator fails, inspect its first exact log and update the locator without weakening source assertions.
2. Secure a real XY-C1 firmware Build/TRX/artifact result for product source 4c51c6a or a later product-source commit; do not count host-only checker success.
3. Resume REFACTOR_ROADMAP P1 PID1 startup-result and service lifecycle/rollback work. Find reproducible source defects and add focused GNU89/-Werror/ASan/UBSan regression tests before each atomic commit.
4. Review legacy PR #1 CA/HMAC only for independently verified, target-compatible improvements.

## Verification boundary

- This commit changes scripts/check_apcli_wait_status.py plus SESSION_HANDOFF.md and dev_log.md only. Product C and compiled regressions are unchanged.
- In-memory preflight confirmed the corrected stable function prefix exists in current net_wan.c and the stale one-line signature is removed. Full Python checker execution and local GNU89/ASan/UBSan were NOT RUN because there is no local checkout/test runner.
- Exact c35 WAN route failed only at the stale signature locator. The other listed exact c35 Action conclusions above are PASS.
- DBDC L3 on source 4c51 is PASS for both JCG boards. XY-C1 L3 for 4c51 is NOT VERIFIED; the later 6fba run was host-only with firmware build and TRX skipped. Hardware L4 is NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and frozen archive. Inspect exact push Actions for this AP-client checker correction; check WAN route first, then other triggered workflows. Once the route checker passes, continue P1 source audit. Do not claim XY-C1 L3 unless a single exact production SHA has Build, TRX verification and artifact upload all successful.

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
