# Cross-session developer handoff

# Cross-session execution mandate

Continue the same authorized maintainer work from live GitHub state; do not ask the user to repeat repository rules or select a task already specified here. Work and validate only on `main`. Each coherent multi-file change must land as one atomic main commit built from all blobs and one tree, then be published with a non-forced expected-SHA update. Do not create development branches or PRs, and never modify the preserved backup branch.

Before context exhaustion, complete the active safe slice, inspect exact-head `push` Actions, record truthful test/build boundaries, and leave this file with one precise first action. A pending independent workflow does not stop other engineering work; a failed exact-head workflow must be triaged before its slice is called validated.

## Current repository state

- Parent main before this workflow-contract correction: `99ea1e8bc3b62fc2ef82d9b892f3321a3d07a381`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- HTTPD security #53048141320 and AI handoff docs #53048141318 passed on `99ea1e8bc3b62fc2ef82d9b892f3321a3d07a381`; independent bounds/config/text, UDP, NFQUEUE, 802.1x, workflow-size and SSDP checks also passed.
- WAN route #53048141240 / job #164263682932 failed at inline checker line 871, which expected a single-line static MAN host tuple call. The production invocation is strict but line-wrapped; the preceding compiled route/cleanup policy regressions passed.
- WAN DHCP callback #53048141517 / job #164263683489 failed at inline checker line 2038, which expected the old separate IPv4/netmask predicates for static WAN. Production now validates the complete tuple with `dhcp_lease_ipv4_host_is_valid(wan_addr, wan_mask)`; the preceding WAN callback, DHCPv6 and LAN DHCP regressions passed.
- The earlier WAN-down legacy-address assertion and MAN helper tuple-compaction assertion now pass on `99ea1e8bc3b62fc2ef82d9b892f3321a3d07a381`. This commit aligns the remaining source contracts only; no production C or C test implementation changes.
- The production-source commit under validation remains `3d2c1e31170784338f1427dffc32b7927fce016c`. Exact-head XY-C1 build, TRX and artifact status must be checked independently; checker-only descendant pushes do not establish firmware L3.

## Active task

1. Inspect this commit's exact-head `push` Actions for WAN route, WAN DHCP callback, HTTPD security and AI handoff docs. Confirm each `head_sha`; diagnose any first failing assertion/test and repair only the demonstrated discrepancy.
2. Check XY-C1 on the actual production-source SHA. Build XY-C1, TRX verification and artifact upload must all PASS on the same production-input SHA before recording L3.
3. After the source-contract slice passes, continue the bounded LAN DHCPv4/Multi-WAN callback review. Static inspection found coherent AP-mode snapshots, strict host/netmask validation, DHCP route precedence, rollback and retry paths; no additional production defect is confirmed yet. Implement only a concrete defect with a regression.

## Verification boundary

- Parent `99ea1e8bc3b62fc2ef82d9b892f3321a3d07a381`: HTTPD security and AI handoff docs passed. WAN route and WAN DHCP callback failed only at the two stale Python source assertions described above; their preceding compiled policy tests passed.
- The production-source SHA `3d2c1e31170784338f1427dffc32b7927fce016c` adds legacy-address cleanup/rollback compatibility without relaxing fresh DHCP or configuration input validation.
- No local checkout/compiler/host test, firmware build, TRX/artifact verification or physical-router test was run in this session. Hardware L4 remains NOT VERIFIED.
- The completed-work archive below was restored from the previously committed handoff. There is exactly one current first-action section at the end.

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

1. Fetch live `main` and this commit's exact-head `push` Actions. Start with WAN route, WAN DHCP callback, HTTPD security and AI handoff docs; confirm `head_sha` and inspect the first failing step for any failure.
2. Check the current XY-C1 run and its actual `head_sha`. The product-source target is `3d2c1e31170784338f1427dffc32b7927fce016c`; require Build XY-C1, TRX verification and artifact upload all PASS on that same production-input SHA before recording L3.
3. Continue the LAN DHCPv4/Multi-WAN callback integration review after CI repair, preserving backup `72f4f157a084f8184b9597ca5bf334b8080e5807` and using complete Git blobs → one tree → one commit → expected-SHA non-forced main update for each logical slice.
