# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical slice uses one atomic main commit, tests before commit and exact-SHA push Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state

- Live main before this handoff refresh: de4f111d972e44c03b3071b6e1ada824e7f26744. This handoff/log refresh will be one atomic child commit. Frozen archive branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; do not modify it.
- Wireless restart now captures both band mode selectors, AP/router mode, scheduled radio targets and the APCLI SSID/WISP/STA-auto selectors from one checked NVRAM transaction before interfaces are stopped. Primary and DBDC peer AP/WDS/APCLI startup consume the captured values; stop-failure restoration takes a fresh complete snapshot and fails closed if it cannot be read. APCLI generation coherence is in d1bdff146e4fed145071bbca4061e04ad849ddb4; scheduled radio target capture is in 11891a9598396e496bd30b7ade246ca0a44e0ea8.
- Production source verification: exact SHA 11891a9598396e496bd30b7ade246ca0a44e0ea8 passed XY-C1 Build + TRX verification + artifact upload (run #53086714796; artifact #18381026693, 13,092,316 bytes) and both DBDC JCG-836PRO/MT7615 and JCG-Q10Pro/MT7915 cross-build + RC/TRX + artifact jobs (run #53086715121). Compare 11891a9..de4f111 confirms the later nine commits changed only workflow/checker/handoff/log files; net_wifi.c, restart policy and wireless restart tests are unchanged.
- Exact push Actions for live main de4f111d972e44c03b3071b6e1ada824e7f26744: Wireless radio state #53088308859 PASS; HTTPD Authentication #53088308878 PASS; 802.1X safety #53088308881 PASS; MiniUPnP options #53088308825 PASS; network/lease #53088308860 PASS; UDP framing #53088308874 PASS; SSDP header bounds #53088308861 PASS; select bounds #53088308819 PASS; NFQUEUE framing #53088308903 PASS. AI handoff #53088308869 FAILED only because this file lacked the validator-required exact checkpoint sentence/heading; no source or test failure was reported.
- Local checkout/host test execution is unavailable in this session; do not claim local tests. Firmware L3 is verified for the production-input SHA 11891a9598396e496bd30b7ade246ca0a44e0ea8; physical-router L4 remains NOT VERIFIED.

## Active task

1. Restore the handoff validator's mandatory end-of-session accuracy checkpoint language and the required Verification boundary section in this atomic documentation correction.
2. Check exact-head AI handoff Actions on the resulting SHA. If PASS, follow the roadmap's next P1 slice: continue RC/PID 1 startup-result propagation and implement only a newly reproducible caller-backed defect; do not reopen the now-verified wireless selector snapshot slice without new evidence.
3. For any later production changes to net_wifi.c, wireless restart policy/tests, or target build inputs, obtain fresh exact-SHA XY-C1 Build/TRX/artifact and both DBDC board build/RC/TRX/artifact validation.

## Verification boundary

- Wireless radio state #53088308859 and HTTPD Authentication #53088308878 passed on exact main SHA de4f111d972e44c03b3071b6e1ada824e7f26744; the escaped-newline function locator failure is fixed. The AI handoff check #53088308869 failed only on the required checkpoint wording, which this commit restores.
- XY-C1 L3 and both DBDC board validations apply to exact production source SHA 11891a9598396e496bd30b7ade246ca0a44e0ea8. Later compare range through de4f111 changed no production wireless source or policy test files. No L4 hardware test is claimed.
- Local host/GNU89/ASan/UBSan execution was NOT RUN in this session because no local checkout is available. Exact GitHub Actions above are the executable evidence.

## Exact first action for the next GPT

Fetch live main, immutable backup and exact-head push Actions for the handoff-refresh commit. Confirm AI handoff documentation validation passes. Then start the roadmap P1 RC/PID 1 startup-result propagation slice by tracing a concrete caller path and finding a reproducible missed status/rollback propagation defect; test and commit the first minimal fix atomically.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, every session MUST inspect live main, the frozen backup branch, exact-head Actions, the firmware/hardware validation boundary and the precise first action before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.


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
