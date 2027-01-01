# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical slice uses one atomic main commit, tests before commit and exact-SHA push Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state

- Live `main`: `9dec1f62371207899257160e08617b4b8a9ccf3f`. Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified unchanged. Main-only development; PR #1 is closed/unmerged.
- VPN startup and reapply now obtain the final `vpns_enable` / conditional `vpns_type` pair from one NVRAM transaction. The transaction close result is checked before outputs are published and before listener startup. The hostname-token test function declaration was restored; lifecycle and firewall source contracts now assert the shared snapshot helper and distinct raw-source versus compacted-body listener spellings.
- Production-source comparison: `9dec1f62371207899257160e08617b4b8a9ccf3f` is four commits ahead of VPN production-input SHA `64320aad1cf9fd8f40ae116a1d026e423154c53b`. The only changed files in that range are VPN regression/checker and handoff/log files; no production C/header/build input changed after `64320`.

## Active task

Continue P1 network/wireless/router-state generation-consistency review. Reopen only a concrete multi-key startup/restart decision where adjacent NVRAM reads can mix generations or failed reads collapse into absent/disabled state. Start with remaining wireless bridge/AP-client restart consumers and their snapshot handoff; retain current AP/router, WDS and APCLI fail-closed guarantees. Do not repeat already-validated LAN runtime, WAN startup, or VPN snapshot audits without new evidence.

## Verification boundary

- Exact production SHA `64320aad1cf9fd8f40ae116a1d026e423154c53b`: XY-C1 Firmware Validation #53079960289 COMPLETED SUCCESS. Build XY-C1, TRX output verification, and artifact upload all SUCCESS; artifact `XY-C1-firmware-64320aad1cf9fd8f40ae116a1d026e423154c53b` is present (13,091,565 bytes). Wireless DBDC production cross-build #53079960099, NVRAM transaction audit #53079960108, Process lifecycle inventory #53079960063 and Process inventory/lifecycle fail-closed #53079960260 all PASS on that SHA. WAN DHCP callback #53077748125 PASS on descendant `b4a0f5635301bd18087f3050f86294aed60499fd`, whose network production inputs are unchanged.
- VPN lifecycle: exact run #53079960144 initially FAILED because the hostname-token regression function definition was missing; d06 restored it. VPN server lifecycle #53080547267 PASS on `7b25e8089fba046461745838dfba7e29d8b9900e`; no VPN production source changed after `64320`.
- Firewall Startup: #53079960175 and #53080547281 failed on stale transaction/literal source assertions. The latest main's exact Firewall Startup #53080690434 PASS; raw source `"VPN server"` checks and compacted `"VPNserver"` order checks are distinct.
- Exact main `9dec1f62371207899257160e08617b4b8a9ccf3f` push workflows: Firewall Startup #53080690434, HTTPD #53080690422, MiniUPnP network/lease #53080690482, UDP framing #53080690473, select bounds #53080690480, 802.1x #53080690384, AI handoff #53080690443, SSDP #53080690410, NFQUEUE #53080690429 and options parser #53080690479 all COMPLETED SUCCESS.
- Wireless radio state #53078706137 PASS on `5bb1d7981c1e8120eac172363380a031f5a6ed93`; Process inventory/lifecycle regression #53078304955 PASS on `47552bbc54784db32c2c52ff53e7b603094cdddb`. Those runs include the current wireless and process production-source trees; no corresponding production source changed afterward.
- Local GNU89/ASan/UBSan, local firmware compilation and Python test execution NOT RUN: no local checkout and container DNS/network access is unavailable. GitHub Actions provided the results above. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main` and backup; confirm the above SHAs. Inspect the remaining wireless bridge/AP-client restart call graph in `net_wifi.c`, `wireless_restart_policy.h` and `services.c`; trace every selector consumed across AP/WDS/APCLI startup/restart boundaries. If a reproducible split-generation or error-to-absent defect exists, add a focused policy regression and source checker, patch production source, commit atomically and inspect all exact-SHA Actions. If none exists in that slice, move to the next unchecked network/router-state consumer in `REFACTOR_ROADMAP.md`; do not stop at another plan or document-only pass.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live `main`, frozen backup, exact-head Actions, validation boundary and exact next action. Update this file only when those facts materially change; otherwise leave untouched and create no no-op commit.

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
