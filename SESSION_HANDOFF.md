# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical slice uses one atomic main commit, tests before commit and exact-SHA push Actions after commit. Pending Actions do not block independent work. Do not ask the user what to do next.

## Current repository state

- Live `main` parent: `ab2bb7c7523749d41cd0f45d8fd10474e12cb543`; this commit updates the final stale peer AP-start expectation in the wireless restart-marker DBDC rollback checker. The frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged.
- Production wireless restart captures both `wl_mode_x`/`rt_mode_x` and AP/router mode in a checked pre-stop NVRAM transaction, then reuses those selectors for AP/WDS/APCLI primary and DBDC peer starts. Failed-stop restoration also takes a coherent snapshot.
- Exact `ab2bb7c7523749d41cd0f45d8fd10474e12cb543` Wireless radio state #53082811713 PASS; HTTPD Authentication #53082811777 PASS; workflow size guard #53082811761 PASS. The new snapshot policy binary and full restart-order checker therefore passed.
- The same parent Wireless restart marker #53082811781 failed only in its inline DBDC rollback checker at line 340: its peer-AP startup anchor still referred to old non-snapshot wrappers. The first marker-position assertions had already been updated. This commit changes the two remaining peer-start tokens. No production C/test code changed.
- Keep APCLI selector-generation coherence under review: restart passes mode from the first snapshot but `wireless_apcli_start_snapshot_status()` opens another transaction for SSID/WISP/STA-auto and may reread `wan_route_x`. Determine whether this residual split can be closed in the shared start snapshot.

## Active task

Validate the marker checker correction on exact SHA. Confirm Wireless restart marker passes; reconcile XY-C1 Build + TRX + artifact and DBDC JCG-Q10Pro/JCG-836PRO cross-build, RC binary/TRX and artifacts for the `net_wifi.c` change. Then address a confirmed APCLI selector-generation split and continue P1 work.

## Verification boundary

- Parent `ab2bb7c7523749d41cd0f45d8fd10474e12cb543`: Wireless radio state #53082811713 PASS; HTTPD Authentication #53082811777 PASS; workflow-size guard #53082811761 PASS; MiniUPnP options parser #53082811747, network/lease #53082811755, SSDP #53082811773, UDP framing #53082811840, select #53082811888, NFQUEUE #53082811801 and AI handoff #53082811737 PASS.
- Parent Wireless restart marker #53082811781 FAILED at inline `<stdin>:340` in the rollback-order source checker. Earlier marker/error/recovery checks and the marker-failure regression binary passed; the stale `peer_start` string expected old AP wrapper names. This commit updates both DBDC directions to the exact snapshot-aware peer AP calls.
- Parent XY-C1 Firmware Validation #53082811793 was IN_PROGRESS (Build, TRX verify and artifact upload not concluded). DBDC builds from parent 2cd #53082299119 were IN_PROGRESS for JCG-Q10Pro and JCG-836PRO. Inspect these runs; all three gates matter.
- No local checkout; GNU89/ASan/UBSan/Python local tests NOT RUN. Exact GitHub Actions are executable evidence. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, immutable backup and exact push Actions for THIS COMMIT. Inspect Wireless restart marker first; verify the snapshot-aware peer AP anchor and rollback ordering pass. Then inspect XY-C1 Build/TRX/artifact and both DBDC boards' cross-build, RC binary/TRX and artifact status. Next determine whether APCLI startup in restart paths still combines an earlier mode selector with a later SSID/WISP/STA-auto transaction; implement a single-generation selector bundle with policy tests and source-order checks if the split is confirmed, without weakening existing public wrappers or fail-closed rollback.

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
