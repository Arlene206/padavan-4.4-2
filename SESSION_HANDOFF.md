# Cross-session developer handoff

# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Recover once, then execute. Every logical change must be published as one atomic main commit, followed by exact-SHA push Actions validation. Do not stop at analysis or ask the user what to do next.

## Latest checkpoint — 2026-12-31

## Current repository state

- Main before this WAN regression repair: `b7884856aab02d5bf87956b7f4f2d9a23d2755a6`. Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not touch it.
- This parent contains the source-contract alignment for the refactored WAN preflight snapshot and PPP launch interface. Exact b788 push results confirmed Firewall Startup #53065938952 PASS, VPN lifecycle #53065938899 PASS, USB modem #53065938900 PASS, HTTPD security #53065938868 PASS, 802.1x #53065938969 PASS, and the observed MiniUPnP regressions PASS.
- Exact b788 WAN DHCP callback #53065938941 failed while compiling `wan_ipv4_startup_snapshot_policy.c`: the test compile command omitted `-I trunk/user/shared/src`, although the WAN snapshot header includes the existing shared `ap_mode_read_policy.h`. This is a host-test include-path defect, not a missing production header or a WAN C regression.
- Exact b788 WAN route #53065938908 failed `check_wan_dns_read_status.py`: its final startup-snapshot assertion still expected the old per-unit `wan_ipv4_startup_snapshot_read(unit, ...)`; the implementation reads unit 0 once before any WAN side effects. The rest of that checker's DNS and PPPoE manual-mode assertions passed.
- Exact b788 AI handoff #53065938905 failed because the handoff did not contain the required literal `one atomic main commit`; execution rule was semantically present but not expressed with the validator's canonical phrase.
- Exact b788 XY-C1 #53065938918 and Process inventory #53065938915 were in progress at last check. They must be polled on their exact SHA; do not infer an outcome.
- No local compiler execution, L3 firmware/TRX/artifact validation, or hardware L4 validation is claimed.

## Active task

1. Repair the exact b788 WAN callback test include path, WAN DNS source checker expectation, and handoff validator wording. Add direct unit coverage for the shared AP-mode read policy.
2. After this commit, check push Actions for its exact SHA. Triage first causal failures and keep pending jobs separate from PASS/FAIL results.
3. Poll the outstanding exact b788 XY-C1 and Process inventory runs, #53065938918 and #53065938915.
4. Once these WAN checks pass, resume the independent review of delayed boot services and arbitrary startup scripts that depend on the mode Boolean cached by `init_router()`.

## Verification boundary

- Exact b788 WAN DHCP callback #53065938941: earlier policy/checker steps passed; host compile failed solely because the test command did not include the shared header directory.
- Exact b788 WAN route #53065938908: NAT helper, PPP demand-address and DNS/manual-mode assertions passed; stale per-unit snapshot source assertion failed.
- Exact b788 AI handoff #53065938905: validator found only the missing canonical phrase `one atomic main commit`.
- Exact b788 Firewall Startup #53065938952, VPN #53065938899, USB modem #53065938900, HTTPD #53065938868 and 802.1x #53065938969 passed. MiniUPnP SSDP #53065938865, select #53065938947, text-input #53065938953, NFQUEUE #53065938901, options parser #53065938890 and UDP framing #53065938846 also passed.
- XY-C1 #53065938918 and Process inventory #53065938915 were still running at last poll; no result claimed.
- No local tests/compile, actual firmware L3 build, or physical router L4 validation claimed.

## Exact first action for the next GPT

1. Fetch live `main`, frozen backup and exact-head push runs. Verify this repair commit is live and inspect its WAN callback, WAN route and AI handoff Actions first.
2. Finish polling b788 XY-C1 #53065938918 and Process inventory #53065938915.
3. Continue the delayed boot-service / cached AP-router mode review only after the exact-SHA WAN checks are green; avoid repeating completed WAN snapshot and checker investigations.

## Mandatory handoff checkpoint

Before ending, reconcile the live main SHA, frozen backup, exact-head Actions, validation boundary, active task and first action against this file. Update only if materially stale; never create a no-op SHA-synchronization commit.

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
