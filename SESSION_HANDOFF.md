# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical slice uses one atomic main commit, tests before commit and exact-SHA push Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state

- Live `main`: `951e83270145213a521146c0edb4fafd4aa95fb6`. Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified unchanged. Main-only development; PR #1 closed/unmerged.
- The wireless restart generation-snapshot implementation is in production `net_wifi.c`: both band selectors and AP/router mode are captured before shutdown; AP/WDS/AP-client primary/peer sequences use snapshot-aware starts; failed-stop restoration uses a checked snapshot.
- The latest exact Wireless radio-state policy binary passed, but its broad inline source checker failed because a peer-authenticator ordering assertion searched un-compacted strings inside a whitespace-compacted restart body. The restart-marker workflow failed because its pre-start marker-order assertion still searched old AP wrappers. HTTPD Authentication passed on the same SHA. This commit fixes those two source-checker contracts only; production C and policy tests are unchanged.
- A further potential selector-generation edge remains to inspect: `wireless_apcli_start_snapshot_status()` opens a second transaction for SSID/WISP/STA-auto after a top-level restart has passed only the saved band mode selector. Check whether those APCLI-specific selectors can still be mixed across NVRAM generations, and if so carry the entire APCLI configuration decision in the original restart snapshot.

## Active task

Validate this checker-only correction on its exact SHA. Recheck Wireless radio state and restart-marker first; confirm all inline ordering checks and marker failure regression complete. Then inspect XY-C1 Build, TRX verification, artifact upload and DBDC cross-build evidence for the `net_wifi.c` production change. After those pass, address the remaining APCLI selector-generation coherence question with focused tests/source contracts if reproducible.

## Verification boundary

- Parent `951e83270145213a521146c0edb4fafd4aa95fb6`: Wireless radio state #53082552998 FAILED at inline `<stdin>:1804` because `body` was compacted but peer-auth start/failure/cleanup/return search strings retained whitespace. The snapshot policy binary and source ordering checks before that point had passed.
- Parent restart marker #53082552909 FAILED at inline `<stdin>:59` because the marker checker expected old `start_wifi_ap_{wl|rt}(radio_on)` calls; production restart path now uses `*_with_mode_snapshot_and_cleanup_status()`. This commit updates the expected exact start call.
- Parent HTTPD Authentication #53082552912 PASS. Workflow file size guard #53082553198 PASS. AI handoff #53082553136, 802.1x safety #53082552983, MiniUPnP select #53082553016, SSDP #53082552996, NFQUEUE framing #53082553079, network/lease #53082553023, options #53082552957 and UDP framing #53082552916 all PASS.
- Parent XY-C1 Firmware Validation #53082552886 was IN_PROGRESS at last query. Current production source change first landed in `1ec859dec28d31e7fd711c8ed1fdea201948114f`; exact DBDC runs from 1ec/2cd must be inspected. The current checker-only main SHA should also receive XY-C1 Build/TRX/artifact success before claiming L3 for the current tree.
- No local checkout is available; local GNU89/ASan/UBSan/Python execution is NOT RUN. Exact GitHub Actions are the executable evidence. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, frozen backup and push Actions for THIS COMMIT. Inspect Wireless radio state and restart-marker first; validate the compacted peer-auth ordering markers and snapshot-aware AP startup marker. Then inspect XY-C1 Build/TRX/artifact and DBDC board cross-build results. Next, resolve whether APCLI mode/SSID/WISP/STA-auto/AP-mode are all from one NVRAM transaction in restart paths; add regression coverage and production source changes only if the generation split is confirmed. Continue independent work while Actions are pending.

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
