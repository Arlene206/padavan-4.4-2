# Cross-session developer handoff

## Latest checkpoint — 2026-12-31

- Repository: `Arlene206/padavan-4.4-2`
- `main` before this documentation commit: `9d0aa2ac9ea01aec9f580412ff75a7d0bbd6541b` (`test(zerotier): parse shell startup function boundaries safely`).
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not move or force-update it.
- Latest code work: WAN startup snapshot now captures IPoE authentication and PPPoE demand time; WAN/DHCP and LAN source-contract checkers were updated; ZeroTier startup profile and Moon endpoint/identity use checked NVRAM snapshots; static-route enable/destination/gateway and `zero_staticnum_x` are now fetched and validated as a four-key per-row snapshot, rejecting row-count generation changes. The route table as a whole is not one transaction because the CLI snapshot operation is bounded.
- Latest source/test commits: `a9cc660936d98c76c831ec7efe0dd424ea8ccc51` (three-selector route-row snapshot) and `9d0aa2ac9ea01aec9f580412ff75a7d0bbd6541b` (`test(zerotier): parse shell startup function boundaries safely`).
- Exact-SHA Actions snapshot for `9d0aa2ac9ea01aec9f580412ff75a7d0bbd6541b`:
- HTTPD Authentication and Security Regression: in_progress (run 53055863119, push)
- ZeroTier lifecycle stability regression: in_progress (run 53055863124, push)
- No local firmware build or router hardware test was run; use Actions for the source/test results and keep device verification explicitly open.

## Current repository state

- Live parent main: `7473f180dcaad6592d3c135d66b8a5b24ca852c3`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- Commit `17ab3126d578e5b777fe6e1a837a7788ae70366b` fixed indentation in `check_manual_lan_resolver_route.py`; Manual LAN Resolver Route #53051144307 and HTTPD security #53051144341 passed. XY-C1 #53051144362 on that SHA was still running at last poll.
- The 7e2230 production source change keeps the AP static-startup 7-field NVRAM snapshot and the public `lan_up_manual()` compatibility wrapper. Exact 7e2230 workflows exposed three additional stale contracts:
  - WAN route #53050842825: route setup was moved from the public wrapper to `lan_up_manual_with_snapshot()`.
  - LAN bridge waits #53050842690: the public wrapper handles input validation and resolver snapshot errors; gateway parse and resolver publication status remain in the snapshot-consuming helper.
  - WAN DHCP callback #53050842745: `start_lan()` now invokes `lan_up_manual_with_snapshot()` with the resolver fields included in its original transaction.
- This commit fixes only those three checker contracts. No product C/test code changes; the seven-field C snapshot regression itself had passed before the WAN DHCP source checker failed.

## Active task

1. Validate exact-head Actions for WAN route, LAN bridge waits and WAN DHCP callback. Also confirm Manual LAN Resolver Route's already-fixed checker remains green.
2. Inspect XY-C1 for production SHA `7e2230b8182cf576916ff443d53834c282d85801`. Require Build XY-C1, Verify TRX output and artifact upload all PASS on that same SHA before recording firmware L3.
3. Continue the bounded Network/Router-state P1 review only after the checker slice is green. Hardware L4 remains NOT VERIFIED.

## Verification boundary

- Parent `7473f180dcaad6592d3c135d66b8a5b24ca852c3`: its latest push actions included Manual LAN Resolver Route and HTTPD security PASS, with XY-C1 in progress. The three stale contracts described above were observed on the earlier 7e2230 run.
- No local checkout/compiler/test execution or physical-router L4 result is claimed. No firmware Build/TRX/artifact status is inferred from a pending run.
- The full completed-work archive remains preserved. Exactly one current `## Exact first action for the next GPT` section appears at the end.
1. Re-check GitHub Actions for the exact code SHA `9d0aa2ac9ea01aec9f580412ff75a7d0bbd6541b`; inspect the ZeroTier lifecycle workflow first. If any job fails, fetch its log, fix the specific regression, add a regression test, then commit and re-check the new SHA. If PENDING, do not wait; work on an independent service lifecycle task.
2. Once CI is green, audit AliyunDrive-WebDAV startup/stop behavior (or locate the correct module path first): require one coherent checked config read, reject invalid selectors before stopping a live instance, verify readiness, and preserve rollback. Implement only a reproduced defect.
3. Keep main fast-forward-only using `force:false` and `expected_sha`. Do not modify the frozen backup branch. Do not claim local build or device verification.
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

1. Fetch live `main` and inspect exact-head Actions after this checker alignment. Prioritize WAN route, LAN bridge waits and WAN DHCP callback; check their first failed step and confirm the seven-field GNU89 regression.
2. Check XY-C1 against production SHA `7e2230b8182cf576916ff443d53834c282d85801`. Require Build XY-C1, TRX verification and artifact upload all PASS on the same SHA before claiming firmware L3.
3. Continue bounded Network/Router-state P1 review after the checker slice closes, preserving backup `72f4f157a084f8184b9597ca5bf334b8080e5807` and publishing each logical change as complete blobs → one tree → one commit → expected-SHA nonforced main update.
