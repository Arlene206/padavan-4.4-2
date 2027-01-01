# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Each session resumes the same development effort rather than starting a new audit. Recover once, then execute. Every complete logical change must land as one atomic main commit; for a multi-file change, create all blobs, one Git tree and one commit before advancing main with a non-forced compare-and-swap against the expected SHA. Before context exhaustion, finish and commit the current safe slice, record verified tests and exact-head Actions, and leave the next actionable task. Do not stop at analysis or planning, and do not ask the user what to do next.

## Latest checkpoint — 2026-12-31

## Current repository state

- Main parent for the current WAN firewall checker correction: `a1118274f8b9756d7a28eeed8875347dce183bd4`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- PPP callback generation guard compares `wanN_proto`/`wanN_ifname` inside the same option transaction before reading option values or launching. Public PPP launcher now receives the captured `wan_ifname` and checks/forwards it under the VPN lifecycle lock.
- WAN DHCP startup captures hostname, vendor class and `dr_enable_x` in one NVRAM transaction; missing optional keys retain empty/false defaults and read/close errors clear the whole tuple and block launch.
- On 47a4, WAN DHCP callback #53062652722 PASS; HTTPD Security #53062652645 PASS; USB modem identity #53062652646 PASS; AI handoff docs #53062652819 PASS; Firewall Startup #53062652665 PASS; workflow file-size guard #53062652697 PASS.
- Exact 47a4 WAN route #53062652760 FAILED only at the new DHCP snapshot source assertion due to a mismatch between no-whitespace expected tokens and spaced-normalized source. Commit `a111827` adds a whitespace-free token stream; exact run #53062820709 is queued/in progress.
- Exact 47a4 XY-C1 #53062652599 reached host-only source validation and failed in `check_wan_firewall_status.py` at an obsolete two-argument `launch_wan_pppd()` marker; the current correction updates its three launch tokens. Build, TRX verification, and artifact upload were skipped by the production-input detector because these are checker/document changes. Process inventory #53062652682 was still in progress at last poll.
- No local checkout/compiler execution. No firmware L3 or physical-router L4 claim.

## Active task

1. Validate exact-head route #53062820709 after `a111827`'s token normalization; fix the next evidenced checker failure if present.
2. Validate exact-head WAN DHCP #53062820716, HTTPD #53062820708, AI handoff #53062820742, and re-run XY-C1 because the firewall checker changed. Confirm Process inventory #53062652682 outcome.
3. Continue a distinct P1 WAN/service startup or rollback cross-generation consistency defect after the relevant failures are closed.

## Verification boundary

- Exact 47a4 route #53062652760 passed compiled route-policy and sanitizer regressions, then failed the source assertion for the atomic DHCP snapshot due to token whitespace only. Replacement exact route run #53062820709 is pending at handoff.
- Exact 47a4 XY-C1 #53062652599 passed the WAN firewall UPnP refresh status test, then failed at an old 2-arg PPP launch source marker in `check_wan_firewall_status.py`. The build detector classified that SHA as host-only: firmware Build, TRX and artifact stages were skipped.
- Exact 47a4 WAN DHCP #53062652722, HTTPD #53062652645, USB modem identity #53062652646, AI docs #53062652819, Firewall Startup #53062652665 and workflow-file size guard #53062652697 PASS.
- Process inventory #53062652682 remained pending. No local test run, firmware L3, or hardware L4 result is claimed.

## Exact first action for the next GPT

1. Fetch live `main` and inspect exact-head WAN route #53062820709 and WAN DHCP #53062820716 logs for the current checker normalization. Also inspect HTTPD #53062820708 and AI docs #53062820742.
2. Confirm XY-C1 is triggered by `scripts/check_wan_firewall_status.py` on the new SHA and verify the corrected host contract. Don't claim L3 when firmware build/TRX/artifact stages are skipped.
3. Inspect Process inventory #53062652682; then resume the next independent P1 startup/rollback consistency repair.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending, compare the live main SHA, frozen backup, exact-head Actions, validation boundary, active task and first action against this file. Update only if materially stale; do not create a no-op or SHA-synchronization commit.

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
