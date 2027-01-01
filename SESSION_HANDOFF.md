# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical task uses one atomic main commit, tests before commit, and exact-SHA Actions after commit. Pending Actions do not block independent work.

## Current repository state — 2027-01-01

- Main was f9175c8df56302ecb234f21e6e1bf7e933445091 immediately before this workflow-contract correction. Frozen archive backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; never modify it.
- Exact WAN route #53098232699 on f9175c8 reached 72/74 steps, then failed in the workflow's embedded source checker at its `wanx = body(...)` locator. The prior checker-only f917 commit correctly fixed `scripts/check_dhcp_gateway_unicast.py`; that test passed. The remaining stale locator was directly in `.github/workflows/wan-route-status.yml` line ~2082 and still required the old four-argument one-line `launch_wanx` signature. Production declares a fifth `startup_snapshot` parameter on the following line. This commit updates only that inline locator; all MAN route ordering assertions stay unchanged.
- Exact f917 other runs: AI handoff documentation, HTTPD authentication/security, 802.1x, and MiniUPnP select, NFQUEUE, M-SEARCH, options whitespace, text input and UDP framing all PASS. XY-C1 #53098232830 was still running; its job had completed setup/build-dependency installation and was progressing through source contracts, with Build/TRX/artifact pending at last check.
- Product C baseline remains 4c51c6ac750b4f7335a1bf43005d61e3f728e44b. DBDC #53095400263 passed both JCG boards. XY-C1 L3 for 4c51 is NOT VERIFIED until one exact product-source SHA succeeds Build, TRX verification and artifact upload. Earlier 72803 XY-C1 L3 pass does not cover later WAN snapshot C changes. Physical hardware L4 NOT VERIFIED.
- The prior six commits since initial handoff have been checker/workflow/handoff/log alignment only; this follow-up also changes no product C. After WAN checker gates pass, next task is a distinct P1 source-level service lifecycle/startup-result defect with regression coverage, not more speculative audits.
- Legacy PR #1 remains closed/unmerged; OpenSSL3 EVP_MAC/OSSL_PARAM HMAC proposal requires target toolchain and secret-handling validation before any port.

## Active task

1. Verify exact-head WAN route Actions for this workflow locator fix. Confirm the embedded checker passes and inspect the next first failing assertion if any.
2. Inspect exact f917 XY-C1 completion and confirm whether Build/TRX/artifact actually ran; don't infer from the host-check step. Same-source DBDC/XY-C1 L3 is still the gating goal.
3. Once WAN route is green, move on to a reproducible P1 RC/PID1 or service lifecycle source defect and implement a focused GNU89/-Werror/ASan/UBSan regression in an atomic commit.
4. Review PR #1 CA/HMAC code only for separately verified target-compatible improvements.

## Verification boundary

- This commit changes `.github/workflows/wan-route-status.yml`, `SESSION_HANDOFF.md` and `dev_log.md`; no product C or C regression source changes.
- In-memory preflight confirms the workflow marker is updated exactly once, the old one-line marker is absent, and the production multiline signature prefix exists. The actual embedded Python script is only verified by exact-head GitHub Actions; local Python/C execution is unavailable.
- Exact f917 WAN route failed at the stale inline locator after preceding AP-client, WAN initial MTU, and manual gateway checks passed. The corresponding script checker fix passed its stage; the remaining inline locator is now corrected.
- DBDC L3 for 4c51 PASS both boards. XY-C1 L3 for 4c51 NOT VERIFIED until Build/TRX/artifact success on one exact production-source SHA. Hardware L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and the frozen archive. Inspect exact-head WAN route and XY-C1 Actions for this workflow fix; first resolve any new WAN contract failure. If route is PASS, stop spending work on locator drift and proceed with a concrete P1 service lifecycle source defect plus regression.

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
