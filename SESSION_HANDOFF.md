# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical task uses one atomic main commit, with tests before commit and exact-SHA Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state — 2027-01-01

- Main was 2ce36091c0d004eb5f527d6873260e424bf5fd5d immediately before this checker-alignment commit. The latest product-source baseline is 4c51c6ac750b4f7335a1bf43005d61e3f728e44b, which extended the coherent static-WAN address snapshot with route mode, protocol, interface identity and optional MAN MTU. Commit 2ce36091c0d004eb5f527d6873260e424bf5fd5d changed checker signatures only. The preserved archive backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; never modify it.
- Exact push Actions on 2ce36091 failed in six workflows: WAN DHCP callback #53095993346 expected a standalone field_count=7; token rather than the actual declaration unsigned int field_count = 7, i;; USB modem identity #53095993264 still searched for the removed get_usb_modem_wan_status() call inside stop_wan_locked(); WAN route status #53095993290 expected the removed independent protocol getter instead of the new snapshot parser; Firewall Startup #53095993294, Process Lifecycle #53095993360 and XY-C1 #53095993339 all expected optional man_mtu at slot 4 after production added route/protocol/interface identity and moved MTU to slot 7. These are checker/source-contract mismatches; these runs have not demonstrated a production-code failure.
- AI handoff docs #53095993267, workflow size guard #53095993298, HTTPD and IPv6 checks passed on 2ce36091. This commit updates those stale assumptions without weakening behavior coverage.
- stop_wan_locked() transactional teardown implementation is in 72803a83e30ef8bda8dfc418b61379c7e1a34586. Exact XY-C1 run #53093319521 is now COMPLETE/PASS: MIPS firmware Build, TRX verification and artifact upload succeeded. Artifact #18383034520 is 13,092,784 bytes (ZIP digest d2b85c16cacd0eb808d003be72ec5077e3b8f8c9a2c98ff7e07e9c6197aec553); the TRX was reported as 13,139,895 bytes. DBDC #53093319725 is COMPLETE/PASS for both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615. These L3 results apply to the 72803 source tree only; they do not validate later production-source changes in d48117d / 4c51c6a. Physical hardware L4 remains NOT VERIFIED.
- Legacy PR #1 is CLOSED/unmerged. Comparing its head ba48e22609e0c81ad757b06756fe91d05f39cbf6 with current main shows 17 commits ahead and 16,750 behind from the common base. Its unmerged diff includes the AliDDNS CA-bootstrap correction and an HMAC helper implemented with OpenSSL 3 EVP_MAC / OSSL_PARAM APIs. Do not blindly port it: verify the repository's target OpenSSL/uClibc toolchain supports those APIs and review secret handling/build integration first. No valid work is intentionally discarded.

## Active task

1. Verify the exact-head push runs triggered by this checker-alignment commit. Triage any remaining first failure using the exact job log; do not assume the checker edits passed until Actions confirms.
2. Check exact-source XY-C1 and DBDC runs for the later production snapshot change at 4c51c6a (and its source parent d48117d). The successful 72803 build above is not a substitute for validating these later changes.
3. After current WAN/USB/firewall/process CI gates are reconciled, resume the roadmap P1 startup-result/service-lifecycle queue. Continue small independent source fixes with GNU89/-Werror/ASan/UBSan regressions and exact-head Actions.
4. Review PR #1's AliDDNS CA/HMAC work for target-toolchain compatibility and port only independently verified, safe improvements directly to main; never develop on or merge the legacy PR branch.

## Verification boundary

- This checker-alignment slice changes three Python source-contract checkers, one workflow's inline source contract, and this handoff/log only. Product C source and compiled regression cases are unchanged.
- In-memory checks against current net_wan.c verified: the base snapshot declaration has seven entries; optional MAN MTU is read/parsed at slot 7; stop_wan_locked() reads modem/protocol/interface identity from the transactional snapshot before parsing and before pausing monitoring. The complete Python checkers and local GNU89/ASan/UBSan suite were not run because no local checkout/test runner is available; exact-head Actions are the execution gate.
- The prior 72803 L3 firmware/DBDC builds passed as recorded above. L3 for 4c51c6a remains NOT VERIFIED pending exact-source run inspection; hardware L4 remains NOT VERIFIED.
- The exact current-main failure set before this commit is recorded above. The post-commit Actions state is pending until fetched by exact SHA.

## Exact first action for the next GPT

Fetch live main and the frozen archive. Then inspect all relevant push Actions for this commit SHA (WAN DHCP callback, USB modem identity, WAN route status, Firewall Startup, Process Lifecycle, XY-C1 firmware validation, and AI handoff docs). Fix the first remaining causal failure before starting unrelated work. Next inspect exact-source firmware/DBDC validation for 4c51c6a, then resume P1 service lifecycle work.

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
