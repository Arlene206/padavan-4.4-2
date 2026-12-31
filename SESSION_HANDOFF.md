# Cross-session developer handoff

# Cross-session execution mandate

Continue the same authorized maintainer work from live GitHub state; do not ask the user to repeat repository rules or select a task already specified here. Work and validate only on `main`. Each coherent multi-file change must land as one atomic main commit built from all blobs and one tree, then published with a non-forced expected-SHA update. Do not create development branches or PRs, and never modify the preserved backup branch.

Before context exhaustion, complete the active safe slice, inspect exact-head `push` Actions, record truthful test/build boundaries, and leave this file with one precise first action. A pending independent workflow does not stop other engineering work; a failed exact-head workflow must be triaged before its slice is called validated.

## Current repository state

- Product-source baseline: `628acd7b04eec01309a1ff2c7800a550f42b64cc` — `fix(wan): snapshot IPv4 startup configuration atomically`. This captures WAN protocol, interface name, conditional MTU and PPP manual-mode selectors in one checked NVRAM transaction. The latest main commit is a checker/handoff-only descendant; exact-head validation exposed further stale checker expectations, not a demonstrated C defect.
- Selector-generation production change: ancestor 94b67d48d376821128277780738ca660022a2549. Later commits corrected WAN route, LAN bridge-wait, modem-start and Process-integration source contracts for the new switch selector API.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807. Preserve unchanged. PR #1 remains closed and unmerged.
- WAN isolation convergence fix in 66d325c98d49bd450616b494064763fd47c8ad34: WAN route #53016574063, bridge membership/teardown #53016574201, AI handoff #53016574041 and NVRAM transaction #53016574060 PASS. Its Process run #53016573959 failed on the earlier stale LAN selector locator, corrected at 74ba4ae2134272590a70e6618d632c9844de3969.
- On exact 74ba4ae2134272590a70e6618d632c9844de3969, Process lifecycle #53017538695 exposed a stale selector-snapshot locator, corrected in 412e6ec.
- Exact 412e6ecdbddf2a543af64e58b3d30ac6c4cce803: 10/11 push workflows PASS; Process lifecycle #53018332602 advanced past the LAN identity check but failed at the next stale source-body locator.
- Exact a3a6e4d818727b2c8ca3da15d240114172f3d60d checker-only commit redirects the VLAN contract to `switch_config_vlan_internal()` and verifies both wrapper delegations. Its Process run #53019103742 later completed CANCELLED (not failed); its remaining listed workflows completed PASS.
- Parent SHA 66d325c cross-build validation: XY-C1 #53016574028 PASS and Wireless DBDC #53016573961 PASS.

## Active task

1. Clear the two follow-on exact-head checker failures on `0189ab58bfa8b2c1fc91045fc1bf2c92987deeca`: `check_wan_vlan_setup.py` must validate the protocol whitelist in the extracted shared parser instead of demanding duplicate inline comparisons; `check_modem_wan_start_status.py` must match the actual whitespace-normalized first-error call in the new snapshot failure block.
2. Recheck exact-head Actions. On `0189ab58bfa8b2c1fc91045fc1bf2c92987deeca`, WAN DHCP #53032014251 PASSed including the GNU89/`-Werror`/ASan/UBSan WAN snapshot test; WAN route #53032014236 failed only the extracted-parser contract; USB modem #53032014248, Firewall #53032014408 and Process #53032014273 failed the new checker at its whitespace-sensitive snapshot aggregation assertion; AI handoff #53032014207 PASSed. XY-C1 #53032014414 was still running with Build, TRX and artifact steps in progress at last inspection.
3. Then implement the independent MAN MTU consistency slice: `launch_wanx()` currently reads `man_mtu` outside the existing transactional snapshot of MAN IP/netmask and LAN IP/netmask. Add `man_mtu` to that same checked tuple, cover it with regression/source assertions, and recheck Actions. Do not reopen completed LAN/DNSMasq/WINS or iperf3 work.

## Verification boundary

- Product-source SHA `628acd7b04eec01309a1ff2c7800a550f42b64cc` remains unchanged. On checker-only main SHA `0189ab58bfa8b2c1fc91045fc1bf2c92987deeca`: WAN DHCP #53032014251 PASS (including GNU89/`-Werror`/ASan/UBSan WAN startup snapshot regression); WAN route #53032014236 FAIL at `check_wan_vlan_setup.py` because the protocol whitelist was moved into the shared parser but the checker still requires inline comparisons; USB modem #53032014248, Firewall #53032014408 and Process #53032014273 FAIL at `check_modem_wan_start_status.py` due a whitespace-sensitive assertion for the direct `nvram_status` aggregation; AI handoff #53032014207 PASS. The listed MiniUPnP, 802.1x, HTTPD and workflow-size checks PASS.
- XY-C1 #53032014414 was IN_PROGRESS at the last query; its Build XY-C1, TRX verification and artifact upload steps were also IN_PROGRESS, not yet validated. Physical-router L4 remains NOT VERIFIED.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched. PR #1 remains closed/unmerged.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched. PR #1 remains closed/unmerged.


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

1. Inspect exact-head Actions after the next main commit. Confirm the corrected WAN reset-protocol and snapshot-first-error contracts pass, then continue with the MAN MTU tuple consistency change if no new blocker is revealed.
2. Recheck XY-C1 #53032014414 by exact head: Build, TRX and artifact were still running at the last inspection. Record L3 only if the exact-source build, TRX verification and artifact upload complete successfully; never bypass firmware-input detection.
3. Preserve backup `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Physical-router L4 remains NOT VERIFIED without hardware evidence.

